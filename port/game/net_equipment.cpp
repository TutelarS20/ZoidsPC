extern "C" {
#include "../../src/zoid/zoid_internal.h"
#include "net_battle_internal.h"
#include "../src/net_internal.h"

struct MissionGameModeGuard { int f00, game_type, f08, win, f14, f18, map; };
extern MissionGameModeGuard GameMode;

int net_weapon_ammo(int index, int value, int apply);
bool mission_ammo(int pool, const ZoidState *owner, int part, int *ammo, bool apply);

static bool mission_guard(void)
{
    return net_mission() == 21 && net_role() != NET_OFF &&
           GameMode.game_type == 4 && GameMode.map == 21;
}

bool mission_equipment(int role, int identity, HudEquip *state, bool apply)
{
    if (!mission_guard() || !state ||
        (apply ? net_role() != NET_JOIN : net_role() != NET_HOST) ||
        (role != NET_HOST && role != NET_JOIN) ||
        identity < 0 || identity >= 16 ||
        port_net_mission_player_zoid(role) != identity)
        return false;

    ZoidState &z = ((ZoidState *)(void *)Zoid)[identity];
    if (!z.joint) return false;

    /* Validate the complete local mapping and wire values before any writes. */
    int pools[20][4];
    for (int m = 0; m < 20; ++m) {
        if (z.weapon_mounts[m].active != 0 && z.weapon_mounts[m].active != 1)
            return false;
        for (int e = 0; e < 4; ++e) {
            const WeaponMountEntry &entry = z.weapon_mounts[m].entries[e];
            pools[m][e] = -1;
            if (!entry.active) {
                if (apply && state->ammo[m][e] != -1) return false;
                continue;
            }
            if (!z.weapon_mounts[m].active || entry.slot < 0 || entry.slot >= 30)
                return false;
            const int pool = z.weapon_slots[entry.slot].weapon;
            if (pool < 0 || pool >= 100) return false;
            pools[m][e] = pool;
            int ammo = apply ? state->ammo[m][e] : 0;
            if (!mission_ammo(pool, &z, entry.slot, &ammo, false)) return false;
            if (apply && (state->ammo[m][e] < -1 || state->ammo[m][e] > 9999))
                return false;
        }
    }
    if (apply) {
        if (state->selected_mount < -1 || state->selected_mount >= 20 ||
            state->engaged_mount < -1 || state->engaged_mount >= 20 ||
            (state->selected_mount >= 0 && !z.weapon_mounts[state->selected_mount].active) ||
            (state->engaged_mount >= 0 && !z.weapon_mounts[state->engaged_mount].active))
            return false;
        for (int m = 0; m < 20; ++m)
            for (int e = 0; e < 4; ++e)
                if (pools[m][e] >= 0) {
                    int ammo = state->ammo[m][e];
                    if (!mission_ammo(pools[m][e], &z,
                                      z.weapon_mounts[m].entries[e].slot, &ammo, true))
                        return false;
                }
        z.selected_weapon_mount = z.weapon_mount = state->selected_mount;
        z.weapon_mount = state->engaged_mount;
    } else {
        for (int m = 0; m < 20; ++m)
            for (int e = 0; e < 4; ++e) {
                if (pools[m][e] < 0) state->ammo[m][e] = -1;
                else if (!mission_ammo(pools[m][e], &z,
                         z.weapon_mounts[m].entries[e].slot, &state->ammo[m][e], false))
                    return false;
            }
        state->selected_mount = z.selected_weapon_mount;
        state->engaged_mount = z.weapon_mount;
    }
    return true;
}

void net_equipment(int side, NetEquipment *state, int apply)
{
    ZoidState &z = ((ZoidState *)(void *)Zoid)[side];
    if (!z.joint) return;
    for (int i=0; i<2; ++i)
        state->ammo[i] = net_weapon_ammo(z.weapon_slots[i].weapon, state->ammo[i], apply);
    if (!apply) {
        state->mount = z.selected_weapon_mount;
        state->animation = z.current_animation;
        state->target = z.target_slot;
    } else {
        if (state->mount >= -1 && state->mount < 20)
            z.selected_weapon_mount = z.weapon_mount = state->mount;
        if (state->animation >= 0 && state->animation < 175 &&
            state->animation != z.current_animation) ZoidSetAnim(&z, state->animation);
        if (state->target < 16 || state->target == 255) z.target_slot = (u8)state->target;
    }
}
}
