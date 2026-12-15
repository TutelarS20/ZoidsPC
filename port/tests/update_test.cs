using System;
using System.IO;
using System.IO.Compression;

class UpdateTests
{
    static void Expect(bool ok) { if (!ok) throw new Exception("Unexpected updater result"); }

    static void Main()
    {
        string root = Directory.CreateDirectory(Path.Combine(Path.GetTempPath(), Guid.NewGuid().ToString("N"))).FullName;
        try {
            Expect(Update.Newer("v0.1.10-alpha", "v0.1.9-alpha"));
            Expect(Update.Newer("v0.1.1", "v0.1.1-alpha"));
            Expect(!Update.Newer("v0.1.1-alpha", "v0.1.1"));
            Expect(!Update.Newer("v0.1.1-alpha", "v0.1.1-alpha"));
            Expect(!Update.Newer("v0.1.0-alpha", "v0.1.1-alpha"));
            string work = Directory.CreateDirectory(Path.Combine(root, "work")).FullName;
            string stage = Directory.CreateDirectory(Path.Combine(work, "new")).FullName;
            string zip = Path.Combine(root, "payload.zip");
            string[] names = { "zoids_launcher.exe", "zoids_bl.exe", "zoids_extract.exe", "zoids_update.exe", "SDL3.dll", "ui/i18n/es.ini" };
            using (var a = ZipFile.Open(zip, ZipArchiveMode.Create))
                foreach (var name in names)
                    using (var writer = new StreamWriter(a.CreateEntry(name).Open())) writer.Write("new");
            Update.Extract(zip, stage);
            foreach (var name in names) {
                string path = Path.Combine(root, name);
                Directory.CreateDirectory(Path.GetDirectoryName(path));
                File.WriteAllText(path, "original");
            }
            string settings = Path.Combine(root,"zoids_pc.ini");
            File.WriteAllText(settings, "aspect = 4:3");
            var files = Directory.GetFiles(stage, "*", SearchOption.AllDirectories);
            string last = Path.Combine(root, files[files.Length-1].Substring(stage.Length+1));
            using (File.Open(last, FileMode.Open, FileAccess.Read, FileShare.None)) {
                try { Update.Publish(root, work); throw new Exception("Locked update accepted"); }
                catch (IOException) { }
            }
            foreach (var name in names) Expect(File.ReadAllText(Path.Combine(root, name)) == "original");
            Directory.Delete(work, true);
            Update.Extract(zip, stage);
            Update.Publish(root,work);
            foreach (var name in names) Expect(File.ReadAllText(Path.Combine(root, name)) == "new");
            Expect(File.ReadAllText(settings) == "aspect = 4:3");
            foreach (string forbidden in new[]{"../escape", "ui/../escape", "data-vs3/game.dat", "save/card", "zoids_pc.ini", "mods/file", "paint/model", "other.dll"}) {
                File.Delete(zip);
                using (var a = ZipFile.Open(zip, ZipArchiveMode.Create)) a.CreateEntry(forbidden);
                try { Update.Extract(zip,stage); throw new Exception("Unexpected file accepted"); }
                catch (InvalidDataException) { }
                Expect(!File.Exists(Path.Combine(work,"escape")));
            }
            Console.WriteLine("Version, rollback, replacement, settings and package path checks passed.");
        } finally { Directory.Delete(root, true); }
    }
}
