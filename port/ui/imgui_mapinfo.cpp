#include "imgui_screens.h"
#include <string_view>
#include "imgui_assault.h"
#include "../src/port_game.h"

ImFont *imgui_picture_body_font();
bool draw_menu_picture(ImDrawList *, const imk::LayoutTransform &, std::string_view,
                       float, float, float, float);

namespace {
HudColorRole map_header() {
    return bl_palette::active() ? HudColorRole::Header : HudColorRole::Action;
}

void panel(ImDrawList *dl, const imk::LayoutTransform &lt, const char *id,
           float ox, float oy, float x, float y, float w, float h, ImU32 color,
           int anchor_dir, bool assault_bar=false, float alpha=1.0f) {
    tw::Elements e(dl);
    e.begin(id,{},anchor_dir);
    if (assault_bar)
        imk::as_bar(dl,lt,ox+x,oy+y,w,h,nullptr,imk::AsState::Normal,
                    imk::AlignH::Left,24,std::clamp(alpha,0.0f,1.0f),map_header());
    else
        imk::rect(dl,lt,ox+x,oy+y,w,h,color);
}

void condition(ImDrawList *dl, const imk::LayoutTransform &lt, const char *id,
               const char *label, float x, float y, float alpha) {
    tw::Elements e(dl);
    e.begin(id,{},-1);
    imk::as_bar(dl,lt,x,y,172,40,nullptr,imk::AsState::Normal,imk::AlignH::Center,0,alpha,map_header());
    imk::draw_box_text(dl,ImGui::GetFont(),23,label,lt,x+8,y+2,156,36,
                       imk::AlignH::Center,imk::scale_alpha(bl_palette::active() ? IM_COL32_BLACK : imk::AS_TEXT_DK,alpha));
}

void description(ImDrawList *dl, const imk::LayoutTransform &lt, const PortMapInfo &m, float alpha) {
    const char *text = m.description[0] ? m.description : m.member.name;
    if (!text[0] || alpha <= 0.0f) return;
    ImFont *font = imgui_picture_body_font();
    if (!font) return;
    tw::Elements e(dl);
    e.begin_child("mapinfo.description",{},"mapinfo.info_panel",0,tw::map_anchor(1));
    const float top = m.has_preview ? 121.0f : -205.0f;
    const ImVec2 lo = lt.to_px(m.o4[0]-289,m.o4[1]+top);
    const ImVec2 hi = lt.to_px(m.o4[0]+285,m.o4[1]+(m.stage_preview ? 24 : 292));
    const float width = hi.x-lo.x;
    float size = lt.len_px(e.font(44));
    while (size > lt.len_px(22) &&
           font->CalcTextSizeA(size,FLT_MAX,width,text).y > hi.y-lo.y)
        size -= lt.len_px(1);
    dl->PushClipRect(lo,hi,true);
    dl->AddText(font,size,lo,imk::scale_alpha(bl_palette::active() ? IM_COL32_WHITE : IM_COL32(235,249,255,255),alpha),text,nullptr,width);
    dl->PopClipRect();
}
}

void draw_mapinfo(ImDrawList *dl, const imk::LayoutTransform &lt,
                  const ImSnapshot<PortMapInfo> &s, Uint32 now) {
    if (!imk::fresh(s.tick,now) || !s.value.on) return;
    const auto &m=s.value;
    auto fade=[](ImU32 c,float a){return (c&0x00ffffffu)|((ImU32)(float((c>>24)&255)*std::clamp(a,0.f,1.f))<<24);};
    auto bar=IM_COL32(255,128,0,255);
    auto shade=bl_palette::active() ? IM_COL32(0,0,0,175) : IM_COL32(6,42,58,150);
    auto black=bl_palette::active() ? IM_COL32(0,0,0,225) : IM_COL32(6,30,40,225);
    float a1=m.panel_alpha[0],a3=m.panel_alpha[1],a4=m.panel_alpha[2];
    panel(dl,lt,"mapinfo.team",m.o1[0],m.o1[1],269,-24,701,48,fade(shade,a1),-1);
    // The shade starts in the left group, but ends in the right group.
    float span = lt.edge_shift * (tw::map_anchor(1) - tw::map_anchor(-1));
    panel(dl,lt,"mapinfo.info_panel",m.o4[0],m.o4[1],-305,-290,609,594,fade(black,a4),1);
    panel(dl,lt,"mapinfo.battle",m.o1[0],m.o1[1],-320,-24,589,48,fade(bar,a1),-1,true,a1);
    if (PORT_IS_VS3) {
        panel(dl,lt,"mapinfo.bottom",m.o3[0],m.o3[1],-288,-148,583,118,fade(black,a3),-1);
        condition(dl,lt,"mapinfo.victory","VICTORY",m.o3[0]-273,m.o3[1]-133,a3);
        condition(dl,lt,"mapinfo.defeat","DEFEAT",m.o3[0]-273,m.o3[1]-81,a3);
        description(dl,lt,m,a4);
        if (m.member.face && a4 > 0.0f) {
            tw::Elements e(dl);
            e.begin_child("mapinfo.member_preview",{}, "mapinfo.info_panel",0,tw::map_anchor(1));
            // Match the original type-5 picture frame in the information panel.
            const float x = m.o4[0]-80, y = m.o4[1]-183;
            imk::border(dl,lt,x-2,y-2,360,289,2,fade(bl_palette::active() ? bl_palette::gold : VS3_GOLD,a4));
            draw_zoid_thumbnail(dl,lt,m.member,x+356,y,356,285);
        } else if (m.stage_preview && a4 > 0.0f) {
            tw::Elements e(dl);
            e.begin_child("mapinfo.stage_preview",{}, "mapinfo.info_panel",0,tw::map_anchor(1));
            draw_menu_picture(dl,lt,"mapinfo.stage_preview",m.o4[0]-279,m.o4[1]+41,558,237);
        }
    } else {
        panel(dl,lt,"mapinfo.bottom",m.o3[0],m.o3[1],-288,-119,1295+span,145,fade(shade,a3),-1);
        panel(dl,lt,"mapinfo.victory",m.o3[0],m.o3[1],-286,-151,590,31,fade(bar,a3),-1,true,a3);
        panel(dl,lt,"mapinfo.defeat",m.o3[0],m.o3[1],-286,-61,590,31,fade(bar,a3),-1,true,a3);
    }
    tw::Elements e(dl);
    if (PORT_IS_VS3) e.begin("mapinfo.info_header",{},1);
    else e.begin_child("mapinfo.info_header",{},"mapinfo.info_panel",0,1);
    imk::as_bar(dl,lt,m.o4[0]-305,m.o4[1]-322,609,32,nullptr,
                imk::AsState::Normal,imk::AlignH::Left,24,std::clamp(a4,0.0f,1.0f),map_header());
}
