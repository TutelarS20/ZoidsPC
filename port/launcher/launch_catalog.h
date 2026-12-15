#ifndef ZOIDS_LAUNCHER_LAUNCH_CATALOG_H
#define ZOIDS_LAUNCHER_LAUNCH_CATALOG_H

// Game command-line options for the launcher's "Discover options" popup.
// The descriptions follow the parsing in port/src/pc_main.c and
// port/src/config.c, plus port/src/reset.c for the internal supervisor options.

enum class LaunchOptionGroup { Common, Developer };

struct LaunchOption {
    const char *option;
    const char *argument; // nullptr when the option takes no value
    const char *example;  // value inserted by Add, when there is an argument
    const char *description;
    LaunchOptionGroup group;
    bool set_by_launcher;
};

inline constexpr LaunchOption launch_catalog[] = {
    // Common
    {"--mute", nullptr, nullptr, "Start with the final audio mix muted.", LaunchOptionGroup::Common, false},
    {"--fullscreen", nullptr, nullptr, "Start in fullscreen.", LaunchOptionGroup::Common, false},
    {"--windowed", nullptr, nullptr, "Start in a desktop window.", LaunchOptionGroup::Common, false},
    {"--window", "WxH", "1280x720", "Desktop window size in pixels.", LaunchOptionGroup::Common, false},
    {"--desktop", "N", "2", "Open the window on virtual desktop N (1-based).", LaunchOptionGroup::Common, false},
    {"--scale", "N", "2", "Render scale 1-8 (decimals allowed), a resolution like 1080p, or auto.", LaunchOptionGroup::Common, false},
    {"--aspect", "RATIO", "16:9", "Picture aspect: 4:3, 16:9, 16:10, 21:9, a decimal ratio, or auto.", LaunchOptionGroup::Common, false},
    {"--vsync", nullptr, nullptr, "Enable vertical sync.", LaunchOptionGroup::Common, false},
    {"--no-vsync", nullptr, nullptr, "Disable vertical sync.", LaunchOptionGroup::Common, false},
    {"--interp", nullptr, nullptr, "Enable frame interpolation.", LaunchOptionGroup::Common, false},
    {"--no-interp", nullptr, nullptr, "Disable frame interpolation.", LaunchOptionGroup::Common, false},
    {"--skip-movies", nullptr, nullptr, "Skip movie playback.", LaunchOptionGroup::Common, false},
    {"--no-hd-textures", nullptr, nullptr, "Disable the HD texture pack.", LaunchOptionGroup::Common, false},
    {"--upscaler", "MODE", "fsr", "Vulkan upscaler: off, fsr, xess or dlss.", LaunchOptionGroup::Common, false},
    {"--upscale-preset", "PRESET", "quality", "Upscaler quality: custom, native, quality, balanced, performance or ultra.", LaunchOptionGroup::Common, false},
    {"--fsr-fg", nullptr, nullptr, "Force Vulkan and enable FSR frame generation.", LaunchOptionGroup::Common, false},
    {"--no-fsr-fg", nullptr, nullptr, "Disable FSR frame generation.", LaunchOptionGroup::Common, false},
    {"--anisotropy", "N", "8", "Anisotropic filtering: 1, 2, 4, 8 or 16 (1 disables it).", LaunchOptionGroup::Common, false},
    {"--gpu-tl", nullptr, nullptr, "Use GPU transform and lighting (the default).", LaunchOptionGroup::Common, false},
    {"--gpu-tl-cpu", nullptr, nullptr, "Use the CPU transform and lighting path.", LaunchOptionGroup::Common, false},
    {"--no-gpu-tl", nullptr, nullptr, "Turn transform and lighting off (CPU fallback).", LaunchOptionGroup::Common, false},
    {"--vulkan", nullptr, nullptr, "Use the Vulkan renderer.", LaunchOptionGroup::Common, false},
    {"--campaign", "MODE", "bl", "vs3 (default) or bl: play the Battle Legends story on VS III data.", LaunchOptionGroup::Common, false},
    {"--save", "DIR", "save", "Save and memory card folder override.", LaunchOptionGroup::Common, false},
    {"--game", "GAME", "vs3", "Game data to run: bl or vs3.", LaunchOptionGroup::Common, true},
    {"--config", "FILE", "zoids_pc.ini", "INI file to read instead of zoids_pc.ini.", LaunchOptionGroup::Common, true},
    {"--disc", "DIR", "data-vs3", "Game data folder to run from.", LaunchOptionGroup::Common, true},

    // Developer / testing
    {"--headless", nullptr, nullptr, "Run without a window; use --input for presses and --shot for captures.", LaunchOptionGroup::Developer, false},
    {"--shot", "N[/P]", "600", "Capture displayed frame N into --shots DIR, then every P frames.", LaunchOptionGroup::Developer, false},
    {"--shots", "DIR", "shots", "Folder for --shot frame captures.", LaunchOptionGroup::Developer, false},
    {"--input", "FILE", "input.txt", "Scripted controller-1 presses read from FILE.", LaunchOptionGroup::Developer, false},
    {"--dbg", "LIST", "shadow_mode=1", "Startup values for named debug ints: name and value,... (set command format).", LaunchOptionGroup::Developer, false},
    {"--debug-port", "PORT", "7777", "Start the TCP debug server on PORT (ZOIDS_DEBUG_PORT also works).", LaunchOptionGroup::Developer, false},
    {"--trace-stubs", nullptr, nullptr, "Log every call of a not-yet-implemented SDK function.", LaunchOptionGroup::Developer, false},
    {"--vk-validation", nullptr, nullptr, "Enable Vulkan validation layers.", LaunchOptionGroup::Developer, false},
    {"--vk-hidden", nullptr, nullptr, "Force Vulkan with a hidden window (captures and automated runs).", LaunchOptionGroup::Developer, false},
    {"--dump-catalog", "FILE", "catalog.txt", "Write the mod catalog to FILE.", LaunchOptionGroup::Developer, false},
    {"--dvd-path-test", "PATH", "sys/main.dol", "Look up PATH in the disc file table, print it and exit.", LaunchOptionGroup::Developer, false},
    {"--direct", nullptr, nullptr, "Run the game in this process instead of the launcher supervisor (for debuggers).", LaunchOptionGroup::Developer, false},
    {"--child", nullptr, nullptr, "Internal: marks the child process started by the game supervisor.", LaunchOptionGroup::Developer, false},
    {"--reset-code", "CODE", "0x8800", "Internal: restore the save region captured before a soft reset.", LaunchOptionGroup::Developer, false},
};

#endif
