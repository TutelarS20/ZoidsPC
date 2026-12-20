/* The port's own interface: Dear ImGui drawn over the game at the window's own resolution,
   on the main thread (port_window_loop). Fonts and assets live in <exe>/ui (copied from
   port/assets/ui by the build).

   It draws the battle HUD, menus, OPTION screen and the F1 PC overlay. */
#ifdef __ANDROID__
#include "android_touch.h"
#endif
#include "../src/config_file.h"
#include <cstdio>
#include <cstring>
#include <cmath>
#include <string>

#include <SDL3/SDL.h>

#include "imgui_layer.h"
#include "../src/port_vanilla_config.h"
#include "imgui_screens.h"
#include "imgui_tweak.h"
#ifdef ENABLE_DEBUG_MENU
#include "../../src/debug/debug_menu.h"
#endif
bool farm_glow_debug(float out[5]);

/* ZOIDS_PORT64: port_ui_game.h guards the newest entries with it (the game's build gets it
   from include/pc_compat.h) */
#define ZOIDS_PORT64 1

extern "C" {
#define _Noreturn [[noreturn]]
#include "../src/port.h"
#include "../src/port_ui_game.h"
#include "../src/port_debug.h"
#include "../include/port_host.h" /* port_gfx_picture_rect (gfx.c): the picture in the window */
#undef _Noreturn
long port_gfx_frame_count(void); /* gfx.c: frames the game has made */
}

namespace {

SDL_Window *window;
int width, height;
bool ui_ready, offscreen_ready, built;
std::string dir; /* <exe>/ui/ */

/* the overlay's figures, refreshed four times a second */
Uint64 stat_start;
long stat_frames;
unsigned stat_pictures;
bool overlay_visible;
ImOverlayStats overlay_pub{};

void update_overlay()
{
    Uint64 now = SDL_GetTicksNS();
    stat_pictures++;
    overlay_pub.visible = overlay_visible;
    overlay_pub.window_w = width;
    overlay_pub.window_h = height;
    overlay_pub.render_lines = 480.0 * port_config_render_scale();
    overlay_pub.aspect = port_config_aspect();
    overlay_pub.interpolate = g_port.interpolate != 0;
    overlay_pub.vsync = g_port.vsync != 0;
    if (!stat_start) {
        stat_start = now;
        stat_frames = port_gfx_frame_count();
        stat_pictures = 0;
    } else if (now - stat_start >= 250000000ull) {
        double s = (double)(now - stat_start) / 1e9;
        long frames = port_gfx_frame_count();
        overlay_pub.pictures_fps = stat_pictures / s;
        overlay_pub.game_fps = (double)(frames - stat_frames) / s;
        overlay_pub.has_rates = true;
        stat_start = now;
        stat_frames = frames;
        stat_pictures = 0;
    }
    imgui_publish_overlay(overlay_pub);
}

/* ---- the OPTION screen ------------------------------------------------------------------
   The game's thread publishes its state (port_ui_options); Dear ImGui draws it in
   port/ui/imgui_options.cpp. */
using Options = ImOptions;
SDL_Mutex *opt_lock;
Options opt_pub;     /* last published, under opt_lock */

/* ---- the title screen's menus ---------------------------------------------------------
   The main menu, NEW / LOAD GAME, the VS games, Republic / Empire: the game's draw functions
   publish every frame their labels and cursor, the message line and PRESS START (shown while
   published). ImGui animates the latest snapshot on the render thread. */
using TitleMenu = ImTitleMenu;
TitleMenu tm_pub;

std::string json_escape(const char *s)
{
    std::string out;
    for (; *s; s++) {
        unsigned char c = (unsigned char)*s;
        switch (c) {
        case '"': out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\b': out += "\\b"; break;
        case '\f': out += "\\f"; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break;
        default:
            if (c < 0x20) {
                char hex[8];
                snprintf(hex, sizeof hex, "\\u%04x", c);
                out += hex;
            } else
                out += (char)c;
        }
    }
    return out;
}

bool fresh(Uint32 t) { return t && (Uint32)SDL_GetTicks() - t < 200; }

/* Garage projection buffers belong to the game thread until port_text_end publishes them. */
ImGarageFrame pending;
int joint_group = 2, texts_on, texts_frame;

} // namespace

extern "C" void port_ui_battle_entry(const PortBattleEntry *entry)
{
    if (!opt_lock || !entry)
        return;
    Uint32 t = (Uint32)SDL_GetTicks();
    imgui_publish_battle_entry(*entry, t);
}

extern "C" void port_ui_message(const PortMessage *m)
{
    if (!opt_lock || !m)
        return;
    Uint32 t = (Uint32)SDL_GetTicks();
    imgui_publish_message(*m, t);
}

extern "C" void port_ui_hud(const PortHud *h)
{
    if (!opt_lock || !h)
        return;
    Uint32 t = (Uint32)SDL_GetTicks();
    Uint32 tick = t ? t : 1;
    PortHud copy = *h;
    copy.weapon_name[sizeof copy.weapon_name - 1] = 0;
    imgui_publish_hud(copy, tick);
}

extern "C" void port_ui_threat(int direction)
{
    if (opt_lock)
        imgui_publish_threat(direction, (Uint32)SDL_GetTicks());
}

extern "C" void port_ui_result(const PortResult *r)
{
    if (!opt_lock || !r)
        return;
    Uint32 t = (Uint32)SDL_GetTicks();
    imgui_publish_result(*r, t);
}

extern "C" void port_ui_pause(const PortPause *p)
{
    if (!opt_lock)
        return;
    Uint32 t = (Uint32)SDL_GetTicks();
    imgui_publish_pause(p ? *p : PortPause{}, p ? (t ? t : 1u) : 0u);
}

extern "C" void port_ui_farm(const PortFarm *f)
{
    if (!opt_lock || !f)
        return;
    Uint32 t = (Uint32)SDL_GetTicks();
    imgui_publish_farm(*f, t);
}

extern "C" void port_ui_mapinfo(const PortMapInfo *m)
{
    if (!opt_lock || !m) return;
    imgui_publish_mapinfo(*m,(Uint32)SDL_GetTicks());
}

extern "C" void port_ui_vs_menu(const PortVsMenu *m)
{
    if (!opt_lock || !m) return;
    PortVsMenu copy = *m;
    imgui_publish_vs_menu(copy, (Uint32)SDL_GetTicks());
}

extern "C" void port_ui_saveload(const PortSaveLoad *s)
{
    if (!opt_lock || !s)
        return;
    Uint32 t = (Uint32)SDL_GetTicks();
    imgui_publish_saveload(*s, t);
}

extern "C" void port_ui_joint_group(int group) { joint_group = group; }
static const char *text_owner;
extern "C" const char *port_ui_text_owner(const char *name)
{
    const char *previous=text_owner; text_owner=name; return previous;
}
extern "C" int port_ui_exchange_anchor(int group)
{
    int previous=joint_group; joint_group=group; return previous;
}

extern "C" void port_text_begin(void)
{
    joint_group = 2;
    text_owner=nullptr;
    pending.button_count = pending.rect_count = 0;
    pending.setting_first = pending.setting_end = 0;
    texts_on = 1;
    texts_frame = 1;
    pending.occluded = 0;
}

extern "C" void port_text_occlude(void)
{
    port_picture_occlude();
    pending.button_count = pending.rect_count = 0;
    pending.occluded = 1;
}

extern "C" void port_button_add(const PortButton *b)
{
    if (!texts_on || !b || pending.button_count >= pending.button_cap)
        return;
    const float size = b->fs * 1.254f; // Match the Orbitron size in imgui_text.cpp.
    if (!std::isfinite(b->x) || !std::isfinite(b->y) || !std::isfinite(b->w) ||
        !std::isfinite(b->h) || !std::isfinite(b->fs) ||
        std::fabs(b->x) > 100000.f || std::fabs(b->y) > 100000.f ||
        !std::isfinite(size) || size <= 0 || size > 1000.f)
        return;
    auto &item = pending.buttons[pending.button_count++];
    item = {*b, joint_group, {}};
    if(text_owner) SDL_strlcpy(item.owner,text_owner,sizeof item.owner);
    item.label[sizeof item.label - 1] = 0;
}

// The original archive has four joints on the left. Extend its projected
// column by one pitch so the extra row follows the same slide and anchor.
extern "C" void port_setting_append_paint(int rows, int selected)
{
    if (rows < 2 || pending.button_count < rows) return;
    const int first = pending.button_count - rows;
    auto &last = pending.buttons[pending.button_count - 1];
    PortButton row = last;
    const auto &previous = pending.buttons[pending.button_count - 2];
    if (row.style || row.align || row.y <= previous.y) return;
    row.y += row.y - previous.y;
    SDL_strlcpy(row.label, "PAINT WORKSHOP", sizeof row.label);
    // Only one row can be focused. Two other joints supply a resting
    // material even when the cursor is moving between SUB PARTS and paint.
    const auto &other = pending.buttons[first];
    const unsigned idle = (other.rgba & 255u) < (previous.rgba & 255u) ? other.rgba : previous.rgba;
    if (selected) last.rgba = idle;
    else row.rgba = idle;
    port_button_add(&row);
    pending.setting_first = first;
    pending.setting_end = pending.button_count;
}

extern "C" int port_text_enabled(void)
{
    return port_menu_renderer_ready() && !port_dbg_int("ui_off") && !port_dbg_int("native_text");
}

extern "C" int port_text_collect(PortTextRect *r, const char *text)
{
    if (!port_text_enabled() || !text || !*text || !std::isfinite(r->height) ||
        r->height <= 0 || r->height > 1000.f || !std::isfinite(r->leading) ||
        !std::isfinite(r->x0) || !std::isfinite(r->y0) || !std::isfinite(r->x1) ||
        !std::isfinite(r->y1) || r->x1 <= r->x0)
        return 0;
    size_t n = 0;
    for (const char *p = text; *p;) {
        const auto ch = SDL_StepUTF8(&p, nullptr);
        n = size_t(p - text);
        if (n >= sizeof r->text || (ch != '\n' && ch < 32) || ch == 0xfffd)
            return 0;
    }
    memcpy(r->text,text,n+1);
    // Explicit ImGui art (MAP INFO, save rows, garage plates) has its own layout
    // bindings. Named GX panels use the ordered picture stream instead.
    if ((!texts_on || !text_owner) && port_menu_capture_rect(r)) return 1;
    if (texts_on && pending.rect_count < pending.rect_cap) {
        auto &item = pending.rects[pending.rect_count++];
        item = {*r, joint_group, {}};
        if (text_owner) SDL_strlcpy(item.owner,text_owner,sizeof item.owner);
        return 1;
    }
    return port_gfx_text_enqueue(r);
}

extern "C" int port_text_collecting(void)
{
    return texts_on;
}

extern "C" int port_native_text_begin(void)
{
    if (!port_menu_renderer_ready() || port_dbg_int("ui_off")) return 0;
    if (texts_on && (joint_group==-1 || joint_group==1) &&
        (!text_owner || !strcmp(text_owner,"mapinfo.info_panel"))) {
        if (port_menu_native_text_begin(joint_group<0?"mapinfo.text":"mapinfo.info_panel",
                                        joint_group)) return 2;
    }
    return port_menu_group_begin();
}

extern "C" int port_native_rect_begin(float x0, float x1)
{
    const char *owner=port_menu_ui_owner();
    if (texts_on && !text_owner && owner && !strcmp(owner,"mapinfo") && x1>x0) {
        const float centre=(x0+x1)*.5f;
        const int side=centre<480?-1:centre>960?1:0;
        if (port_menu_native_text_begin("mapinfo.text",side)) return 2;
    }
    return port_native_text_begin();
}

extern "C" void port_native_text_end(int group)
{
    if (group==2) port_menu_native_text_end();
    else if (group) port_menu_group_end();
}

extern "C" void port_text_end(void)
{
    texts_on = 0;
    if (!texts_frame)
        return;
    texts_frame = 0;
    pending.tick = (Uint32)SDL_GetTicks();
    if (!pending.tick) pending.tick = 1;
    imgui_publish_text(pending);
}

/* the interface's state as one line of JSON (no newline), for the debug server's `state` */
extern "C" int port_ui_debug_state(char *buf, int size)
{
    extern int port_game; /* port_game.h: 1 = VS III */
    if (!buf || size <= 0) {
        if (g_port.headless && !opt_lock)
            opt_lock = SDL_CreateMutex();
        return 0;
    }
    buf[0] = 0;
    if (!opt_lock)
        return 0;
    std::string s = port_game == 1 ? "{\"game\":\"vs3\",\"docs\":[" : "{\"game\":\"bl\",\"docs\":[";
    bool first = true;
    {
        Options opt_snap{};
        SDL_LockMutex(opt_lock);
        opt_snap = opt_pub;
        SDL_UnlockMutex(opt_lock);
        if (opt_snap.shown) {
            if (!first)
                s += ',';
            first = false;
            s += "\"OPTION\"";
        }
        if (overlay_visible) {
            if (!first)
                s += ',';
            first = false;
            s += "\"PC overlay\"";
        }
        s += "],\"options\":";
        if (opt_snap.shown) {
            s += "{\"cursor\":" + std::to_string(opt_snap.cursor) +
                 ",\"open\":" + std::to_string(opt_snap.open) +
                 ",\"row\":" + std::to_string(opt_snap.row) + "}";
        } else {
            s += "null";
        }
    }
    auto battle = imgui_battle_snapshots();
    s += ",\"battle_entry\":";
    if (!fresh(battle.battle_entry.tick)) {
        s += "null";
    } else {
        const auto &b = battle.battle_entry.value;
        s += "{\"mode\":" + std::to_string(b.mode);
        s += ",\"cursor\":" + std::to_string(b.cursor);
        s += ",\"has_partner\":" + std::to_string(b.has_partner);
        s += ",\"names\":[\"" + json_escape(b.name[0]) + "\",\"" + json_escape(b.name[1]) + "\"]";
        s += ",\"list_sel\":" + std::to_string(b.list_sel);
        s += ",\"list\":[";
        int n = b.list_count < 0 ? 0 : b.list_count > 8 ? 8 : b.list_count;
        for (int i = 0; i < n; i++) {
            if (i)
                s += ',';
            s += '"';
            s += json_escape(b.list[i]);
            s += '"';
        }
        s += "]}";
    }
    s += ",\"vs_menu\":";
    if (!fresh(battle.vs_menu.tick)) s += "null";
    else {
        const PortVsMenu &v = battle.vs_menu.value;
        s += "{\"screen\":" + std::to_string(v.screen);
        s += ",\"header\":" + std::to_string(v.header) + ",\"guides\":[";
        for (int i = 0; i < PORT_VS_MENU_GUIDES; ++i)
            s += (i ? "," : "") + std::to_string(v.guides[i]);
        s += "],\"side\":[";
        for (int p = 0; p < 2; ++p) {
            if (p) s += ',';
            const auto &a = v.side[p];
            s += "{\"pilot_id\":" + std::to_string(a.pilot_id);
            s += ",\"pilot\":\"" + json_escape(a.pilot_name) + "\",\"zoid_id\":" + std::to_string(a.zoid_id);
            s += ",\"zoid\":\"" + json_escape(a.zoid_name) + "\",\"variant\":" + std::to_string(a.variant);
            s += ",\"stat\":[" + std::to_string(a.stat[0]) + "," + std::to_string(a.stat[1]) + "," + std::to_string(a.stat[2]) + "]";
            s += ",\"bp\":" + std::to_string(a.total_bp) + ",\"cursor\":" + std::to_string(a.cursor);
            s += ",\"ready\":" + std::to_string(a.ready) + ",\"load\":[" + std::to_string(a.load_a) + "," + std::to_string(a.load_b) + "]";
            const auto &l = a.list;
            s += ",\"list\":{\"open\":" + std::to_string(l.open) + ",\"kind\":" + std::to_string(l.kind);
            s += ",\"cursor\":" + std::to_string(l.cursor) + ",\"first\":" + std::to_string(l.first);
            s += ",\"total\":" + std::to_string(l.total) + ",\"rows\":[";
            int count = std::clamp(l.row_count, 0, (int)PORT_VS_MENU_ROWS);
            for (int r = 0; r < count; ++r) {
                if (r) s += ',';
                s += "{\"id\":" + std::to_string(l.row[r].id) + ",\"name\":\"" + json_escape(l.row[r].name) + "\"}";
            }
            s += "]}}";
        }
        s += "],\"buttons\":[";
        for (int i = 0; i < 3; ++i) {
            if (i) s += ',';
            s += "[" + std::to_string(v.button_visible[i]) + "," + std::to_string(v.button_highlight[i]) + "]";
        }
        s += "],\"stage_id\":" + std::to_string(v.stage_id);
        s += ",\"stage\":\"" + json_escape(v.stage_name) + "\",\"description\":\"" + json_escape(v.stage_description) + "\"";
        s += ",\"exit\":[" + std::to_string(v.exit_visible) + "," + std::to_string(v.exit_highlight) + "]}";
    }
    PortPicture pics[40];
    PortPictureDebug debug{};
    int n=port_debug_pictures(pics,40,&debug);
    s += ",\"generic\":[";
    for(int i=0;i<debug.generic_count;i++) {
        const auto &g=debug.generic[i];
        s+=(i?",{\"owner\":\"":"{\"owner\":\"")+json_escape(g.owner)+"\",\"groups\":"+std::to_string(g.groups)
          +",\"anchors\":["+std::to_string(g.anchors[0])+","+std::to_string(g.anchors[1])+","+std::to_string(g.anchors[2])+"]}";
    }
    s+="]";
    s += ",\"game2d\":"+std::to_string(debug.game2d)+",\"game2d_src\":[";
    for(int i=0;i<debug.sources;i++)
        s+=(i?",[\"":"[\"")+json_escape(debug.source[i].name)+"\","+std::to_string(debug.source[i].count)+"]";
    s+="],\"pic_skipped\":"+std::to_string(debug.skipped)+",\"pic_skipped_names\":[";
    for(int i=0;i<std::min(10,debug.skipped);i++)
        s+=(i?",\"":"\"")+json_escape(debug.skipped_names[i])+"\"";
    s+="],\"pics\":[";
    n+=farm_icon_debug(pics+n,40-n);
    for (int i=0;i<n;++i) {
        const auto &p=pics[i];
        float x=p.xy[0][0], y=p.xy[0][1], r=x, b=y;
        for (auto &corner:p.xy) {
            x=std::min(x,corner[0]); r=std::max(r,corner[0]);
            y=std::min(y,corner[1]); b=std::max(b,corner[1]);
        }
        char row[192];
        snprintf(row,sizeof row,"%s[%.2f,%.2f,%.2f,%.2f,\"%s\",%s]",i?",":"",
                 x,y,r,b,p.name,p.texture?"true":"false");
        s+=row;
    }
    s += "],\"message\":";
    if (!fresh(battle.message.tick)) {
        s += "null";
    } else {
        const PortMessage &m = battle.message.value;
        s += "{\"yes\":" + std::to_string(m.yes);
        s += ",\"buttons\":" + std::to_string(m.buttons);
        s += ",\"kind\":" + std::to_string(m.kind);
        s += ",\"text\":\"" + json_escape(m.text) + "\"}";
    }
    s += ",\"title_menu\":";
    {
        TitleMenu m;
        SDL_LockMutex(opt_lock);
        m = tm_pub;
        SDL_UnlockMutex(opt_lock);
        const char *press = fresh(m.press_tick) ? "true" : "false";
        bool has_message = fresh(m.msg_tick);
        std::string msg = "\"" + json_escape(has_message ? m.message : "") + "\"";
        if (!fresh(m.tick)) {
            s += "null";
        } else {
            s += "{\"cursor\":" + std::to_string(m.cursor);
            s += ",\"count\":" + std::to_string(m.count);
            s += ",\"message\":" + msg;
            s += ",\"press_start\":";
            s += press;
            s += ",\"labels\":[";
            int n = m.count;
            for (int i = 0; i < n; i++) {
                if (i)
                    s += ',';
                s += '"';
                s += json_escape(m.labels[i]);
                s += '"';
            }
            s += "]}";
        }
        s += ",\"press_start\":";
        s += press;
        s += ",\"title_message\":";
        s += has_message ? msg : "null";
    }
    s += ",\"threat_direction\":" + std::to_string(fresh(battle.threat.tick) ? battle.threat.value : 0);
    s += ",\"hud\":";
    if (!fresh(battle.hud.tick)) {
        s += "null";
    } else {
        const PortHud &h = battle.hud.value;
        s += "{\"timer\":" + std::to_string(h.timer);
        s += ",\"hp\":" + std::to_string(h.hp);
        s += ",\"hp_max\":" + std::to_string(h.hp_max);
        s += ",\"weapon\":" + std::to_string(h.weapon);
        s += ",\"ammo\":" + std::to_string(h.ammo);
        s += ",\"paused\":" + std::to_string(h.paused) + "}";
    }
    s += ",\"result\":";
    if (!fresh(battle.result.tick)) {
        s += "null";
    } else {
        const PortResult &r = battle.result.value;
        s += "{\"pick\":" + std::to_string(r.pick);
        s += ",\"phase\":" + std::to_string(r.phase) + "}";
    }
    s += ",\"pause\":";
    if (!fresh(battle.pause.tick)) {
        s += "null";
    } else {
        const PortPause &p = battle.pause.value;
        s += "{\"sel\":" + std::to_string(p.sel) + "}";
    }
    s += ",\"farm\":";
    if (!fresh(battle.farm.tick)) {
        s += "null";
    } else {
        const PortFarm &f = battle.farm.value;
        s += "{\"item\":[";
        for (int i = 0; i < 10; i++)
            s += (i ? "," : "") + std::to_string(f.item[i]);
        s += "],\"sl\":[";
        for (int i = 0; i < 3; i++)
            s += (i ? "," : "") + std::to_string(f.sl[i]);
        s += "],\"screen\":" + std::to_string(f.screen);
        if (f.online) {
            s += ",\"ready\":[";
            for (int i = 0; i < f.online_state.player_count; ++i)
                s += (i ? "," : "") + std::to_string(f.online_state.members[i].ready);
            s += "]";
        }
        s += ",\"title\":" + std::to_string(f.title) + ",\"guide\":[";
        for (int i=0;i<6;i++) s += (i ? "," : "") + std::to_string(f.guide[i]);
        s += "]";
        float glow[5];
        s += ",\"glow\":";
        if (farm_glow_debug(glow)) {
            char g[160];
            snprintf(g,sizeof g,"[%.1f,%.1f,%.1f,%.1f,%.3f]",glow[0],glow[1],glow[2],glow[3],glow[4]);
            s += g;
        } else s += "null";
        s += ",\"pos\":["; /* the joints' screen positions, indexes 1..13 (one decimal) */
        char num[32];
        for (int i = 1; i <= 13; i++) {
            if (i > 1)
                s += ',';
            if (!f.pos_ok[i])
                s += "null";
            else {
                snprintf(num, sizeof num, "[%.1f,%.1f]", f.pos[i][0], f.pos[i][1]);
                s += num;
            }
        }
        s += "],\"box\":[";
        for (int i = 0; i < 4; i++) {
            if (i) s += ',';
            if (!f.box_on[i]) s += "null";
            else {
                snprintf(num, sizeof num, "[%.1f,%.1f]", f.box[i][0], f.box[i][1]);
                s += num;
            }
        }
        s += "],\"help\":";
        if (!f.help_on) s += "null";
        else {
            snprintf(num, sizeof num, "[%.1f,%.1f,%.2f]", f.help[0], f.help[1], f.help_alpha);
            s += num;
        }
        s += "}";
    }
    s += ",\"mapinfo\":";
    if (!fresh(battle.mapinfo.tick)) {
        s += "null";
    } else {
        const PortMapInfo &m = battle.mapinfo.value;
        char num[128];
        snprintf(num, sizeof num, "{\"on\":%d,\"o1\":[%.1f,%.1f],\"o3\":[%.1f,%.1f],\"o4\":[%.1f,%.1f],\"panel_alpha\":[%.3f,%.3f,%.3f]}",
                 m.on, m.o1[0], m.o1[1], m.o3[0], m.o3[1], m.o4[0], m.o4[1],
                 m.panel_alpha[0], m.panel_alpha[1], m.panel_alpha[2]);
        s += num;
    }
    s += ",\"saveload\":";
    if (!fresh(battle.saveload.tick)) {
        s += "null";
    } else {
        const auto &sl = battle.saveload.value;
        char num[96];
        s += "{\"on\":" + std::to_string(sl.on);
        s += ",\"letter\":" + std::to_string(sl.slot_letter);
        if (sl.bar_ok) {
            snprintf(num, sizeof num, ",\"bar\":[%.1f,%.1f]", sl.bar_x, sl.bar_y);
            s += num;
        } else
            s += ",\"bar\":null";
        s += ",\"slots\":["; /* [x, y, no, has_data, selected] per collected slot */
        for (int i = 0; i < sl.n && i < 4; i++) {
            if (i)
                s += ',';
            snprintf(num, sizeof num, "[%.1f,%.1f,%d,%d,%d]", sl.s[i].x, sl.s[i].y, sl.s[i].no,
                     sl.s[i].has_data, sl.s[i].selected);
            s += num;
        }
        s += "]}";
    }
    s += ",\"mapinfo\":";
    if (!fresh(battle.mapinfo.tick)) {
        s += "null";
    } else {
        const PortMapInfo &m = battle.mapinfo.value;
        char num[128];
        snprintf(num, sizeof num,
                 "{\"on\":%d,\"o1\":[%.1f,%.1f],\"o3\":[%.1f,%.1f],\"o4\":[%.1f,%.1f],\"panel_alpha\":[%.3f,%.3f,%.3f]}",
                 m.on, m.o1[0], m.o1[1], m.o3[0], m.o3[1], m.o4[0], m.o4[1],
                 m.panel_alpha[0], m.panel_alpha[1], m.panel_alpha[2]);
        s += num;
    }
    const auto garage = imgui_text_snapshot();
    s += ",\"occluded\":";
    s += garage.occluded ? "1" : "0";
    s += ",\"font_runs\":[" + std::to_string(debug.ordered_text) + "," +
         std::to_string(debug.picture_text) + "," + std::to_string(garage.rect_count) + "]";
    s += ",\"native_text\":";
    s += port_dbg_int("native_text") ? "1" : "0";
    s += ",\"rtexts\":[";
    for (int i=0;i<std::min(garage.rect_count,20);i++) {
        if(i) s+=',';
        const auto &r=garage.rects[i]; char num[160];
        snprintf(num,sizeof num,"[%.1f,%.1f,%.1f,%.1f,%u,%d,\"",r.x0,r.y0,r.x1,r.y1,r.rgba,r.font);
        s+=num; s+=json_escape(r.text); s+="\"]";
    }
    s += "]";
    s += ",\"buttons\":";
    s += std::to_string(garage.button_count);
    s += ",\"button_list\":[";
    {
        const auto &b = garage.buttons;
        int bn = std::min(garage.button_count, 40);
        char num[128];
        for (int i = 0; i < bn; i++) {
            if (i)
                s += ',';
            snprintf(num, sizeof num, "[%.1f,%.1f,%.1f,%.1f,%u,%d,%d,\"", b[i].x, b[i].y, b[i].w, b[i].h,
                     b[i].rgba, b[i].style, b[i].align);
            s += num;
            s += json_escape(b[i].label);
            s += "\"]";
        }
    }
    s += "]";
    s += "}";
    int len = (int)s.size();
    if (len >= size)
        return -1;
    s.copy(buf, (size_t)len);
    buf[len] = 0;
    return len;
}

extern "C" void port_ui_title_footer(void)
{
    Uint32 t = (Uint32)SDL_GetTicks();
    imgui_publish_title_footer(t);
}

static Uint32 now_tick()
{
    Uint32 t = (Uint32)SDL_GetTicks();
    return t ? t : 1;
}

extern "C" void port_ui_title_menu(int cursor, int count, const char *const *labels)
{
    if (!opt_lock)
        return;
    count = count < 0 ? 0 : count > 12 ? 12 : count;
    SDL_LockMutex(opt_lock);
    tm_pub.tick = now_tick();
    tm_pub.count = count;
    tm_pub.cursor = cursor < 0 ? 0 : cursor >= count ? count - 1 : cursor;
    for (int i = 0; i < count; i++)
        snprintf(tm_pub.labels[i], sizeof tm_pub.labels[i], "%s", labels[i]);
    SDL_UnlockMutex(opt_lock);
}

extern "C" void port_ui_title_message(const char *message)
{
    if (!opt_lock)
        return;
    SDL_LockMutex(opt_lock);
    tm_pub.msg_tick = now_tick();
    snprintf(tm_pub.message, sizeof tm_pub.message, "%s", message ? message : "");
    SDL_UnlockMutex(opt_lock);
}

extern "C" void port_ui_title_press_start(void)
{
    if (!opt_lock)
        return;
    SDL_LockMutex(opt_lock);
    tm_pub.press_tick = now_tick();
    SDL_UnlockMutex(opt_lock);
}

extern "C" void port_ui_options(int shown, int cursor, int open, int row, const int *values)
{
    if (!opt_lock)
        return;
    SDL_LockMutex(opt_lock);
    opt_pub.shown = shown;
    opt_pub.cursor = cursor;
    opt_pub.open = open;
    opt_pub.row = row;
    opt_pub.cheats = port_voice_cheat_mask();
    for (int i = 0; i < 9; i++)
        opt_pub.v[i] = values[i];
    SDL_UnlockMutex(opt_lock);
}

static bool imgui_ready;

extern "C" int port_ui_init(GfxDevice *gpu, GfxTextureFormat format, SDL_Window *win)
{
    if (!gpu) return 0;
    window = win;
    paint_shop_set_window(win);
    const char *base = port_resource_base();
    dir = std::string(base ? base : "") + "ui/";
    opt_lock = SDL_CreateMutex();
    imgui_ready = opt_lock && imgui_layer_init(gpu, format, dir);
    if (SDL_getenv("ZOIDS_UI_OVERLAY")) /* shown from the start (tests) */
        overlay_visible = true;
    if (!win) {
        offscreen_ready = imgui_ready;
        return offscreen_ready;
    }
    if (!imgui_ready) {
        port_log("ui: Dear ImGui layer did not start\n");
        return 0;
    }
    int win_w, win_h, ox, oy;
    SDL_GetWindowSizeInPixels(window, &win_w, &win_h);
    port_gfx_picture_rect((unsigned)win_w, (unsigned)win_h, &ox, &oy, &width, &height);
    ui_ready = true;
    port_log("ui: Dear ImGui ready (F1 overlay)\n");
    return 1;
}

extern "C" int port_ui_set_target_format(GfxTextureFormat format)
{
    return !imgui_ready || imgui_layer_set_target_format(format);
}

/* an event from the window: 1 when the interface took it (the game does not see it) */
extern "C" int port_ui_event(SDL_Event *ev)
{
    if (!ui_ready)
        return 0;
#ifdef __ANDROID__
    if (window && android_touch_event(window, *ev)) return 1;
#endif
    if (window && !tw::editing() && menu_ui_event(window, *ev)) return 1;
    if (window && tw::event(window,*ev)) return 1;
#ifdef ENABLE_DEBUG_MENU
    if (window && debug_menu_event(window, *ev)) return 1;
#endif
    if (ev->type == SDL_EVENT_KEY_DOWN && main_menu_join_key(ev->key)) return 1;
    if (ev->type == SDL_EVENT_KEY_DOWN && !ev->key.repeat && ev->key.key == SDLK_F1) {
        overlay_visible = !overlay_visible;
        if (overlay_visible)
            stat_start = 0;
        return 1;
    }
    return 0;
}

extern "C" int port_ui_offscreen_ready(void)
{
    const char *capture_ui = SDL_getenv("ZOIDS_SHOT_UI");
    return offscreen_ready && capture_ui && !strcmp(capture_ui, "1");
}

extern "C" void port_ui_build_capture(void)
{
    built = (ui_ready || offscreen_ready) && !port_dbg_int("ui_off");
    if (!built) return;
    unsigned dw, dh, visible_h;
    port_gfx_disp_size(&dw, &dh, &visible_h);
    imgui_layer_build_capture(dw, dh, visible_h);
}

extern "C" void port_ui_build(unsigned w, unsigned h)
{
#ifdef ENABLE_DEBUG_MENU
    built = (ui_ready || offscreen_ready) && (!port_dbg_int("ui_off") || debug_menu_needs_frame());
#else
    built = (ui_ready || offscreen_ready) && !port_dbg_int("ui_off");
#endif
    if (!built) return;
    int ox, oy, pw, ph;
    unsigned dw, dh, visible_h;
    port_gfx_picture_rect(w, h, &ox, &oy, &pw, &ph);
    port_gfx_disp_size(&dw, &dh, &visible_h);
    width = pw;
    height = ph;
    update_overlay();
    SDL_LockMutex(opt_lock);
    TitleMenu title = tm_pub;
    Options opt = opt_pub;
    SDL_UnlockMutex(opt_lock);
    imgui_publish_title(title);
    imgui_publish_options(opt);
    imgui_layer_build(w,h,ox,oy,pw,ph,dw,dh,visible_h);
}

extern "C" void port_ui_underlay(GfxCmd *cmd, const PortUiTarget *target)
{
    if (built && target) imgui_layer_mid(cmd,*target);
}

extern "C" void port_ui_render(GfxCmd *cmd, GfxTexture *target, unsigned w, unsigned h)
{
    if (!ui_ready && !offscreen_ready)
        return;
    int ox, oy, pw, ph;
    port_gfx_picture_rect(w, h, &ox, &oy, &pw, &ph);
    width = pw;
    height = ph;
    if (built) {
        imgui_layer_background(cmd, target);
        imgui_layer_render_overlay(cmd, target);
    }
}
