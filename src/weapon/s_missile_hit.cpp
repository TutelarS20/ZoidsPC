extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "s_missile_internal.h"
void sHitOn(Missile3 *missile)
{
    s32 animation;

    if (missile != (void *)0) {
        missile->update_count++;
        if (missile->purge_timer == 0 && missile->hit != 0) {
            missile->hit++;
            if (sAObjAnimeAll(missile->joint)) {
                missile->purge_timer = 1;
                animation = missile->animation;
                if (animation == 0) {
                    sMissileSetAnim(missile, 1);
                }
                if (animation == 1) {
                    sMissileSetAnim(missile, 2);
                }
                if (animation == 2) {
                    sMissileSetAnim(missile, 2);
                }
            }
            if (missile->se_playing != 0) {
                missile->se_playing = 0;
            }
            msFlyTrace(missile);
        }
    }
}
#pragma dont_inline off
void sAtack(Missile3 *missile)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { sAtack_vs3(missile); return; }
#endif
    s32 i;
    Vec3 current;
    Vec3 previous;
    Vec3 next;
    Vec3 hit;
    GroundMask mask;
    f32 distance;
    f32 length;

    if (missile == (void *)0)
        return;
    missile->update_count++;
    if (missile->purge_timer != 0)
        return;
    if (missile->hit != 0)
        return;
    if (missile->kind == 4 && missile->update_count < 3)
        return;
    for (i = 0; i < 3; i++) {
        (&current.x)[i] = missile->matrix[i][3];
        (&previous.x)[i] = missile->previous[i][3];
    }
    length = sLenPoint3d(&current, &previous);
    missile->step_length = length;
    for (i = 0; i < 3; i++) {
        (&next.x)[i] = missile->matrix[i][3];
        (&hit.x)[i] = missile->previous[i][3];
    }
    mask = (GroundMask){{255, 0, 0, 0}};
    distance = sColPt(&hit, &next, &mask);
    if (GROUND_NO_HIT == distance)
        return;
    missile->hit_ground = 1;
    if (missile->kind != 4)
        missile->hit = 1;
    sLinier3d(&hit, &next, distance);
    for (i = 0; i < 3; i++) {
        missile->matrix[i][3] = (&hit.x)[i];
        missile->joint->matrix[i][3] = (&hit.x)[i];
    }
    HSD_JObjSetScaleX(missile->joint, 1.0f);
    sGlobal2Local(missile->joint);
    sMakeMatrix(missile->joint);
    if (missile->kind != 4) {
        sMissileSetAnim(missile, 1);
        LoadArcAnimModel2(missile->archive, missile->joint, 0, 1);
        sEffectSet(Tea_bulletdat[missile->bullet].hit_effect, 1, 0, missile->joint, 0);
        return;
    }
    missile->speed = 0.0f;
}
#pragma dont_inline on
f32 sMissileZoid1a(Missile3 *missile, MisZoid3 *zoid, void *object, s32 push)
{
    f32 (*inverse)[4];
    Vec3 current;
    Vec3 previous;
    Vec3 move;
    f32 t;
    f32 ratio;
    f32 dot;
    s32 i;

    if (object == (void *)0)
        return -1.0f;
    if (((MisCoObj *)object)->joint == (void *)0)
        return -1.0f;
    ratio = 0.0f;
    if (zoid != 0 && zoid->joint != 0 && missile != 0) {
        if (zoid->armor < 1)
            zoid->armor = 1;
        ratio = 10.0 * (f32)missile->damage / (f32)zoid->armor;
    }
    inverse = ((MisCoObj *)object)->inverse;
    for (i = 0; i < 3; i++) {
        ((f32 *)&current)[i] = missile->matrix[i][3];
        ((f32 *)&previous)[i] = missile->previous[i][3];
    }
    PSMTXMultVec(inverse, &current, &current);
    PSMTXMultVec(inverse, &previous, &previous);
    t = sColCube4LineConnect(&previous, &current);
    if (-1.0f != t && push != 0) {
        dot = 0.0f;
        for (i = 0; i < 3; i++) {
            ((f32 *)&move)[i] = 2.0f * missile->matrix[i][0];
            dot += ((f32 *)&move)[i] * ((f32 *)&move)[i];
        }
        ZoidCoObjMove(object, &move, ratio);
    }
    return t;
}
s32 sMissileAtk(Missile3 *missile, WeaponInverse3 *target)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return sMissileAtk_vs3(missile, target);
#endif
    Vec3 end;
    Vec3 start;
    f32 t;
    f32 delta;
    f32 (*inverse)[4];
    s32 i;

    if (target == (void *)0)
        return 0;
    if (target->joint == (void *)0)
        return 0;
    inverse = target->inverse;
    for (i = 0; i < 3; i++) {
        (&end.x)[i] = missile->matrix[i][3];
        (&start.x)[i] = missile->previous[i][3];
    }
    PSMTXMultVec(inverse, &end, &end);
    PSMTXMultVec(inverse, &start, &start);
    t = sColCube4LineConnect(&start, &end);
    if (-1.0f == t)
        return 0;
    for (i = 0; i < 3; i++) {
        delta = missile->matrix[i][3] - missile->previous[i][3];
        missile->matrix[i][3] = delta * t + missile->previous[i][3];
    }

    if (missile->hit == 0) {
        missile->hit = 1;
        sMissileSetAnim(missile, 1);
        sEffectSet(Tea_bulletdat[missile->bullet].hit_effect, 1, 0, missile->joint, 0);
    }
    return 1;
}

s32 sMissileZoid1(Missile3 *missile, MisZoid3 *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return sMissileZoid1_vs3(missile, zoid);
#endif
    f32 t;
    f32 delta;
    f32 rate;
    s32 damage;
    s32 health;
    s32 i;
    MisZoid3 *owner;

    if (zoid == (void *)0)
        return 0;
    if (zoid->joint == (void *)0)
        return 0;
    if (missile == (void *)0)
        return 0;
    if (missile->update_count < 2)
        return 0;
    if (zoid == missile->owner && missile->update_count < 180)
        return 0;
    t = sMissileZoid1a(missile, zoid, zoid->body_coobj, 0);
    if (-1.0f == t)
        return 0;
    t = sMissileZoid1a(missile, zoid, zoid->bust_coobj, 1);
    if (-1.0f == t)
        t = sMissileZoid1a(missile, zoid, zoid->bust_coobj, 1);
    if (-1.0f == t)
        t = sMissileZoid1a(missile, zoid, zoid->neck_coobj, 1);
    if (-1.0f == t)
        t = sMissileZoid1a(missile, zoid, zoid->hip_coobj, 1);
    if (-1.0f == t)
        t = sMissileZoid1a(missile, zoid, zoid->tail_coobjs[0], 1);
    if (-1.0f == t)
        t = sMissileZoid1a(missile, zoid, zoid->tail_coobjs[1], 1);
    if (-1.0f == t)
        t = sMissileZoid1a(missile, zoid, zoid->tail_coobjs[2], 1);
    if (-1.0f == t)
        t = sMissileZoid1a(missile, zoid, zoid->head_coobj, 1);
    if (-1.0f == t)
        t = sMissileZoid1a(missile, zoid, zoid->l_arm1_coobj, 1);
    if (-1.0f == t)
        t = sMissileZoid1a(missile, zoid, zoid->r_arm1_coobj, 1);
    if (-1.0f == t)
        t = sMissileZoid1a(missile, zoid, zoid->l_arm2_coobj, 1);
    if (-1.0f == t)
        t = sMissileZoid1a(missile, zoid, zoid->r_arm2_coobj, 1);
    if (-1.0f == t)
        t = sMissileZoid1a(missile, zoid, zoid->l_leg1_coobj, 1);
    if (-1.0f == t)
        t = sMissileZoid1a(missile, zoid, zoid->r_leg1_coobj, 1);
    if (-1.0f == t)
        t = sMissileZoid1a(missile, zoid, zoid->l_leg2_coobj, 1);
    if (-1.0f == t)
        t = sMissileZoid1a(missile, zoid, zoid->r_leg2_coobj, 1);
    if (-1.0f == t)
        return 0;
    for (i = 0; i < 3; i++) {
        delta = missile->matrix[i][3] - missile->previous[i][3];
        missile->matrix[i][3] = delta * t + missile->previous[i][3];
    }
    if (missile->hit == 0) {
        missile->hit = 1;
        sMissileSetAnim(missile, 1);
        sEffectSet(Tea_bulletdat[missile->bullet].hit_effect, 1, 0, missile->joint, 0);
    }
    if (missile->owner != 0 && missile->owner->ai != 0) {
        missile->owner->ai->missile_hit = missile->owner->slot == zoid->slot ? 3 : 1;
    }
    if (missile->owner != 0 && missile->owner != zoid && (u8)zoid->slot == missile->owner->slot && (u8)zoid->slot == Zoid[0].slot && zoid->health != 0)
        zdVoiceSc(zoid, 14);
    if (zoid->field_1E50 == 0) {
        ZoidCopyAnim(zoid);
        health = zoid->health;
        damage = missile->damage;
        damage = hitCalc2(missile->owner, damage, zoid);
        zoid->interpolation_remaining = 13;
        zoid->interpolation_duration = 15;
        for (i = 0; i < 3; i++) {
            zoid->knockback[i] += missile->matrix[i][0] * damage / 300.0f;
        }
#ifdef ENABLE_DEBUG_MENU
        if (zoid_rt_is_invincible(zoid)) damage = 0;
#endif
        zoid->health -= damage;
        rate = (f32)damage / 100.0;
        if (rate > 1.0f)
            rate = 1.0f;
        if (zoid->field_20C0 != 0)
            rate = 46.0f * rate / zoid->field_20C0;
        if (rate > 1.0f)
            rate = 1.0f;
        zoid->position[0] += missile->matrix[0][0] * rate;
        zoid->position[2] += missile->matrix[2][0] * rate;
        if (damage > 0)
            zoid->health_bar_timer = 60;
        if (zoid->health < 0)
            zoid->health = 0;
        if (health != 0 && zoid->health == 0) {
            owner = missile->owner;
            if (owner != 0 && zoid->slot != owner->slot) {
                owner->kills++;
                owner->field_1EF0 += zoid->max_health;
                if (missile->owner_weapon_mount == 19)
                    owner->field_1EF4 += zoid->max_health;
            }
        }
        zoid->rumble_timer = 15;
    }
    return 1;
}

void sMissileMis1(Missile3 *missile, Missile3 *other)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { sMissileMis1_vs3(missile, other); return; }
#endif
    Vec3 end;
    Vec3 start;
    f32 radius;
    f32 dist;
    f32 (*inverse)[4];
    s32 i;

    if (other == (void *)0)
        return;
    if (other->joint == (void *)0)
        return;
    if (other->purge_timer != 0)
        return;
    radius = missile->step_length;
    inverse = missile->inverse;
    dist = sLenJobj(missile->joint, other->joint);
    if (dist > radius + other->step_length)
        return;
    for (i = 0; i < 3; i++) {
        (&end.x)[i] = other->matrix[i][3];
        (&start.x)[i] = other->previous[i][3];
    }
    PSMTXMultVec(inverse, &end, &end);
    PSMTXMultVec(inverse, &start, &start);
    if (start.x < -(0.5 + radius) && end.x < -(0.5 + radius))
        return;
    if (start.x > 0.5&& end.x > 0.5)
        return;
    if (start.x < -(0.5 + radius) && sDivLineVn(&start, &end, 0, -(0.5 + radius), &start) == 0)
        return;
    if (end.x < -(0.5 + radius) && sDivLineVn(&start, &end, 0, -(0.5 + radius), &end) == 0)
        return;
    if (start.x > 0.5&& sDivLineVn(&start, &end, 0, 0.5f, &start) == 0)
        return;
    if (end.x > 0.5&& sDivLineVn(&start, &end, 0, 0.5f, &end) == 0)
        return;
    if (start.z < -0.5 && end.z < -0.5)
        return;
    if (start.z > 0.5&& end.z > 0.5)
        return;
    if (start.z < -0.5 && sDivLineVn(&start, &end, 2, -0.5f, &start) == 0)
        return;
    if (end.z < -0.5 && sDivLineVn(&start, &end, 2, -0.5f, &end) == 0)
        return;
    if (start.z > 0.5&& sDivLineVn(&start, &end, 2, 0.5f, &start) == 0)
        return;
    if (end.z > 0.5&& sDivLineVn(&start, &end, 2, 0.5f, &end) == 0)
        return;
    if (start.x < -(0.5 + radius) && end.x < -(0.5 + radius))
        return;
    if (start.x > 0.5&& end.x > 0.5)
        return;
    if (start.y < -0.5 && end.y < -0.5)
        return;
    if (start.y > 0.5&& end.y > 0.5)
        return;
    if (start.z < -0.5 && end.z < -0.5)
        return;
    if (start.z > 0.5&& end.z > 0.5)
        return;
    if (missile->hit == 0) {
        missile->hit = 1;
        sMissileSetAnim(missile, 1);
        sEffectSet(Tea_bulletdat[missile->bullet].hit_effect, 1, 0, missile->joint, 0);
    }
    if (other->hit == 0) {
        other->hit = 1;
        sMissileSetAnim(other, 1);
        sEffectSet(Tea_bulletdat[other->bullet].hit_effect, 1, 0, other->joint, 0);
    }
}
void sMissileZoid1Smoke(Missile3 *missile, MisZoid3 *zoid)
{
    s32 slot;
    HSD_JObj *a1_joint;
    MisZoid3 *owner;
    HSD_JObj *camera_joint;
    f32 scale;
    f32 length;

    if (zoid == (void *)0)
        return;
    if (zoid->joint == (void *)0)
        return;
    camera_joint = zoid->camera_joint;
    if (camera_joint == 0)
        return;
    if (missile == (void *)0)
        return;
    a1_joint = missile->a1_joint;
    owner = missile->owner;
    if (a1_joint == (void *)0)
        return;
    slot = -1;
    if (owner != 0)
        slot = owner->slot;
    if (missile->update_count < 2)
        return;
    if (zoid == missile->owner && missile->update_count < 180)
        return;
    a1_joint ? (void)0 : __assert("jobj.h", 899, "jobj");
    scale = a1_joint->scale.x;
    if (scale < 0.8)
        return;
    length = sLenJobj(a1_joint, camera_joint);
    if (2.0f * length > scale)
        return;
    if (zoid->slot == slot)
        zoid->ally_smoke_timer = 60;
    else
        zoid->enemy_smoke_timer = 180;
}
s32 chk12(u8 *object, HSD_JObj *target, f32 range)
{
    HSD_JObj *joint;
    f32 length;
    if (object == 0)
        return 0;
    joint = *(HSD_JObj **)object;
    if (joint == 0)
        return 0;
    if (target == 0)
        return 0;
    length = sLenJobj(joint, target);
#ifdef ZOIDS_PORT64
    /* GC +8 is minimum_scale; two widened pointers put it at +16 on PC. */
    if (length > range + ((CoObj *)object)->minimum_scale)
#else
    if (length > range + *(f32 *)(object + 8))
#endif
        return 0;
    return 1;
}
#pragma dont_inline off

void sMissileZoid1Mine(Missile3 *missile, MisZoid3 *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { sMissileZoid1Mine_vs3(missile, zoid); return; }
#endif
    MisZoid3 *owner;
    HSD_JObj *a1_joint;
    HSD_JObj *camera_joint;
    s32 hit_anim;
    s32 health;
    f32 range;
    register f32 dist;
    register f32 delta;
    Vec3 position;
    MisZoid3 *killer;
    s32 i;

    if (zoid == (void *)0)
        return;
    if (zoid->joint == (void *)0)
        return;
    camera_joint = zoid->camera_joint;
    if (camera_joint == 0)
        return;
    if (missile == (void *)0)
        return;
    a1_joint = missile->a1_joint;
    owner = missile->owner;
    if (a1_joint == (void *)0)
        return;
    if (owner) {
        (void)0;
    }
    if (missile->update_count < 120)
        return;
    if ((s32)missile->hit_zoids[zoid->index] == 1)
        return;
    range = HSD_JObjGetScaleX(a1_joint);
    if (range < 0.2)
        return;
    for (i = 0; i < 3; i++) {
        (&position.x)[i] = camera_joint->matrix[i][3];
    }
    position.y = sColPosY(&position, 0);
    dist = 0.0f;
    for (i = 0; i < 3; i++) {
        delta = (&position.x)[i] - a1_joint->matrix[i][3];
        dist += delta * delta;
    }
    range *= 0.5f;
    {
        s32 hit_parts = 0;
        if (chk12(zoid->l_arm2_coobj, a1_joint, range))
            hit_parts |= 1;
        if (chk12(zoid->l_arm1_coobj, a1_joint, range))
            hit_parts |= 2;
        if (chk12(zoid->r_arm2_coobj, a1_joint, range))
            hit_parts |= 4;
        if (chk12(zoid->r_arm1_coobj, a1_joint, range))
            hit_parts |= 8;
        if (chk12(zoid->l_leg2_coobj, a1_joint, range))
            hit_parts |= 16;
        if (chk12(zoid->l_leg1_coobj, a1_joint, range))
            hit_parts |= 32;
        if (chk12(zoid->r_leg2_coobj, a1_joint, range))
            hit_parts |= 64;
        if (chk12(zoid->r_leg1_coobj, a1_joint, range))
            hit_parts |= 128;
        if (chk12(zoid->hip_coobj, a1_joint, range))
            hit_parts |= 128;
        if (hit_parts == 0)
            return;
        missile->hit_zoids[zoid->index] = 1;
        if (missile->hit == 0) {
            missile->hit = 1;
            {
                hit_anim = 1;
                sMissileSetAnim(missile, hit_anim);
            }
        }
        if (zoid->field_1E50 == 0) {
            ZoidCopyAnim(zoid);
            zoid->interpolation_remaining = 13;
            zoid->interpolation_duration = 15;
            for (i = 0; i < 3; i++) {
                (&zoid->knockback[0])[i] = camera_joint->matrix[i][3] - missile->matrix[i][0];
            }
            dist = sLenPoint3dR((Vec3 *)&zoid->knockback[0]);
            if (dist > 0.2) {
                for (i = 0; i < 3; i++) {
                }
            }
            health = zoid->health;
#ifdef ENABLE_DEBUG_MENU
            if (!zoid_rt_is_invincible(zoid))
#endif
            zoid->health -= missile->damage;
            if (zoid->health < 0)
                zoid->health = 0;
            if (health != 0 && zoid->health == 0) {
                killer = missile->owner;
                if (killer != 0 && zoid->slot != killer->slot) {
                    killer->kills++;
                    killer->field_1EF0 += zoid->max_health;
                }
            }
            zoid->health_bar_timer = 60;
            zoid->rumble_timer = 15;
        }
        sEffectSet(Tea_bulletdat[missile->bullet].hit_effect, 1, 0, missile->joint, 0);
    }
}
#pragma dont_inline on
#pragma dont_inline off
void sMissileZoid(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { sMissileZoid_vs3(); return; }
#endif
    Missile3 *missile = missileStart;
    s32 i;
    s32 j;
    s32 k;
    WeaponState3 *weapon;
    MisZoid3 *owner;
    HSD_JObj *joint;
    Missile3 *other;
    s32 m;

    for (i = 0; i < 200; i++, missile++) {
        if (missile == (void *)0)
            return;
        if (!(missile->flags & 1))
            continue;
        if (missile->purge_timer != 0)
            continue;
        if (missile->zoid_hit != 6 && missile->hit > 1)
            continue;
        if (missile->joint == (void *)0)
            continue;
        if (missile->field_3C != (void *)0)
            continue;
        switch (missile->zoid_hit) {
        case 5:
            for (j = 0; j < 16; j++) {
                sMissileZoid1Smoke(missile, &Zoid[j]);
            }
            break;
        case 6:
            for (j = 0; j < 16; j++) {
                sMissileZoid1Mine(missile, &Zoid[j]);
            }
            break;
        default:
            for (j = 0; j < 16; j++) {
                if (sMissileZoid1(missile, &Zoid[j]) != 0)
                    break;
            }
            for (j = 0; j < 100; j++) {
                weapon = &sWeapon[j];
                owner = weapon->owner;
                if (weapon->active == 0)
                    continue;
                for (k = 0; k < 12; k++) {
                    joint = weapon->inverses[k].joint;
                    if (joint == (void *)0)
                        continue;
                    if (HSD_JObjGetScaleX(joint) < 0.8)
                        continue;
                    if (sMissileAtk(missile, &weapon->inverses[k]) == 0)
                        continue;
                    if (weapon->drain != 0 && owner != 0 && owner->option_type == 1) {
                        owner->option_energy -= 200;
                        if (owner->option_energy < 0)
                            owner->option_energy = 0;
                    }
                    break;
                }
            }
            break;
        }
        if (missile->target_missile != 0)
            sMissileMis1(missile, missile->target_missile);
        other = missileStart;
        for (m = 0; m < 200; m++, other++) {
            if (other == missile)
                continue;
            if (other == (void *)0)
                break;
            if (!(other->flags & 1))
                continue;
            if (other->joint == (void *)0)
                continue;
            if (other->purge_timer != 0)
                continue;
            if (other->field_3C != (void *)0)
                continue;
            if (other->zoid_hit != 6)
                continue;
            sMissileMis1(missile, other);
        }
    }
}
#pragma dont_inline on
}
