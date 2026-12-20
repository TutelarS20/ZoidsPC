#ifdef __ANDROID__
#include "android_menu.h"
#endif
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
    const auto &state = p.value;
    const char *second = state.online ? (state.ready ? "RETRY READY" : "RETRY") : "EXIT GAME";
#ifdef __ANDROID__
    mobile_ui::Canvas ui(dl);
    const float left=ui.w*.5f-186;
    dl->AddRectFilled(dl->GetClipRectMin(),dl->GetClipRectMax(),IM_COL32(0,0,0,120));
    ui.bar(left+16,70,340,44,true,"PAUSE",21,HudColorRole::Header);
    for (int i=0;i<PORT_PAUSE_COUNT;++i) {
        float y=126+i*64;
        bool selected=state.sel==i;
        ui.bar(left+16,y,340,54,selected);
        ui.label(port_tr(i==0 ? "RETURN GAME" : i==1 ? second : "REPORT A BUG"),
                 left+16,y+27,340,18,ui.white,true);
        android_touch_row(ui.p(left+16,y),ui.p(left+356,y+54),i-state.sel);
    }
    if (state.online) ui.label(state.peer_ready ? "TEAM READY" : "WAITING FOR TEAM",
                               left,325,372,14,ui.muted,true);
    return;
#endif
    auto report_button = [&](float x, float y, float width) {
        const bool selected = state.sel == PORT_PAUSE_REPORT;
        auto lo = lt.to_px(x,y), hi = lt.to_px(x+width,y+52);
#ifdef __ANDROID__
        android_touch_row(lo,hi,PORT_PAUSE_REPORT-state.sel);
#endif
        dl->AddRectFilled(lo,hi,scale_alpha(selected ? IM_COL32(192,38,47,255) : IM_COL32(82,21,29,240),a));
        dl->AddRect(lo,hi,scale_alpha(selected ? COL_WHITE : IM_COL32(236,77,82,255),a),0,0,lt.len_px(selected ? 3.f : 1.f));
        draw_label(dl,lt,"REPORT A BUG",720,AlignH::Center,y+26,28,1,
                   selected ? COL_WHITE : IM_COL32(255,142,142,255),IM_COL32_BLACK,a,2,true,width-16);
    };
    if (PORT_IS_VS3) {
        menu_style::panel(dl,lt,450,390,540,state.online ? 322 : 276,a);
        draw_label(dl,lt,"PAUSE",720,AlignH::Center,429,30,3,AS_CYAN_HI,IM_COL32_BLACK,a);
        for (int i=0; i<2; ++i) {
            const float y=464+60*i;
#ifdef __ANDROID__
            android_touch_row(lt.to_px(466,y),lt.to_px(974,y+56),i-state.sel);
#endif
            if (i==state.sel) menu_style::focus(dl,lt,466,y,508,56,a);
            draw_label(dl,lt,i ? second : "RETURN GAME",720,AlignH::Center,y+28,33,2,
                       i==state.sel ? AS_TEXT : menu_style::muted,IM_COL32_BLACK,a);
        }
        report_button(466,598,508);
        if (state.online)
            draw_label(dl,lt,state.peer_ready ? "TEAM READY" : "WAITING FOR TEAM",
                       720,AlignH::Center,681,23,2,AS_CYAN_HI,IM_COL32_BLACK,a);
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
        draw_label(dl, lt, i ? second : "RETURN GAME", 720, AlignH::Center, y+29, e.font(40), 4,
                   COL_WHITE, IM_COL32(13,11,12,255), a, 3, true);
    }
    report_button(484,666,472);
    if (p.value.online)
        draw_label(dl, lt, p.value.peer_ready ? "PARTNER READY" : "PARTNER WAITING",
                   720, AlignH::Center, 751, 27, 2, COL_WHITE, IM_COL32(13,11,12,255), a, 3, true);
}
