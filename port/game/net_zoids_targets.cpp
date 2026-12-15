extern "C" {
#include "../../src/zoid/zoid_internal.h"
#include "../src/net_zoids.h"

// Called on the native distance-sorted list. Only adjust search priority:
// VS III still checks scripted targets, terrain, radar and lock eligibility.
void zoids_prioritize_targets(unsigned cpu, int *nearest, int count)
{
    if (zoids_lobby_player() != ZOIDS_HOST || zoids_roster_controller_for_slot(cpu) != ZOIDS_CPU)
        return;

    const auto *units = (const ZoidState *)Zoid;
    const auto &self = units[cpu];
    unsigned pressure[ZOIDS_NET_MAX_SLOTS] = {};
    // Host AI runs sequentially. Earlier decisions are already visible to the
    // next CPU. Exclude self so a balanced assignment doesn't force a switch.
    for (unsigned i = 0; i < ZOIDS_NET_MAX_SLOTS; ++i) {
        const auto &other = units[i];
        if (i != cpu && other.ai_active && other.slot == self.slot && other.health > 0 &&
            other.target_pending && other.target_slot < ZOIDS_NET_MAX_SLOTS)
            ++pressure[other.target_slot];
    }

    // Keep the original order for ties and for candidates outside lock range.
    // Do not redirect scripted battles with non-player opponents.
    for (int i = 0; i < count; ++i) {
        const int slot = nearest[i];
        if (zoids_roster_identity_for_slot(slot) < 0) return;
        if (units[slot].health <= 0 || units[slot].stel_state == ZOID_STEL_ON ||
            self.distances[slot] > self.search_range)
            pressure[slot] = ZOIDS_NET_MAX_SLOTS;
    }
    for (int i = 1; i < count; ++i) {
        const int slot = nearest[i];
        int j = i;
        while (j && pressure[nearest[j - 1]] > pressure[slot]) {
            nearest[j] = nearest[j - 1];
            --j;
        }
        nearest[j] = slot;
    }
}
}
