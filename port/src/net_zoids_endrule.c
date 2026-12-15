#include "net_zoids_endrule.h"

ZoidsNativeOutcome zoids_online_end_rule(ZoidsOnlineEndState state)
{
    const int humans_alive = state.host_alive || state.join_alive;
    if (humans_alive && state.rivals_alive) return ZOIDS_NATIVE_ONGOING;
    if (humans_alive) return ZOIDS_NATIVE_VICTORY;
    return state.rivals_alive ? ZOIDS_NATIVE_DEFEAT : ZOIDS_NATIVE_DRAW;
}
