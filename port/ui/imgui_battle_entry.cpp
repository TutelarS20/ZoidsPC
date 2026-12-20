#ifdef __ANDROID__
#include "android_menu.h"
#endif
#include "imgui_entry_style.h"
#include <cmath>
#include <cstdio>
#include <cstring>

using namespace imk;
namespace entry_style {

float glow(Uint32 now) {
    return 0.5f + 0.5f * std::sin(float(now % 1200u) / 1200.f * 6.2831853f);
}

// Four stops per scrolling period. Split segments at the ends of the five-dp
// opacity slices so the gradient moves smoothly underneath the stationary fade.
void dashes(ImDrawList *dl, const LayoutTransform &lt, float x, float y, bool row, Uint32 elapsed) {
    const float period = row ? 20 : 19, length = row ? 383 : 289, thickness = row ? 8 : 9;
    const float stops[] = {2,period-9,period-7,period};
    const float alpha[] = {0,1,1,0};
    for (float base = period*((elapsed%600)/600.f-1); base < length; base += period) {
        for (int j = 0; j < 3; ++j) {
            float start = base+stops[j], end = base+stops[j+1];
            for (float a = std::max(0.f,start); a < std::min(length,end);) {
                float b = std::min(length,end), fade = 1;
                for (int k = 0; k < 4; ++k) {
                    float edge = 5.f*(k+1);
                    if (a < edge) { b = std::min(b,edge); fade = std::min(fade,.2f*(k+1)); }
                    if (a < length-edge) b = std::min(b,length-edge);
                    else fade = std::min(fade,.2f*(k+1));
                }
                auto color = [&](float pos) {
                    return scale_alpha(AS_CYAN,
                        fade*(alpha[j]+(alpha[j+1]-alpha[j])*(pos-start)/(end-start)));
                };
                ImU32 c = color(a), d = color(b);
                if (row)
                    dl->AddRectFilledMultiColor(lt.to_px(x+a,y),lt.to_px(x+b,y+thickness),c,d,d,c);
                else
                    dl->AddRectFilledMultiColor(lt.to_px(x,y+a),lt.to_px(x+thickness,y+b),c,c,d,d);
                a = b;
            }
        }
    }
}

void cursor(ImDrawList *dl, const LayoutTransform &lt, float x, float y, bool row, Uint32 elapsed, float pulse) {
    float w = row ? 383 : 356, h = row ? 68 : 285;
    int g = int(190 + 65*pulse);
    border(dl,lt,x,y,w,h,3,vs3_colors() ? IM_COL32(g,g,g,255) : bl_palette::gold);
    float l = x+3, r = x+w-3, t = y+3, b = y+h-3;
    float dx = row ? 10 : 12, dy = row ? 6 : 12;
    ImU32 clear = IM_COL32(255,255,255,0);
    ImU32 side = IM_COL32(255,255,255,int((row ? 230 : 90)*(1-.7f*pulse)));
    ImU32 cap = IM_COL32(255,255,255,int(90*(1-.7f*pulse)));
    dl->AddRectFilledMultiColor(lt.to_px(l,t),lt.to_px(l+dx,b),side,clear,clear,side);
    dl->AddRectFilledMultiColor(lt.to_px(r-dx,t),lt.to_px(r,b),clear,side,side,clear);
    dl->AddRectFilledMultiColor(lt.to_px(l,t),lt.to_px(r,t+dy),cap,cap,clear,clear);
    dl->AddRectFilledMultiColor(lt.to_px(l,b-dy),lt.to_px(r,b),clear,clear,cap,cap);
    if (row) {
        dashes(dl,lt,x,y-9,true,elapsed);
        dashes(dl,lt,x,y+69,true,elapsed);
    } else {
        dashes(dl,lt,x-12,y-2,false,elapsed);
        dashes(dl,lt,x+359,y-2,false,elapsed);
    }
}

void stat_column(ImDrawList *dl, const imk::LayoutTransform &lt, float x, float top,
                 const char *const labels[3], const int values[3])
{
    tw::Elements e(dl);
    e.begin("battle_entry.stats_panel");
    rect(dl,lt,x,top,144,289,panel());
    const auto plate = vs3_colors() ? VS3_GOLD : bl_palette::orange;
    for (int k = 0; k < 3; ++k) {
        float sy = top+2+99*k;
        e.begin("battle_entry.stat_plate");
        rect(dl,lt,x+1,sy,138,48,plate);
        int first = dl->VtxBuffer.Size;
        e.begin("battle_entry.stat_label");
        draw_label(dl,lt,labels[k],x+70,AlignH::Center,sy+24,e.font(42),0,IM_COL32_BLACK,0,1);
        float cx = lt.to_px(x+70,0).x;
        for (int v = first; v < dl->VtxBuffer.Size; ++v) {
            float &vx = dl->VtxBuffer[v].pos.x;
            vx = cx+(vx-cx)*.58f;
        }
        e.begin("battle_entry.stat_box"); border(dl,lt,x+1,sy+55,138,30,2,plate);
        e.begin("battle_entry.stat_value");
        char num[16];
        std::snprintf(num,sizeof num,"%04d",values[k]);
        draw_box_text(dl,font_stats ? font_stats : font_main,e.font(23),num,lt,
                      x+1,sy+55,138,30,AlignH::Center,COL_WHITE);
    }
}

void pilot_card(ImDrawList *dl, const imk::LayoutTransform &lt, float x, float y, bool partner,
                const char *name, const int *stats, Uint32 now, ImU32 header, bool online, bool ready)
{
    tw::Elements e(dl);
    e.begin("battle_entry.player_plate");
#ifdef __ANDROID__
    mobile_ui::Canvas ui(dl);
    dl->AddRect(lt.to_px(x-8,y-6),lt.to_px(x+509,y+417),ui.line,lt.len_px(24));
    dl->AddRectFilled(lt.to_px(x,y),lt.to_px(x+501,y+50),ui.tile,lt.len_px(12));
    dl->AddCircleFilled(lt.to_px(x+18,y+25),lt.len_px(7),partner ? ui.accent : ui.gold);
#else
    rect(dl,lt,x,y,501,50,header);
#endif
    e.begin("battle_entry.player_label");
    draw_label(dl,lt,partner ? "PARTNER" : "PLAYER",x+35,AlignH::Left,y+25,e.font(33),2,COL_WHITE,header_shadow(),1,2,true);
    if (online)
        draw_label(dl,lt,ready ? "READY" : "EDITING",x+478,AlignH::Right,y+25,e.font(24),2,
                   ready ? IM_COL32(90,255,145,255) : COL_WHITE,0,1);
    e.begin("battle_entry.name_plate");
    rect(dl,lt,x,y+50,501,38,panel());
    e.begin("battle_entry.name");
    draw_box_text(dl,font_main,e.font(27),name ? upper(name).c_str() : "NO ENTRY",lt,
                  x+29,y+50,452,38,AlignH::Left,name ? COL_WHITE : IM_COL32(138,138,138,255));
    e.end();
    if (name) {
        static constexpr const char *labels[] = {"COMBAT","ARMS","TURNING"};
        stat_column(dl,lt,x,y+88,labels,stats);
    }
    e.begin("battle_entry.pilot_plate");
    menu_plate(dl,lt,x,y+377,501,34,now,"PILOT");
}

std::string upper(const char *name) {
    std::string s(name);
    for (char &c : s) if (c >= 'a' && c <= 'z') c -= 'a'-'A';
    return s;
}

}

void draw_battle_entry(ImDrawList *dl, const LayoutTransform &lt, const ImSnapshot<PortBattleEntry> &snap, Uint32 now) {
    using namespace entry_style;
    static bool visible;
    static Uint32 selected_at;
    static int last_mode, last_sel;
    if (!fresh(snap.tick,now)) { visible = false; return; }
    const auto &b = snap.value;
    bool list = b.mode == 5 || b.mode == 6;
    int sel = list ? b.list_sel : b.cursor;
    if (!visible || last_mode != b.mode || last_sel != sel) selected_at = now;
    visible = true;
    last_mode = b.mode;
    last_sel = sel;
    Uint32 elapsed = now-selected_at;
    float t = 1-std::abs(float(elapsed%1000)/500-1);
    float pulse = t < .5f ? 4*t*t*t : 1-4*(1-t)*(1-t)*(1-t);
    const float unfold = std::clamp((float(now-snap.first_tick)-130)/130,0.f,1.f);
    if (unfold > 0) {
        const int start = dl->VtxBuffer.Size;
        menu_title(dl,lt,now,"BATTLE ENTRY");
        const float center = lt.to_px(0,108).y;
        for (int i = start; i < dl->VtxBuffer.Size; ++i) {
            auto &y = dl->VtxBuffer[i].pos.y;
            y = center + (y-center)*unfold;
        }
    }
    if (b.online) {
        if (!b.ready[0]) menu_guide(dl,lt,3,0);
        menu_guide(dl,lt,4,1);
    } else {
        for (int i = 0; i < 6; ++i) menu_guide(dl,lt,i,b.guide[i]);
    }

    float x = 217-lt.edge_shift;
    tw::Elements e(dl);
    const int cards = b.online && !b.has_partner ? 1 : 2;
    for (int i = 0; i < cards; ++i) {
        float y = 164+432*i;
#ifdef __ANDROID__
        if (!list) android_touch_select(lt.to_px(x,y),lt.to_px(x+501,y+411),TouchPage::Entry,
                i,sel==i ? 0 : sel==2 ? 1 : i ? 4 : 8);
#endif
        bool none = i && !b.has_partner;
        e.end();
        pilot_card(dl,lt,x,y,i != 0,none ? nullptr : b.name[i],b.stat[i],now,head(bl_palette::jade),b.online,b.ready[i]);
        e.begin("battle_entry.player_cursor");
        if (b.mode == 2 && sel == i) cursor(dl,lt,x+145,y+90,false,elapsed,pulse);
    }
    if (b.routes) {
        char value[32] = "<  AUTO  >";
        if (b.route) std::snprintf(value,sizeof value,"<  %d / %d  >",b.route,b.routes);
        rect(dl,lt,x,600,501,50,panel());
        draw_label(dl,lt,"ROUTE",x+25,AlignH::Left,625,e.font(28),2,COL_WHITE,0,1);
        draw_label(dl,lt,value,x+476,AlignH::Right,625,e.font(28),2,COL_WHITE,0,1);
    } else if (b.online && b.ready[0]) {
        draw_label(dl,lt,"WAITING FOR TEAM",x+250,AlignH::Center,625,e.font(28),2,COL_WHITE,header_shadow(),1);
    }
    if (!list) {
        x = 814+lt.edge_shift;
#ifdef __ANDROID__
        mobile_ui::Canvas ui(dl);
        float ax=ui.w-204;
        ui.bar(ax,324,184,56,sel==2);
        ui.label(b.online ? (b.ready[0] ? "UNREADY" : "READY") : "CONTINUAR",
                 ax,352,184,18,ui.white,true);
        android_touch_select(ui.p(ax,324),ui.p(ax+184,380),TouchPage::Entry,2,sel==2 ? 0 : 2);
        return;
#endif
        float a = b.mode == 2 && sel == 2 ? pulse : 0;
        e.begin("battle_entry.exit");
        rect(dl,lt,x,882,396,54,IM_COL32(190,190,190,230));
        rect(dl,lt,x+2,884,392,50,a > 0 ? IM_COL32(int(60+175*a),int(60+175*a),int(60+175*a),255) : (vs3_colors() ? VS3_NAVY : bl_palette::green));
        e.begin("battle_entry.exit_label"); draw_label(dl,lt,b.online ? (b.ready[0] ? "UNREADY" : "READY") : "EXIT",x+358,AlignH::Right,909,e.font(33),3,a > 0.5f ? ink_dark : COL_WHITE,0,1);
        return;
    }
    x = 816+lt.edge_shift;
    e.begin("battle_entry.list_header");
    rect(dl,lt,x,217,393,37,head());
    e.begin("battle_entry.list_label"); draw_label(dl,lt,"LIST",x+30,AlignH::Left,235.5f,e.font(27),3,COL_WHITE,header_shadow(),1,2,true);
    for (int i = 0; i < 2; ++i) {
        float cx = x+165.5f+40*i, dy = i ? -8.5f : 8.5f;
        float half = i ? -18.f : 18.f; // clockwise for either direction
        e.begin("battle_entry.list_arrow");
        dl->AddTriangleFilled(lt.to_px(cx-half,234.5f-dy),lt.to_px(cx+half,234.5f-dy),lt.to_px(cx,234.5f+dy),IM_COL32(235,235,235,255));
    }
    int n = std::clamp(b.list_count,0,8);
    for (int i = 0; i < n; ++i) {
        float y = 254+72*i;
#ifdef __ANDROID__
        android_touch_select(lt.to_px(x,y),lt.to_px(x+393,y+72),TouchPage::Pilots,
                             b.mode*10+i,i==sel ? 0 : i>sel ? 4 : 8);
#endif
#ifdef __ANDROID__
        mobile_ui::Canvas ui(dl);
        dl->AddRectFilled(lt.to_px(x,y+2),lt.to_px(x+246,y+68),i==sel ? ui.tile : ui.panel,lt.len_px(10));
        dl->AddRect(lt.to_px(x,y+2),lt.to_px(x+393,y+68),i==sel ? ui.accent : ui.line,lt.len_px(10));
#else
        e.begin("battle_entry.row_border");
        rect(dl,lt,x,y,5,72,row_border());
        rect(dl,lt,x+388,y,5,72,row_border());
        rect(dl,lt,x+5,y+68,383,4,row_border());
        e.begin("battle_entry.row_plate"); rect(dl,lt,x+5,y,240,68,row_border());
        rect(dl,lt,x+7,y+2,238,64,panel());
#endif
        e.begin("battle_entry.row_name");
        dl->PushClipRect(lt.to_px(x+7,y+2),lt.to_px(x+245,y+66),true);
        draw_label(dl,lt,upper(b.list[i]).c_str(),x+19,AlignH::Left,y+34,e.font(25),2,
                   b.online && i == b.taken_row ? IM_COL32(140,140,140,255) : COL_WHITE,0,1);
        dl->PopClipRect();
    }
    e.begin("battle_entry.list_base"); rect(dl,lt,x,254+72*n,393,72*(8-n)+14,panel());
    e.begin("battle_entry.row_cursor");
    if (sel >= 0 && sel < n) cursor(dl,lt,x+5,254+72*sel,true,elapsed,pulse);
}
