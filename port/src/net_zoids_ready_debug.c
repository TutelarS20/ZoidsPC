#include "net_zoids.h"
#include "net_zoids_ready.h"
#include "port_host.h"

/* Exercise the exact ordering that a delayed Join revocation used to lose
 * against: Host proposes a lock for Join #1, after Join changed to #2/#3. */
int zoids_ready_debug_ordering(void)
{
    ZoidsParty party;
    if (!zoids_party_init(&party, 0, 2)) return 0;
    ZoidsReady host = {{1, 1}, 0, 1, 0};
    ZoidsReady join = {{0, 3}, 0, 0, 0};
    if (zoids_ready_confirmed(&host, &party) ||
        !zoids_ready_receive(&join, 1, 0, 1, zoids_ready_echo(&host, 0, 1)) || join.locked_host)
        return 0;
    if (!zoids_ready_receive(&host, 0, 1, 2, 0) || zoids_ready_receive(&host, 0, 1, 1, 0) ||
        zoids_ready_get(&host, 1)) return 0;
    if (!zoids_ready_receive(&host, 0, 1, 3, 0) ||
        !zoids_ready_receive(&join, 1, 0, 1, zoids_ready_echo(&host, 0, 1)) || !join.locked_host)
        return 0;
    return zoids_ready_receive(&host, 0, 1, 3, zoids_ready_echo(&join, 1, 0)) &&
           zoids_ready_confirmed(&host, &party);
}

enum { WAIT_FIRST, WAIT_PEER, WAIT_REVOKE, WAIT_FINAL, READY_DONE };

int zoids_ready_debug_step(int host, int *phase)
{
    const int peer = zoids_lobby_peer_ready();
    switch (*phase) {
    case WAIT_FIRST:
        if ((host || peer) && zoids_lobby_ready()) ++*phase;
        break;
    case WAIT_PEER:
        if (host ? peer : !peer) {
            if ((host && zoids_lobby_begin()) || !zoids_lobby_unready()) return 0;
            ++*phase;
        }
        break;
    case WAIT_REVOKE:
        if (host ? !peer : peer) {
            if ((host && zoids_lobby_begin()) || !zoids_lobby_ready()) return 0;
            port_log("ZOIDS READY DEBUG: %s reapplied Ready after both revocations\n",
                     host ? "host" : "join");
            ++*phase;
        }
        break;
    case WAIT_FINAL:
        if (peer) ++*phase;
        break;
    case READY_DONE:
        if (host) zoids_lobby_begin();
        break;
    }
    return 1;
}

int zoids_ready_debug_frozen(int phase)
{
    return phase >= WAIT_FINAL && zoids_lobby_local_ready() &&
           zoids_lobby_peer_ready() && !zoids_lobby_unready();
}
