extern "C" {
#pragma readonly_strings on
#pragma bool off
#include "zoid_ai_internal.h"
s32 zdAI_WeaponBullet(s32 index)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return zdAI_WeaponBullet_vs3(index);
#endif
    ZoidState *zoid;

    if (index < 0) {
        return 0;
    }
    if (index >= 16) {
        return 0;
    }
    zoid = &Zoid[index];
    return sWeaponGetMountBullet(zoid, zoid->weapon_mount);
}
s32 zdAI_SearchEnemy(s32 index)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return zdAI_SearchEnemy_vs3(index);
#endif
    ZoidState *zoid;
    s32 j;
    s32 *list;
    s32 i;
    ZoidState *other;
    s32 a;
    s32 b;

    if (index < 0) {
        return -1;
    }
    if (index >= 16) {
        return -1;
    }
    zoid = &Zoid[index];
    if (zoid->joint == (void *)0) {
        return -1;
    }
    list = ((AI3 *)zoid->ai)->nearest_enemies;
    for (i = 0; i < 16; i++) {
        list[i] = -1;
    }
    for (i = 0, j = 0; i < 16; i++) {
        other = &Zoid[i];
        if (other->joint != (void *)0 && zoid != other && zoid->slot != other->slot && zoid->target_visibility[i] != 0) {
            list[j] = i;
            j++;
        }
    }
    for (i = 0; i < 16; i++) {
        a = list[i];
        if (a != -1) {
            for (j = i; j < 16; j++) {
                b = list[j];
                if (b != -1 && j != i) {
                    if (zoid->distances[a] < zoid->distances[b]) {
                    } else {
                        list[i] = b;
                        list[j] = a;
                        a = b;
                    }
                }
            }
        }
    }
    AI_TRACE("[ai search] z=%d found=%d player_visible=%d player_distance=%.1f team=%d player_team=%d\n",
             index, list[0], zoid->target_visibility[0], zoid->distances[0], zoid->slot, Zoid[0].slot);
    return list[0];
}
s32 zdAI_IsTurn(s32 index)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return zdAI_IsTurn_vs3(index);
#endif
    ZoidState *zoid;
    AI3 *ai;
    s32 mode;

    if (index < 0) {
        return 0;
    }
    if (index >= 16) {
        return 0;
    }
    zoid = &Zoid[index];
    if (zoid->joint == (void *)0) {
        return 0;
    }
    ai = (AI3 *)zoid->ai;
    mode = ai->mode;
    switch (mode) {
    case 4:
    case 5:
    case 6:
        return 1;
    }
    return 0;
}
s32 zdAI_IsAtack(s32 index)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return zdAI_IsAtack_vs3(index);
#endif
    ZoidState *zoid;
    ZoidState *other;
    s32 i;

    if (index < 0) {
        return 0;
    }
    if (index >= 16) {
        return 0;
    }
    zoid = &Zoid[index];
    if (zoid->joint == (void *)0) {
        return 0;
    }
    for (i = 0; i < 16; i++) {
        other = &Zoid[i];
        if (other->joint != (void *)0 && zoid->attack_in_range[i] == 1) {
            return 1;
        }
    }
    return 0;
}
f32 zdAI_ComeMissile(s32 index)
{
    ZoidState *zoid;
    f32 result;

    result = -1.0f;
    if (index < 0) {
        return result;
    }
    if (index >= 16) {
        return result;
    }
    zoid = &Zoid[index];
    if (zoid->joint == (void *)0) {
        return result;
    }
    return sMisZd(zoid);
}
f32 zdAI_ComeMissileAng(s32 index, s32 *out)
{
    ZoidState *zoid;
    f32 angle;
    f32 result;

    result = -1.0f;
    if (out != 0) {
        *out = 0;
    }
    if (index < 0) {
        return result;
    }
    if (index >= 16) {
        return result;
    }
    zoid = &Zoid[index];
    if (zoid->joint == (void *)0) {
        return result;
    }
    result = sMisZdAng(zoid, &angle);
    if (out != 0) {
        *out = (s32)(180.0f * angle / 3.1415926);
    }
    return result;
}
f32 zdAI_goY(s32 index, s32 degrees, f32 distance)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { return zdAI_goY_vs3(index, degrees, distance); }
#endif
    ZoidState *zoid;

    if (index < 0) {
        return 0.0f;
    }
    if (index >= 16) {
        return 0.0f;
    }
    zoid = &Zoid[index];
    if (zoid->joint == (void *)0) {
        return 0.0f;
    }
    return zdGoY(zoid, (2.0 * (3.1415926 * (f64)(f32)degrees)) / 360.0, distance);
}
s32 zdAI_goWall(s32 index, s32 distance, s32 degrees)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { return zdAI_goWall_vs3(index, distance, degrees); }
#endif
    ZoidState *zoid;

    if (index < 0) {
        return 0;
    }
    if (index >= 16) {
        return 0;
    }
    zoid = &Zoid[index];
    if (zoid->joint == (void *)0) {
        return 0;
    }
    return zdFaceAtk(zoid, (f32)distance, (f32)(2.0 * (3.1415926 * (f32)degrees) / 360.0));
}
s32 zdAI_WeaponGetID(s32 index)
{
    ZoidState *zoid;
    s32 mount;

    if (index < 0) {
        return -1;
    }
    if (index >= 16) {
        return -1;
    }
    zoid = &Zoid[index];
    if (zoid->joint == (void *)0) {
        return -1;
    }
    mount = zoid->weapon_mount;
    return sWeaponGetNumber(zoid, mount);
}
s32 zdAI_AngZoidME2(s32 index, s32 target)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return zdAI_AngZoidME2_vs3(index, target);
#endif
    ZoidState *zoid;
    ZoidState *other;
    f32 degrees;
    s32 result;

    if (index < 0) {
        return -1;
    }
    if (index >= 16) {
        return -1;
    }
    zoid = &Zoid[index];
    if (zoid->joint == (void *)0) {
        return -1;
    }
    if (target < 0) {
        return -1;
    }
    if (target >= 16) {
        return -1;
    }
    other = &Zoid[target];
    if (other->joint == (void *)0) {
        return -1;
    }
    degrees = 180.0 * zoid->target_angles[target] / 3.1415926;
    result = (s32)degrees;
    return result;
}
s32 zdAI_AngZoidEM(s32 index)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return zdAI_AngZoidEM_vs3(index);
#endif
    ZoidState *zoid;
    ZoidState *target;
    s32 target_index;
    f32 degrees;
    s32 result;

    if (index < 0) {
        return -1;
    }
    if (index >= 16) {
        return -1;
    }
    zoid = &Zoid[index];
    if (zoid->joint == (void *)0) {
        return -1;
    }
    target_index = zoid->target_slot;
    if (target_index < 0) {
        return -1;
    }
    if (target_index >= 16) {
        return -1;
    }
    target = &Zoid[target_index];
    if (target->joint == (void *)0) {
        return -1;
    }
    degrees = 180.0 * target->target_angles[index] / 3.1415926;
    result = (s32)degrees;
    return result;
}
s32 zdAI_IsAtackMineN(s32 index)
{
    ZoidState *zoid;
    ZoidState *other;
    s32 action;
    s32 i;

    if (index < 0) {
        return -1;
    }
    if (index >= 16) {
        return -1;
    }
    zoid = &Zoid[index];
    if (zoid->joint == (void *)0) {
        return -1;
    }
    for (i = 0; i < 16; i++) {
        if (i == index) {
            continue;
        }
        other = &Zoid[i];
        if (other->joint == (void *)0) {
            continue;
        }
        if (other->attack_in_range[index] == 0) {
            continue;
        }
        action = other->action;
        if (action >= 13 && action <= 22) {
            return i;
        }
    }
    return -1;
}
s32 zdAI_IsAtackMine(s32 index)
{
    return zdAI_IsAtackMineN(index) != -1;
}
s32 zdAI_IsTarget(s32 index)
{
    ZoidState *zoid;

    if (index < 0) {
        return 0;
    }
    if (index >= 16) {
        return 0;
    }
    zoid = &Zoid[index];
    if (zoid->joint == (void *)0) {
        return 0;
    }
    if (zoid->target_pending == 0) {
        return 0;
    }
    return 1;
}
s32 zdAI_WarningArea(s32 index)
{
    s32 polygon_index;
    s32 material;
    GroundMask *material_mask;
    GroundMask *mask;
    f32 offset;

    if (index < 0) {
        return 0;
    }
    if (index >= 16) {
        return 0;
    }
    {
        ZoidState *zoid = &Zoid[index];
        if (zoid->joint == (void *)0) {
            return 0;
        }
        offset = absv(zoid->joint->matrix[0][3]);
        if (offset > 2900.0f) {
            return 1;
        }
        offset = absv(zoid->joint->matrix[2][3]);
        if (offset > 2900.0f) {
            return 1;
        }
        polygon_index = zoid->ground_polygon;
        if (polygon_index == 0xFFFF) {
            return 1;
        }
        material = grdcPolygon[polygon_index].material;
        material_mask = &grdcMat[material];
        mask = material_mask;
        if (zoid->field_1E78 > 60) {
            return 1;
        }
        if (mask->bits[0] & 4) {
            return 1;
        }
        return 0;
    }
}
s32 zdAI_coHead(s32 index)
{
    ZoidState *zoid;

    if (index < 0) {
        return 0;
    }
    if (index >= 16) {
        return 0;
    }
    zoid = &Zoid[index];
    if (zoid->joint == (void *)0) {
        return 0;
    }
    return zoid->head_hit != 0 || zoid->neck_hit != 0;
}
s32 zdAI_lenStep(s32 index)
{
    ZoidState *zoid;
    void *anim;
    s32 value;

    if (index < 0) {
        return 0;
    }
    if (index >= 16) {
        return 0;
    }
    zoid = &Zoid[index];
    if (zoid->joint == (void *)0) {
        return 0;
    }
    anim = zoid->anim_data;
    if (anim == 0) {
        return 0;
    }
    value = *(s32 *)((u8 *)anim + 0xd0);
    return value / 2;
}
void zdAI_pointAng(s32 index, s32 a, s32 b, s32 *out_x, s32 *out_z)
{
    ZoidState *zoid;
    f32 pos[3];
    f32 angle;
    s32 i;
    f32 sine_angle;
    f32 cosine_angle;

    if (out_x == 0 || out_z == 0)
        return;
    if (index < 0)
        return;
    if (index >= 16)
        return;
    zoid = &Zoid[index];
    if (zoid->joint == (void *)0)
        return;
    for (i = 0; i < 3; i++) {
        pos[i] = zoid->position[i];
    }
    angle = zoid->heading + 2.0 * (3.1415926 * (f32)a) / 360.0;
    angLimit(&angle);
    sine_angle = angle;
    pos[0] += (f32)b * sinf(sine_angle);
    cosine_angle = angle;
    pos[2] += (f32)b * cosf(cosine_angle);
    *out_x = (s32)pos[0];
    *out_z = (s32)pos[2];
}
f32 zdAI_lenPoint(s32 index, f32 x, f32 z)
{
    ZoidState *zoid;
    volatile f32 root;

    if (index < 0) {
        return 0.0f;
    }
    if (index >= 16) {
        return 0.0f;
    }
    zoid = &Zoid[index];
    x = x - zoid->position[0];
    z = z - zoid->position[2];
    return sqrtf(x * x + z * z, &root);
}
s32 zdAI_angPoint(s32 index, f32 x, f32 z)
{
    ZoidState *zoid;
    f32 angle;

    if (index < 0) {
        return 0;
    }
    if (index >= 16) {
        return 0;
    }
    zoid = &Zoid[index];
    if (x == zoid->position[0] && z == zoid->position[2]) {
        return 0;
    }
    x = x - zoid->position[0];
    z = z - zoid->position[2];
    angle = atan2f(x, z);
    angle = angle - zoid->heading;
    return (s32)(360.0 * (angle / (2.0 * 3.1415926)));
}
}
