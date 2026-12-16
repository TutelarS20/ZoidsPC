#include "localization.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include "imgui.h"
#include "imgui_impl_sdl3.h"
#include "imgui_impl_sdlrenderer3.h"

#include "config_file.h"
#include "workshop.h"
#include "dolphin_tool.h"
#include "game_run.h"
#include "bug_report.h"
#include "updater.h"
#include "imgui_kit.h"
#include "imgui_theme.h"
#include "install.h"
#include "launch_args.h"
#include "settings.h"
#include "setup.h"
#include "system_check.h"
#include "vs3_import.h"

#include <shellapi.h>

#include <cstdio>
#include <filesystem>
#include <memory>
#include <mutex>

namespace {
constexpr const char *window_title = "Zoids PC Launcher " ZOIDS_LAUNCHER_VERSION;

struct Game {
    const InstallGame &info;
    bool installed = false;
    bool use_local_data = false;
    std::string data_root;
};

std::string detect_and_remember_dolphin(const std::string &exe_dir, const std::string &ini,
                                       const std::string &remembered)
{
    const auto tool = find_dolphin_tool(exe_dir, remembered);
    if (!tool.empty() && tool != remembered)
        save_setting(ini, "[launcher]", "dolphin_tool", tool.c_str());
    return tool;
}

bool is_file(const std::string &path)
{
    SDL_PathInfo info;
    return SDL_GetPathInfo(path.c_str(), &info) && info.type == SDL_PATHTYPE_FILE;
}

bool open_path(const std::string &path)
{
    return reinterpret_cast<INT_PTR>(
        ShellExecuteW(nullptr, L"open", wide_path(path).c_str(), nullptr, nullptr, SW_SHOWNORMAL)) > 32;
}

void open_local(const std::string &path)
{
    SDL_PathInfo info;
    if (!SDL_GetPathInfo(path.c_str(), &info) ||
        (info.type != SDL_PATHTYPE_FILE && info.type != SDL_PATHTYPE_DIRECTORY))
        return;
    std::string url = "file:///" + path;
    for (char &c : url)
        if (c == '\\')
            c = '/';
    SDL_OpenURL(url.c_str());
}

struct Picker {
    std::mutex mutex;
    std::string path, error, start_folder;
    bool ready = false;

    static void SDLCALL selected(void *data, const char *const *files, int)
    {
        // SDL owns the file list and can call this from another thread. Hold an independent
        // reference in case the main window has already closed when the callback arrives.
        const std::unique_ptr<std::shared_ptr<Picker>> owner(static_cast<std::shared_ptr<Picker> *>(data));
        auto &result = **owner;
        std::lock_guard<std::mutex> lock(result.mutex);
        if (!files)
            result.error = std::string(port_tr("Could not open the picker:")) + " " + SDL_GetError();
        else if (files[0])
            result.path = files[0];
        result.ready = true;
    }
};

static bool start_workshop = false;

struct Launcher {
    Workshop workshop;
    SDL_Window *window;
    std::string base, ini;
    ImFont *display;
    SDL_Texture *banner = nullptr;
    Game games[2] = {{install_games[0], false, false, {}}, {install_games[1], false, false, {}}};
    GameRun game_run;
    Updater updater;
    GameExit game_exit;
    bugs::Report bug;
    bugs::Action report_pick = bugs::Action::None;
    bool reporting = false, report_only = false, done = false;
    bool show_notice = false, game_crashed = false, folder_error = false;
    std::string notice_detail;

    CheckLine windows, space{}, folder{};
    std::vector<CheckLine> vulkan;
    SDL_Thread *vulkan_thread = nullptr, *install_thread = nullptr;
    std::atomic<bool> vulkan_ready{false};

    std::shared_ptr<Picker> picker;
    enum class Pick { Disc, Patch, Folder, Save } pick = Pick::Disc;
    Vs3Import imported;
    std::string import_file, import_root, import_error;
    bool show_import = false, import_done = false;
    Setting folder_key = DataDir;
    const InstallGame *selected_game = nullptr;
    Settings settings, draft;
    bool show_settings = false;
    std::string settings_message;
    DiscImage disc;
    std::string image, patch, install_message, install_log;
    std::unique_ptr<InstallJob> job;
    SetupWizard setup;
    bool show_install = false, replace = false, desktop = false, start_menu = false, log_error = false;
    bool ready_to_install = false, show_dolphin_link = false;

    Launcher(SDL_Window *window, const char *base, const std::string &ini, ImFont *display)
        : window(window), base(base), ini(ini.empty() ? this->base + PORT_CONFIG_FILENAME : ini),
          display(display), windows(check_windows()) {
        vulkan_thread = SDL_CreateThread([](void *data) {
            auto &launcher = *static_cast<Launcher *>(data);
            launcher.vulkan = check_vulkan();
            launcher.vulkan_ready = true;
            return 0;
        }, "Vulkan check", this);
        if (!vulkan_thread) {
            vulkan = {{CheckLevel::Yellow, port_tr("Vulkan 1.3: could not start the hardware check."), port_tr("Reopen the launcher to try again.")}};
            vulkan_ready = true;
        }
    }

    ~Launcher() {
        if (banner) SDL_DestroyTexture(banner);
        if (install_thread) {
            job->cancel();
            SDL_WaitThread(install_thread, nullptr);
        }
        if (vulkan_thread)
            SDL_WaitThread(vulkan_thread, nullptr);
    }

    void refresh_installs() {
        settings = read_settings(ini);
        port_locale_set(settings[UiLanguage].c_str());
        const auto &configured = settings[DataDir];
        char data[PORT_CONFIG_PATH_SIZE];
        int configured_game = -1;
        if (!configured.empty()) {
            port_config_resolve_data(data, sizeof data, base.c_str(), configured.c_str(), &configured_game);
            if (!installed_data(data))
                configured_game = -1;
        }
        auto &vs3 = games[1];
        vs3.use_local_data = false;
        if (!configured.empty()) {
            // Keep an explicit data_dir if it holds VS III. Otherwise a local VS III install
            // plays via --disc without rewriting the shared INI.
            vs3.use_local_data = configured_game != vs3.info.id && installed_data(base + vs3.info.folder);
            vs3.installed = configured_game == vs3.info.id || vs3.use_local_data;
            vs3.data_root = vs3.use_local_data || !vs3.installed ? base + vs3.info.folder : data;
        } else {
            int id = vs3.info.id;
            port_config_resolve_data(data, sizeof data, base.c_str(), "", &id);
            vs3.installed = installed_data(data);
            vs3.data_root = data;
        }
        // The game reads Battle Legends content from data-pc next to the VS III data
        // (port/src/host.c); the launcher installs it next to itself.
        auto &bl = games[0];
        bl.use_local_data = false;
        bl.data_root = sibling(vs3.data_root, bl.info.folder);
        bl.installed = installed_game(bl.info, bl.data_root);
        const unsigned missing = !vs3.installed + !bl.installed;
        space = check_space(base, missing);
        folder = check_folder(base);
    }

    // dir/../name, for a data folder path with or without a trailing separator.
    std::string sibling(const std::string &dir, const char *name) const {
        const auto slash = dir.find_last_of("/\\", dir.size() > 1 ? dir.size() - 2 : 0);
        return (slash == std::string::npos ? base : dir.substr(0, slash + 1)) + name;
    }

    // Reinstall publishes next to the launcher, not into a custom data_dir location.
    bool custom_location(const Game &game) const {
        return SDL_strcasecmp(game.data_root.c_str(), (base + game.info.folder).c_str()) != 0;
    }

    void report(bool crashed, const char *label, DWORD code) {
        char detail[96];
        SDL_snprintf(detail, sizeof detail, "%s: 0x%08lX", label, code);
        notice_detail = detail;
        game_crashed = crashed;
        folder_error = false;
        show_notice = true;
    }

    void play(const Game &game) {
        std::vector<std::string> args = {"--game", game.info.arg};
        if (ini != base + PORT_CONFIG_FILENAME)
            args.insert(args.end(), {"--config", ini});
        if (game.use_local_data)
            args.insert(args.end(), {"--disc", game.data_root});
        const auto options = split_arguments(settings.launch_options);
        args.insert(args.end(), options.begin(), options.end());
        game_exit = {};
        const DWORD error = game_run.start(base, base + "zoids_bl.exe", args, settings.debug_menu);
        if (error != ERROR_SUCCESS) {
            game_exit.error = error;
            game_exit.launch_failed = true;
            report(false, port_tr("Windows error"), error);
            return;
        }
        SDL_HideWindow(window);
    }

    void check_process() {
        if (!game_run.finish(game_exit))
            return;
        if (game_exit.error)
            report(true, port_tr("Windows error"), game_exit.error);
        else if (game_exit.crashed())
            report(true, port_tr("Exit code"), game_exit.code);
        refresh_installs();
        SDL_ShowWindow(window);
        SDL_RaiseWindow(window);
    }

    void open_settings() {
        refresh_installs();
        draft = settings;
        settings_message.clear();
        show_settings = true;
    }

    std::string resolve_folder(Setting key) const {
        if (!draft[key].empty())
            return port_config_is_absolute(draft[key].c_str()) ? draft[key] : base + draft[key];
        if (key == TexturePack)
            return {};
        int game = draft[DataDir].empty() ? install_games[1].id : -1;
        char data[PORT_CONFIG_PATH_SIZE];
        port_config_resolve_data(data, sizeof data, base.c_str(), draft[DataDir].c_str(), &game);
        if (key == DataDir)
            return data;
        std::string root = data;
        const auto slash = root.find_last_of("/\\", root.size() > 1 ? root.size() - 2 : 0);
        return (slash == std::string::npos ? base : root.substr(0, slash + 1)) +
               (game == install_games[1].id ? "save-vs3" : "save");
    }

    void browse_folder(Setting key) {
        pick = Pick::Folder;
        folder_key = key;
        picker = std::make_shared<Picker>();
        const auto path = resolve_folder(key);
        picker->start_folder = port_config_is_dir(path.c_str()) ? path : base;
        SDL_ShowOpenFolderDialog(Picker::selected, new std::shared_ptr<Picker>(picker), window,
                                 picker->start_folder.c_str(), false);
    }

    void select_image(const InstallGame &game) {
        selected_game = &game;
        pick = Pick::Disc;
        picker = std::make_shared<Picker>();
        static SDL_DialogFileFilter filters[2];
        filters[0] = {port_tr("GameCube disc images"), "iso;gcm;ciso;rvz;nkit;gcz"};
        filters[1] = {port_tr("All files"), "*"};
        SDL_ShowOpenFileDialog(Picker::selected, new std::shared_ptr<Picker>(picker), window,
                               filters, SDL_arraysize(filters), nullptr, false);
    }

    void select_patch() {
        pick = Pick::Patch;
        picker = std::make_shared<Picker>();
        static SDL_DialogFileFilter filters[2];
        filters[0] = {port_tr("English patch"), "rar;zip;xdelta;vcdiff;delta"};
        filters[1] = {port_tr("All files"), "*"};
        SDL_ShowOpenFileDialog(Picker::selected, new std::shared_ptr<Picker>(picker), window,
                               filters, SDL_arraysize(filters), nullptr, false);
    }

    std::string save_root() const {
        std::string root = settings[SaveDir], data = games[1].data_root;
        const auto options = split_arguments(settings.launch_options);
        for (size_t i = 0; i + 1 < options.size(); ++i) {
            if (options[i] == "--save") root = options[++i];
            else if (options[i] == "--disc") data = options[++i];
        }
        if (root.empty()) root = sibling(data, "save-vs3");
        if (!port_config_is_absolute(root.c_str())) root = base + root;
        return std::filesystem::u8path(root).lexically_normal().u8string();
    }

    void select_save() {
        pick = Pick::Save;
        picker = std::make_shared<Picker>();
        static SDL_DialogFileFilter filters[1];
        filters[0] = {port_tr("GameCube save"), "gci"};
        if (const char *appdata = SDL_getenv("APPDATA")) {
            auto path = std::string(appdata) + "/Dolphin Emulator/GC/JAP/Card A";
            if (port_config_is_dir(path.c_str())) picker->start_folder = path;
        }
        SDL_ShowOpenFileDialog(Picker::selected, new std::shared_ptr<Picker>(picker), window,
            filters, SDL_arraysize(filters), picker->start_folder.empty() ? nullptr : picker->start_folder.c_str(), false);
    }

    void import_dialog(const ImGuiViewport *viewport) {
        if (show_import) {
            ImGui::OpenPopup(port_tr("Import VS III save"));
            show_import = false;
        }
        ImGui::SetNextWindowPos(viewport->GetCenter(), ImGuiCond_Appearing, {.5f, .5f});
        ImGui::SetNextWindowSize({540.f, 0.f}, ImGuiCond_Always);
        if (!ImGui::BeginPopupModal(port_tr("Import VS III save"), nullptr, ImGuiWindowFlags_AlwaysAutoResize)) return;
        if (!import_error.empty()) {
            ImGui::TextWrapped("%s", port_tr(import_error.c_str()));
        } else if (import_done) {
            ImGui::TextUnformatted(port_tr("VS III save imported to card A."));
            ImGui::TextWrapped("%s", import_root.c_str());
        } else {
            ImGui::TextWrapped("%s", import_file.c_str());
            ImGui::Separator();
            ImGui::Text("%s  %s", port_tr("Mission slots"), imported.mission.empty() ? port_tr("Empty") : imported.mission.c_str());
            ImGui::Text("%s  %s", port_tr("Battle slots"), imported.battle.empty() ? port_tr("Empty") : imported.battle.c_str());
            if (imported.mission.empty() && imported.battle.empty())
                ImGui::TextColored({1.f, .65f, .28f, 1.f}, "%s", port_tr("System data only. This will erase all VS III slots."));
            ImGui::TextWrapped("%s", port_tr("Replace system settings and all eight VS III slots?"));
            ImGui::TextWrapped("%s", import_root.c_str());
            if (ImGui::Button(port_tr("Replace save"))) {
                import_error = imported.install(import_root);
                import_done = import_error.empty();
            }
            ImGui::SameLine();
        }
        if (ImGui::Button(import_done || !import_error.empty() ? port_tr("Close") : port_tr("Cancel")) ||
            ImGui::IsKeyPressed(ImGuiKey_Escape))
            ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }

    void check_selection(std::string path, std::string error) {
        if (pick == Pick::Save) {
            if (path.empty() && error.empty()) return;
            import_file = std::filesystem::u8path(path).filename().u8string();
            import_root = save_root();
            import_error = error.empty() ? imported.read(path) : error;
            import_done = false;
            show_import = true;
            return;
        }
        if (pick == Pick::Folder) {
            if (!path.empty())
                draft[folder_key] = std::move(path);
            settings_message = std::move(error);
            return;
        }
        if (pick == Pick::Patch) {
            if (!path.empty())
                patch = std::move(path);
            install_message = std::move(error);
            show_dolphin_link = false;
            return;
        }
        image = std::move(path);
        install_message = std::move(error);
        install_log.clear();
        patch.clear();
        disc = {};
        ready_to_install = replace = desktop = start_menu = log_error = show_dolphin_link = false;
        show_install = !image.empty() || !install_message.empty();
        if (image.empty())
            return;
        disc = inspect_disc(image);
        if (!disc.error.empty()) {
            install_message = disc.error;
            return;
        }
        if (!disc.needs_conversion && disc.game != selected_game) {
            install_message = std::string(port_tr("Wrong disc. Choose")) + " " + port_tr(selected_game->disc_ids) + ".";
            return;
        }
        const auto target = base + selected_game->folder;
        const auto destination = install_destination(target);
        replace = destination == Destination::Directory;
        if (destination == Destination::Blocked) {
            install_message = "Cannot use the following destination: it is not accessible or is a file or directory link.\n" + target;
            return;
        }
        ready_to_install = true;
    }

    void check_install() {
        if (picker) {
            const auto pending = picker;
            std::unique_lock<std::mutex> lock(pending->mutex);
            if (pending->ready) {
                auto path = std::move(pending->path), error = std::move(pending->error);
                lock.unlock();
                picker.reset();
                if (report_pick != bugs::Action::None) {
                    bug.selected(report_pick, path, error, windows, vulkan_ready ? vulkan : std::vector<CheckLine>{});
                    report_pick = bugs::Action::None;
                } else if (setup.active()) setup.picked(path, error);
                else check_selection(std::move(path), std::move(error));
            }
        }
        if (job && job->phase.load() == InstallJob::Done) {
            SDL_WaitThread(install_thread, nullptr);
            install_thread = nullptr;
            if (setup.active()) {
                if (job->success && job->game) {
                    const auto data = job->base + install_games[1].folder;
                    if (!save_setting(ini, "[files]", "data_dir", data.c_str()))
                        job->message += "\nCannot save the path. Choose this data folder in Settings: " + data;
                    if (!job->dolphin.empty())
                        save_setting(ini, "[launcher]", "dolphin_tool", job->dolphin.c_str());
                }
                setup.completed(job->success, job->message, job->log);
            }
            install_message = std::move(job->message);
            install_log = std::move(job->log);
            job.reset();
            refresh_installs();
        }
    }

    bool launch_job() {
        install_thread = SDL_CreateThread([](void *data) {
            static_cast<InstallJob *>(data)->run();
            return 0;
        }, "Install component", job.get());
        if (install_thread) return true;
        job.reset();
        install_message = std::string(port_tr("Could not start the installer:")) + " " + SDL_GetError();
        return false;
    }

    void open_setup() {
        const auto &vs3 = games[1];
        setup.open(base, vs3.installed ? sibling(vs3.data_root, "") : base, settings);
        if (vs3.installed) {
            setup.input = SetupWizard::Pick::Existing;
            setup.picked(vs3.data_root, "");
        }
    }

    void draw_setup() {
        using Input = SetupWizard::Pick;
        if (!job && setup.page == SetupWizard::Page::Running) {
            job = setup.next();
            if (!launch_job()) setup.completed(false, install_message, "");
        }
        const auto input = setup.draw(picker != nullptr, job.get(), ini);
        if (!setup.active()) refresh_installs();
        switch (input) {
        case Input::VS3: select_image(install_games[1]); break;
        case Input::BL: select_image(install_games[0]); break;
        case Input::Patch: select_patch(); break;
        case Input::Existing:
        case Input::Folder:
            picker = std::make_shared<Picker>();
            picker->start_folder = setup.folder;
            SDL_ShowOpenFolderDialog(Picker::selected, new std::shared_ptr<Picker>(picker), window,
                                     picker->start_folder.c_str(), false);
            break;
        case Input::Dolphin: {
            static const SDL_DialogFileFilter filter{"Dolphin.exe / DolphinTool.exe", "exe"};
            picker = std::make_shared<Picker>();
            SDL_ShowOpenFileDialog(Picker::selected, new std::shared_ptr<Picker>(picker), window,
                                   &filter, 1, nullptr, false);
            break;
        }
        case Input::None: break;
        }
    }

    void start_install() {
        folder = check_folder(base);
        std::string dolphin;
        show_dolphin_link = false;
        install_message.clear();
        if (folder.level == CheckLevel::Red) {
            install_message = folder.fix;
        } else if ((disc.needs_conversion || (!patch.empty() && disc.ciso)) &&
                   (dolphin = detect_and_remember_dolphin(base, ini, settings.dolphin)).empty()) {
            install_message = port_tr(dolphin_missing);
            show_dolphin_link = true;
        } else {
            job = std::make_unique<InstallJob>();
            job->base = base;
            job->extractor = base + "zoids_extract.exe";
            job->image = image;
            job->game = selected_game;
            job->dolphin = dolphin;
            job->patch = patch;
            job->replace = replace;
            job->desktop = desktop;
            job->start_menu = start_menu;
            if (launch_job()) ready_to_install = false;
        }
    }

    void install_dialog(const ImGuiViewport *viewport) {
        if (show_install) {
            ImGui::OpenPopup(port_tr("Install game"));
            show_install = false;
        }
        ImGui::SetNextWindowPos(viewport->GetCenter(), ImGuiCond_Appearing, {.5f, .5f});
        ImGui::SetNextWindowSize({540.f, 0.f}, ImGuiCond_Always);
        if (!ImGui::BeginPopupModal(port_tr("Install game"), nullptr, ImGuiWindowFlags_AlwaysAutoResize))
            return;
        if (ready_to_install) {
            ImGui::TextWrapped("%s (%s) - %.1f MiB", port_tr(selected_game->title),
                               disc.needs_conversion ? port_tr("disc ID checked after conversion") : port_tr(selected_game->disc_ids),
                               disc.size / 1048576.0);
            ImGui::TextWrapped("%s", image.c_str());
            if (disc.needs_conversion)
                ImGui::TextWrapped("%s", port_tr("DolphinTool will convert this image to a temporary ISO."));
            if (replace)
                ImGui::TextWrapped("%s — %s", selected_game->folder, port_tr("The folder already exists. It will only be replaced after successful extraction."));
            ImGui::BeginDisabled(picker != nullptr);
            if (selected_game == &install_games[1]) {
                draw_patch_source();
                ImGui::TextWrapped("%s", port_tr("Optional .rar, .zip or .xdelta for a clean Japanese disc"));
                if (ImGui::Button(port_tr("Choose English patch (optional)")))
                    select_patch();
                if (!patch.empty()) {
                    ImGui::SameLine();
                    if (ImGui::Button(port_tr("Clear patch"))) {
                        patch.clear();
                        install_message.clear();
                        show_dolphin_link = false;
                    }
                }
                if (!patch.empty())
                    ImGui::TextWrapped("%s", patch.c_str());
                ImGui::Checkbox(port_tr("Create a desktop shortcut"), &desktop);
                ImGui::Checkbox(port_tr("Create a Start menu shortcut"), &start_menu);
            }
            if (ImGui::Button(replace ? port_tr("Install and replace") : port_tr("Install")))
                start_install();
            ImGui::SameLine();
            if (!job && ImGui::Button(port_tr("Cancel")))
                ImGui::CloseCurrentPopup();
            ImGui::EndDisabled();
            if (!install_message.empty())
                ImGui::TextWrapped("%s", install_message.c_str());
            if (show_dolphin_link)
                ImGui::TextLinkOpenURL(port_tr("Official Dolphin download page"), dolphin_download);
        } else if (job) {
            draw_install_progress(job.get());
        } else {
            ImGui::TextWrapped("%s", install_message.c_str());
            if (!install_log.empty()) {
                if (ImGui::Button(port_tr("Open log")))
                    log_error = !open_path(install_log);
                ImGui::SameLine();
            }
            if (ImGui::Button(port_tr("Close")))
                ImGui::CloseCurrentPopup();
            if (log_error)
                ImGui::TextWrapped("%s: %s", port_tr("Could not open the log"), install_log.c_str());
        }
        ImGui::EndPopup();
    }

    void check_line(const CheckLine &line, int id) {
        const bool good = line.level == CheckLevel::Green, warning = line.level == CheckLevel::Yellow;
        const auto color = good ? ImVec4(.48f, .91f, .58f, 1.f) :
                           warning ? ImVec4(1.f, .80f, .38f, 1.f) : ImVec4(1.f, .5f, .5f, 1.f);
        ImGui::PushID(id);
        ImGui::PushStyleColor(ImGuiCol_Text, color);
        ImGui::TextWrapped("%s: %s", good ? "OK" : warning ? port_tr("NOTE") : port_tr("CHECK"), port_tr(line.text.c_str()));
        ImGui::PopStyleColor();
        if (line.fix)
            ImGui::TextWrapped("%s", port_tr(line.fix));
        for (size_t i = 0; i < line.links.size(); i++) {
            if (i)
                ImGui::SameLine();
            ImGui::TextLinkOpenURL(line.links[i].label, line.links[i].url);
        }
        ImGui::PopID();
    }

    void draw_system_check() {
        if (ImGui::CollapsingHeader(port_tr("System check"))) {
            check_line(windows, 0);
            if (!vulkan_ready)
                ImGui::TextDisabled("%s", port_tr("Checking Vulkan 1.3..."));
            else
                for (size_t i = 0; i < vulkan.size(); i++)
                    check_line(vulkan[i], 3 + static_cast<int>(i));
            check_line(space, 1);
            check_line(folder, 2);
        }
    }

    void draw_banner() {
        const auto pos = ImGui::GetWindowPos(), size = ImGui::GetWindowSize();
        const ImVec2 end(pos.x + size.x, pos.y + size.y);
        auto *dl = ImGui::GetWindowDrawList();
        if (banner) {
            const float width = size.y * banner->w / banner->h;
            dl->AddImage((ImTextureID)(intptr_t)banner, {end.x-width,pos.y},end);
            const auto left = IM_COL32(15,25,39,255), right = IM_COL32(15,25,39,0);
            dl->AddRectFilledMultiColor({end.x-width,pos.y},{end.x-width*.55f,end.y},left,right,right,left);
        }
        dl->AddRectFilled(pos,{pos.x+4,end.y},IM_COL32(255,158,44,255));
    }

    void game_panel(const Game &game) {
        constexpr float height = 188.f;
        if (ImGui::BeginChild(game.info.arg, {0, height}, ImGuiChildFlags_Borders,
                              ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse)) {
            draw_banner();
            ImGui::SetCursorPosY(28.f);
            ImGui::PushFont(display, 29.f);
            if (!game.installed)
                ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
            ImGui::TextUnformatted(port_tr(game.info.title));
            if (!game.installed)
                ImGui::PopStyleColor();
            ImGui::PopFont();

            ImGui::SetCursorPosY(height - 98.f);
            ImGui::BeginDisabled(picker || job);
            ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(22,20,17,255));
            ImGui::PushStyleColor(ImGuiCol_Button, IM_COL32(255,158,44,255));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, IM_COL32(255,194,88,255));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, IM_COL32(231,121,23,255));
            if (ImGui::Button(port_tr(game.installed ? "Play" : "Install"), {140.f, 36.f})) {
                if (game.installed) play(game);
                else select_image(game.info);
            }
            ImGui::PopStyleColor(4);
            ImGui::EndDisabled();
            if (game.installed) {
                ImGui::SameLine();
                ImGui::BeginDisabled(picker || job);
                if (ImGui::Button(port_tr("Import save (.gci)"), {196.f, 36.f}))
                    select_save();
                ImGui::EndDisabled();
                ImGui::SameLine();
                // A reinstall publishes next to the launcher, not to custom data_dir.
                const bool uses_custom_dir = !settings[DataDir].empty() && !game.use_local_data &&
                    custom_location(game);
                ImGui::BeginDisabled(picker || job || uses_custom_dir);
                if (ImGui::Button(port_tr("Reinstall"), {100.f, 36.f}))
                    select_image(game.info);
                if (uses_custom_dir && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
                    ImGui::SetTooltip("%s", port_tr("VS III uses a custom data_dir. Reinstall is only for the local data-vs3 folder."));
                ImGui::EndDisabled();
            } else {
                ImGui::SameLine();
                ImGui::TextDisabled("%s", port_tr("Not installed"));
            }
            const auto summary = std::string(settings.renderer_name()) + " / GPU T&L: " +
                                 (settings.enabled(GpuTl) ? port_tr("On") : port_tr("Off"));
            ImGui::BeginDisabled(picker || job);
            if (ImGui::TextLink(summary.c_str()))
                open_settings();
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", port_tr("Open Settings"));
            ImGui::EndDisabled();
        }
        ImGui::EndChild();
    }

    // Battle Legends supplies the optional campaign inside VS III.
    void content_panel(const Game &game) {
        if (ImGui::BeginChild(game.info.arg, {0.f, 0.f}, ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY,
                              ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse)) {
            ImGui::PushFont(display, 20.f);
            ImGui::TextUnformatted(port_tr("BATTLE LEGENDS CAMPAIGN"));
            ImGui::PopFont();
            ImGui::TextWrapped("%s", port_tr("Open Mission Mode in VS III to play the Battle Legends story. Requires Battle Legends or Japanese VS II data."));
            const bool external = games[1].installed && custom_location(game);
            ImGui::BeginDisabled(picker || job || external);
            if (ImGui::Button(game.installed ? port_tr("Reinstall") : port_tr("Select disc image"), {game.installed ? 100.f : 160.f, 32.f}))
                select_image(game.info);
            if (external && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
                ImGui::SetTooltip("%s", port_tr("VS III uses a data folder outside the launcher directory. Place or update data-pc beside VS III's data folder, or install VS III locally."));
            ImGui::EndDisabled();
            ImGui::SameLine();
            if (game.installed)
                ImGui::TextColored({.48f, .91f, .58f, 1.f}, "%s", port_tr("Installed"));
            else
                ImGui::TextColored({1.f, .80f, .38f, 1.f}, "%s", port_tr("Not installed"));
        }
        ImGui::EndChild();
    }

    void draw_settings() {
        ImGui::PushFont(display, 29.f);
        ImGui::TextUnformatted(port_tr("SETTINGS"));
        ImGui::PopFont();
        ImGui::SameLine();
        ImGui::BeginDisabled(picker != nullptr);
        if (ImGui::Button(port_tr("Back to Play"))) {
            if (!settings_changed(draft, settings))
                show_settings = false;
            else
                ImGui::OpenPopup(port_tr("Discard settings changes?"));
        }
        ImGui::EndDisabled();

        const float footer = ImGui::GetFrameHeightWithSpacing() + 2 * ImGui::GetTextLineHeightWithSpacing();
        if (ImGui::BeginChild("Settings contents", {0.f, -footer})) {
            ImGui::BeginDisabled(picker != nullptr);
            draw_settings_tabs(draft,
                [&](Setting key) { browse_folder(key); },
                [&](Setting key) {
                    const auto path = resolve_folder(key);
                    settings_message = !path.empty() && port_config_is_dir(path.c_str()) && open_path(path)
                        ? "" : (path.empty() ? "No folder is configured." : "Could not open folder: " + path);
                });
            ImGui::EndDisabled();
        }
        ImGui::EndChild();

        ImGui::BeginDisabled(picker != nullptr);
        ImGui::BeginDisabled(!settings_changed(draft, settings));
        if (ImGui::Button(port_tr("Apply"))) {
            settings_message = apply_settings(ini, settings, draft);
            if (settings_message.empty()) {
                refresh_installs();
                draft = settings;
                settings_message = port_tr("Settings saved. They take effect the next time the game starts.");
            }
        }
        ImGui::SameLine();
        if (ImGui::Button(port_tr("Revert"))) {
            refresh_installs();
            draft = settings;
            settings_message = port_tr("Changes reverted.");
        }
        ImGui::EndDisabled();
        ImGui::SameLine();
        if (ImGui::Button(port_tr("Restore defaults"))) {
            const auto defaults = default_settings();
            draft.values = defaults.values;
            port_locale_set(draft[UiLanguage].c_str());
            draft.debug_menu = defaults.debug_menu;
            draft.launch_options = defaults.launch_options;
            settings_message = port_tr("Defaults loaded. Select Apply to save them; bindings are unchanged.");
        }
        ImGui::EndDisabled();
        if (!settings_message.empty())
            ImGui::TextWrapped("%s", settings_message.c_str());
        if (ImGui::BeginPopupModal(port_tr("Discard settings changes?"), nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::TextUnformatted(port_tr("Your changes have not been applied."));
            if (ImGui::Button(port_tr("Keep editing")))
                ImGui::CloseCurrentPopup();
            ImGui::SameLine();
            if (ImGui::Button(port_tr("Discard changes"))) {
                show_settings = false;
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }
    }

    void draw_play(const ImGuiViewport *viewport) {
        ImGui::PushFont(display, 30.f);
        ImGui::TextUnformatted("ZOIDS PC");
        ImGui::PopFont();
        ImGui::SameLine();
        ImGui::TextDisabled(ZOIDS_LAUNCHER_VERSION);
        ImGui::SameLine();
        ImGui::BeginDisabled(picker || job);
        updater.draw_button();
        ImGui::EndDisabled();
        ImGui::SameLine(ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x - 246.f);
        ImGui::BeginDisabled(picker || job);
        if (ImGui::Button(port_tr("Setup wizard"), {138.f, 0.f})) open_setup();
        ImGui::SameLine();
        if (ImGui::Button(port_tr("Settings"), {96.f, 0.f}))
            open_settings();
        ImGui::EndDisabled();

        game_panel(games[1]);
        content_panel(games[0]);
        draw_system_check();
        ImGui::AlignTextToFramePadding();
        if (ImGui::TextLink(port_tr("Read me")))
            open_local(base + "LEEME.txt");
        ImGui::SameLine();
        if (ImGui::TextLink(port_tr("Licenses")))
            open_local(base + "licenses");
        ImGui::SameLine();
        ImGui::BeginDisabled(picker || job);
        if (ImGui::Button("Mod Workshop")) workshop.open(base, ini);
        ImGui::EndDisabled();

        ImGui::SameLine(ImGui::GetWindowWidth() - ImGui::GetStyle().WindowPadding.x - 170.f);
        ImGui::BeginDisabled(picker || job);
        ImGui::PushStyleColor(ImGuiCol_Button, IM_COL32(124,38,49,255));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, IM_COL32(196,49,62,255));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, IM_COL32(154,30,45,255));
        if (ImGui::Button(port_tr("Report a bug"),{170,0})) open_report();
        ImGui::PopStyleColor(3);
        ImGui::EndDisabled();
        install_dialog(viewport);
        import_dialog(viewport);

        if (show_notice) {
            ImGui::OpenPopup(port_tr("Game status"));
            show_notice = false;
        }
        ImGui::SetNextWindowPos(viewport->GetCenter(), ImGuiCond_Appearing, {.5f, .5f});
        if (ImGui::BeginPopupModal(port_tr("Game status"), nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::TextUnformatted(game_crashed ? port_tr("The game closed unexpectedly.") : port_tr("Could not start the game."));
            ImGui::TextUnformatted(notice_detail.c_str());
            if (game_crashed && game_exit.new_hang)
                ImGui::TextUnformatted(port_tr("zoids_hang.txt was updated during this launch."));
            ImGui::TextUnformatted(port_tr("Would you like to report this problem?"));
            if (ImGui::Button(port_tr("Report a bug"))) {
                open_report(&game_exit);
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button(port_tr("Open log folder"))) folder_error = !open_path(base);
            ImGui::SameLine();
            if (ImGui::Button(port_tr("Close"))) {
                done = report_only;
                ImGui::CloseCurrentPopup();
            }
            if (folder_error)
                ImGui::TextUnformatted(port_tr("Could not open the log folder."));
            ImGui::EndPopup();
        }
    }

    void open_report(const GameExit *failure = nullptr) {
        // Reports from Config may only use the current session's captured log.
        bool have_log = true;
        if (failure) have_log = !failure->launch_failed && game_run.has_log();
        else if (report_only) {
            const char *capture = SDL_getenv("ZOIDS_LOG_CAPTURED");
            have_log = capture && !SDL_strcmp(capture,"1");
        }
        bug.begin(base, ini, failure, have_log);
        reporting = true;
    }

    void draw_report() {
        ImGui::BeginDisabled(picker != nullptr);
        const auto action = bug.draw(windows, vulkan_ready ? &vulkan : nullptr);
        ImGui::EndDisabled();
        if (action == bugs::Action::Back) {
            reporting = false;
            done = report_only;
            return;
        }
        if (action == bugs::Action::None) return;
        report_pick = action;
        picker = std::make_shared<Picker>();
        auto *callback = new std::shared_ptr<Picker>(picker);
        static const SDL_DialogFileFilter zip[] = {{"ZIP","zip"}};
        static const SDL_DialogFileFilter images[] = {{"PNG / JPG / BMP","png;jpg;jpeg;bmp"}};
        static const SDL_DialogFileFilter saves[] = {{"Zoids PC","sav;gci;tea"}};
        if (action == bugs::Action::Export)
            SDL_ShowSaveFileDialog(Picker::selected,callback,window,zip,1,"ZoidsPC-report.zip");
        else
            SDL_ShowOpenFileDialog(Picker::selected,callback,window,
                action == bugs::Action::Image ? images : saves,1,nullptr,false);
    }

    void draw() {
        const auto *viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(viewport->Pos);
        ImGui::SetNextWindowSize(viewport->Size);
        ImGui::Begin("Launcher", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                     ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
        if (updater.busy())
            updater.draw_progress();
        else if (reporting)
            draw_report();
        else if (setup.active())
            draw_setup();
        else if (show_settings) {
            draw_settings();
            if (!show_settings) port_locale_set(settings[UiLanguage].c_str());
        }
        else if (workshop.active())
            workshop.draw();
        else
            draw_play(viewport);
        ImGui::End();
    }
};

int run(SDL_Window *window, SDL_Renderer *renderer, const char *base, const std::string &ini, bool show_settings, bool report_only, const std::string &language, DWORD crash_code, int update_result)
{
    port_locale_init_ui();
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    auto &io = ImGui::GetIO();
    io.IniFilename = io.LogFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.Fonts->Flags |= ImFontAtlasFlags_NoPowerOfTwoHeight;
    imk::apply_widget_style();
    auto &style = ImGui::GetStyle();
    style.WindowPadding = {24.f, 24.f};
    style.ItemSpacing = {12.f, 10.f};
    style.ChildRounding = style.FrameRounding = 4.f;
    style.Colors[ImGuiCol_WindowBg] = {0.035f,0.055f,0.083f,1};
    style.Colors[ImGuiCol_ChildBg] = {0.059f,0.098f,0.153f,1};
    style.Colors[ImGuiCol_Border] = {0.16f,0.24f,0.32f,1};
    style.Colors[ImGuiCol_Button] = {0.13f,0.21f,0.30f,1};
    style.Colors[ImGuiCol_ButtonHovered] = {0.17f,0.36f,0.47f,1};
    style.Colors[ImGuiCol_ButtonActive] = {0.10f,0.29f,0.40f,1};
    style.Colors[ImGuiCol_Header] = {0.10f,0.16f,0.23f,1};
    style.Colors[ImGuiCol_TextLink] = {0.40f,0.82f,0.96f,1};
    style.Colors[ImGuiCol_TextDisabled] = {0.56f,0.66f,0.74f,1};
    style.FramePadding = {10.f, 5.f};
    style.FontSizeBase = 16.f;

    const imk::FontFiles fonts(std::string(base) + "ui/");
    // Missing packaged fonts should not prevent the launcher from opening.
    const bool have_noto = is_file(fonts.noto);
    ImFont *display = is_file(fonts.orbitron) ? fonts.display(io.Fonts) : nullptr;
    if (!display)
        display = io.Fonts->AddFontDefault();
    else if (have_noto)
        fonts.display_fallback(io.Fonts);
    ImFont *body = is_file(fonts.wdxl) && have_noto
        ? fonts.body(io.Fonts, 36.f) : nullptr;
    io.FontDefault = body ? body : display;

    const bool platform_ready = ImGui_ImplSDL3_InitForSDLRenderer(window, renderer);
    const bool renderer_ready = platform_ready && ImGui_ImplSDLRenderer3_Init(renderer);
    if (renderer_ready) {
        Launcher launcher(window, base, ini, display);
        const bool first_run = !is_file(launcher.ini);
        launcher.refresh_installs();
        if (!report_only) {
            launcher.updater.initialize(update_result, ini);
            if (auto *image = SDL_LoadPNG((launcher.base + "ui/launcher.png").c_str())) {
                launcher.banner = SDL_CreateTextureFromSurface(renderer, image);
                SDL_DestroySurface(image);
            }
        }
        if (report_only) {
            if (!language.empty()) port_locale_set(language.c_str());
            launcher.report_only = true;
            if (crash_code) {
                launcher.game_exit.code = crash_code;
                launcher.report(true,port_tr("Exit code"),crash_code);
            } else launcher.open_report();
        } else if (show_settings)
            launcher.open_settings();
        else if (start_workshop)
            launcher.workshop.open(launcher.base, launcher.ini);
        else if (first_run || !launcher.games[1].installed)
            launcher.open_setup();
        bool quit = false;
        auto handle_event = [&](const SDL_Event &event) {
            ImGui_ImplSDL3_ProcessEvent(&event);
            if (event.type == SDL_EVENT_QUIT || event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
                if (launcher.updater.busy()) launcher.updater.cancel();
                else quit = true;
            }
            if (event.type == SDL_EVENT_WINDOW_FOCUS_GAINED && !launcher.reporting && !launcher.show_settings && !launcher.setup.active() &&
                !launcher.game_run.running() && !launcher.job)
                launcher.refresh_installs();
        };
        const bool vsync = SDL_SetRenderVSync(renderer, 1);
        // Bring the launcher forward once after startup checks, without pinning it above other apps.
        SDL_RaiseWindow(window);
        while (!quit && !launcher.done) {
            SDL_Event event;
            if ((launcher.game_run.running() || (SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED)) &&
                SDL_WaitEventTimeout(&event, 100))
                handle_event(event);
            while (SDL_PollEvent(&event))
                handle_event(event);
            if (quit || launcher.updater.poll())
                break;
            launcher.check_process();
            launcher.check_install();
            if (launcher.game_run.running() || (SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED))
                continue;

            ImGui_ImplSDLRenderer3_NewFrame();
            ImGui_ImplSDL3_NewFrame();
            ImGui::NewFrame();
            launcher.draw();
            ImGui::Render();
            if (!launcher.game_run.running()) {
                SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
                SDL_RenderClear(renderer);
                ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer);
                SDL_RenderPresent(renderer);
                if (!vsync)
                    SDL_Delay(16);
            }
        }
        ImGui_ImplSDLRenderer3_Shutdown();
    }
    if (platform_ready)
        ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
    if (!renderer_ready)
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, window_title, "Could not initialize Dear ImGui.", window);
    return renderer_ready ? 0 : 1;
}

// Exercise the same disc check, child process and staged publish without a window or shortcuts.
int install_test(int argc, char **argv)
{
    const char *image = argv[2];
    std::string base = argv[3];
    const char *exe_dir = SDL_GetBasePath();
    if (!exe_dir || !port_config_is_absolute(image) || !port_config_is_absolute(base.c_str()) ||
        !port_config_is_dir(base.c_str())) {
        std::fprintf(stderr, "--install-test needs an absolute image path and an existing absolute scratch directory.\n");
        return 1;
    }
    if (base.back() != '/' && base.back() != '\\')
        base += '\\';
    const auto ini = base + PORT_CONFIG_FILENAME;
    const auto disc = inspect_disc(image);
    if (!disc.error.empty()) {
        std::fprintf(stderr, "%s\n", disc.error.c_str());
        return 1;
    }
    InstallJob job;
    job.base = base;
    job.extractor = std::string(exe_dir) + "zoids_extract.exe";
    job.image = image;
    job.game = disc.game;
    for (int i = 4; i < argc; i++) {
        const std::string arg = argv[i];
        if (arg == "--game" && i + 1 < argc) {
            const std::string name = argv[++i];
            job.game = name == "bl" ? &install_games[0] : name == "vs3" ? &install_games[1] : nullptr;
        } else if (arg == "--patch" && i + 1 < argc && port_config_is_absolute(argv[i + 1])) {
            job.patch = argv[++i];
        } else {
            std::fprintf(stderr, "Unexpected installer test argument: %s\n", argv[i]);
            return 1;
        }
    }
    if (!job.game) {
        std::fprintf(stderr, "Specify --game bl|vs3 for converted images.\n");
        return 1;
    }
    const auto target = base + job.game->folder;
    if (install_destination(target) != Destination::Missing) {
        std::fprintf(stderr, "--install-test will not replace existing data.\n");
        return 1;
    }
    if (disc.needs_conversion || (!job.patch.empty() && disc.ciso))
        job.dolphin = detect_and_remember_dolphin(exe_dir, ini, read_settings(ini).dolphin);
    std::fprintf(stderr, "%s, input %llu bytes\n", job.game->title, static_cast<unsigned long long>(disc.size));
    job.run();
    std::fprintf(stderr, "%s\nLog: %s\n", job.message.c_str(), job.log.c_str());
    return job.success ? 0 : 1;
}

int selftest_child(const std::string &mode)
{
    if (mode == "exit") {
        // More than 200 lines and more than one tail-reader block.
        for (int i = 1; i <= 205; i++)
            std::fprintf(stderr, "launcher self-test line %03d: simulated game stderr\n", i);
        std::fprintf(stderr, "private C:\\Users\\Example\\game\nprivate 192.168.0.1\nprivate name = example\nprivate user=demo\n");
        return 23;
    }
    if (mode == "hang") {
        const char marker[] = "simulated watchdog dump\n";
        SDL_Delay(50); // Ensure a distinguishable file timestamp.
        return SDL_SaveFile("zoids_hang.txt", marker, sizeof marker - 1) ? 0 : 1;
    }
    return 0;
}

int selftest(const std::string &ini)
{
    const char *exe_dir = SDL_GetBasePath();
    const auto slash = ini.find_last_of("/\\");
    if (!exe_dir || slash == std::string::npos || !is_file(ini))
        return 1;
    const auto base = ini.substr(0, slash + 1);
    std::error_code error;
    if (std::filesystem::equivalent(wide_path(base), wide_path(exe_dir), error) || error)
        return 1; // Run only against a copied INI, never the installed one.
    const auto saved = read_settings(ini);
    auto draft = saved;
    draft[Renderer] = std::string(saved.renderer_name()) == "Vulkan" ? "sdlgpu" : "vulkan";
    draft[DataDir] = "invalid;path";
    if (apply_settings(ini, saved, draft).empty() || read_settings(ini).values != saved.values)
        return 2;
    draft[DataDir] = saved[DataDir];
    draft[HdTextures] = saved.enabled(HdTextures) ? "0" : "1";
    if (!apply_settings(ini, saved, draft).empty() || read_settings(ini).values != draft.values)
        return 3;

    const auto windows = check_windows();
    const auto vulkan = check_vulkan();
    const auto exe = std::string(exe_dir) + "zoids_launcher.exe";
    GameRun run;
    GameExit result;
    auto launch = [&](const char *mode) {
        return run.start(base, exe, {"--selftest-child", mode}, false) == ERROR_SUCCESS && run.finish(result, 10000);
    };
    if (!launch("exit") || !result.crashed() || result.code != 23 || result.new_hang)
        return 4;
    bugs::Report report;
    report.begin(base,ini,&result,run.has_log());
    const auto crash = report.summary(windows,vulkan) + report.tail;
    const auto url = report.issue_url("# ? & \xc3\xb1");
    if (crash.find("private") != std::string::npos ||
        url.find("&body=%23%20%3F%20%26%20%C3%B1") == std::string::npos ||
        url.find("simulated") != std::string::npos) return 10;
    if (!report.write_zip(base+"test-report.zip", report.summary(windows,vulkan))) return 9;
    if (!SDL_SaveFile((base + "crash-report.txt").c_str(), crash.data(), crash.size()) ||
        crash.find("line 005:") != std::string::npos || crash.find("line 006:") == std::string::npos ||
        crash.find("line 205:") == std::string::npos || crash.find("Exit code: 23") == std::string::npos ||
        crash.find("[video]") == std::string::npos)
        return 5;
    if (!launch("hang") || !result.crashed() || result.code || !result.new_hang)
        return 6;
    report.begin(base,ini,&result,run.has_log());
    const auto hang = report.summary(windows,vulkan) + report.tail;
    if (!SDL_SaveFile((base + "hang-report.txt").c_str(), hang.data(), hang.size()) ||
        hang.find("simulated watchdog dump") == std::string::npos ||
        hang.find("zoids_hang.txt was updated") == std::string::npos)
        return 7;
    if (!launch("clean") || result.crashed())
        return 8; // The old marker must not turn a clean exit into a crash.
    return 0;
}
} // namespace

int main(int argc, char **argv)
{
    if (argc == 4 && !SDL_strcmp(argv[1], "--validate-mods"))
        return Workshop::validate(argv[2], argv[3]);
    if (argc == 3 && (!SDL_strcmp(argv[1], "--workshop-test") || !SDL_strcmp(argv[1], "--workshop-online-test")))
        return Workshop::test(argv[2], !SDL_strcmp(argv[1], "--workshop-online-test"));
    if (argc >= 4 && SDL_strcmp(argv[1], "--install-test") == 0)
        return install_test(argc, argv);
    if (argc == 3 && !SDL_strcmp(argv[1], "--selftest-child"))
        return selftest_child(argv[2]);
    bool show_settings = false, run_selftest = false, report_only = false;
    std::string language;
    DWORD crash_code = 0;
    int update_result = 0;
    std::string ini;
    for (int i = 1; i < argc; i++) {
        const std::string arg = argv[i];
        if (arg == "--ini") {
            if (++i == argc) return 1;
            ini = argv[i];
            if (!port_config_is_absolute(ini.c_str())) {
                if (!report_only) return 1;
                char *cwd = SDL_GetCurrentDirectory();
                if (!cwd) return 1;
                ini = cwd + ini;
                SDL_free(cwd);
            }
        } else if (arg == "--report")
            report_only = true;
        else if (arg == "--crash" && i+1 < argc)
            crash_code = SDL_strtoul(argv[++i],nullptr,10);
        else if (arg == "--language" && i+1 < argc)
            language = argv[++i];
        else if (arg == "--updated" || arg == "--update-failed")
            update_result = arg == "--updated" ? 1 : -1;
        else if (arg == "--workshop")
            start_workshop = true;
        else if (arg == "--settings")
            show_settings = true;
        else if (arg == "--selftest")
            run_selftest = true;
    }
    if (run_selftest)
        return ini.empty() ? 1 : selftest(ini);
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, window_title, SDL_GetError(), nullptr);
        return 1;
    }
    const char *base = SDL_GetBasePath();
    SDL_Window *window = SDL_CreateWindow(window_title, 800, 520, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    // Never select the Vulkan or SDL_GPU renderer. Software still works without a GPU driver.
    SDL_Renderer *renderer = window ? SDL_CreateRenderer(window, "direct3d11,direct3d,software") : nullptr;
    int result = 1;
    if (base && renderer) {
        SDL_SetWindowMinimumSize(window, 660, 420);
        result = run(window, renderer, base, ini, show_settings, report_only, language, crash_code, update_result);
    } else {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, window_title, SDL_GetError(), window);
    }
    if (renderer)
        SDL_DestroyRenderer(renderer);
    if (window)
        SDL_DestroyWindow(window);
    SDL_Quit();
    return result;
}
