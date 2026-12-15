#include "port.h"
#include "port_debug.h"
#include "net_zoids_fly_debug.h"
#include "net_zoids_fly_rule.h"

enum { DEBUG_FLYING_ZOID = 129 };

int zoids_fly_debug_draft(unsigned player, ZoidsNetProposal *proposal)
{
    if (!player || !port_dbg_int("zoids_lobby_fly_rule")) return 0;
    proposal->loadout.zoid_id = DEBUG_FLYING_ZOID;
    return 1;
}

int zoids_fly_debug_recover(int host, ZoidsNetProposal ground)
{
    static int reported;
    if (!port_dbg_int("zoids_lobby_fly_rule") ||
        zoids_lobby_state() != ZOIDS_STATE_LOBBY || zoids_lobby_fly_status() != ZOIDS_FLY_JOIN)
        return 0;
    if (!reported) {
        if (!zoids_lobby_ready() && !zoids_lobby_local_ready())
            port_log("ZOIDS FLIGHT TEST: Ready rejected: %s\n",
                     zoids_fly_message(zoids_lobby_fly_status(), host ? 0 : 1));
        reported = 1;
    }
    if (!host) zoids_lobby_set_proposal(&ground);
    return 1;
}
