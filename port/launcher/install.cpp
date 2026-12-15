#include "localization.h"
#include "install.h"
#include "dolphin_tool.h"
#include "port_game.h"
#include "bl_content.h"
#include "vcdiff.h"

#include <SDL3/SDL.h>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shlobj.h>

#include <cstdio>
#include <cstring>
#include <algorithm>
#include <filesystem>
#include <memory>

// install_games[0] is no longer a playable game in the launcher: its disc (Battle Legends US
// or Zoids VS. II Japan) provides the extra content that VS III's Battle Legends campaign
// reads from data-pc (port/src/host.c).
const InstallGame install_games[2] = {
    {"Battle Legends content", "bl", "data-pc", "GZSE", L"Zoids Battle Legends.lnk", PORT_GAME_BL,
     "GZSJ", "Battle Legends USA (GZSE) or Zoids VS. II Japan (GZSJ)"},
    {"Zoids VS III", "vs3", "data-vs3", "GZVJ", L"Zoids VS III.lnk", PORT_GAME_VS3,
     nullptr, "Japanese Zoids VS III disc (GZVJ)"},
};

std::wstring wide_path(const std::string &path)
{
    const int size = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path.c_str(), -1, nullptr, 0);
    if (!size)
        return {};
    std::wstring result(size, L'\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path.c_str(), -1, result.data(), size);
    result.pop_back();
    return result;
}

namespace {
namespace fs = std::filesystem;
std::string unique_id()
{
    GUID guid;
    wchar_t text[40];
    if (FAILED(CoCreateGuid(&guid)) || !StringFromGUID2(guid, text, 40))
        return {};
    // Drop the braces; GUID characters are all ASCII.
    return std::string(text + 1, text + 37);
}

bool ends_with(const std::string &text, const char *suffix)
{
    const auto len = std::strlen(suffix);
    return text.size() >= len && SDL_strcasecmp(text.c_str() + text.size() - len, suffix) == 0;
}

bool is_path_type(const std::string &path, SDL_PathType type)
{
    SDL_PathInfo info;
    return SDL_GetPathInfo(path.c_str(), &info) && info.type == type;
}

// Only remove owned staging directories or explicitly approved backups. Never descend
// into a reparse point (including a junction in an older installation).
bool remove_tree(const fs::path &path)
{
    const DWORD attrs = GetFileAttributesW(path.c_str());
    if (attrs == INVALID_FILE_ATTRIBUTES)
        return false;
    if (!(attrs & FILE_ATTRIBUTE_DIRECTORY))
        return DeleteFileW(path.c_str());
    if (!(attrs & FILE_ATTRIBUTE_REPARSE_POINT)) {
        std::error_code error;
        fs::directory_iterator it(path, error), end;
        for (; !error && it != end; it.increment(error))
            if (!remove_tree(it->path()))
                return false;
        if (error)
            return false;
    }
    return RemoveDirectoryW(path.c_str());
}

bool make_shortcut(REFKNOWNFOLDERID folder, const InstallJob &job)
{
    PWSTR location = nullptr;
    HRESULT hr = SHGetKnownFolderPath(folder, 0, nullptr, &location);
    if (FAILED(hr))
        return false;
    const auto path = fs::path(location) / job.game->shortcut;
    CoTaskMemFree(location);
    IShellLinkW *link = nullptr;
    hr = CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_IShellLinkW,
                          reinterpret_cast<void **>(&link));
    if (FAILED(hr))
        return false;
    const auto base = wide_path(job.base);
    const auto exe = base + L"zoids_bl.exe";
    const auto args = L"--game " + wide_path(job.game->arg) + L" --disc " + wide_path(job.game->folder);
    if (SUCCEEDED(hr = link->SetPath(exe.c_str())) &&
        SUCCEEDED(hr = link->SetArguments(args.c_str())) &&
        SUCCEEDED(hr = link->SetWorkingDirectory(base.c_str()))) {
        IPersistFile *persist = nullptr;
        hr = link->QueryInterface(IID_IPersistFile, reinterpret_cast<void **>(&persist));
        if (SUCCEEDED(hr)) {
            hr = persist->Save(path.c_str(), TRUE);
            persist->Release();
        }
    }
    link->Release();
    return SUCCEEDED(hr);
}

void add_shortcuts(InstallJob &job)
{
    if (!job.desktop && !job.start_menu)
        return;
    const HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (FAILED(hr)) {
        job.message += "\nCould not initialize Windows shortcuts.";
        return;
    }
    if (job.desktop && !make_shortcut(FOLDERID_Desktop, job))
        job.message += "\nCould not create the desktop shortcut.";
    if (job.start_menu && !make_shortcut(FOLDERID_Programs, job))
        job.message += "\nCould not create the Start menu shortcut.";
    CoUninitialize();
}

void progress_at_least(InstallJob &job, float fraction)
{
    if (fraction > job.progress.load())
        job.progress = fraction;
}

void parse_extract_progress(const std::string &line, InstallJob &job)
{
    unsigned done, total;
    if (std::sscanf(line.c_str(), "unpacking %u", &done) == 1 && done <= 100) {
        progress_at_least(job, .45f * (done / 100.f));
    } else if (std::sscanf(line.c_str(), "PROGRESS %u/%u", &done, &total) == 2 && total && done <= total) {
        job.step = InstallJob::ConvertingData;
        progress_at_least(job, .45f + .54f * (static_cast<float>(done) / total));
    }
}

// Only this worker owns the child. Cancellation never touches any other process.
template<typename OnLine, typename OnTick>
bool run_child(InstallJob &job, const char **args, SDL_IOStream *log, const char *name,
               OnLine on_line, OnTick on_tick)
{
    const auto props = SDL_CreateProperties();
    const bool ready = props &&
        SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, args) &&
        SDL_SetStringProperty(props, SDL_PROP_PROCESS_CREATE_WORKING_DIRECTORY_STRING, job.base.c_str()) &&
        SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDOUT_NUMBER, SDL_PROCESS_STDIO_APP) &&
        SDL_SetBooleanProperty(props, SDL_PROP_PROCESS_CREATE_STDERR_TO_STDOUT_BOOLEAN, true);
    SDL_Process *child = ready ? SDL_CreateProcessWithProperties(props) : nullptr;
    if (!child)
        job.message = std::string(port_tr("Could not start")) + " " + name + ": " + SDL_GetError();
    SDL_DestroyProperties(props);
    if (!child)
        return false;
    SDL_IOStream *output = SDL_GetProcessOutput(child);
    std::string line;
    auto drain = [&] {
        char buf[4096];
        // Bound each drain so that a chatty extractor cannot starve cancellation.
        for (int i = 0; output && i < 16; i++) {
            const size_t n = SDL_ReadIO(output, buf, sizeof buf);
            if (!n)
                break;
            SDL_WriteIO(log, buf, n);
            for (size_t j = 0; j < n; j++) {
                if (buf[j] == '\n' || buf[j] == '\r') {
                    if (!line.empty())
                        on_line(line);
                    line.clear();
                } else if (line.size() < 1024) {
                    line.push_back(buf[j]);
                }
            }
        }
        SDL_FlushIO(log);
    };
    int code = 1;
    bool kill_sent = false;
    for (;;) {
        if (!kill_sent && job.phase.load() == InstallJob::CancelRequested)
            kill_sent = SDL_KillProcess(child, true);
        drain();
        if (SDL_WaitProcess(child, false, &code)) {
            drain();
            if (!line.empty())
                on_line(line);
            break;
        }
        on_tick();
        SDL_Delay(20);
    }
    SDL_DestroyProcess(child);
    if (job.phase.load() == InstallJob::CancelRequested) {
        job.message = port_tr("Installation canceled.");
        return false;
    }
    if (code) {
        job.message = std::string(name) + " failed (exit code " + std::to_string(code) +
                      "). Check the installation log for details.";
        return false;
    }
    return true;
}

bool convert_iso(InstallJob &job, const std::string &iso, SDL_IOStream *log)
{
    job.progress = 0.f;
    job.step = InstallJob::Converting;
    SDL_IOprintf(log, "DolphinTool: %s\nConverting to ISO: %s\n", job.dolphin.c_str(), iso.c_str());
    const char *args[] = {job.dolphin.c_str(), "convert", "-i", job.image.c_str(), "-o", iso.c_str(),
                          "-f", "iso", nullptr};
    return run_child(job, args, log, "DolphinTool", [&](const std::string &line) {
        // Dolphin versions differ in their progress output (including CR-only updates).
        const auto percent = line.find('%');
        if (percent != std::string::npos && percent > 0) {
            const auto first = line.find_last_not_of("0123456789.", percent - 1);
            float value;
            if (std::sscanf(line.c_str() + (first == std::string::npos ? 0 : first + 1), "%f%%", &value) == 1 &&
                value >= 0.f && value <= 100.f)
                progress_at_least(job, std::min(.99f, value / 100.f));
        }
    }, [&] {
        SDL_PathInfo info;
        if (SDL_GetPathInfo(iso.c_str(), &info))
            progress_at_least(job, std::min(.99f, static_cast<float>(info.size) / gamecube_iso_size));
    });
}

constexpr uint64_t max_patch_bytes = 512ull * 1024 * 1024;

bool patch_archive(const std::string &path)
{
    const auto ext = fs::path(wide_path(path)).extension();
    return !_wcsicmp(ext.c_str(), L".rar") || !_wcsicmp(ext.c_str(), L".zip");
}

// Stream only the patch to a fixed staging file. Never extract archive paths
// or run any executable supplied by the download.
bool unpack_patch(InstallJob &job, const std::string &target, SDL_IOStream *log)
{
    job.step = InstallJob::ReadingPatch;
    job.progress = 0.f;
    job.message = port_tr("Cannot read the patch archive. Extract it manually and select the .xdelta file.");
    wchar_t system[MAX_PATH];
    const auto length = GetSystemDirectoryW(system, MAX_PATH);
    if (!length || length >= MAX_PATH) return false;
    const auto tar = (fs::path(system) / L"tar.exe").u8string();
    const char *args[] = {tar.c_str(), "-xOf", job.patch.c_str(), "*.xdelta", nullptr};
    const auto props = SDL_CreateProperties();
    const bool ready = props && SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, args) &&
        SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDOUT_NUMBER, SDL_PROCESS_STDIO_APP) &&
        SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDERR_NUMBER, SDL_PROCESS_STDIO_NULL);
    auto *child = ready ? SDL_CreateProcessWithProperties(props) : nullptr;
    SDL_DestroyProperties(props);
    if (!child) return false;
    auto *stream = SDL_GetProcessOutput(child);
    auto *file = SDL_IOFromFile(target.c_str(), "wb");
    bool ok = stream && file;
    uint64_t size = 0;
    int code = -1;
    while (ok && job.phase.load() != InstallJob::CancelRequested) {
        char bytes[65536];
        const size_t n = SDL_ReadIO(stream, bytes, sizeof bytes);
        if (n) {
            size += n;
            ok = size <= max_patch_bytes && SDL_WriteIO(file, bytes, n) == n;
        } else if (SDL_GetIOStatus(stream) == SDL_IO_STATUS_NOT_READY) {
            SDL_Delay(1);
        } else {
            ok = SDL_GetIOStatus(stream) == SDL_IO_STATUS_EOF;
            break;
        }
    }
    const bool canceled = job.phase.load() == InstallJob::CancelRequested;
    if (!ok || canceled) SDL_KillProcess(child, true);
    SDL_WaitProcess(child, true, &code);
    SDL_DestroyProcess(child);
    if (file && !SDL_CloseIO(file)) ok = false;
    SDL_IOprintf(log, "Patch archive: %llu bytes, tar exit %d\n", (unsigned long long)size, code);
    if (canceled) job.message = port_tr("Installation canceled.");
    if (canceled || !ok || code || !size) return false;
    job.message.clear();
    return true;
}

bool patch_iso(InstallJob &job, const std::string &input, const std::string &patch_path,
               const std::string &iso, SDL_IOStream *log)
{
    job.progress = 0.f;
    job.step = InstallJob::Patching;
    SDL_IOprintf(log, "Applying player-provided xdelta patch: %s\n", job.patch.c_str());
    using File = std::unique_ptr<FILE, decltype(&fclose)>;
    File source(_wfopen(wide_path(input).c_str(), L"rb"), fclose);
    File patch(_wfopen(wide_path(patch_path).c_str(), L"rb"), fclose);
    File output(_wfopen(wide_path(iso).c_str(), L"wb"), fclose);
    SDL_PathInfo info;
    if (!source || !patch || !output || !SDL_GetPathInfo(patch_path.c_str(), &info) || !info.size) {
        job.message = port_tr("Could not open the source ISO, xdelta patch or temporary output file.");
        return false;
    }
    struct Progress { InstallJob &job; uint64_t size; } tracker{job, info.size};
    const char *error = vcdiff_decode(source.get(), patch.get(), output.get(), gamecube_iso_size,
        [](uint64_t bytes, void *user) -> int {
            auto &p = *static_cast<Progress *>(user);
            progress_at_least(p.job, std::min(.99f, static_cast<float>(bytes) / p.size));
            return p.job.phase.load() != InstallJob::CancelRequested;
        }, &tracker);
    const bool closed = fclose(output.release()) == 0;
    if (error || !closed) {
        job.message = error ? error : port_tr("Could not finish writing the patched ISO (check free disk space).");
        return false;
    }
    return true;
}

bool extract_image(InstallJob &job, const std::string &input, const std::string &stage, SDL_IOStream *log)
{
    job.progress = 0.f;
    job.step = InstallJob::Unpacking;
    const char *args[] = {job.extractor.c_str(), input.c_str(), stage.c_str(), "--game", job.game->arg, "--progress", nullptr};
    const char *content_args[] = {job.extractor.c_str(), input.c_str(), stage.c_str(), "--bl-content", "--progress", nullptr};
    return run_child(job, job.game == &install_games[0] ? content_args : args, log, "The extractor",
                     [&](const std::string &line) { parse_extract_progress(line, job); }, [] {});
}

bool check_image(InstallJob &job, const DiscImage &disc, const char *temporary_image = nullptr)
{
    if (temporary_image && (disc.needs_conversion || disc.ciso)) {
        job.message = std::string(temporary_image) + " is not a plain ISO. For NKit, use a recovered ISO or a clean disc dump.";
    } else if (!disc.error.empty()) {
        job.message = disc.error;
    } else if (disc.game != job.game) {
        job.message = std::string(port_tr("Wrong disc. Select")) + " " + port_tr(job.game->disc_ids) + ".";
    } else {
        return true;
    }
    return false;
}

bool prepare_and_extract(InstallJob &job, const std::string &work, const std::string &stage, SDL_IOStream *log)
{
    if (!is_path_type(job.extractor, SDL_PATHTYPE_FILE)) {
        job.message = port_tr("zoids_extract.exe is missing. Unzip the complete Zoids PC package again.");
        return false;
    }
    const auto disc = inspect_disc(job.image);
    const bool convert = disc.needs_conversion || (!job.patch.empty() && disc.ciso);
    if (convert && job.dolphin.empty()) {
        job.message = port_tr(dolphin_missing);
        return false;
    }
    if (!job.patch.empty() && job.game != &install_games[1]) {
        job.message = port_tr("An English patch can only be used for Zoids VS III.");
        return false;
    }
    if (!disc.needs_conversion && !check_image(job, disc))
        return false;
    const bool archive = patch_archive(job.patch);
    const uint64_t required = install_space + gamecube_iso_size * (convert + !job.patch.empty())
                              + (archive ? max_patch_bytes : 0);
    uint64_t bytes;
    if (free_install_space(job.base, bytes) && bytes < required) {
        job.message = "Not enough free space for the install and its temporary files (need about " +
                      std::to_string((required + 1048575) / 1048576) + " MiB).";
        return false;
    }
    const auto patch_path = archive ? work + "/english.xdelta" : job.patch;
    if (archive && !unpack_patch(job, patch_path, log)) return false;
    std::string input = job.image;
    if (convert) {
        input = work + "/converted.iso";
        if (!convert_iso(job, input, log)) {
            if (job.phase.load() != InstallJob::CancelRequested)
                job.message += " If this is an NKit image, you may need a recovered ISO or a clean disc dump.";
            return false;
        }
    }
    auto ready = convert ? inspect_disc(input) : disc;
    if (convert && !check_image(job, ready, "DolphinTool output"))
        return false;
    if (!job.patch.empty()) {
        const auto patched = work + "/patched.iso";
        if (!patch_iso(job, input, patch_path, patched, log))
            return false;
        ready = inspect_disc(patched);
        if (!check_image(job, ready, "The patched image"))
            return false;
        if (convert && !DeleteFileW(wide_path(input).c_str())) {
            job.message = "Could not remove the temporary converted ISO.";
            return false;
        }
        input = patched;
    }
    SDL_IOprintf(log, "Verified disc image: %llu bytes\n", static_cast<unsigned long long>(ready.size));
    return job.phase.load() != InstallJob::CancelRequested && extract_image(job, input, stage, log);
}

void publish(InstallJob &job, const std::string &stage, const std::string &id)
{
    const auto target = job.base + job.game->folder;
    const auto dest = install_destination(target);
    const auto wt = wide_path(target), ws = wide_path(stage);
    const auto backup = job.base + ".zoids-backup-" + id;
    const auto wb = wide_path(backup);
    bool backed_up = false;
    if (dest != Destination::Missing) {
        if (dest != Destination::Directory || !job.replace) {
            job.message = port_tr("The destination already exists. No existing data was changed.");
            return;
        }
        if (!MoveFileW(wt.c_str(), wb.c_str())) {
            job.message = "Could not back up the existing data folder (Windows error " +
                          std::to_string(GetLastError()) + ").";
            return;
        }
        backed_up = true;
    }
    if (!MoveFileW(ws.c_str(), wt.c_str())) {
        job.message = "Could not move the extracted data into place (Windows error " +
                      std::to_string(GetLastError()) + ").";
        if (backed_up && !MoveFileW(wb.c_str(), wt.c_str()))
            job.message += "\nYour previous data is at: " + backup;
        return;
    }
    job.success = true;
    job.message = job.game == &install_games[0]
        ? port_tr("Battle Legends content is installed. VS III uses it for the Battle Legends campaign.")
        : std::string(job.game->title) + " — " + port_tr("Ready");
    if (backed_up && !remove_tree(wb))
        job.message += "\nCould not fully remove the old data backup: " + backup;
    if (job.game != &install_games[0])
        add_shortcuts(job);
}

// VS III is already installed at this point. A missing or interrupted cache
// must never roll back the game or invalidate a previously saved palette.
void prepare_paint(InstallJob &job, const std::string &work, SDL_IOStream *log)
{
    const auto tool = std::string(SDL_GetBasePath()) + "PrepararPintura.exe";
    if (!is_path_type(tool, SDL_PATHTYPE_FILE)) {
        job.message += "\nPaint Workshop unavailable. PrepararPintura.exe is missing.";
        return;
    }
    const auto stop = work + "/skip-paint";
    const char *args[] = {tool.c_str(), "--quiet", "--root", job.base.c_str(),
                          "--stop-file", stop.c_str(), nullptr};
    const auto installed = job.message;
    job.progress = 0.f;
    job.phase = InstallJob::Painting;
    if (job.skip_paint.load()) {
        job.message += "\nPaint preparation skipped. Run PrepararPintura.exe to resume.";
        return;
    }
    SDL_IOprintf(log, "\nPreparing VS III paint cache...\n");
    bool signaled = false;
    const bool ok = run_child(job, args, log, "PrepararPintura.exe",
        [&](const std::string &line) {
            unsigned done, total;
            if (std::sscanf(line.c_str(), "%u/%u", &done, &total) == 2 && total && done <= total)
                progress_at_least(job, float(done) / total);
        }, [&] {
            if (!signaled && job.phase.load() == InstallJob::SkipPaint)
                signaled = SDL_SaveFile(stop.c_str(), "1", 1);
        });
    if (!ok) {
        const auto detail = signaled ? std::string(port_tr("Paint preparation skipped.")) : job.message;
        job.message = installed + "\n" + detail + "\nRun PrepararPintura.exe to resume.";
    }
}
} // namespace

DiscImage inspect_disc(const std::string &image)
{
    DiscImage result;
    std::unique_ptr<SDL_IOStream, decltype(&SDL_CloseIO)> file(SDL_IOFromFile(image.c_str(), "rb"), SDL_CloseIO);
    if (!file) {
        result.error = std::string(port_tr("Could not open the disc image:")) + " " + SDL_GetError();
        return result;
    }
    unsigned char header[0x204];
    if (SDL_ReadIO(file.get(), header, 4) != 4) {
        result.error = port_tr("The image is too small or damaged.");
        return result;
    }
    const auto size = SDL_GetIOSize(file.get());
    if (size > 0)
        result.size = static_cast<uint64_t>(size);
    if (ends_with(image, ".rvz") || ends_with(image, ".nkit") || ends_with(image, ".nkit.iso") ||
        ends_with(image, ".nkit.gcm") || ends_with(image, ".nkit.gcz") ||
        !std::memcmp(header, "RVZ\1", 4)) {
        result.needs_conversion = true;
        return result;
    }
    if (!ends_with(image, ".iso") && !ends_with(image, ".gcm") && !ends_with(image, ".ciso")) {
        result.error = port_tr("Unsupported image type. Choose an ISO, GCM, CISO, RVZ or NKit image.");
        return result;
    }
    const bool ciso = ends_with(image, ".ciso") || !std::memcmp(header, "CISO", 4);
    if (SDL_SeekIO(file.get(), ciso ? 0x8000 : 0, SDL_IO_SEEK_SET) < 0 ||
        SDL_ReadIO(file.get(), header, sizeof header) != sizeof header) {
        result.error = port_tr("The image is too small or damaged.");
        return result;
    }
    if (!std::memcmp(header + 0x200, "NKIT", 4)) {
        result.needs_conversion = true;
        return result;
    }
    result.ciso = ciso;
    if (!std::memcmp(header + 0x1c, "\xc2\x33\x9f\x3d", 4)) {
        for (const auto &game : install_games)
            if (!std::memcmp(header, game.disc_id, 4) || (game.alt_disc_id && !std::memcmp(header, game.alt_disc_id, 4))) {
                result.game = &game;
                return result;
            }
    }
    char id[5] = {};
    for (int i = 0; i < 4; i++)
        id[i] = header[i] >= 32 && header[i] < 127 ? static_cast<char>(header[i]) : '?';
    result.error = std::string("Unsupported disc image (ID: ") + id +
                   "). Choose a Battle Legends (GZSE), Zoids VS. II (GZSJ) or Zoids VS III (GZVJ) GameCube image.";
    return result;
}

bool installed_data(const std::string &dir)
{
    return is_path_type(dir + "/menu", SDL_PATHTYPE_DIRECTORY) &&
           is_path_type(dir + "/etc/n_Zoid.dat", SDL_PATHTYPE_FILE);
}

bool installed_content(const std::string &dir)
{
    return port_bl_content_installed(dir.c_str());
}

bool installed_game(const InstallGame &game, const std::string &dir)
{
    return &game == &install_games[0] ? installed_content(dir) : installed_data(dir);
}

bool free_install_space(const std::string &base, uint64_t &bytes)
{
    ULARGE_INTEGER free{};
    if (!GetDiskFreeSpaceExW(wide_path(base).c_str(), &free, nullptr, nullptr))
        return false;
    bytes = free.QuadPart;
    return true;
}

bool can_write_install_folder(const std::string &base)
{
    const auto id = unique_id();
    if (id.empty())
        return false;
    const auto path = wide_path(base + ".zoids-write-" + id);
    HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE | DELETE, 0, nullptr, CREATE_NEW,
                              FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return false;
    CloseHandle(file);
    return true;
}

Destination install_destination(const std::string &path)
{
    const DWORD attrs = GetFileAttributesW(wide_path(path).c_str());
    if (attrs != INVALID_FILE_ATTRIBUTES)
        return (attrs & FILE_ATTRIBUTE_DIRECTORY) && !(attrs & FILE_ATTRIBUTE_REPARSE_POINT)
            ? Destination::Directory : Destination::Blocked;
    return GetLastError() == ERROR_FILE_NOT_FOUND ? Destination::Missing : Destination::Blocked;
}

void InstallJob::cancel()
{
    if (!runtime.empty()) return; // Do not interrupt verified DLL publication.
    skip_paint = true;
    Phase expected = Extracting;
    if (!phase.compare_exchange_strong(expected, CancelRequested)) {
        expected = Painting;
        phase.compare_exchange_strong(expected, SkipPaint);
    }
}

void InstallJob::run()
{
    const auto id = unique_id();
    if (id.empty()) {
        message = "Could not create a unique installation folder.";
        phase = Done;
        return;
    }
    if (!runtime.empty()) {
        log = base + "zoids-install-" + runtime + "-" + id + ".log";
        if (auto *output = SDL_IOFromFile(log.c_str(), "wb")) {
            const auto helper = base + "PrepararPintura.exe";
            const char *args[] = {helper.c_str(), "--install-runtime", runtime.c_str(), nullptr};
            std::string failure;
            success = run_child(*this, args, output, "Graphics installer", [&](const std::string &line) {
                unsigned done, total;
                if (std::sscanf(line.c_str(), "PROGRESS %u/%u", &done, &total) == 2 && total)
                    progress = .98f * float(done) / total;
                if (line.rfind("ERROR ", 0) == 0) failure = line.substr(6);
            }, [] {});
            if (success) message = port_tr("Runtime verified and installed.");
            else if (!failure.empty()) message = failure;
            SDL_CloseIO(output);
        } else {
            message = port_tr("Could not create the download log.");
            log.clear();
        }
        phase = Done;
        return;
    }
    const auto work = base + ".zoids-install-" + id;
    const auto stage = work + "/data";
    log = base + "zoids-install-" + game->arg + "-" + id + ".log";
    SDL_IOStream *output = SDL_IOFromFile(log.c_str(), "wb");
    if (!output) {
        message = port_tr("Could not create an installation log. Check write access and free space.");
        log.clear();
        phase = Done;
        return;
    }
    SDL_IOprintf(output, "Installing %s (%s)\nImage: %s\n", game->title, game->disc_ids, image.c_str());
    const auto ws = wide_path(work);
    if (CreateDirectoryW(ws.c_str(), nullptr)) {
        if (phase.load() == CancelRequested) {
            message = port_tr("Installation canceled.");
        } else if (prepare_and_extract(*this, work, stage, output)) {
            if (!installed_game(*game, stage) || !is_path_type(stage + "/zoids_data.txt", SDL_PATHTYPE_FILE)) {
                message = port_tr("The extractor did not produce a complete data folder.");
            } else {
                Phase expected = Extracting;
                if (phase.compare_exchange_strong(expected, Finishing)) {
                    publish(*this, stage, id);
                    if (success && prepare_models && game == &install_games[1])
                        prepare_paint(*this, work, output);
                    if (success) progress = 1.f;
                } else
                    message = port_tr("Installation canceled.");
            }
        }
        if (phase.load() == CancelRequested)
            message = port_tr("Installation canceled.");
        if (!remove_tree(ws))
            message += "\nCould not remove the temporary folder: " + work;
    } else {
        message = "Could not create the staging folder (Windows error " + std::to_string(GetLastError()) + ").";
    }
    SDL_IOprintf(output, "\n%s\n", message.c_str());
    SDL_CloseIO(output);
    phase = Done;
}
