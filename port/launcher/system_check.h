#ifndef ZOIDS_LAUNCHER_SYSTEM_CHECK_H
#define ZOIDS_LAUNCHER_SYSTEM_CHECK_H

#include <string>
#include <vector>

enum class CheckLevel { Green, Yellow, Red };
struct CheckLink {
    const char *label;
    const char *url;
};
struct CheckLine {
    CheckLevel level;
    std::string text;
    const char *fix = nullptr;
    std::vector<CheckLink> links = {};
};

CheckLine check_windows();
std::vector<CheckLine> check_vulkan();
CheckLine check_space(const std::string &base, unsigned games_missing);
CheckLine check_folder(const std::string &base);

#endif
