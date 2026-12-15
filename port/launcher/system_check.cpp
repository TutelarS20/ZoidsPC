#include "localization.h"
#include "system_check.h"
#include "install.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shlobj.h>
#include <volk.h>

#include <algorithm>
#include <cstdio>
#include <filesystem>

namespace {
constexpr const char *vulkan_fix = "Update your GPU driver, then reopen the launcher.";
constexpr const char *move_hint = "Move the unzipped package to %LOCALAPPDATA%\\ZoidsPC and reopen the launcher.";
constexpr CheckLink nvidia{"NVIDIA", "https://www.nvidia.com/Download/index.aspx"};
constexpr CheckLink amd{"AMD", "https://www.amd.com/en/support/download/drivers.html"};
constexpr CheckLink intel{"Intel", "https://www.intel.com/content/www/us/en/download-center/home.html"};
constexpr CheckLink windows_update{"Windows Update", "ms-settings:windowsupdate"};

CheckLink driver_link(uint32_t vendor)
{
    switch (vendor) {
    case 0x10de: return nvidia;
    case 0x1002: return amd;
    case 0x8086: return intel;
    default: return windows_update;
    }
}

bool under_program_files(const std::string &base)
{
    namespace fs = std::filesystem;
    auto normalize = [](const std::wstring &path) {
        std::error_code error;
        auto canonical = fs::weakly_canonical(path, error);
        if (error)
            canonical = fs::path(path).lexically_normal();
        auto result = canonical.make_preferred().native();
        while (!result.empty() && result.back() == L'\\')
            result.pop_back();
        return result + L'\\';
    };
    const auto path = normalize(wide_path(base));
    for (auto id : {&FOLDERID_ProgramFiles, &FOLDERID_ProgramFilesX86}) {
        PWSTR location = nullptr;
        if (SUCCEEDED(SHGetKnownFolderPath(*id, KF_FLAG_DONT_VERIFY, nullptr, &location))) {
            const auto root = normalize(location);
            CoTaskMemFree(location);
            const int length = static_cast<int>(root.size());
            if (path.size() >= root.size() &&
                CompareStringOrdinal(path.c_str(), length, root.c_str(), length, TRUE) == CSTR_EQUAL)
                return true;
        }
    }
    return false;
}

std::string driver_version(const VkPhysicalDeviceProperties &p, VkDriverId id)
{
    const uint32_t v = p.driverVersion;
    char result[48];
    if (id == VK_DRIVER_ID_NVIDIA_PROPRIETARY || p.vendorID == 0x10de)
        std::snprintf(result, sizeof result, "%u.%u.%u.%u", v >> 22, (v >> 14) & 255, (v >> 6) & 255, v & 63);
    else if (id == VK_DRIVER_ID_INTEL_PROPRIETARY_WINDOWS)
        std::snprintf(result, sizeof result, "%u.%u", v >> 14, v & 0x3fff);
    else
        std::snprintf(result, sizeof result, "%u.%u.%u", VK_API_VERSION_MAJOR(v), VK_API_VERSION_MINOR(v), VK_API_VERSION_PATCH(v));
    return result;
}
} // namespace

CheckLine check_windows()
{
    // GetVersionEx may report Windows 8 without a manifest. RtlGetVersion reports the running OS.
    using GetVersion = LONG (WINAPI *)(OSVERSIONINFOW *);
    const auto get_version = reinterpret_cast<GetVersion>(GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "RtlGetVersion"));
    OSVERSIONINFOEXW version{};
    version.dwOSVersionInfoSize = sizeof version;
    if (!get_version || get_version(reinterpret_cast<OSVERSIONINFOW *>(&version)) != 0)
        return {CheckLevel::Yellow, "Windows version could not be verified.", "Use 64-bit Windows 10 or 11."};
    SYSTEM_INFO info{};
    GetNativeSystemInfo(&info);
    const bool x64 = info.wProcessorArchitecture == PROCESSOR_ARCHITECTURE_AMD64;
    const bool arm64 = info.wProcessorArchitecture == PROCESSOR_ARCHITECTURE_ARM64;
    const bool modern = version.dwMajorVersion >= 10;
    const bool client = version.wProductType == VER_NT_WORKSTATION;
    const char *name = !modern || !client ? "Windows" : version.dwBuildNumber >= 22000 ? "Windows 11" : "Windows 10";
    char text[96];
    std::snprintf(text, sizeof text, "%s %s (build %lu)", name,
                  x64 ? "64-bit / x64" : arm64 ? "64-bit / ARM64" : "non-x64", version.dwBuildNumber);
    if (modern && client && x64)
        return {CheckLevel::Green, text};
    if (modern && client && arm64 && version.dwBuildNumber >= 22000)
        return {CheckLevel::Yellow, text, "This build uses x64 emulation; use an x64 PC if you have trouble."};
    return {CheckLevel::Red, text, "Use 64-bit Windows 10 or 11 on an x64 PC."};
}

std::vector<CheckLine> check_vulkan()
{
    auto unavailable = [](const char *why) {
        return std::vector<CheckLine>{{CheckLevel::Red, why, vulkan_fix, {nvidia, amd, intel}}};
    };
    if (volkInitialize() != VK_SUCCESS)
        return unavailable("Vulkan 1.3: no Vulkan loader found.");
    const uint32_t loader = volkGetInstanceVersion();
    VkApplicationInfo app{};
    app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app.pApplicationName = "Zoids PC Launcher";
    app.apiVersion = std::max<uint32_t>(VK_API_VERSION_1_0, std::min<uint32_t>(loader, VK_API_VERSION_1_3));
    VkInstanceCreateInfo create{};
    create.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    create.pApplicationInfo = &app;
    VkInstance instance = VK_NULL_HANDLE;
    if (vkCreateInstance(&create, nullptr, &instance) != VK_SUCCESS) {
        volkFinalize();
        return unavailable("Vulkan 1.3: could not create a Vulkan instance.");
    }

    VolkInstanceTable vk{};
    volkLoadInstanceTable(&vk, instance);
    std::vector<CheckLine> lines;
    uint32_t count = 0;
    if (vk.vkEnumeratePhysicalDevices(instance, &count, nullptr) == VK_SUCCESS && count) {
        std::vector<VkPhysicalDevice> devices(count);
        const VkResult result = vk.vkEnumeratePhysicalDevices(instance, &count, devices.data());
        if (result == VK_SUCCESS || result == VK_INCOMPLETE) {
            for (uint32_t i = 0; i < count; i++) {
                VkPhysicalDeviceProperties p{};
                vk.vkGetPhysicalDeviceProperties(devices[i], &p);
                VkPhysicalDeviceDriverProperties driver{};
                if (loader >= VK_API_VERSION_1_1 && p.apiVersion >= VK_API_VERSION_1_2) {
                    driver.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DRIVER_PROPERTIES;
                    VkPhysicalDeviceProperties2 props{};
                    props.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
                    props.pNext = &driver;
                    vk.vkGetPhysicalDeviceProperties2(devices[i], &props);
                }
                char api[32];
                std::snprintf(api, sizeof api, "%u.%u.%u", VK_API_VERSION_MAJOR(p.apiVersion),
                              VK_API_VERSION_MINOR(p.apiVersion), VK_API_VERSION_PATCH(p.apiVersion));
                const bool cpu = p.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU;
                std::string text = std::string("Vulkan ") + api + " - " + p.deviceName +
                                   " (driver " + driver_version(p, driver.driverID) + ")";
                VkPhysicalDeviceMemoryProperties memory{};
                vk.vkGetPhysicalDeviceMemoryProperties(devices[i], &memory);
                VkDeviceSize local = 0;
                for (uint32_t heap = 0; heap < memory.memoryHeapCount; ++heap)
                    if (memory.memoryHeaps[heap].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT)
                        local += memory.memoryHeaps[heap].size;
                if (local) text += " - " + std::to_string(local >> 20) + " MiB device-local";
                if (loader >= VK_API_VERSION_1_3 && p.apiVersion >= VK_API_VERSION_1_3 && !cpu)
                    lines.push_back({CheckLevel::Green, text});
                else
                    lines.push_back({CheckLevel::Red, text, cpu ? "Install a Vulkan 1.3 driver for a hardware GPU." : vulkan_fix,
                                     {driver_link(p.vendorID)}});
            }
        }
    }
    vk.vkDestroyInstance(instance, nullptr);
    volkFinalize();
    if (lines.empty())
        return unavailable("Vulkan 1.3: no Vulkan devices found.");
    // A working discrete GPU is enough; other adapters may not support the same API.
    const bool supported = std::any_of(lines.begin(), lines.end(), [](const CheckLine &line) {
        return line.level == CheckLevel::Green;
    });
    if (supported)
        for (auto &line : lines)
            if (line.level == CheckLevel::Red)
                line.level = CheckLevel::Yellow;
    return lines;
}

CheckLine check_space(const std::string &base, unsigned games_missing)
{
    uint64_t bytes;
    if (!free_install_space(base, bytes))
        return {CheckLevel::Yellow, "Free space could not be verified.", "Allow about 2 GB per game on this drive."};
    char text[96];
    std::snprintf(text, sizeof text, "%s: %.1f GiB", port_tr("Free space"),
                  static_cast<double>(bytes) / (1024 * 1024 * 1024));
    if (games_missing && bytes < install_space)
        return {CheckLevel::Red, text, "Free up at least 2 GiB before installing a game."};
    if (games_missing > 1 && bytes < games_missing * install_space)
        return {CheckLevel::Yellow, text, "Free up more space before installing both games."};
    return {CheckLevel::Green, text};
}

CheckLine check_folder(const std::string &base)
{
    const bool program_files = under_program_files(base);
    if (!can_write_install_folder(base))
        return {CheckLevel::Red, program_files ? "Install folder: Program Files is not writable." :
                "Install folder: not writable.", move_hint};
    if (program_files)
        return {CheckLevel::Yellow, "Install folder: writable, but under Program Files.", move_hint};
    return {CheckLevel::Green, "Install folder: writable."};
}
