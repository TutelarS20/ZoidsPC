extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "s_weapon_internal.h"
static const f64 lit_757[1] = { 0.1 };
static const f64 lit_758[1] = { 0.025 };
#pragma dont_inline off
void sWeaponTarget(WeaponState3 *weapon, HSD_JObj *target)
{
    HSD_JObj *joint;
    HSD_JObj *parent;
    s32 i;
    s32 j;

    if (weapon == (void *)0) {
        return;
    }
    if (target == (void *)0) {
        return;
    }
    if (weapon->animation >= 4) {
        return;
    }
    joint = weapon->target_joint;
    if (joint == (void *)0) {
        return;
    }
    parent = joint->parent;
    if (parent != 0) {
        for (i = 0; i < 3; i++) {
            for (j = 0; j < 3; j++) {
                joint->matrix[i][j] = parent->matrix[i][j];
            }
        }
    }
    for (i = 0; i < 3; i++) {
        joint->matrix[i][3] = target->matrix[i][3];
    }
    sGlobal2Local(joint);
    if (joint != 0 && !HSD_JObjMtxIsDirty(joint)) {
        HSD_JObjSetMtxDirtySub(joint);
    }
}
#pragma dont_inline on
#pragma dont_inline off
void sWeaponTargetColli(WeaponState3 *weapon)
{
    HSD_JObj *child;
    s32 i;
    f32 a[3];
    f32 b[3];
    GroundMask mask = {{0x17, 0, 0, 0}};
    GroundMask mask_copy;
    f32 hit;

    if (weapon == (void *)0)
        return;
    if (weapon->animation >= 4)
        return;
    {
        HSD_JObj *joint = weapon->target_joint;
        if (joint == 0)
            return;
        child = joint->parent;
        if (child == 0)
            return;
        for (i = 0; i < 3; i++) {
            a[i] = child->matrix[i][3];
            b[i] = a[i] + 300.0f * child->matrix[i][0];
        }
        mask_copy = mask;
        hit = sColRealPt((Vec3 *)a, (Vec3 *)b, &mask_copy);
        for (i = 0; i < 3; i++) {
            joint->matrix[i][3] = b[i];
            if (hit != 10000.0f)
                joint->matrix[i][3] = a[i] + 300.0f * child->matrix[i][0] * hit;
        }
        joint ? (void)0 : __assert(lit_689, 833, lit_690);
        joint->scale.z = 1.0f;
        if (!(joint->flags & 0x02000000))
            HSD_JObjSetMtxDirty(joint);
        sGlobal2Local(joint);
        HSD_JObjSetMtxDirty(joint);
    }
}
#pragma dont_inline on
void sWeaponTrace(WeaponState3 *weapon)
{
    s32 i;
    s32 index;

    if (weapon->trace_joints[0] != (void *)0) {
        for (i = 0; i < 3; i++) {
            weapon->trace_positions[0][i] = weapon->trace_joints[0]->matrix[i][3];
        }
        for (index = 12; index > 0; index--) {
            HSD_JObj *previous_joint = weapon->trace_joints[index - 1];
            HSD_JObj *joint = weapon->trace_joints[index];

            if (previous_joint != (void *)0 && joint != (void *)0) {
                f32 *previous = weapon->trace_positions[index - 1];
                f32 *point = weapon->trace_positions[index];

                sLinier3d(point, previous, 0.8f);
                for (i = 0; i < 3; i++) {
                    joint->matrix[i][3] = point[i];
                }
                sGlobal2Local(joint);
            }
        }
    }
}
#pragma dont_inline off
static inline f32 HSD_JObjGetScaleX(HSD_JObj *jobj)
{
    f32 scale;

    jobj ? (void)0 : __assert(lit_689, 899, lit_690);
    scale = jobj->scale.x;
    return scale;
}


void sWeaponFire(WeaponState3 *weapon)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { sWeaponFire_vs3(weapon); return; }
#endif
    s32 i;
    s32 k;
    HSD_JObj *joint;
    s32 bullet;
    s32 extra_damage;
    s32 effect;
    WeaponMarker3 *marker;
    s32 model;
    s32 type;
    s32 bullets[2];

    if (weapon == (void *)0)
        return;
    if (weapon->active == 0)
        return;
    type = weapon->type;
    model = weapon->model;
    if (type <= 0)
        return;
    bullets[0] = Tea_partsdat[type].bullets[0];
    bullets[1] = Tea_partsdat[type].bullets[1];
    if (bullets[0] <= 0)
        return;
    if (bullets[1] <= 0)
        bullets[1] = bullets[0];
    if (weapon->archive->models[model] == (void *)0)
        return;
    if (weapon->flags & 4)
        return;
    if (weapon->state_flags & 0x10)
        return;
    if (weapon->owner->death_started != 0) {
        weapon->flags |= 8;
        return;
    }
    extra_damage = Tea_partsdat[type].power;
    if (weapon->owner != 0)
        extra_damage += weapon->owner->bullet_power_bonus;
    for (i = 0; i < 12; i++) {
        joint = weapon->barrels[i];
        if (joint == (void *)0)
            continue;
        if (HSD_JObjGetScaleX(joint) < 1.0)
            continue;
        if (weapon->ammo == 0)
            continue;
        weapon->ammo--;
#ifdef PORT_GAME_API
        log_mod_weapon_fire(weapon);
#endif
        bullet = bullets[i & 1];
        effect = Tea_bulletdat[bullet].fire_effect;
        if (effect > 0)
            sEffectSet(effect, 1, 0, joint, 0);
        if (weapon->bullet_kind != 1) {
            sMissileFire(weapon->owner, weapon->owner->target_pending != 0 ? &Zoid[weapon->owner->target_slot] : 0, 0, -1, joint->matrix, bullet, extra_damage);
        } else {
            for (k = 0; k < 20; k++) {
                weapon->marker_cursor++;
                if (weapon->marker_cursor >= weapon->marker_count)
                    weapon->marker_cursor = 0;
                marker = &weapon->markers[weapon->marker_cursor];
                if (marker->joint != (void *)0)
                    break;
            }
            if (k != 20)
                sMissileFire(weapon->owner, marker->target, marker->source, marker->object_index, joint->matrix, bullet, extra_damage);
            else
                sMissileFire(weapon->owner, 0, 0, -1, joint->matrix, bullet, extra_damage);
        }
    }
}
#pragma dont_inline on
#pragma dont_inline off
static inline f32 sqrtf(f32 x, volatile f32 *y)
{
    if (x > lit_753[0]) {
        f64 guess = __frsqrte(x);
        guess = lit_755[0] * guess * (lit_756[0] - guess * guess * x);
        guess = lit_755[0] * guess * (lit_756[0] - guess * guess * x);
        guess = lit_755[0] * guess * (lit_756[0] - guess * guess * x);
        *y = x * guess;
        return *y;
    }
    return x;
}

s32 sWeaponGetBarrel(WeaponState3 *weapon, Vec3 *out, f32 distance)
{
    s32 result;
    s32 j;
    s32 i;
    s32 model;
    s32 type;
    HSD_JObj *joint;
    f32 length;
    s32 bullets[2];
    volatile f32 root;

    if (weapon == (void *)0) {
        result = 0;
        return result;
    }
    if (weapon->active == 0) {
        result = 0;
        return result;
    }
    model = weapon->model;
    type = weapon->type;
    bullets[0] = Tea_partsdat[type].bullets[0];
    bullets[1] = Tea_partsdat[type].bullets[1];
    if (lit_753[0] == distance)
        distance = (f32)Tea_partsdat[type].range;
    if (bullets[0] <= 0) {
        result = 0;
        return result;
    }
    if (bullets[1] <= 0)
        bullets[1] = bullets[0];
    if (weapon->archive->models[model] == (void *)0) {
        result = 0;
        return result;
    }
    for (i = 0; i < 12; i++) {
        joint = weapon->barrels[i];
        if (joint == (void *)0)
            continue;
        joint ? (void)0 : __assert(lit_689, 899, lit_690);
        length = joint->scale.x;
        if (length < lit_754[0])
            continue;
        length = sqrtf(((HSD_JObj *)(sptr)(s64)(sptr)joint)->matrix[1][0] * ((HSD_JObj *)(sptr)(s64)(sptr)joint)->matrix[1][0] +
                       ((HSD_JObj *)(sptr)(s64)(sptr)joint)->matrix[0][0] * ((HSD_JObj *)(sptr)(s64)(sptr)joint)->matrix[0][0] +
                       joint->matrix[2][0] * joint->matrix[2][0], &root);
        for (j = 0; j < 3; j++) {
            (&out->x)[j] = distance * (joint->matrix[j][0] / length) + joint->matrix[j][3];
        }
        break;
    }
    if (i == 12) {
        result = 0;
        return result;
    }
    result = 1;
    return result;
}
#pragma dont_inline on
s32 sWeaponGetBarrelParabola_impl(WeaponState3 *weapon, Vec3 *out, f32 distance);
s32 sWeaponGetBarrelParabola(WeaponState3 *weapon, Vec3 *out, f32 distance)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return sWeaponGetBarrelParabola_vs3(weapon, out, distance);
#endif
    return sWeaponGetBarrelParabola_impl(weapon, out, distance);
}
s32 sWeaponGetBarrelParabola_impl(WeaponState3 *weapon, Vec3 *out, f32 distance)
{
    s32 j;
    s32 i;
    s32 bullet;
    s32 model;
    s32 type;
    HSD_JObj *joint;
    f32 horizontal_root;
    f32 direction_root;
    f32 drop;
    f32 horizontal_length;
    f32 length;
    f32 horizontal_squared;
    f32 speed;
    f32 t;
    s32 bullets[2];
    Vec3 dir;
    volatile f32 rounded_horizontal;
    volatile f32 rounded_direction;

    if (weapon == (void *)0)
        return 0;
    if (weapon->active == 0)
        return 0;
    model = weapon->model;
    type = weapon->type;
    bullets[0] = Tea_partsdat[type].bullets[0];
    bullets[1] = Tea_partsdat[type].bullets[1];
    if (lit_753[0] == distance)
        distance = distance;
    if (bullets[0] <= 0)
        return 0;
    if (bullets[1] <= 0)
        bullets[1] = bullets[0];
    if (weapon->archive->models[model] == (void *)0)
        return 0;
    for (i = 0; i < 12; i++) {
        joint = weapon->barrels[i];
        if (joint == (void *)0)
            continue;
        joint ? (void)0 : __assert(lit_689, 899, lit_690);
        length = joint->scale.x;
        if (length < lit_754[0])
            continue;
        {
            f32 x = joint->matrix[1][0] * joint->matrix[1][0] +
                    joint->matrix[0][0] * joint->matrix[0][0] +
                    joint->matrix[2][0] * joint->matrix[2][0];
            if (x > lit_753[0]) {
                f64 guess = __frsqrte(x);
                guess = lit_755[0] * guess * (lit_756[0] - guess * guess * x);
                guess = lit_755[0] * guess * (lit_756[0] - guess * guess * x);
                guess = lit_755[0] * guess * (lit_756[0] - guess * guess * x);
                rounded_direction = x * guess;
                direction_root = rounded_direction;
            } else {
                direction_root = x;
            }
        }
        length = direction_root;
        bullet = bullets[i & 1];
        if (bullet < 0)
            continue;
        speed = lit_757[0] * Tea_bulletdat[bullet].speed;
        for (j = 0; j < 3; j++) {
            (&dir.x)[j] = joint->matrix[j][0] * speed / length;
        }
        {
            horizontal_squared = (&dir.x)[0] * (&dir.x)[0] + (&dir.x)[2] * (&dir.x)[2];
            if (horizontal_squared > lit_753[0]) {
                f64 guess = __frsqrte((f64)horizontal_squared);
                guess = lit_755[0] * guess * (lit_756[0] - guess * guess * horizontal_squared);
                guess = lit_755[0] * guess * (lit_756[0] - guess * guess * horizontal_squared);
                guess = lit_755[0] * guess * (lit_756[0] - guess * guess * horizontal_squared);
                guess = lit_755[0] * guess * (lit_756[0] - guess * guess * horizontal_squared);
                rounded_horizontal = (f32)(horizontal_squared * guess);
                horizontal_root = rounded_horizontal;
            } else {
                horizontal_root = horizontal_squared;
            }
        }
        horizontal_length = horizontal_root;
        if (lit_753[0] == horizontal_length)
            return 0;
        t = distance / horizontal_length;
        drop = lit_758[0] * (t * (1.0f + t) / 2.0f);
        for (j = 0; j < 3; j++) {
            (&out->x)[j] = t * (&dir.x)[j] + joint->matrix[j][3];
        }
        out->y -= drop;
        break;
    }
    if (i == 12)
        return 0;
    return 1;
}
}
