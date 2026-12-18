#pragma once

#include "../src/gfx_gpu.h"
#include <string>

// Match ui.cpp's define so the port-only HUD types are visible.
#ifndef ZOIDS_PORT64
#define ZOIDS_PORT64 1
#endif
extern "C" {
#include "../src/port_ui_game.h"
}
typedef struct PortUiTarget PortUiTarget;

// Initialize the Dear ImGui context and graphics backend for the interface.
// Must be called on the render thread. Returns false on failure.
bool imgui_layer_init(GfxDevice *gpu, GfxTextureFormat target_format, const std::string &ui_dir);
bool imgui_layer_set_target_format(GfxTextureFormat format);

// Thread-safe publication of the latest HUD snapshot from the game thread.
void imgui_publish_hud(const PortHud &h, Uint32 tick);
void imgui_publish_threat(int direction, Uint32 tick);

struct ImTitleMenu {
    Uint32 tick, msg_tick, press_tick;
    int cursor, count;
    char labels[12][32];
    char message[200];
};
void imgui_publish_title(const ImTitleMenu &m);

struct ImOptions {
    int shown, cursor, open, row, v[9], cheats;
};
void imgui_publish_options(const ImOptions &o);

struct ImOverlayStats {
    bool visible;
    bool has_rates;
    double pictures_fps;
    double game_fps;
    int window_w;
    int window_h;
    double render_lines;
    float aspect;
    bool interpolate;
    bool vsync;
};
void imgui_publish_overlay(const ImOverlayStats &s);
ImOverlayStats imgui_overlay_snapshot();

void imgui_layer_build(unsigned w, unsigned h, int ox, int oy, int pw, int ph,
                       unsigned dw, unsigned dh, unsigned visible_h);
void imgui_layer_mid(GfxCmd *cmd, const PortUiTarget &target);
void imgui_layer_build_capture(unsigned dw, unsigned dh, unsigned visible_h);
void imgui_layer_background(GfxCmd *cmd, GfxTexture *target);
void imgui_layer_render_overlay(GfxCmd *cmd, GfxTexture *target);

// Tear down the graphics backend, ImGui context, and synchronization primitives.
void imgui_layer_shutdown();
int farm_icon_debug(PortPicture *out,int cap);
void farm_icon_shutdown();
void farm_icon_publish();

void imgui_publish_pause(const PortPause &p, Uint32 tick);
void imgui_publish_result(const PortResult &r, Uint32 tick);
void imgui_publish_message(const PortMessage &m, Uint32 tick);
void imgui_publish_battle_entry(const PortBattleEntry &entry, Uint32 tick);
void imgui_publish_saveload(const PortSaveLoad &s, Uint32 tick);
void imgui_publish_farm(const PortFarm &f, Uint32 tick);
void imgui_publish_mapinfo(const PortMapInfo &m, Uint32 tick);
void imgui_publish_vs_menu(const PortVsMenu &m, Uint32 tick);
void imgui_publish_title_footer(Uint32 tick);

struct ImTitleFooter {
    Uint32 legal_tick = 0;
};

template<class T> struct ImJointItem : T { int group; char owner[48]; };
struct ImGarageFrame {
    static constexpr int button_cap = 48, rect_cap = 208;
    ImJointItem<PortButton> buttons[button_cap];
    ImJointItem<PortTextRect> rects[rect_cap];
    int button_count, rect_count;
    int setting_first, setting_end;
    int occluded;
    Uint32 tick;
};
void imgui_publish_text(const ImGarageFrame &frame);
ImGarageFrame imgui_text_snapshot();

inline float farm_ease(Uint32 elapsed, float duration) {
    const float t = elapsed < duration ? elapsed / duration : 1.0f;
    return t * t * (3.0f - 2.0f * t);
}

inline float farm_system_reveal(const PortFarm &farm, Uint32 tick) {
    return farm.system_from + (float(farm.system_open) - farm.system_from) *
        farm_ease(tick - farm.system_tick, 260.0f);
}

inline float farm_plate_reveal(const PortFarm &farm, Uint32 tick) {
    return farm.plate_from + (float(farm.title_on) - farm.plate_from) *
        farm_ease(tick - farm.plate_tick, 220.0f);
}

template<class T> struct ImSnapshot {
    T value{};
    Uint32 tick = 0;
    Uint32 first_tick = 0; /* start of continuous publication for animated panels */
};
struct ImBattleSnapshots {
    ImSnapshot<PortHud> hud;
    ImSnapshot<int> threat;
    ImSnapshot<PortPause> pause;
    ImSnapshot<PortResult> result;
    ImSnapshot<PortMessage> message;
    ImSnapshot<PortBattleEntry> battle_entry;
    ImSnapshot<PortSaveLoad> saveload;
    ImSnapshot<PortFarm> farm;
    ImSnapshot<PortMapInfo> mapinfo;
    ImSnapshot<PortVsMenu> vs_menu;
};
ImBattleSnapshots imgui_battle_snapshots();
