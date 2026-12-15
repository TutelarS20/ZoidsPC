#include "game_run.h"
#include "bug_report.h"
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

struct EnvNameLess {
    bool operator()(const std::wstring &a, const std::wstring &b) const { return _wcsicmp(a.c_str(), b.c_str()) < 0; }
};

std::vector<wchar_t> child_environment(bool debug_menu, bool capture)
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
    values[L"ZOIDS_LOG_CAPTURED"] = capture ? L"1" : L"0";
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
                     bool debug_menu)
{
    if (running())
        return ERROR_BUSY;
    folder = base;
    auto command = quote(exe);
    for (const auto &arg : args)
        command += L' ' + quote(arg);
    const auto exe_path = wide_path(exe), work_dir = wide_path(base), log = wide_path(base + log_name);
    bugs::rotate_logs(base);

    // The game and its supervisor inherit stderr and the same working directory.
    SECURITY_ATTRIBUTES inherit{sizeof inherit, nullptr, TRUE};
    HANDLE output = CreateFileW(log.c_str(), GENERIC_WRITE, FILE_SHARE_READ, &inherit,
                                CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    HANDLE nul = CreateFileW(L"NUL", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
                             &inherit, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    captured_log = output != INVALID_HANDLE_VALUE && nul != INVALID_HANDLE_VALUE;
    auto env_block = child_environment(debug_menu, captured_log);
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
