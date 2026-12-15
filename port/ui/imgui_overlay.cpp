#include "imgui_screens.h"
#include <cstdio>
#include <string>

extern "C" {
#define _Noreturn [[noreturn]]
#include "../src/port.h"
#undef _Noreturn
}

using namespace imk;

namespace {

constexpr ImU32 COL_BG_TOP    = IM_COL32(0x12, 0x30, 0x48, 0xe6);
constexpr ImU32 COL_BG_BOT    = IM_COL32(0x05, 0x0c, 0x14, 0xe6);
constexpr ImU32 COL_BORDER    = IM_COL32(0x3f, 0xc8, 0xff, 0xff);
constexpr ImU32 COL_TITLE     = IM_COL32(0x7f, 0xe0, 0xff, 0xff);
constexpr ImU32 COL_LABEL     = IM_COL32(0x8f, 0xb3, 0xc9, 0xff);
constexpr ImU32 COL_VALUE     = IM_COL32(0xe6, 0xf2, 0xff, 0xff);
constexpr ImU32 COL_SEP       = IM_COL32(0x3a, 0x5a, 0x70, 0xff);
constexpr ImU32 COL_HINT      = IM_COL32(0x6f, 0x8f, 0xa3, 0xff);
constexpr ImU32 COL_OUTLINE   = IM_COL32(0x05, 0x0c, 0x14, 0xff);

float draw_run(ImDrawList *dl, ImFont *font, float size_u, const LayoutTransform &lt,
               float x, float y, float h, const char *text, ImU32 col) {
    if (!font || !text || !text[0])
        return x;
    float px = std::max(1.0f, lt.len_px(size_u));
    float w_px = font->CalcTextSizeA(px, FLT_MAX, 0.0f, text).x;
    float w_u = w_px / std::max(lt.scale, 1e-4f);
    draw_box_text(dl, font, size_u, text, lt, x, y, w_u + 4.0f, h, AlignH::Left, col);
    return x + w_u;
}

} // namespace

void draw_overlay(ImDrawList *dl, const LayoutTransform &lt, const ImOverlayStats &s) {
    if (!s.visible)
        return;

    LayoutTransform left = lt;
    left.x0 -= lt.len_px(lt.edge_shift);

    constexpr float x = 32.0f;
    constexpr float y = 32.0f;
    constexpr float w = 560.0f;
    char network[128];
    net_join_overlay(network, sizeof network);
    const float h = network[0] ? 270.0f : 238.0f;
    constexpr float pad_x = 24.0f;
    float rounding = left.len_px(10.0f);

    ImVec2 tl = left.to_px(x, y);
    ImVec2 br = left.to_px(x + w, y + h);
    dl->AddRectFilledMultiColor(tl, br, COL_BG_TOP, COL_BG_TOP, COL_BG_BOT, COL_BG_BOT);
    dl->AddRect(tl, br, COL_BORDER, rounding, 0, std::max(1.0f, left.len_px(2.0f)));

    // Header: ZOIDS PC (Orbitron)
    draw_label(dl, left, "ZOIDS PC", x + pad_x, AlignH::Left, y + 34.0f,
               30.0f, 2.0f, COL_TITLE, COL_OUTLINE, 1.0f, 2.0f, true);

    ImFont *body = font_message ? font_message : font_main;
    ImFont *num = font_stats ? font_stats : font_main;

    char buf[64]{};
    float ry = y + 64.0f;
    constexpr float row_h = 32.0f;
    constexpr float body_u = 24.0f;
    constexpr float num_u = 20.0f;

    // Row 1: Pictures N fps | Game N fps
    {
        float cx = x + pad_x;
        cx = draw_run(dl, body, body_u, left, cx, ry, row_h, "Pictures ", COL_LABEL);
        if (s.has_rates)
            std::snprintf(buf, sizeof buf, "%.0f", s.pictures_fps);
        else
            std::snprintf(buf, sizeof buf, "-");
        cx = draw_run(dl, num, num_u, left, cx, ry, row_h, buf, COL_VALUE);
        cx = draw_run(dl, body, body_u, left, cx, ry, row_h, " fps", COL_VALUE);
        cx = draw_run(dl, body, body_u, left, cx + 10.0f, ry, row_h, "|", COL_SEP) + 10.0f;
        cx = draw_run(dl, body, body_u, left, cx, ry, row_h, "Game ", COL_LABEL);
        if (s.has_rates)
            std::snprintf(buf, sizeof buf, "%.0f", s.game_fps);
        else
            std::snprintf(buf, sizeof buf, "-");
        cx = draw_run(dl, num, num_u, left, cx, ry, row_h, buf, COL_VALUE);
        draw_run(dl, body, body_u, left, cx, ry, row_h, " fps", COL_VALUE);
    }
    ry += row_h;

    // Row 2: Window W x H
    {
        float cx = x + pad_x;
        cx = draw_run(dl, body, body_u, left, cx, ry, row_h, "Window ", COL_LABEL);
        std::snprintf(buf, sizeof buf, "%d x %d", s.window_w, s.window_h);
        draw_run(dl, num, num_u, left, cx, ry, row_h, buf, COL_VALUE);
    }
    ry += row_h;

    // Row 3: Render N lines | Aspect X:Y
    {
        float cx = x + pad_x;
        cx = draw_run(dl, body, body_u, left, cx, ry, row_h, "Render ", COL_LABEL);
        std::snprintf(buf, sizeof buf, "%.0f", s.render_lines);
        cx = draw_run(dl, num, num_u, left, cx, ry, row_h, buf, COL_VALUE);
        cx = draw_run(dl, body, body_u, left, cx, ry, row_h, " lines", COL_VALUE);
        cx = draw_run(dl, body, body_u, left, cx + 10.0f, ry, row_h, "|", COL_SEP) + 10.0f;
        cx = draw_run(dl, body, body_u, left, cx, ry, row_h, "Aspect ", COL_LABEL);
        if (s.aspect > 1.34f)
            std::snprintf(buf, sizeof buf, "%.2f:1", s.aspect);
        else
            std::snprintf(buf, sizeof buf, "4:3");
        draw_run(dl, num, num_u, left, cx, ry, row_h, buf, COL_VALUE);
    }
    ry += row_h;

    // Row 4: Interpolation on/off | Vsync on/off
    {
        float cx = x + pad_x;
        cx = draw_run(dl, body, body_u, left, cx, ry, row_h, "Interpolation ", COL_LABEL);
        cx = draw_run(dl, body, body_u, left, cx, ry, row_h, s.interpolate ? "on" : "off", COL_VALUE);
        cx = draw_run(dl, body, body_u, left, cx + 10.0f, ry, row_h, "|", COL_SEP) + 10.0f;
        cx = draw_run(dl, body, body_u, left, cx, ry, row_h, "Vsync ", COL_LABEL);
        draw_run(dl, body, body_u, left, cx, ry, row_h, s.vsync ? "on" : "off", COL_VALUE);
    }
    ry += row_h;
    if (network[0]) {
        draw_run(dl, body, 22.f, left, x + pad_x, ry, row_h, network, COL_TITLE);
        ry += row_h;
    }
    ry += 10.0f;

    // Hint
    draw_run(dl, body, 18.0f, left, x + pad_x, ry, 24.0f, "F1 hides this panel", COL_HINT);
}
