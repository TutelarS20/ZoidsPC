#include "../../src/ui/ttl_battle_loadout.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

extern "C" s16 ttl_GetMountNo(s16, s16 slot)
{
    return slot == 0 ? 9 : slot == 3 ? 2 : -1;
}

int main()
{
    GameSaveRecord save = {};
    save.field_1600 = 6;
    save.field_1602 = 7;
    const s16 slot = 1;
    save.owned_zoids[slot] = 44;
    save.zoid_color[slot] = 2;
    save.zoid_parts[slot][0] = 18;
    save.zoid_parts[slot][1] = -1;
    save.zoid_parts[slot][3] = 19;
    save.part_colors[slot][9] = 5;
    save.part_colors[slot][2] = 4;
    save.zoid_field_119E[slot] = 21;
    save.zoid_field_11DA[slot][0] = 101;
    save.zoid_field_11DA[slot][1] = -1;
    save.zoid_field_11DA[slot][2] = 102;
    unsigned char before[sizeof save];
    memcpy(before, &save, sizeof save);

    GameZoidEntry out = {};
    assert(ttl_battle_export_loadout(&save, slot, 0, &out));
    assert(out.field_58 == 6 && out.type == 44 && out.color == 2);
    assert(out.mounts[9] == 18 && out.mount_colors[9] == 5);
    assert(out.mounts[2] == 19 && out.mount_colors[2] == 4);
    assert(out.mounts[0] == -1 && out.mounts[3] == -1);
    assert(out.field_5E == 21 && out.field_60[0] == 101 &&
           out.field_60[1] == -1 && out.field_60[2] == 102);
    assert(ttl_battle_export_loadout(&save, slot, 1, &out) && out.field_58 == 7);
    assert(memcmp(before, &save, sizeof save) == 0);
    save.zoid_parts[slot][4] = 20;
    assert(!ttl_battle_export_loadout(&save, slot, 1, &out));
    puts("ZOIDS save loadout export PASS");
}
