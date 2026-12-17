#include "workshop.h"
#include "../src/mod/mod_requirements.h"
#include "config_file.h"
#include "imgui.h"
#include <SDL3/SDL.h>
#ifdef ZOIDS_WORKSHOP_I18N
#include "localization.h"
#else
static const char *port_tr(const char *s) { return s; }
#endif
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <winhttp.h>
#include <bcrypt.h>
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <future>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace {
namespace fs = std::filesystem;
using std::string;
using Path = fs::path;
constexpr char prefix[] = "port/assets/ui/workshop/";
constexpr size_t max_file = 16 << 20;
struct Mod {
    string id, version, game, title, description;
    std::map<string, string> files;
    bool example = false;
};
using Catalog = std::vector<Mod>;

void require(bool ok) {
    if (!ok) throw std::runtime_error("Workshop data unavailable or invalid");
}
string digest(const string &bytes) {
    unsigned char hash[32];
    BCRYPT_ALG_HANDLE alg = nullptr;
    require(BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) == 0);
    BCRYPT_HASH_HANDLE h = nullptr;
    auto resultCode = BCryptCreateHash(alg, &h, nullptr, 0, nullptr, 0, 0);
    if (!resultCode) resultCode = BCryptHashData(h, (PUCHAR)bytes.data(), (ULONG)bytes.size(), 0);
    if (!resultCode) resultCode = BCryptFinishHash(h, hash, sizeof hash, 0);
    if (h) BCryptDestroyHash(h);
    BCryptCloseAlgorithmProvider(alg,0);
    require(resultCode == 0);
    string result;
    for (auto b : hash) {
        const char *hex = "0123456789abcdef";
        result += hex[b >> 4];
        result += hex[b & 15];
    }
    return result;
}
string read_file(const Path &path, size_t limit = max_file) {
    auto n = fs::file_size(path);
    require(n > 0 && n <= limit);
    std::ifstream stream(path, std::ios::binary);
    string data((size_t)n, '\0');
    require(bool(stream.read(data.data(), data.size())));
    return data;
}
void save(const Path &path, const string &data) {
    fs::create_directories(path.parent_path());
    std::ofstream out(path, std::ios::binary);
    out.write(data.data(), data.size());
    out.close();
    require(bool(out));
}
struct Handle {
    HINTERNET h;
    explicit Handle(HINTERNET value) : h(value) { require(h != nullptr); }
    ~Handle() { WinHttpCloseHandle(h); }
    Handle(const Handle &) = delete;
};
struct GitHub {
    Handle session{WinHttpOpen(L"ZoidsPC-Workshop/1", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                               nullptr, nullptr, 0)};
    Handle host{WinHttpConnect(session.h, L"raw.githubusercontent.com", INTERNET_DEFAULT_HTTPS_PORT, 0)};
    string get(const string &path, size_t limit = max_file) {
        const string url = "/TutelarS20/ZoidsPC/main/" + path;
        const std::wstring wide(url.begin(), url.end());
        Handle r(WinHttpOpenRequest(host.h, L"GET", wide.c_str(), nullptr, nullptr, nullptr,
                                    WINHTTP_FLAG_SECURE | WINHTTP_FLAG_REFRESH));
        DWORD policy = WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
        require(WinHttpSetOption(r.h, WINHTTP_OPTION_REDIRECT_POLICY, &policy, sizeof policy));
        require(WinHttpSetTimeouts(r.h, 4000, 5000, 5000, 8000));
        require(WinHttpSendRequest(r.h, nullptr, 0, nullptr, 0, 0, 0) && WinHttpReceiveResponse(r.h, nullptr));
        DWORD status = 0, length = sizeof status;
        require(WinHttpQueryHeaders(r.h, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                                    nullptr, &status, &length, nullptr) && status == 200);
        string data;
        char buf[16384];
        DWORD n = 0;
        for (;;) {
            require(WinHttpReadData(r.h, buf, sizeof buf, &n));
            if (!n) break;
            require(data.size() + n <= limit);
            data.append(buf, n);
        }
        return data;
    }
};

bool slug(const string &s) {
    if (s.empty() || s.size() > 63 || s == "allow_saves" || s == "con" ||
        s == "aux" || s == "nul" || s == "prn" ||
        (s.size() == 4 && (s.substr(0,3) == "com" || s.substr(0,3) == "lpt"))) return false;
    return s.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_-") == string::npos;
}
bool resource(const string &name) {
    if (name == "mod.ini" || name == "README.md" || name == "LICENSE.txt") return true;
    auto pos = name.find_last_of('.');
    if (pos == string::npos) return false;
    string stem = name.substr(0, pos);
    for (char &c : stem) if (c >= 'A' && c <= 'Z') c += 'a'-'A';
    return (stem.rfind("models/", 0) == 0 && slug(stem.substr(7)) && name.substr(pos) == ".zmesh") ||
           (stem.rfind("textures/", 0) == 0 && slug(stem.substr(9)) && name.substr(pos) == ".png");
}
Catalog parse(const string &data) {
    Catalog mods;
    std::set<string> ids, names;
    std::istringstream input(data);
    string line;
    require(bool(std::getline(input, line)) && line == "ZoidsWorkshop/1");
    while (std::getline(input, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        require(!line.empty() && line.size() <= 640 && line.find('\0') == string::npos);
        std::istringstream row(line);
        std::vector<string> f;
        for (string token; std::getline(row, token, '|');) {
            require(!token.empty());
            f.push_back(token);
        }
        if (f.size() == 6 && (f[0] == "mod" || f[0] == "example")) {
            require(mods.size() < 100 && slug(f[1]) && ids.insert(f[1]).second &&
                    f[2].size() <= 24 && (f[3] == "vs3" || f[3] == "bl" || f[3] == "both") &&
                    f[4].size() <= 90);
            mods.push_back({f[1], f[2], f[3], f[4], f[5], {}, f[0] == "example"});
            names.clear();
        } else {
            require(f.size() == 3 && f[0] == "file" && !mods.empty() && resource(f[1]) &&
                    f[2].size() == 64 && f[2].find_first_not_of("0123456789abcdef") == string::npos);
            string lower = f[1];
            SDL_strlwr(lower.data());
            require(names.size() < 70 && names.insert(lower).second);
            mods.back().files.emplace(f[1], f[2]);
        }
    }
    require(!mods.empty());
    for (auto &m : mods) require(m.files.count("mod.ini"));
    return mods;
}
Path mods_path(const string &base, const string &ini) {
    string value;
    port_ini_load_section(ini.c_str(), "[files]", [](const char *k, const char *v, void *p){
        if (!SDL_strcasecmp(k, "mods_dir")) *(string *)p = v;
    }, &value);
    return fs::u8path(base) / fs::u8path(value.empty() ? "mods" : value);
}
struct Toggle { string key; bool on = true; };
bool enabled(const string &ini, const string &id) {
    Toggle t{id};
    port_ini_load_section(ini.c_str(), "[mods]", [](const char *k, const char *v, void *p){
        auto &s = *(Toggle *)p;
        if (!SDL_strcasecmp(k, s.key.c_str()))
            s.on = SDL_strcasecmp(v,"off") && SDL_strcasecmp(v,"false") && SDL_strcmp(v,"0");
    }, &t);
    return t.on;
}
#include "mod_check.inc"

Path validation_data(const string &ini) {
    string configured;
    port_ini_load_section(ini.c_str(), "[files]", [](const char *k,const char *v,void *p){
        if (!SDL_strcasecmp(k,"data_dir")) *(string *)p=v;
    }, &configured);
    char data[PORT_CONFIG_PATH_SIZE];
    int game=-1;
    port_config_resolve_data(data,sizeof data,SDL_GetBasePath(),configured.c_str(),&game);
    return fs::u8path(data);
}

void toggle(const string &ini, const string &id, bool on) {
    PortIniEntry entry{id.c_str(), on ? "1" : "0"};
    require(port_ini_save_section(ini.c_str(), "[mods]", &entry, 1, nullptr));
}

string receipt(const Mod &m) {
    string text = m.id + "\n" + m.version + "\n";
    for (const auto &f : m.files) text += f.first + "|" + f.second + "\n";
    return digest(text);
}
enum class Status { Missing, Manual, Current, Different };
Status status(const Path &root, const Mod &m) {
    auto dir = root/m.id;
    DWORD attr = GetFileAttributesW(dir.c_str());
    if (attr == INVALID_FILE_ATTRIBUTES)
        return GetLastError() == ERROR_FILE_NOT_FOUND || GetLastError() == ERROR_PATH_NOT_FOUND ?
            Status::Missing : Status::Manual;
    if ((attr & FILE_ATTRIBUTE_REPARSE_POINT) || !(attr & FILE_ATTRIBUTE_DIRECTORY)) return Status::Manual;
    try {
        auto mark = read_file(dir/".workshop", 64);
        if (mark.size() == 64) return mark == receipt(m) ? Status::Current : Status::Different;
    } catch (...) {}
    return Status::Manual;
}
Path fresh_folder(const Path &parent) {
    fs::create_directories(parent);
    for (int i=0; i<10; ++i) {
        auto name = parent/(".workshop-" + std::to_string(GetCurrentProcessId()) + "-" +
                            std::to_string(SDL_GetTicksNS()) + "-" + std::to_string(i));
        if (fs::create_directory(name)) return name;
    }
    throw std::runtime_error("Cannot create staging folder");
}
bool can_archive(const Path &root, const Mod &m) {
    auto dir = root/m.id;
    auto attrs = GetFileAttributesW(dir.c_str());
    return attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY) &&
           !(attrs & FILE_ATTRIBUTE_REPARSE_POINT) && fs::is_regular_file(dir/"mod.ini");
}
void archive_mod(const Path &root, const Mod &m, const Path &backup, bool manual = false) {
    require(can_archive(root,m) && (manual || status(root,m) != Status::Manual));
    fs::rename(root/m.id, backup/m.id);
}
// Keep staging and backups one level below an inert container. The loader scans only direct children.
void install(const Path &root, const Path &bundle, const Mod &m, bool online, bool update, bool manual = false) {
    const auto expected = manual ? Status::Manual : update ? Status::Different : Status::Missing;
    require(status(root,m) == expected && (!manual || (update && can_archive(root,m))));
    Path temp = fresh_folder(root), stage = temp/m.id;
    try {
        std::unique_ptr<GitHub> github;
        if (online) github.reset(new GitHub);
        size_t total = 0;
        for (auto &file : m.files) {
            auto relative = m.id + "/" + file.first;
            auto data = online ? github->get((m.example ? "docs/examples/mods/" : prefix) + relative) : read_file(bundle/relative);
            require(!data.empty() && (total += data.size()) <= (64u<<20) && digest(data) == file.second);
            save(stage/file.first, data);
        }
        save(stage/".workshop", receipt(m));
        Path backup;
        if (update) {
            require(status(root,m) == expected);
            backup = fresh_folder(root);
            archive_mod(root, m, backup, manual);
        }
        try {
            require(MoveFileW(stage.c_str(), (root/m.id).c_str()) != 0);
        } catch (...) {
            if (update) fs::rename(backup/m.id, root/m.id);
            throw;
        }
    } catch (...) {
        std::error_code ec;
        fs::remove_all(temp,ec);
        throw;
    }
    std::error_code ec;
    fs::remove(temp,ec);
}
struct Result {
    Catalog catalog;
    bool remote = false;
    const char *message = nullptr;
};
Result fetch(const Path &bundle) {
    try {
        return {parse(GitHub().get(string(prefix)+"catalog.txt", 256<<10)), true, nullptr};
    } catch (...) {
        return {parse(read_file(bundle/"catalog.txt", 256<<10)), false,
                "GitHub unavailable. Showing the bundled catalog."};
    }
}
}

struct Workshop::State {
    string ini;
    Path root, bundle;
    string report;
    Catalog catalog;
    bool remote = false, installed_only = false;
    char search[96] = {};
    const char *message = nullptr;
    std::future<Result> pending;
    void refresh() {
        message = nullptr;
        pending = std::async(std::launch::async, fetch, bundle);
    }
};
void Workshop::open(const string &base, const string &ini) {
    state = std::make_shared<State>();
    state->root = mods_path(base, ini);
    state->bundle = fs::u8path(base)/"ui/workshop";
    state->ini = ini;
    state->refresh();
}

void Workshop::draw() {
    auto &s = *state;
    if (s.pending.valid() && s.pending.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
        try {
            auto result = s.pending.get();
            if (!result.catalog.empty()) {
                s.catalog = std::move(result.catalog);
                s.remote = result.remote;
            }
            s.message = result.message;
        } catch (...) { s.message = "Workshop failed. Check files, connection and permissions."; }
    }
    ImGui::BeginDisabled(s.pending.valid());
    if (ImGui::Button(port_tr("Back to Play"))) {
        ImGui::EndDisabled();
        state.reset();
        return;
    }
    ImGui::SameLine();
    ImGui::TextColored({.27f,.88f,.86f,1.f},"MOD WORKSHOP");
    ImGui::SameLine();
    if (ImGui::TextLink("TutelarS20/ZoidsPC"))
        SDL_OpenURL("https://github.com/TutelarS20/ZoidsPC");
    ImGui::SetNextItemWidth(215);
    ImGui::InputTextWithHint("##search",port_tr("Search mods"),s.search,sizeof s.search);
    ImGui::SameLine();
    ImGui::Checkbox(port_tr("Installed only"), &s.installed_only);
    ImGui::SameLine();
    if (ImGui::Button(port_tr("Refresh"))) s.refresh();
    ImGui::SameLine();
    if (ImGui::Button(port_tr("Open mods folder"))) {
        try {
            fs::create_directories(s.root);
            if (!SDL_OpenURL(("file:///" + s.root.generic_u8string()).c_str())) throw std::runtime_error("Open");
        } catch (...) { s.message = "Workshop failed. Check files, connection and permissions."; }
    }
    ImGui::EndDisabled();

    ImGui::TextDisabled("%s",s.pending.valid() ? port_tr("Working...") :
        s.remote ? "GitHub / main" : port_tr("Bundled catalog"));
    if (s.message && ImGui::GetContentRegionAvail().x > 700) ImGui::SameLine();
    if (s.message) ImGui::TextWrapped("%s",port_tr(s.message));
    ImGui::TextWrapped("%s",port_tr("Active mods normally block saves. Updates keep a backup in the mods folder."));
    ImGui::Separator();
    if (ImGui::Button(port_tr("Validate installed mods"))) {
        try { s.report=check_installed(s.root,s.ini,validation_data(s.ini)); }
        catch (...) { s.report="Check mods folder permissions"; }
        ImGui::OpenPopup(port_tr("Mod validation"));
    }
    if (ImGui::BeginPopupModal(port_tr("Mod validation"),nullptr,ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextDisabled("Mod engine " PORT_MOD_ENGINE);
        ImGui::BeginChild("Report",{525,275});
        ImGui::TextWrapped("%s",s.report.c_str());
        ImGui::EndChild();
        if (ImGui::Button("OK")) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
    ImGui::BeginChild("WorkshopList");
    int visible = 0;
    for (const auto &m : s.catalog) {
        auto installed = status(s.root,m);
        if (s.installed_only && installed == Status::Missing) continue;
        if (*s.search && !SDL_strcasestr(port_tr(m.title.c_str()),s.search) && !SDL_strcasestr(m.id.c_str(),s.search)) continue;
        ++visible;
        ImGui::PushID(m.id.c_str());
        ImGui::BeginChild("card", {0,0}, ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY);
        ImGui::TextColored({.27f,.88f,.86f,1.f},"%s",port_tr(m.title.c_str()));
        ImGui::SameLine();
        ImGui::TextDisabled("v%s    %s",m.version.c_str(),m.game == "vs3" ? "VS III" :
                            m.game == "bl" ? "Battle Legends" : "VS III + BL");
        ImGui::TextWrapped("%s",port_tr(m.description.c_str()));
        ImGui::BeginDisabled(s.pending.valid());
        try {
            if (installed == Status::Manual) {
                ImGui::TextDisabled("%s",port_tr("Local folder already exists. Managed manually."));
                if (can_archive(s.root,m)) {
                    ImGui::SameLine();
                    if (ImGui::Button(port_tr("Back up and install")))
                        ImGui::OpenPopup("##replace");
                    if (ImGui::BeginPopupModal("##replace",nullptr,ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar)) {
                        ImGui::PushTextWrapPos(420);
                        ImGui::TextWrapped("%s",port_tr("Move the entire local folder to a backup and install this version?"));
                        ImGui::TextWrapped("%s",(s.root/m.id).u8string().c_str());
                        ImGui::PopTextWrapPos();
                        if (ImGui::Button(port_tr("Back up and install"))) {
                            s.message = nullptr;
                            s.pending = std::async(std::launch::async,[root=s.root,bundle=s.bundle,online=s.remote,m]{
                                install(root,bundle,m,online,true,true);
                                return Result{{},false,"Mod installed. Check Enabled before playing."};
                            });
                            ImGui::CloseCurrentPopup();
                        }
                        ImGui::SameLine();
                        if (ImGui::Button(port_tr("Cancel"))) ImGui::CloseCurrentPopup();
                        ImGui::EndPopup();
                    }
                }
            } else {
                if (installed != Status::Missing) {
                    bool on = enabled(s.ini,m.id);
                    if (ImGui::Checkbox(port_tr("Enabled"),&on)) toggle(s.ini,m.id,on);
                    ImGui::SameLine();
                }
                if (installed == Status::Current) ImGui::TextDisabled("%s",port_tr("Installed"));
                else if (ImGui::Button(port_tr(installed == Status::Missing ? "Install" : (s.remote ? "Update mod" : "Install bundled version")))) {
                    s.message = nullptr;
                    s.pending = std::async(std::launch::async,
                        [root=s.root,bundle=s.bundle,online=s.remote,m,installed]{
                            if (!online && m.example) {
                                try {
                                    install(root,bundle,m,true,installed == Status::Different);
                                    return Result{{},false,"Installed from GitHub."};
                                } catch (...) { /* Only use the bundled bytes if their hash matches. */ }
                            }
                            install(root,bundle,m,online,installed == Status::Different);
                            return Result{{},false,"Mod installed. Check Enabled before playing."};
                        });
                }
                if (installed != Status::Missing) {
                    ImGui::SameLine();
                    if (ImGui::Button(port_tr("Move to backup"))) {
                        archive_mod(s.root,m,fresh_folder(s.root));
                        s.message = "Mod moved to backup.";
                    }
                }
            }
        } catch (...) { s.message = "Workshop failed. Check files, connection and permissions."; }
        ImGui::EndDisabled();
        ImGui::EndChild();
        ImGui::PopID();
    }
    if (!visible && !s.pending.valid()) ImGui::TextDisabled("%s",port_tr("No matching mods"));
    ImGui::EndChild();
}

int Workshop::validate(const char *ini, const char *output) {
    try {
        auto report=check_installed(mods_path(SDL_GetBasePath(),ini),ini,validation_data(ini));
        save(fs::absolute(fs::u8path(output)),report);
        return report.find("\n  ! ")==string::npos ? 0 : 1;
    } catch (...) { return 2; }
}

int Workshop::test(const char *scratch, bool online) {
    try {
        auto root = fresh_folder(fs::u8path(scratch));
        auto bundle = fs::u8path(SDL_GetBasePath())/"ui/workshop";
        auto catalog = parse(read_file(bundle/"catalog.txt"));
        auto ini = (root/"sandbox.ini").u8string();
        save(root/"sandbox.ini", "[files]\nmods_dir = custom\n[mods]\nallow_saves = 0\n");
        auto dest = mods_path(root.u8string(),ini);
        require(dest == root/"custom");
        for (const auto &m : catalog) {
            install(dest,bundle,m,false,false);
            require(status(dest,m)==Status::Current);
            toggle(ini,m.id,false);
            require(!enabled(ini,m.id));
            toggle(ini,m.id,true);
            require(enabled(ini,m.id));
            auto next = m;
            next.version += ".1";
            install(dest,bundle,next,false,true);
            require(status(dest,next)==Status::Current);
            archive_mod(dest,next,fresh_folder(dest));
            require(status(dest,m)==Status::Missing);
            next.files["mod.ini"] = string(64,'0');
            bool rejected=false;
            try { install(dest,bundle,next,false,false); } catch (...) { rejected=true; }
            require(rejected && status(dest,m)==Status::Missing);
            save(dest/m.id/"mod.ini","manual");
            require(status(dest,m)==Status::Manual);
            rejected=false;
            try { install(dest,bundle,m,false,false); } catch (...) { rejected=true; }
            require(rejected && read_file(dest/m.id/"mod.ini")=="manual");
            install(dest,bundle,m,false,true,true);
            bool preserved = false;
            for (auto &dir : fs::directory_iterator(dest))
                if (fs::is_regular_file(dir.path()/m.id/"mod.ini") && read_file(dir.path()/m.id/"mod.ini")=="manual")
                    preserved = true;
            require(preserved && status(dest,m) == Status::Current);
        }
        require(!resource("../mod.ini") && !resource("models/../abc.zmesh") && !resource("main.lua")
            && !resource("textures/NUL.png") && !slug("..") && !slug("allow_saves"));
        if (online) {
            auto live = fetch(bundle);
            require(!live.catalog.empty());
            bool checked = false;
            for (auto &m : catalog) if (m.example) {
                install(root/"github", bundle, m, true, false);
                require(status(root/"github",m)==Status::Current);
                checked = true;
            }
            require(checked);
        }
        save(root/"passed.txt", online ? "offline + GitHub" : "offline");
        return 0;
    } catch (const std::exception &e) {
        SDL_Log("Workshop test failed: %s",e.what());
        return 1;
    }
}

