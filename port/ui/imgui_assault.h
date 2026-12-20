#pragma once

#include "imgui_kit.h"
#include "hud_palette.h"
#include "../src/port_game.h"

namespace imk {

constexpr ImU32 AS_CYAN_HI = IM_COL32(0x3c, 0xc8, 0xf0, 255);
constexpr ImU32 AS_CYAN = IM_COL32(0x0a, 0x9f, 0xd0, 255);
constexpr ImU32 AS_CYAN_DK = IM_COL32(0x06, 0x6a, 0x8c, 255);
constexpr ImU32 AS_BAR = IM_COL32(0x7f, 0x98, 0x9d, 235);
constexpr ImU32 AS_BAR_HI = IM_COL32(0x9d, 0xb3, 0xb7, 235);
constexpr ImU32 AS_BORDER = IM_COL32(0x10, 0x1c, 0x20, 255);
constexpr ImU32 AS_PANEL = IM_COL32(0x0a, 0x2a, 0x33, 200);
constexpr ImU32 AS_TILE = IM_COL32(0x4f, 0x95, 0xa6, 235);
constexpr ImU32 AS_TILE_HI = IM_COL32(0xa8, 0xd8, 0xe0, 255);
constexpr ImU32 AS_TEXT = IM_COL32(255, 255, 255, 255);
constexpr ImU32 AS_TEXT_DK = IM_COL32(0x08, 0x16, 0x1a, 255);

enum class AsState { Normal, Selected, Disabled };
enum class AsIcon { Entry, Setting, Shop, Map, System, Battle, Zoid, Save, Load, Title, Paint };

void as_overlay(ImDrawList *dl, const LayoutTransform &lt, Uint32 now_ms, float alpha, bool farm = false);
void as_battle_loading(ImDrawList *dl, const LayoutTransform &lt, Uint32 now_ms,
                       PortBattleLoad state, int preset);
void as_scan_lines(ImDrawList *dl, const LayoutTransform &lt, float x, float y,
                   float w, float h, float alpha, float spacing, ImU32 color);
void as_header(ImDrawList *dl, const LayoutTransform &lt, const char *text,
               float y, float h, float right, float alpha);
void as_bar(ImDrawList *dl, const LayoutTransform &lt, float x, float y,
            float w, float h, const char *label, AsState state, AlignH align,
            float size, float alpha, HudColorRole role = HudColorRole::Action);
void as_tile(ImDrawList *dl, const LayoutTransform &lt, float x, float y,
             float s, AsIcon icon, AsState state, float alpha);
struct StairStyle { float icon=92, width=340, height=46, font=28; };
void as_stair_item(ImDrawList *dl, const LayoutTransform &lt, float x, float y,
                   const char *label, AsIcon icon, AsState state, float alpha, StairStyle style = {});
void as_footer(ImDrawList *dl, const LayoutTransform &lt, const char *text, float alpha);

} // namespace imk
