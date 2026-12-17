#include "imgui_squad.h"
#include <algorithm>
#include <cstdio>
#include <mutex>

namespace
{
using namespace imk;
std::mutex guard;
PortSquadMember roster[4];
int local = -1, players = 0;
// A compact name strip and a recessed HP gauge, stacked from the native
// partner position. The left edge stays fixed on wider displays.
void panel(ImDrawList *dl, const LayoutTransform &lt, const PortSquadMember *team, int count, int player)
{
    const float x = 62.f - lt.edge_shift;
    constexpr float width = 294.f;
    float y = 837.f;
    for (int i = 0; i < count; ++i) {
        if (player == i) continue;
        const auto &m = team[i];
        const float ratio = std::clamp(float(m.hp) / std::max(m.max_hp, 1), 0.f, 1.f);
        const auto frame = IM_COL32(5, 12, 12, 244);
        const auto green = IM_COL32(0, 143, 104, 255);
        const auto hp = ratio <= .25f ? IM_COL32(226, 91, 47, 255) : green;
        auto plate = [&](float top, float height, float inset, ImU32 color) {
            const float left = x + inset, right = x + width - inset;
            const float bevel = height * .23f;
            const ImVec2 points[] = {
                lt.to_px(left + bevel, top), lt.to_px(right - bevel, top),
                lt.to_px(right, top + height * .5f), lt.to_px(right - bevel, top + height),
                lt.to_px(left + bevel, top + height), lt.to_px(left, top + height * .5f)
            };
            dl->AddConvexPolyFilled(points, 6, color);
        };
        plate(y, 32, 0, IM_COL32(14, 15, 16, 208));
        char ping[24];
        if (m.ping < 0) std::snprintf(ping, sizeof ping, "-- ms");
        else std::snprintf(ping, sizeof ping, "%d ms", m.ping);
        draw_label(dl, lt, m.name, x + 16, AlignH::Left, y + 16, 22, 1,
                   IM_COL32(230, 236, 235, 255), 0, 1, 0, false, width - 126);
        draw_label(dl, lt, ping, x + width - 15, AlignH::Right, y + 16, 19, 0,
                   IM_COL32(165, 220, 206, 255), 0, 1, 0, false, 90);
        plate(y + 31, 24, 0, frame);
        plate(y + 33, 20, 2, green);
        rect(dl, lt, x + 10, y + 33, width - 20, 20, frame);
        rect(dl, lt, x + 13, y + 36, width - 26, 14, IM_COL32(34, 47, 46, 255));
        if (ratio > 0) {
            const float fill = (width - 26) * ratio;
            rect(dl, lt, x + 13, y + 36, fill, 14, hp);
            rect(dl, lt, x + 13, y + 36, fill, 3, IM_COL32(255, 255, 255, 45));
            rect(dl, lt, x + 13, y + 47, fill, 3, IM_COL32(0, 0, 0, 65));
        }
        y -= 64;
    }
}
} // namespace

extern "C" void port_squad_hud_publish(const PortSquadMember *members, int count, int seat)
{
    std::lock_guard<std::mutex> lock(guard);
    local = seat;
    players = count;
    if (members) std::copy_n(members, count, roster);
}

void draw_squad_hud(ImDrawList *dl, const imk::LayoutTransform &lt)
{
    PortSquadMember copy[4];
    int seat, count;
    {
        std::lock_guard<std::mutex> lock(guard);
        if (local < 0) return;
        seat = local;
        count = players;
        std::copy_n(roster, count, copy);
    }
    panel(dl, lt, copy, count, seat);
}
