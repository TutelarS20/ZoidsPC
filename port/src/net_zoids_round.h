#ifndef PORT_NET_ZOIDS_ROUND_H
#define PORT_NET_ZOIDS_ROUND_H

#include "net_zoids.h"

/* Campaign Retry returns to FARM for edits and a fresh Ready pair.
 * Standalone arena fixtures have no FARM and replay the locked config. */
static inline ZoidsResultChoice zoids_round_retry_action(int campaign)
{
    return campaign ? ZOIDS_RESULT_CONTINUE : ZOIDS_RESULT_RETRY;
}

static inline ZoidsNetResult zoids_round_closed_outcome(ZoidsNetResult outcome, int cancelled_attempt)
{
    return cancelled_attempt && outcome == ZOIDS_RESULT_ONGOING ? ZOIDS_RESULT_ABORTED : outcome;
}

#ifdef __cplusplus
extern "C" {
#endif
int zoids_round_open_farm(void);
#ifdef __cplusplus
}
#endif

#endif
