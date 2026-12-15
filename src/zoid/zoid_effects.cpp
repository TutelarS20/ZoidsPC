extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "zoid_internal.h"
#include "missile.h"



void zdEffectMount(ZoidState *zoid, s32 mount, s32 effect)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { zdEffectMount_vs3(zoid, mount, effect); return; }
#endif
    HSD_JObj *joint;
    s32 mode;
    s32 kind;

    if (effect <= 0) {
        return;
    }
    if (zoid == 0) {
        return;
    }
    if (zoid->joint == 0) {
        return;
    }
    if (mount >= 27) {
        return;
    }
    if (mount < 0) {
        return;
    }
    if (effect >= 0x88) {
        return;
    }
    joint = zoid->joint;
    kind = Tea_effectdat[effect].kind;
    mode = 2;
    if (kind == EFFECT_KIND_ZOID) {
        mode = 3;
    } else {
        joint = zoid->weapon_slots[mount].joint;
        if (joint == 0) {
            return;
        }
    }
    sEffectSet(effect, mode, 0, joint, zoid);
}
typedef struct ZoidMountV2 {
    u8 pad_0000[0x1EF4];
    s32 mounts[5][3];
} ZoidMountV2;

void zdEffectMountTm(ZoidState *zoid, s32 a, s32 b, s32 mode)
{
    s32 i;
    s32 *mount;
    if (zoid != 0 && zoid->joint != 0) {
        if (mode == 0) {
            mode = 1;
        }
        for (i = 0; i < 5; i++) {
            mount = ((ZoidMountV2 *)zoid)->mounts[i];
            if (mount[0] == 0) {
                mount[0] = mode;
                mount[1] = a;
                mount[2] = b;
                return;
            }
        }
    }
}
typedef struct ZoidMountIntV2 {
    u8 pad_0000[0x1EF4];
    s32 mounts[5][3];
} ZoidMountIntV2;

void zdEffectMountInt(ZoidState *zoid)
{
    s32 i;
    s32 *entry;

    if (zoid != 0 && zoid->joint != 0) {
        for (i = 0; i < 5; i++) {
            entry = &((ZoidMountIntV2 *)zoid)->mounts[i][0];
            if (entry[0] != 0) {
                entry[0] = entry[0] - 1;
                if (entry[0] <= 0) {
                    entry[0] = 0;
                    zdEffectMount(zoid, entry[1], entry[2]);
                    return;
                }
            }
        }
    }
}

void zdSmoke(ZoidState *zoid)
{
    s32 frame;
    s32 flag;

    if (zoid != (void *)0 && zoid->joint != (void *)0) {
        frame = zoid->current_animation;
        flag = 1;
        if (frame == 1)
            frame = 2;
        ftSmoke(zoid, &zoid->feet[0], 0);
        ftSmoke(zoid, &zoid->feet[1], 0);
        ftSmoke(zoid, &zoid->feet[2], frame);
        ftSmoke(zoid, &zoid->feet[3], frame);
    }
}
extern void zdSmoke(ZoidState *zoid);

#define Zoid ((ZoidState *)Zoid)
void ZoidAllSmoke(void)
{
    s32 i;
    for (i = 0; i < 16; i++) {
        zdSmoke(&Zoid[i]);
    }
}
#undef Zoid

void zdSmokeRecv(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { zdSmokeRecv_vs3(zoid); return; }
#endif
    if (zoid != 0 && zoid->joint != 0) {
        if (*(u16 *)((u8 *)zoid + ZS_1D50) != 0) {
            (*(u16 *)((u8 *)zoid + ZS_1D50))--;
        }
        if (zoid->enemy_smoke_timer != 0) {
            zoid->enemy_smoke_timer--;
            zoid->target_pending = 0;
            *(s32 *)((u8 *)zoid->ai + 0x48) = -1;
        }
    }
}

}
