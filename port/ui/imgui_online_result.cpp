#include "imgui_online_result.h"
#include "imgui_screens.h"
#include "../src/port_online_result.h"

void draw_online_result(ImDrawList *dl, const imk::LayoutTransform &lt, const PortOnlineResult &view)
{
    if (view.camera_fade > 0.f)
        dl->AddRectFilled(dl->GetClipRectMin(), dl->GetClipRectMax(),
                          IM_COL32(0, 0, 0, int(255 * view.camera_fade)));
    if (!view.panel_frame) return;
    if (view.tally_frame) {
        draw_zoids_tally(dl, lt, view);
    } else {
        ImSnapshot<PortResult> banner;
        banner.tick = SDL_GetTicks();
        banner.first_tick = banner.tick - (view.panel_frame - 1) * 1000u / ZOIDS_RESULT_TICKS_PER_SECOND;
        banner.value.phase = view.battle.outcome == ZOIDS_RESULT_VICTORY &&
                             view.panel_frame + 14 >= ZOIDS_RESULT_BANNER_FRAMES ? 3 : 1;
        banner.value.pick = view.battle.outcome == ZOIDS_RESULT_VICTORY ? 0 :
                            view.battle.outcome == ZOIDS_RESULT_DEFEAT ? 1 : 2;
        draw_result(dl, tw::root("result", lt), banner, banner.tick);
    }
    if (view.battle.outcome == ZOIDS_RESULT_VICTORY && !view.show_rank) return;
    const int first = dl->VtxBuffer.Size;
    draw_zoids_choices(dl, lt, view);
    const float fade = std::clamp((float(view.panel_frame) - 8.f) / 12.f, 0.f, 1.f);
    for (int i = first; i < dl->VtxBuffer.Size; ++i)
        dl->VtxBuffer[i].col = imk::scale_alpha(dl->VtxBuffer[i].col, fade);
}
