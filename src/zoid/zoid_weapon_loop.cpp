extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "zoid_internal.h"
#include "game_mode.h"
#include "missile.h"
#include "ground_collision.h"
#define Zoid ((ZoidState *)Zoid)

#pragma force_active on
u32 wpTbl[42] = {
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000001, 
    0x00000001, 0x00000001, 0x00000001, 0x00000001, 0x00000001, 0x00000001, 0x00000002, 0x00000002, 
    0x00000002, 0x00000002, 0x00000002, 0x00000002, 0x00000002, 0x00000002, 0x00000002, 0x00000001, 
    0x00000002, 0x00000002, 0x00000002, 0x00000000, 0x00000001, 0x00000001, 0x00000001, 0x00000002, 
    0x00000001, 0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 
    0x00000000, 0x00000000, 
};
#pragma force_active off

extern s32 zdWeaponWpOFF(ZoidState *zoid, WeaponMount *mount);
extern s32 zdWeaponWpON(ZoidState *zoid, WeaponMount *mount);
extern void zdWeaponFireOFF(ZoidState *zoid);
extern void zdWeaponFire1(ZoidState *zoid);
extern void zdSearchSight(ZoidState *zoid, s32 index);
extern void ZoidSetAnim(ZoidState *zoid, s32 animation);
extern s32 zdGetAnimNum(ZoidState *zoid, HSD_JObj *joint);
extern void zdVoiceScG(ZoidState *zoid, s32 voice);

#ifdef ZOIDS_PORT64
extern "C++" s32 zdCoFlag_vs3(ZoidState *zoid, u32 flags);
static_assert(__builtin_offsetof(ZoidState, head_coobj) + CO_OFF(0x18) == 0x598, "zdCoFlag head_coobj");
static_assert(__builtin_offsetof(ZoidState, neck_coobj) + CO_OFF(0x18) == 0x640, "zdCoFlag neck_coobj");
static_assert(__builtin_offsetof(ZoidState, bust_coobj) + CO_OFF(0x18) == 0x6E8, "zdCoFlag bust_coobj");
static_assert(__builtin_offsetof(ZoidState, hip_coobj) + CO_OFF(0x18) == 0x790, "zdCoFlag hip_coobj");
static_assert(__builtin_offsetof(ZoidState, ground_normal_count) == 0x1D9C, "zdCoFlag ground_normal_count");
static_assert(__builtin_offsetof(ZoidState, field_1C48) == 0x1E10, "zdCoFlag field_1C48");
extern "C++" void zdChgAction_vs3(ZoidState *zoid);
extern void zdChgNormal(ZoidState *zoid);
#endif

void zdWeaponActLoop_impl(ZoidState *zoid, bool vs3)
{
    ZoidControlData *control;
    u8 *slot_info;
    u8 *info;
    s32 next_index;
    s32 want;
    s32 next;
    s32 ret;
    s32 slot_kind;
    s32 anim_num;
    s32 i;
    s32 idx;
    s32 cur;
    WeaponMount *mount;
    s32 state;
    HSD_JObj *target;
    s32 type;
    s32 kind;
    s32 end;
    s32 off;
    s32 anim;
    s32 mode;

    if (zoid == (void *)0) {
        return;
    }
    if (zoid->joint == (void *)0) {
        return;
    }
    next_index = zoid->weapon_mount + 1;
    info = (u8 *)zoid->slider_info;
    if (zoid->weapon_mount == -1) {
        next_index = -1;
    }
    if (zoid->weapon_mount == 19) {
        next_index = 0;
    }
    slot_info = 0;
    if (next_index != -1) {
        slot_info = (u8 *)(info + 2 + next_index * 16);
    }
    zoid->field_1360 = 0;
    zoid->field_1374 = 0;
    zoid->animation_frame = 0;
    control = (ZoidControlData *)zoid->anim_data;
#ifdef ZOIDS_PORT64
    if (vs3) {
        ZoidVs3Ext *ext = zoid_vs3(zoid);
        if (ext->melee_input_frames || ext->melee_over_fire) {
            const bool melee = zoid->action >= 13 && zoid->action <= 22;
            ext->melee_over_fire = ext->melee_over_fire && melee && !zoid->death_started;
            const s32 current_mount = zoid->weapon_mount;
            WeaponMount *normal_mount = current_mount >= 0 && current_mount < 10 ?
                &zoid->weapon_mounts[current_mount] : 0;
            if (!zoid->health || zoid->death_started || ext->flight_mode_170 || melee) {
                ext->melee_input_frames = 0;
            } else if (ext->melee_input_frames > 0) {
                --ext->melee_input_frames;
                const bool weapon_ready = current_mount == zoid->selected_weapon_mount &&
                    (current_mount < 0 || (normal_mount && normal_mount->state <= 2));
                if (weapon_ready && zoid->action == 0 &&
                    (zoid->requested_action == 0 || zoid->requested_action == 13)) {
                    zoid->requested_action = 13;
                    ext->melee_over_fire = true;
                }
            }
            if (ext->melee_over_fire) {
                // Tick the weapon itself without applying its full-body animation over melee.
                if (normal_mount)
                    zdWeaponWpON(zoid, normal_mount);
                if (zoid->super_attack_cooldown > 0)
                    --zoid->super_attack_cooldown;
                return;
            }
        }
    }
#endif
    if (zoid->weapon_mount != -1) {
        zoid->field_1364 = zdWpSlider(zoid, zoid->weapon_mount);
        type = control->field_0140[zoid->weapon_mount];
        if (type == 2 && zoid->action != 0 && zoid->field_1DB0 < 15) {
            return;
        }
    } else {
        zdWpSlider(zoid, -1);
    }
    if (zoid->health == 0) {
        zoid->selected_weapon_mount = -1;
    }
    if (zoid->requested_action == 27 || zoid->requested_action == 34 || (zoid->action >= 27 && zoid->action <= 33) || (zoid->action >= 34 && zoid->action <= 40)) {
        zoid->super_attack_input = 0;
        if (zoid->selected_weapon_mount == 19) {
            zoid->selected_weapon_mount = -1;
        }
        for (i = 0; i < 11; i++) {
            idx = i;
            if (i == 10) {
                idx = 19;
            }
            zdWeaponWpForceOFF(zoid, &zoid->weapon_mounts[idx]);
            zoid->weapon_mounts[idx].state = 0;
        }
        if (zoid->selected_weapon_mount == -1) {
            return;
        }
        type = control->field_0140[zoid->selected_weapon_mount];
        state = zoid->weapon_mounts[zoid->selected_weapon_mount].state;
        kind = ((s32 (*)[7])wpTbl)[type][state];
        if (type == 2 || kind == 2) {
            zoid->selected_weapon_mount = -1;
            return;
        }
        return;
    }
    if ((zoid->requested_action >= 27 && zoid->requested_action <= 33) || (zoid->action >= 34 && zoid->action <= 40)) {
        slot_kind = zoid->weapon_slots[zoid->weapon_mount].field_04;
        zoid->selected_weapon_mount = -1;
        if (slot_kind == 6) {
            zoid->weapon_mount = -1;
            return;
        }
    }
    if (zoid->weapon_mount == 19 && zoid->selected_weapon_mount == -1) {
        zoid->super_attack_input = 0;
    }
    if (zoid->super_attack_cooldown != 0) {
        zoid->super_attack_cooldown--;
    }
    if (zoid->super_attack_input != 0 && zoid->super_attack_enabled != 0 && zoid->super_attack_cooldown == 0) {
        zoid->selected_weapon_mount = 19;
        zoid->face_lock = 1;
    }
    cur = zoid->weapon_mount;
    want = zoid->selected_weapon_mount;
    if (cur == -1) {
        cur = want;
        zoid->weapon_mount = cur;
        if (cur != -1) {
            mount = &zoid->weapon_mounts[cur];
            mount->state = 0;
        }
    }
    if (cur == -1) {
        zoid->field_1360 = 0;
        zoid->field_1374 = 0;
        return;
    }
    mount = &zoid->weapon_mounts[cur];
    if (cur >= 10) {
        mount->active = 1;
    }
    state = mount->state;
    anim = cur * 5 + 82;
    if (cur == 19) {
        anim = 77;
    }
    type = control->field_0140[cur];
    if (type == 2 || type == 3 || type == 4) {
        if (zoid->jump_phase != 0) {
            if (slot_info == 0) {
                return;
            }
            if ((s8)slot_info[6] != -1) {
                return;
            }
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
    kind = ((s32 (*)[7])wpTbl)[type][state];
    target = 0;
    target = target;
    zoid->animation_frame = kind;
    if (kind == 2 && state != 0) {
        zoid->field_1360 = 1;
    }
    if (kind == 2) {
        target = zoid->joint->child;
    }
    if (kind == 2) {
        if (zoid->field_1C48 == 0) {
            zoid->field_1C34 = 0;
        }
    } else {
        zoid->field_1360 = 0;
        zoid->field_1374 = 0;
    }
    if (zoid->field_1360 != 0 && zoid->weapon_mount == 19) {
#ifdef ZOIDS_PORT64
        if (vs3) {
            if (zdCoFlag_vs3(zoid, info[0x711]) || zoid->ground_turn != 0)
                zoid->ground_turn = 15;
        } else
#endif
        {
        if ((info[0x711] & 1) && *(u32 *)(zoid->head_coobj + CO_OFF(0x18)) != 0) {
            zoid->ground_turn = 1;
        }
        if ((info[0x711] & 2) && *(u32 *)(zoid->neck_coobj + CO_OFF(0x18)) != 0) {
            zoid->ground_turn = 1;
        }
        if ((info[0x711] & 4) && *(u32 *)(zoid->bust_coobj + CO_OFF(0x18)) != 0) {
            zoid->ground_turn = 1;
        }
        }
    }
    if (cur != want) {
        if (cur < 10 && mount->active == 0) {
            mount->state = 0;
            zdWeaponFireOFF(zoid);
            zoid->weapon_mount = want;
            return;
        }
        if (target == (void *)0) {
            mount->state = 0;
        } else {
            end = 0;
            if (kind == 0) {
                end = 1;
            }
            if (kind == 2) {
                end = zoid->animation_looped | zoid->animation_stopped;
                zoid->field_1374 = 1;
            }
            if (state != 0) {
                if (state == 3) {
                    if (kind == 2) {
#ifdef ZOIDS_PORT64
                        if (vs3 ? zdCoFlag_vs3(zoid, info[cur == 19 ? 0x711 : 0x713]) != 0 :
                            (*(u32 *)(zoid->head_coobj + CO_OFF(0x18)) != 0 || *(u32 *)(zoid->neck_coobj + CO_OFF(0x18)) != 0)) {
#else
                        if (*(u32 *)(zoid->head_coobj + CO_OFF(0x18)) != 0 || *(u32 *)(zoid->neck_coobj + CO_OFF(0x18)) != 0) {
#endif
                            zoid->ground_turn = 15;
                        }
                        if (zoid->ground_turn != 0) {
                            zoid->ground_turn = 15;
                        }
                    }
                    if (end == 0) {
                        return;
                    }
                }
                if (state == 2 || state == 3 || end != 0) {
                    next = 3;
                    if (state == 4) {
                        next = 4;
                        if (kind == 2) {
#ifdef ZOIDS_PORT64
                            if (vs3) zdChgNormal(zoid);
                            else
#endif
                            ZoidSetAnim(zoid, 1);
                        }
                    } else if (kind == 2) {
                        ZoidSetAnim(zoid, anim + next);
#ifdef ZOIDS_PORT64
                        if (vs3) zdChgAction_vs3(zoid);
#endif
                    }
                    if (next == 3) {
                        mount->state = 4;
                    } else {
                        mount->state = 0;
                        state = 0;
                    }
                }
            }
        }
        if (cur == 19 && zoid->mount_has_weapon[19] == 0) {
            off = 0;
            for (i = 0; i < 10; i++) {
                if (zdWeaponWpOFF(zoid, &zoid->weapon_mounts[i])) {
                    off = 1;
                }
            }
            if (off != 0) {
                return;
            }
        }
        if (zdWeaponWpOFF(zoid, mount) != 0) {
            return;
        }
        if (state != 0) {
            return;
        }
        if (cur == 19) {
#ifdef ZOIDS_PORT64
            if (vs3 && zoid->ground_turn != 0) zoid->ground_turn = 1;
#endif
            zoid->face_lock = 0;
            zoid->requested_action = 0;
        }
        zoid->weapon_mount = want;
        mount->state = 0;
        return;
    }
    zdSearchSight(zoid, zoid->weapon_mount);
    if (cur == 19 && zoid->mount_has_weapon[19] == 0) {
        for (i = 0; i < 10; i++) {
            zdSearchSight(zoid, i);
        }
    }
    if (kind == 2) {
        mode = zoid->current_animation;
        if (mode == 2) {
            mode = 1;
        }
        if (mode >= 77 && mode <= 157) {
            mode = 1;
        }
        if (state == 0) {
            if (mode != 1 || zoid->field_1C90[2] > 0.1 || zoid->field_1C90[0] > 0.1) {
                return;
            }
        }
        zoid->field_1374 = 1;
        if (zoid->requested_action == 13) {
            zoid->requested_action = 0;
        }
        if (zoid->requested_action >= 23 && zoid->requested_action <= 26) {
            zoid->requested_action = 0;
        }
        if (zoid->requested_action == 2) {
            zoid->requested_action = 0;
        }
    }
    ret = zdWeaponWpON(zoid, mount);
    if (cur == 19 && zoid->mount_has_weapon[19] == 0) {
        for (i = 0; i < 10; i++) {
            zdWeaponWpON(zoid, &zoid->weapon_mounts[i]);
        }
    }
    if (target == 0 && mount->state < 2) {
        mount->state = 2;
        return;
    }
    if (state == 2) {
        if (type == 3 || type == 4) {
            s32 off2;

            off2 = 0;
            if (zoid->jump_phase != 0) {
                off2 = 1;
            }
            if (zoid->action == 26) {
                off2 = 1;
            }
            if (zoid->action == 25) {
                off2 = 1;
            }
            if (zoid->action == 23) {
                off2 = 1;
            }
            if (zoid->action == 24) {
                off2 = 1;
            }
            if (off2 != 0) {
                return;
            }
        }
        if (cur == 19) {
            if (zoid->super_attack_input == 0) {
                if (ret != 0) {
                    return;
                }
                zoid->super_attack_cooldown = 600;
                zdWeaponFire1(zoid);
                mount->state = 3;
                zdVoiceScG(zoid, 6);
                return;
            }
            zdWeaponFireOFF(zoid);
        }
    }
    if (state == 3 || state == 5) {
        if (target != 0) {
            anim_num = zdGetAnimNum(zoid, target);
            if (kind == 2) {
                anim_num = zoid->current_animation;
            }
            if (anim_num != anim + 2) {
                if (kind == 2) {
                    ZoidSetAnim(zoid, anim + 2);
                }
                return;
            }
        }
        if (state == 3) {
            if (cur == 19) {
                zoid->selected_weapon_mount = -1;
            }
            if (kind == 2) {
#ifdef ZOIDS_PORT64
                if (vs3 ? zdCoFlag_vs3(zoid, info[cur == 19 ? 0x711 : 0x713]) != 0 :
                    (*(u32 *)(zoid->head_coobj + CO_OFF(0x18)) != 0 || *(u32 *)(zoid->neck_coobj + CO_OFF(0x18)) != 0)) {
#else
                if (*(u32 *)(zoid->head_coobj + CO_OFF(0x18)) != 0 || *(u32 *)(zoid->neck_coobj + CO_OFF(0x18)) != 0) {
#endif
                    zoid->ground_turn = 15;
                }
            }
            if (zoid->ai != 0 && *(s32 *)((u8 *)zoid->ai + 0x40) != 0 && state == 3 && zoid->animation_looped != 0) {
                mount->state = 4;
            }
            return;
        }
        end = 0;
        if (kind == 2) {
            end = zoid->animation_looped;
        }
        if (end != 0) {
            mount->state = 6;
        }
    }
    if (mount->state == 6) {
        if (kind == 2) {
            ZoidSetAnim(zoid, anim + 1);
        }
        mount->state = 2;
        state = 2;
    }
    kind = ((s32 (*)[7])wpTbl)[type][state];
    if (state < 2 || state == 4) {
        end = 0;
        if (kind == 2) {
            end = zoid->animation_looped;
        }
        if (end != 0 || state == 0) {
            if (kind == 2) {
                ZoidSetAnim(zoid, anim + state);
            }
            mount->state++;
            if (state == 0) {
                mount->state = 1;
            }
            if (state == 1) {
                mount->state = 2;
            }
        }
        return;
    }
    mount->state = 2;
}

void zdWeaponActLoop(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { zdWeaponActLoop_vs3(zoid); return; }
#endif
    zdWeaponActLoop_impl(zoid, false);
}

void zdOptionUseOnOff1(ZoidState *zoid, s32 on)
{
    zdWp1Slider(zoid, 0xb, on);
    zdWeaponForceFireOnOff_(zoid, WEAPON_MOUNT_SHIELD, on);
}

void zdOptionUseOnOff2(ZoidState *zoid, s32 on)
{
    zoid->booster_on = on;
    zdWp1Slider(zoid, 0xC, on);
    zdWeaponForceFireOnOff_(zoid, WEAPON_MOUNT_BOOSTER, on);
}

void zdOptionUse3(ZoidState *zoid)
{
    zoid->option_active = 1;
}

void zdOptionUse4(ZoidState *zoid)
{
    zdWeaponForceFire1_(zoid, WEAPON_MOUNT_SMOKE_MINE);
}

void zdOptionUse5(ZoidState *zoid)
{
    zdWeaponForceFire1_(zoid, WEAPON_MOUNT_SMOKE_MINE);
}

void zdOptionUse(ZoidState *zoid)
{
    if (zoid->option_type == ZOID_OPTION_CAMOUFLAGE)
        zdOptionUse3(zoid);
    if (zoid->option_type == ZOID_OPTION_SMOKE)
        zdOptionUse4(zoid);
    if (zoid->option_type == ZOID_OPTION_MINE)
        zdOptionUse5(zoid);
}
extern void zdOptionUseOnOff1(ZoidState *zoid, s32 on);
extern void zdOptionUseOnOff2(ZoidState *zoid, s32 on);

void zdOptionUseOnOff(ZoidState *zoid, s32 on)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { zdOptionUseOnOff_vs3(zoid, on); return; }
#endif
    if (zoid->option_type == 1)
        zdOptionUseOnOff1(zoid, on);
    if (zoid->option_type == 2)
        zdOptionUseOnOff2(zoid, on);
}

void zdOptionUseOK(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { zdOptionUseOK_vs3(zoid); return; }
#endif
    s32 motion = zoid->current_animation;
    switch (zoid->option_type) {
    case 1:
        if (motion == 7) {
            zoid->option_use_state = 0;
        }
        break;
    }
}
extern void zdOptionUseOK(ZoidState *zoid);
extern void zdOptionUse(ZoidState *zoid);
extern void zdOptionUseOnOff(ZoidState *zoid, s32 on);

void zdOptionLoop(ZoidState *zoid)
{
    void *ai;
    s32 add;

    ai = zoid->ai;
    zoid->option_active = 0;
    if (zoid->option_energy_max == 0)
        return;
    if (zoid->super_attack_input != 0)
        zoid->option_use_state = 0;
    if (zoid->option_energy < 0)
        zoid->option_energy = 0;
    zdOptionUseOK(zoid);
    if (ai != 0 && *(s32 *)((u8 *)ai + 0x94) != 0)
        zoid->option_use_state = 1;
    if (zoid->death_started != 0)
        zoid->option_use_state = 0;
    if (zoid->option_use_state != 0) {
        if (zoid->option_energy == 0)
            zoid->option_use_state = 0;
        if (zoid->option_use_previous == 0 && zoid->option_energy_max != zoid->option_energy)
            zoid->option_use_state = 0;
        if (zoid->option_use_state == 0 && ai != 0 && *(s32 *)((u8 *)ai + 0x94) != 0)
            *(s32 *)((u8 *)ai + 0x94) = 0;
    }
    if (zoid->option_use_state != 0) {
        if (zoid->option_use_previous != 0)
            zoid->option_energy -= zoid->option_hold_cost;
        else
            zoid->option_energy -= zoid->option_start_cost;
        zdOptionUse(zoid);
    } else {
        add = zoid->option_recharge;
        if (*(s32 *)((u8 *)zoid + ZS_0180) != 0 && *(s32 *)((u8 *)zoid + ZS_017C) == 0)
            add /= 2;
        if (add == 0 && zoid->option_recharge != 0)
            add = 1;
        zoid->option_energy += add;
        if (zoid->option_energy >= zoid->option_energy_max)
            zoid->option_energy = zoid->option_energy_max;
    }
    zdOptionUseOnOff(zoid, zoid->option_use_state);
    zoid->option_use_previous = zoid->option_use_state;
}

#define Zoid ((ZoidState *)Zoid)
void zdLockOnOff(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { zdLockOnOff_vs3(zoid); return; }
#endif
    s32 index;
    ZoidState *target;

    if (zoid == 0) {
        return;
    }
    if (zoid->joint == 0) {
        return;
    }
    if (zoid->death_started != 0) {
        return;
    }
    if (zoid->target_pending == 0) {
        zoid->target_slot = 0;
    } else {
        index = zoid->target_slot;
        if (index < 0 || index >= 16) {
            index = -1;
        }
        if (index != -1) {
            target = &Zoid[index];
            if (target->lock_frames > 60) {
                index = -1;
            }
        }
        if (index == -1) {
            zoid->target_slot = 0;
            zoid->target_pending = 0;
        }
    }
}
#undef Zoid
extern void zdLockOnOff(ZoidState *zoid);
extern s32 zdWeaponNow(ZoidState *zoid);
extern void zdWeaponActLoop(ZoidState *zoid);
extern void zdOptionLoop(ZoidState *zoid);

#define Zoid ((ZoidState *)Zoid)
void ZoidWeaponActLoop(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidWeaponActLoop_vs3(); return; }
#endif
    s32 i;
    ZoidState *zoid;
    s32 weapon_available;

    for (i = 0; i < 16; i++) {
        zoid = &Zoid[i];
        if (zoid->joint != 0) {
            zdLockOnOff(zoid);
            zdWeaponNow(zoid);
            zdWeaponActLoop(zoid);
            zdOptionLoop(zoid);
            zdSmokeRecv(zoid);
#ifdef ZOIDS_PORT64
            if (PORT_IS_VS3) {
                ZoidVs3Ext *ext = zoid_vs3(zoid);
                ext->flight_mode_170 = ext->option6_16c != 0 ||
                    (zoid->anim_data != 0 && *(s32 *)((u8 *)zoid->anim_data + 0xF8) == 3);
            }
#endif
            if (zoid->weapon_mount != -1) {
                weapon_available = 1;
            }
        }
    }
}
#undef Zoid
void zdAtack1(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { zdAtack1_vs3(zoid); return; }
#endif
    if (zoid == (void *)0) return;
    if (zoid->joint == (void *)0) return;
    zoid->requested_action = 13;
}

}
