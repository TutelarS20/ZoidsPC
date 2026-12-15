#include "localization.h"
#include "settings.h"
#include "config_file.h"
#include "launch_args.h"
#include "launch_catalog.h"

#include <SDL3/SDL.h>
#include "imgui.h"
#include "misc/cpp/imgui_stdlib.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>

namespace {
constexpr const char *headers[] = {"[video]", "[audio]", "[files]"};
enum { Video, Audio, Files };
constexpr struct Field { const char *key; int section; } fields[] = {
    {"renderer", Video}, {"hd_textures", Video}, {"texture_pack", Video}, {"gpu_tl", Video},
    {"mute", Audio}, {"data_dir", Files}, {"save_dir", Files},
    {"skip_movies", Video}, {"fullscreen", Video}, {"ui_language", Video}, {"prepare_paint", Video},
};
static_assert(SDL_arraysize(fields) == SettingCount);

void read_value(const char *key, const char *value, void *user)
{
    auto &settings = *static_cast<Settings *>(user);
    for (int i = 0; i < SettingCount; i++) {
        if (!SDL_strcasecmp(fields[i].key, key)) {
            settings.values[i] = value;
            return;
        }
    }
    if (!SDL_strcasecmp(key, "dolphin_tool"))
        settings.dolphin = value;
}

void read_binding(const char *key, const char *value, void *user)
{
    auto &controls = static_cast<Settings *>(user)->controls;
    // Only bindings (and icon style), not unrelated keys in [controls].
    for (auto &binding : controls)
        if (!SDL_strcasecmp(binding.first.c_str(), key)) {
            binding.second = value;
            return;
        }
}

void read_launcher(const char *key, const char *value, void *user)
{
    auto &settings = *static_cast<Settings *>(user);
    if (!SDL_strcasecmp(key, "dolphin_tool"))
        settings.dolphin = value;
    else if (!SDL_strcasecmp(key, "debug_menu"))
        settings.debug_menu = std::atoi(value) != 0;
    else if (!SDL_strcasecmp(key, "launch_options"))
        settings.launch_options = value;
}

void checkbox(const char *label, Settings &draft, Setting key)
{
    bool on = draft.enabled(key);
    if (ImGui::Checkbox(label, &on))
        draft[key] = on ? "1" : "0";
}

void folder_row(const char *label, Settings &draft, Setting key, const char *hint,
                const std::function<void(Setting)> &browse, const std::function<void(Setting)> &open)
{
    ImGui::PushID(label);
    ImGui::TextUnformatted(label);
    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x -
        ImGui::CalcTextSize(port_tr("Browse")).x - ImGui::CalcTextSize(port_tr("Open")).x -
        4 * ImGui::GetStyle().FramePadding.x - 2 * ImGui::GetStyle().ItemSpacing.x);
    ImGui::InputTextWithHint("##path", hint, &draft[key]);
    ImGui::SameLine();
    if (ImGui::Button(port_tr("Browse")))
        browse(key);
    ImGui::SameLine();
    if (ImGui::Button(port_tr("Open")))
        open(key);
    ImGui::PopID();
}

bool text_contains(const std::string &text, const std::string &needle)
{
    if (needle.empty())
        return true;
    return std::search(text.begin(), text.end(), needle.begin(), needle.end(), [](char a, char b) {
        return std::tolower(static_cast<unsigned char>(a)) == std::tolower(static_cast<unsigned char>(b));
    }) != text.end();
}

bool catalog_matches(const LaunchOption &option, const std::string &filter)
{
    return text_contains(option.option, filter) ||
           (option.argument && text_contains(option.argument, filter)) ||
           text_contains(port_tr(option.description), filter);
}

bool launch_option_present(const std::string &line, const char *option)
{
    for (const auto &arg : split_arguments(line))
        if (arg == option)
            return true;
    return false;
}

void add_launch_option(std::string &line, const LaunchOption &option)
{
    if (launch_option_present(line, option.option))
        return;
    if (!line.empty() && line.back() != ' ' && line.back() != '\t')
        line += ' ';
    line += option.option;
    if (option.argument && option.example) {
        line += ' ';
        line += option.example;
    }
}

void draw_launch_catalog(std::string &line)
{
    static std::string filter;
    ImGui::SetNextWindowSize({840.f, 540.f}, ImGuiCond_Appearing);
    if (!ImGui::BeginPopupModal(port_tr("Launch options catalog"), nullptr, ImGuiWindowFlags_NoSavedSettings))
        return;
    ImGui::SetNextItemWidth(std::max(80.f, ImGui::GetContentRegionAvail().x -
        ImGui::CalcTextSize(port_tr("Clear")).x - 2 * ImGui::GetStyle().FramePadding.x -
        ImGui::GetStyle().ItemSpacing.x));
    ImGui::InputTextWithHint("##filter", port_tr("Filter by option, value or description"), &filter);
    ImGui::SameLine();
    if (ImGui::Button(port_tr("Clear")))
        filter.clear();
    const float footer = ImGui::GetFrameHeightWithSpacing();
    const float table_height = std::max(120.f, ImGui::GetContentRegionAvail().y - footer);
    if (ImGui::BeginTable(port_tr("Launch options"), 4,
                          ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY |
                          ImGuiTableFlags_SizingStretchProp,
                          {0.f, table_height})) {
        ImGui::TableSetupColumn(port_tr("Option"), ImGuiTableColumnFlags_WidthFixed, 185.f);
        ImGui::TableSetupColumn(port_tr("Argument"), ImGuiTableColumnFlags_WidthFixed, 125.f);
        ImGui::TableSetupColumn(port_tr("Description"), ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("##add", ImGuiTableColumnFlags_WidthFixed, 70.f);
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableHeadersRow();
        for (int group = 0; group < 2; group++) {
            const auto kind = group == 0 ? LaunchOptionGroup::Common : LaunchOptionGroup::Developer;
            bool heading = false;
            for (const auto &option : launch_catalog) {
                if (option.group != kind || !catalog_matches(option, filter))
                    continue;
                if (!heading) {
                    ImGui::TableNextRow();
                    ImGui::TableNextColumn();
                    ImGui::TextDisabled("%s", group == 0 ? port_tr("Common") : port_tr("Developer / testing"));
                    heading = true;
                }
                ImGui::PushID(option.option);
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(option.option);
                if (option.set_by_launcher) {
                    ImGui::SameLine();
                    ImGui::TextDisabled("%s", port_tr("set by the launcher"));
                }
                ImGui::TableNextColumn();
                if (option.argument) {
                    ImGui::TextUnformatted(option.argument);
                    if (option.example)
                        ImGui::TextDisabled("e.g. %s", option.example);
                } else {
                    ImGui::TextDisabled("%s", port_tr("None"));
                }
                ImGui::TableNextColumn();
                ImGui::TextWrapped("%s", port_tr(option.description));
                ImGui::TableNextColumn();
                const bool present = launch_option_present(line, option.option);
                ImGui::BeginDisabled(option.set_by_launcher || present);
                if (ImGui::SmallButton(port_tr("Add")))
                    add_launch_option(line, option);
                ImGui::EndDisabled();
                if (option.set_by_launcher) {
                    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
                        ImGui::SetTooltip("%s", port_tr("The launcher passes this option itself."));
                } else if (present && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
                    ImGui::SetTooltip("%s", port_tr("Already in the launch options."));
                }
                ImGui::PopID();
            }
        }
        ImGui::EndTable();
    }
    if (ImGui::Button(port_tr("Close")))
        ImGui::CloseCurrentPopup();
    ImGui::EndPopup();
}
} // namespace

bool Settings::enabled(Setting key) const
{
    const int value = std::atoi((*this)[key].c_str());
    return key == GpuTl ? value == 1 : value != 0;
}

const char *Settings::renderer_name() const
{
    return SDL_strcasecmp((*this)[Renderer].c_str(), "vulkan") == 0 ? "Vulkan" : "SDL_GPU";
}

Settings default_settings()
{
    Settings settings;
#ifdef ZOIDS_LAUNCHER_DEBUG_MENU
    settings.debug_menu = true;
#endif
    port_ini_defaults(nullptr, read_value, &settings);
    port_ini_defaults("[controls]", [](const char *key, const char *value, void *user) {
        static_cast<Settings *>(user)->controls.emplace_back(key, value);
    }, &settings);
    return settings;
}

Settings read_settings(const std::string &ini)
{
    Settings settings = default_settings();
    port_ini_load(ini.c_str(), read_value, &settings, SDL_Log);
    port_ini_load_section(ini.c_str(), "[controls]", read_binding, &settings);
    port_ini_load_section(ini.c_str(), "[launcher]", read_launcher, &settings);
#ifndef ZOIDS_LAUNCHER_DEBUG_MENU
    settings.debug_menu = false;
#endif
    return settings;
}

std::string apply_settings(const std::string &ini, const Settings &saved, const Settings &draft)
{
    if (draft.launch_options.find_first_of(";#\r\n\0", 0, 5) != std::string::npos ||
        draft.launch_options.size() > 511)
        return port_tr("Launch options cannot contain INI comments or line breaks, and must be under 512 bytes.");
    std::vector<PortIniEntry> entries[SDL_arraysize(headers)];
    for (int i = 0; i < SettingCount; i++) {
        const auto &value = draft.values[i];
        if (value == saved.values[i])
            continue;
        if (value.find_first_of(";#\r\n") != std::string::npos)
            return std::string(fields[i].key) + " cannot contain semicolons, # signs, or line breaks.";
        if ((i == DataDir || i == SaveDir || i == TexturePack) && value.size() >= PORT_CONFIG_PATH_SIZE)
            return std::string(fields[i].key) + " is too long.";
        entries[fields[i].section].push_back({fields[i].key, value.c_str()});
    }
    std::vector<PortIniGroup> groups;
    for (size_t i = 0; i < SDL_arraysize(headers); i++)
        if (!entries[i].empty())
            groups.push_back({entries[i].data(), entries[i].size(), headers[i]});
    if (!groups.empty() && !port_ini_save(ini.c_str(), groups.data(), groups.size(), SDL_Log))
        return "Could not save " + ini + ". Check that the file and its folder are writable.";

    if (saved.debug_menu != draft.debug_menu) {
        const PortIniEntry entry{"debug_menu", draft.debug_menu ? "1" : "0"};
        if (!port_ini_save_section(ini.c_str(), "[launcher]", &entry, 1, SDL_Log))
            return port_tr("Could not save the debug menu preference.");
    }
    if (saved.launch_options != draft.launch_options) {
        const PortIniEntry entry{"launch_options", draft.launch_options.c_str()};
        if (!port_ini_save_section(ini.c_str(), "[launcher]", &entry, 1, SDL_Log))
            return port_tr("Could not save the launch options.");
    }
    return {};
}

bool settings_changed(const Settings &a, const Settings &b)
{
    return a.values != b.values || a.debug_menu != b.debug_menu || a.launch_options != b.launch_options;
}

bool save_setting(const std::string &ini, const char *header, const char *key, const char *value)
{
    const PortIniEntry entry{key, value};
    const PortIniGroup group{&entry, 1, header};
    return port_ini_save(ini.c_str(), &group, 1, SDL_Log);
}

void draw_language_choices(Settings &draft)
{
    for (int i = 0; i < port_locale_count(); ++i) {
        const char *code = port_locale_code_at(i);
        if (ImGui::RadioButton(port_locale_name_at(i), !SDL_strcasecmp(draft[UiLanguage].c_str(), code))) {
            draft[UiLanguage] = code;
            port_locale_set(code);
        }
    }
}

void draw_startup_settings(Settings &draft)
{
    int renderer = SDL_strcasecmp(draft[Renderer].c_str(), "vulkan") != 0;
    ImGui::SetNextItemWidth(190.f);
    if (ImGui::Combo(port_tr("Renderer"), &renderer, "Vulkan\0SDL_GPU\0"))
        draft[Renderer] = renderer ? "sdlgpu" : "vulkan";

    checkbox(port_tr("Start in fullscreen"), draft, Fullscreen);
    checkbox(port_tr("Skip opening movies and title demos"), draft, SkipMovies);
    checkbox(port_tr("Prepare missing paint on the game loading screen"), draft, PreparePaint);
}

void draw_settings_tabs(Settings &draft,
                        const std::function<void(Setting)> &browse, const std::function<void(Setting)> &open)
{
    if (!ImGui::BeginTabBar("Settings tabs"))
        return;
    if (ImGui::BeginTabItem(port_tr("Audio"))) {
        checkbox(port_tr("Mute"), draft, Mute);
        ImGui::EndTabItem();
    }
    if (ImGui::BeginTabItem(port_tr("Controls"))) {
        ImGui::TextWrapped("%s", port_tr("Read-only. To remap controls, open the game's OPTION screen."));
        if (ImGui::BeginTable("Bindings", 2, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
            ImGui::TableSetupColumn(port_tr("Binding"));
            ImGui::TableSetupColumn(port_tr("Current value"));
            ImGui::TableHeadersRow();
            for (const auto &[key, value] : draft.controls) {
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(key.c_str());
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(value.c_str());
            }
            ImGui::EndTable();
        }
        ImGui::EndTabItem();
    }
    if (ImGui::BeginTabItem(port_tr("Folders"))) {
        folder_row(port_tr("Texture pack folder"), draft, TexturePack, port_tr("Empty: no texture pack"), browse, open);
        folder_row(port_tr("Data folder"), draft, DataDir, port_tr("Automatic (data-vs3)"), browse, open);
        folder_row(port_tr("Save folder"), draft, SaveDir, port_tr("Automatic (beside the game's data folder)"), browse, open);
        ImGui::TextWrapped("%s", port_tr("Relative paths start at the game's executable folder."));
        ImGui::EndTabItem();
    }
    if (ImGui::BeginTabItem(port_tr("Launch options"))) {
        ImGui::TextWrapped("%s", port_tr("Adjust display, rendering and graphics in the game's CONFIG menu."));
        ImGui::SetNextItemWidth(190.f);
        if (ImGui::BeginCombo(port_tr("Language"), port_locale_name())) {
            draw_language_choices(draft);
            ImGui::EndCombo();
        }
        draw_startup_settings(draft);
        checkbox(port_tr("GPU transform and lighting"), draft, GpuTl);
        checkbox(port_tr("Load HD textures at startup"), draft, HdTextures);
        ImGui::Separator();
        const auto &style = ImGui::GetStyle();
        const float discover = ImGui::CalcTextSize(port_tr("Discover options")).x + 2 * style.FramePadding.x;
        ImGui::SetNextItemWidth(std::max(80.f, ImGui::GetContentRegionAvail().x -
            ImGui::CalcTextSize(port_tr("Launch options")).x - 2 * style.FramePadding.x -
            2 * style.ItemSpacing.x - discover));
        ImGui::InputText(port_tr("Launch options"), &draft.launch_options);
        ImGui::SameLine();
        if (ImGui::Button(port_tr("Discover options")))
            ImGui::OpenPopup(port_tr("Launch options catalog"));
        ImGui::TextDisabled("%s", port_tr("Arguments passed to the game, like Steam. Example: --mute --desktop 2"));
        ImGui::TextWrapped("%s", port_tr("These options apply to the game process at launch and are saved in the launcher INI."));
#ifdef ZOIDS_LAUNCHER_DEBUG_MENU
        ImGui::Checkbox(port_tr("Enable debug menu (F3)"), &draft.debug_menu);
        ImGui::TextDisabled("%s", port_tr("This build includes the debug menu. Restart the game after changing this option."));
#else
        ImGui::BeginDisabled();
        ImGui::Checkbox(port_tr("Enable debug menu (F3)"), &draft.debug_menu);
        ImGui::EndDisabled();
        ImGui::TextDisabled("%s", port_tr("This game build was compiled without the debug menu."));
#endif
        draw_launch_catalog(draft.launch_options);
        ImGui::EndTabItem();
    }
    ImGui::EndTabBar();
}
