#pragma once
#include "net_zoids_wire.h"
#include "net_zoids_party.h"

/* Odd generations are paused. Only the host advances the generation.
 * A repeated request for an old generation cannot reopen the menu. */
enum { PAUSE_TOGGLE = 1, PAUSE_RETRY = 2 };
typedef struct {
    uint32_t generation;
    uint32_t tick; /* host freeze step, zero when running or before first step */
    unsigned applied; /* local replica has presented both blocks */
    unsigned votes, request, previous;
    int selection;
} ZoidsPause;

static inline int zoids_pause_active(const ZoidsPause *p) { return p->generation & 1; }

static inline void zoids_pause_action(ZoidsPause *p, unsigned player, unsigned action)
{
    if (action == PAUSE_TOGGLE) {
        ++p->generation;
        p->tick = p->applied = 0;
        p->selection = p->votes = p->request = 0;
    } else if (action == PAUSE_RETRY && zoids_pause_active(p)) {
        p->votes |= 1u << player;
    }
}

static inline int zoids_pause_receive(ZoidsPause *p, unsigned sender, unsigned players, const uint8_t *data)
{
    if (players > ZOIDS_PARTY_CAPACITY || sender >= players) return 0;
    uint32_t generation = zoids_get32(data);
    unsigned value = data[4];
    uint32_t tick = zoids_get32(data + 5);
    if (!(generation & 1) && tick) return 0;
    if (sender == ZOIDS_HOST) {
        if (generation < p->generation || value > zoids_party_mask(players) || (!(generation & 1) && value)) return 0;
        if (generation == p->generation && p->tick != tick) return 0;
        if (generation != p->generation) {
            p->tick = tick;
            p->applied = 0;
            p->generation = generation;
            p->selection = p->votes = p->request = 0;
        }
        p->votes |= value;
    } else {
        if (generation != p->generation || (tick && tick != p->tick) || value > PAUSE_RETRY ||
            (value == PAUSE_RETRY && !zoids_pause_active(p))) return 0;
        zoids_pause_action(p, sender, value);
    }
    return 1;
}

void zoids_pause_poll(ZoidsPause *p, unsigned player, unsigned players);
