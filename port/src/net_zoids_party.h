#pragma once
#include "net_zoids.h"

/* A host owns a link to each guest. A guest only owns the link to the host.
 * The lobby assigns identities at session creation, never from packet data. */
typedef struct {
    unsigned players, links, remote_mask;
    unsigned remote[ZOIDS_PARTY_CAPACITY - 1];
} ZoidsParty;

static inline int zoids_party_init(ZoidsParty *party, unsigned local, unsigned players)
{
    if (players < 2 || players > ZOIDS_PARTY_CAPACITY || local >= players) return 0;
    ZoidsParty p = {0};
    p.players = players;
    for (unsigned id = 0; id < players; ++id) {
        if (id == local || (local != ZOIDS_HOST && id != ZOIDS_HOST)) continue;
        p.remote[p.links++] = id;
        p.remote_mask |= 1u << id;
    }
    *party = p;
    return 1;
}

static inline unsigned zoids_party_mask(unsigned count)
{
    return (1u << count) - 1u;
}

/* Return true once, when the final outstanding player acknowledges. */
static inline int zoids_party_ack(const ZoidsParty *party, unsigned *mask, unsigned id)
{
    if (id >= party->players || !(party->remote_mask & (1u << id)) ||
        (*mask & (1u << id))) return 0;
    *mask |= 1u << id;
    return *mask == party->remote_mask;
}

/* Identity and arena slot have separate lifetimes. A CPU occupies a slot
 * without consuming an identity, including when its wire controller is 2. */
typedef struct {
    int player[ZOIDS_NET_MAX_SLOTS], slot[ZOIDS_PARTY_CAPACITY];
} ZoidsOwnership;

static inline void zoids_ownership_reset(ZoidsOwnership *map)
{
    for (unsigned i = 0; i < ZOIDS_NET_MAX_SLOTS; ++i) map->player[i] = -1;
    for (unsigned i = 0; i < ZOIDS_PARTY_CAPACITY; ++i) map->slot[i] = -1;
}

static inline int zoids_ownership_bind(ZoidsOwnership *map, unsigned player, unsigned slot)
{
    if (player >= ZOIDS_PARTY_CAPACITY || slot >= ZOIDS_NET_MAX_SLOTS ||
        map->player[slot] >= 0 || map->slot[player] >= 0) return 0;
    map->player[slot] = (int)player;
    map->slot[player] = (int)slot;
    return 1;
}
