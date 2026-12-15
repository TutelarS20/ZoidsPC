#include "updater.h"
#include "imgui.h"
#include "localization.h"
#include <algorithm>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

Updater::~Updater()
{
    if (process) SDL_DestroyProcess(process);
}

void Updater::initialize(int result, const std::string &config)
{
    ini = config;
    if (result < 0) state = State::Failed;
    else if (result > 0) state = State::Updated;
    else start(false);
}

void Updater::start(bool download)
{
    const auto helper = std::string(SDL_GetBasePath()) + "zoids_update.exe";
    const char *args[] = {helper.c_str(), download ? "--prepare" : "--check",
                          "v" ZOIDS_LAUNCHER_VERSION, download ? version.c_str() : nullptr, nullptr};
    output.clear();
    ready.clear();
    progress = 0;
    canceling = false;
    process = SDL_CreateProcess(args, true);
    if (!process) state = State::Failed;
    else state = download ? State::Downloading : State::Checking;
}

void Updater::read_output()
{
    auto *stream = SDL_GetProcessOutput(process);
    char buf[1024];
    while (stream) {
        size_t n = SDL_ReadIO(stream, buf, sizeof buf);
        if (!n) break;
        output.append(buf, n);
    }
    for (size_t end; (end = output.find('\n')) != std::string::npos;) {
        auto line = output.substr(0, end);
        output.erase(0, end + 1);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.rfind("PROGRESS ", 0) == 0)
            progress = std::clamp(SDL_atoi(line.c_str()+9), 0, 100);
        else if (line.rfind("READY ", 0) == 0) ready = line.substr(6);
        else if (line.rfind("AVAILABLE ", 0) == 0) version = line.substr(10);
        else if (line == "CURRENT") version.clear();
    }
}

bool Updater::apply()
{
    if (ready.size() != 32 || ready.find_first_not_of("0123456789abcdef") != std::string::npos)
        return false;
    const auto exe = std::string(SDL_GetBasePath()) + ".zoids-update-" + ready + "\\apply.exe";
    const auto pid = std::to_string(GetCurrentProcessId());
    const char *args[] = {exe.c_str(), "--apply", pid.c_str(), ini.empty() ? nullptr : ini.c_str(), nullptr};
    auto *worker = SDL_CreateProcess(args, false);
    if (!worker) return false;
    SDL_DestroyProcess(worker);
    return true;
}

// Only request launcher shutdown after the complete package has been verified.
bool Updater::poll()
{
    if (!process) return false;
    read_output();
    int code = 1;
    if (!SDL_WaitProcess(process, false, &code)) return false;
    read_output();
    SDL_DestroyProcess(process);
    process = nullptr;
    if (busy()) {
        if (!code && apply()) return true;
        state = code == 2 ? State::Available : State::Failed;
    } else if (code) state = State::Offline;
    else state = version.empty() ? State::Current : State::Available;
    return false;
}

void Updater::draw_button()
{
    if (state == State::Idle) return;
    if (state == State::Checking) {
        ImGui::TextDisabled("%s", port_tr("Checking for updates..."));
        return;
    }
    if (state == State::Available) {
        const std::string label = std::string(port_tr("Update")) + " " + version;
        if (ImGui::Button(label.c_str())) start(true);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s",port_tr("Download, verify and restart the launcher."));
        return;
    }
    const char *label = state == State::Failed ? "Update failed. Retry" :
                        state == State::Offline ? "Check for updates" :
                        state == State::Updated ? "Update installed" : "Up to date";
    if (ImGui::TextLink(port_tr(label))) start(false);
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s",port_tr(state == State::Failed ?
            "Close the game and check the connection and folder permissions." : "Check for updates"));
}

void Updater::cancel()
{
    if (!busy() || canceling || progress >= 100) return;
    if (auto *input = SDL_GetProcessInput(process)) {
        canceling = SDL_WriteIO(input, "cancel\n", 7) == 7;
        SDL_FlushIO(input);
    }
}

void Updater::draw_progress()
{
    ImGui::TextUnformatted("ZOIDS PC");
    ImGui::Separator();
    ImGui::Text("%s %s", port_tr("Updating to"), version.c_str());
    ImGui::ProgressBar(progress/100.f, {-1.f,0});
    ImGui::TextWrapped("%s", port_tr("Verifying the download before restarting. Your saves and settings stay in place."));
    ImGui::BeginDisabled(canceling || progress >= 100);
    if (ImGui::Button(port_tr(canceling ? "Canceling..." : "Cancel"))) cancel();
    ImGui::EndDisabled();
}
