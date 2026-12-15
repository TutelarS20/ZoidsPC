extern "C" {
#include "../../src/game/main_unit_internal.h"
#include "net_zoids_load.h"
#include "../src/net_squad_garage.h"

void squad_hud_tick(void)
{
    if (!net_zoids_arena_active()) {
        port_squad_hud_publish(nullptr, 0, -1);
        return;
    }
    const int count = zoids_lobby_player_count();
    PortSquadMember members[ZOIDS_PARTY_CAPACITY] = {};
    squad_members(members);
    for (int i = 0; i < count; ++i) {
        int slot = zoids_roster_slot_for_identity(i);
        if (slot < 0) continue;
        members[i].hp = Zoid[slot].health;
        members[i].max_hp = Zoid[slot].max_health;
    }
    port_squad_hud_publish(members, count, zoids_lobby_player());
}

// Spectators render another channel. Retargeting a control camera would
// attach its pad to the surviving Zoid and overwrite that player's input.
static int view_channel[ZOIDS_PARTY_CAPACITY];

int zoids_view_channel(int player)
{
    return view_channel[player];
}

void zoids_bind_attempt_cameras(void)
{
    // Engine camera channels already own sPad[channel]; channels are identities.
    const int count = (int)zoids_lobby_player_count();
    for (int player = 0; player < count; ++player) {
        view_channel[player] = player;
        const int slot = zoids_roster_slot_for_identity(player);
        if (slot < 0 || !Zoid[slot].joint) continue;
        sCameraSetNormal(&sCamera[player]);
        sCamera[player].lights = Sky->lights;
        sCameraTargetZoid(&sCamera[player], &Zoid[slot]);
        OSReport("ZOIDS BATTLE: camera=%d pad=%d zoid=%d local=%d\n",
                 player, player, slot, zoids_lobby_player());
    }
    sCamNN = count;
    sDispLoadParts(2, 0);
}

void zoids_update_dead_camera(void)
{
    const int count = (int)zoids_lobby_player_count();
    for (int player = 0; player < count; ++player) {
        const int dead = zoids_roster_slot_for_identity((unsigned)player);
        if (dead < 0 || (Zoid[dead].joint && !Zoid[dead].death_started)) continue;
        int partner = -1, channel = player;
        for (int offset = 1; offset < count; ++offset) {
            const int slot = zoids_roster_slot_for_identity((player + offset) % count);
            if (slot >= 0 && Zoid[slot].joint && !Zoid[slot].death_started) {
                partner = slot;
                channel = (player + offset) % count;
                break;
            }
        }
        if (partner < 0) continue;
        if (view_channel[player] == channel) continue;
        view_channel[player] = channel;
        OSReport("ZOIDS BATTLE: camera retarget dead_identity=%d dead_zoid=%d partner_zoid=%d sim_tick=%d local=%d\n",
                 player, dead, partner, gametime + 1, zoids_lobby_player());
    }
}

void camOnWin00_vs3(void *camera, void *subject);

void zoids_result_camera(int player, int first, int won)
{
    if (!won) {
        // Spectating changes the view channel, never the local roster identity.
        const int slot = zoids_roster_slot_for_identity(player);
        if (slot < 0) return;
        view_channel[player] = player;
        if (first) OSReport("ZOIDS BATTLE: defeat orbit player=%d zoid=%d\n", player, slot);
        camOnWin00_vs3(&sCamera[player], &Zoid[slot]);
        return;
    }
    if (first) zoids_update_dead_camera();
    auto &camera = sCamera[zoids_view_channel(player)];
    camOnWin(&camera);
}
}
