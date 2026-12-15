extern "C" {
#include "../../src/weapon/s_weapon_internal.h"
#include "../src/net_internal.h"
int zoids_loaded_weapon(int index, int *color, int *ammo)
{
    if (index < 0 || index >= (int)(sizeof sWeapon / sizeof *sWeapon) || !sWeapon[index].active)
        return -1;
    *color = sWeapon[index].color;
    *ammo = sWeapon[index].ammo;
    return sWeapon[index].type;
}

int net_weapon_ammo(int index, int value, int apply)
{
    if (index < 0 || index >= 100 || !sWeapon[index].active) return 0;
    if (apply) sWeapon[index].ammo = value;
    return sWeapon[index].ammo;
}

bool mission_ammo(int pool, const ZoidState *owner, int part, int *ammo, bool apply)
{
    if (!net_mission() || !net_role() || (apply && net_role()!=NET_JOIN)) return false;
    if (!owner || !ammo || pool < 0 || pool >= 100 || part < 0 || part >= 30)
        return false;
    if (!owner->joint || owner->weapon_slots[part].weapon != pool ||
        !sWeapon[pool].active || sWeapon[pool].owner != owner)
        return false;

    const int current = sWeapon[pool].ammo;
    /* -1 is the engine's unlimited-ammo sentinel; finite ammo is capped at 9999. */
    if (current < -1 || current > 9999 || *ammo < -1 || *ammo > 9999)
        return false;
    if (apply) sWeapon[pool].ammo = *ammo;
    else *ammo = current;
    return true;
}
}
