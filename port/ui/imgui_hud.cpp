#include "imgui_screens.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>
#include "imgui_kit.h"

using namespace imk;
void draw_hud_svg(ImDrawList *, const PortHud &);

void draw_threat(ImDrawList *dl, const LayoutTransform &lt, const ImSnapshot<int> &snapshot, Uint32 now_ms)
{
    if (!fresh(snapshot.tick, now_ms) || snapshot.value == 0)
        return;
    const int direction = snapshot.value;
    const char *label = direction == -1 ? "< INCOMING FIRE" :
                        direction == 1 ? "INCOMING FIRE >" :
                        direction == 2 ? "FIRE FROM BEHIND" : "MULTIPLE THREATS";
    const float x = direction == -1 ? 318.0f :
                    direction == 1 ? 882.0f : 570.0f;
    draw_slanted_box(dl, lt, x, 174.0f, 300.0f, 44.0f, 10.0f,
                     COL_PANEL_DARK, COL_WARN_TEXT, 2.0f, 0.0f);
    draw_box_text(dl, font_main, 24.0f, label, lt, x, 174.0f, 300.0f, 44.0f,
                  AlignH::Center, COL_WARN_TEXT, 0.0f);
}

void draw_hud(ImDrawList *dl, const LayoutTransform &lt, const ImSnapshot<PortHud> &snapshot, Uint32 now_ms) {
    if (!fresh(snapshot.tick, now_ms)) return;
    const PortHud &hud = snapshot.value;
    const bool vector = hud.vector != 0;
    if (vector) {
        draw_hud_svg(dl, hud);
        return;
    }
    const float master_alpha = (hud.paused != 0) ? 0.45f : 1.0f;
    const float pulse = blink_alpha(now_ms);
    ImFont *font = font_main;
    tw::Elements e(dl);

    // 1. Timer (centered, top): box at (576, 71), size 288 x 54
    if (hud.timer >= 0) {
        const float tx = 576.0f;
        const float ty = 71.0f;
        const float tw = 288.0f;
        const float th = 54.0f;
        e.begin("hud.timer_panel");
        const float skew = 12.0f;

        draw_slanted_box(dl, lt, tx, ty, tw, th, skew,
                         scale_alpha(COL_PANEL_DARK, master_alpha),
                         scale_alpha(COL_OUTLINE_DARK, master_alpha),
                         2.0f, 0.0f);

        // Subtle mecha corner accents on the timer frame
        const ImU32 accent_col = scale_alpha(
            (hud.warn != 0) ? COL_WARN_TEXT : COL_TEAL_MAIN, master_alpha);
        e.begin("hud.timer_accents");
        const float notch_thick = std::max(1.5f, lt.len_px(2.5f));
        dl->AddLine(lt.to_px(tx + skew + 6.0f, ty + 4.0f),
                    lt.to_px(tx + skew + 34.0f, ty + 4.0f),
                    accent_col, notch_thick);
        dl->AddLine(lt.to_px(tx + tw - 34.0f, ty + th - 4.0f),
                    lt.to_px(tx + tw - 6.0f, ty + th - 4.0f),
                    accent_col, notch_thick);

        int clamped_sec = std::max(0, hud.timer);
        int mins = clamped_sec / 60;
        int secs = clamped_sec % 60;
        char timer_buf[16];
        std::snprintf(timer_buf, sizeof(timer_buf), "%02d:%02d", mins, secs);

        ImU32 timer_col = (hud.warn != 0)
                              ? scale_alpha(COL_WARN_TEXT, master_alpha * pulse)
                              : scale_alpha(COL_TEAL_BRIGHT, master_alpha);

        e.begin("hud.timer");
        draw_box_text(dl, font, e.font(52), timer_buf, lt,
                      tx + skew * 0.5f, ty - 1.0f, tw, th,
                      AlignH::Center, timer_col, 0.0f);
    }

    // 2. HP bar & tags ("left" anchored, shift = -E)
    {
        const float anchor_left = -1.0f;
        const float bar_y = 126.0f;
        const float bar_h = 36.0f;
        const float skew = 12.0f;

        // "BG" badge at (36, 126), width 90
        e.begin("hud.bg_badge");
        draw_slanted_box(dl, lt, 36.0f, bar_y, 90.0f, bar_h, skew,
                         scale_alpha(COL_TEAL_BG, master_alpha),
                         scale_alpha(COL_OUTLINE_DARK, master_alpha),
                         2.0f, anchor_left);
        e.begin("hud.bg_label");
        draw_box_text(dl, font, e.font(24), "BG", lt,
                      36.0f + skew * 0.5f, bar_y, 90.0f, bar_h,
                      AlignH::Center, scale_alpha(COL_OUTLINE_DARK, master_alpha), anchor_left);

        // "DU" badge at (216, 126), width 86
        e.begin("hud.du_badge");
        draw_slanted_box(dl, lt, 216.0f, bar_y, 86.0f, bar_h, skew,
                         scale_alpha(COL_PANEL_DARK, master_alpha),
                         scale_alpha(COL_OUTLINE_DARK, master_alpha),
                         2.0f, anchor_left);
        e.begin("hud.du_label");
        draw_box_text(dl, font, e.font(24), "DU", lt,
                      216.0f + skew * 0.5f, bar_y, 86.0f, bar_h,
                      AlignH::Center, scale_alpha(COL_TEAL_MAIN, master_alpha), anchor_left);

        // Main HP bar at (300, 126), width 420
        const float hp_x = 300.0f;
        const float hp_w = 420.0f;
        const int hp_max = (hud.hp_max <= 0) ? 100 : hud.hp_max;
        const int hp_clamped = std::clamp(hud.hp, 0, hp_max);
        const float hp_ratio = static_cast<float>(hp_clamped) / static_cast<float>(hp_max);
        const bool in_danger = (hp_clamped * 10) < (hp_max * 3);

        // Missing-health backing
        e.begin("hud.hp_bar");
        draw_slanted_box(dl, lt, hp_x, bar_y, hp_w, bar_h, skew,
                         scale_alpha(COL_HP_MISSING, master_alpha),
                         0, 0.0f, anchor_left);

        // Active health fill
        if (hp_ratio > 0.0f) {
            const float fill_w = hp_w * hp_ratio;
            const float fill_alpha = in_danger ? (master_alpha * pulse) : master_alpha;
            const ImU32 fill_col = scale_alpha(in_danger ? COL_DANGER_FILL : COL_TEAL_MAIN, fill_alpha);
            const ImU32 hi_col   = scale_alpha(in_danger ? COL_DANGER_HI   : COL_TEAL_HILITE, fill_alpha);

            draw_slanted_box(dl, lt, hp_x, bar_y, fill_w, bar_h, skew,
                             fill_col, 0, 0.0f, anchor_left);

            // Top specular highlight line along the filled portion
            ImVec2 hi_a = lt.to_px(hp_x + skew + 2.0f, bar_y + 3.0f, anchor_left);
            ImVec2 hi_b = lt.to_px(hp_x + fill_w + skew - 2.0f, bar_y + 3.0f, anchor_left);
            if (hi_b.x > hi_a.x) {
                dl->AddLine(hi_a, hi_b, hi_col, std::max(1.5f, lt.len_px(2.5f)));
            }
        }

        // 10% segment ticks across the HP gauge
        const ImU32 tick_col = scale_alpha(COL_OUTLINE_DARK, master_alpha * 0.75f);
        const float tick_thick = std::max(1.0f, lt.len_px(1.5f));
        for (int i = 1; i < 10; ++i) {
            float frac = static_cast<float>(i) * 0.1f;
            float gx = hp_x + hp_w * frac;
            // Top edge is shifted by +skew, bottom edge by 0; draw upper/lower notch ticks
            dl->AddLine(lt.to_px(gx + skew, bar_y, anchor_left),
                        lt.to_px(gx + skew * 0.72f, bar_y + bar_h * 0.28f, anchor_left),
                        tick_col, tick_thick);
            dl->AddLine(lt.to_px(gx + skew * 0.28f, bar_y + bar_h * 0.72f, anchor_left),
                        lt.to_px(gx, bar_y + bar_h, anchor_left),
                        tick_col, tick_thick);
        }

        // Crisp 2-unit outer frame around the HP bar
        draw_slanted_box(dl, lt, hp_x, bar_y, hp_w, bar_h, skew,
                         0, scale_alpha(COL_OUTLINE_DARK, master_alpha), 2.0f, anchor_left);
    }

    // 3. Weapon panel text ("right" anchored, shift = +E; shown only when weapon != 0)
    if (hud.weapon != 0) {
        const float anchor_right = 1.0f;
        const ImU32 text_col = scale_alpha(COL_WHITE, master_alpha);
        const ImU32 out_col  = scale_alpha(COL_TEXT_OUTLINE, master_alpha);

        // Ammo: "%03d" centered in (1118, 893, 126 x 47), size 34
        int ammo_val = std::clamp(hud.ammo, 0, 999);
        char ammo_buf[16];
        e.begin("hud.ammo");
        std::snprintf(ammo_buf, sizeof(ammo_buf), "%03d", ammo_val);
        draw_box_text_outlined(dl, font, e.font(34), ammo_buf, lt,
                               1118.0f, 893.0f, 126.0f, 47.0f,
                               AlignH::Center, text_col, out_col, 2.0f, anchor_right);

        // Lock-on count: "%02d" centered in (1120, 945, 63 x 31), size 26
        int lock_val = std::clamp(hud.lock, 0, 99);
        char lock_buf[16];
        e.begin("hud.lock_count");
        std::snprintf(lock_buf, sizeof(lock_buf), "%02d", lock_val);
        draw_box_text_outlined(dl, font, e.font(26), lock_buf, lt,
                               1120.0f, 945.0f, 63.0f, 31.0f,
                               AlignH::Center, text_col, out_col, 2.0f, anchor_right);

        // Weapon name: uppercase, right-aligned in (844, 979, 520 x 28), size 23
        if (hud.weapon_name[0] != '\0') {
            char name_buf[sizeof(hud.weapon_name)];
            std::size_t i = 0;
            for (; i + 1 < sizeof(name_buf) && hud.weapon_name[i] != '\0'; ++i) {
                unsigned char ch = static_cast<unsigned char>(hud.weapon_name[i]);
                name_buf[i] = static_cast<char>(std::toupper(ch));
            }
            name_buf[i] = '\0';
            e.begin("hud.weapon_name");

            draw_box_text_outlined(dl, font, e.font(23), name_buf, lt,
                                   844.0f, 979.0f, 520.0f, 28.0f,
                                   AlignH::Right, text_col, out_col, 2.0f, anchor_right);
        }
    }
}
