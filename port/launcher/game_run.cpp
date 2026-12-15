#include "game_run.h"
#include "config_file.h"
#include "install.h"

#include <SDL3/SDL.h>
#include <algorithm>
#include <map>

namespace {
constexpr const char *log_name = "zoids_last.log";
constexpr const char *hang_name = "zoids_hang.txt";

std::wstring quote(const std::string &arg)
{
    std::wstring out = L"\"";
    size_t slashes = 0;
    for (wchar_t c : wide_path(arg)) {
        if (c == L'\\') {
            slashes++;
        } else {
            out.append(c == L'"' ? slashes * 2 + 1 : slashes, L'\\');
            out += c;
            slashes = 0;
        }
    }
    out.append(slashes * 2, L'\\');
    return out + L'"';
}

std::string hex_code(DWORD code)
{
    char text[16];
    SDL_snprintf(text, sizeof text, "0x%08lX", code);
    return text;
}

std::string stderr_tail(const std::string &path)
{
    SDL_IOStream *in = SDL_IOFromFile(path.c_str(), "rb");
    if (!in)
        return {};
    Sint64 size = SDL_GetIOSize(in), pos = size;
    int lines = 0;
    char buffer[4096];
    // Search backward in blocks, then read only the part we plan to include.
    while (pos > 0 && lines <= 200) {
        size_t n = static_cast<size_t>(std::min<Sint64>(pos, sizeof buffer));
        pos -= n;
        if (SDL_SeekIO(in, pos, SDL_IO_SEEK_SET) < 0 || SDL_ReadIO(in, buffer, n) != n) {
            pos = size;
            break;
        }
        for (size_t i = n; i != 0; i--)
            if (buffer[i - 1] == '\n' && pos + static_cast<Sint64>(i) < size && ++lines == 200) {
                pos += i;
                break;
            }
        if (lines == 200)
            break;
    }
    std::string tail;
    if (pos >= 0 && pos < size && SDL_SeekIO(in, pos, SDL_IO_SEEK_SET) >= 0) {
        tail.resize(static_cast<size_t>(size - pos));
        tail.resize(SDL_ReadIO(in, tail.data(), tail.size()));
    }
    SDL_CloseIO(in);
    std::replace(tail.begin(), tail.end(), '\0', '?');
    return tail;
}

struct EnvNameLess {
    bool operator()(const std::wstring &a, const std::wstring &b) const { return _wcsicmp(a.c_str(), b.c_str()) < 0; }
};

std::vector<wchar_t> child_environment(bool debug_menu)
{
    std::map<std::wstring, std::wstring, EnvNameLess> values;
    LPWCH inherited = GetEnvironmentStringsW();
    if (inherited) {
        for (const wchar_t *p = inherited; *p;) {
            const std::wstring entry(p);
            const size_t equal = entry.find(L'=', entry[0] == L'=' ? 1 : 0);
            if (equal != std::wstring::npos)
                values[entry.substr(0, equal)] = entry.substr(equal + 1);
            p += entry.size() + 1;
        }
        FreeEnvironmentStringsW(inherited);
    }
    values[L"ZOIDS_DEBUG_MENU"] = debug_menu ? L"1" : L"0";
    std::vector<wchar_t> block;
    for (const auto &[name, value] : values) {
        block.insert(block.end(), name.begin(), name.end());
        block.push_back(L'=');
        block.insert(block.end(), value.begin(), value.end());
        block.push_back(L'\0');
    }
    block.push_back(L'\0');
    if (values.empty())
        block.push_back(L'\0');
    return block;
}
} // namespace

GameRun::~GameRun()
{
    if (process)
        CloseHandle(process);
}

DWORD GameRun::start(const std::string &base, const std::string &exe, const std::vector<std::string> &args,
                     const std::string &ini, bool debug_menu)
{
    if (running())
        return ERROR_BUSY;
    folder = base;
    char *section = port_ini_section_text(ini.c_str(), "[video]");
    video = section ? section : "[video] not found or could not be read.";
    SDL_free(section);
    auto command = quote(exe);
    for (const auto &arg : args)
        command += L' ' + quote(arg);
    const auto exe_path = wide_path(exe), work_dir = wide_path(base), log = wide_path(base + log_name);
    auto env_block = child_environment(debug_menu);

    // The game and its supervisor inherit stderr and the same working directory.
    SECURITY_ATTRIBUTES inherit{sizeof inherit, nullptr, TRUE};
    HANDLE output = CreateFileW(log.c_str(), GENERIC_WRITE, FILE_SHARE_READ, &inherit,
                                CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    HANDLE nul = CreateFileW(L"NUL", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
                             &inherit, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    captured_log = output != INVALID_HANDLE_VALUE && nul != INVALID_HANDLE_VALUE;
    STARTUPINFOW startup{};
    startup.cb = sizeof startup;
    if (captured_log) {
        startup.dwFlags = STARTF_USESTDHANDLES;
        startup.hStdInput = startup.hStdOutput = nul;
        startup.hStdError = output;
    }
    PROCESS_INFORMATION child{};
    have_launch_time = SDL_GetCurrentTime(&started_at);
    const bool started = CreateProcessW(exe_path.c_str(), command.data(), nullptr, nullptr, captured_log,
                                        CREATE_NO_WINDOW | CREATE_UNICODE_ENVIRONMENT, env_block.data(),
                                        work_dir.c_str(), &startup, &child);
    const DWORD error = started ? ERROR_SUCCESS : GetLastError();
    if (nul != INVALID_HANDLE_VALUE)
        CloseHandle(nul);
    if (output != INVALID_HANDLE_VALUE)
        CloseHandle(output);
    if (started) {
        CloseHandle(child.hThread);
        process = child.hProcess;
    }
    return error;
}

bool GameRun::finish(GameExit &result, DWORD timeout)
{
    if (!process)
        return false;
    const DWORD wait = WaitForSingleObject(process, timeout);
    if (wait == WAIT_TIMEOUT)
        return false;
    result = {};
    if (wait == WAIT_FAILED || !GetExitCodeProcess(process, &result.code))
        result.error = GetLastError();
    CloseHandle(process);
    process = nullptr;
    SDL_PathInfo info{};
    result.new_hang = have_launch_time && SDL_GetPathInfo((folder + hang_name).c_str(), &info) &&
                      info.type == SDL_PATHTYPE_FILE && info.modify_time > started_at;
    return true;
}

std::string GameRun::report(const GameExit &result, const CheckLine &windows, const std::vector<CheckLine> &gpus) const
{
    std::string text = "Zoids PC Launcher " ZOIDS_LAUNCHER_VERSION "\n";
    text += "Windows version: " + windows.text + '\n';
    text += "GPU / driver (system check):\n";
    if (gpus.empty())
        text += "Not available.\n";
    else
        for (const auto &gpu : gpus)
            text += gpu.text + '\n';
    text += result.error ? "Exit code unavailable (Windows error " + hex_code(result.error) + ")\n" :
                           "Exit code: " + std::to_string(result.code) + " (" + hex_code(result.code) + ")\n";
    if (result.new_hang)
        text += "zoids_hang.txt was updated during this launch.\n";
    text += "\nINI at launch:\n" + video;
    if (text.back() != '\n')
        text += '\n';
    text += "\nGame stderr (last 200 lines):\n";
    const auto tail = captured_log ? stderr_tail(folder + log_name) : std::string{};
    text += tail.empty() ? "No log was captured (missing, empty, or unreadable).\n" : tail;
    return text;
}
