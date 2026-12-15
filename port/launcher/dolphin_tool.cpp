#include "dolphin_tool.h"
#include "install.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <filesystem>

namespace {
namespace fs = std::filesystem;
constexpr wchar_t tool_name[] = L"DolphinTool.exe";

std::wstring environment(const wchar_t *name)
{
    const DWORD size = GetEnvironmentVariableW(name, nullptr, 0);
    std::wstring value(size, L'\0');
    const DWORD len = size ? GetEnvironmentVariableW(name, value.data(), size) : 0;
    value.resize(len < size ? len : 0);
    return value;
}

std::string executable(const fs::path &path)
{
    if (!path.is_absolute())
        return {};
    const DWORD attrs = GetFileAttributesW(path.c_str());
    if (attrs == INVALID_FILE_ATTRIBUTES || (attrs & FILE_ATTRIBUTE_DIRECTORY))
        return {};
    return path.u8string();
}

std::string in_folder(const fs::path &dir)
{
    if (auto tool = executable(dir / tool_name); !tool.empty())
        return tool;
    return executable(dir / L"Tools" / tool_name);
}

std::wstring registry_string(HKEY root, const wchar_t *key, const wchar_t *value, DWORD view)
{
    wchar_t buf[1024]{};
    DWORD size = sizeof buf;
    HKEY opened;
    if (RegOpenKeyExW(root, key, 0, KEY_QUERY_VALUE | view, &opened) != ERROR_SUCCESS)
        return {};
    const auto status = RegGetValueW(opened, nullptr, value, RRF_RT_REG_SZ | RRF_RT_REG_EXPAND_SZ,
                                     nullptr, buf, &size);
    RegCloseKey(opened);
    if (status != ERROR_SUCCESS)
        return {};
    std::wstring result(buf);
    if (result.size() >= 2 && result.front() == L'"' && result.back() == L'"')
        return result.substr(1, result.size() - 2);
    return result;
}

std::string from_registry()
{
    constexpr wchar_t uninstall[] = L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall";
    for (HKEY root : {HKEY_CURRENT_USER, HKEY_LOCAL_MACHINE})
        for (DWORD view : {KEY_WOW64_64KEY, KEY_WOW64_32KEY}) {
            auto app = registry_string(root,
                L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\App Paths\\DolphinTool.exe", nullptr, view);
            if (auto tool = executable(app); !tool.empty())
                return tool;
            app = registry_string(root,
                L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\App Paths\\Dolphin.exe", nullptr, view);
            if (auto tool = in_folder(fs::path(app).parent_path()); !tool.empty())
                return tool;
            const auto location = registry_string(root, L"SOFTWARE\\Dolphin Emulator", L"InstallPath", view);
            if (auto tool = in_folder(location); !tool.empty())
                return tool;

            HKEY key;
            if (RegOpenKeyExW(root, uninstall, 0, KEY_READ | view, &key) != ERROR_SUCCESS)
                continue;
            std::string tool;
            for (DWORD i = 0; tool.empty(); i++) {
                wchar_t name[256];
                DWORD size = 256;
                const auto status = RegEnumKeyExW(key, i, name, &size, nullptr, nullptr, nullptr, nullptr);
                if (status == ERROR_MORE_DATA)
                    continue;
                if (status != ERROR_SUCCESS)
                    break;
                const auto title = registry_string(key, name, L"DisplayName", 0);
                if (!_wcsnicmp(title.c_str(), L"Dolphin", 7))
                    tool = in_folder(registry_string(key, name, L"InstallLocation", 0));
            }
            RegCloseKey(key);
            if (!tool.empty())
                return tool;
        }
    return {};
}

std::string in_dolphin_folders(const fs::path &root)
{
    if (!root.is_absolute())
        return {};
    std::error_code error;
    for (fs::directory_iterator it(root, error), end; !error && it != end; it.increment(error)) {
        if (_wcsnicmp(it->path().filename().c_str(), L"Dolphin", 7))
            continue;
        if (auto tool = in_folder(it->path()); !tool.empty())
            return tool;
        // Some portable archives have a second directory (e.g. Dolphin-x64).
        std::error_code child_error;
        for (fs::directory_iterator child(it->path(), child_error); !child_error && child != end;
             child.increment(child_error))
            if (auto tool = in_folder(child->path()); !tool.empty())
                return tool;
    }
    return {};
}
} // namespace

std::string resolve_dolphin_tool(const std::string &path)
{
    const fs::path file(wide_path(path));
    if (!_wcsicmp(file.filename().c_str(), tool_name))
        return executable(file);
    if (!_wcsicmp(file.filename().c_str(), L"Dolphin.exe") && !executable(file).empty())
        return in_folder(file.parent_path());
    return {};
}

std::string find_dolphin_tool(const std::string &launcher_dir, const std::string &remembered)
{
    if (auto tool = in_folder(wide_path(launcher_dir)); !tool.empty())
        return tool;
    if (auto tool = resolve_dolphin_tool(remembered); !tool.empty())
        return tool;
    const auto path = environment(L"PATH");
    for (size_t start = 0, finish; start < path.size(); start = finish + 1) {
        finish = path.find(L';', start);
        auto dir = path.substr(start, finish - start);
        if (dir.size() >= 2 && dir.front() == L'"' && dir.back() == L'"')
            dir = dir.substr(1, dir.size() - 2);
        if (auto tool = executable(fs::path(dir) / tool_name); !tool.empty())
            return tool;
        if (finish == std::wstring::npos)
            break;
    }
    if (auto tool = from_registry(); !tool.empty())
        return tool;
    const auto local = fs::path(environment(L"LOCALAPPDATA"));
    for (const fs::path &root : {fs::path(environment(L"ProgramFiles")),
                                 fs::path(environment(L"ProgramFiles(x86)")), local, local / L"Programs"})
        if (auto tool = in_dolphin_folders(root); !tool.empty())
            return tool;
    return {};
}
