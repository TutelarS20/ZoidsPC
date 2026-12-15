#ifndef ZOIDS_LAUNCHER_DOLPHIN_TOOL_H
#define ZOIDS_LAUNCHER_DOLPHIN_TOOL_H

#include <string>

inline constexpr const char *dolphin_download = "https://dolphin-emu.org/download/";
inline constexpr const char *dolphin_missing =
    "DolphinTool.exe was not found. Install or unpack Dolphin from the official site, then "
    "put DolphinTool.exe beside the launcher or add its folder to PATH. You can also convert "
    "the image to ISO in Dolphin and select the ISO here.";

std::string resolve_dolphin_tool(const std::string &path);
std::string find_dolphin_tool(const std::string &launcher_dir, const std::string &remembered);

#endif
