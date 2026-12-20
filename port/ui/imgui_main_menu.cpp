#include "imgui_screens.h"
#ifdef __ANDROID__
#include "android_menu.h"
#endif
#include "imgui_menu_style.h"
#include "join_address.h"
#include "../src/config_file.h"
#include "../src/port_main_menu.h"
#include "../src/port_game.h"
#include "../src/port_menu_settings.h"
#include "../src/port_vanilla_config.h"
#include "../../include/game_difficulty.h"
#include "../src/port_online_farm_state.h"
#include <atomic>
#include <cctype>
#include <mutex>
#include <optional>
#include <cstring>

extern "C" {
const char *port_config_ini_path(void);
void port_log(const char *, ...);
void port_config_save(void);
void port_input_config_get(int, char *, int, char *, int);
int port_input_listening(void);
int port_input_preview_held(void);
}
using namespace imk;
namespace {
enum Page { Main, Quit, Mission, NewLoad, Versus, SaveList, NewOptions, Config, BattleChoice, HostChoice, Online, OnlineSlots, OnlineIP, PilotName };
struct View { Page page = Main; int cursor = 0, mode = 0, campaign = 0; };
struct Menu {
    View view, old;
    Uint32 changed = 0, revealed = 0;
    Transition bar;
    int hover = -1, mouse = 0;
    bool message = false, final = false;
    unsigned saves = 0;
    PortMainMenuSave save_info[12]{};
    int selected_slot = -1;
    int tab = 0, old_tab = 0, tab_direction = 1, clicked_tab = -1, mouse_dir = 0;
    Uint32 tab_changed = 0;
    std::string config_before;
    std::string audio_before;
    int cheats = 0, cheats_before = 0;
    int open_mode = -1;
    bool classic_battle = false, online_load = false, hosting = false;
    JoinAddress address;
    std::string nickname;
#ifdef __ANDROID__
    std::string saved_pilot;
#endif
    int letter = 0;
    const char *name_error = nullptr;
    bool keypad = false;
    PortOnlineLobbySnapshot online{};
    PortOnlineLobbyActions online_action{};
};
Menu menu;
std::optional<Menu> suspended_title;
std::mutex lock;
const char *const main_rows[] = {"ZOIDS BATTLE", "MISSION MODE", "VS MODE", "ZOIDS FIST",
                                "ZOIDS MUSEUM", "4P BATTLE", "CONFIG", "PILOT NAME", "QUIT GAME"};
constexpr int quit_row = IM_ARRAYSIZE(main_rows) - 1;
constexpr int pilot_row = quit_row - 1;
constexpr char letters[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_ ";
const char *const name_rows[] = {"SAVE NAME", "LETTER", "DELETE", "CLEAR"};
std::atomic<bool> editing_name{false};
const char *const quit_rows[] = {"NO", "YES"};
const char *const mission_rows[] = {"ZOIDS VS. III STORY", "BATTLE LEGENDS CAMPAIGN"};
const char *const config_tabs[PORT_CONFIG_TAB_COUNT] = {
    "AUDIO", "GAMEPLAY", "DISPLAY", "RENDERING", "GRAPHICS", "CONTROLS", "MODS",
    "SHADOWS", "LIGHTING", "POSTPROCESSING", "WEATHER", "CHEATS"
};
const char *const graphics_help[] = {
    "Shadow mode, resolution and draw distance.",
    "Ambient occlusion, indirect lighting, local lights and reflections.",
    "Post FX, bloom, emissive glow and glare.",
    "Sky, clouds, rain and volumetric fog."
};
static_assert(IM_ARRAYSIZE(graphics_help) == PORT_CONFIG_CHEATS - PORT_CONFIG_MAIN_COUNT);

constexpr int cheats_row = 4;
int main_tab(int tab) {
    if (tab == PORT_CONFIG_CHEATS) return PORT_CONFIG_GAMEPLAY;
    return tab >= PORT_CONFIG_MAIN_COUNT ? PORT_CONFIG_GRAPHICS : tab;
}

int config_rows(int tab) {
    if (tab == PORT_CONFIG_GAMEPLAY) return cheats_row + 1;
    if (tab == PORT_CONFIG_CHEATS) return port_cheat_count();
    int rows = port_menu_setting_count(tab);
    if (tab == PORT_CONFIG_AUDIO) rows += 3;
    if (tab == PORT_CONFIG_GRAPHICS) rows += IM_ARRAYSIZE(graphics_help);
    return rows;
}

int graphics_page(int tab, int row) {
    if (tab != PORT_CONFIG_GRAPHICS || row < port_menu_setting_count(tab)) return -1;
    return PORT_CONFIG_MAIN_COUNT + row - port_menu_setting_count(tab);
}
const char *const load_rows[] = {"NEW GAME", "LOAD GAME"};
const char *const battle_rows[] = {"LOAD", "NEW", "JOIN", "HOST"};
const char *const host_rows[] = {"LOAD GAME", "NEW GAME"};
const char *const online_ip_rows[] = {"CONNECT", "PASTE", "CLEAR", "KEYPAD"};
const char *const keypad_rows[] = {"CONNECT", "DELETE", "0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "."};
const char *const vs_rows[] = {"CPU BATTLE", "2P BATTLE"};
const char *const *rows(const View &v) {
    if (v.page == PilotName) return name_rows;
    if (v.page == Quit) return quit_rows;
    return v.page == Main ? main_rows : v.page == Mission ? mission_rows :
           v.page == NewLoad ? load_rows : v.page == Versus ? vs_rows :
           v.page == BattleChoice ? battle_rows : v.page == OnlineIP ? (menu.keypad ? keypad_rows : online_ip_rows) :
           v.page == HostChoice ? host_rows : nullptr;
}
int count(const View &v) {
    if (v.page == Online) return 1;
    if (v.page == OnlineIP) return menu.keypad ? IM_ARRAYSIZE(keypad_rows) : IM_ARRAYSIZE(online_ip_rows);
    if (v.page == PilotName) return IM_ARRAYSIZE(name_rows);
    if (v.page == BattleChoice) return IM_ARRAYSIZE(battle_rows);
    if (v.page == OnlineSlots) return 4;
    if (v.page == Config) return config_rows(menu.tab);
    if (v.page == Main) return IM_ARRAYSIZE(main_rows);
    if (v.page == Mission && !port_bl_available) return 1;
    if (v.page == SaveList) return 4;
    return 2;
}

struct MenuLayout {
    float cx, width, top, step;
    float left() const { return cx-width*.5f; }
    float cell_x(int index) const { return cx+24+(index%2)*150; }
    float cell_y(int index) const { return top+(index/2)*step; }
};

MenuLayout menu_layout(const View &v, const LayoutTransform &lt) {
    const bool slots = v.page == SaveList || v.page == OnlineSlots;
    const bool join = v.page == OnlineIP;
    const bool grid = v.page == BattleChoice;
#ifdef __ANDROID__
    if (v.page == Main) {
        const float screen = 1440+2*lt.edge_shift;
        constexpr float width=612, step=108;
        return {screen-lt.edge_shift-width/2-62,width,1048-count(v)*step,step};
    }
#endif
    const float width = join ? 408.f : grid ? 560.f : 468.f;
    const float screen = 1440+2*lt.edge_shift;
    const float cx = std::min(screen*.84f,screen-width*.5f-36)-lt.edge_shift;
    const float step = slots ? 86.f : grid ? 58.f : join ? 36.f : 46.f;
    const int lines = grid ? 2 : count(v);
    const float height = lines*step;
    return {cx,width,std::min(720-height*.5f,926-height),step};
}

bool easy_selected(const View &v, int row) {
    return row == (v.mode == 0 ? ZOIDS_BATTLE_EASY : 0);
}
const char *new_option_description(const View &v) {
    if (v.mode == 1 && v.campaign == 1)
        return v.cursor == 0 ? "Follow the Republic route through the campaign."
                             : "Follow the Empire route through the campaign.";
    return easy_selected(v, v.cursor) ? "A gentler challenge for a first campaign."
                                      : "The standard challenge and intended balance.";
}
const char *row_label(const View &v, int i) {
    if (v.page == Online) {
        if (menu.online.state == PORT_ONLINE_LOBBY_ERROR) return "BACK";
        if (menu.online.can_launch) return "START CO-OP";
        if (menu.online.state == PORT_ONLINE_LOBBY_CONNECTING) return "WAITING FOR TEAM";
        return "SYNCING GARAGE";
    }
    if (v.page == SaveList || v.page == OnlineSlots) return "SAVE SLOT";
    if (v.page == NewOptions) {
        if (v.mode == 1 && v.campaign == 1) return i ? "EMPIRE ROUTE" : "REPUBLIC ROUTE";
        return easy_selected(v, i) ? "EASY" : "NORMAL";
    }
    return rows(v)[i];
}
const char *breadcrumb(const View &v) {
    if (v.page == Main) return "MAIN MENU";
    if (v.page == Quit) return "QUIT GAME?";
    if (v.page == BattleChoice && v.mode == 1) return v.campaign ? "MISSION MODE > BATTLE LEGENDS" : "MISSION MODE > VS. III STORY";
    if (v.page == Mission) return "MISSION MODE";
    if (v.page == Versus) return main_rows[v.mode];
    if (v.page == HostChoice) return "ZOIDS BATTLE > HOST";
    if (v.page == Online) return v.mode == 1 ? "MISSION MODE > ONLINE" : "ZOIDS BATTLE > ONLINE";
    if (v.mode == 0 && menu.hosting && (v.page == SaveList || v.page == NewOptions))
        return v.page == SaveList ? "ZOIDS BATTLE > HOST > LOAD" : "ZOIDS BATTLE > HOST > NEW";
    if (v.page == OnlineSlots)
        return menu.online_load ? "ZOIDS BATTLE > HOST > LOAD" : "ZOIDS BATTLE > HOST > NEW";
    if (v.page == SaveList) return v.campaign ? "MISSION MODE > BATTLE LEGENDS > LOAD GAME" :
        v.mode == 0 ? "ZOIDS BATTLE > LOAD GAME" : "MISSION MODE > VS. III STORY > LOAD GAME";
    if (v.page == NewOptions) return v.campaign ? "MISSION MODE > BATTLE LEGENDS > NEW GAME" :
        v.mode == 0 ? "ZOIDS BATTLE > NEW GAME" : "MISSION MODE > VS. III STORY > NEW GAME";
    if (v.mode == 0) return "ZOIDS BATTLE";
    const char *base = v.campaign ? "MISSION MODE > BATTLE LEGENDS" : "MISSION MODE > VS. III STORY";
    return base;
}
void change(View v) {
    editing_name = v.page == PilotName;
    menu.old = menu.view;
    menu.view = v;
    menu.changed = SDL_GetTicks();
    menu.bar = {};
    menu.bar.to = menu.bar.from = float(v.cursor);
    menu.message = false;
    menu.hover = -1;
}

void open_join(int mode) {
    menu.keypad = false;
    menu.address = {};
    port_ini_load_section(port_config_ini_path(), "[online]", [](const char *key, const char *value, void *) {
        if (!SDL_strcasecmp(key, "last_host_ipv4") && JoinAddress::valid(value)) menu.address.text = value;
    }, nullptr);
    change({OnlineIP, 0, mode, menu.view.campaign});
}

void paste_address() {
    char *clipboard = SDL_GetClipboardText();
    menu.address.paste(clipboard ? clipboard : "");
    SDL_free(clipboard);
    menu.view.cursor = 0;
    menu.hover = -1;
}

int join_action(int row) {
    auto &ip = menu.address;
    if (row == 0) {
        if (ip.error) return 3;
        if (!JoinAddress::valid(ip.text)) {
            ip.error = "ENTER A VALID HOST IPV4";
            return 3;
        }
        const PortIniEntry entry{"last_host_ipv4", ip.text.c_str()};
        port_ini_save_section(port_config_ini_path(), "[online]", &entry, 1, port_log);
        menu.online_action.action = menu.view.mode == 1 ? PORT_ONLINE_STORY_JOIN : PORT_ONLINE_SQUAD_JOIN;
        menu.online_action.story.campaign = menu.view.campaign;
        SDL_strlcpy(menu.online_action.ipv4, ip.text.c_str(), sizeof menu.online_action.ipv4);
    } else if (menu.keypad) {
        if (row == 1) ip.erase();
        else ip.append(keypad_rows[row][0]);
    } else if (row == 1) {
        if (SDL_IsMainThread()) {
            paste_address();
            return 2;
        }
        SDL_RunOnMainThread([](void *) {
            std::lock_guard<std::mutex> guard(lock);
            if (menu.view.page == OnlineIP) paste_address();
        }, nullptr, false);
    } else if (row == 2) {
        ip.clear();
        menu.view.cursor = 0;
    } else {
        menu.keypad = true;
        menu.view.cursor = 0;
        menu.bar = {};
    }
    return 2;
}
float ease(float x) { x = std::clamp(x, 0.f, 1.f); return 1 - (1-x)*(1-x)*(1-x); }
std::string settings_signature() {
    std::string result;
    for (int t=0;t<PORT_CONFIG_TAB_COUNT;++t) for (int r=0;r<port_menu_setting_count(t);++r) {
        PortMenuSetting s; port_menu_setting_get(t,r,&s);
        result += s.value; result += '\n';
    }
    return result;
}
std::string audio_signature() {
    std::string result;
    for (int i=0;i<port_vcfg_count();++i) result += char('0'+port_vcfg_get(i));
    return result;
}
void change_tab(int tab, int direction) {
    menu.old_tab = menu.tab;
    menu.tab = tab;
    menu.tab_direction = direction;
    menu.tab_changed = SDL_GetTicks();
    menu.view.cursor = 0;
    if (tab == PORT_CONFIG_GAMEPLAY && menu.old_tab == PORT_CONFIG_CHEATS)
        menu.view.cursor = cheats_row;
    if (tab == PORT_CONFIG_GRAPHICS && menu.old_tab >= PORT_CONFIG_MAIN_COUNT && menu.old_tab < PORT_CONFIG_CHEATS)
        menu.view.cursor = port_menu_setting_count(tab) + menu.old_tab - PORT_CONFIG_MAIN_COUNT;
    menu.bar = {};
    menu.hover = -1;
    SDL_Log("scene config tab=%d", menu.tab);
}
}

extern "C" int port_main_menu_editing_name(void) {
    return editing_name.load();
}

static void edit_name(char ch) {
    auto &name = menu.nickname;
    menu.name_error = nullptr;
    if (!ch) name.clear();
    else if (ch == '\b') {
        if (!name.empty()) {
            size_t pos = name.size()-1;
            while (pos && (name[pos] & 0xc0) == 0x80) --pos;
            name.erase(pos);
        }
    } else if (name.size() < SQUAD_NAME_BYTES-1) name += ch;
    else menu.name_error = "NAME TOO LONG";
}

bool main_menu_join_key(const SDL_KeyboardEvent &key) {
    std::lock_guard<std::mutex> guard(lock);
    if (key.mod & SDL_KMOD_ALT) return false;
    if (menu.view.page == PilotName) {
        const bool shift = key.mod & SDL_KMOD_SHIFT;
        if (key.mod & SDL_KMOD_CTRL) {
            if (key.key != SDLK_V) return false;
            char *text = SDL_GetClipboardText();
            if (text && *text) {
                if (strlen(text) >= SQUAD_NAME_BYTES) menu.name_error = "NAME TOO LONG";
                else if (!port_squad_name_valid(text))
                    menu.name_error = "INVALID NAME";
                else {
                    menu.nickname = text;
                    menu.name_error = nullptr;
                }
            }
            SDL_free(text);
        } else if (key.key == SDLK_ESCAPE) menu.mouse = 2;
        else if (key.key == SDLK_RETURN || key.key == SDLK_KP_ENTER) {
            if (!key.repeat) menu.mouse = 1;
        } else if (key.key == SDLK_DELETE) edit_name(0);
        else if (key.key == SDLK_BACKSPACE) edit_name('\b');
        else if (key.key >= SDLK_A && key.key <= SDLK_Z)
            edit_name(char(shift != bool(key.mod & SDL_KMOD_CAPS) ? std::toupper(key.key) : key.key));
        else if (key.key >= SDLK_0 && key.key <= SDLK_9) edit_name(char(key.key));
        else if (key.key == SDLK_MINUS) edit_name(shift ? '_' : '-');
        else if (key.key == SDLK_SPACE) edit_name(' ');
        else return false;
        menu.view.cursor = 0;
        menu.hover = -1;
        return true;
    }
    if (menu.view.page != OnlineIP) return false;
    auto &ip = menu.address;
    if (key.mod & SDL_KMOD_CTRL) {
        if (key.key == SDLK_V) paste_address();
        else if (key.key == SDLK_A) { ip.selected = true; ip.error = nullptr; }
        else return false;
    } else if (key.key >= SDLK_0 && key.key <= SDLK_9) ip.append(char(key.key));
    else if (key.key >= SDLK_KP_1 && key.key <= SDLK_KP_9) ip.append(char('1' + key.key - SDLK_KP_1));
    else if (key.key == SDLK_KP_0) ip.append('0');
    else if (key.key == SDLK_PERIOD || key.key == SDLK_KP_PERIOD || key.key == SDLK_KP_DECIMAL) ip.append('.');
    else if (key.key == SDLK_BACKSPACE) ip.erase();
    else if (key.key == SDLK_DELETE) ip.clear();
    else if (key.key == SDLK_RETURN || key.key == SDLK_KP_ENTER) {
        if (key.repeat) return true;
        menu.mouse = 1;
    } else return false;
    menu.hover = -1;
    menu.view.cursor = 0;
    return true;
}

static void open_config() {
    menu.config_before = settings_signature();
    menu.audio_before = audio_signature();
    menu.cheats = menu.cheats_before = port_voice_cheat_mask();
    menu.tab = menu.old_tab = 0;
    menu.tab_changed = 0;
    change({Config,0,6,0});
    SDL_Log("scene config opened");
}

extern "C" void port_farm_config_open(void) {
    std::lock_guard<std::mutex> guard(lock);
    if (suspended_title) return;
    suspended_title.emplace(std::move(menu));
    menu = {};
    open_config();
}

extern "C" int port_menu_preview_rain(void) {
    std::lock_guard<std::mutex> guard(lock);
    return menu.view.page == Config && port_menu_setting_is_rain(menu.tab, menu.view.cursor);
}

extern "C" int port_farm_config_active(void) {
    std::lock_guard<std::mutex> guard(lock);
    return suspended_title.has_value();
}

extern "C" void port_farm_config_close(void) {
    std::lock_guard<std::mutex> guard(lock);
    if (!suspended_title) return;
    menu = std::move(*suspended_title);
    suspended_title.reset();
}

extern "C" void port_main_menu_reset(void) {
    std::lock_guard<std::mutex> guard(lock);
    const auto online = menu.online;
    const bool in_lobby = online.state >= PORT_ONLINE_LOBBY_CONNECTING;
    const bool load = menu.online_load, hosting = menu.hosting;
    const int mode = menu.open_mode, lobby_mode = menu.view.mode, campaign = menu.view.campaign;
    const bool classic = menu.classic_battle;
    menu = {};
#ifdef __ANDROID__
    port_ini_load_section(port_config_ini_path(), "[squad]", [](const char *key,const char *value,void *) {
        if (!strcmp(key,"name") && strlen(value)<SQUAD_NAME_BYTES && port_squad_name_valid(value))
            menu.saved_pilot=value;
    },nullptr);
#endif
    editing_name = false;
    if (in_lobby) {
        menu.online = online;
        menu.online_load = load;
        menu.hosting = hosting;
        menu.classic_battle = classic;
        menu.view = {Online, 0, lobby_mode, campaign};
    } else if (mode >= 0) {
        menu.view = {mode == 1 ? Mission : BattleChoice, 0, mode};
        menu.classic_battle = true;
    }
    menu.revealed = SDL_GetTicks();
}

extern "C" void port_main_menu_open_mode(int mode) {
    std::lock_guard<std::mutex> guard(lock);
    menu.open_mode = mode;
}

extern "C" void port_main_menu_publish_online(const PortOnlineLobbySnapshot *snapshot) {
    std::unique_lock<std::mutex> guard(lock);
    const bool connected = menu.online.state < PORT_ONLINE_LOBBY_CONNECTING &&
                           snapshot->state >= PORT_ONLINE_LOBBY_CONNECTING;
    menu.online = *snapshot;
    if (connected) change({Online, 0, menu.view.mode, menu.view.campaign});
}

extern "C" int port_main_menu_take_online_action(PortOnlineLobbyActions *action) {
    std::lock_guard<std::mutex> guard(lock);
    *action = menu.online_action;
    menu.online_action = {};
    return action->action != PORT_ONLINE_LOBBY_NO_ACTION;
}

extern "C" int port_main_menu_update(int step, int horizontal, int tab, int confirm, int back, unsigned saves,
                                      const PortMainMenuSave *save_info, PortMainMenuChoice *choice) {
    std::unique_lock<std::mutex> guard(lock);
    choice->mode = -1;
    if (menu.final) return 0;
    menu.saves = saves;
    if (save_info) std::memcpy(menu.save_info, save_info, sizeof(menu.save_info));
    if (menu.view.page == Config && port_input_listening() >= 0) {
        menu.hover = -1; menu.mouse = 0; menu.clicked_tab = -1; menu.mouse_dir = 0;
        return 0;
    }
    View v = menu.view;
    int sound = 0;
    if (menu.hover >= 0 && menu.hover < count(v) && v.cursor != menu.hover) {
        v.cursor = menu.hover;
        sound = 1;
    }
    menu.hover = -1;
    confirm |= menu.mouse == 1;
    back |= menu.mouse == 2;
    menu.mouse = 0;
    if (v.page == PilotName) {
#ifdef __ANDROID__
        if (menu.mouse_dir) { horizontal=menu.mouse_dir; menu.mouse_dir=0; }
#endif
        if (back) { change({Main, pilot_row}); return 3; }
        if (step) v.cursor = (v.cursor + step + count(v)) % count(v);
        menu.view = v;
        if (horizontal && v.cursor == 1) {
            constexpr int n = sizeof letters - 1;
            menu.letter = (menu.letter + horizontal + n) % n;
            return 1;
        }
        if (!confirm) return step || sound ? 1 : 0;
        if (v.cursor) {
            edit_name(v.cursor == 1 ? letters[menu.letter] : v.cursor == 2 ? '\b' : 0);
            return 2;
        }
        auto &name = menu.nickname;
        name.erase(name.find_last_not_of(' ') + 1);
        name.erase(0, name.find_first_not_of(' '));
        if (!port_squad_name_valid(name.c_str())) {
            menu.name_error = "INVALID NAME";
            return 3;
        }
        const PortIniEntry entry = {"name", name.c_str()};
        if (!port_ini_save_section(port_config_ini_path(), "[squad]", &entry, 1, port_log)) {
            menu.name_error = "CANNOT SAVE NAME";
            return 3;
        }
#ifdef __ANDROID__
        menu.saved_pilot=name;
#endif
        change({Main, pilot_row});
        return 2;
    }
    if (v.page == HostChoice) {
        if (back) { change({BattleChoice, 3}); return 3; }
        if (step) v.cursor ^= 1;
        menu.view = v;
        if (!confirm) return step || sound ? 1 : 0;
        if (!SDL_getenv("ZOIDS_LEGACY_SQUAD_TEST")) {
            if (v.cursor) change({NewOptions, ZOIDS_BATTLE_NORMAL});
            else {
                change({SaveList});
                menu.message = !(menu.saves & 15u);
            }
            return 2;
        }
        menu.online_load = v.cursor == 0;
        menu.online_action.action = PORT_ONLINE_SQUAD_SLOTS;
        change({OnlineSlots});
        return 2;
    }
    if (v.page == Online || v.page == OnlineSlots || v.page == OnlineIP) {
        if (back || (confirm && v.page == Online && menu.online.state == PORT_ONLINE_LOBBY_ERROR)) {
            if (v.page == OnlineIP && menu.keypad) {
                menu.keypad = false;
                menu.view.cursor = 0;
                menu.bar = {};
            } else if (v.page == OnlineIP) change({BattleChoice, 2, v.mode, v.campaign});
            else if (v.page == OnlineSlots) change({HostChoice, !menu.online_load});
            else {
                menu.online_action.action = PORT_ONLINE_LOBBY_CANCEL;
                change({BattleChoice, menu.hosting ? 3 : 2, v.mode, v.campaign});
            }
            return 3;
        }
        if (step) v.cursor = (v.cursor + step + count(v)) % count(v);
        menu.view = v;
        if (!confirm) return step || sound ? 1 : 0;
        menu.online_action.load = menu.online_load;
        if (v.page == OnlineSlots) {
            if (menu.online.slots[v.cursor].status != int(menu.online_load)) return 3;
            menu.online_action.action = PORT_ONLINE_SQUAD_HOST;
            menu.online_action.slot = v.cursor;
        } else if (v.page == OnlineIP) {
            return join_action(v.cursor);
        } else {
            if (!menu.online.can_launch) return 0;
            menu.online_action.action = PORT_ONLINE_SQUAD_LAUNCH;
        }
        return 2;
    }
    if (v.page == BattleChoice) {
        if (back && v.mode == 1) {
            change({Mission, v.campaign, 1});
            return 3;
        }
        if (back) {
            if (menu.classic_battle) {
                choice->mode = PORT_MAIN_MENU_BACK_TO_CLASSIC;
                menu.final = true;
                return 3;
            }
            change({Main, v.mode, v.mode});
            return 3;
        }
        if (step) { v.cursor ^= 2; sound = 1; }
        if (horizontal) { v.cursor = (v.cursor & 2) | (horizontal > 0); sound = 1; }
        if (v.cursor >= count(v)) v.cursor = 2;
        menu.view = v;
        if (!confirm) return sound;
        menu.hosting = v.cursor == 3;
        menu.online_load = false;
        if (v.cursor == 2) open_join(v.mode);
        else if (v.mode == 1) {
            if (menu.hosting) change({NewLoad, 0, 1, v.campaign});
            else if (v.cursor == 0) {
                change({SaveList, 0, 1, v.campaign});
                menu.message = !(menu.saves & (15u << (v.campaign ? 8 : 4)));
            } else change({NewOptions, 0, 1, v.campaign});
        } else if (menu.hosting) {
            change({HostChoice});
        } else if (v.cursor == 0) {
            change({SaveList});
            menu.message = !(menu.saves & 15u);
        } else change({NewOptions, ZOIDS_BATTLE_NORMAL});
        return 2;
    }
    if (v.page == Config) {
        if (back && menu.tab >= PORT_CONFIG_MAIN_COUNT) {
            change_tab(main_tab(menu.tab), -1);
            return 3;
        }
        if (back) {
            const bool save_pc = settings_signature() != menu.config_before;
            const bool save_vanilla = audio_signature() != menu.audio_before || menu.cheats != menu.cheats_before;
            const bool farm = suspended_title.has_value();
            if (!farm) change({Main,6,6,0});
            /* Vanilla card saving pumps frames. Never hold the menu mutex
               across it: render holds gfx_lock while drawing this menu. */
            guard.unlock();
            if (save_pc) {
                port_config_save();
                SDL_Log("scene config saved");
            }
            if (save_vanilla) port_vcfg_save();
            if (farm) port_farm_config_close();
            SDL_Log("scene config save complete");
            return 3;
        }
        if (tab || menu.clicked_tab >= 0) {
            int target = menu.clicked_tab >= 0 ? menu.clicked_tab : (main_tab(menu.tab)+tab+PORT_CONFIG_MAIN_COUNT)%PORT_CONFIG_MAIN_COUNT;
            menu.clicked_tab = -1;
            if (target != menu.tab) change_tab(target, tab ? tab : target > menu.tab ? 1 : -1);
            return 1;
        }
        if (step) { v.cursor = (v.cursor+step+count(v))%count(v); sound = 1; }
        menu.view = v;
        horizontal = menu.mouse_dir ? menu.mouse_dir : horizontal;
        menu.mouse_dir = 0;
        if (horizontal || confirm) {
            if (menu.tab == PORT_CONFIG_GAMEPLAY && v.cursor == cheats_row) {
                if (!confirm && horizontal < 0) return sound;
                change_tab(PORT_CONFIG_CHEATS, 1);
                return 2;
            }
            if (menu.tab == PORT_CONFIG_CHEATS) {
                if (!confirm || !port_voice_cheat_unlock(v.cursor)) return sound;
                menu.cheats = port_voice_cheat_mask();
                return 2;
            }
            if (int page = graphics_page(menu.tab, v.cursor); page >= 0) {
                if (!confirm && horizontal < 0) return sound;
                change_tab(page, 1);
                return 2;
            }
            int changed = 0;
            if (menu.tab == PORT_CONFIG_GAMEPLAY) {
                static const int options[]={3,4,5,6};
                int option=options[v.cursor], old=port_vcfg_get(option);
                int values=port_vcfg_value_count(option);
                port_vcfg_set(option,(old+(horizontal ? horizontal : 1)+values)%values);
                changed=old!=port_vcfg_get(option);
                } else if (menu.tab == PORT_CONFIG_AUDIO && v.cursor < 3) {
                int old = port_vcfg_get(v.cursor);
                port_vcfg_set(v.cursor,std::clamp(old+(horizontal ? horizontal : 1),0,10));
                changed = old != port_vcfg_get(v.cursor);
            } else {
                int row = menu.tab == PORT_CONFIG_AUDIO ? v.cursor-3 : v.cursor;
                changed = port_menu_setting_change(menu.tab,row,horizontal ? horizontal : 1,confirm);
            }
            if (changed) {
                if (menu.tab==PORT_CONFIG_GAMEPLAY) {
                    static const char *labels[]={"RUMBLE","VS TIME LIMIT","VS MODE","BP LIMIT"};
                    static const int options[]={3,4,5,6};
                    int option=options[v.cursor];
                    SDL_Log("scene config: %s=%s",labels[v.cursor],
                        port_vcfg_value_label(option,port_vcfg_get(option)));
                } else if (menu.tab == PORT_CONFIG_AUDIO && v.cursor < 3) {
                    SDL_Log("scene config: %s=%d", port_vcfg_label(v.cursor), port_vcfg_get(v.cursor));
                } else {
                    PortMenuSetting s; port_menu_setting_get(menu.tab,menu.tab == PORT_CONFIG_AUDIO ? v.cursor-3 : v.cursor,&s);
                    SDL_Log("scene config: %s=%s",s.label,s.value);
                }
                return 2;
            }
        }
        return sound;
    }
    if (back) {
        if (v.page == Main) return 0;
        if (v.page == Quit) { change({Main, quit_row}); return 3; }
        if (v.page == SaveList || v.page == NewOptions) {
            if (v.mode == 0 && menu.hosting) change({HostChoice, v.page == NewOptions});
            else if (v.mode == 1 && (menu.hosting || menu.online.story_connected))
                change({NewLoad, v.page == SaveList, 1, v.campaign});
            else change({BattleChoice, v.page == NewOptions, v.mode, v.campaign});
        } else if (v.page == Mission) {
            if (menu.classic_battle) { choice->mode = PORT_MAIN_MENU_BACK_TO_CLASSIC; menu.final = true; }
            else change({Main, 1, 1});
        } else if (v.page == NewLoad && v.mode == 1)
            change({BattleChoice, 3, 1, v.campaign});
        else if (v.page == NewLoad || v.page == Versus) change({Main, v.mode, v.mode, 0});
        return 3;
    }
    if (step) {
        v.cursor = (v.cursor + step + count(v)) % count(v);
        menu.message = false;
        sound = 1;
    }
    menu.view = v;
    if (!confirm) return sound;
    if (v.page == Main) {
        if (v.cursor == quit_row) change({Quit});
        else if (v.cursor == pilot_row) {
            menu.nickname.clear();
            menu.letter = 0;
            menu.name_error = nullptr;
            port_ini_load_section(port_config_ini_path(), "[squad]", [](const char *key, const char *value, void *) {
                if (!strcmp(key,"name") && strlen(value) < SQUAD_NAME_BYTES && port_squad_name_valid(value))
                    menu.nickname = value;
            }, nullptr);
            change({PilotName});
        }
        else if (v.cursor == 1) change({Mission, 0, 1});
        else if (v.cursor == 0) change({BattleChoice});
        else if (v.cursor == 2 || v.cursor == 3) change({Versus, 0, v.cursor, 0});
        else if (v.cursor == 6) {
            open_config();
        }
        else { *choice = {port_main_menu_mode(v.cursor), 0, -1, -1, 0}; menu.final = true; }
    } else if (v.page == Quit) {
        if (!v.cursor) { change({Main, quit_row}); return 3; }
        // Use the same shutdown path as closing the window.
        SDL_Event event{};
        event.type = SDL_EVENT_QUIT;
        if (!SDL_PushEvent(&event)) {
            SDL_Log("Quit request failed: %s", SDL_GetError());
            return 3;
        }
        menu.final = true;
        return 2;
    } else if (v.page == Mission) {
        menu.hosting = false;
        change({menu.online.story_connected ? NewLoad : BattleChoice, 0, 1, v.cursor});
    } else {
        if (v.page == NewLoad && v.cursor == 1) {
            change({SaveList, 0, v.mode, v.campaign});
            const int shift = v.mode == 0 ? 0 : v.campaign ? 8 : 4;
            menu.message = (((menu.saves >> shift) & 15u) == 0);
            return 2;
        }
        if (v.page == NewLoad && v.cursor == 0) {
            change({NewOptions, 0, v.mode, v.campaign});
            return 2;
        }
        if (v.page == SaveList || v.page == NewOptions) {
            PortMainMenuChoice selected{v.mode, v.campaign, PORT_MAIN_MENU_SELECTOR_NEW, -1, v.cursor};
            if (v.page == SaveList) {
                int mask_shift = v.mode == 0 ? 0 : v.campaign ? 8 : 4;
                unsigned mask = (menu.saves >> mask_shift) & 15u;
                if (!(mask & (1u << v.cursor))) {
                    menu.message = true;
                    return 3;
                }
                menu.selected_slot = v.cursor;
                selected = {v.mode, v.campaign, PORT_MAIN_MENU_SELECTOR_LOAD, v.cursor, 0};
            }
            if (v.mode == 1 && menu.hosting) {
                menu.online_action.action = PORT_ONLINE_STORY_HOST;
                menu.online_action.story = selected;
            } else {
                selected.host_room = v.mode == 0 && menu.hosting;
                *choice = selected;
                menu.final = true;
            }
            return 2;
        }
        *choice = {v.mode, v.campaign, v.page == Versus ? 1-v.cursor : v.cursor, -1, 0};
        menu.final = true;
    }
    SDL_Log("scene menu: %s / %s", breadcrumb(v), rows(v)[v.cursor]);
    return 2;
}

static void draw_menu_locked(ImDrawList *dl, const LayoutTransform &lt, Uint32 now, bool terminal);

bool draw_main_menu(ImDrawList *dl, const LayoutTransform &lt, Uint32 now) {
    std::lock_guard<std::mutex> guard(lock);
    if (suspended_title) return false;
    draw_menu_locked(dl,lt,now,false);
    return menu.view.page == Config;
}

bool draw_farm_config(ImDrawList *dl, const LayoutTransform &lt, Uint32 now) {
    std::lock_guard<std::mutex> guard(lock);
    if (!suspended_title || menu.view.page != Config) return false;
    draw_menu_locked(dl,lt,now,true);
    return true;
}

// Battle Legends uses neutral CONFIG panels with orange for the current selection.
static ImU32 config_accent() {
    return bl_palette::active() ? bl_palette::orange : VS3_GOLD;
}

static void config_focus(ImDrawList *dl, const LayoutTransform &lt, float x, float y,
                         float w, float h, float alpha, bool tab = false) {
    if (bl_palette::active()) {
        rect(dl,lt,x,y,w,h,scale_alpha(bl_palette::orange,alpha));
        rect(dl,lt,x,y,w,2,scale_alpha(IM_COL32(255,184,95,255),alpha));
        return;
    }
    as_bar(dl, lt, x, y, w, h, nullptr, AsState::Selected, AlignH::Left, 0, alpha,
           tab ? HudColorRole::Header : HudColorRole::Action);
    if (!tab) rect(dl, lt, x+2, y+2, 6, h-4, scale_alpha(config_accent(), alpha));
}

static void graphics_details(ImDrawList *dl, const LayoutTransform &lt, float x, float end,
                             const PortMenuSetting &setting, bool terminal, float opacity) {
    const float w = end-x;
    const bool bl = bl_palette::active();
    const ImU32 accent = scale_alpha(config_accent(),opacity);
    rect(dl,lt,x,326,w,612,scale_alpha(bl ? IM_COL32(39,39,39,255) : IM_COL32(3,17,35,229),opacity*(terminal ? 1.f : .9f)));
    rect(dl,lt,x,326,w,3,accent);

    auto paragraph = [&](ImFont *font, float size, float y, ImU32 ink, const char *str) {
        str = port_tr(str);
        font = text_font(font, str);
        if (!font || !str) return y;
        const float wrap = lt.len_px(w-56);
        const float px = lt.len_px(size);
        dl->AddText(font,px,lt.to_px(x+28,y),ink,str,nullptr,wrap);
        return y + font->CalcTextSizeA(px,10000,wrap,str).y / lt.scale;
    };
    const float title_end = paragraph(font_main,29,358,accent,setting.label);
    rect(dl,lt,x+28,title_end+22,w-56,1,scale_alpha(bl ? IM_COL32(135,135,135,255) : AS_BAR,opacity*.6f));
    paragraph(font_message,34,title_end+50,scale_alpha(AS_TEXT,opacity),setting.description);
    if (setting.restart)
        paragraph(font_stats,21,876,accent,"RESTART REQUIRED");
}

static PortMenuSetting setting_at(int tab, int r) {
    PortMenuSetting s{};
    if (tab == PORT_CONFIG_CHEATS) {
        s.label = port_voice_cheat_label(r);
        s.kind = PORT_SETTING_ACTION;
        std::snprintf(s.value, sizeof s.value, "%s", r == PORT_CHEAT_WEAPONS ?
                      (menu.cheats & (1 << r) ? "ON" : "OFF") :
                      (menu.cheats & (1 << r) ? "UNLOCKED" : "UNLOCK"));
    } else if (tab == PORT_CONFIG_GAMEPLAY && r == cheats_row) {
        s.label = "CHEATS";
        s.kind = PORT_SETTING_ACTION;
        std::snprintf(s.value, sizeof s.value, ">");
    } else if (tab==PORT_CONFIG_GAMEPLAY) {
        static const char *labels[]={"RUMBLE","VS TIME LIMIT","VS MODE","BP LIMIT"};
        static const int options[]={3,4,5,6};
        int option=options[r], val=port_vcfg_get(option);
        s.label=labels[r]; s.kind=PORT_SETTING_CHOICE;
        std::snprintf(s.value,sizeof s.value,"%s",port_vcfg_value_label(option,val));
        if (option==4)
            for (char *p=s.value;*p;++p) *p=(char)std::toupper((unsigned char)*p);
    } else if (tab==PORT_CONFIG_AUDIO && r<3) {
        static const char *labels[]={"MUSIC","VOICES","SOUND EFFECTS"};
        s.label=labels[r]; s.kind=PORT_SETTING_SLIDER;
        int val=port_vcfg_get(r); std::snprintf(s.value,sizeof s.value,"%d",val);
        s.fraction=val/10.f;
    } else if (int page = graphics_page(tab, r); page >= 0) {
        s.kind = PORT_SETTING_ACTION;
        s.label = config_tabs[page];
        s.description = graphics_help[page - PORT_CONFIG_MAIN_COUNT];
        std::snprintf(s.value, sizeof s.value, ">");
    } else {
        port_menu_setting_get(tab,tab==PORT_CONFIG_AUDIO?r-3:r,&s);
    }
    return s;
}

#ifdef __ANDROID__
static void android_submenu(ImDrawList *dl) {
    mobile_ui::Canvas c(dl);
    const View &v=menu.view;
    const bool pilot=v.page==PilotName, ip=v.page==OnlineIP;
    const bool slots=v.page==SaveList || v.page==OnlineSlots;
    const bool keypad=ip && menu.keypad;
    const bool compact=!pilot && !ip && !slots;
    const float width=compact ? 280.f : 404.f;
    const float x=c.w-width-40;
    // Keep back within the same thumb arc as the choices.
    if (compact) {
        c.bar(x+width-116,352,132,48,false);
        c.label(port_tr("BACK"),x+width-82,376,88,17,c.white,true);
        const float bx=x+width-94;
        for (int d : {-1,1}) dl->AddLine(c.p(bx-5,376),c.p(bx+4,376+d*9),c.white,2*c.scale);
        if (c.tap(x+width-116,352,132,48)) menu.mouse=2;
    } else {
        c.back(x-40,10);
        if (c.tap(x-40,10,48,48)) menu.mouse=2;
    }
    if (ImGui::IsMouseClicked(1)) menu.mouse=2;
    const float top=compact ? 156.f-count(v)*27.f : 14.f;
    const char *title=pilot ? "PILOT NAME" : ip ? "JOIN  /  HOST IPV4" : port_tr(breadcrumb(v));
    c.bar(x+16,top,width,40,true,title,19,HudColorRole::Header);
    if (pilot || ip) {
        auto field=pilot ? menu.nickname+"|" : menu.address.text;
        c.box(x+16,68,404,48,c.tile,10,c.line);
        c.label(field.empty()?"IPV4":field.c_str(),x+26,92,384,20,c.white,true);
    }
    auto choose=[&](int i) { menu.hover=i; menu.mouse=1; };
    for (int i=0;i<count(v);++i) {
        bool active=i==v.cursor;
        int cols=keypad ? 4 : 1;
        float w=(width+8)/cols-8, h=keypad ? 46 : pilot || ip ? 50 : slots ? 64 : 48;
        float a=x+16+(i%cols)*(w+8);
        float y=(pilot || ip ? 126 : slots ? 68 : top+52)+(i/cols)*(h+8);
        if (keypad && i<2) { a=x+16+i*206; w=198; }
        if (keypad && i>=2) { a=x+16+((i-2)%4)*103; y=180+((i-2)/4)*54; }
        if (v.page==BattleChoice) {
            static const AsIcon icons[]={AsIcon::Load,AsIcon::Zoid,AsIcon::Entry,AsIcon::Battle};
            c.icon(a,y,h,icons[i],active);
            c.bar(a+h+5,y,w-h-5,h,active,port_tr(row_label(v,i)),20);
            if (c.tap(a,y,w,h)) choose(i);
            continue;
        }
        c.bar(a,y,w,h,active);
        ImU32 ink=c.white;
        if (slots) {
            char name[32],info[96];
            std::snprintf(name,sizeof name,"%s %d",port_tr("SLOT"),i+1);
            if (v.page==SaveList) {
                int index=(v.mode==0 ? 0 : v.campaign ? 8 : 4)+i;
                const auto &save=menu.save_info[index];
                if (menu.saves & (1u<<index))
                    std::snprintf(info,sizeof info,"STAGE %02d   ZOIDS %02d   %d BP    %02d:%02d   %04d-%02d-%02d",
                        save.stage,save.zoids,save.money,save.play_time/3600,(save.play_time/60)%60,save.year,save.month,save.day);
                else std::snprintf(info,sizeof info,"%s",port_tr("EMPTY SLOT"));
            } else {
                const auto &slot=menu.online.slots[i];
                if (slot.status>0) std::snprintf(info,sizeof info,"%s %u / 10    %u BP",
                    port_tr(slot.stage==10?"CLEAR - REPLAY WITH GEAR":"STAGE"),slot.stage,slot.bp);
                else std::snprintf(info,sizeof info,"%s",port_tr(slot.status?"UNREADABLE":"EMPTY SLOT"));
            }
            c.label(name,a+16,y+21,w-32,17,ink);
            c.label(info,a+16,y+45,w-32,16,c.white,false,true);
        } else if (pilot && i==1) {
            char letter[]={letters[menu.letter],0};
            c.label("<",a,y+25,66,24,ink,true);
            c.label(*letter==' '?port_tr("SPACE"):letter,a+66,y+25,w-132,20,ink,true);
            c.label(">",a+w-66,y+25,66,24,ink,true);
            if (c.tap(a,y,w,h)) {
                menu.hover=i;
                if (c.tap(a,y,66,h)) menu.mouse_dir=-1;
                else if (c.tap(a+w-66,y,66,h)) menu.mouse_dir=1;
                else menu.mouse=1;
            }
            continue;
        } else c.label(port_tr(row_label(v,i)),a+10,y+h/2,w-20,19,ink,true);
        if (c.tap(a,y,w,h)) choose(i);
    }
    const char *hint=pilot ? (menu.name_error ? menu.name_error : "Toca la letra para añadirla") :
        ip && menu.address.error ? menu.address.error :
        menu.message ? port_tr("NO SAVED GAME FOUND FOR THIS CAMPAIGN") :
        v.page==NewOptions ? port_tr(new_option_description(v)) :
        (v.page==Online || ip || v.page==OnlineSlots) && menu.online.message[0] ? menu.online.message :
        nullptr;
    if (hint && *hint) {
        float y=compact ? std::min(314.f,top+52+56*count(v)) : 364;
        c.box(x+16,y,width,34,c.panel,0);
        c.label(hint,x+22,y+17,width-12,17,c.white,true,true);
    }
}

static void android_settings(ImDrawList *dl) {
    mobile_ui::Canvas c(dl);
    bool listening=port_input_listening()>=0;
    dl->AddRectFilled(dl->GetClipRectMin(),dl->GetClipRectMax(),
                      c.legends ? IM_COL32(18,16,14,255) : IM_COL32(14,23,36,255));
    c.back(16,12);
    c.label("CONFIG",76,28,148,22,c.white);
    c.label(menu.tab>=PORT_CONFIG_MAIN_COUNT ? "Volver" : "Guardar y volver",76,49,148,14,c.muted,false,true);
    if (!listening && (c.tap(16,12,210,48) || ImGui::IsMouseClicked(1))) menu.mouse=2;
    int tab=menu.tab;
    for (int i=0;i<PORT_CONFIG_MAIN_COUNT;++i) {
        float y=70+i*47;
        bool active=main_tab(tab)==i;
        c.bar(16,y,198,43,active);
        c.label(port_tr(config_tabs[i]),31,y+21,169,17,c.white);
        if (!listening && c.tap(16,y,198,43)) menu.clicked_tab=i;
    }
    const float x=228, width=c.w-x-16, end=x+width;
    c.box(x,14,width,384,c.legends ? c.panel : IM_COL32(19,30,48,255),0,c.line);
    const int n=config_rows(tab), cursor=menu.view.cursor, per=5;
    const int first=cursor/per*per;
    c.label(port_tr(config_tabs[tab]),x+18,40,width-210,18,c.accent);
    if (n>per) {
        char page[32];
        std::snprintf(page,sizeof page,"%d / %d",first/per+1,(n+per-1)/per);
        c.label(page,end-125,40,68,15,c.white,true);
        for (int dir : {-1,1}) {
            float a=end-113+dir*56;
            c.bar(a,20,44,40,false);
            c.label(dir<0?"<":">",a,40,44,21,c.accent,true);
            if (!listening && c.tap(a,20,44,40))
                menu.hover=dir<0 ? (first ? first-per : (n-1)/per*per) : first+per<n ? first+per : 0;
        }
    }
    for (int r=first;r<std::min(n,first+per);++r) {
        PortMenuSetting s=setting_at(tab,r);
        float y=65+58*(r-first), a=end-230;
        bool active=r==cursor, disabled=s.kind==PORT_SETTING_DISABLED;
        bool adjust=s.kind==PORT_SETTING_CHOICE || s.kind==PORT_SETTING_SLIDER;
        if (active) c.box(x+8,y,width-16,54,c.tile,0,c.accent);
        c.label(port_tr(s.label),x+18,y+27,width-262,17,disabled ? c.muted : c.white);
        if (adjust) {
            for (int dir : {-1,1}) {
                float b=dir<0 ? a : end-60;
                c.bar(b,y+5,44,44,false);
                c.label(dir<0?"<":">",b,y+27,44,20,c.accent,true);
            }
            if (s.kind==PORT_SETTING_SLIDER) {
                c.box(a+52,y+38,110,4,c.panel,2);
                c.box(a+52,y+38,110*s.fraction,4,c.accent,2);
            }
        }
        const char *value=s.value[0] ? port_tr(s.value) : ">";
        if (s.kind==PORT_SETTING_TOGGLE) {
            bool on=!strcmp(s.value,"ON");
            c.box(end-84,y+11,64,32,on ? c.accent : c.tile,16,c.line);
            dl->AddCircleFilled(c.p(end-(on ? 36 : 68),y+27),11*c.scale,on ? c.dark : c.white);
        } else c.label(value,a+(adjust?48:0),y+26,adjust?118:214,16,c.accent,true);
        if (!listening && !disabled && c.tap(x+8,y,width-16,54)) {
            menu.hover=r;
            if (adjust && c.tap(a,y,214,54))
                menu.mouse_dir=c.tap(a,y,65,54) ? -1 : 1;
            else if (!adjust) menu.mouse=1;
        }
        if (active) {
            const char *hint=listening ? "Pulsa una tecla o un botón del mando" :
                s.restart ? "Requiere reiniciar el juego" :
                tab==PORT_CONFIG_CHEATS ? port_voice_cheat_detail(r) :
                s.description ? port_tr(s.description) : "A  Confirmar     B  Volver";
            c.label(hint,x+18,374,width-36,15,c.muted,false,true);
        }
    }
}
#endif

static void draw_menu_locked(ImDrawList *dl, const LayoutTransform &lt, Uint32 now, bool terminal) {
    if (!terminal && port_scene_fade_alpha() > 0.f) { menu.revealed = 0; return; }
#ifdef __ANDROID__
    if (menu.view.page!=Main && menu.view.page!=Config) { android_submenu(dl); return; }
    if (menu.view.page==Config) {
        if (!terminal && port_input_preview_held() &&
            (main_tab(menu.tab)==PORT_CONFIG_GRAPHICS || menu.tab==PORT_CONFIG_RENDERING ||
             menu.tab==PORT_CONFIG_DISPLAY)) return;
        android_settings(dl);
        return;
    }
#endif
    if (!menu.revealed) menu.revealed = now;
    float alpha = terminal ? 1.f : ease(float(now-menu.revealed)/350.f);
    float w = 1440 + 2*lt.edge_shift, edge = -lt.edge_shift;
    float left = edge + w*.06f;
    float entrance = -32*(1-alpha);
    auto color = [alpha](int r, int g, int b, int a) { return IM_COL32(r,g,b,int(a*alpha)); };
    const bool preview = menu.view.page == Config && !terminal &&
        (main_tab(menu.tab) == PORT_CONFIG_GRAPHICS || menu.tab == PORT_CONFIG_RENDERING ||
         menu.tab == PORT_CONFIG_DISPLAY);
    if (menu.view.page == Config) {
        if (preview && port_input_preview_held())
            return;
        float pl=left-40, pr=edge+w*.94f+40;
        const bool bl = bl_palette::active();
        const ImU32 frame = bl ? IM_COL32(53,53,53,255) : VS3_NAVY;
        if (terminal) dl->AddRectFilled(dl->GetClipRectMin(),dl->GetClipRectMax(),IM_COL32_BLACK);
        rect(dl,lt,pl,110,pr-pl,940,bl ? color(8,8,8,247) : color(3,12,26,222));
        border(dl,lt,pl,110,pr-pl,940,2,scale_alpha(frame,alpha));
        rect(dl,lt,pl,110,pr-pl,54,scale_alpha(frame,alpha));
        const float plate = terminal ? 520.f : 320.f;
        if (bl)
            config_focus(dl,lt,pl,110,plate,54,alpha,true);
        else
            as_bar(dl,lt,pl,110,plate,54,nullptr,AsState::Selected,AlignH::Left,0,alpha,HudColorRole::Header);
        for (float cx : {pl+19, pl+plate-19}) {
            dl->AddCircleFilled(lt.to_px(cx,137),lt.len_px(8),bl ? color(14,14,14,255) : color(20,16,8,255));
            dl->AddLine(lt.to_px(cx-4,141),lt.to_px(cx+4,133),scale_alpha(config_accent(),alpha),lt.len_px(2));
        }
        rect(dl,lt,pl,976,pr-pl,74,scale_alpha(frame,alpha));
        rect(dl,lt,pl,976,pr-pl,3,scale_alpha(config_accent(),alpha));
    }
    auto text = [&](const char *s,float x,float y,float size,ImU32 c,ImFont *font) {
        s = port_tr(s);
        font = text_font(font, s);
        if (font) dl->AddText(font,lt.len_px(size),lt.to_px(x+entrance,y),c,s);
    };
    if (menu.view.page == Config) {
        float right = edge+w*.94f, width = right-left;
        text(terminal ? "SYSTEM  /  CONFIG" : "CONFIG",left,119,30,
             scale_alpha(AS_TEXT_DK,alpha),font_main);
        text(config_tabs[menu.tab],left,195,38,scale_alpha(AS_TEXT,alpha),font_main);
        auto has_preview = [](int tab) {
            return main_tab(tab) == PORT_CONFIG_GRAPHICS;
        };
        const bool graphics_tab = has_preview(menu.tab);
        float tab_left = left+98, tab_width = (width-196)/PORT_CONFIG_MAIN_COUNT;
        text("LB/Q",left,280,22,color(200,200,200,220),font_stats);
        text("RB/E",right-78,280,22,color(200,200,200,220),font_stats);
        ImGuiIO &io=ImGui::GetIO();
        auto hit = [&](float x,float y,float ww,float hh) {
            ImVec2 a=lt.to_px(x,y), b=lt.to_px(x+ww,y+hh);
            return io.MousePos.x>=a.x && io.MousePos.x<b.x && io.MousePos.y>=a.y && io.MousePos.y<b.y;
        };
        bool listening = port_input_listening() >= 0;
        for (int t=0;t<PORT_CONFIG_MAIN_COUNT;++t) {
            float x=tab_left+t*tab_width;
            if (bl_palette::active() && t!=main_tab(menu.tab))
                rect(dl,lt,x,269,tab_width-5,45,color(49,49,49,255));
            if (t==main_tab(menu.tab)) config_focus(dl,lt,x,269,tab_width-5,45,alpha,true);
            const char *label = port_tr(config_tabs[t]);
            auto *font = text_font(font_main, label);
            float measured = font ? font->CalcTextSizeA(lt.len_px(22),10000,0,label).x / lt.scale : 0;
            float size = 22.f * std::min(1.f, (tab_width-18) / std::max(measured, 1.f));
            text(config_tabs[t],x+7,280,size,scale_alpha(t==main_tab(menu.tab) ? AS_TEXT_DK : (bl_palette::active() ? AS_TEXT : menu_style::muted),alpha),font_main);
            if (!listening && hit(x,265,tab_width,60) && ImGui::IsMouseClicked(0)) menu.clicked_tab=t;
        }
        float progress = menu.tab_changed ? ease(float(now-menu.tab_changed)/120.f) : 1.f;
        auto content = [&](int tab,float offset,float opacity,bool current) {
            int n=config_rows(tab);
            const bool graphics = has_preview(tab);
            const float list_width = graphics ? width*.58f : width;
            const float list_end = left + list_width + offset;
            if (graphics && !terminal)
                rect(dl,lt,left-32+offset,326,list_width+32,612,color(0,0,0,int(140*opacity)));
            const int visible=graphics?13:10;
            const bool cheats = tab == PORT_CONFIG_CHEATS;
            const float row_height=cheats ? 86.f : graphics ? 45.f : 53.f;
            const float row_top=graphics?332.f:353.f;
            int cursor=current?menu.view.cursor:0;
            int first=std::clamp(cursor-visible+1,0,std::max(0,n-visible));
            auto c=[&](int r,int g,int b,int a){return color(r,g,b,int(a*opacity));};
            // Keep the highlighted graphics row and its description on the same frame.
            float selected = float(cursor-first);
            if (current && !graphics) selected = menu.bar.update(selected,now,120);
            selected *= row_height;
            float yy=row_top+selected;
            config_focus(dl,lt,left-32+offset,yy-(graphics?6.f:8.f),
                              list_width+32,cheats ? 48.f : row_height-2,opacity*alpha);
            for (int r=first;r<std::min(n,first+visible);++r) {
                PortMenuSetting s=setting_at(tab,r);
                float y=row_top+(r-first)*row_height, x=left+offset;
                const bool orange = bl_palette::active() && r == cursor;
                const ImU32 contrast = c(12,12,12,255);
                bool disabled=s.kind==PORT_SETTING_DISABLED;
                text(s.label,x,y,graphics?22.f:(disabled?25.f:27.f),orange?contrast:disabled?c(120,120,120,170):
                    r==cursor?c(255,255,255,255):c(210,210,210,220),font_main);
                if (graphics && r==cursor)
                    graphics_details(dl,lt,list_end+32,right+offset,s,terminal,alpha*opacity);
                if (!graphics && s.restart) text("(requires restart)",
                    x+width*.46f,y+6.f,16.f,orange?contrast:c(190,190,190,200),font_stats);
                char value[80];
                if (s.kind==PORT_SETTING_CHOICE) std::snprintf(value,sizeof value,"< %s >",port_tr(s.value));
                else std::snprintf(value,sizeof value,"%s",port_tr(s.value));
                float value_size=graphics?21.f:23.f;
                auto *value_font=text_font(font_stats, value);
                float value_width=value_font ? value_font->CalcTextSizeA(lt.len_px(value_size),10000,0,value).x/lt.scale : 0;
                text(value,list_end-value_width-12,y+2,value_size,orange?contrast:c(235,235,235,255),font_stats);
                if (cheats) {
                    text(port_voice_cheat_detail(r), x, y+44, 26, c(222,230,240,255), font_message);
                }
                if (s.palette_preview) {
                    const ImU32 swatches[] = {
                        hud_menu_ramp(HudColorRole::Battle).light,
                        hud_menu_ramp(HudColorRole::Action).light,
                        hud_menu_ramp(HudColorRole::Header).light,
                    };
                    for (int i = 0; i < IM_ARRAYSIZE(swatches); ++i)
                        rect(dl, lt, right + offset - value_width - 136 + i * 30, y + 6,
                             24, 22, scale_alpha(swatches[i], opacity));
                }
                if (s.kind==PORT_SETTING_SLIDER) {
                    float bx=list_end-(graphics?280.f:350.f);
                    dl->AddRectFilled(lt.to_px(bx,y+13),lt.to_px(bx+180,y+23),orange ? c(255,220,176,230) : c(90,90,90,180));
                    dl->AddRectFilled(lt.to_px(bx,y+13),lt.to_px(bx+180*s.fraction,y+23),
                                      orange ? contrast : scale_alpha(config_accent(),opacity*alpha));
                }
                const float divider = y + (cheats ? 76.f : graphics ? 30.f : 45.f);
                dl->AddLine(lt.to_px(x,divider),lt.to_px(list_end,divider),c(255,255,255,35));
                const float hit_y = y-(graphics?6.f:8.f);
                if (current && progress==1 && !listening && hit(left-30,hit_y,list_width+30,row_height)) {
                    if (io.MouseDelta.x || io.MouseDelta.y || ImGui::IsMouseClicked(0)) menu.hover=r;
                    if (ImGui::IsMouseClicked(0)) {
                        menu.mouse=1;
                        if (s.kind==PORT_SETTING_SLIDER || s.kind==PORT_SETTING_CHOICE)
                            menu.mouse_dir=hit(left-30,hit_y,list_width*.75f,row_height)?-1:1;
                    }
                }
            }
        };
        dl->PushClipRect(lt.to_px(left-40,graphics_tab?320.f:335.f),lt.to_px(right+5,graphics_tab?950.f:885.f),true);
        if (progress<1) content(menu.old_tab,-menu.tab_direction*width*progress,1-progress,false);
        content(menu.tab,menu.tab_direction*width*(1-progress),progress,true);
        dl->PopClipRect();
        const int rows = count(menu.view);
        if (rows > (graphics_tab?13:10)) {
            char position[40];
            std::snprintf(position, sizeof position, "%d / %d   UP / DOWN TO SCROLL", menu.view.cursor + 1, rows);
            text(position, left, 895, 19, color(190,190,190,220), font_stats);
        }
        PortMenuSetting selected{};
        const char *description = nullptr;
        if (menu.tab==PORT_CONFIG_AUDIO && menu.view.cursor<3) {
            static const char *descriptions[]={"Adjust music volume.","Adjust voice volume.","Adjust sound effects volume."};
            description=descriptions[menu.view.cursor];
        } else if (menu.tab == PORT_CONFIG_CHEATS) {
            description = "Unlocks are saved when you leave Config.";
        } else if (menu.tab==PORT_CONFIG_GAMEPLAY) {
            static const char *descriptions[]={
                "Enable or disable controller vibration.",
                "Adjust the time limit for VS, Fist and 4P modes.",
                port_vcfg_get(5)==0
                    ? "Mode 1 selects the first split-screen layout for VS and Fist."
                    : "Mode 2 selects the second split-screen layout for VS and Fist.",
                "Sets the BP cap: No Limit, 100,000 BP, or 300,000 BP.",
                "Manage unlocks and garage options."
            };
            description=descriptions[menu.view.cursor];
        } else if (!graphics_tab) {
            port_menu_setting_get(menu.tab,menu.tab==PORT_CONFIG_AUDIO?menu.view.cursor-3:menu.view.cursor,&selected);
            description=selected.description;
        }
        if (!graphics_tab)
            text(listening?"Press a key or pad button...  ESC cancels":description,
                left,936,24,color(220,220,220,230),font_message);
        const bool opens_page = graphics_page(menu.tab, menu.view.cursor) >= 0 ||
                                (menu.tab == PORT_CONFIG_GAMEPLAY && menu.view.cursor == cheats_row);
        const char *action = opens_page ? "A  Open" : "A  Change / Rebind";
        if (menu.tab == PORT_CONFIG_CHEATS)
            action = menu.view.cursor == PORT_CHEAT_WEAPONS ? "A  Toggle" : menu.cheats & (1 << menu.view.cursor) ? "UNLOCKED" : "A  Unlock";
#ifdef __ANDROID__
        android_touch_area(lt.to_px(left,968),lt.to_px(left+340,1050),0x100);
        android_touch_area(lt.to_px(left+340,968),lt.to_px(left+630,1050),0x200);
#endif
        text(action,left,993,27,color(240,240,240,255),font_message);
        text(menu.tab >= PORT_CONFIG_MAIN_COUNT ? "B  Back" : "B  Save & Back",left+350,993,27,color(240,240,240,255),font_message);
        if (preview) {
            const ImU32 accent = scale_alpha(bl_palette::active() ? AS_TEXT : config_accent(), alpha);
            const float x = left + width * .46f;
            border(dl,lt,x,990,110,43,2,accent);
            draw_box_text(dl,font_message,25,"Tab / Y",lt,x,990,110,43,AlignH::Center,accent);
            draw_box_text(dl,font_message,24,port_tr("Hold to hide UI"),lt,x+122,990,
                          width * .27f - 122,43,AlignH::Left,accent);
        }
        if (!opens_page && menu.tab != PORT_CONFIG_CHEATS) text("LEFT / RIGHT  Adjust",preview ? left + width * .75f : right-325,993,23,color(190,190,190,230),font_message);
        if (!listening && ImGui::IsMouseClicked(1)) menu.mouse=2;
        return;
    }
    const auto layout=menu_layout(menu.view,lt);
    const float cx=layout.cx, top=layout.top, spacing=layout.step;
    float slide = menu.changed ? ease(float(now-menu.changed)/220.f) : 1.f;
    auto centered = [&](const char *s,float center,float y,float size,ImU32 c,ImFont *font,bool translate=true,float limit=FLT_MAX) {
        if (translate) s = port_tr(s);
        font = text_font(font, s);
        if (!font) return;
        float width=font->CalcTextSizeA(lt.len_px(size),10000,0,s).x/lt.scale;
        const float max_width=std::min(limit,2*std::max(0.f,std::min(cx-edge,edge+w-cx)-12));
        if (width>max_width) {
            size*=max_width/width;
            width=max_width;
        }
        int a=(c>>24)&255;
#ifdef __ANDROID__
        const bool outline=true;
#else
        const bool outline=menu.view.page != Main;
#endif
        if (outline) {
            // Keep labels readable against bright skies without a backing panel.
            for (float dx : {-1.5f,1.5f})
                for (float dy : {-1.5f,1.5f})
                    dl->AddText(font,lt.len_px(size),lt.to_px(center-width/2+entrance+dx,y+dy),
                                IM_COL32(0,0,0,a*3/4),s);
        }
        dl->AddText(font,lt.len_px(size),lt.to_px(center-width/2+entrance+2,y+2),
                    IM_COL32(0,0,0,int(a*170/255)),s);
        dl->AddText(font,lt.len_px(size),lt.to_px(center-width/2+entrance+1,y+1),
                    IM_COL32(0,0,0,int(a*120/255)),s);
        dl->AddText(font,lt.len_px(size),lt.to_px(center-width/2+entrance,y),c,s);
        dl->AddText(font,lt.len_px(size),lt.to_px(center-width/2+entrance+.6f,y),c,s);
    };
    auto list = [&](const View &v,float offset,float opacity,bool current) {
        auto c=[&](int r,int g,int b,int a) { return color(r,g,b,int(a*opacity)); };
        auto box=menu_layout(v,lt);
        box.cx+=offset;
        const float x0=box.left()+entrance, view_top=box.top, view_spacing=box.step;
        const float a=alpha*opacity;
        const bool grid=v.page==BattleChoice, join=v.page==OnlineIP;
        const bool slots=v.page==SaveList || v.page==OnlineSlots;
        const bool pilot=v.page==PilotName;
#ifdef __ANDROID__
        if (v.page==Main) {
            centered(breadcrumb(v),box.cx,view_top-57,34,scale_alpha(VS3_GOLD,a),font_stats);
        } else
#endif
        if (!join && !pilot) {
            const char *title=port_tr(breadcrumb(v));
            const float measured=font_stats ? font_stats->CalcTextSizeA(lt.len_px(19),FLT_MAX,0,title).x/lt.scale : 0;
            const float size=19.f*std::min(1.f,(box.width-40)/std::max(1.f,measured));
            centered(title,box.cx,view_top-44,size,scale_alpha(AS_CYAN_HI,a),font_stats);
        }
        if (grid) {
            for (int i=0;i<count(v);++i) {
                const float x=box.cell_x(i), y=box.cell_y(i);
                if (!(i%2))
                    centered(i ? "ONLINE" : "SINGLE PLAYER",box.cx-146,y+4,22,
                             scale_alpha(i/2==v.cursor/2 ? AS_TEXT : menu_style::muted,a),font_main);
                if (i==v.cursor)
                    rect(dl,lt,x+entrance-58,y+34,116,2,scale_alpha(AS_CYAN_HI,a));
                centered(battle_rows[i],x,y+4,21,scale_alpha(i==v.cursor ? AS_CYAN_HI : AS_TEXT,a),font_main,true,140);
            }
            return;
        }
        const float selected=current && v.page==Main ? menu.bar.update(float(v.cursor),now,120) : float(v.cursor);
        const float focus_y=view_top+selected*view_spacing-5;
        if (v.page==Main) {
#ifdef __ANDROID__
            const auto tint=scale_alpha(hud_menu_ramp(HudColorRole::Action).dark,a);
            const auto gold=scale_alpha(VS3_GOLD,a);
            const float cy=focus_y+view_spacing*.5f;
            dl->AddTriangleFilled(lt.to_px(x0+14,cy-16),lt.to_px(x0+14,cy+16),lt.to_px(x0+35,cy),gold);
#else
            const auto tint=scale_alpha(AS_CYAN_DK,.8f*a);
#endif
            const float mid=box.cx+entrance;
            dl->AddRectFilledMultiColor(lt.to_px(x0,focus_y),lt.to_px(mid,focus_y+view_spacing-2),
                                        0,tint,tint,0);
            dl->AddRectFilledMultiColor(lt.to_px(mid,focus_y),lt.to_px(x0+box.width,focus_y+view_spacing-2),
                                        tint,0,0,tint);
            rect(dl,lt,mid-139,focus_y+view_spacing-3,278,2,scale_alpha(AS_CYAN_HI,a));
        } else {
            const float line = join ? 180.f : 278.f;
            rect(dl,lt,box.cx+entrance-line/2,focus_y+view_spacing-3,line,2,scale_alpha(AS_CYAN_HI,a));
        }
        if (pilot) {
            const float x = box.cx, y = view_top-94.f;
            centered("PILOT NAME",x,y-36,20,scale_alpha(AS_CYAN_HI,a),font_stats);
            centered((menu.nickname+"|").c_str(),x,y+9,30,c(245,250,255,255),font_stats,false,box.width-24);
            centered(menu.name_error ? menu.name_error :
                     v.cursor == 1 ? "LEFT / RIGHT  SELECT     A  INSERT" : "ENTER  SAVE     ESC  CANCEL",x,y+59,16,
                     menu.name_error ? c(255,155,115,255) : c(210,230,240,235),font_stats);
        }
        if (join) {
            const auto &ip = menu.address;
            const float x = box.cx, y = view_top - 94.f;
            centered("JOIN  /  HOST IPV4",x,y-36,20,c(225,240,245,230),font_stats);
            rect(dl,lt,x-184+entrance,y+51,368,2,ip.error ? c(255,110,80,255) : c(60,200,240,245));
            centered(ip.text.empty() ? "TYPE OR PASTE IP" : ip.text.c_str(),x,y+9,
                     ip.text.empty() ? 23 : 30,ip.selected ? scale_alpha(AS_CYAN_HI,a) : c(245,250,255,255),font_stats);
            centered(ip.error ? ip.error : "CTRL+V  PASTE      ENTER  CONNECT",x,y+59,16,
                     ip.error ? c(255,155,115,255) : c(210,230,240,235),font_stats);
        }
        for (int i=0;i<count(v);++i) {
            float row=view_top+i*view_spacing+(join ? 0.f : 4.f);
            char slot_label[96];
            const char *label=row_label(v,i);
            if (pilot && i == 1) {
                char letter[] = {letters[menu.letter],0};
                SDL_snprintf(slot_label,sizeof slot_label,"%s    <  %s  >",port_tr(label),
                             letter[0] == ' ' ? port_tr("SPACE") : letter);
                label=slot_label;
            }
            if (slots) {
                std::snprintf(slot_label,sizeof(slot_label),"%s %d",port_tr("SLOT"),i+1);
                label=slot_label;
            }
            float size=v.page == SaveList ? 24.f : 26.f;
#ifdef __ANDROID__
            if (v.page == Main) {
                size = 53.f;
                row = view_top+i*view_spacing-5+(view_spacing-size)*.5f;
            }
#endif
            bool occupied = v.page == OnlineSlots ? menu.online.slots[i].status == int(menu.online_load) : v.page != SaveList ||
                ((menu.saves >> (v.mode == 0 ? 0 : v.campaign ? 8 : 4)) & (1u << i));
            centered(label,box.cx,row,size,i==v.cursor ? (v.page==Main ? c(255,255,255,255) : scale_alpha(AS_CYAN_HI,a)) :
                     !occupied ? c(170,185,190,180) : c(225,235,240,225),font_main);
            if (v.page == OnlineSlots) {
                char summary[64];
                const auto &slot = menu.online.slots[i];
                if (slot.status > 0 && slot.stage == 10)
                    std::snprintf(summary, sizeof summary, "%s   %u BP", port_tr("CLEAR - REPLAY WITH GEAR"), slot.bp);
                else if (slot.status > 0)
                    std::snprintf(summary, sizeof summary, "%s   %u / 10    %u BP",port_tr("STAGE"),slot.stage,slot.bp);
                else std::snprintf(summary, sizeof summary, "%s", slot.status ? "UNREADABLE" : "EMPTY SLOT");
                centered(summary, box.cx, row+32.f, 17, scale_alpha(menu_style::muted,a), font_stats);
            }
            if (v.page == SaveList) {
                char info[64];
                const int index = (v.mode == 0 ? 0 : v.campaign ? 8 : 4) + i;
                const PortMainMenuSave &save = menu.save_info[index];
                if (occupied) std::snprintf(info,sizeof(info),"STAGE %02d  ZOIDS %02d  %d BP",
                    save.stage,save.zoids,save.money);
                else std::snprintf(info,sizeof(info),"EMPTY SLOT");
                centered(info,box.cx,row+30,16,scale_alpha(menu_style::muted,a),font_stats);
                if (occupied) {
                    char detail[64];
                    std::snprintf(detail,sizeof(detail),"%02d:%02d  %04d-%02d-%02d",
                        save.play_time/3600,(save.play_time/60)%60,save.year,save.month,save.day);
                    centered(detail,box.cx,row+50,14,scale_alpha(menu_style::muted,a),font_stats);
                }
            }
        }
    };
#ifdef __ANDROID__
    dl->PushClipRect(lt.to_px(edge,0),lt.to_px(edge+w,1080),true);
#else
    dl->PushClipRect(lt.to_px(edge,230),lt.to_px(edge+w,960),true);
#endif
#ifndef __ANDROID__
    if (slide<1 && menu.old.page != Config && menu.old.page != Online)
        list(menu.old,-w*slide,1-slide,false);
#endif
    list(menu.view,w*(1-slide),slide,true);
    dl->PopClipRect();
    if (menu.view.page == Online || menu.view.page == OnlineSlots || menu.view.page == OnlineIP) {
        if (menu.view.page == OnlineIP && menu.view.mode == 1)
            centered("MISSION MODE / 2 PLAYERS",cx,940,17,color(230,230,230,245),font_stats);
        else if (menu.online.message[0])
            centered(menu.online.message,cx,940,17,color(230,230,230,245),font_stats);
    }
    if (menu.message)
        centered("NO SAVED GAME FOUND FOR THIS CAMPAIGN",cx,936,16,color(230,230,230,240),font_stats);
    if (menu.view.page == NewOptions)
        centered(new_option_description(menu.view),cx,top+count(menu.view)*spacing+24,20,color(220,220,220,220),font_message);
#ifndef __ANDROID__
    const char *controls=port_tr("A  CONFIRM     B  BACK");
    auto *control_font=text_font(font_stats, controls);
    float controls_width=control_font ? control_font->CalcTextSizeA(lt.len_px(18),10000,0,controls).x/lt.scale : 0;
    text(controls,edge+w-70-controls_width,1000,18,color(220,220,220,200),font_stats);
#endif
    // Queue mouse actions only; game thread owns sounds and handoff decisions.
    ImGuiIO &io=ImGui::GetIO();
    if (alpha>.95f && slide==1 && !menu.final) {
        if (menu.view.page == BattleChoice) {
            for (int i = 0; i < count(menu.view); ++i) {
                const float x=layout.cell_x(i), y=layout.cell_y(i);
                const auto lo=lt.to_px(x-70,y-5), hi=lt.to_px(x+70,y+39);
                if (io.MousePos.x >= lo.x && io.MousePos.x < hi.x &&
                    io.MousePos.y >= lo.y && io.MousePos.y < hi.y &&
                    (io.MouseDelta.x || io.MouseDelta.y || ImGui::IsMouseClicked(0))) {
                    menu.hover = i;
                    if (ImGui::IsMouseClicked(0)) menu.mouse = 1;
                }
            }
            if (ImGui::IsMouseClicked(1)) menu.mouse = 2;
            return;
        }
        ImVec2 lo=lt.to_px(layout.left()+14,top-5), hi=lt.to_px(layout.left()+layout.width-14,top-5+count(menu.view)*spacing);
        if (io.MousePos.x>=lo.x && io.MousePos.x<hi.x && io.MousePos.y>=lo.y && io.MousePos.y<hi.y) {
            int row=int((io.MousePos.y-lo.y)/lt.len_px(spacing));
            if (row<count(menu.view) && (io.MouseDelta.x!=0 || io.MouseDelta.y!=0 || ImGui::IsMouseClicked(0)))
                menu.hover=row;
            if (ImGui::IsMouseClicked(0)) menu.mouse=1;
        }
        if (ImGui::IsMouseClicked(1)) menu.mouse=2;
    }
}
