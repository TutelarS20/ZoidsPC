#ifndef PORT_NET_ZOIDS_ROSTER_ACK_H
#define PORT_NET_ZOIDS_ROSTER_ACK_H

#include "net_zoids_wire.h"
#include "net_zoids_party.h"

typedef struct {
    uint32_t local, remote[ZOIDS_PARTY_CAPACITY];
} ZoidsRosterAck;

static inline int zoids_roster_all_loaded(const ZoidsRosterAck *ack, const ZoidsParty *party)
{
    for (unsigned i = 0; i < party->links; ++i)
        if (!ack->remote[party->remote[i]]) return 0;
    return ack->local != 0;
}

static inline int zoids_roster_ack_matches(const ZoidsRosterAck *ack, const ZoidsParty *party)
{
    for (unsigned i = 0; i < party->links; ++i)
        if (ack->remote[party->remote[i]] != ack->local) return 0;
    return ack->local != 0;
}

static inline void zoids_roster_ack_send(int kind, const ZoidsNetPrepare *attempt,
                                       uint32_t identity)
{
    uint8_t wire[ZOIDS_WIRE_LOADED];
    zoids_put32(wire, attempt->attempt_id);
    zoids_put32(wire + 4, attempt->revision);
    memcpy(wire + 8, attempt->digest, sizeof attempt->digest);
    zoids_put32(wire + ZOIDS_WIRE_ATTEMPT, identity);
    net_menu_session_send(wire, sizeof wire, kind);
}

#endif
