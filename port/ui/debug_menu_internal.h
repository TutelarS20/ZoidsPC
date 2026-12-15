#ifndef DEBUG_MENU_INTERNAL_H
#define DEBUG_MENU_INTERNAL_H

#ifdef ENABLE_DEBUG_MENU

#include <mutex>
#include <string>
#include <vector>

#include <SDL3/SDL.h>

#include "../../port/include/port_debug_menu_bridge.h"

struct QueuedInput {
    enum Kind { Motion, Button, Wheel, Key, Text, Focus } kind;
    float x = 0.0f;
    float y = 0.0f;
    int code = 0;
    bool down = false;
    SDL_Keymod mods = SDL_KMOD_NONE;
    std::string text;
};

struct FreecamKeys {
    bool w = false, s = false, a = false, d = false, q = false, e = false;
    bool shift = false, ctrl = false;
    bool rmb = false;
    float look_dx = 0.0f;
    float look_dy = 0.0f;
};

struct DebugMenuState {
    std::mutex lock;
    std::vector<QueuedInput> queue;
    FreecamKeys fc;
    bool open = false;
    bool clear_io = false;
    bool prev_cursor_visible = false;
    bool started_text = false;
    bool want_text = false;
    bool want_capture_kb = false;
    bool want_capture_mouse = false;
    SDL_Window *window = nullptr;
};

extern DebugMenuState g_state;
extern PortDbgOverlay2D g_ui_ov;
extern PortDbgCatalog g_ui_cat;
extern bool g_show_inactive_zoids;
extern int g_selected_zoid;
extern int g_weapon_owner_filter;
extern float g_tp_pos[3];
extern bool g_tp_snap_ground;
extern bool g_tp_initialized;
extern float g_fc_speed;
extern float g_fc_sens;
extern int g_bgm_id;
extern int g_sfx_id;
extern int g_voice_chara;
extern int g_voice_line;
extern int g_effect_id;
extern int g_effect_mode;
extern float g_effect_dist;
extern int g_stress_rate;
extern bool g_stress_random;
extern bool g_stress_mute_sfx;
extern float g_stress_radius;
extern float g_stress_dist;
extern int g_lo_side;
extern bool g_lo_reset_parts;
extern bool g_lo_live_preview;
extern char g_lo_zoid_filter[48];
extern char g_lo_part_filter[48];
extern int g_lo_edit_slot;

void push_cmd(int kind, int zoid_idx = 0, int i0 = 0, int i1 = 0, int i2 = 0,
              float fx = 0.0f, float fy = 0.0f, float fz = 0.0f,
              float f2x = 0.0f, float f2y = 0.0f);
void clear_freecam_keys_locked();

void draw_state_tab(const PortDbgSnapshot &s);
void draw_live_tab(const PortDbgSnapshot &s);
void draw_camera_tab(const PortDbgSnapshot &s);
void draw_zoids_tab(const PortDbgSnapshot &s);
void draw_weapons_tab(const PortDbgSnapshot &s);
void draw_renderer_tab();
void draw_paint_tab();
void draw_audio_vfx_tab(const PortDbgSnapshot &s);
void draw_loadout_tab(const PortDbgSnapshot &s);

#endif /* ENABLE_DEBUG_MENU */

#endif /* DEBUG_MENU_INTERNAL_H */
