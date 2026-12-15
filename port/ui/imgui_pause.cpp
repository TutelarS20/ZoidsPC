#include "imgui_screens.h"
#include "imgui_menu_style.h"
#include <cmath>

using namespace imk;

void draw_pause(ImDrawList *dl, const LayoutTransform &lt, const ImSnapshot<PortPause> &p, Uint32 now) {
    static bool shown = false;
    static Uint32 opened;
    if (!fresh(p.tick, now)) { shown = false; return; }
    if (!shown) { opened = now; shown = true; }
    float a = std::min(1.f, (now-opened)/150.f);
    if (PORT_IS_VS3) {
        const auto &state = p.value;
        const char *second = state.online ? (state.ready ? "RETRY READY" : "RETRY") : "EXIT GAME";
        menu_style::panel(dl,lt,450,424,540,state.online ? 257 : 211,a);
        draw_label(dl,lt,"PAUSE",720,AlignH::Center,463,30,3,AS_CYAN_HI,IM_COL32_BLACK,a);
        for (int i=0; i<2; ++i) {
            const float y=498+60*i;
            if (i==state.sel) menu_style::focus(dl,lt,466,y,508,56,a);
            draw_label(dl,lt,i ? second : "RETURN GAME",720,AlignH::Center,y+28,33,2,
                       i==state.sel ? AS_TEXT : menu_style::muted,IM_COL32_BLACK,a);
        }
        if (state.online)
            draw_label(dl,lt,state.peer_ready ? "TEAM READY" : "WAITING FOR TEAM",
                       720,AlignH::Center,648,23,2,AS_CYAN_HI,IM_COL32_BLACK,a);
        return;
    }
    auto color = [a](ImU32 c) { return scale_alpha(c, a); };
    tw::Elements e(dl);
    e.begin("pause.title_plate");
    const int start = dl->VtxBuffer.Size;
    menu_plate(dl,lt,432,468,576,72,now,"PAUSE");
    for (int i = start; i < dl->VtxBuffer.Size; ++i)
        dl->VtxBuffer[i].col = scale_alpha(dl->VtxBuffer[i].col,a);
    for (int i = 0; i < 2; ++i) {
        float y = 540.f + 58*i;
        e.begin("pause.menu");
        dl->AddRectFilled(lt.to_px(484,y), lt.to_px(956,y+58), color(IM_COL32(8,6,5,255)));
        dl->AddRectFilled(lt.to_px(485,y+1), lt.to_px(955,y+57),
                          color(i == p.value.sel ? IM_COL32(16,237,165,255) : IM_COL32(19,137,100,255)));
        e.begin("pause.menu_label");
        const char *second = p.value.online ? (p.value.ready ? "RETRY READY" : "RETRY") : "EXIT GAME";
        draw_label(dl, lt, i ? second : "RETURN GAME", 720, AlignH::Center, y+29, e.font(40), 4,
                   COL_WHITE, IM_COL32(13,11,12,255), a, 3, true);
    }
    if (p.value.online)
        draw_label(dl, lt, p.value.peer_ready ? "PARTNER READY" : "PARTNER WAITING",
                   720, AlignH::Center, 692, 27, 2, COL_WHITE, IM_COL32(13,11,12,255), a, 3, true);
}
