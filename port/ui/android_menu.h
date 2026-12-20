#pragma once
#include "imgui_assault.h"
#include "hud_palette.h"
#include "android_touch.h"
#include <algorithm>

// Landscape coordinates from the 915 x 412 Android boards. Keep the vertical
// rhythm and let the space between the left and right columns stretch.
namespace mobile_ui {
struct Canvas {
    ImDrawList *dl;
    float scale, w;
    ImVec2 origin;
    const bool legends = bl_palette::active();
    const ImU32 accent = legends ? bl_palette::orange : IM_COL32(79,209,232,255);
    const ImU32 gold = legends ? bl_palette::gold : IM_COL32(245,166,35,255);
    const ImU32 panel = legends ? IM_COL32(22,20,18,235) : IM_COL32(10,18,30,218);
    const ImU32 tile = legends ? IM_COL32(54,44,35,255) : IM_COL32(27,42,64,255);
    const ImU32 muted = legends ? IM_COL32(218,201,182,255) : IM_COL32(169,188,203,255);
    static constexpr ImU32 white = IM_COL32(240,247,252,255), dark = IM_COL32(10,18,30,255);
    static constexpr ImU32 line = IM_COL32(255,255,255,40);

    explicit Canvas(ImDrawList *d) : dl(d), origin(d->GetClipRectMin()) {
        auto hi = d->GetClipRectMax();
        scale = std::max(0.01f,std::min((hi.y-origin.y)/412.f,(hi.x-origin.x)/700.f));
        w = (hi.x-origin.x)/scale;
        origin.y += (hi.y-origin.y-412*scale)*.5f;
    }
    ImVec2 p(float x,float y) const { return {origin.x+x*scale,origin.y+y*scale}; }
    void box(float x,float y,float width,float h,ImU32 fill,float radius=12,ImU32 stroke=0) const {
        dl->AddRectFilled(p(x,y),p(x+width,y+h),fill,radius*scale);
        if (stroke) dl->AddRect(p(x,y),p(x+width,y+h),stroke,radius*scale);
    }
    void label(const char *s,float x,float cy,float width,float size,ImU32 ink,
               bool center=false,bool body=false) const {
        if (!s || !*s) return;
        auto font = imk::text_font(body ? imk::font_message : imk::font_stats,s);
        if (!font) return;
        float px = size*scale;
        float length = font->CalcTextSizeA(px,10000,0,s).x/scale;
        if (length>width) { px *= width/length; length=width; }
        auto pos = p(x+(center ? (width-length)*.5f : 0),cy);
        pos.y -= px*.5f;
        dl->AddText(font,px,pos,ink,s);
    }
    bool tap(float x,float y,float width,float h) const {
        return ImGui::IsMouseClicked(0) && ImGui::IsMouseHoveringRect(p(x,y),p(x+width,y+h),false);
    }
    // Render in the native 1080-line HUD units so borders and scan lines match FARM.
    void bar(float x,float y,float width,float h,bool selected,const char *text=nullptr,float size=18,
             HudColorRole role=HudColorRole::Action) const {
        constexpr float k=1080.f/412;
        imk::LayoutTransform lt{scale/k,origin.x,origin.y};
        imk::as_bar(dl,lt,x*k,y*k,width*k,h*k,text,
                    selected ? imk::AsState::Selected : imk::AsState::Normal,
                    imk::AlignH::Center,size*k,1,role);
        if (selected && role==HudColorRole::Action)
            dl->AddRectFilled(p(x+1,y+2),p(x+4,y+h-2),gold);
    }
    void icon(float x,float y,float side,imk::AsIcon kind,bool selected,float alpha=1) const {
        auto pos=p(x,y);
        imk::LayoutTransform lt{scale*side/100,pos.x,pos.y};
        imk::as_tile(dl,lt,0,0,100,kind,selected ? imk::AsState::Selected : imk::AsState::Normal,alpha);
    }
    void back(float x,float y) const {
        bar(x,y,48,48,false);
        dl->AddLine(p(x+15,y+24),p(x+34,y+24),white,2*scale);
        for (int d : {-1,1}) dl->AddLine(p(x+14,y+24),p(x+23,y+24+d*9),white,2*scale);
    }
};
}
