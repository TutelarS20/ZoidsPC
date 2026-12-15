extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "zoid_internal.h"
#include "game_mode.h"
#include "missile.h"
#include "ground_collision.h"

#define Zoid ((ZoidState *)Zoid)
void zdWeaponFireVoice(ZoidState *zoid)
{
    if (zoid != 0 && zoid->joint != 0 && *(s32 *)((u8 *)zoid + ZS_1B9C) == 0) {
        if (GameMode.game_type == 9) {
            return;
        }
        if (GameMode.game_type == 1 || GameMode.game_type == 4) {
            if (zoid != &Zoid[0]) {
                return;
            }
        }
        *(s32 *)((u8 *)zoid + ZS_1B9C) = 300;
        zdVoiceScG(zoid, 3);
    }
}
#undef Zoid

void zdWeaponForceFireOnOff_(ZoidState *zoid, s32 selected, s32 on)
{
    WeaponMount *mount = &zoid->weapon_mounts[selected];
    s32 index;
    s32 animation;
    s32 slot;
    s32 ended;
    s32 next;

    if (mount->active != 0 && (on == 0 || zoid->super_attack_input == 0)) {
        for (index = 0; index < 4; index++) {
            if (mount->entries[index].active != 0 && (slot = mount->entries[index].slot) != -1) {
                if (zoid->death_started != 0) {
                    on = 0;
                    slot = slot;
                } else {
                    animation = sWeaponGetAnim(zoid->weapon_slots[slot].weapon);
                    ended = sWeaponEndF(zoid->weapon_slots[slot].weapon);
                    next = animation;
                    if (on != 0) {
                        switch (animation) {
                        case 0:
                            if (ended != 0) next = 1;
                            break;
                        case 1:
                            next = 2;
                            break;
                        case 2:
                            break;
                        case 3:
                            if (ended != 0) next = 0;
                            break;
                        case 4:
                            next = 0;
                            break;
                        default:
                            next = 0;
                            break;
                        }
                    } else {
                        switch (animation) {
                        case 0:
                            if (ended != 0) next = 3;
                            break;
                        case 1:
                            next = 3;
                            break;
                        case 2:
                            if (ended != 0) next = 3;
                            break;
                        case 3:
                            if (ended != 0) next = 4;
                            break;
                        case 4:
                            next = 4;
                            break;
                        default:
                            next = 4;
                            break;
                        }
                    }
                    if (animation != next || next == 4)
                        sWeaponSetAnim(zoid->weapon_slots[slot].weapon, next);
                    sWeaponLoopOFF(zoid->weapon_slots[slot].weapon);
                    sWeaponStopOFF(zoid->weapon_slots[slot].weapon);
                }
            }
        }
    }
}

void zdWeaponForceFire1_(ZoidState *zoid, s32 selected)
{
    WeaponMount *mount = &zoid->weapon_mounts[selected];
    s32 index;
    s32 slot;

    if (mount->active != 0 && zoid->super_attack_input == 0) {
        for (index = 0; index < 4; index++) {
            if (mount->entries[index].active != 0) {
                slot = mount->entries[index].slot;
                if (slot != -1) {
                    if (zoid->death_started != 0) {
                        sWeaponLoopOFF(zoid->weapon_slots[slot].weapon);
                    } else {
                        if (sWeaponGetAnim(zoid->weapon_slots[slot].weapon) != 2) {
                            sWeaponSetAnim(zoid->weapon_slots[slot].weapon, 2);
                        }
                        sWeaponLoopOFF(zoid->weapon_slots[slot].weapon);
                        sWeaponStopOFF(zoid->weapon_slots[slot].weapon);
                    }
                }
            }
        }
    }
}

void zdWeaponFire1_(ZoidState *zoid, s32 selected)
{
    WeaponMount *mount = &zoid->weapon_mounts[selected];
    s32 slot;
    s32 index;

    if (mount->active != 0 && zoid->super_attack_input == 0) {
        for (index = 0; index < 4; index++) {
            if (mount->entries[index].active != 0) {
                slot = mount->entries[index].slot;
                if (slot != -1) {
                    if (zoid->death_started != 0) {
                        sWeaponLoopOFF(zoid->weapon_slots[slot].weapon);
                    } else {
                        if (sWeaponGetAnim(zoid->weapon_slots[slot].weapon) == 1) {
                            sWeaponSetAnim(zoid->weapon_slots[slot].weapon, 2);
                            sWeaponLoopOFF(zoid->weapon_slots[slot].weapon);
                            sWeaponStopOFF(zoid->weapon_slots[slot].weapon);
                        } else {
                            sWeaponStopOFF(zoid->weapon_slots[slot].weapon);
                            sWeaponLoopOFF(zoid->weapon_slots[slot].weapon);
                        }
                    }
                }
            }
        }
    }
}
#define Zoid ((ZoidState *)Zoid)
void zdWeaponFire1(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { zdWeaponFire1_vs3(zoid); return; }
#endif
    WeaponMount *mount;
    s32 input;
    ZoidControlData *control;
    s32 state;
    s32 index;

    if (zoid != (void *)0 && zoid->joint != (void *)0) {
        control = (ZoidControlData *)zoid->anim_data;
        if (control->field_0100 == 0) {
            if (zoid->field_1DA0 != -1)
                return;
        }
        if (zoid->weapon_mount == -1)
            return;
        if (zoid->selected_weapon_mount == -1)
            return;
        if (zoid->selected_weapon_mount != zoid->weapon_mount)
            return;
        mount = &zoid->weapon_mounts[zoid->weapon_mount];
        if (mount->active == 0)
            return;
        input = control->field_0140[zoid->weapon_mount];
        if (input == 3 || input == 4) {
            if (zoid->jump_phase != 0)
                return;
            if (zoid->action == 0x1a)
                return;
            if (zoid->action == 0x19)
                return;
            if (zoid->action == 0x17)
                return;
            if (zoid->action == 0x18)
                return;
        }
        state = mount->state;
        if (zoid == &Zoid[0])
            OSReport("fire-1 md=%d \n", state);
        if (state == 2 || state == 3 || state == 4 || state == 5) {
            if (state != 3)
                mount->state = 3;
            if (zoid->weapon_mount != WEAPON_MOUNT_SUPER_ATTACK)
                zdWeaponFireVoice(zoid);
            zoid->anim1_frames = 0;
            if (zoid->weapon_mount == WEAPON_MOUNT_SUPER_ATTACK && zoid->mount_has_weapon[19] == 0) {
                for (index = 0; index < 10; index++)
                    zdWeaponFire1_(zoid, index);
            } else {
                zdWeaponFire1_(zoid, zoid->weapon_mount);
            }
        }
    }
}
#undef Zoid
#undef lit_5655
#define lit_5655 "fire-1 md=%d \n"

void zdWeaponFireON_(ZoidState *zoid, s32 selected)
{
    WeaponMount *mount = &zoid->weapon_mounts[selected];
    s32 slot;
    s32 index;
    s32 animation;

    if (mount->active != 0) {
        zoid->anim1_frames = 0;
        for (index = 0; index < 4; index++) {
            if (mount->entries[index].active != 0) {
                slot = mount->entries[index].slot;
                if (slot != -1) {
                    if (zoid->death_started != 0) {
                        sWeaponLoopOFF(zoid->weapon_slots[slot].weapon);
                    } else {
                        animation = sWeaponGetAnim(zoid->weapon_slots[slot].weapon);
                        if (animation == 2) {
                            sWeaponLoopON(zoid->weapon_slots[slot].weapon);
                            sWeaponStopOFF(zoid->weapon_slots[slot].weapon);
                        }
                        if (animation == 1) {
                            zdWeaponFireVoice(zoid);
                            sWeaponSetAnim(zoid->weapon_slots[slot].weapon, 2);
                            sWeaponLoopON(zoid->weapon_slots[slot].weapon);
                            sWeaponStopOFF(zoid->weapon_slots[slot].weapon);
                        }
                    }
                }
            }
        }
    }
}

void zdWeaponFireON(ZoidState *zoid)
{
    WeaponMount *mount;
    ZoidControlData *control;
    s32 state;
    s32 index;
    s32 control_state;

    if (zoid != (void *)0 && zoid->joint != (void *)0) {
        control = (ZoidControlData *)zoid->anim_data;
        if (zoid->weapon_mount == -1) {
            zdWeaponChg(zoid);
            return;
        }
        if (zoid->weapon_mount != -1 && zoid->selected_weapon_mount != -1 &&
            zoid->selected_weapon_mount == zoid->weapon_mount) {
            if (zoid->selected_weapon_mount != WEAPON_MOUNT_SUPER_ATTACK) {
                if (zoid->action < 13 || zoid->action > 22) {
                    mount = &zoid->weapon_mounts[zoid->selected_weapon_mount];
                    if (zoid->selected_weapon_mount == WEAPON_MOUNT_SUPER_ATTACK) {
                        mount->active = 1;
                    }
                    if (zoid->selected_weapon_mount != WEAPON_MOUNT_SUPER_ATTACK && mount->active != 0) {
                        control_state = control->field_0140[zoid->selected_weapon_mount];
                        if (control_state == 3 || control_state == 4) {
                            if (zoid->jump_phase != 0) {
                                return;
                            }
                            if (zoid->action == 26) {
                                return;
                            }
                            if (zoid->action == 25) {
                                return;
                            }
                            if (zoid->action == 23) {
                                return;
                            }
                            if (zoid->action == 24) {
                                return;
                            }
                        }
                        state = mount->state;
                        if (state == 2 || state == 3 || state == 4 || state == 5) {
                            if (state != 3) {
                                mount->state = 3;
                            }
                            if (zoid->selected_weapon_mount == WEAPON_MOUNT_SUPER_ATTACK &&
                                zoid->mount_has_weapon[WEAPON_MOUNT_SUPER_ATTACK] == 0) {
                                for (index = 0; index < 10; index++) {
                                    zdWeaponFireON_(zoid, index);
                                }
                            } else {
                                zdWeaponFireON_(zoid, zoid->selected_weapon_mount);
                            }
                        }
                    }
                }
            }
        }
    }
}

void zdWeaponFireOFF_(ZoidState *zoid, s32 selected)
{
    WeaponMount *mount = &zoid->weapon_mounts[selected];
    s32 index;
    s32 slot;
    s32 anim;

    if (mount->active != 0) {
        for (index = 0; index < 4; index++) {
            if (mount->entries[index].active != 0) {
                slot = mount->entries[index].slot;
                if (slot != -1) {
                    anim = sWeaponGetAnim(zoid->weapon_slots[slot].weapon);
                    if (anim == 2) {
                        sWeaponLoopOFF(zoid->weapon_slots[slot].weapon);
                    }
                }
            }
        }
    }
}

void zdWeaponFireOFF(ZoidState *zoid)
{
    WeaponMount *mount;
    s32 state;
    s32 index;
    void *data;
    s32 value;

    if (zoid != (void *)0 && zoid->joint != (void *)0) {
        data = zoid->anim_data;
        if (zoid->weapon_mount == -1) {
            return;
        }
        mount = &zoid->weapon_mounts[zoid->weapon_mount];
        if (zoid->selected_weapon_mount == WEAPON_MOUNT_SUPER_ATTACK) {
            return;
        }
        if (zoid->weapon_mount == WEAPON_MOUNT_SUPER_ATTACK) {
            return;
        }
        if (mount->active == 0) {
            return;
        }
        state = mount->state;
        if (state == 3) {
            value = *(s32 *)((u8 *)data + 0x140 + zoid->weapon_mount * 4);
            if (zoid->animation_frame == 2 && zoid->animation_looped == 0) {
                return;
            }
            mount->state = 6;
        }
        if (state == 5) {
            mount->state = 6;
        }
        if (zoid->weapon_mount == WEAPON_MOUNT_SUPER_ATTACK && zoid->mount_has_weapon[WEAPON_MOUNT_SUPER_ATTACK] == 0) {
            for (index = 0; index < 10; index++) {
                zdWeaponFireOFF_(zoid, index);
            }
        } else {
            zdWeaponFireOFF_(zoid, zoid->weapon_mount);
        }
    }
}


}
