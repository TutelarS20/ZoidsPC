// The launcher owns the UI. This helper runs from a staging directory during
// replacement so the installed launcher and updater can both be upgraded.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Net;
using System.Security.Cryptography;
using System.Text.RegularExpressions;
using System.Threading;
using System.Web.Script.Serialization;

internal static class Update
{
    // Keep both metadata and downloads tied to the repository across renames.
    const string ReleasesApi = "https://api.github.com/repositories/1497064390/releases/";
    const string Prefix = ".zoids-update-";
    const long MaxDownload = 256L << 20;
    const long MaxExpanded = 768L << 20;
    static readonly string Home = Path.GetDirectoryName(typeof(Update).Assembly.Location);
    static volatile bool canceled;
    static readonly string[] Required = { "zoids_launcher.exe", "zoids_bl.exe", "zoids_extract.exe", "SDL3.dll", "zoids_update.exe" };
    static readonly string[] Optional = { "PrepararPintura.exe", "CREDITS.md", "LICENSE", "LICENSE.upstream-mit", "NOTICE", "LEEME.txt" };
    static readonly string[] Folders = { "ui", "scene", "licenses", "_internal" };

    public sealed class Asset {
        public long id { get; set; }
        public string name { get; set; }
        public string digest { get; set; }
        public long size { get; set; }
    }
    public sealed class Release {
        public string tag_name { get; set; }
        public Asset[] assets { get; set; }
    }

    static Version Parse(string tag, out bool alpha)
    {
        var match = Regex.Match(tag, @"\Av([0-9]+\.[0-9]+\.[0-9]+)(-alpha)?\z");
        if (!match.Success) throw new InvalidDataException("Unsupported release version");
        alpha = match.Groups[2].Success;
        return new Version(match.Groups[1].Value);
    }

    internal static bool Newer(string tag, string installed)
    {
        bool alpha, oldAlpha;
        int order = Parse(tag, out alpha).CompareTo(Parse(installed, out oldAlpha));
        return order > 0 || (order == 0 && oldAlpha && !alpha);
    }

    static WebResponse Open(string url, string accept)
    {
        var req = (HttpWebRequest)WebRequest.Create(url);
        req.UserAgent = "ZoidsPC-Updater";
        req.Accept = accept;
        req.Timeout = 15000;
        req.ReadWriteTimeout = 30000;
        var response = req.GetResponse();
        if (response.ResponseUri.Scheme != "https") {
            response.Close();
            throw new InvalidDataException("HTTPS required");
        }
        return response;
    }

    static Release Latest()
    {
        using (var response = Open(ReleasesApi + "latest", "application/vnd.github+json"))
        using (var reader = new StreamReader(response.GetResponseStream()))
            return new JavaScriptSerializer().Deserialize<Release>(reader.ReadToEnd());
    }

    static Asset Package(Release release)
    {
        string name = "ZoidsPC-" + release.tag_name + "-win64.zip";
        var asset = release.assets.Single(a => a.name == name);
        if (asset.id <= 0) throw new InvalidDataException("Missing release asset ID");
        if (asset.size <= 0 || asset.size > MaxDownload ||
            !Regex.IsMatch(asset.digest ?? "", @"\Asha256:[0-9a-f]{64}\z"))
            throw new InvalidDataException("Missing release size or SHA-256");
        return asset;
    }

    internal static void Download(Asset asset, string path)
    {
        using (var response = Open(ReleasesApi + "assets/" + asset.id, "application/octet-stream"))
        using (var input = response.GetResponseStream())
        using (var output = new FileStream(path, FileMode.CreateNew, FileAccess.ReadWrite))
        using (var sha = SHA256.Create()) {
            byte[] bytes = new byte[131072];
            int count, last = -1;
            while ((count = input.Read(bytes, 0, bytes.Length)) != 0) {
                if (canceled) throw new OperationCanceledException();
                if (output.Length + count > asset.size) throw new InvalidDataException("Oversized download");
                output.Write(bytes, 0, count);
                int percent = (int)(100 * output.Length / asset.size);
                if (percent != last) Console.WriteLine("PROGRESS " + percent);
                last = percent;
            }
            output.Position = 0;
            string hash = BitConverter.ToString(sha.ComputeHash(output)).Replace("-", "").ToLowerInvariant();
            if (output.Length != asset.size || "sha256:" + hash != asset.digest)
                throw new InvalidDataException("Release checksum mismatch");
        }
    }

    // Package files only. No saves, INI, paint, mods, game data or optional GPU runtimes.
    static string Relative(string name)
    {
        var parts = name.Split('/');
        if (parts.Any(s => s.Length == 0 || s == "." || s.EndsWith(".") || s.EndsWith(" ") ||
            s.IndexOfAny(Path.GetInvalidFileNameChars()) >= 0 || s.Contains("\\")))
            throw new InvalidDataException("Invalid file path");
        if (parts.Length == 1) {
            if (!Required.Contains(name) && !Optional.Contains(name)) throw new InvalidDataException("Unexpected file");
        } else if (!Folders.Contains(parts[0]) && name != "translations/es.ini")
            throw new InvalidDataException("Unexpected folder");
        return String.Join(Path.DirectorySeparatorChar.ToString(), parts);
    }

    internal static void Extract(string zip, string stage)
    {
        long remaining = MaxExpanded;
        using (var archive = ZipFile.OpenRead(zip)) {
            if (archive.Entries.Count > 5000) throw new InvalidDataException();
            foreach (var item in archive.Entries) {
                if (canceled) throw new OperationCanceledException();
                if (item.FullName.EndsWith("/")) continue;
                string target = Path.Combine(stage, Relative(item.FullName));
                if ((remaining -= item.Length) < 0) throw new InvalidDataException();
                Directory.CreateDirectory(Path.GetDirectoryName(target));
                item.ExtractToFile(target, false);
            }
        }
        if (Required.Any(n => !File.Exists(Path.Combine(stage, n)))) throw new InvalidDataException("Incomplete package");
    }

    static void CheckPath(string root, string relative)
    {
        string path = root;
        foreach (var part in relative.Split(Path.DirectorySeparatorChar)) {
            path = Path.Combine(path, part);
            if ((Directory.Exists(path) || File.Exists(path)) &&
                (File.GetAttributes(path) & FileAttributes.ReparsePoint) != 0)
                throw new IOException("Cannot update through a link");
        }
    }

    internal static void Publish(string root, string work)
    {
        string stage = Path.Combine(work, "new");
        string backup = Path.Combine(work, "old");
        var installed = new Stack<string>();
        try {
            foreach (string file in Directory.EnumerateFiles(stage, "*", SearchOption.AllDirectories)) {
                string relative = Relative(file.Substring(stage.Length + 1).Replace('\\', '/'));
                CheckPath(root, relative);
                string dest = Path.Combine(root, relative), old = Path.Combine(backup, relative);
                Directory.CreateDirectory(Path.GetDirectoryName(dest));
                if (File.Exists(dest)) {
                    Directory.CreateDirectory(Path.GetDirectoryName(old));
                    File.Replace(file, dest, old);
                } else File.Move(file, dest);
                installed.Push(relative);
            }
        } catch {
            bool restored = true;
            foreach (string relative in installed) {
                string dest = Path.Combine(root, relative), old = Path.Combine(backup, relative);
                try {
                    if (File.Exists(old)) File.Replace(old, dest, null);
                    else File.Delete(dest);
                } catch { restored = false; }
            }
            if (!restored) throw new IOException("Restore files from " + backup);
            throw;
        }
    }

    static void Prepare(Asset asset)
    {
        ThreadPool.QueueUserWorkItem(delegate {
            try { if (Console.ReadLine() == "cancel") canceled = true; }
            catch (IOException) { canceled = true; }
        });
        string id = Guid.NewGuid().ToString("N");
        string work = Path.Combine(Home, Prefix + id);
        string zip = Path.Combine(work, "release.zip");
        Directory.CreateDirectory(work);
        try {
            Download(asset, zip);
            Extract(zip, Path.Combine(work, "new"));
            File.Delete(zip);
            File.Copy(typeof(Update).Assembly.Location, Path.Combine(work, "apply.exe"));
            if (canceled) throw new OperationCanceledException();
            Console.WriteLine("READY " + id);
        } catch {
            Directory.Delete(work, true);
            throw;
        }
    }

    static void Cleanup()
    {
        foreach (string dir in Directory.GetDirectories(Home, Prefix + "*")) {
            if (!Regex.IsMatch(Path.GetFileName(dir), @"\A\.zoids-update-[a-f0-9]{32}\z")) continue;
            try {
                if ((File.GetAttributes(dir) & FileAttributes.ReparsePoint) != 0) continue;
                if (!File.Exists(Path.Combine(dir, "finished"))) continue;
                File.Delete(Path.Combine(dir, "apply.exe"));
                File.Delete(Path.Combine(dir, "finished"));
                Directory.Delete(dir, false);
            } catch (IOException) { }
              catch (UnauthorizedAccessException) { }
        }
    }

    static void Apply(int pid, string ini)
    {
        if (!Regex.IsMatch(Path.GetFileName(Home), @"\A\.zoids-update-[a-f0-9]{32}\z"))
            throw new InvalidOperationException();
        string root = Path.GetDirectoryName(Home);
        try {
            using (var parent = Process.GetProcessById(pid))
                if (!parent.WaitForExit(30000)) throw new TimeoutException();
        } catch (ArgumentException) { } // The launcher already closed.
        bool success = false;
        try {
            Publish(root, Home);
            success = true;
        } catch (Exception e) {
            try { File.WriteAllText(Path.Combine(root, "zoids-update.log"), e.ToString()); }
            catch (IOException) { }
            catch (UnauthorizedAccessException) { }
        }
        try {
            Directory.Delete(Path.Combine(Home, "new"), true);
            if (success && Directory.Exists(Path.Combine(Home, "old")))
                Directory.Delete(Path.Combine(Home, "old"), true);
            File.WriteAllText(Path.Combine(Home, "finished"), "");
        } catch (IOException) { }
          catch (UnauthorizedAccessException) { }
        string args = success ? "--updated" : "--update-failed";
        if (!String.IsNullOrEmpty(ini) && Path.IsPathRooted(ini) && !ini.Contains("\""))
            args += " --ini \"" + ini + "\"";
        Process.Start(new ProcessStartInfo(Path.Combine(root, "zoids_launcher.exe"), args)
                      { WorkingDirectory = root, UseShellExecute = false });
    }

    public static int Main(string[] args)
    {
        try {
            if ((args.Length == 2 || args.Length == 3) && args[0] == "--apply") {
                Apply(int.Parse(args[1]), args.Length == 3 ? args[2] : null);
                return 0;
            }
            if (args.Length != 2 && args.Length != 3) return 1;
            ServicePointManager.SecurityProtocol = SecurityProtocolType.Tls12;
            Cleanup();
            var release = Latest();
            if (!Newer(release.tag_name, args[1])) {
                Console.WriteLine("CURRENT");
                return 0;
            }
            var asset = Package(release);
            if (args[0] == "--check") Console.WriteLine("AVAILABLE " + release.tag_name);
            else if (args[0] == "--prepare" && args.Length == 3 && release.tag_name == args[2])
                Prepare(asset);
            else return 1;
            return 0;
        } catch (OperationCanceledException) {
            return 2;
        } catch (Exception e) {
            Console.Error.WriteLine(e.Message);
            return 1;
        }
    }
}
