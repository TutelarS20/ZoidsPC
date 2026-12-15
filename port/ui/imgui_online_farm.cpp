#include "imgui_online_farm.h"
#include "../src/net_zoids_fly_rule.h"

namespace {
constexpr float kCenterX = 720;
constexpr ImU32 kPanel = IM_COL32(5, 16, 24, 230);
constexpr ImU32 kBorder = IM_COL32(30, 161, 190, 235);
constexpr ImU32 kGold = IM_COL32(255, 190, 63, 255);

void panel(ImDrawList *dl, const imk::LayoutTransform &lt, float x, float y,
           float width, float height)
{
    imk::rect(dl, lt, x, y, width, height, kPanel);
    imk::border(dl, lt, x, y, width, height, 2, kBorder);
}

void label(ImDrawList *dl, const imk::LayoutTransform &lt, const char *text,
           float x, float y, float size, ImU32 color, imk::AlignH align = imk::AlignH::Left)
{
    draw_label(dl, lt, text, x, align, y, size, 2, color,
               IM_COL32(0, 0, 0, 220), 1, 2, true);
}

void flight_warning(ImDrawList *dl, const imk::LayoutTransform &lt, const PortOnlineFarmState &state)
{
    constexpr float kWarningY = 279, kWarningWidth = 750, kWarningHeight = 34;
    const char *message = zoids_fly_message(state.fly_status, state.player);
    if (!message) return;
    panel(dl, lt, kCenterX - kWarningWidth / 2, kWarningY, kWarningWidth, kWarningHeight);
    label(dl, lt, message, kCenterX, kWarningY + 24, 21, kGold, imk::AlignH::Center);
}
}

void draw_online_farm(ImDrawList *dl, const imk::LayoutTransform &lt,
                      const ImSnapshot<PortFarm> &snapshot, Uint32 now)
{
    const PortFarm &farm = snapshot.value;
    if (!imk::fresh(snapshot.tick, now) || farm.screen != 0 || !farm.online || farm.overlay)
        return;
    flight_warning(dl, lt, farm.online_state);
    if (farm.online_state.message[0]) {
        panel(dl, lt, kCenterX - 375, 230, 750, 36);
        label(dl, lt, farm.online_state.message, kCenterX, 255, 21, kGold, imk::AlignH::Center);
    }
}
