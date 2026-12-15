#include "ttl_battle_loadout.h"

extern "C" s16 ttl_GetMountNo(s16 zoid, s16 slot);

int ttl_battle_export_loadout(const GameSaveRecord *save, s16 slot, int partner,
                              GameZoidEntry *out)
{
    out->type = save->owned_zoids[slot];
    out->field_58 = partner ? save->field_1602 : save->field_1600;
    out->color = save->zoid_color[slot];
    out->field_5E = save->zoid_field_119E[slot];
    for (int i = 0; i < TTL_BATTLE_ADDITIONAL; ++i)
        out->field_60[i] = save->zoid_field_11DA[slot][i];
    for (int i = 0; i < TTL_BATTLE_MOUNTS; ++i) out->mounts[i] = -1;

    int complete = 1;
    for (int i = 0; i < TTL_BATTLE_PART_SLOTS; ++i) {
        const s16 part = save->zoid_parts[slot][i];
        if (part == 0 || part == -1) continue;
        const s16 mount = ttl_GetMountNo(out->type, (s16)i);
        if (mount < 0 || mount >= TTL_BATTLE_MOUNTS) {
            complete = 0;
            continue;
        }
        out->mounts[mount] = part;
        out->mount_colors[mount] = save->part_colors[slot][mount];
    }
    return complete;
}
