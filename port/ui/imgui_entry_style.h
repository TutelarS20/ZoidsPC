#pragma once
#include "imgui_screens.h"
#include "imgui_assault.h"

namespace entry_style {
inline bool vs3_colors() { return port_config_hud_palette() == PORT_HUD_PALETTE_DEFAULT; }
constexpr ImU32 panel() { return IM_COL32_BLACK; }
constexpr ImU32 line = IM_COL32(190,190,190,200), ink_dark = IM_COL32(20,20,20,255);
inline ImU32 head(ImU32 bl = bl_palette::mint) { return vs3_colors() ? VS3_BLUE : bl; }
inline ImU32 row_border() { return vs3_colors() ? line : bl_palette::gold; }
inline ImU32 header_shadow() { return vs3_colors() ? 0 : IM_COL32_BLACK; }
void cursor(ImDrawList *, const imk::LayoutTransform &, float x, float y, bool row, Uint32 elapsed, float pulse);
float glow(Uint32 now);
void stat_column(ImDrawList *dl, const imk::LayoutTransform &lt, float x, float top,
                 const char *const labels[3], const int values[3]);
void pilot_card(ImDrawList *dl, const imk::LayoutTransform &lt, float x, float y, bool partner,
                const char *name, const int *stats, Uint32 now, ImU32 header, bool online = false, bool ready = false);
std::string upper(const char *name);
}
