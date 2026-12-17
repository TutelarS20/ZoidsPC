#include "bug_report.h"
#include "config_file.h"
#include "install.h"
#include "imgui.h"
#include "localization.h"
#include <algorithm>
#include <sstream>

namespace {
const char *const categories[] = {"Gameplay", "Crash", "Co-op", "Graphics", "Performance",
                                  "Interface", "Translation", "Launcher"};
std::string encode(const std::string &text) {
    constexpr char hex[] = "0123456789ABCDEF";
    std::string out;
    for (unsigned char c : text) {
        if (SDL_isalnum(c) || c == '-' || c == '.' || c == '_' || c == '~') out += char(c);
        else { out += '%'; out += hex[c >> 4]; out += hex[c & 15]; }
    }
    return out;
}

void video_setting(const char *key, const char *value, void *user) {
    // Never copy arbitrary INI sections, directories, command lines or mod settings.
    static const char *const keys[] = {
        "renderer","window_width","window_height","fullscreen","aspect","vsync","max_fps",
        "render_scale","frame_interpolation","fsr_frame_generation","upscaler","upscale_preset",
        "dlss_model","fsr_sharpness","anisotropy","gpu_tl","shadow_mode","shadow_map_size",
        "gtao","ssgi","post_fx","bloom","cloud_quality","volumetric_fog","volfog_steps","hud_palette"
    };
    for (auto k : keys) {
        if (SDL_strcasecmp(k,key)) continue;
        std::string v(value);
        if (v.size() <= 32 && v.find_first_not_of("0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_-. :") == std::string::npos &&
            std::count(v.begin(),v.end(),'.') <= 1)
            *static_cast<std::string *>(user) += std::string(k) + " = " + v + "\n";
        break;
    }
}

bool safe_line(const std::string &s) {
    if (s.empty() || s.size() > 512 || s.find_first_of("\\/@") != std::string::npos ||
        s.find("::") != std::string::npos || std::count(s.begin(),s.end(),':') > 4) return false;
    std::string compact;
    for (unsigned char c : s)
        if (!SDL_isspace(c)) compact += char(SDL_tolower(c));
    for (const char *word : {"name=", "name:", "nickname", "user=", "user:", "token", "password",
                             "secret", "auth", "ipv4", "address=", "connectto", "chat:", "chat="})
        if (compact.find(word) != std::string::npos) return false;
    for (const char *key : {"USERNAME","USERPROFILE"}) {
        const char *value = SDL_getenv(key);
        if (value && *value && SDL_strcasestr(s.c_str(),value)) return false;
    }
    int dots = 0;
    for (unsigned char c : s) {
        if (c == '.' && ++dots >= 3) return false;
        if (!SDL_isdigit(c) && c != '.') dots = 0;
        if (c < 32 && c != '\t') return false;
    }
    return true;
}

std::string log_tail(const std::string &file) {
    // Share with the launcher-owned stderr writer, even while the game is running.
    HANDLE input = CreateFileW(wide_path(file).c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                               nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (input == INVALID_HANDLE_VALUE) return {};
    LARGE_INTEGER size{};
    GetFileSizeEx(input,&size);
    constexpr DWORD limit = 256 * 1024;
    const bool truncated = size.QuadPart > limit;
    if (truncated) SetFilePointer(input,-LONG(limit),nullptr,FILE_END);
    std::string buffer(limit,'\0');
    DWORD bytes = 0;
    ReadFile(input,buffer.data(),limit,&bytes,nullptr);
    CloseHandle(input);
    buffer.resize(bytes);
    std::istringstream stream(buffer);
    std::string line, out;
    if (truncated) std::getline(stream,line);
    std::vector<std::string> lines;
    while (std::getline(stream,line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (safe_line(line)) lines.push_back(line);
    }
    for (size_t i = lines.size() > 200 ? lines.size()-200 : 0; i < lines.size(); ++i)
        out += lines[i] + "\n";
    return out;
}

std::string cpu_name() {
    char name[256]{};
    DWORD length = sizeof name;
    if (RegGetValueA(HKEY_LOCAL_MACHINE,"HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0",
                     "ProcessorNameString",RRF_RT_REG_SZ,nullptr,name,&length) == ERROR_SUCCESS) return name;
    return std::to_string(SDL_GetNumLogicalCPUCores()) + " logical cores";
}
}

namespace bugs {
void rotate_logs(const std::string &base) {
    auto path = [&](int i) { return wide_path(base + (i ? "zoids_last." + std::to_string(i) + ".log" : "zoids_last.log")); };
    if (GetFileAttributesW(path(0).c_str()) == INVALID_FILE_ATTRIBUTES) return;
    for (int i = 4; i > 0; --i)
        MoveFileExW(path(i-1).c_str(),path(i).c_str(),MOVEFILE_REPLACE_EXISTING);
}

void Report::begin(const std::string &base, const std::string &ini, const GameExit *failure, bool have_log) {
    *this = {};
    if (failure) {
        category = failure->launch_failed ? IM_ARRAYSIZE(categories)-1 : 1;
        SDL_strlcpy(title,port_tr(failure->launch_failed ? "Could not start the game." :
                                "The game closed unexpectedly."),sizeof title);
        char code[96];
        SDL_snprintf(code,sizeof code,"%s: %lu (0x%08lX)",port_tr(failure->error ? "Windows error" : "Exit code"),
                     failure->error ? failure->error : failure->code, failure->error ? failure->error : failure->code);
        exit_info = std::string(code) + "\n";
        if (failure->new_hang) {
            exit_info += std::string(port_tr("zoids_hang.txt was updated during this launch.")) + "\n";
            tail = log_tail(base+"zoids_hang.txt");
        }
    }
    port_ini_load_section(ini.c_str(),"[video]",video_setting,&video);
    if (have_log) tail += log_tail(base+"zoids_last.log");
    log = !tail.empty();
    graphics = !video.empty();
}

std::string Report::summary(const CheckLine &windows, const std::vector<CheckLine> &gpus) const {
    std::string body = std::string("Zoids PC " ZOIDS_LAUNCHER_VERSION " | ") + port_tr(categories[category]) + "\n" + exit_info;
    body += std::string("\n") + details + "\n";
    if (system) {
        body += "\n" + windows.text + "\nCPU: " + cpu_name() + "\nRAM: " + std::to_string(SDL_GetSystemRAM()) + " MiB\n";
        for (const auto &gpu : gpus) body += gpu.text + "\n";
    }
    if (graphics) body += "\n[video]\n" + video;
    return body;
}

std::string Report::issue_url(const std::string &body) const {
    return "https://github.com/TutelarS20/ZoidsPC/issues/new?labels=bug&title=" +
           encode(std::string("[") + port_tr(categories[category]) + "] " + title) + "&body=" + encode(body);
}

void Report::selected(Action action, const std::string &file, const std::string &error,
                      const CheckLine &windows, const std::vector<CheckLine> &gpus) {
    status = error;
    if (file.empty() || !error.empty()) return;
    if (action == Action::Export) {
        auto path = file;
        if (path.size() < 4 || SDL_strcasecmp(path.c_str()+path.size()-4,".zip")) path += ".zip";
        // The save dialog only confirmed overwrites for the exact selected path.
        if (write_zip(path,summary(windows,gpus),path == file)) {
            status = port_tr("ZIP saved. Attach it manually if you want to share it.");
        } else status = port_tr("Export failed. Check the folder and attachments (16 MiB each).");
    } else if (action == Action::Image) image = file;
    else if (action == Action::Save) save = file;
}

Action Report::draw(const CheckLine &windows, const std::vector<CheckLine> *gpus) {
    Action action = Action::None;
    ImGui::TextUnformatted(port_tr("Report a bug"));
    ImGui::SameLine();
    ImGui::TextDisabled("Zoids PC " ZOIDS_LAUNCHER_VERSION);
    ImGui::SameLine(ImGui::GetWindowWidth()-135);
    if (ImGui::Button(port_tr("Close"),{105,0})) {
        return Action::Back;
    }
    ImGui::Separator();
    const float footer = ImGui::GetFrameHeightWithSpacing() + ImGui::GetTextLineHeightWithSpacing()*2;
    if (ImGui::BeginChild("Report contents",{0,-footer})) {
        if (!preview) {
            ImGui::SetNextItemWidth(190);
            if (ImGui::BeginCombo("##category",port_tr(categories[category]))) {
                for (int i=0; i<IM_ARRAYSIZE(categories); ++i)
                    if (ImGui::Selectable(port_tr(categories[i]),category==i)) category=i;
                ImGui::EndCombo();
            }
            ImGui::SameLine();
            ImGui::SetNextItemWidth(-1);
            ImGui::InputTextWithHint("##title",port_tr("Short title"),title,sizeof title);
            ImGui::TextWrapped("%s",port_tr("What happened? Include steps, expected result, map, Zoid and co-op role if relevant."));
            ImGui::InputTextMultiline("##details",details,sizeof details,{-1,ImGui::GetTextLineHeight()*4.5f});
            ImGui::Checkbox(port_tr("System info"),&system);
            ImGui::SameLine();
            ImGui::BeginDisabled(video.empty());
            ImGui::Checkbox(port_tr("Video settings"),&graphics);
            ImGui::EndDisabled();
            ImGui::SameLine();
            ImGui::BeginDisabled(tail.empty());
            ImGui::Checkbox(port_tr(tail.empty() ? "Log unavailable" : "Filtered log (ZIP)"),&log);
            ImGui::EndDisabled();
            ImGui::Spacing();
            auto attachment = [&](const char *caption, std::string &file, Action pick) {
                ImGui::PushID(caption);
                if (ImGui::Button(port_tr(caption),{210,0})) action = pick;
                if (!file.empty()) {
                    ImGui::SameLine();
                    if (ImGui::SmallButton(port_tr("Remove"))) file.clear();
                    ImGui::SameLine();
                    ImGui::TextUnformatted(file.substr(file.find_last_of("/\\")+1).c_str());
                }
                ImGui::PopID();
            };
            attachment("Add screenshot",image,Action::Image);
            attachment("Add save file",save,Action::Save);
            ImGui::TextWrapped("%s",port_tr("Optional files go in the ZIP unchanged. Check them for private information."));
        } else {
            ImGui::TextWrapped("%s",title);
            if (gpus) {
                const auto body = summary(windows,*gpus);
                ImGui::TextWrapped("%s",body.c_str());
                if (log) {
                    ImGui::SeparatorText(port_tr("Filtered log (ZIP)"));
                    ImGui::TextWrapped("%s",tail.c_str());
                }
            }
        }
    }
    ImGui::EndChild();
    ImGui::Separator();
    ImGui::TextWrapped("%s",port_tr("GitHub opens a public issue draft in your browser. Review it before submitting. Files stay local."));
    ImGui::BeginDisabled(!gpus);
    if (ImGui::Button(port_tr(preview ? "Edit" : "Preview"))) preview = !preview;
    ImGui::SameLine();
    if (ImGui::Button(port_tr("Export ZIP"))) action = Action::Export;
    ImGui::SameLine();
    if (ImGui::Button(port_tr("Copy report")) && gpus) {
        const auto text = summary(windows,*gpus);
        status = port_tr(SDL_SetClipboardText(text.c_str()) ? "Report copied to the clipboard." : "Could not copy the report.");
    }
    ImGui::SameLine();
    if (ImGui::Button(port_tr("Open GitHub")) && gpus) {
        const auto body = summary(windows,*gpus);
        auto url = issue_url(body);
        status.clear();
        if (url.size()>1900) {
            url = issue_url("");
            status = port_tr("Long report. Use Copy report and paste it into GitHub.");
        }
        if (!SDL_OpenURL(url.c_str())) status = port_tr("Could not open GitHub. Export a ZIP instead.");
    }
    ImGui::EndDisabled();
    if (!gpus) ImGui::TextUnformatted(port_tr("Waiting for the system check."));
    else if (!status.empty()) ImGui::TextWrapped("%s",status.c_str());
    return action;
}
}
