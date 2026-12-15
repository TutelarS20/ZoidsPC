#include "imgui_screens.h"

using namespace imk;

void draw_footer(ImDrawList *dl, const LayoutTransform &lt, const ImTitleFooter &f, Uint32 now) {
    if (!fresh(f.legal_tick, now)) return;
    constexpr const char *lines[] = {
        "PC port 2026, based on the Zoids VS. II decompilation by Jumar Macato ",
        u8"\u00a9 2004 Atari Interactive, Inc. All rights reserved.",
        "All trademarks are the property of their respective owners.",
        u8"\u00a91983-2004 TOMY \u00a91999-2001 SHO-PRO MBS JRK All Rights Reserved.",
        "ZOIDS is a trademark of TOMY Company, Ltd. and used under license.",
        u8"\u00a9 2004 Hasbro. All Rights Reserved"
    };
    constexpr const char *link = "github.com/jmacato/ZoidsVSTwo";
    constexpr float size = 23*NOTO_EM;
    ImFont *font = font_message ? font_message : font_main;
    if (!font || !valid_text_size(lt.len_px(size)) || !std::isfinite(lt.scale) || lt.scale <= 0) return;
    auto width = [&](const char *s) {
        return font->CalcTextSizeA(lt.len_px(size), FLT_MAX, 0, s).x / lt.scale;
    };
    // 27dp line boxes with the shared stylesheet's collapsed 5dp paragraph margins.
    float y = 879;
    for (int i = 0; i < IM_ARRAYSIZE(lines); ++i, y += 32) {
        tw::Elements e(dl);
        static const char *const ids[]={"footer.credit","footer.atari","footer.trademarks","footer.tomy","footer.zoids","footer.hasbro"};
        e.begin(ids[i],lines[i]);
        float w = width(lines[i]);
        float x = 720 - (w + (i ? 0 : width(link)))/2;
        ImU32 color = i ? COL_WHITE : IM_COL32(143,232,255,255);
        auto run = [&](const char *s, float left, ImU32 ink) {
            draw_box_text_outlined(dl,font,e.font(size),s,lt,left,y,0,27,AlignH::Left,ink,IM_COL32(0,0,0,192),2);
        };
        run(lines[i],x,color);
        // Simulate the heavier legal face; keep the differently coloured URL regular.
        draw_box_text(dl,font,e.font(size),lines[i],lt,x+1,y,0,27,AlignH::Left,color);
        if (!i) { e.begin("footer.link"); run(link,x+w,IM_COL32(200,244,255,255)); }
    }
}
