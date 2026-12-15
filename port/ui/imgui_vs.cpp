#include "imgui_screens.h"
#include "imgui_menu_style.h"
#include "imgui_vs_layout.h"
#include <cstdio>

using namespace imk;
namespace {
constexpr ImU32 orange = IM_COL32(255,136,0,255), black = IM_COL32_BLACK;
constexpr ImU32 red = IM_COL32(249,46,46,255), blue = IM_COL32(48,48,248,255);

void label(ImDrawList *dl, const LayoutTransform &lt, const char *text, float x, float y,
           float w, float h, float size, AlignH align, ImU32 color = IM_COL32_WHITE,
           ImFont *font=nullptr) {
    if (!font) font=ImGui::GetFont();
    if (!font || !valid_text_size(size * lt.scale)) return;
    float width = font->CalcTextSizeA(size * lt.scale, FLT_MAX, 0, text).x;
    if (width > w * lt.scale) size *= w * lt.scale / width;
    draw_box_text(dl,font,size,text,lt,x,y,w,h,align,color);
}
}

void draw_vs_menu(ImDrawList *dl, const LayoutTransform &lt,
                  const ImSnapshot<PortVsMenu> &snap, Uint32 now) {
    const auto &v = snap.value;
    if (!fresh(snap.tick,now) ||
        (v.screen != PORT_VS_MENU_SETUP && v.screen != PORT_VS_MENU_ENTRY)) return;

    menu_title(dl,lt,now,v.screen == PORT_VS_MENU_SETUP ? "SETUP" : "ENTRY");
    for (int i = 0; i < PORT_VS_MENU_GUIDES; ++i)
        menu_guide(dl,lt,i,v.guides[i]);

    tw::Elements group(dl);
    const ImU32 accent = PORT_IS_VS3 ? AS_CYAN_HI : orange;
    for (int side = 0; side < 2; ++side) {
        group.begin(vs_layout::column[side],"",side ? 3 : -3);
        const auto &p = v.side[side];
        float x = vs_layout::left[side];
        if (PORT_IS_VS3) rect(dl,lt,x,182,374,806,menu_style::glass);
        rect(dl,lt,x,182,374,32,side ? blue : red);
        label(dl,lt,side ? (p.variant ? "CPU" : "PLAYER 2") : "PLAYER 1",
              x,182,374,32,37,AlignH::Center);
        label(dl,lt,p.pilot_name,x+9,216,356,36,30,AlignH::Left);
        for (bool zoid : {false,true}) {
            float px = vs_layout::picture_x(side), py = vs_layout::picture_y(zoid);
            rect(dl,lt,px,py,vs_layout::picture_w,vs_layout::picture_h,black);
            border(dl,lt,px+2,py+2,vs_layout::picture_w-4,vs_layout::picture_h-4,2.5f,accent);
        }
        label(dl,lt,p.zoid_name,x+9,828,356,36,30,AlignH::Left);
        static constexpr const char *stat[] = {"DU","MB","DF"};
        char number[20];
        for (int i = 0; i < 3; ++i) {
            float sx = x + i*126;
            rect(dl,lt,sx,866,122,32,accent);
            label(dl,lt,stat[i],sx+9,866,112,32,29,AlignH::Left,black);
            rect(dl,lt,sx,902,122,32,black);
            border(dl,lt,sx,902,122,32,2,accent);
            std::snprintf(number,sizeof number,"%04d",p.stat[i]);
            label(dl,lt,number,sx+3,902,116,32,29,AlignH::Center,IM_COL32_WHITE,
                  imgui_current_stats_font());
        }
        rect(dl,lt,x,938,374,50,accent);
        rect(dl,lt,x+178,941,193,44,black);
        label(dl,lt,"TOTAL BP",x+8,938,163,50,27,AlignH::Left,black);
        std::snprintf(number,sizeof number,"%d",p.total_bp);
        label(dl,lt,number,x+182,938,183,50,31,AlignH::Right);
    }
}
