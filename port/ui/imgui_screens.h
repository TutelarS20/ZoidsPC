#pragma once
#ifdef __ANDROID__
#include "android_touch.h"
#endif
#include "imgui_layer.h"
#include "imgui_kit.h"
#include "imgui_online_farm.h"
#include "imgui_tweak.h"
void draw_pictures(ImDrawList *dl, const imk::LayoutTransform &lt, int layer, bool occluded=false,
                   const imk::LayoutTransform *basis=nullptr, const PortSaveLoad *saveload=nullptr,
                   bool detail_only=false);
void draw_rect_text(ImDrawList *dl, const imk::LayoutTransform &lt, const PortTextRect &r,
                    ImFont *display, ImFont *body, bool baked_date_separators = false);
ImFont *imgui_current_stats_font();
void draw_text(ImDrawList *dl, const imk::LayoutTransform &lt, const ImGarageFrame &frame, Uint32 now,
               const PortSaveLoad *saveload);
void draw_farm(ImDrawList *dl, const imk::LayoutTransform &lt, const ImSnapshot<PortFarm> &snapshot, Uint32 now);
void draw_farm_slot(ImDrawList *dl, const imk::LayoutTransform &lt, const ImSnapshot<PortFarm> &snapshot, Uint32 now);
bool draw_game_terminal(ImDrawList *dl, const imk::LayoutTransform &lt);
bool draw_menu_picture(ImDrawList *, const imk::LayoutTransform &, std::string_view,
                       float, float, float, float);
void draw_zoid_face(ImDrawList *dl, void *texture, ImVec2 lo, ImVec2 hi);
void draw_zoid_thumbnail(ImDrawList *, const imk::LayoutTransform &, const PortZoidListRow &,
                         float right, float top, float width, float height);
bool draw_entry_hud(ImDrawList *dl, const imk::LayoutTransform &lt);
void draw_detail_hud(ImDrawList *dl, const imk::LayoutTransform &lt);
void menu_title(ImDrawList *, const imk::LayoutTransform &, Uint32 now, const char *caption,
                const char *previous = nullptr, float blend = 1);
void menu_plate(ImDrawList *, const imk::LayoutTransform &, float x, float y, float w, float h,
                Uint32 now, const char *caption);
void menu_guide(ImDrawList *, const imk::LayoutTransform &, int slot, int kind, const char *caption = nullptr);
const char *guide_caption(int kind);
void guide_icon(ImDrawList *dl, const imk::LayoutTransform &lt, float cx, float cy, int kind);
bool farm_glow_debug(float out[5]);
void draw_farm_panels(ImDrawList *dl, const imk::LayoutTransform &lt, const ImSnapshot<PortFarm> &snapshot, Uint32 now);
bool menu_ui_event(SDL_Window *window, const SDL_Event &event);
void menu_ui_replay();
void paint_shop_set_window(SDL_Window *window);
void draw_paint_shop(bool setting,
                     ImVec2 origin, ImVec2 extent);
void draw_mapinfo(ImDrawList *dl, const imk::LayoutTransform &lt, const ImSnapshot<PortMapInfo> &snapshot, Uint32 now);

void draw_battle_entry(ImDrawList *dl, const imk::LayoutTransform &lt, const ImSnapshot<PortBattleEntry> &snapshot, Uint32 now);
void draw_vs_menu(ImDrawList *dl, const imk::LayoutTransform &lt, const ImSnapshot<PortVsMenu> &snapshot, Uint32 now);
void draw_saveload(ImDrawList *dl, const imk::LayoutTransform &lt, const ImSnapshot<PortSaveLoad> &snapshot, Uint32 now);
int saveload_slot_at(const PortSaveLoad *s, float y);

void draw_threat(ImDrawList *dl, const imk::LayoutTransform &lt, const ImSnapshot<int> &snapshot, Uint32 now);
void draw_hud(ImDrawList *dl, const imk::LayoutTransform &lt, const ImSnapshot<PortHud> &snapshot, Uint32 now);
void draw_title(ImDrawList *dl, const imk::LayoutTransform &lt, const ImTitleMenu &snapshot, Uint32 now);
bool draw_main_menu(ImDrawList *dl, const imk::LayoutTransform &lt, Uint32 now);
bool draw_farm_config(ImDrawList *dl, const imk::LayoutTransform &lt, Uint32 now);
bool main_menu_join_key(const SDL_KeyboardEvent &key);
void draw_pause(ImDrawList *dl, const imk::LayoutTransform &lt, const ImSnapshot<PortPause> &snapshot, Uint32 now);
void draw_result(ImDrawList *dl, const imk::LayoutTransform &lt, const ImSnapshot<PortResult> &snapshot, Uint32 now);
void reset_title_animation();
void caution_band(ImDrawList *dl, const imk::LayoutTransform &lt, float x, float y,
                  float w, float h, ImU32 ink);
void draw_prompt(ImDrawList *dl, const imk::LayoutTransform &lt, const char *text,
                 bool buttons, bool yes, bool preview, float alpha);
void draw_message(ImDrawList *dl, const imk::LayoutTransform &lt, const ImSnapshot<PortMessage> &snapshot, Uint32 now);
void draw_footer(ImDrawList *dl, const imk::LayoutTransform &lt, const ImTitleFooter &snapshot, Uint32 now);
void draw_options(ImDrawList *dl, const imk::LayoutTransform &lt, const ImOptions &o, Uint32 now);
void draw_overlay(ImDrawList *dl, const imk::LayoutTransform &lt, const ImOverlayStats &s);
