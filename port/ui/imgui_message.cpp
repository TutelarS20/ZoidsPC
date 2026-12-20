#ifdef __ANDROID__
#include "android_menu.h"
#endif
#include "imgui_screens.h"
#include "imgui_assault.h"
#include <algorithm>

using namespace imk;

ImFont *imgui_picture_body_font();

// Fit whole diagonals into each span. Move the highlight, keeping both ends intact.
static void fitted_band(ImDrawList *dl, const LayoutTransform &lt, float x, float y,
                        float w, float h, ImU32 ink)
{
    const float span = w - h;
    if (span <= 0) return;
    const int count = std::max(1, int(span / 36.f + 1.f));
    const float stripe = span / (2 * count - 1);
    const float sweep = float(SDL_GetTicks() % 2200) / 2200.f;
    for (int i = 0; i < count; ++i) {
        const float p = x + 2 * i * stripe;
        const float distance = (i + .5f) / count - (1.5f * sweep - .25f);
        const float glow = std::max(0.f, 1.f - 16.f * distance * distance);
        dl->AddQuadFilled(lt.to_px(p, y + h), lt.to_px(p + stripe, y + h),
                          lt.to_px(p + stripe + h, y), lt.to_px(p + h, y),
                          scale_alpha(ink, .7f + .3f * glow));
    }
}

void caution_band(ImDrawList *dl, const LayoutTransform &lt, float x, float y,
                  float w, float h, ImU32 ink)
{
    if (PORT_IS_VS3) return fitted_band(dl, lt, x, y, w, h, ink);
    constexpr float pitch = 36.f;
    const float phase = float(SDL_GetTicks() % 1800) * pitch / 1800.f;
    dl->PushClipRect(lt.to_px(x, y), lt.to_px(x + w, y + h), true);
    for (float p = x - h - pitch + phase; p < x + w; p += pitch) {
        dl->AddQuadFilled(lt.to_px(p, y + h), lt.to_px(p + pitch / 2, y + h),
                          lt.to_px(p + pitch / 2 + h, y), lt.to_px(p + h, y), ink);
    }
    dl->PopClipRect();
}

void draw_prompt(ImDrawList *dl, const LayoutTransform &lt, const char *text,
                 bool buttons, bool yes, bool preview, float alpha)
{
    while (*text == ' ' || *text == '\n') ++text;
    if (!*text || alpha <= 0.f) return;
    auto *body = imgui_picture_body_font();
    if (!body) body = ImGui::GetFont();
    const auto lo = dl->GetClipRectMin(), hi = dl->GetClipRectMax();
    const float left = (lo.x - lt.x0) / lt.scale, top = (lo.y - lt.y0) / lt.scale;
    const float width = (hi.x - lo.x) / lt.scale, height = (hi.y - lo.y) / lt.scale;
    body = text_font(body, text);
#ifdef __ANDROID__
    if (!preview) {
        mobile_ui::Canvas c(dl);
        int first=dl->VtxBuffer.Size;
        float w=std::min(c.w-64,buttons ? 380.f : 500.f), x=(c.w-w)/2;
        float size=21*c.scale, wrap=(w-44)*c.scale;
        auto measure=[&]() {return body->CalcTextSizeA(size,FLT_MAX,wrap,text).y/c.scale;};
        while (measure()>228 && size>c.scale*8) size-=c.scale;
        float h=std::clamp(measure()+148.f,192.f,384.f), y=(412-h)/2;
        dl->AddRectFilled(lo,hi,IM_COL32(0,0,0,145));
        c.box(x,y,w,h,c.legends ? IM_COL32(30,25,21,255) : IM_COL32(19,30,48,255),0,c.line);
        c.bar(x,y,w,40,true,port_tr(buttons?"CONFIRM":"MESSAGE"),19,HudColorRole::Header);
        dl->AddText(body,size,c.p(x+22,y+54),c.white,text,nullptr,wrap);
        float bw=buttons ? (w-54)/2 : w-40;
        for (int i=0;i<(buttons?2:1);++i) {
            bool active=!buttons || (i==0)==yes;
            float a=x+20+i*(bw+14), b=y+h-72;
            c.bar(a,b,bw,52,active);
            c.label(port_tr(buttons ? (i?"NO":"YES") : "OK"),a,b+26,bw,18,c.white,true);
            if (alpha>.9f) android_touch_prompt(c.p(a,b),c.p(a+bw,b+52),active,i==0);
        }
        for (int i=first;i<dl->VtxBuffer.Size;++i)
            dl->VtxBuffer[i].col=scale_alpha(dl->VtxBuffer[i].col,alpha);
        return;
    }
#endif
    const float natural = body->CalcTextSizeA(lt.len_px(43), FLT_MAX, 0, text).x / lt.scale;
    const float limit = std::max(81.f, std::min(width - 112.f, preview ? 760.f : 1200.f));
    const float w = std::min(limit, std::max(preview ? 480.f : 560.f, natural + 88.f));
    const float wrap = std::max(1.f, lt.len_px(w - 80));
    float size = 43;
    auto measure = [&] { return body->CalcTextSizeA(lt.len_px(size), FLT_MAX, wrap, text).y / lt.scale; };
    float lines = measure();
    while (lines > height - 300 && size > 2) {
        size -= 1;
        lines = measure();
    }
    const float h = std::max(302.f, lines + 224);
    const float x = left + (preview ? 56.f : (width - w) * .5f);
    const float y = top + (preview ? height - h - 30 : (height - h) * .5f);
    const int first = dl->VtxBuffer.Size;
    tw::Elements e(dl);
    e.begin("message.border");
    if (!preview) dl->AddRectFilled(lo, hi, IM_COL32(0, 7, 12, 144));
    const bool vs3 = PORT_IS_VS3;
    const bool legends = bl_palette::active();
    const ImU32 accent = legends ? bl_palette::orange : AS_CYAN_HI;
    dl->AddRectFilled(lt.to_px(x - 4, y - 4), lt.to_px(x + w + 4, y + h + 4), vs3 ? IM_COL32_BLACK : AS_BORDER);
    e.begin("message.panel");
    if (!vs3) {
        dl->AddRectFilled(lt.to_px(x, y), lt.to_px(x + w, y + h), IM_COL32(7, 27, 38, 250));
        as_scan_lines(dl, lt, x + 2, y + 60, w - 4, h - 62, .16f, 4, IM_COL32_BLACK);
    }
    dl->AddRect(lt.to_px(x, y), lt.to_px(x + w, y + h), vs3 ? accent : AS_CYAN_DK, 0, 0, lt.len_px(3));
    e.begin("message.header");
    const char *title = port_tr(buttons ? "CONFIRM" : "MESSAGE");
    const float size_title = e.font(30);
    if (legends) {
        rect(dl,lt,x,y,w,60,accent);
    } else if (vs3) {
        const float label = text_font(ImGui::GetFont(), title)->CalcTextSizeA(lt.len_px(size_title), FLT_MAX, 0, title).x / lt.scale;
        const float side = (w - label) * .5f - 40;
        caution_band(dl, lt, x + 12, y + 16, side, 28, accent);
        caution_band(dl, lt, x + w - side - 12, y + 16, side, 28, accent);
        caution_band(dl, lt, x + 12, y + h - 20, w - 24, 14, accent);
    } else {
        as_bar(dl, lt, x, y, w, 60, nullptr, AsState::Selected, AlignH::Left, 0, 1, HudColorRole::Header);
        caution_band(dl, lt, x + 238, y + 3, w - 241, 54, IM_COL32(0, 0, 0, 93));
        caution_band(dl, lt, x + 2, y + h - 17, w - 4, 15, accent);
    }
    draw_box_text(dl, ImGui::GetFont(), size_title, title, lt, x + 26, y, w - 52, 60,
                  vs3 ? AlignH::Center : AlignH::Left, legends ? IM_COL32_BLACK : vs3 ? accent : AS_TEXT_DK);
    e.begin("message.text", text);
    dl->AddText(body, lt.len_px(size), lt.to_px(x + 40, y + 60 + (h - 158 - lines) * .5f),
                AS_TEXT, text, nullptr, wrap);
    const float bw = buttons ? (w - 80) * .5f : (w - 80) * .55f;
    for (int i = 0; i < (buttons ? 2 : 1); ++i) {
        const bool selected = !buttons || (i == 0) == yes;
        const float bx = x + (buttons ? 30 + i * (bw + 20) : (w - bw) * .5f);
        const float by = y + h - 88;
        e.begin("message.button");
        if (legends)
            rect(dl,lt,bx,by,bw,60,selected ? accent : bl_palette::guide);
        else if (selected && vs3)
            dl->AddRectFilled(lt.to_px(bx, by), lt.to_px(bx + bw, by + 60), accent);
        else if (selected)
            as_bar(dl, lt, bx, by, bw, 60, nullptr, AsState::Selected, AlignH::Center, 0, 1);
        else
            dl->AddRect(lt.to_px(bx, by), lt.to_px(bx + bw, by + 60), AS_BAR, 0, 0, lt.len_px(2));
#ifdef __ANDROID__
        if (alpha > .9f)
            android_touch_prompt(lt.to_px(bx, by), lt.to_px(bx+bw, by+60), selected, i == 0);
#endif
        e.begin("message.button_label");
        draw_box_text(dl, ImGui::GetFont(), e.font(29), buttons ? (i ? "NO" : "YES") : "OK",
                      lt, bx, by, bw, 60, AlignH::Center, selected ? AS_TEXT_DK : AS_TEXT);
    }
    for (int i = first; i < dl->VtxBuffer.Size; ++i)
        dl->VtxBuffer[i].col = scale_alpha(dl->VtxBuffer[i].col, alpha);
}

void draw_message(ImDrawList *dl, const LayoutTransform &lt, const ImSnapshot<PortMessage> &m, Uint32 now)
{
    if (!fresh(m.tick, now)) return;
    // Measure from publication, so a capture made after the animation is already opaque.
    const float alpha = std::min({1.f, (now - m.first_tick + 16.f) / 130.f, (200.f - (now - m.tick)) / 90.f});
    draw_prompt(dl, lt, m.value.text, m.value.buttons, m.value.yes, false, alpha);
}
