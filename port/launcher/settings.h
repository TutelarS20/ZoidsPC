#ifndef ZOIDS_LAUNCHER_SETTINGS_H
#define ZOIDS_LAUNCHER_SETTINGS_H

#include <array>
#include <functional>
#include <string>
#include <utility>
#include <vector>

enum Setting {
    Renderer, HdTextures, TexturePack, GpuTl, Mute, DataDir, SaveDir, SkipMovies, Fullscreen, UiLanguage, PreparePaint, SettingCount
};

struct Settings {
    std::array<std::string, SettingCount> values;
    std::vector<std::pair<std::string, std::string>> controls;
    std::string dolphin;
    std::string launch_options;
    bool debug_menu = false;

    const std::string &operator[](Setting key) const { return values[key]; }
    std::string &operator[](Setting key) { return values[key]; }
    bool enabled(Setting key) const;
    const char *renderer_name() const;
};

Settings default_settings();
Settings read_settings(const std::string &ini);
// Only changed values are validated and written. An empty result means success.
std::string apply_settings(const std::string &ini, const Settings &saved, const Settings &draft);
bool save_setting(const std::string &ini, const char *header, const char *key, const char *value);
bool settings_changed(const Settings &a, const Settings &b);
void draw_language_choices(Settings &draft);
void draw_startup_settings(Settings &draft);
void draw_settings_tabs(Settings &draft,
                        const std::function<void(Setting)> &browse, const std::function<void(Setting)> &open);

#endif
