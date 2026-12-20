#ifdef __ANDROID__
#include "android_menu.h"
#endif
#include "imgui_screens.h"
#include "imgui_assault.h"
#include "../src/port_menu_settings.h"
#include "imgui_impl_gfx.h"
#include <map>
#include <mutex>
extern "C" {
#define _Noreturn [[noreturn]]
#include "../src/port.h"
#undef _Noreturn
}

using namespace imk;
namespace {
std::map<std::string,ImTextureData> icons;
PortPicture icon_frame[8], published_icons[8];
int icon_count, published_count;
std::mutex icons_mutex;
static constexpr struct { const char *label; int action; } guides[] = {
    {"SELECT",0},{"EXIT",1},{"DETAIL",4},{"COLORING",2},{"REMOVE",5},{"PARTS LIST",6},
    {"MENU OFF",3},{nullptr,0},{nullptr,0},{"REMOVE",5},{"VARIANT",2}
};

// Bake the same procedural artwork (including the user's actual key name) once
// at 2x design resolution. Keep the alpha straight for AddImage's blend mode.
ImTextureData &icon_texture(bool screw,const std::string &style,const std::string &name) {
    auto [it,create]=icons.try_emplace(screw?"screw":style+"/"+name);
    auto &tex=it->second;
    if (!create) return tex;
    int w=screw?52:132,h=screw?52:64;
    tex.Create(ImTextureFormat_RGBA32,w,h);
    LayoutTransform basis{2.f,w*.5f,h*.5f};
    ImDrawList mesh(ImGui::GetDrawListSharedData());
    mesh._ResetForNewFrame();
    mesh._SetPixelDensity(1.f);
    mesh.PushClipRect({0,0},{float(w),float(h)});
    mesh.PushTexture(ImGui::GetIO().Fonts->TexRef);
    if (screw) plate_screw(&mesh,basis,0,0);
    else pad_icon(&mesh,basis,0,0,30,style,name,1);
    auto edge=[](ImVec2 a,ImVec2 b,ImVec2 p) {
        return (b.x-a.x)*(p.y-a.y)-(b.y-a.y)*(p.x-a.x);
    };
    for (auto &cmd:mesh.CmdBuffer) {
        auto *atlas=cmd.TexRef._TexData;
        if (!atlas || !atlas->Pixels) continue;
        for (unsigned i=0;i+2<cmd.ElemCount;i+=3) {
            const auto *v=mesh.VtxBuffer.Data+cmd.VtxOffset;
            auto *idx=mesh.IdxBuffer.Data+cmd.IdxOffset+i;
            auto a=v[idx[0]],b=v[idx[1]],c=v[idx[2]];
            float area=edge(a.pos,b.pos,c.pos);
            if (std::fabs(area)<1e-6f) continue;
            int x0=std::max(0,int(std::floor(std::min({a.pos.x,b.pos.x,c.pos.x}))));
            int y0=std::max(0,int(std::floor(std::min({a.pos.y,b.pos.y,c.pos.y}))));
            for (int y=y0;y<h && y<std::max({a.pos.y,b.pos.y,c.pos.y});++y)
            for (int x=x0;x<w && x<std::max({a.pos.x,b.pos.x,c.pos.x});++x) {
                ImVec2 p{x+.5f,y+.5f};
                float u=edge(b.pos,c.pos,p)/area,t=edge(c.pos,a.pos,p)/area,s=1-u-t;
                if (std::min({u,t,s})<0) continue;
                int ax=std::clamp(int((u*a.uv.x+t*b.uv.x+s*c.uv.x)*atlas->Width),0,atlas->Width-1);
                int ay=std::clamp(int((u*a.uv.y+t*b.uv.y+s*c.uv.y)*atlas->Height),0,atlas->Height-1);
                auto channel=[&](int shift) {
                    return u*((a.col>>shift)&255)+t*((b.col>>shift)&255)+s*((c.col>>shift)&255);
                };
                auto *dst=(unsigned char *)tex.GetPixelsAt(x,y);
                auto *src=(unsigned char *)atlas->GetPixelsAt(ax,ay);
                float alpha=channel(24)*src[atlas->BytesPerPixel-1]/65025.f;
                float back=dst[3]*(1-alpha)/255.f, out=alpha+back;
                if (out>0) for (int k=0;k<3;++k)
                    dst[k]=(unsigned char)std::clamp((channel(k*8)*alpha+dst[k]*back)/out,0.f,255.f);
                dst[3]=(unsigned char)std::clamp(out*255.f+.5f,0.f,255.f);
            }
        }
    }
    ImGui_ImplGfx_UpdateTexture(&tex);
    return tex;
}

void icon(ImDrawList *dl,const LayoutTransform &lt,float x,float y,const char *id,
          bool screw,const std::string &style={},const std::string &name={},float scale=1) {
    // Key labels depend on the current font atlas. Draw them in this frame
    // so the first encounter with a glyph cannot cache a blank button.
    if (!screw) {
        pad_icon(dl,lt,x,y,30,style,name,1);
        if (!id) return;
    }
    // Keep a texture for the UI inspector, which also lists bound buttons.
    auto &tex=icon_texture(screw,style,name);
    float hw=tex.Width*.25f*scale,hh=tex.Height*.25f*scale;
    if (screw) dl->AddImage(tex.GetTexRef(),lt.to_px(x-hw,y-hh),lt.to_px(x+hw,y+hh));
    if (id && icon_count<8) {
        auto &p=icon_frame[icon_count++];
        SDL_snprintf(p.name,sizeof p.name,"%s",id);
        p.texture=(void *)(intptr_t)tex.TexID;
        for(int j=0;j<4;++j) {
            p.xy[j][0]=x+((j&1)?hw:-hw);
            p.xy[j][1]=y+((j&2)?hh:-hh);
        }
    }
}
void input_icon(ImDrawList *dl,const LayoutTransform &lt,float cx,float cy,int kind,const char *id) {
    bool known = kind >= 0 && kind < (int)(sizeof guides / sizeof guides[0]) && guides[kind].label;
    char buf[64]{};
    std::string style, name;
    if (port_input_glyph(known ? guides[kind].action : 0,buf,sizeof buf)) {
        std::string path(buf);
        auto slash = path.find('/',7);
        if (path.compare(0,7,"glyphs/") == 0 && slash != path.npos && path.size() >= slash+5
            && path.compare(path.size()-4,4,".png") == 0) {
            style = path.substr(7,slash-7);
            name = path.substr(slash+1,path.size()-slash-5);
        }
    } else name = buf;
    icon(dl,lt,cx,cy,id,false,style,name);
}

// The small pilot and Zoid captions use the same material at half height.
void plate(ImDrawList *dl, const LayoutTransform &lt, float x, float y, float w, float h,
           Uint32 now, const char *caption, const char *previous, float blend, bool header)
{
    constexpr auto rgb = [](unsigned c) { return IM_COL32(c >> 16, (c >> 8) & 255, c & 255, 255); };
    static constexpr ImU32 amber[] = {rgb(0xb05700),rgb(0x8f4700),rgb(0x673300),rgb(0x402000),
        rgb(0x180c00),rgb(0x100800),rgb(0x381c00),rgb(0x603000),rgb(0x884300),rgb(0xb05700)};
    const bool alternate = port_config_hud_palette() == PORT_HUD_PALETTE_BATTLE_LEGENDS;
    const ImU32 *stops = amber;
    const ImU32 ink = alternate ? (header ? bl_palette::orange : COL_WHITE) : VS3_GOLD;
    tw::Elements e(dl);
    const float scale = h / 72.f;
    const float cap = 54 * scale;
    const float center = y + h / 2;
    if (header) e.begin("farm.title_plate",{},-3);
    if (alternate && !header) {
        rect(dl,lt,x,y,w,h,bl_palette::orange);
        draw_label(dl,lt,caption,x+w/2,AlignH::Center,center,h,2,ink,IM_COL32_BLACK,1,2,true,w-16);
        return;
    }
    rect(dl,lt,x,y,w,h,alternate ? rgb(0xf38c00) : rgb(0xf89000));
    if (header) e.begin("farm.title_stripes",{},-3);
    scrolling_stripes(dl,lt,x+cap,y+5*scale,w-2*cap,63*scale,9*scale,
                      stops[0],stops[5],15*scale,now,stops,10);
    if (header) e.begin("farm.title_label",{},-3);
    const float font = (header ? e.font(54) : 54.f) * scale;
    auto text = [&](const char *str, float offset, float alpha) {
        if (!str || alpha <= 0) return;
        draw_label(dl,lt,str,x+w/2,AlignH::Center,center+(.5f+offset)*scale,font*1.254f,
                   6*scale,ink,IM_COL32_BLACK,alpha,3*scale,true,w-2*cap-32);
    };
    text(previous,-9*blend,1-blend);
    text(caption,9*(1-blend),blend);
    for (int side = 0; side < 2; ++side) {
        if (header) e.begin("farm.screw",{},-3);
        const char *id = side ? "title_screw_right" : "title_screw_left";
        icon(dl,lt,x+(side ? w-cap/2 : cap/2),center,header ? id : nullptr,true,{},{},scale);
    }
}
}

const char *guide_caption(int kind) {
    return kind >= 0 && kind < (int)(sizeof guides / sizeof guides[0]) ? guides[kind].label : nullptr;
}


void guide_icon(ImDrawList *dl, const LayoutTransform &lt, float x, float y, int kind)
{
#ifdef __ANDROID__
    if (guide_caption(kind)) {
        static const int bits[] = {0x100,0x200,0x400,0x800,0x10,0x40,0x20};
        android_touch_area(lt.to_px(x-32,y-40),lt.to_px(x+220,y+40),bits[guides[kind].action]);
    }
#endif
    input_icon(dl,lt,x,y,kind,nullptr);
}

void menu_title(ImDrawList *dl, const LayoutTransform &lt, Uint32 now, const char *caption,
                const char *previous, float blend)
{
    plate(dl,lt,72,72,648,72,now,caption,previous,blend,true);
}

void menu_plate(ImDrawList *dl, const LayoutTransform &lt, float x, float y, float w, float h,
                Uint32 now, const char *caption)
{
    plate(dl,lt,x,y,w,h,now,caption,nullptr,1,false);
}

void menu_guide(ImDrawList *dl, const LayoutTransform &lt, int slot, int kind, const char *caption)
{
    if (!caption) caption = guide_caption(kind);
    if (!caption || slot < 0 || slot >= 6) return;
#ifdef __ANDROID__
    if (guide_caption(kind)) {
        static const int bits[] = {0x100,0x200,0x400,0x800,0x10,0x40,0x20};
        mobile_ui::Canvas ui(dl);
        float gx=ui.w-106-(2-slot%3)*104, gy=6+(slot<3 ? 0 : 34);
        ui.bar(gx,gy,100,32,false,port_tr(caption),15);
        if (kind==2) android_touch_detail(ui.p(gx,gy),ui.p(gx+100,gy+32));
        else android_touch_area(ui.p(gx,gy),ui.p(gx+100,gy+32),bits[guides[kind].action]);
    }
    return;
#endif
    const float x = slot < 3 ? 754 : 1026, y = 72 + 36*(slot%3);
    const float width = slot < 3 ? 198 : 268;
    tw::Elements e(dl);
    e.begin("farm.guide_icon","",3);
    if (bl_palette::active()) {
        rect(dl,lt,x,y,70,34,IM_COL32_BLACK);
        rect(dl,lt,x+72,y,width,34,bl_palette::guide);
    }
    input_icon(dl,lt,x+36,y+18,kind,("guide_"+std::to_string(slot)).c_str());
    e.begin("farm.guide_label",{},3);
    draw_label(dl,lt,caption,x+80,AlignH::Left,y+18,e.font(30),2,COL_WHITE,
               IM_COL32(0,0,0,240),1,2.5f,true,width-12);
}

void farm_icon_publish() {
    std::lock_guard lock(icons_mutex);
    std::copy_n(icon_frame,icon_count,published_icons);
    published_count=icon_count;
    icon_count=0;
}
int farm_icon_debug(PortPicture *out,int cap) {
    std::lock_guard lock(icons_mutex);
    int n=std::min(cap,published_count);
    std::copy_n(published_icons,n,out);
    return n;
}
void farm_icon_shutdown() {
    for (auto &[key,tex]:icons) {
        tex.SetStatus(ImTextureStatus_WantDestroy);
        tex.UnusedFrames=1;
        ImGui_ImplGfx_UpdateTexture(&tex);
    }
    icons.clear();
}
