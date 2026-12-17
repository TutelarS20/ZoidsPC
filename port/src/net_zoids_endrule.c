#include "net_zoids_endrule.h"

ZoidsNativeOutcome zoids_online_end_rule(ZoidsOnlineEndState state)
{
    const int humans_alive = state.host_alive || state.join_alive;
    return zoids_battle_native_end(!humans_alive, state.rivals_alive);
}
