#ifdef __ANDROID__
#include "android_menu.h"
#endif
#include "imgui_entry_style.h"
#include "../include/port_host.h"
#include <cstdio>
#include <algorithm>

namespace {
using namespace imk;
using namespace entry_style;

void card(ImDrawList *dl, const LayoutTransform &lt, const PortEntryHud &entry,
          int side, float x, float y, Uint32 now)
{
    const auto &data = entry.team[side];
    const bool focus = entry.mode < 5 && entry.partner == side && entry.action != 2;
    const char *art = entry.has_partner && entry.mode < 5
        ? (side ? "entry.partner_preview" : "entry.player_preview") : "entry.pilot_preview";
    const float zx = x+501, top = y+90;
#ifdef __ANDROID__
    if (entry.mode < 5) {
        int vertical = side ? 4 : 8;
        android_touch_select(lt.to_px(x,y),lt.to_px(zx,y+411),TouchPage::Roster,side*2,
                             focus ? (entry.action ? 1 : 0) : entry.action==2 ? 1 : vertical);
        android_touch_select(lt.to_px(zx,y),lt.to_px(zx+501,y+411),TouchPage::Roster,side*2+1,
                             focus ? (entry.action ? 0 : 2) : entry.action==2 ? 1 : vertical);
    }
#endif
    const auto idle = vs3_colors() ? VS3_NAVY : bl_palette::green;
    const auto header = entry.mode >= 5 || (focus && !entry.action) ? head() : idle;
    pilot_card(dl,lt,x,y,side != 0,data.pilot[0] ? data.pilot : nullptr,data.stat,now,header);
    rect(dl,lt,x+144,y+88,357,289,panel());
    if (data.pilot[0])
        draw_menu_picture(dl,lt,art,x+145,top,356,285);

    rect(dl,lt,zx,y,501,50,entry.mode >= 5 || (focus && entry.action) ? head() : idle);
    rect(dl,lt,zx,y+50,501,38,panel());
    draw_box_text(dl,font_main,27,data.zoid[0] ? upper(data.zoid).c_str() : "NO ENTRY",lt,
                  zx+29,y+50,452,38,AlignH::Left,COL_WHITE);
    rect(dl,lt,zx,y+88,357,289,IM_COL32_BLACK);
    if (data.zoid[0]) {
        static constexpr const char *labels[] = {"HP","SP","DP"};
        stat_column(dl,lt,zx+357,y+88,labels,data.zoid_stat);
        if (void *texture = port_portrait_cache_texture(data.portrait_hash))
            draw_zoid_face(dl,texture,lt.to_px(zx,top),lt.to_px(zx+356,top+285));
        else
            draw_menu_picture(dl,lt,side ? "entry.partner_face" : "entry.player_face",zx,top,356,285);
    }
    menu_plate(dl,lt,zx,y+377,501,34,now,"ZOID");
    if (focus) {
        // Mark the whole active half, including its name and stats.
        border(dl,lt,entry.action ? zx : x,y,501,411,4,VS3_GOLD);
        cursor(dl,lt,entry.action ? zx : x+145,top,false,now,glow(now));
    }
}

void selection_list(ImDrawList *dl, const LayoutTransform &lt, const PortEntryHud &entry,
                    float x, Uint32 now)
{
    const bool swap = entry.has_partner && !entry.online && entry.action == 0;
    rect(dl,lt,x,217,393,42,head());
    draw_label(dl,lt,entry.action ? "ZOID LIST" : "PILOT LIST",x+18,AlignH::Left,238,26,2,COL_WHITE,header_shadow(),1,2,true);
    char index[24];
    std::snprintf(index,sizeof index,"%02d / %02d",entry.total ? entry.first+entry.selected+1 : 0,entry.total);
    draw_label(dl,lt,index,x+375,AlignH::Right,238,23,1,COL_WHITE,header_shadow(),1,2,true);
    rect(dl,lt,x,259,393,590,panel());
    for (int i = 0; i < entry.count; ++i) {
        const float y = 259+72*i;
#ifdef __ANDROID__
        android_touch_select(lt.to_px(x,y),lt.to_px(x+393,y+72),TouchPage::RosterList,
                             entry.first+i,i==entry.selected ? 0 : i>entry.selected ? 4 : 8);
#endif
        rect(dl,lt,x,y,393,72,row_border());
        rect(dl,lt,x+5,y,383,68,panel());
        const auto &row = entry.rows[i];
        const int owner = row.owner;
        const float text_right = entry.action ? (owner ? 237 : 287) : (swap ? 256 : 375);
        draw_box_text(dl,font_main,25,upper(row.name).c_str(),lt,
                      x+18,y,text_right-18,68,AlignH::Left,owner ? line : COL_WHITE);
        if (entry.action)
            draw_zoid_thumbnail(dl,lt,row,x+383,y+5,90,58);
        if (owner) {
            char seat[12];
            std::snprintf(seat,sizeof seat,"P%d",owner);
            draw_label(dl,lt,seat,x+283,AlignH::Right,y+34,22,1,VS3_GOLD,0,1);
        }
        if (swap)
            draw_label(dl,lt,i == entry.partner ? "CURRENT" : "SWAP",x+372,AlignH::Right,
                       y+34,19,1,line,0,1);
    }
    if (entry.selected >= 0 && entry.selected < entry.count)
        cursor(dl,lt,x+5,259+72*entry.selected,true,now,glow(now));
}
}

bool draw_entry_hud(ImDrawList *dl, const imk::LayoutTransform &lt)
{
    const auto *entry = port_frame_entry_hud();
    if (!entry) return false;
    const Uint32 now = (Uint32)SDL_GetTicks();
    menu_title(dl,lt,now,"ENTRY");
    for (int i = 0; i < 6; ++i) menu_guide(dl,lt,i,entry->guide[i]);
    const bool list = entry->mode >= 5;
    const bool team = entry->has_partner && !list;
    // Keep the roster and the list side by side even at 4:3.
    const float left = std::min(217-lt.edge_shift, 20+lt.edge_shift);
    const float right = std::max(816+lt.edge_shift, left+1022);
    const auto roster = tw::root("farm_entry",lt);
    card(dl,roster,*entry,team ? 0 : entry->partner,left,164,now);
    if (team) card(dl,roster,*entry,1,left,596,now);
    tw::root(nullptr,lt);
    if (list) {
        selection_list(dl,lt,*entry,right,now);
    } else {
        const float x = team ? right : 814+lt.edge_shift, y = 882;
        const bool exit = entry->action == 2;
#ifdef __ANDROID__
        mobile_ui::Canvas ui(dl);
        float a=ui.w-184;
        ui.bar(a,327,164,52,exit);
        ui.label("EXIT",a,353,164,18,ui.white,true);
        android_touch_area(ui.p(a,327),ui.p(a+164,379),0x200);
        return true;
#endif
        rect(dl,lt,x,y,396,54,exit ? COL_WHITE : (vs3_colors() ? VS3_NAVY : bl_palette::green));
        border(dl,lt,x,y,396,54,2,line);
        draw_label(dl,lt,"EXIT",x+358,AlignH::Right,y+27,33,3,exit ? ink_dark : COL_WHITE,0,1);
    }
    return true;
}
