#include "imgui_screens.h"
#include "imgui_menu_style.h"
#include <cstdio>

using namespace imk;

int saveload_slot_at(const PortSaveLoad *s, float y) {
    if (s && !s->mission_slots) for (int i=0; i<s->n && i<4; ++i) {
        if (y >= s->s[i].y+16 && y < s->s[i].y+164) return i;
    }
    return -1;
}

void draw_saveload(ImDrawList *dl, const LayoutTransform &lt, const ImSnapshot<PortSaveLoad> &snapshot, Uint32 now) {
    const auto &s = snapshot.value;
    if (!fresh(snapshot.tick, now) || !s.on) return;
    tw::Elements e(dl);
    if (s.bar_ok) {
        float x = s.bar_x, y = s.bar_y - 14;
        e.begin("saveload.bar");
        e.begin("saveload.label_slot");
        as_bar(dl, lt, x, y, 1292, 28, s.slot_letter == 1 ? "SLOT B" : "SLOT A",
               AsState::Selected, AlignH::Left, 22, 1.0f);
    }
    if (s.mission_slots) return;
    for (int i = 0; i < s.n && i < 4; ++i) {
        const auto &slot = s.s[i];
        float x = slot.x+4, y = slot.y+25;
#ifdef __ANDROID__
        for (int j=0; j<s.n && j<4; ++j) if (s.s[j].selected)
            android_touch_row(lt.to_px(x,y),lt.to_px(x+1238,y+150),i-j);
#endif
        const ImU32 edge = slot.selected ? AS_CYAN_HI : AS_CYAN_DK;
        const float pulse = (cosine_pulse(SDL_GetTicks(), 1100u) + 1.0f) * 0.5f;
        const float edge_alpha = slot.selected ? 0.72f + 0.28f * pulse : 0.68f;
        auto panel = [&](float dx, float dy, float w, float h, float t, int alpha) {
            rect(dl,lt,x+dx+t,y+dy+t,w-2*t,h-2*t,scale_alpha(PORT_IS_VS3 ? menu_style::glass : AS_PANEL, alpha / 255.0f));
            border(dl,lt,x+dx,y+dy,w,h,t,scale_alpha(edge, edge_alpha));
        };
        e.begin("saveload.panel_main"); panel(0,0,1238,150,4,204);
        e.begin_child("saveload.slot_tab",{},"saveload.panel_main",i);
        const ImU32 tab = slot.selected ? AS_CYAN : AS_BAR;
        draw_slanted_box(dl, lt, x+247,y-22,30,22,22,tab,0,0);
        char num[24];
        std::snprintf(num, sizeof num, "DATA %02d", slot.no);
        e.begin_child("saveload.label_data",{},"saveload.panel_main",i);
        as_bar(dl, lt, x+20, y-22, 238, 22, num,
               slot.selected ? AsState::Selected : AsState::Normal,
               AlignH::Left, 18, slot.selected ? 1.0f : 0.9f);
        e.begin_child("saveload.panel_data",{},"saveload.panel_main",i);
        panel(6,16,850,116,3,235);
        e.begin_child("saveload.panel_pilot",{},"saveload.panel_main",i);
        panel(866,16,356,116,3,235);
        if (!slot.has_data) continue;
        static constexpr struct { const char *text; float x,y,size; } labels[] = {
            {"BATTLE DATA",316,13,30}, {"PLAY TIME",26,48,30}, {"ZOIDS",598,48,30},
            {"BP.",526,88,30}, {"PILOT",966,13,30}, {"BATTLE",26,88,30},
            {"FARM",323,88,30}, {":",397,48,30}, {":",491,48,30}
        };
        static constexpr const char *ids[]={"saveload.label_battle_data","saveload.label_play_time",
            "saveload.label_zoids","saveload.label_bp","saveload.label_pilot","saveload.label_battle",
            "saveload.label_farm","saveload.separator_hour","saveload.separator_minute"};
        for (const auto &l : labels) {
            const auto n=&l-labels;
            if (s.battle_badges && (n==5 || n==6)) continue;
            e.begin_child(ids[n],{},n==4?"saveload.panel_pilot":"saveload.panel_data",i);
            draw_label(dl, lt, l.text, x+l.x, n>=7?AlignH::Center:AlignH::Left,
                        y+l.y+l.size/2,e.font(l.size),3,
                        slot.selected ? AS_TEXT : IM_COL32(142,166,174,255),AS_BORDER,1,2,true);
        }
    }
}
