#include "localization.h"
#include "setup.h"
#include "config_file.h"
#include "port_game.h"
#include "dolphin_tool.h"
#include "imgui.h"
#include <SDL3/SDL.h>

namespace {
struct Runtime { const char *key, *title, *description, *source; };
constexpr Runtime runtimes[] = {
    {"fsr", "AMD FSR + Frame Generation", "FidelityFX 1.1.4    /    471 MB", "https://github.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK/releases/tag/v1.1.4"},
    {"xess", "Intel XeSS", "XeSS 2.1.1    /    92 MB", "https://github.com/intel/xess/releases/tag/v2.1.1"},
    {"dlss", "NVIDIA DLSS", "Streamline 2.14.16    /    276 MB    /    RTX", "https://github.com/NVIDIA-RTX/Streamline/releases/tag/v2.14.16"}
};
}

void SetupWizard::open(const std::string &exe, const std::string &location, const Settings &settings)
{
    *this = {};
    base = exe;
    folder = location;
    original = startup = settings;
    dolphin = find_dolphin_tool(base, settings.dolphin);
    page = Page::Language;
}

void SetupWizard::picked(const std::string &path, const std::string &failure)
{
    const Pick kind = input;
    input = Pick::None;
    error = failure;
    if (path.empty()) return;
    if (kind == Pick::Existing) {
        if (!installed_data(path) || port_config_detect_game(path.c_str()) != PORT_GAME_VS3) {
            error = port_tr("Select the extracted VS III folder containing menu and etc/n_Zoid.dat.");
            return;
        }
        existing = true;
        startup[DataDir] = path;
        const auto end = path.find_last_not_of("/\\");
        folder = path.substr(0, path.find_last_of("/\\", end) + 1);
        image[1].clear();
        patch.clear();
    } else if (kind == Pick::Folder) {
        existing = false;
        startup[DataDir] = original[DataDir];
        folder = path;
        if (folder.back() != '\\' && folder.back() != '/') folder += '\\';
    } else if (kind == Pick::Dolphin) {
        dolphin = resolve_dolphin_tool(path);
        if (dolphin.empty()) error = port_tr("DolphinTool.exe not found. Select it from your Dolphin installation.");
    } else if (kind == Pick::Patch) {
        patch = path;
    } else {
        const int i = kind == Pick::VS3 ? 1 : 0;
        auto disc = inspect_disc(path);
        if (!disc.error.empty()) { error = disc.error; return; }
        if (!disc.needs_conversion && disc.game != &install_games[i]) {
            error = std::string(port_tr("Choose")) + " " + port_tr(install_games[i].disc_ids);
            return;
        }
        if (i) patch.clear();
        image[i] = path;
        disc_info[i] = disc;
    }
}

void draw_patch_source()
{
    ImGui::TextLinkOpenURL(port_tr("Get the English patch by Traceytrace"),
                           "https://www.romhacking.net/translations/6799/");
}

bool SetupWizard::requires_converter() const
{
    return (!image[0].empty() && disc_info[0].needs_conversion) ||
           (!image[1].empty() && (disc_info[1].needs_conversion || (disc_info[1].ciso && !patch.empty())));
}

void SetupWizard::discs()
{
    auto row = [&](Pick id, const char *label, std::string &path, const char *hint, bool removable) {
        ImGui::PushID(label);
        if (ImGui::Button(label, {174, 0})) input = id;
        if (!path.empty() && removable) {
            ImGui::SameLine();
            if (ImGui::SmallButton(port_tr("Clear"))) {
                path.clear();
                error.clear();
                if (id == Pick::VS3) patch.clear();
            }
        }
        ImGui::SameLine();
        ImGui::TextWrapped("%s", path.empty() ? hint : path.c_str());
        ImGui::PopID();
    };
    ImGui::TextWrapped("%s", port_tr("RVZ, NKit and CISO with an English patch require DolphinTool. ISO, GCM and unpatched CISO work directly."));
    ImGui::Spacing();
    row(Pick::Folder, port_tr("Data folder"), folder, "", false);
    if (ImGui::Button(port_tr("Use existing data-vs3"))) input = Pick::Existing;
    if (existing) {
        ImGui::SameLine();
        if (ImGui::SmallButton(port_tr("Clear"))) {
            existing = false;
            startup[DataDir] = original[DataDir];
        } else ImGui::TextWrapped("%s", startup[DataDir].c_str());
    } else row(Pick::VS3, port_tr("VS III disc"), image[1], port_tr("Japanese disc (GZVJ)"), true);
    draw_patch_source();
    if (existing)
        ImGui::TextWrapped("%s", port_tr("The patch requires a clean Japanese disc. Use Reinstall for local data-vs3 or choose a new data folder."));
    if (!image[1].empty()) {
        row(Pick::Patch, port_tr("English patch"), patch, port_tr("Optional .rar, .zip or .xdelta for a clean Japanese disc"), true);
        ImGui::Checkbox(port_tr("Prepare Paint Workshop after extraction"), &paint);
    }
    row(Pick::BL, "Battle Legends", image[0], port_tr("Optional US disc or Japanese VS II"), true);
    row(Pick::Dolphin, "DolphinTool.exe", dolphin, requires_converter() ?
        port_tr("Required to continue. Select Dolphin.exe or DolphinTool.exe.") : port_tr("Optional disc converter"), false);
    if (dolphin.empty()) ImGui::TextLinkOpenURL(port_tr("Get Dolphin"), dolphin_download);
    ImGui::Spacing();
    ImGui::TextWrapped("%s", port_tr("Leave the discs blank to change settings or install graphics components only."));
}

void SetupWizard::graphics()
{
    ImGui::TextWrapped("%s", port_tr("Optional downloads from the original vendors. Native rendering and FXAA work without them. Choose the active upscaler later in CONFIG > Rendering."));
    for (int i = 0; i < IM_ARRAYSIZE(runtimes); ++i) {
        const auto &r = runtimes[i];
        ImGui::Spacing();
        ImGui::Checkbox(r.title, &selected[i]);
        ImGui::TextDisabled("%s", r.description);
        ImGui::SameLine();
        ImGui::PushID(i);
        ImGui::TextLinkOpenURL(port_tr("Official release"), r.source);
        ImGui::PopID();
    }
    ImGui::Spacing();
    ImGui::TextWrapped("%s", port_tr("Downloads are checked with SHA-256. Existing DLLs with different versions are left untouched. Hardware and driver support are required."));
}

bool SetupWizard::plan()
{
    tasks.clear();
    error.clear();
    for (int i : {1, 0}) {
        if (image[i].empty()) continue;
        const auto &game = install_games[i];
        if (install_destination(folder + game.folder) != Destination::Missing) {
            error = std::string(game.folder) + port_tr(" already exists or is inaccessible. Clear its disc or choose another folder.");
            return false;
        }
        tasks.push_back({i, nullptr, game.title});
    }
    if (!tasks.empty() && !can_write_install_folder(folder)) {
        error = port_tr("Choose a writable folder for the game data.");
        return false;
    }
    if (!existing && image[1].empty() && !image[0].empty() && !installed_data(folder + install_games[1].folder)) {
        error = port_tr("Select VS III or choose the folder containing data-vs3 first.");
        return false;
    }
    for (int i = 0; i < IM_ARRAYSIZE(runtimes); ++i)
        if (selected[i]) tasks.push_back({-1, runtimes[i].key, runtimes[i].title});
    if (existing || settings_changed(original, startup)) return true;
    if (tasks.empty()) error = port_tr("Select a disc, change a setting or choose a graphics component.");
    return !tasks.empty();
}

std::unique_ptr<InstallJob> SetupWizard::next()
{
    const auto &task = tasks.at(current);
    auto job = std::make_unique<InstallJob>();
    job->base = task.runtime ? base : folder;
    if (task.runtime) job->runtime = task.runtime;
    else {
        job->game = &install_games[task.game];
        job->image = image[task.game];
        job->extractor = base + "zoids_extract.exe";
        job->dolphin = dolphin;
        if (task.game) job->patch = patch;
        job->prepare_models = paint;
    }
    return job;
}

void SetupWizard::completed(bool success, const std::string &message, const std::string &log)
{
    result += std::string(port_tr(tasks[current].title)) + "\n" + message + "\n\n";
    last_log = log;
    ++current;
    if (!success || current == tasks.size()) page = Page::Finished;
}

SetupWizard::Pick SetupWizard::draw(bool pending, InstallJob *job, const std::string &ini)
{
    ImGui::TextUnformatted(port_tr("ZOIDS PC    /    INSTALLATION"));
    const char *titles[] = {"", "1    Language", "2    Game files", "3    Startup", "4    Graphics", "5    Review", "Installing", "Setup report"};
    ImGui::SeparatorText(port_tr(titles[static_cast<int>(page)]));
    ImGui::BeginDisabled(pending);
    ImGui::PushID(static_cast<int>(page));
    if (ImGui::BeginChild("Setup content", {0, -ImGui::GetFrameHeightWithSpacing()-8})) {
        switch (page) {
        case Page::Language:
            ImGui::TextUnformatted(port_tr("Choose a language for the launcher and the game."));
            ImGui::Spacing();
            draw_language_choices(startup);
            break;
        case Page::Discs: discs(); break;
        case Page::Startup:
            draw_startup_settings(startup);
            ImGui::Spacing();
            ImGui::TextWrapped("%s", port_tr("Vulkan enables upscaling and Frame Generation on supported hardware. Use SDL_GPU for compatibility."));
            ImGui::TextWrapped("%s", port_tr("You can change these options later in Settings > Launch options."));
            break;
        case Page::Graphics: graphics(); break;
        case Page::Review:
            ImGui::Text("%s: %s    %s: %s", port_tr("Renderer"), startup.renderer_name(), port_tr("Language"), port_locale_name());
            if (existing) ImGui::TextWrapped("%s", startup[DataDir].c_str());
            ImGui::Text("%s    %s: %s", startup.enabled(Fullscreen) ? port_tr("Fullscreen") : port_tr("Windowed"), port_tr("Opening movies"),
                        startup.enabled(SkipMovies) ? port_tr("Skip") : port_tr("Play"));
            if (!image[0].empty() || !image[1].empty()) ImGui::TextWrapped("%s: %s", port_tr("Game data"), folder.c_str());
            if (!image[1].empty()) ImGui::Text("Paint Workshop: %s", paint ? port_tr("Prepare") : port_tr("Skip"));
            for (const auto &t : tasks) {
                ImGui::BulletText("%s", port_tr(t.title));
                ImGui::TextWrapped("%s", t.runtime ? base.c_str() : image[t.game].c_str());
            }
            if (!patch.empty()) ImGui::TextWrapped("%s: %s", port_tr("Patch"), patch.c_str());
            ImGui::TextWrapped("%s", port_tr("Existing games will not be replaced. Optional downloads require an internet connection."));
            break;
        case Page::Running:
            ImGui::Text("%d / %d    %s", int(current+1), int(tasks.size()), port_tr(tasks[current].title));
            if (job) draw_install_progress(job);
            break;
        case Page::Finished:
            ImGui::TextWrapped("%s", result.c_str());
            if (!last_log.empty()) ImGui::TextWrapped("%s: %s", port_tr("Last log"), last_log.c_str());
            break;
        default: break;
        }
        if (!error.empty()) ImGui::TextWrapped("%s", error.c_str());
    }
    ImGui::EndChild();
    ImGui::PopID();
    if (page == Page::Finished) {
        if (ImGui::Button(port_tr("Back to launcher"))) page = Page::Closed;
    } else if (page != Page::Running) {
        if (ImGui::Button(port_tr("Cancel"))) page = Page::Closed;
        if (page != Page::Closed && page != Page::Language) {
            ImGui::SameLine();
            if (ImGui::Button(port_tr("Back"))) {
                page = page == Page::Review ? Page::Graphics :
                       page == Page::Graphics ? Page::Startup :
                       page == Page::Startup ? Page::Discs : Page::Language;
                error.clear();
            }
        }
        ImGui::SameLine();
        const bool required = page != Page::Language && requires_converter();
        ImGui::BeginDisabled(required && dolphin.empty());
        if (ImGui::Button(page == Page::Review ? (tasks.empty() ? port_tr("Save") : port_tr("Install")) : port_tr("Next"), {128, 0})) {
            if (required && resolve_dolphin_tool(dolphin).empty()) {
                dolphin.clear();
                page = Page::Discs;
                error = port_tr("DolphinTool.exe is no longer available. Select it again.");
            } else if (page == Page::Language) page = Page::Discs;
            else if (page == Page::Discs) { page = Page::Startup; error.clear(); }
            else if (page == Page::Startup) page = Page::Graphics;
            else if (page == Page::Graphics && plan()) page = Page::Review;
            else if (page == Page::Review) {
                error = apply_settings(ini, original, startup);
                if (error.empty()) {
                    if (settings_changed(original, startup) || existing) result = std::string(port_tr("Settings saved.")) + "\n\n";
                    page = tasks.empty() ? Page::Finished : Page::Running;
                }
            }
        }
        ImGui::EndDisabled();
    }
    ImGui::EndDisabled();
    return pending ? Pick::None : input;
}

void draw_install_progress(InstallJob *job)
{
    const float progress = job->progress.load();
    const auto phase = job->phase.load();
    const char *status = job->runtime.empty() ? port_tr("Preparing...") : port_tr("Downloading and verifying the official SDK...");
    if (phase == InstallJob::CancelRequested)
        status = port_tr("Canceling and removing partial data...");
    else if (phase == InstallJob::Finishing)
        status = port_tr("Finishing...");
    else if (phase == InstallJob::Painting)
        status = port_tr("Preparing Paint Workshop. This may take several minutes...");
    else if (phase == InstallJob::SkipPaint)
        status = port_tr("Finishing the current paint models...");
    else
        switch (job->step.load()) {
        case InstallJob::Converting: status = port_tr("Converting to ISO with DolphinTool..."); break;
        case InstallJob::ReadingPatch: status = port_tr("Extracting the English patch..."); break;
        case InstallJob::Patching: status = port_tr("Applying the English patch..."); break;
        case InstallJob::Unpacking: status = port_tr("Unpacking disc image..."); break;
        case InstallJob::ConvertingData: status = port_tr("Converting game data..."); break;
        default: break;
        }
    ImGui::TextWrapped("%s", status);
    ImGui::ProgressBar(progress, {-1.f, 0.f});
    ImGui::BeginDisabled(!job->runtime.empty() || (phase != InstallJob::Extracting && phase != InstallJob::Painting));
    if (ImGui::Button(phase == InstallJob::Painting ? port_tr("Skip paint preparation") : port_tr("Cancel")))
        job->cancel();
    ImGui::EndDisabled();
}
