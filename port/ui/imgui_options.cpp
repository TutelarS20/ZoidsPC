#include "imgui_screens.h"
#include "../src/port_vanilla_config.h"
#include "imgui_menu_style.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

extern "C" {
#define _Noreturn [[noreturn]]
#include "../src/port.h"
#include "../src/port_debug.h"
#include "../src/port_game.h"
#include "../src/mod/mod_api.h"
#undef _Noreturn
}

using namespace imk;

namespace {

constexpr ImU32 COL_AMBER        = IM_COL32(0xff, 0xad, 0x10, 0xff);
constexpr ImU32 COL_AMBER_DARK   = IM_COL32(0x3a, 0x20, 0x00, 0xff);
constexpr ImU32 COL_LEGEND_BDR   = IM_COL32(0x7a, 0x3a, 0x00, 0xff);

constexpr ImU32 COL_SEC_OFF      = IM_COL32(0x07, 0x7a, 0x58, 0xe6);
constexpr ImU32 COL_ROW_CUR      = IM_COL32(0x1e, 0x1a, 0x80, 0xe6);
constexpr ImU32 COL_GRAY         = IM_COL32(0x8a, 0x8a, 0x8a, 0xff);
constexpr ImU32 COL_OUTLINE      = IM_COL32(0x0a, 0x0a, 0x0a, 0xff);
constexpr ImU32 COL_TRI_ON       = IM_COL32(0xf8, 0xf8, 0x80, 0xff);
constexpr ImU32 COL_TRI_OFF      = IM_COL32(0x6e, 0x6e, 0x1c, 0xff);
constexpr ImU32 COL_PICK_OFF     = IM_COL32(0x4a, 0x4a, 0x20, 0xff);
constexpr ImU32 COL_P1           = IM_COL32(0xf0, 0x28, 0x28, 0xff);
constexpr ImU32 COL_P2           = IM_COL32(0x28, 0x38, 0xf0, 0xff);
constexpr ImU32 COL_MOD_BG       = IM_COL32(0x0c, 0x10, 0x18, 0xe0);
constexpr ImU32 COL_MOD_CARD     = IM_COL32(0x14, 0x1c, 0x28, 0xd8);
constexpr ImU32 COL_MOD_TEAL     = IM_COL32(0x10, 0xe8, 0xb0, 0xff);
constexpr ImU32 COL_MOD_ERR      = IM_COL32(0xff, 0x88, 0x55, 0xff);
constexpr ImU32 COL_MOD_SUB      = IM_COL32(0xc4, 0xd8, 0xe8, 0xff);

ImU32 pulsing_teal(Uint32 now) {
    // 0.55s half-period alternate pulse matching options.rcss (#10e8b0 <-> #0a9c74)
    float u = 0.5f - 0.5f * cosine_pulse(now, 1100u);
    int r = static_cast<int>(std::lround(0x10 + (0x0a - 0x10) * u));
    int g = static_cast<int>(std::lround(0xe8 + (0x9c - 0xe8) * u));
    int b = static_cast<int>(std::lround(0xb0 + (0x74 - 0xb0) * u));
    return IM_COL32(r, g, b, 0xff);
}

void draw_triangle(ImDrawList *dl, const LayoutTransform &lt,
                   float x, float y, float w, float h, bool left_dir, ImU32 fill) {
    ImVec2 p0, p1, p2;
    if (left_dir) {
        p0 = lt.to_px(x + w, y);
        p1 = lt.to_px(x + w, y + h);
        p2 = lt.to_px(x, y + h * 0.5f);
    } else {
        p0 = lt.to_px(x, y);
        p1 = lt.to_px(x + w, y + h * 0.5f);
        p2 = lt.to_px(x, y + h);
    }
    dl->AddTriangleFilled(p0, p1, p2, fill);
    dl->AddTriangle(p0, p1, p2, COL_OUTLINE, std::max(1.0f, lt.len_px(2.0f)));
}

void draw_infinity(ImDrawList *dl, const LayoutTransform &lt,
                   float cx, float cy, float r, ImU32 color) {
    float thick = std::max(2.0f, lt.len_px(6.0f));
    float out_thick = thick + std::max(2.0f, lt.len_px(4.0f));
    ImVec2 c_l = lt.to_px(cx - r * 0.95f, cy);
    ImVec2 c_r = lt.to_px(cx + r * 0.95f, cy);
    float rad = lt.len_px(r);
    dl->AddCircle(c_l, rad, COL_OUTLINE, 24, out_thick);
    dl->AddCircle(c_r, rad, COL_OUTLINE, 24, out_thick);
    dl->AddCircle(c_l, rad, color, 24, thick);
    dl->AddCircle(c_r, rad, color, 24, thick);
}

void draw_checkbox(ImDrawList *dl, const LayoutTransform &lt,
                   float x, float y, float sz, bool checked, bool active_tint) {
    ImVec2 tl = lt.to_px(x, y);
    ImVec2 br = lt.to_px(x + sz, y + sz);
    float rnd = lt.len_px(4.0f);
    ImU32 bg = checked ? (active_tint ? COL_MOD_TEAL : COL_AMBER) : IM_COL32(0x18, 0x1e, 0x28, 0xff);
    ImU32 bdr = checked ? COL_WHITE : COL_GRAY;
    dl->AddRectFilled(tl, br, bg, rnd);
    dl->AddRect(tl, br, bdr, rnd, 0, std::max(1.5f, lt.len_px(2.0f)));
    if (checked) {
        float thick = std::max(2.0f, lt.len_px(3.5f));
        ImVec2 p0 = lt.to_px(x + sz * 0.22f, y + sz * 0.52f);
        ImVec2 p1 = lt.to_px(x + sz * 0.44f, y + sz * 0.76f);
        ImVec2 p2 = lt.to_px(x + sz * 0.80f, y + sz * 0.26f);
        dl->AddLine(p0, p1, COL_OUTLINE, thick);
        dl->AddLine(p1, p2, COL_OUTLINE, thick);
    }
}

bool parse_glyph_path(const char *buf, std::string &style, std::string &name) {
    std::string path(buf ? buf : "");
    auto slash = path.find('/', 7);
    if (path.compare(0, 7, "glyphs/") == 0 && slash != std::string::npos &&
        path.size() >= slash + 5 && path.compare(path.size() - 4, 4, ".png") == 0) {
        style = path.substr(7, slash - 7);
        name = path.substr(slash + 1, path.size() - slash - 5);
        return true;
    }
    return false;
}

void draw_keycap(ImDrawList *dl, const LayoutTransform &lt,
                 float x, float y, float h, const char *text) {
    ImFont *font = font_message ? font_message : font_main;
    if (!font || !text) return;
    float font_u = 22.0f;
    float font_px = std::max(1.0f, lt.len_px(font_u));
    float tw_px = font->CalcTextSizeA(font_px, FLT_MAX, 0.0f, text).x;
    float w = std::max(44.0f, tw_px / std::max(lt.scale, 1e-4f) + 20.0f);
    float rounding = lt.len_px(6.0f);
    ImVec2 tl = lt.to_px(x, y);
    ImVec2 br = lt.to_px(x + w, y + h);
    dl->AddRectFilled(tl, br, IM_COL32(0x20, 0x20, 0x20, 0xff), rounding);
    dl->AddRect(tl, br, IM_COL32(0xd8, 0xd8, 0xd8, 0xff), rounding, 0,
                std::max(1.0f, lt.len_px(2.0f)));
    draw_box_text(dl, font, font_u, text, lt, x, y, w, h, AlignH::Center, COL_WHITE);
}

void draw_meter(ImDrawList *dl, const LayoutTransform &right, float y, int value) {
    constexpr float mx = 778.0f;
    draw_label(dl, right, "MIN", mx, AlignH::Left, y + 27.0f,
               28.0f, 1.0f, COL_WHITE, COL_OUTLINE, 1.0f, 2.0f, true);
    for (int i = 0; i < 10; ++i) {
        draw_triangle(dl, right, mx + 84.0f + i * 36.5f, y + 9.0f,
                      30.0f, 36.0f, false, i < value ? COL_TRI_ON : COL_TRI_OFF);
    }
    draw_label(dl, right, "MAX", mx + 470.0f, AlignH::Left, y + 27.0f,
               28.0f, 1.0f, COL_WHITE, COL_OUTLINE, 1.0f, 2.0f, true);
}

void draw_row_highlight(ImDrawList *dl, const LayoutTransform &lt, float y, float h) {
    float x_min = -lt.edge_shift;
    float full_w = 1440.0f + 2.0f * lt.edge_shift;
    rect(dl, lt, x_min, y, full_w, h, COL_ROW_CUR);
}

void draw_choices_row(ImDrawList *dl, const LayoutTransform &lt, float y,
                      const char *const *names, int count, int chosen,
                      float size_u, bool numeric_font, bool is_wide_spread) {
    float x_min = is_wide_spread ? (-lt.edge_shift + 120.0f) : 0.0f;
    float x_max = is_wide_spread ? (1440.0f + lt.edge_shift - 120.0f) : 1440.0f;
    float span = x_max - x_min;
    for (int i = 0; i < count; ++i) {
        float frac = (count == 1) ? 0.5f : (static_cast<float>(i) + 0.5f) / static_cast<float>(count);
        float cx = x_min + span * frac;
        ImU32 col = (i == chosen) ? COL_WHITE : COL_GRAY;
        if (std::strcmp(names[i], "INF") == 0) {
            draw_infinity(dl, lt, cx, y + 27.0f, 16.0f, col);
        } else if (numeric_font && font_stats) {
            draw_box_text_outlined(dl, font_stats, size_u, names[i], lt,
                                   cx - 150.0f, y, 300.0f, 54.0f,
                                   AlignH::Center, col, COL_OUTLINE, 2.5f);
        } else {
            draw_label(dl, lt, names[i], cx, AlignH::Center, y + 27.0f,
                       size_u, 2.0f, col, COL_OUTLINE, 1.0f, 2.5f, true);
        }
    }
}

void draw_picker(ImDrawList *dl, const LayoutTransform &right, float y,
                 const char *value, const char *sub_text,
                 bool can_left, bool can_right, bool numeric_font, bool restart) {
    constexpr float px = 720.0f;
    constexpr float pw = 540.0f;
    draw_triangle(dl, right, px, y + 12.0f, 26.0f, 30.0f, true,
                  can_left ? COL_TRI_ON : COL_PICK_OFF);
    draw_triangle(dl, right, px + pw - 26.0f, y + 12.0f, 26.0f, 30.0f, false,
                  can_right ? COL_TRI_ON : COL_PICK_OFF);

    if (sub_text && sub_text[0]) {
        // Primary label (Orbitron) + secondary controller name (WDXL Lubrifont TC)
        ImFont *f_main = font_main;
        ImFont *f_body = font_message ? font_message : font_main;
        float main_u = 36.0f;
        float sub_u = 28.0f;
        float main_px = std::max(1.0f, right.len_px(main_u));
        float sub_px = std::max(1.0f, right.len_px(sub_u));
        float w1 = f_main ? f_main->CalcTextSizeA(main_px, FLT_MAX, 0.0f, value).x / right.scale : 0.0f;
        float w2 = f_body ? f_body->CalcTextSizeA(sub_px, FLT_MAX, 0.0f, sub_text).x / right.scale : 0.0f;
        float gap = 12.0f;
        float start_x = px + (pw - (w1 + gap + w2)) * 0.5f;
        draw_box_text_outlined(dl, f_main, main_u, value, right,
                               start_x, y, w1 + 4.0f, 54.0f,
                               AlignH::Left, COL_WHITE, COL_OUTLINE, 2.0f);
        draw_box_text_outlined(dl, f_body, sub_u, sub_text, right,
                               start_x + w1 + gap, y + 2.0f, w2 + 8.0f, 54.0f,
                               AlignH::Left, IM_COL32(0xc8, 0xe8, 0xff, 0xff), COL_OUTLINE, 2.0f);
    } else if (numeric_font && font_stats) {
        draw_box_text_outlined(dl, font_stats, 36.0f, value, right,
                               px + 34.0f, y, pw - 68.0f, 54.0f,
                               AlignH::Center, COL_WHITE, COL_OUTLINE, 2.5f);
    } else {
        draw_label(dl, right, value, px + pw * 0.5f, AlignH::Center, y + 27.0f,
                   38.0f, 2.0f, COL_WHITE, COL_OUTLINE, 1.0f, 2.5f, true, pw - 76.0f);
    }

    if (restart) {
        draw_label(dl, right, "RESTART", px + pw + 18.0f, AlignH::Left, y + 27.0f,
                   20.0f, 1.0f, COL_TRI_ON, COL_OUTLINE, 1.0f, 2.0f, true);
    }
}

void draw_mods_panel(ImDrawList *dl, const LayoutTransform &lt, const ImOptions &o, Uint32 now) {
    ImFont *f_stats = font_stats ? font_stats : font_main;
    ImFont *f_body = font_message ? font_message : font_main;
    const float px = 492.0f - lt.edge_shift;
    const float pr = 1370.0f + lt.edge_shift;
    const float pw = pr - px;
    const float py = 168.0f;
    const float ph = 812.0f;

    rect(dl, lt, px, py, pw, ph, COL_MOD_BG);
    border(dl, lt, px, py, pw, ph, 2.5f, COL_LEGEND_BDR);

    // Header bar
    rect(dl, lt, px, py, pw, 50.0f, COL_AMBER_DARK);
    const int nmods = port_mod_count();
    int enabled_count = 0;
    for (int i = 0; i < nmods; ++i) {
        PortModInfo mi{};
        if (port_mod_get_info(i, &mi) && mi.enabled && mi.valid && mi.compatible)
            enabled_count++;
    }
    draw_label(dl, lt, "MODS", px + 18.0f, AlignH::Left, py + 25.0f,
               28.0f, 2.0f, COL_AMBER, COL_OUTLINE, 1.0f, 2.0f, true);
    char count_buf[64];
    std::snprintf(count_buf, sizeof count_buf, "%d ACTIVE / %d FOUND", enabled_count, nmods);
    draw_box_text_outlined(dl, f_stats, 20.0f, count_buf, lt,
                           px + 150.0f, py, 320.0f, 50.0f,
                           AlignH::Left, COL_WHITE, COL_OUTLINE, 2.0f);
    draw_box_text_outlined(dl, f_body, 20.0f, "Changes apply on next battle", lt,
                           pr - 320.0f, py, 304.0f, 50.0f,
                           AlignH::Right, COL_MOD_SUB, COL_OUTLINE, 2.0f);

    // Mod list (up to 5 visible rows, auto-scrolling with cursor)
    constexpr int kMaxVis = 5;
    int first_vis = 0;
    if (nmods > kMaxVis && o.row < nmods && o.row >= kMaxVis)
        first_vis = std::min(o.row - kMaxVis + 1, nmods - kMaxVis);

    float ry = py + 58.0f;
    if (nmods == 0) {
        draw_box_text_outlined(dl, f_body, 26.0f,
                               "No mods found. Drop mod folders with mod.ini into mods/.",
                               lt, px + 24.0f, ry + 40.0f, pw - 48.0f, 48.0f,
                               AlignH::Left, COL_GRAY, COL_OUTLINE, 2.0f);
    } else {
        int shown_end = std::min(nmods, first_vis + kMaxVis);
        for (int i = first_vis; i < shown_end; ++i) {
            PortModInfo mi{};
            if (!port_mod_get_info(i, &mi))
                continue;
            const bool selected = (o.row == i);
            rect(dl, lt, px + 10.0f, ry, pw - 20.0f, 74.0f, selected ? COL_ROW_CUR : COL_MOD_CARD);
            if (selected)
                border(dl, lt, px + 10.0f, ry, pw - 20.0f, 74.0f, 2.0f, pulsing_teal(now));

            draw_checkbox(dl, lt, px + 24.0f, ry + 21.0f, 32.0f, mi.enabled != 0, mi.valid && mi.compatible);

            // Top line: name (Orbitron) + version/game stats (Zen Dots)
            ImU32 name_col = (!mi.valid || !mi.compatible) ? COL_GRAY : (mi.enabled ? COL_WHITE : COL_MOD_SUB);
            draw_label(dl, lt, mi.name, px + 70.0f, AlignH::Left, ry + 22.0f,
                       24.0f, 1.5f, name_col, COL_OUTLINE, 1.0f, 2.0f, true, pw - 330.0f);

            char meta_buf[64];
            std::snprintf(meta_buf, sizeof meta_buf, "v%s  [%s]", mi.version, mi.game);
            draw_box_text_outlined(dl, f_stats, 19.0f, meta_buf, lt,
                                   pr - 256.0f, ry + 4.0f, 234.0f, 34.0f,
                                   AlignH::Right, COL_TRI_ON, COL_OUTLINE, 2.0f);

            // Bottom line: author, status, capabilities, or error (WDXL Lubrifont)
            std::string sub;
            if (mi.error[0]) {
                sub = std::string("ERROR: ") + mi.error;
            } else {
                if (mi.author[0])
                    sub += std::string("by ") + mi.author + "  |  ";
                sub += mi.folder;
                if (!mi.valid)
                    sub += "  |  INVALID";
                else if (!mi.compatible)
                    sub += "  |  WRONG GAME";
                else
                    sub += mi.enabled ? "  |  ENABLED" : "  |  DISABLED";
                if (mi.has_loadouts) sub += "  [LOADOUT]";
                if (mi.has_stats)    sub += "  [STATS]";
                if (mi.has_textures) sub += "  [TEXTURES]";
            }
            ImU32 sub_col = mi.error[0] ? COL_MOD_ERR : (mi.enabled && mi.valid && mi.compatible ? COL_MOD_TEAL : COL_GRAY);
            draw_box_text_outlined(dl, f_body, 20.0f, sub.c_str(), lt,
                                   px + 70.0f, ry + 39.0f, pw - 92.0f, 30.0f,
                                   AlignH::Left, sub_col, COL_OUTLINE, 1.5f);
            ry += 78.0f;
        }
        if (nmods > kMaxVis) {
            char scroll_buf[48];
            std::snprintf(scroll_buf, sizeof scroll_buf, "SHOWING %d-%d OF %d", first_vis + 1, shown_end, nmods);
            draw_box_text_outlined(dl, f_stats, 16.0f, scroll_buf, lt,
                                   pr - 240.0f, py + 448.0f, 224.0f, 22.0f,
                                   AlignH::Right, COL_GRAY, COL_OUTLINE, 1.5f);
        }
    }

    // Last load errors box
    const float ey = py + 474.0f;
    const float eh = 186.0f;
    rect(dl, lt, px + 10.0f, ey, pw - 20.0f, eh, IM_COL32(0x09, 0x0c, 0x12, 0xe8));
    border(dl, lt, px + 10.0f, ey, pw - 20.0f, eh, 1.5f, COL_LEGEND_BDR);
    const int nerr = port_mod_error_count();
    draw_label(dl, lt, "LAST LOAD ERRORS", px + 22.0f, AlignH::Left, ey + 18.0f,
               19.0f, 1.5f, nerr > 0 ? COL_MOD_ERR : COL_AMBER, COL_OUTLINE, 1.0f, 1.5f, true);
    char err_cnt[24];
    std::snprintf(err_cnt, sizeof err_cnt, "%d", nerr);
    draw_box_text_outlined(dl, f_stats, 18.0f, err_cnt, lt,
                           pr - 90.0f, ey + 2.0f, 68.0f, 30.0f,
                           AlignH::Right, nerr > 0 ? COL_MOD_ERR : COL_MOD_TEAL, COL_OUTLINE, 1.5f);
    if (nerr == 0) {
        draw_box_text_outlined(dl, f_body, 21.0f, "No errors from the last mod load.", lt,
                               px + 24.0f, ey + 42.0f, pw - 48.0f, 34.0f,
                               AlignH::Left, COL_GRAY, COL_OUTLINE, 1.5f);
    } else {
        int show = std::min(nerr, 5);
        for (int i = 0; i < show; ++i) {
            char line[192];
            if (port_mod_get_error(i, line, static_cast<int>(sizeof line))) {
                draw_box_text_outlined(dl, f_body, 19.0f, line, lt,
                                       px + 22.0f, ey + 36.0f + i * 28.0f, pw - 44.0f, 26.0f,
                                       AlignH::Left, COL_MOD_ERR, COL_OUTLINE, 1.5f);
            }
        }
    }

    // Footer Row 1: ALLOW SAVES WITH MODS (row == nmods)
    const float fy = py + 670.0f;
    const bool allow_sel = (o.row == nmods);
    const bool allow_on = port_mod_allow_saves() != 0;
    rect(dl, lt, px + 10.0f, fy, pw - 20.0f, 62.0f, allow_sel ? COL_ROW_CUR : COL_MOD_CARD);
    if (allow_sel)
        border(dl, lt, px + 10.0f, fy, pw - 20.0f, 62.0f, 2.0f, pulsing_teal(now));
    draw_checkbox(dl, lt, px + 24.0f, fy + 15.0f, 32.0f, allow_on, false);
    draw_label(dl, lt, "ALLOW SAVES WITH MODS", px + 70.0f, AlignH::Left, fy + 20.0f,
               23.0f, 1.5f, COL_WHITE, COL_OUTLINE, 1.0f, 2.0f, true);
    draw_box_text_outlined(dl, f_body, 19.0f,
                           "OFF blocks memory card writes while gameplay mods are active",
                           lt, px + 70.0f, fy + 34.0f, pw - 210.0f, 24.0f,
                           AlignH::Left, COL_MOD_SUB, COL_OUTLINE, 1.5f);
    draw_box_text_outlined(dl, f_stats, 24.0f, allow_on ? "ON" : "OFF", lt,
                           pr - 130.0f, fy + 10.0f, 108.0f, 42.0f,
                           AlignH::Right, allow_on ? COL_AMBER : COL_MOD_TEAL, COL_OUTLINE, 2.0f);

    // Footer Row 2: OPEN MODS FOLDER button (row == nmods + 1)
    const float by = fy + 70.0f;
    const bool open_sel = (o.row == nmods + 1);
    rect(dl, lt, px + 10.0f, by, pw - 20.0f, 56.0f, open_sel ? pulsing_teal(now) : COL_SEC_OFF);
    border(dl, lt, px + 10.0f, by, pw - 20.0f, 56.0f, 2.0f, open_sel ? COL_WHITE : COL_OUTLINE);
    draw_label(dl, lt, "OPEN MODS FOLDER", px + pw * 0.5f, AlignH::Center, by + 28.0f,
               26.0f, 2.5f, COL_WHITE, COL_OUTLINE, 1.0f, 2.0f, true);
}

float draw_open_rows(ImDrawList *dl, const LayoutTransform &lt,
                     const LayoutTransform &left, const LayoutTransform &right,
                     const ImOptions &o, float y, Uint32 now, bool is_vs3) {
    const int *v = o.v;
    const int cfg_pc = is_vs3 ? 7 : 6;
    const int cfg_ctrl = cfg_pc + 1;
    const int cfg_vsmode = is_vs3 ? 6 : 5;
    char buf[64]{};

    if (o.open == 0 || o.open == 1) { // BGM / VOICE
        if (o.row == 0)
            draw_row_highlight(dl, lt, y, 54.0f);
        draw_label(dl, left, "VOLUME", 143.0f, AlignH::Left, y + 27.0f,
                   48.0f, 2.0f, COL_WHITE, COL_OUTLINE, 1.0f, 3.0f, true);
        draw_meter(dl, right, y, v[o.open == 0 ? 0 : 2]);
        y += 63.0f;

        if (o.row == 1)
            draw_row_highlight(dl, lt, y, 54.0f);
        draw_label(dl, left, o.open == 0 ? "BGM TEST" : "VOICE TEST", 143.0f,
                   AlignH::Left, y + 27.0f, 48.0f, 2.0f, COL_WHITE, COL_OUTLINE, 1.0f, 3.0f, true);
        if (o.open == 0)
            std::snprintf(buf, sizeof buf, "No. %02d", v[1]);
        else
            std::snprintf(buf, sizeof buf, "No. %03d", v[3]);
        ImFont *num_font = font_stats ? font_stats : font_main;
        draw_box_text_outlined(dl, num_font, 46.0f, buf, right,
                               840.0f, y, 420.0f, 54.0f,
                               AlignH::Left, COL_WHITE, COL_OUTLINE, 3.0f);
        return y + 63.0f;
    }

    if (o.open == 2) { // SE
        draw_row_highlight(dl, lt, y, 54.0f);
        draw_label(dl, left, "VOLUME", 143.0f, AlignH::Left, y + 27.0f,
                   48.0f, 2.0f, COL_WHITE, COL_OUTLINE, 1.0f, 3.0f, true);
        draw_meter(dl, right, y, v[4]);
        return y + 63.0f;
    }

    if (o.open == 3) { // RUMBLE
        static const char *const kRumble[2] = {"ON", "OFF"};
        draw_row_highlight(dl, lt, y, 54.0f);
        draw_choices_row(dl, lt, y, kRumble, 2, v[5] ? 0 : 1, 50.0f, false, true);
        return y + 63.0f;
    }

    if (o.open == 4) { // VS TIME
        static const char *const kTime[5] = {"1", "3", "5", "10", "INF"};
        draw_row_highlight(dl, lt, y, 54.0f);
        draw_choices_row(dl, lt, y, kTime, 5, v[6], 48.0f, true, true);
        return y + 63.0f;
    }

    if (is_vs3 && o.open == 5) { // BP LIMIT (VS III)
        static const char *const kBpLimit[3] = {"INF", "100000", "300000"};
        draw_row_highlight(dl, lt, y, 54.0f);
        draw_choices_row(dl, lt, y, kBpLimit, 3, v[8], 44.0f, true, true);
        return y + 63.0f;
    }

    if (o.open == cfg_vsmode) { // VS MODE
        static const char *const kVsMode[2] = {"TYPE-A", "TYPE-B"};
        draw_row_highlight(dl, lt, y, 54.0f);
        draw_choices_row(dl, lt, y, kVsMode, 2, v[7], 50.0f, false, true);
        return y + 63.0f;
    }

    if (o.open == cfg_ctrl) { // CONTROLS
        static const char *const kGcbText[8] = {"A", "B", "X", "Y", "Z", "L", "R", "START"};
        static constexpr ImU32 kGcbColor[8] = {
            IM_COL32(0x18, 0xb0, 0x68, 0xff), // A
            IM_COL32(0xe0, 0x18, 0x18, 0xff), // B
            IM_COL32(0x8a, 0x8a, 0x8a, 0xff), // X
            IM_COL32(0x8a, 0x8a, 0x8a, 0xff), // Y
            IM_COL32(0x6a, 0x3b, 0xd0, 0xff), // Z
            IM_COL32(0x8a, 0x8a, 0x8a, 0xff), // L
            IM_COL32(0x8a, 0x8a, 0x8a, 0xff), // R
            IM_COL32(0x8a, 0x8a, 0x8a, 0xff)  // START
        };
        int style = port_input_icons();
        int padstyle = port_input_icon_style_resolved();

        // Row 0: ICONS
        if (o.row == 0)
            draw_row_highlight(dl, lt, y, 54.0f);
        draw_label(dl, left, "ICONS", 143.0f, AlignH::Left, y + 27.0f,
                   38.0f, 2.0f, COL_WHITE, COL_OUTLINE, 1.0f, 2.5f, true);
        const char *style_name = port_input_icons_name(style);
        std::string auto_sub;
        if (style == 0) {
            auto_sub = std::string("(") + port_input_icons_name(padstyle) + ")";
        }
        draw_picker(dl, right, y, style_name ? style_name : "", auto_sub.c_str(),
                    true, true, false, false);
        y += 54.0f;

        if (padstyle == 5) // keyboard style has no pad icons: show Xbox ones in pad column
            padstyle = 1;

        const int listening = port_input_listening();
        const float listen_alpha = blink_alpha(now);

        for (int line = 0; line < 4; ++line) {
            for (int col = 0; col < 2; ++col) {
                int action = line * 2 + col;
                int r = action + 1;
                const LayoutTransform &col_lt = (col == 0) ? left : right;
                float cx = (col == 0) ? 70.0f : 730.0f;
                constexpr float cw = 640.0f;

                if (o.row == r)
                    rect(dl, col_lt, cx, y, cw, 54.0f, COL_ROW_CUR);

                if (listening == action) {
                    ImU32 col_w = scale_alpha(COL_WHITE, listen_alpha);
                    ImU32 col_o = scale_alpha(COL_OUTLINE, listen_alpha);
                    draw_label(dl, col_lt, "PRESS A BUTTON / KEY", cx + cw * 0.43f,
                               AlignH::Center, y + 27.0f, 22.0f, 1.5f, col_w, col_o, 1.0f, 2.0f, true);
                    ImFont *body = font_message ? font_message : font_main;
                    draw_box_text_outlined(dl, body, 22.0f, "- ESC", col_lt,
                                           cx + cw * 0.78f, y, 110.0f, 54.0f,
                                           AlignH::Left, scale_alpha(COL_TRI_ON, listen_alpha), col_o, 2.0f);
                    continue;
                }

                // GameCube badge pill
                ImVec2 b_tl = col_lt.to_px(cx + 12.0f, y + 9.0f);
                ImVec2 b_br = col_lt.to_px(cx + 136.0f, y + 45.0f);
                dl->AddRectFilled(b_tl, b_br, kGcbColor[action], col_lt.len_px(18.0f));
                draw_label(dl, col_lt, kGcbText[action], cx + 74.0f, AlignH::Center, y + 27.0f,
                           22.0f, 1.5f, COL_WHITE, COL_OUTLINE, 1.0f, 2.0f, true);

                // Gamepad icon or fallback keycap
                std::string gstyle, gname;
                if (port_input_glyph_style(action, padstyle, buf, sizeof buf) &&
                    parse_glyph_path(buf, gstyle, gname)) {
                    pad_icon(dl, col_lt, cx + 184.0f, y + 27.0f, 40.0f, gstyle, gname, 1.0f);
                } else {
                    draw_keycap(dl, col_lt, cx + 154.0f, y + 8.0f, 38.0f, buf);
                }

                // Keyboard binding keycap
                port_input_binding_text(action, 0, buf, sizeof buf);
                draw_keycap(dl, col_lt, cx + 252.0f, y + 8.0f, 38.0f, buf);
            }
            y += 54.0f;
        }

        // Row 9: RESET TO DEFAULTS
        if (o.row == 9)
            draw_row_highlight(dl, lt, y, 54.0f);
        draw_label(dl, left, "RESET TO DEFAULTS", 143.0f, AlignH::Left, y + 27.0f,
                   38.0f, 2.0f, COL_WHITE, COL_OUTLINE, 1.0f, 2.5f, true);
        return y + 54.0f;
    }

    return y;
}

} // namespace

static void draw_pc_options(ImDrawList *dl, const LayoutTransform &right, const ImOptions &o)
{
    static const char *const labels[] = {
        "RENDER SCALE", "ASPECT RATIO", "FULLSCREEN", "VSYNC", "FRAME INTERPOLATION",
        "HUD PALETTE", "FRAME GENERATION", "UPSCALING", "UPSCALE QUALITY", "ANISOTROPIC FILTER"
    };
    constexpr float x = 492.0f, width = 878.0f;
    float y = 168.0f;
    for (int row = 0; row < port_pc_option_rows(); ++row) {
        if (row == 0 || row == 4) {
            rect(dl, right, x, y, width, 38.0f, COL_SEC_OFF);
            draw_label(dl, right, row == 0 ? "DISPLAY" : "RENDERING", x + 18, AlignH::Left, y + 19,
                       24, 2, COL_WHITE, COL_OUTLINE, 1.0f, 2.0f, true);
            y += 44.0f;
        }
        const int option = port_pc_menu_option(row);
        if (o.row == row) rect(dl, right, x, y, width, 49.0f, COL_ROW_CUR);
#ifdef __ANDROID__
        android_touch_row(right.to_px(x,y),right.to_px(x+width,y+49),row-o.row);
#endif
        draw_label(dl, right, labels[option], x + 18, AlignH::Left, y + 24,
                   27, 2, COL_WHITE, COL_OUTLINE, 1.0f, 2.0f, true);
        int restart = 0;
        const char *value = port_pc_option_value(option, &restart);
        char text[64];
        std::snprintf(text, sizeof text, "%s %s %s", port_pc_option_can(option, -1) ? "<" : " ",
                      port_tr(value), port_pc_option_can(option, 1) ? ">" : " ");
        draw_label(dl, right, text, x + width - 18, AlignH::Right, y + (restart ? 17 : 24),
                   25, 2, COL_WHITE, COL_OUTLINE, 1.0f, 2.0f, true);
        if (restart) {
            draw_label(dl, right, "REQUIRES RESTART", x + width - 18, AlignH::Right, y + 37,
                       13, 1, COL_GRAY, COL_OUTLINE, 1.0f, 1.5f, true);
        }
        y += 54.0f;
    }
}

void draw_options(ImDrawList *dl, const LayoutTransform &lt, const ImOptions &o, Uint32 now) {
    if (!o.shown || port_ui_panels_off())
        return;

    const bool is_vs3 = PORT_IS_VS3 != 0;
    static const char *const kSectionsBL[10] = {
        "BGM", "VOICE", "SE", "RUMBLE", "VS TIME", "VS MODE", "PC", "CONTROLS", "MODS", "CHEATS"
    };
    static const char *const kSectionsVS3[11] = {
        "BGM", "VOICE", "SE", "RUMBLE", "VS TIME", "BP LIMIT", "VS MODE", "PC", "CONTROLS", "MODS", "CHEATS"
    };
    const char *const *sections = is_vs3 ? kSectionsVS3 : kSectionsBL;
    const int sec_count = is_vs3 ? IM_ARRAYSIZE(kSectionsVS3) : IM_ARRAYSIZE(kSectionsBL);
    const int cfg_vsmode = is_vs3 ? 6 : 5;
    const int cfg_pc = is_vs3 ? 7 : 6;
    const int cfg_ctrl = cfg_pc + 1;
    const int cfg_mods = cfg_pc + 2;
    const int cfg_cheats = cfg_pc + 3;
    const int cfg_exit = sec_count;

    LayoutTransform left = lt;
    left.x0 -= lt.len_px(lt.edge_shift);
    LayoutTransform right = lt;
    right.x0 += lt.len_px(lt.edge_shift);

    menu_title(dl,lt,now,"CONFIG");
    menu_guide(dl,lt,3,0);
    menu_guide(dl,lt,4,1);

    // ---- Stacked sections (anchored left) + open section rows ----
    auto section = [&](const LayoutTransform &where, float x, float y, float h, bool active) {
        if (!is_vs3) rect(dl,where,x,y,393,h,active ? pulsing_teal(now) : COL_SEC_OFF);
        else if (active) menu_style::focus(dl,where,x,y,393,h,1);
        else rect(dl,where,x,y,393,h,menu_style::glass);
    };
    const float sec_h = is_vs3 ? 48.0f : 51.0f;
    const float sec_step = is_vs3 ? 53.0f : 57.0f;
    float y = 168.0f;
    for (int i = 0; i < sec_count; ++i) {
        bool lit = (o.open == -1) ? (o.cursor == i) : (o.open == i);
        section(left,70,y,sec_h,lit);
#ifdef __ANDROID__
        if (o.open == -1) android_touch_row(left.to_px(70,y),left.to_px(463,y+sec_h),i-o.cursor);
        else if (lit) android_touch_area(left.to_px(70,y),left.to_px(463,y+sec_h),0x200);
#endif
        draw_label(dl, left, sections[i], 98.0f, AlignH::Left, y + sec_h * 0.5f,
                   32.0f, 3.0f, COL_WHITE, COL_OUTLINE, 1.0f, 2.0f, true);
        y += sec_step;
        if (o.open == i && i != cfg_mods && i != cfg_pc && i != cfg_cheats)
            y = draw_open_rows(dl, lt, left, right, o, y, now, is_vs3);
    }

    if (o.open == cfg_pc) draw_pc_options(dl, right, o);
    if (o.open == cfg_cheats) {
        constexpr float x = 492, width = 878;
        for (int i = 0; i < port_cheat_count(); ++i) {
            const float top = 162.f + 109.f * i;
            const bool unlocked = (o.cheats & (1 << i)) != 0;
            rect(dl, right, x, top, width, 100, COL_MOD_BG);
            if (i == o.row) border(dl, right, x, top, width, 100, 3, COL_AMBER);
            draw_label(dl, right, port_voice_cheat_label(i), x + 24, AlignH::Left, top + 36,
                       29, 1, COL_WHITE, COL_OUTLINE, 1, 2, true, 530);
            draw_label(dl, right, i == PORT_CHEAT_WEAPONS ? (unlocked ? "ON" : "OFF") : unlocked ? "UNLOCKED" : "A  Unlock", x + width - 24,
                       AlignH::Right, top + 36, 24, 1, unlocked ? COL_MOD_TEAL : COL_AMBER,
                       COL_OUTLINE, 1, 2, true, 255);
            draw_label(dl, right, port_voice_cheat_detail(i), x + 24, AlignH::Left, top + 73,
                       21, 0, COL_MOD_SUB, COL_OUTLINE, 1, 1, true, width - 48);
        }
    }

    // ---- MODS right-hand panel ----
    if (o.open == cfg_mods) {
        draw_mods_panel(dl, lt, o, now);
    }

    // ---- VS MODE screen split preview ----
    if (o.open == cfg_vsmode) {
        float top = y + 12.0f;
        ImFont *num_font = font_stats ? font_stats : font_main;
        if (o.v[7] == 0) {
            border(dl, lt, 546.0f, top, 345.0f, 102.0f, 6.0f, COL_P1);
            draw_box_text_outlined(dl, num_font, 46.0f, "1P", lt,
                                   546.0f, top, 345.0f, 102.0f,
                                   AlignH::Center, COL_P1, COL_OUTLINE, 2.5f);
            border(dl, lt, 546.0f, top + 132.0f, 345.0f, 102.0f, 6.0f, COL_P2);
            draw_box_text_outlined(dl, num_font, 46.0f, "2P", lt,
                                   546.0f, top + 132.0f, 345.0f, 102.0f,
                                   AlignH::Center, COL_P2, COL_OUTLINE, 2.5f);
        } else {
            border(dl, lt, 535.0f, top, 159.0f, 233.0f, 6.0f, COL_P1);
            draw_box_text_outlined(dl, num_font, 46.0f, "1P", lt,
                                   535.0f, top, 159.0f, 233.0f,
                                   AlignH::Center, COL_P1, COL_OUTLINE, 2.5f);
            border(dl, lt, 721.0f, top, 159.0f, 233.0f, 6.0f, COL_P2);
            draw_box_text_outlined(dl, num_font, 46.0f, "2P", lt,
                                   721.0f, top, 159.0f, 233.0f,
                                   AlignH::Center, COL_P2, COL_OUTLINE, 2.5f);
        }
    }

    // ---- EXIT button (anchored right; hidden while CONTROLS/MODS or VS3 PC is open) ----
    if (o.open != cfg_ctrl && o.open != cfg_mods && o.open != cfg_pc && o.open != cfg_cheats) {
        bool exit_sel = (o.open == -1 && o.cursor == cfg_exit);
        section(right,970,888,51,exit_sel);
#ifdef __ANDROID__
        android_touch_area(right.to_px(970,888),right.to_px(1363,939),0x200);
#endif
        draw_label(dl, right, "EXIT", 970.0f + 393.0f - 33.0f, AlignH::Right, 888.0f + 25.5f,
                   32.0f, 3.0f, COL_WHITE, COL_OUTLINE, 1.0f, 2.0f, true);
    }
}
