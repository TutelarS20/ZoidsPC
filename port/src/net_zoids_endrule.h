#ifndef PORT_NET_ZOIDS_ENDRULE_H
#define PORT_NET_ZOIDS_ENDRULE_H

#include "net_zoids.h"
#include "zoids_battle_spec.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ZoidsOnlineEndState {
    int host_alive;
    int join_alive;
    /* The CPU companion does not count as a surviving human. */
    int rivals_alive;
} ZoidsOnlineEndState;

/* The all-dead state is the simultaneous last-human/last-rival draw. */
ZoidsNativeOutcome zoids_online_end_rule(ZoidsOnlineEndState state);

#ifdef __cplusplus
}
#endif
#endif
