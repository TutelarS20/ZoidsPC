extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "zoid_internal.h"
#include "game_mode.h"
#include "ground_collision.h"

extern void sWeaponSearchSightClear(Weapon3 *weapon);

void zdWeaponSightClear(ZoidState *zoid, s32 selected)
{
    WeaponMount *mount;
    WeaponMountEntry *entry;
    WeaponSlot *weapon_slot;
    s32 index;
    s32 slot;
    s32 weapon;

    if (zoid != 0 && zoid->joint != 0 && selected != -1) {
        mount = &zoid->weapon_mounts[selected];
        if (mount->active != 0) {
            for (index = 0; index < 4; index++) {
                entry = &mount->entries[index];
                if (entry->active != 0) {
                    slot = entry->slot;
                    if (slot != -1) {
                        weapon_slot = &zoid->weapon_slots[slot];
                        weapon = weapon_slot->weapon;
                        sWeaponSearchSightClear(&sWeapon[weapon]);
                    }
                }
            }
        }
    }
}

void zdWeaponSightClearAll(ZoidState *zoid)
{
    s32 i;
    for (i = 0; i < 20; i++) {
        zdWeaponSightClear(zoid, i);
    }
}
extern void zdWeaponSightClearAll(ZoidState *zoid);

#define Zoid ((ZoidState *)Zoid)

void ZoidSearchNextTarget(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidSearchNextTarget_vs3(zoid); return; }
#endif
    ZoidState *other;
    s32 group;
    s32 index;
    s32 i;

    if (zoid == (void *)0) {
        return;
    }
    if (zoid->joint == (void *)0) {
        return;
    }
    if (zoid->death_started != 0) {
        return;
    }
    group = zoid->slot;
    index = zoid->target_slot;
    for (i = 0; i < 16; i++) {
        index++;
        if (index >= 16) {
            index = 0;
        }
        if (index < 0) {
            index = 0;
        }
        other = &Zoid[index];
        if (other == (void *)0) {
            continue;
        }
        if (other->joint == (void *)0) {
            continue;
        }
        if (group == other->slot) {
            continue;
        }
        if (other->death_started != 0) {
            continue;
        }
        if (other->stel_state == 2) {
            continue;
        }
        if (zoid->target_visibility[index] == 0) {
            continue;
        }
        if (zoid->search_range < zoid->distances[index]) {
            continue;
        }
        zoid->target_slot = index;
        zoid->target_pending = 1;
        zdWeaponSightClearAll(zoid);
        return;
    }
    zoid->target_pending = 0;
}
#undef Zoid
#define Zoid ((ZoidState *)Zoid)

void ZoidTargetSet(ZoidState *zoid, s32 index)
{
    ZoidState *target;
    s32 slot;
    s32 target_slot;

    if (zoid != (void *)0 && zoid->joint != (void *)0 && index >= 0 && index < 16) {
        target = &Zoid[index];
        if (target->joint != (void *)0 && target->stel_state != ZOID_STEL_ON &&
            zoid->target_visibility[index] != 0 &&
            !(zoid->search_range < zoid->distances[index])) {
            slot = zoid->slot;
            target_slot = target->slot;
            if (slot != target_slot) {
                zoid->target_slot = index;
                zoid->target_pending = 1;
            }
        }
    }
}
#undef Zoid
#define Zoid ((ZoidState *)Zoid)

#pragma push
#pragma dont_inline off
void zdLen(s32 a, s32 b)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { zdLen_vs3(a, b); return; }
#endif
    s32 k;
    f32 len = 0.0f;
    f32 diff;

    if (a != b) {
        for (k = 0; k < 3; k++) {
            diff = Zoid[a].joint->matrix[k][3] - Zoid[b].joint->matrix[k][3];
            len += diff * diff;
        }
        len = sjSqrtf(len);
    }
    Zoid[a].distances[b] = len;
    Zoid[b].distances[a] = len;
}
#pragma pop
#undef Zoid
typedef struct ZoidDataA {
    u8 reserved_000[0x34];
    u8 us_pad_0034[0x14];
    u8 reserved_000_us[0x6B2 - 0x34];
    s16 attack_ranges[12];
    s16 attack_angles_a[12];
    s16 attack_angles[12];
    u8 reserved_6FA[0x7E8 - 0x6FA];
} ZoidDataA;
extern f32 ZoidCalcAngle(ZoidState *zoid, Vec3 *target);
#define Zoid ((ZoidState *)Zoid)

#pragma push
#pragma dont_inline off
#pragma auto_inline off
void zdAtk(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { zdAtk_vs3(zoid); return; }
#endif
    ZoidState *target;
    s32 attack;
    s32 index;
    f32 range;
    f32 half_angle;
    f32 other_angle;
    f32 angle;

    if (zoid != (void *)0 && zoid->joint != (void *)0) {
        attack = 0;
        if (zoid->action == 13) attack = 0;
        if (zoid->action == 14) attack = 1;
        if (zoid->action == 15) attack = 2;
        if (zoid->action == 16) attack = 3;
        if (zoid->action == 17) attack = 4;
        if (zoid->action == 18) attack = 5;
        if (zoid->action == 19) attack = 6;
        if (zoid->action == 20) attack = 7;
        if (zoid->action == 21) attack = 8;
        if (zoid->action == 22) attack = 9;
        range = ((ZoidDataA *)Tea_zoiddat)[zoid->type].attack_ranges[attack];
        other_angle = 2.0 * (3.1415926 * (f32)((ZoidDataA *)Tea_zoiddat)[zoid->type].attack_angles_a[attack]) / 360.0;
        half_angle = 2.0 * (3.1415926 * (f32)((ZoidDataA *)Tea_zoiddat)[zoid->type].attack_angles[attack]) / 360.0 / 2.0;
        for (index = 0; index < 16; index++) {
            target = &Zoid[index];
            zoid->attack_in_range[index] = 0;
            if (target->joint != (void *)0 && target->death_started == 0 &&
                (u32)target->slot != (u32)zoid->slot && !(range < zoid->distances[index])) {
                angle = ZoidCalcAngle(zoid, (Vec3 *)target->position);
                if (angle != 100.0f) {
                    if (!(absf(angle) > half_angle))
                        zoid->attack_in_range[index] = 1;
                }
            }
        }
    }
}
#pragma pop
#undef Zoid
#define Zoid ((ZoidState *)Zoid)

void ZoidLen(void)
{
    s32 i;
    s32 j;
    ZoidState *zoid;
    ZoidState *other;
    f32 angle;

    for (i = 0; i < 16; i++) {
        if (Zoid[i].joint != (void *)0) {
            for (j = i; j < 16; j++) {
                if (Zoid[j].joint != (void *)0) {
                    zdLen(i, j);
                }
            }
        }
    }
    for (i = 0; i < 16; i++) {
        zoid = &Zoid[i];
        if (zoid->joint != (void *)0) {
            zdAtk(zoid);
            for (j = 0; j < 16; j++) {
                other = &Zoid[j];
                if (i != j && other->joint != (void *)0) {
                    angle = ZoidCalcAngle(zoid, (Vec3 *)other->position);
                    if (angle != 100.0) {
                        zoid->target_angles[j] = angle;
                    }
                }
            }
        }
    }
}
#undef Zoid

namespace { extern const f32 lit_6311[1]; extern const f32 lit_6316[1]; }
extern f32 sColPtAll(Vec3 *start, Vec3 *end, GroundMask *mask);

s32 zdFaceAtk(ZoidState *zoid, f32 distance, f32 offset)
{
    Vec3 origin;
    Vec3 target;
    Vec3 start;
    f32 angle;
    HSD_JObj *joint;
    s32 i;
    f32 res;
    f32 two = 2.0f;
    f32 sine_angle;
    f32 t1;
    f32 t2;
    f32 t3;

    joint = 0;
    if (joint == 0) {
        joint = *(HSD_JObj **)zoid->head_coobj;
    }
    if (joint == 0) {
        joint = *(HSD_JObj **)zoid->neck_coobj;
    }
    if (joint == 0) {
        joint = *(HSD_JObj **)zoid->bust_coobj;
    }
    if (joint == 0) {
        joint = *(HSD_JObj **)zoid->hip_coobj;
    }
    if (joint == 0) {
        joint = (HSD_JObj *)zoid->camera_joint;
    }
    if (joint == 0) {
        joint = zoid->joint->child;
    }
    if (joint == 0) {
        return 0;
    }
    for (i = 0; i < 3; i++) {
        ((f32 *)&origin)[i] = joint->matrix[i][3];
        ((f32 *)&target)[i] = ((f32 *)&origin)[i];
        ((f32 *)&start)[i] = ((f32 *)&origin)[i];
    }
    angle = zoid->heading + offset;
    angLimit(&angle);
    sine_angle = angle;
    target.x += distance * sinf(sine_angle);
    t1 = angle;
    target.z += distance * cosf(t1);
    t2 = angle;
    start.x -= two * sinf(t2);
    t3 = angle;
    start.z -= two * cosf(t3);
    target.y += distance / 2.0f;
    {
        GroundMask mask2;
        /* BL's _6311 is the byte mask 1f 00 00 00, not a float.
           Reinterpreting its float value reverses the bytes on little-endian hosts,
           leaving all three material-selection bytes zero. */
        GroundMask mask = {{0x1f, 0, 0, 0}};

        mask2 = mask;
        res = sColPtAll(&start, &target, &mask2);
        AI_TRACE("[ai probe] z=%d d=%.1f off=%.3f start=(%.1f,%.1f,%.1f) end=(%.1f,%.1f,%.1f) mask=%02x,%02x,%02x,%02x all=%.3f\n",
                 (int)(zoid - (ZoidState *)Zoid), distance, offset, start.x, start.y, start.z,
                 target.x, target.y, target.z, mask.bits[0], mask.bits[1], mask.bits[2], mask.bits[3], res);
    }
    if (lit_4347[0] != res) {
        return 1;
    }
    {
        GroundMask mask2;
        GroundMask mask = {{0x1f, 0, 0, 0}};

        mask2 = mask;
        res = sColPt(&target, &start, &mask2);
        AI_TRACE("[ai probe reverse] z=%d result=%.3f\n", (int)(zoid - (ZoidState *)Zoid), res);
    }
    if (lit_4347[0] != res) {
        return 1;
    }
    return 0;
}
namespace { extern const f32 lit_6343[1]; extern const f32 lit_6352[1]; }

f32 zdFreeLen(ZoidState *zoid, f32 length, f32 offset)
{
    Vec3 b;
    Vec3 a;
    f32 ang;
    GroundMask copy;
    HSD_JObj *joint;
    f32 sine_angle;
    f32 angle;
    s32 i;
    f32 r;

    joint = *(HSD_JObj **)zoid->bust_coobj;
    if (joint == 0) {
        joint = *(HSD_JObj **)zoid->hip_coobj;
    }
    if (joint == 0) {
        joint = *(HSD_JObj **)zoid->neck_coobj;
    }
    if (joint == 0) {
        joint = (HSD_JObj *)zoid->camera_joint;
    }
    if (joint == 0) {
        return 0.0f;
    }
    for (i = 0; i < 3; i++) {
        (&b.x)[i] = joint->matrix[i][3];
        (&a.x)[i] = joint->matrix[i][3];
    }
    ang = zoid->heading + offset;
    angLimit(&ang);
    sine_angle = ang;
    a.x = a.x + length * sinf(sine_angle);
    angle = ang;
    a.z = a.z + length * cosf(angle);
    {
        /* Same byte mask as zdFaceAtk; this query chooses the escape heading. */
        GroundMask mask = {{0x1f, 0, 0, 0}};
        copy = mask;
        r = sColRealPt(&b, &a, &copy);
        AI_TRACE("[ai free length] z=%d length=%.1f offset=%.3f start=(%.1f,%.1f,%.1f) end=(%.1f,%.1f,%.1f) fraction=%.3f\n",
                 (int)(zoid - (ZoidState *)Zoid), length, offset, b.x, b.y, b.z, a.x, a.y, a.z, r);
    }
    if (lit_4347[0] == r) {
        r = lit_6352[0];
    }
    return r * length;
}
namespace { extern const f64 lit_6374[1]; }
extern f32 zdFreeLen(ZoidState *zoid, f32 length, f32 offset);
extern void angLimit(f32 *angle);

f32 zdFreeAng(ZoidState *zoid, f32 length)
{
    s32 count;
    s32 index;
    s32 i;
    f32 best_value;
    f32 angle;

    if (zoid == 0) {
        return 0.0f;
    }
    if (zoid->joint == 0) {
        return 0.0f;
    }
    count = zoid->field_2060;
    if (count <= 0) {
        for (i = 0; i < 24; i++) {
            zoid->field_1FF8[i] = 0.0f;
        }
        zoid->field_2060 = 1;
        return 100.0f;
    } else {
        index = count - 1;
        angle = 2.0 * (3.1415926 * (f32)(lit_6374[0] * (f32)index)) / 360.0;
        zoid->field_1FF8[index] = zdFreeLen(zoid, length, angle);
        if (count != 24) {
            zoid->field_2060 = zoid->field_2060 + 1;
            return 100.0f;
        } else {
            zoid->field_2060 = -1;
            index = 0;
            best_value = 0.0f;
            for (i = 0; i < 24; i++) {
                if (best_value >= zoid->field_1FF8[i]) {
                } else {
                    best_value = zoid->field_1FF8[i];
                    index = i;
                }
            }
            angle = 2.0 * (3.1415926 * (f32)(lit_6374[0] * (f32)index)) / 360.0;
            zoid->field_2058 = angle;
            zoid->field_205C = zoid->heading + angle;
            angLimit(&zoid->field_205C);
            return angle;
        }
    }
}
void zdMotion(ZoidState *zoid, s32 motion)
{
    if (zoid == 0)
        return;
    if (zoid->joint == 0)
        return;
    if (zoid->death_started != 0)
        return;
    if (zoid->action != 0)
        return;
    if (zoid->requested_action != 0)
        return;
    *(s32 *)((u8 *)zoid + ZS_1CF8) = motion;
    zoid->requested_action = 0x31;
}
namespace { extern const f32 lit_6424[1]; }

s32 zdCol(ZoidState *zoid, f32 *point, f32 radius)
{
    f32 end[3];
    f32 start[3];
    f32 length;
    s32 i;
    GroundMask mask;
    f32 hit;
    GroundMask tmp;

    if (zoid == 0)
        return 0;
    if (zoid->joint == 0)
        return 0;
    if (radius == 0.0f)
        return 0;
    length = sLenPoint3dR(point);
    if (length == 0.0f)
        return 0;
    for (i = 0; i < 3; i++) {
        end[i] = zoid->clip_point[i] + radius * point[i] / length;
        start[i] = zoid->clip_point[i] - 2.0f * point[i] / length;
    }
    /* BL's _6424 is 13 00 00 00 (a material mask, not a float). */
    tmp = (GroundMask){{0x13, 0, 0, 0}};
    mask = tmp;
    hit = sColPt((Vec3 *)start, (Vec3 *)end, &mask);
    if (lit_4347[0] == hit)
        return 0;
    return 1;
}
void zdSearchTop1(f32 *top, HSD_JObj *joint)
{
    if (joint == 0) return;
    if (top == 0) return;
    if (joint->matrix[1][3] > *top) {
        *top = joint->matrix[1][3];
    }
}

void zdSearchTop(ZoidState *zoid)
{
    f32 top;

    if (zoid != 0 && zoid->joint != 0) {
        top = zoid->position[1];
        zdSearchTop1(&top, (*(HSD_JObj **)zoid->head_coobj));
        zdSearchTop1(&top, (*(HSD_JObj **)zoid->neck_coobj));
        zdSearchTop1(&top, (*(HSD_JObj **)zoid->bust_coobj));
        zdSearchTop1(&top, (*(HSD_JObj **)zoid->hip_coobj));
        zdSearchTop1(&top, (*(HSD_JObj **)zoid->l_arm1_coobj));
        zdSearchTop1(&top, (*(HSD_JObj **)zoid->l_arm2_coobj));
        zdSearchTop1(&top, (*(HSD_JObj **)zoid->r_arm1_coobj));
        zdSearchTop1(&top, (*(HSD_JObj **)zoid->r_arm2_coobj));
        zdSearchTop1(&top, (*(HSD_JObj **)zoid->l_leg1_coobj));
        zdSearchTop1(&top, (*(HSD_JObj **)zoid->l_leg2_coobj));
        zdSearchTop1(&top, (*(HSD_JObj **)zoid->r_leg1_coobj));
        zdSearchTop1(&top, (*(HSD_JObj **)zoid->r_leg2_coobj));
        zdSearchTop1(&top, zoid->feet[3].joint);
        zdSearchTop1(&top, zoid->feet[2].joint);
        zdSearchTop1(&top, zoid->feet[1].joint);
        zdSearchTop1(&top, zoid->feet[0].joint);
        zoid->field_1AA8 = top;
    }
}
extern void zdSearchTop(ZoidState *zoid);

#define Zoid ((ZoidState *)Zoid)
void ZoidSearchTop(void)
{
    s32 i;
    for (i = 0; i < 16; i++) {
        zdSearchTop(&Zoid[i]);
    }
}
#undef Zoid

#pragma force_active on
namespace { __declspec(section ".sdata2") extern const f32 lit_6311[1] = { 2.7105054e-20f }; }
namespace { __declspec(section ".sdata2") extern const f32 lit_6316[1] = { 2.7105054e-20f }; }
namespace { __declspec(section ".sdata2") extern const f32 lit_6343[1] = { 2.7105054e-20f }; }
namespace { __declspec(section ".sdata2") extern const f32 lit_6352[1] = { 1.01f }; }
namespace { __declspec(section ".sdata2") extern const f64 lit_6374[1] = { 15.0 }; }
namespace { __declspec(section ".sdata2") extern const f32 lit_6424[1] = { 1.6155871e-27f }; }
#pragma force_active off

}
