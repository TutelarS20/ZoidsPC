#include "imgui_screens.h"
#include "imgui_menu_style.h"
#include <cmath>
#include <cstring>

using namespace imk;
namespace {
struct TitleAnimation {
    ImTitleMenu displayed{}; // Keep the last visible content while fading out.
    Transition scroll;
    ScreenFade menu_alpha, message_alpha;
};
TitleAnimation anim;
}

void reset_title_animation() { anim = {}; }

void draw_title(ImDrawList *dl, const LayoutTransform &lt, const ImTitleMenu &m, Uint32 now) {
    ImTitleMenu &last = anim.displayed;
    const int previous_cursor = last.cursor;
    bool menu = fresh(m.tick, now) && m.count > 0;
    bool snap = false;
    if (menu) {
        snap = m.count != last.count || m.tick - last.tick >= 600u;
        for (int i = 0; !snap && i < m.count; ++i)
            snap = std::strcmp(m.labels[i], last.labels[i]) != 0;
        if (snap) std::memcpy(last.labels, m.labels, sizeof last.labels);
        last.count = m.count;
        last.cursor = m.cursor;
        last.tick = m.tick;
    }
    const bool wrap = last.count >= 3;
    constexpr Uint32 scroll_ms = 280;
    float target = float(last.cursor);
    if (wrap && !snap) {
        if (last.cursor != previous_cursor) {
            float current = anim.scroll.update(anim.scroll.to, now, scroll_ms);
            target += last.count * std::round((current - target) / last.count);
        } else {
            target = anim.scroll.to;
        }
    }
    float c = anim.scroll.update(target, now, scroll_ms, snap);
    if (wrap && c == target && target != last.cursor)
        c = anim.scroll.update(float(last.cursor), now, scroll_ms, true);
    float alpha = anim.menu_alpha.update(menu, now, 250);
    tw::Elements e(dl);
    if (alpha > 0) {
        ImU32 black = scale_alpha(IM_COL32(0, 0, 0, 0xb0), alpha);
        e.begin("title.menu_plate");
        if (PORT_IS_VS3) {
            menu_style::panel(dl,lt,380,558,680,228,alpha);
            menu_style::focus(dl,lt,394,636,652,72,alpha);
        } else fade_plate(dl, lt, 380, 636, 680, 72, black);
        float pulse = .5f - .5f * cosine_pulse(now, 1400);
        ImU32 highlight = IM_COL32(int(234 - 75*pulse), int(255 - 15*pulse), int(248 - 28*pulse), 255);
        int nearest = int(std::round(c));
        if (wrap) nearest = (nearest % last.count + last.count) % last.count;
        for (int i = 0; i < last.count; ++i) {
            float off = i - c;
            if (wrap) {
                off = std::fmod(off, float(last.count));
                if (off <= -.5f * last.count) off += last.count;
                else if (off > .5f * last.count) off -= last.count;
            }
            float d = std::fabs(off);
            if (d >= 2) continue;
            bool selected = i == nearest;
#ifdef __ANDROID__
            if (menu && d < 1.5f) {
                float y = 672 + off*74;
                android_touch_area(lt.to_px(380,y-37),lt.to_px(1060,y+37),
                                   i == last.cursor ? 0x100 : off < 0 ? 8 : 4);
            }
#endif
            e.begin("title.menu_label");
            draw_label(dl, lt, last.labels[i], 720, AlignH::Center, 672 + off * 74, e.font(44), 5,
                             selected ? highlight : IM_COL32(0xa8,0xc4,0xbc,255),
                             PORT_IS_VS3 ? IM_COL32_BLACK : selected ? IM_COL32(0x18,0xd8,0xb0,255) : IM_COL32(10,0x6a,0x54,128),
                             alpha * (d < 1 ? 1 - .45f*d : .55f*(2-d)));
        }
    }
    if (fresh(m.press_tick, now)) {
#ifdef __ANDROID__
        android_touch_area(lt.to_px(280,630),lt.to_px(1160,846),0x1000);
#endif
        float blink = .625f + .375f * cosine_pulse(now, 1800);
        e.begin("title.press_start");
        draw_label(dl, lt, "PRESS START", 720, AlignH::Center, 738, e.font(48), 6,
                         IM_COL32(255,0x5a,0x6a,255), IM_COL32(255,0x20,0x40,0xc0), blink);
    }
    bool message = fresh(m.msg_tick, now) && m.message[0];
    if (message) std::memcpy(last.message, m.message, sizeof last.message);
    alpha = anim.message_alpha.update(message, now, 200);
    if (alpha > 0) {
        e.begin("title.message_panel");
        dl->AddRectFilled(lt.to_px(0, 802), lt.to_px(1440, 876), scale_alpha(AS_PANEL, alpha));
        dl->AddRect(lt.to_px(0, 802), lt.to_px(1440, 876), scale_alpha(AS_CYAN_DK, alpha), 0, 0, lt.len_px(2));
        as_scan_lines(dl, lt, 0, 804, 1440, 70, .16f * alpha, 4, IM_COL32_BLACK);
        caution_band(dl, lt, 0, 876, 1440, 12, scale_alpha(AS_CYAN_HI, alpha));
        e.begin("title.message_text",last.message);
        ImFont *font = font_message ? font_message : font_main;
        const float line_height=e.font(36);
        const float px = lt.len_px(line_height);
        if (!font || !valid_text_size(px)) return;
        const char *end = last.message + std::strlen(last.message);
        float y = 839 - line_height*.5f * (1 + std::count(static_cast<const char *>(last.message), end, '\n'));
        for (const char *p = last.message; ; y += line_height) {
            const char *e = std::find(p, end, '\n');
            ImVec2 pos = lt.to_px(720, y);
            pos.x -= font->CalcTextSizeA(px, FLT_MAX, 0, p, e).x / 2;
            int first=dl->VtxBuffer.Size;
            dl->AddText(font, px, pos, scale_alpha(COL_WHITE, alpha), p, e);
            tw::text_run(dl,first,lt.to_px(0,y).x,lt.to_px(1440,y).x,{p,size_t(e-p)});
            if (e == end) break;
            p = e + 1;
        }
    }
}
