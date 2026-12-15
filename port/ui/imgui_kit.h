#pragma once
#include "imgui.h"
#include "../src/localization.h"
#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>
#include <string>

namespace imk {
extern ImFont *font_main, *font_message, *font_stats;
ImFont *text_font(ImFont *preferred, const char *text);
// stb_truetype sizes by ascent minus descent; RCSS sizes by em. Noto's
// hhea metrics are 1069 / -293 for 1000 units per em.
constexpr float NOTO_EM = 1.362f;
inline bool valid_text_size(float size) {
    // ImGui rounds dynamic bake sizes to whole pixels before checking them.
    return std::isfinite(size) && size >= 0.5f && size <= 1000.f;
}
inline bool fresh(Uint32 tick, Uint32 now) { return tick && now - tick < 200u; }

struct Transition {
    float from = 0, to = 0;
    Uint32 start = 0;

    float update(float target, Uint32 now, Uint32 duration, bool snap = false) {
        float left = 1.0f - std::min(1.0f, float(now - start) / duration);
        float value = to + (from - to) * left * left * left;
        if (snap || target != to) {
            from = snap ? target : value;
            to = target;
            start = now;
            return from;
        }
        return value;
    }
};

struct ScreenFade {
    Transition alpha;
    float update(bool visible, Uint32 now, Uint32 duration) {
        return alpha.update(visible ? 1.f : 0.f, now, duration);
    }
};

// Color palette (ABGR packed via IM_COL32)
constexpr ImU32 COL_PANEL_DARK   = IM_COL32(0x1c, 0x17, 0x14, 0xf0);
constexpr ImU32 COL_OUTLINE_DARK = IM_COL32(0x1c, 0x17, 0x14, 0xff);
constexpr ImU32 COL_TEXT_OUTLINE = IM_COL32(0x05, 0x05, 0x05, 0xff);
constexpr ImU32 COL_TEAL_BRIGHT  = IM_COL32(0x1d, 0xfc, 0xb0, 0xff);
constexpr ImU32 COL_TEAL_MAIN    = IM_COL32(0x07, 0xf9, 0xad, 0xff);
constexpr ImU32 COL_TEAL_BG      = IM_COL32(0x1d, 0xa5, 0x7e, 0xff);
constexpr ImU32 COL_TEAL_HILITE  = IM_COL32(0x9e, 0xff, 0xdf, 0xff);
constexpr ImU32 COL_HP_MISSING   = IM_COL32(0x97, 0x00, 0x00, 0xf0);
constexpr ImU32 COL_DANGER_FILL  = IM_COL32(0xff, 0xb2, 0x1c, 0xff);
constexpr ImU32 COL_DANGER_HI    = IM_COL32(0xff, 0xe2, 0x99, 0xff);
constexpr ImU32 COL_WARN_TEXT    = IM_COL32(0xff, 0x4a, 0x1c, 0xff);
constexpr ImU32 COL_WHITE        = IM_COL32(0xff, 0xff, 0xff, 0xff);

// Coordinate transform from 1440x1080 design units to target pixels
struct LayoutTransform {
    float scale = 1.0f;
    float x0 = 0.0f;
    float y0 = 0.0f;
    float edge_shift = 0.0f; // Extra horizontal offset E for wide aspect ratios
    float anchor_dir = 0.0f; // Horizontal screen-edge anchor inherited by primitives

    ImVec2 to_px(float ux, float uy, float anchor_dir = 0.0f) const {
        float shifted_x = ux + anchor_dir * edge_shift;
        return ImVec2(x0 + shifted_x * scale, y0 + uy * scale);
    }

    float len_px(float u) const {
        return u * scale;
    }
};

enum class AlignH {
    Left,
    Center,
    Right
};
inline void rect(ImDrawList *dl, const LayoutTransform &lt, float x, float y, float w, float h, ImU32 color) {
    dl->AddRectFilled(lt.to_px(x, y), lt.to_px(x+w, y+h), color);
}
inline void border(ImDrawList *dl, const LayoutTransform &lt, float x, float y, float w, float h, float t, ImU32 color) {
    rect(dl, lt, x, y, w, t, color);
    rect(dl, lt, x, y+h-t, w, t, color);
    rect(dl, lt, x, y+t, t, h-2*t, color);
    rect(dl, lt, x+w-t, y+t, t, h-2*t, color);
}
ImU32 scale_alpha(ImU32 col, float alpha_mul);
// Horizontal stripes clipped to the given rect; positive speed is downward in dp/s.
void scrolling_stripes(ImDrawList *dl, const LayoutTransform &lt, float x, float y, float w, float h,
                       float period, ImU32 base, ImU32 stripe, float speed, Uint64 now,
                       const ImU32 *stops = nullptr, int stop_count = 0);
void plate_screw(ImDrawList *dl, const LayoutTransform &lt, float x, float y);
// An empty style draws `name` as a keyboard keycap.
void pad_icon(ImDrawList *dl, const LayoutTransform &lt, float cx, float cy, float size,
              const std::string &style, const std::string &name, float alpha);
float blink_alpha(Uint64 now_ms);
float cosine_pulse(Uint32 now, Uint32 period);
void draw_slanted_box(ImDrawList *dl, const LayoutTransform &lt,
                      float ux, float uy, float uw, float uh, float skew,
                      ImU32 fill_col, ImU32 border_col, float border_units,
                      float anchor_dir = 0.0f);
void draw_box_text(ImDrawList *dl, ImFont *font, float size_units, const char *text,
                   const LayoutTransform &lt,
                   float ux, float uy, float uw, float uh,
                   AlignH align, ImU32 color, float anchor_dir = 0.0f);
void draw_box_text_outlined(ImDrawList *dl, ImFont *font, float size_units, const char *text,
                             const LayoutTransform &lt,
                            float ux, float uy, float uw, float uh,
                            AlignH align, ImU32 fill_color, ImU32 outline_color,
                            float outline_units, float anchor_dir = 0.0f);
void draw_label(ImDrawList *dl, const LayoutTransform &lt, const char *text,
                float x, AlignH align, float center_y, float size, float spacing,
                ImU32 ink, ImU32 glow, float opacity, float radius = 3, bool outline = false,
                float max_width = FLT_MAX);
void fade_plate(ImDrawList *dl, const LayoutTransform &lt, float x, float y, float w, float h, ImU32 color);
} // namespace imk
