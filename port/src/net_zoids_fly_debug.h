#ifndef PORT_NET_ZOIDS_FLY_DEBUG_H
#define PORT_NET_ZOIDS_FLY_DEBUG_H

#include "net_zoids.h"

/* Only called from the engine-free --zoids-lobby-debug fixture. */
int zoids_fly_debug_draft(unsigned player, ZoidsNetProposal *proposal);
int zoids_fly_debug_recover(int host, ZoidsNetProposal ground);

#endif
