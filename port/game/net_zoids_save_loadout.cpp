extern "C" {
#include "../src/net_zoids_native.h"
#include "../../src/ui/ttl_battle_loadout.h"

int zoids_native_loadout(const GameSaveRecord *save, unsigned player, ZoidsNetLoadout *out)
{
    if (!save || !out || player >= ZOIDS_NET_MAX_HUMANS) return 0;
    const s16 slot = player ? save->partner_slot : save->zoid_slot;
    const s16 pilot = player ? save->field_1602 : save->field_1600;
    if (slot < 0 || slot >= save->owned_zoid_count || slot >= 30 ||
        pilot < 0 || pilot >= 120 || !save->person_got[pilot] ||
        !zoids_native_valid_build(save, (unsigned)slot)) return 0;
    GameZoidEntry native = {};
    if (!ttl_battle_export_loadout(save, slot, player, &native)) return 0;
    *out = {};
    out->pilot_id = (u16)native.field_58;
    out->zoid_id = (u16)native.type;
    out->color = (u8)native.color;
    out->option_id = native.field_5E > 0 ? (u16)native.field_5E : ZOIDS_NET_NO_OPTION;
    for (int i = 0; i < TTL_BATTLE_MOUNTS; ++i) {
        if (native.mounts[i] < 0) out->mounts[i] = {-1, -1};
        else {
            out->mounts[i] = {native.mounts[i], native.mount_colors[i]};
            out->mount_count = (u8)(i + 1);
        }
    }
    for (int i = 0; i < TTL_BATTLE_ADDITIONAL; ++i) out->additional[i] = native.field_60[i];
    return 1;
}
}
