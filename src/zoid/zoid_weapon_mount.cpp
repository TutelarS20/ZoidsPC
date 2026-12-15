extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "zoid_internal.h"
#include "game_mode.h"
#undef lit_485
#define lit_485 "jobj.h"
#undef lit_486
#define lit_486 "jobj"

s32 zdWeaponWpON(ZoidState *zoid, WeaponMount *mount)
{
    WeaponMountEntry *entry;
    s32 count;
    s32 i;
    register s32 weapon;
    register s32 animation;
    register s32 next;
    s32 slot;
    WeaponSlot *weaponSlot;

    if (mount->active == 0) {
        return 0;
    }
    count = 0;
    for (i = 0; i < 4; i++) {
        entry = &mount->entries[i];
        if (entry->active == 0) {
            continue;
        }
        slot = entry->slot;
        if (slot == -1) {
            entry->active = 0;
            continue;
        }
        weaponSlot = &zoid->weapon_slots[slot];
        weapon = weaponSlot->weapon;
        if (weapon == -1) {
            continue;
        }
        if (sWeaponEndF(weapon) != 0) {
            animation = sWeaponGetAnim(weapon);
            if (animation == 1) {
                sWeaponStopOFF(weapon);
                sWeaponLoopON(weapon);
                continue;
            }
            if (animation == 0) {
                next = 1;
            } else {
                next = 0;
            }
            if (animation == 2) {
                if (sWeaponStopF(weapon) == 0) {
                    continue;
                }
                next = 1;
            }
            sWeaponSetAnim(weapon, next);
        }
        count++;
    }
    return count;
}

s32 zdWeaponWpOFF(ZoidState *zoid, WeaponMount *mount)
{
    WeaponMountEntry *entry;
    s32 count;
    s32 i;
    s32 weapon;
    s32 animation;
    s32 slot;
    s32 next;
    WeaponSlot *weaponSlot;

    if (mount->active == 0) {
        return 0;
    }
    count = 0;
    for (i = 0; i < 4; i++) {
        entry = &mount->entries[i];
        if (entry->active == 0) {
            continue;
        }
        slot = entry->slot;
        if (slot == -1) {
            entry->active = 0;
            continue;
        }
        weaponSlot = &zoid->weapon_slots[slot];
        weapon = weaponSlot->weapon;
        if (weapon == -1) {
            continue;
        }
        sWeaponStopOFF(weapon);
        animation = sWeaponGetAnim(weapon);
        if (animation == 4) {
            continue;
        }
        sWeaponLoopON(weapon);
        if (sWeaponEndF(weapon) != 0) {
            animation = sWeaponGetAnim(weapon);
            if (animation == 4) {
                continue;
            }
            if (animation == 3) {
                next = 4;
            } else {
                next = 3;
            }
            sWeaponSetAnim(weapon, next);
        }
        count++;
    }
    return count;
}

s32 zdWeaponWpForceOFF(ZoidState *zoid, WeaponMount *mount)
{
    s32 weapon;
    WeaponMountEntry *entry;
    s32 i;
    s32 slot;
    s32 animation;
    WeaponSlot *weaponSlot;
    s32 count;

    if (mount->active == 0) {
        return 0;
    }
    count = 0;
    for (i = 0; i < 4; i++) {
        entry = &mount->entries[i];
        if (entry->active == 0) {
            continue;
        }
        slot = entry->slot;
        if (slot == -1) {
            entry->active = 0;
            continue;
        }
        weaponSlot = &zoid->weapon_slots[slot];
        weapon = weaponSlot->weapon;
        if (weapon == -1) {
            continue;
        }
        sWeaponStopOFF(weapon);
        animation = sWeaponGetAnim(weapon);
        if (animation == 4) {
            continue;
        }
        switch (animation) {
        case 0:
        case 1:
        case 2:
            sWeaponSetAnim(weapon, 4);
            break;
        case 3:
            sWeaponLoopON(weapon);
            if (sWeaponEndF(weapon) != 0) {
                sWeaponSetAnim(weapon, 4);
            }
            break;
        }
        count++;
    }
    return count;
}
#define Zoid ((ZoidState *)Zoid)
extern void sWeaponSearchSight(Weapon3 *weapon);

void zdSearchSight(ZoidState *zoid, s32 index)
{
    s32 slot;
    s32 weapon;
    WeaponSlot *weapon_slot;
    WeaponMount *mount;
    s32 i;
    WeaponMountEntry *entry;
    Weapon3 *state;

    if (zoid != (void *)0 && zoid->joint != (void *)0 && index != -1) {
        mount = &zoid->weapon_mounts[index];
        if (mount->active != 0) {
            for (i = 0; i < 4; i++) {
                entry = &mount->entries[i];
                if (entry->active != 0) {
                    slot = entry->slot;
                    if (slot != -1) {
                        weapon_slot = &zoid->weapon_slots[slot];
                        weapon = weapon_slot->weapon;
                        if (weapon != -1) {
                            state = &sWeapon[weapon];
                            if (state->bullet_kind == 1) {
                                sWeaponSearchSight(state);
                            }
                        }
                    }
                }
            }
        }
    }
}
#undef Zoid
void *zdWeaponScope(ZoidState *zoid, s32 index, HSD_JObj **barrel)
{
    WeaponMount *mount;
    s32 i;
    s32 slot;
    s32 weapon;
    WeaponMountEntry *entry;
    Weapon3 *state;
    WeaponSlot *weapon_slot;

    if (barrel)
        *barrel = nullptr;
    if (zoid == 0) {
        return 0;
    }
    if (zoid->joint == 0) {
        return 0;
    }
    if (index == -1) {
        return 0;
    }
    mount = &zoid->weapon_mounts[index];
    if (mount->active == 0) {
        return 0;
    }
    for (i = 0; i < 4; i++) {
        entry = &mount->entries[i];
        if (entry->active == 0) {
            continue;
        }
        slot = entry->slot;
        if (slot == -1) {
            continue;
        }
        weapon_slot = &zoid->weapon_slots[slot];
        weapon = weapon_slot->weapon;
        if (weapon == -1) {
            continue;
        }
        state = &sWeapon[weapon];
        if (barrel && (state->scope || !*barrel)) {
            // The sight needs the muzzle transform between shots too, when the
            // firing animation can hide the joint by setting its scale to zero.
            HSD_JObj *first_barrel = nullptr;
            for (HSD_JObj *candidate : state->barrels) {
                if (!candidate)
                    continue;
                if (!first_barrel)
                    first_barrel = candidate;
                if (HSD_JObjGetScaleX(candidate) >= 1.0f) {
                    first_barrel = candidate;
                    break;
                }
            }
            *barrel = first_barrel;
        }
        if (state->scope != 0) {
            return (void *)state->scope;
        }
    }
    return 0;
}
typedef struct SliderEntry {
    u16 range;
    u8 joint;
    u8 type;
    s16 min;
    s16 max;
    u8 pad[8];
} SliderEntry;

#pragma push
#pragma dont_inline off
static inline void wpSetScaleX(HSD_JObj *jobj, f32 value)
{
    jobj ? (void)0 : __assert(lit_485, 805, lit_486);
    jobj->scale.x = value;
    if (!(jobj->flags & 0x02000000)) {
        if (jobj != 0 && !HSD_JObjMtxIsDirty(jobj)) {
            HSD_JObjSetMtxDirtySub(jobj);
        }
    }
}

static inline void wpSetScaleY(HSD_JObj *jobj, f32 value)
{
    jobj ? (void)0 : __assert(lit_485, 819, lit_486);
    jobj->scale.y = value;
    if (!(jobj->flags & 0x02000000)) {
        if (jobj != 0 && !HSD_JObjMtxIsDirty(jobj)) {
            HSD_JObjSetMtxDirtySub(jobj);
        }
    }
}

static inline void wpSetScaleZ(HSD_JObj *jobj, f32 value)
{
    jobj ? (void)0 : __assert(lit_485, 833, lit_486);
    jobj->scale.z = value;
    if (!(jobj->flags & 0x02000000)) {
        if (jobj != 0 && !HSD_JObjMtxIsDirty(jobj)) {
            HSD_JObjSetMtxDirtySub(jobj);
        }
    }
}

s32 zdWp1SliderN(ZoidState *zoid, s32 index, s32 value)
{
    HSD_JObj *jobj;
    s32 joint_index;
    s32 type;
    s32 range;
    f32 min;
    f32 max;
    f32 result;

    if (zoid == 0) {
        return 0;
    }
    if (zoid->slider_positions[index] == value) {
        return 0;
    }
    zoid->slider_positions[index] = value;
    if (zoid->joint == 0) {
        return 0;
    }
    if (zoid->slider_info == 0) {
        return 0;
    }
    joint_index = (s8)((SliderEntry *)zoid->slider_info)[index].joint;
    type = (s8)((SliderEntry *)zoid->slider_info)[index].type;
    if (joint_index == 0) {
        return 0;
    }
    jobj = zoid->spik_joints[joint_index - 1];
    if (jobj == 0) {
        ((SliderEntry *)zoid->slider_info)[index].joint = 0;
        return 0;
    }
    if (index) {
        (void)0;
    }
    range = ((SliderEntry *)zoid->slider_info)[0].range;
    if (range == 0) {
        return 0;
    }
    range = range;
    min = ((SliderEntry *)zoid->slider_info)[index].min;
    max = ((SliderEntry *)zoid->slider_info)[index].max;
    result = min + (max - min) * (f32)value / (f32)range;
    if (type <= 2) {
        result = 2.0 * (3.1415926 * result) / 360.0;
    }
    switch (type) {
    case 0:
        HSD_JObjSetRotationX(jobj, result);
        break;
    case 1:
        HSD_JObjSetRotationY(jobj, result);
        break;
    case 2:
        HSD_JObjSetRotationZ(jobj, result);
        break;
    case 3:
        wpSetScaleX(jobj, result);
        break;
    case 4:
        wpSetScaleY(jobj, result);
        break;
    case 5:
        wpSetScaleZ(jobj, result);
        break;
    }
    return 0;
}
#pragma pop

s32 zdWp1Slider(ZoidState *zoid, s32 index, s32 flag)
{
    s32 value;
    s32 count;

    if (zoid == 0) {
        return 0;
    }
    if (zoid->joint == 0) {
        return 0;
    }
    if (zoid->slider_info == 0) {
        return 0;
    }
    count = zoid->slider_info[0];
    if (count == 0) {
        return 0;
    }
    value = zoid->slider_positions[index];
    if (flag != 0) {
        if (value == count) {
            return 0;
        }
        value += 1;
        if (value > count) {
            value = count;
        }
    } else {
        if (value == 0) {
            return 0;
        }
        value -= 1;
        if (value < 0) {
            value = 0;
        }
    }
    zdWp1SliderN(zoid, index, value);
    return 1;
}

s32 zdWpSlider(ZoidState *zoid, s32 slot)
{
    s32 i;
    s32 target;
    s32 changed;

    if (zoid == 0) {
        return 0;
    }
    if (zoid->joint == 0) {
        return 0;
    }
    target = slot + 1;
    if (slot == -1) {
        target = -1;
    }
    if (slot == 0x13) {
        target = 0;
    }
    changed = 0;
    for (i = 0; i < 11; i++) {
        if (i != target) {
            if (zdWp1Slider(zoid, i, 0) != 0) {
                changed = 1;
            }
        }
    }
    if (changed != 0) {
        return 1;
    }
    if (target == -1) {
        return 0;
    }
    if (zdWp1Slider(zoid, target, 1) != 0) {
        return 1;
    }
    return 0;
}
extern s32 zdWpSlider(ZoidState *zoid, s32 mount);
extern s32 zdWeaponWpForceOFF(ZoidState *zoid, WeaponMount *mount);

s32 zdWeaponNow(ZoidState *zoid)
{
    s32 count;
    s32 i;
    s32 j;
    WeaponMount *mount;
    WeaponMountEntry *entry;

    if (zoid == (void *)0)
        return 0;
    if (zoid->joint == (void *)0)
        return 0;
    if (zoid->death_started != 0)
        return 0;
    if (zoid->selected_weapon_mount == WEAPON_MOUNT_SUPER_ATTACK)
        return 0;
    if (zoid->selected_weapon_mount == -1)
        return 0;
    if (zoid->selected_weapon_mount > 9)
        zoid->selected_weapon_mount = 0;
    count = 0;
    for (i = 0; i < 10; i++) {
        mount = &zoid->weapon_mounts[i];
        if (mount->active == 0)
            continue;
        for (j = 0; j < 4; j++) {
            entry = &mount->entries[j];
            if (entry->active != 0) {
                if (entry->slot != -1)
                    break;
                entry->active = 0;
            }
        }
        if (j == 4)
            mount->active = 0;
        else
            count++;
    }
    zoid->weapon_mount_count = count;
    if (count == 0)
        return 1;
    if (zoid->weapon_mounts[zoid->selected_weapon_mount].active != 0)
        return 1;
    zoid->selected_weapon_mount++;
    if (zoid->selected_weapon_mount > 9)
        zoid->selected_weapon_mount = 0;
    return 0;
}
#define Zoid ((ZoidState *)Zoid)

s32 zdWeaponChg0(ZoidState *zoid)
{
    WeaponMountEntry *entry;
    s32 j;
    WeaponMount *mount;
    s32 i;
    s32 count;

    if (zoid == (void *)0) {
        return 0;
    }
    if (zoid->joint == (void *)0) {
        return 0;
    }
    if (zoid->death_started != 0) {
        return 0;
    }
    count = 0;
    for (i = 0; i < 10; i++) {
        mount = &zoid->weapon_mounts[i];
        if (mount->active != 0) {
            for (j = 0; j < 4; j++) {
                entry = &mount->entries[j];
                if (entry->active != 0) {
                    if (entry->slot == -1) {
                        entry->active = 0;
                    } else {
                        break;
                    }
                }
            }
            if (j == 4) {
                mount->active = 0;
            } else {
                count++;
            }
        }
    }
    zoid->weapon_mount_count = count;
    return count;
}
#undef Zoid
#include "game_mode.h"

extern s32 zdWeaponChg0(ZoidState *zoid);
extern void camSe(void *camera, s32 id, Vec3 *position);
extern void zdWeaponSightClearAll(ZoidState *zoid);

void zdWeaponChg(ZoidState *zoid)
{
    s32 index;
    s32 prev;
    s32 play;

    if (zoid == (void *)0)
        return;
    if (zoid->joint == (void *)0)
        return;
    if (zoid->death_started != 0)
        return;
    prev = zoid->weapon_mount;
    zoid->weapon_mount_count = zdWeaponChg0(zoid);
    if (zoid->weapon_mount_count < 1)
        return;
    if (zoid->weapon_mount_count > 0) {
        for (index = 0; index < 10; index++) {
            zoid->selected_weapon_mount++;
            if (zoid->selected_weapon_mount > 9)
                zoid->selected_weapon_mount = 0;
            if (zoid->weapon_mounts[zoid->selected_weapon_mount].active != 0)
                break;
        }
    }
    if (zoid->selected_weapon_mount == -1)
        return;
    if (prev == zoid->selected_weapon_mount) {
        if (zoid->ai_active != 0)
            return;
        if (zoid->weapon_mount_count > 1)
            return;
        zoid->selected_weapon_mount = -1;
    }
    play = 1;
    if (GameMode.game_type == 9)
        play = 0;
    if (zoid->camera == 0)
        play = 0;
    if (zoid->ai != 0 && zoid->ai_active != 0)
        play = 0;
    if (play != 0)
        camSe(zoid->camera, 0x5b, (Vec3 *)&zoid->position);
    zdWeaponSightClearAll(zoid);
}
#define Zoid ((ZoidState *)Zoid)

void zdWeaponChgSlot(ZoidState *zoid, s32 slot)
{
    s32 i;

    if (zoid != (void *)0 && zoid->joint != (void *)0 && zoid->death_started == 0) {
        zoid->weapon_mount_count = zdWeaponChg0(zoid);
        if (zoid->weapon_mount_count >= 1 && zoid->weapon_mount_count > 0) {
            zoid->selected_weapon_mount = slot;
            if (slot != -1) {
                for (i = 0; i < 10; i++) {
                    if (zoid->selected_weapon_mount > 9) {
                        zoid->selected_weapon_mount = 0;
                    }
                    if (*(s32 *)&zoid->weapon_mounts[zoid->selected_weapon_mount] != 0) {
                        break;
                    }
                    zoid->selected_weapon_mount = zoid->selected_weapon_mount + 1;
                }
            }
        }
    }
}
#undef Zoid

s32 zdWeaponColor(ZoidState *zoid, s32 slot, s32 color)
{
    if (zoid == 0) {
        return 0;
    }
    if (zoid->joint == 0) {
        return 0;
    }
    if (slot < 0) {
        return 0;
    }
    if (slot >= 30) {
        return 0;
    }
    if (sWeaponColor(zoid->weapon_slots[slot].weapon, color, 0) == 0) {
        return 0;
    }
    return 1;
}

}
