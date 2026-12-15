#include "imgui_screens.h"

extern "C" {
#include "../src/mod/mod_api.h"
}

using namespace imk;

void draw_result(ImDrawList *dl, const LayoutTransform &lt, const ImSnapshot<PortResult> &r, Uint32 now) {
    static bool shown = false, closing;
    static Uint32 opened, closed;
    static float close_width, close_alpha;
    if (!fresh(r.tick, now)) { shown = false; return; }
    if (!shown) { opened = now; shown = true; closing = false; }
    auto cubic_out = [](float t) {
        float left = 1.f - std::clamp(t, 0.f, 1.f);
        return 1.f - left*left*left;
    };
    float elapsed = float(now - (r.first_tick ? r.first_tick : opened));
    float width = .13f + .87f*cubic_out(elapsed/200);
    float alpha = cubic_out((elapsed-160)/240);
    float x = 720 + 160*(1-alpha);
    if (r.value.phase >= 3) {
        if (!closing) {
            closing = true;
            closed = now;
            close_width = width;
            close_alpha = alpha;
        }
        float t = std::min(1.f, (now-closed)/200.f);
        width = close_width*(1-t*t*t);
        alpha = close_alpha*(1-t);
    } else {
        closing = false;
    }
    float half = .5f * width * (dl->GetClipRectMax().x - dl->GetClipRectMin().x) / lt.scale;
    tw::Elements e(dl); e.begin("result.banner");
    dl->AddRectFilled(lt.to_px(720-half,486), lt.to_px(720+half,594), IM_COL32(0,0,0,128));
    constexpr const char *words[] = {"YOU WIN", "YOU LOSE", "DRAW GAME"};
    int pick = r.value.pick;
    e.begin("result.label");
    if (pick >= 0 && pick < 3 && alpha > 0) {
        draw_label(dl, lt, words[pick], x, AlignH::Center, 540, e.font(50), 10,
                   pick == 0 ? IM_COL32(8,250,174,255) : IM_COL32(255,128,0,255),
                   IM_COL32(7,6,6,255), alpha, 4, true);
        if (port_mod_save_protected()) {
            ImFont *body = font_message ? font_message : font_main;
            dl->AddRectFilled(lt.to_px(720 - 300, 610), lt.to_px(720 + 300, 650),
                              scale_alpha(IM_COL32(18, 12, 4, 210), alpha), lt.len_px(4.0f));
            dl->AddRect(lt.to_px(720 - 300, 610), lt.to_px(720 + 300, 650),
                        scale_alpha(IM_COL32(255, 173, 16, 255), alpha), lt.len_px(4.0f), 0,
                        std::max(1.0f, lt.len_px(2.0f)));
            draw_box_text_outlined(dl, body, 26.0f, "MODS ACTIVE - SAVING SKIPPED", lt,
                                   720 - 290, 610, 580, 40, AlignH::Center,
                                   scale_alpha(IM_COL32(255, 224, 130, 255), alpha),
                                   scale_alpha(IM_COL32(10, 10, 10, 255), alpha), 2.0f);
        }
    }
}
