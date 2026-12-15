#ifndef PORT_NET_ZOIDS_READY_H
#define PORT_NET_ZOIDS_READY_H

#include "net_zoids_party.h"

/* Per config revision. Odd sequences are READY, even are EDITING (initial 0).
 * Host echoes the Join sequence to propose a lock; Join freezes that pair and
 * echoes the Host sequence. Only that exact acknowledgement permits Prepare. */
typedef struct {
    uint32_t sequence[ZOIDS_PARTY_CAPACITY];
    uint32_t locked_host;
    int offer;
    unsigned acknowledged;
} ZoidsReady;

static inline int zoids_ready_get(const ZoidsReady *r, unsigned player)
{
    return r->sequence[player] & 1;
}

static inline uint32_t zoids_ready_echo(const ZoidsReady *r, unsigned player, unsigned peer)
{
    if (player) return r->locked_host;
    return r->offer && zoids_ready_get(r, 0) && zoids_ready_get(r, peer) ? r->sequence[peer] : 0;
}

static inline int zoids_ready_receive(ZoidsReady *r, unsigned player, unsigned sender, uint32_t seq, uint32_t echo)
{
    if (player >= ZOIDS_PARTY_CAPACITY || sender >= ZOIDS_PARTY_CAPACITY ||
        (player == ZOIDS_HOST) == (sender == ZOIDS_HOST)) return 0;
    uint32_t *remote = &r->sequence[sender];
    if (seq < *remote || (echo && (!(seq & 1) || !(echo & 1)))) return 0;
    if (seq > *remote) {
        r->locked_host = 0;
        r->acknowledged &= ~(1u << sender);
        *remote = seq;
    }
    if (echo && echo == r->sequence[player]) {
        if (player) r->locked_host = seq;
        else if (r->offer) r->acknowledged |= 1u << sender;
    }
    return 1;
}

static inline int zoids_ready_confirmed(const ZoidsReady *r, const ZoidsParty *party)
{
    return r->offer && party->remote_mask && r->acknowledged == party->remote_mask;
}

#endif
