#include "imgui_online_result.h"
#include "imgui_screens.h"
#include "../src/localization.h"
#include "../src/port_online_result.h"
#include <cstdio>

namespace {
using namespace imk;
constexpr ImU32 cyan = IM_COL32(116, 255, 255, 255);
constexpr ImU32 gold = IM_COL32(255, 225, 0, 255);
constexpr ImU32 shadow = IM_COL32(8, 6, 10, 235);
constexpr ImU32 ready = IM_COL32(75, 255, 159, 255);

// The BP archive is laid out on a 4:3 canvas. Keep the wide lettering and
// column edges but rasterize the glyphs in the current viewport's font atlas.
void lettering(ImDrawList *dl, const LayoutTransform &lt, const char *text,
               float left, float right, float y, float size, ImU32 color, float alpha)
{
    if (!font_main || alpha <= 0) return;
    text = port_tr(text);
    size *= 1.16f;
    const float px = lt.len_px(size);
    if (!valid_text_size(px)) return;
    const float width = font_main->CalcTextSizeA(px, FLT_MAX, 0, text).x;
    if (width <= 0) return;
    const float scale = lt.len_px(right - left) / width;
    const auto origin = lt.to_px(left, y - size * .5f);
    auto pass = [&](float x, float dy, ImU32 ink) {
        const int first = dl->VtxBuffer.Size;
        dl->AddText(font_main, px, origin, scale_alpha(ink, alpha), text);
        for (int i = first; i < dl->VtxBuffer.Size; ++i) {
            auto &p = dl->VtxBuffer[i].pos;
            p.x = origin.x + (p.x - origin.x) * scale + lt.len_px(x);
            p.y += lt.len_px(dy);
        }
    };
    // Expand the strokes without scaling the outline along with the letters.
    for (int x : {-4, 0, 4}) {
        pass(float(x), -3, shadow);
        pass(float(x), 4, shadow);
    }
    for (int x : {-2, 0, 2})
        for (int y : {-1, 1}) pass(float(x), float(y), color);
}

void command(ImDrawList *dl, const LayoutTransform &lt, float x, int key, const char *label)
{
    guide_icon(dl, lt, x, 990, key);
    draw_label(dl, lt, label, x + 32, AlignH::Left, 990, 26, 2, COL_WHITE, shadow, 1, 2, true);
}
}

void draw_zoids_tally(ImDrawList *dl, const imk::LayoutTransform &lt, const PortOnlineResult &view)
{
    using namespace imk;
    const float fade = std::min(1.f, view.tally_frame / 18.f);
    dl->AddRectFilled(dl->GetClipRectMin(), dl->GetClipRectMax(), IM_COL32(0,0,0,int(64*fade)));
    struct Row { const char *name; float left, y; };
    const Row rows[] = {{"TIME  X", 636, 208}, {"LIFE  X", 652, 272},
                            {view.squad ? "ALLIES AVG HP" : "PARTNER'S LIFE", 194, 470}, {"ENEMY CRASH", 268, 542},
                            {"E    X", 744, 614}};
    char value[24];
    for (int i = 0; i < 5; ++i) {
        const auto &row = rows[i];
        const float a = std::clamp((float(view.tally_frame) - 5*i)/16.f, 0.f, 1.f);
        lettering(dl, lt, row.name, row.left, 936, row.y, 53, i < 2 ? cyan : gold, a);
        std::snprintf(value, sizeof value, "%04u", view.shown[i]);
        draw_label(dl,lt,value,982,AlignH::Left,row.y,58,3,COL_WHITE,shadow,a,3,true,254);
    }
    lettering(dl,lt,"BONUS",624,936,398,53,gold,fade);
    lettering(dl,lt,"TOTAL",144,444,742,53,cyan,fade);
    std::snprintf(value, sizeof value, "%06u", view.shown[5]);
    draw_label(dl,lt,value,654,AlignH::Center,742,56,3,COL_WHITE,shadow,fade,3,true,320);
    lettering(dl,lt,"BP GET",948,1296,742,53,cyan,fade);
    if (view.can_skip) command(dl,lt,126,0,"SHOW TOTAL");
    if (view.show_rank) {
        lettering(dl,lt,"BATTLE RANK",344,974,868,53,cyan,1);
        constexpr const char *grades[] = {"", "D", "C", "B", "A", "S"};
        if (view.battle.rank <= 5)
            lettering(dl,lt,grades[view.battle.rank],1002,1092,856,82,COL_WHITE,1);
    }
}

void draw_zoids_choices(ImDrawList *dl, const imk::LayoutTransform &lt, const PortOnlineResult &view)
{
    using namespace imk;
    rect(dl,lt,-lt.edge_shift,959,1440+2*lt.edge_shift,62,IM_COL32(0,0,0,180));
    if (view.cleared_stage && view.battle.campaign_rank) {
        constexpr const char *grades[] = {"", "D", "C", "B", "A", "S"};
        lettering(dl,lt,"CAMPAIGN CLEAR",382,977,102,53,gold,1);
        if (view.battle.campaign_rank <= 5)
            lettering(dl,lt,grades[view.battle.campaign_rank],1010,1090,92,76,COL_WHITE,1);
        command(dl,lt,320,0,"CONTINUE");
        command(dl,lt,905,1,"EXIT");
        return;
    }
    if (view.cleared_stage) {
        if (view.local) draw_label(dl,lt,"WAITING FOR TEAM",720,AlignH::Center,990,28,3,ready,shadow,1);
        else command(dl,lt,126,0,"NEXT STAGE");
        return;
    }
    if (!view.choosing || view.local == ZOIDS_RESULT_CONTINUE || view.peer == ZOIDS_RESULT_CONTINUE) {
        draw_label(dl,lt,"CONTINUE",720,AlignH::Center,990,28,3,cyan,shadow,1);
        return;
    }
    command(dl,lt,126,0,"CONTINUE");
    if (view.local == ZOIDS_RESULT_RETRY)
        draw_label(dl,lt,"READY",724,AlignH::Left,990,26,2,ready,shadow,1);
    else
        command(dl,lt,692,3,"RETRY");
    if (view.squad) {
        const char *hint = "RETRY REQUIRES EVERYONE";
        draw_label(dl,lt,hint,1344,AlignH::Right,990,24,2,COL_WHITE,shadow,1,2,true,390);
        return;
    }
    const bool voted = view.peer == ZOIDS_RESULT_RETRY;
    draw_label(dl,lt,voted ? "PARTNER  READY" : "PARTNER  WAITING",1344,AlignH::Right,
               990,24,2,voted ? ready : COL_WHITE,shadow,1,2,true,390);
}
