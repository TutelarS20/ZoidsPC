#pragma once

#include "imgui.h"
#include "../src/port_menu_settings.h"

// The Xbox X button keeps its physical colour under either HUD palette.
constexpr ImU32 HUD_XBOX_X = IM_COL32(38,100,202,255);

enum class HudColorRole { Action, Header, Battle };

struct HudColorRamp {
    ImU32 light, dark;
};

constexpr ImU32 VS3_GOLD = IM_COL32(255, 181, 0, 255);
constexpr ImU32 VS3_BLUE = IM_COL32(0, 128, 255, 255);
constexpr ImU32 VS3_NAVY = IM_COL32(14, 77, 137, 240);

// Solid fills sampled from the native GZSE FARM and BATTLE ENTRY menus.
namespace bl_palette {
constexpr ImU32 green = IM_COL32(3, 124, 86, 255);
constexpr ImU32 jade = IM_COL32(8, 219, 165, 255);
constexpr ImU32 mint = IM_COL32(7, 249, 173, 255);
constexpr ImU32 orange = IM_COL32(255, 128, 0, 255);
constexpr ImU32 gold = IM_COL32(255, 174, 17, 255);
constexpr ImU32 guide = IM_COL32(127, 64, 0, 255);
constexpr ImU32 battle = IM_COL32(101, 0, 0, 255);
inline bool active() { return port_config_hud_palette() == PORT_HUD_PALETTE_BATTLE_LEGENDS; }
}
HudColorRamp hud_menu_ramp(HudColorRole role);
HudColorRamp hud_battle_legends_ramp(HudColorRole role);
ImU32 hud_palette_color(ImU32 color, int preset);
void hud_palette_apply(ImDrawList *draw, int preset, unsigned skip_begin = 0, unsigned skip_end = 0);
