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
constexpr auto accent = IM_COL32(17, 220, 247, 255);
constexpr auto ink = IM_COL32(239, 251, 255, 255);

void panel(ImDrawList *dl, const LayoutTransform &lt, const PortSquadMember *team, int count, int player)
{
    float x = 36 - lt.edge_shift, y = 194.f;
    float w = 305.f;
    auto label = [&](const char *text, float offset, float dy, float size, ImU32 color, float width) {
        draw_label(dl, lt, text, x + offset, AlignH::Left, y + dy, size, 1, color, 0, 1, 0, false, width);
    };
    for (int i = 0; i < count; ++i) {
        if (player == i) continue;
        const auto &m = team[i];
        const float height = 62;
        const auto color = m.max_hp && m.hp * 4 <= m.max_hp ? IM_COL32(255, 120, 60, 255) : accent;
        rect(dl, lt, x, y, w, height, IM_COL32(1, 13, 22, 191));
        rect(dl, lt, x, y, 3, height, color);
        char line[64];
        std::snprintf(line, sizeof line, "P%d  %s", i + 1, m.name);
        label(line, 13, 18, 20, ink, w - 117);
        if (m.ping < 0)
            std::snprintf(line, sizeof line, "-- ms");
        else
            std::snprintf(line, sizeof line, "%d ms", m.ping);
        label(line, w - 92, 18, 17, accent, 86);
        {
            const float ratio = std::clamp(float(m.hp) / std::max(m.max_hp, 1), 0.f, 1.f);
            rect(dl, lt, x + 13, y + 42, w - 132, 7, IM_COL32(50, 76, 88, 220));
            rect(dl, lt, x + 13, y + 42, (w - 132) * ratio, 7, color);
            std::snprintf(line, sizeof line, "%d/%d", std::max(0, m.hp), m.max_hp);
            label(line, w - 110, 45, 16, ink, 104);
        }
        y += height + 5;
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
