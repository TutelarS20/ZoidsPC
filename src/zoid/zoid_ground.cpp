extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "zoid_internal.h"

#include "ground_collision.h"
f32 zdColPosY(f32 *point, u16 *selector)
{
    GroundMask mask;
    GroundMask tmp = {{7, 0, 0, 0}};
    mask = tmp;
    return sColPosAndY((Vec3 *)point, selector, &mask);
}
f32 zdPosY(ZoidState *zoid, u16 *selector)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return zdPosY_vs3(zoid, selector);
#endif
    f32 pos[3];
    HSD_JObj *camera = zoid->camera_joint;
    s32 i;

    for (i = 0; i < 3; i++) {
        pos[i] = zoid->position[i];
    }
    if (camera != 0) {
        pos[1] = camera->matrix[1][3];
    }
    return zdColPosY(pos, selector);
}

f32 zdGetBasePoly(ZoidState *zoid, f32 *point)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return zdGetBasePoly_vs3(zoid, point);
#endif
    GroundMask *mask = 0;
    Vec3 *normal = 0;
    u16 selector;
    GroundMask filter;
    GroundMask *cell;
    u32 material;
    f32 y;
    f32 result;

    y = zdPosY(zoid, &selector);
    if (selector != GROUND_POLYGON_NONE) {
        material = grdcPolygon[selector].material;
        cell = &grdcMat[material];
        mask = cell;
        if (zoid->ai_active == 0) {
            if (mask->bits[0] & 4) {
                zoid->field_1E74 = 1;
                if (zoid->death_started == 0)
                    zoid->death_started = 1;
            }
        } else {
            if (mask->bits[0] & 6)
                zoid->field_1E78++;
            else
                zoid->field_1E78 = 0;
        }
        if (mask->bits[2] & 2)
            zoid->field_1E7C = 1;
        normal = &grdcNormal[grdcPolygon[selector].normal_index];
    }
    zoid->ground_material = mask;
    result = y;
    zoid->ground_polygon = selector;
    zoid->ground_normal = (f32 *)normal;
    filter = (GroundMask){{8, 0, 0, 0}};
    y = sColPosAndY((Vec3 *)zoid->position, &selector, &filter);
    if (selector != GROUND_POLYGON_NONE) {
        material = grdcPolygon[selector].material;
        cell = &grdcMat[material];
        mask = cell;
        if (point[1] <= y) {
            if (mask->bits[0] & 8) {
                zoid->health = 0;
                zoid->knockback[1] = 3.0f;
                zoid->knockback[0] = 0.0f;
                zoid->knockback[2] = 0.0f;
            }
        }
    }
    return result;
}

typedef struct CoObjPolyV2 {
    HSD_JObj *joint;
    u8 reserved_04[CO_OFF(0x14) - sizeof(HSD_JObj *)];
    s32 ground_contact;
    s32 object_contact;
    s32 field_1C;
    u8 reserved_20[4];
    u16 ground_polygon_index;
} CoObjPolyV2;

void zdGroundCoPolyClear(ZoidState *zoid, u8 *co)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { zdGroundCoPolyClear_vs3(zoid, co); return; }
#endif
    if (zoid == (void *)0)
        return;
    if (((CoObjPolyV2 *)co)->joint == (void *)0)
        return;
    ((CoObjPolyV2 *)co)->ground_polygon_index = 0xFFFF;
    ((CoObjPolyV2 *)co)->field_1C = ((CoObjPolyV2 *)co)->object_contact;
    ((CoObjPolyV2 *)co)->object_contact = 0;
    ((CoObjPolyV2 *)co)->ground_contact = 0;
}
extern void zdGroundCoPolyClear(ZoidState *zoid, u8 *co);

void zdGroundPolyClear(ZoidState *zoid)
{
    s32 part;

    zdGroundCoPolyClear(zoid, zoid->body_coobj);
    zdGroundCoPolyClear(zoid, zoid->bust_coobj);
    zdGroundCoPolyClear(zoid, zoid->neck_coobj);
    zdGroundCoPolyClear(zoid, zoid->head_coobj);
    for (part = 0; part < 8; part++)
        zdGroundCoPolyClear(zoid, zoid->tail_coobjs[part]);
    zdGroundCoPolyClear(zoid, zoid->hip_coobj);
    zdGroundCoPolyClear(zoid, zoid->l_arm1_coobj);
    zdGroundCoPolyClear(zoid, zoid->r_arm1_coobj);
    zdGroundCoPolyClear(zoid, zoid->l_leg1_coobj);
    zdGroundCoPolyClear(zoid, zoid->r_leg1_coobj);
    zdGroundCoPolyClear(zoid, zoid->l_arm2_coobj);
    zdGroundCoPolyClear(zoid, zoid->r_arm2_coobj);
    zdGroundCoPolyClear(zoid, zoid->l_leg2_coobj);
    zdGroundCoPolyClear(zoid, zoid->r_leg2_coobj);
    zdGroundCoPolyClear(zoid, zoid->l_foot_coobj);
    zdGroundCoPolyClear(zoid, zoid->r_foot_coobj);
}
typedef struct CoObjInvV2 {
    u8 reserved_00[CO_OFF(0x34)];
    f32 inverse[3][4];
} CoObjInvV2;

extern s32 sCubeInPoly(s32 count, Vec3 *vertices);

s32 zdGrdCoPo00(CoObj *object, GroundPolygon *polygon)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return zdGrdCoPo00_vs3(object, polygon);
#endif
    Vec3 local[4];
    s32 count;
    s32 i;
    s32 index;

    if (object == 0)
        return 0;
    count = polygon->vertex_count;
    for (i = 0; i < count; i++) {
        index = polygon->vertices[i];
        PSMTXMultVec(((CoObjInvV2 *)object)->inverse, &grdcVtx[index], &local[i]);
    }
    return sCubeInPoly(count, local);
}
extern f32 atan2f(f32 y, f32 x);


#pragma push
#pragma dont_inline off
#pragma auto_inline off
f32 zdCoGrdRot(ZoidState *zoid, CoObj *object, Vec3 *direction, s32 count)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return zdCoGrdRot_vs3(zoid, object, direction, count);
#endif
#define joint ((HSD_JObj **)object)
#define dir ((f32 *)direction)
    f32 x;
    f32 position[3];
    f32 delta[3];
    f32 angle;
    f32 next[3];
    s32 i;
    f32 turn;
    f32 angle2;
    f32 z;
    f32 scale;
    f32 diff;

    if (joint == 0)
        return 0.0f;
    if (*joint == 0)
        return 0.0f;
    for (i = 0; i < 3; i++) {
        position[i] = zoid->position[i];
        delta[i] = (*joint)->matrix[i][3] - position[i];
        next[i] = (f32)count * dir[i] + delta[i];
    }
    if (0.0f == delta[0] && 0.0f == delta[2])
        return 0.0f;
    if (delta[0] == next[0] && delta[2] == next[2])
        return 0.0f;
    z = delta[2];
    x = delta[0];
    angle = atan2f(x, z);
    z = next[2];
    angle2 = atan2f(next[0], z);
    angle = angle;
    angle2 = angle2;
    scale = 0.02f;
    turn = angle2 - angle;
    diff = angle - zoid->heading;
    angLimit(&diff);
    if (absf(diff) > 0.5235987666666666)
        scale = 0.0003f;
    if (absf(diff) > 1.3962633777777778)
        scale = 0.0007f;
    turn *= scale;
    scale = scale;
    angLimit(&turn);
    return turn;
#undef joint
#undef dir
}
#pragma pop
#pragma force_active on
__declspec(section ".sdata2") extern const f32 lit_4347[1] = { 10000.0f };
#pragma force_active off
u16 setCoPoly(s16 index)
{
    GroundPolygon *polygon;
    u16 normal;

    if ((u16)index == 0xFFFF) {
        return index;
    }
    polygon = &grdcPolygon[(u16)index];
    normal = polygon->normal_index;
    if (normal == 0xFFFF) {
        return normal;
    }
    if (grdcNormal[normal].y > 0.85) {
        return 0xFFFF;
    }
    return index;
}
extern s32 zdGrdCoPo00(CoObj *object, GroundPolygon *polygon);
extern void sGlobal2Local(HSD_JObj *joint);
extern u32 PSMTXInverse(f32 src[3][4], f32 dst[3][4]);
extern f32 zdCoGrdRot(ZoidState *zoid, CoObj *object, Vec3 *direction, s32 count);
extern u16 setCoPoly(s16 index);

#pragma push
#pragma dont_inline off
static inline f32 zdHalf(void)
{
    return 0.5f;
}

s32 zdGroundCoPoly(ZoidState *zoid, CoObj *object, s16 index, GroundPolygon *polygon, s32 mode, s32 flag)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) {
        Vec3 movement = {0, 0, 0}; s32 count = 0;
        // VS3: unsure: the BL caller does not provide the VS III movement accumulator.
        return zdGroundCoPoly_vs3(zoid, object, index, polygon, mode, &movement, &count, 1.0f);
    }
#endif
    void *anim;
    f32 pos[3];
    f32 line[3];
    f32 dummy[3];
    f32 cur[3];
    f32 prev[3];
    f32 back[3];
    f32 top[3];
    f32 test[3];
    f32 len;
    f32 dist;
    f32 y;
    f32 diff;
    f32 rate;
    f32 push;
    s32 i;
    s32 k;
    Vec3 *normal;

    if (object->joint == (void *)0)
        return 0;
    if (object->base_joint == 0)
        return 0;
    anim = zoid->anim_data;
    for (i = 0; i < 3; i++)
        pos[i] = object->joint->matrix[i][3];
    len = lit_4347[0];
    if (zdGrdCoPo00(object, polygon) == 0) {
        if (zoid->current_animation > 2) {
            GroundMask mask2;
            GroundMask mask = {{0x17, 0, 0, 0}};
            f32 unused[3];
            mask2 = mask;
            len = sColPt00((Vec3 *)object->position, (Vec3 *)pos, polygon, &mask2);
        }
        if (lit_4347[0] == len)
            return 0;
        if (flag != 0)
            object->ground_polygon_index = index;
        object->ground_contact |= 1;
        if (mode == 0)
            return 1;
        zoid->grounded = 1;
        return 1;
    }
    if (flag != 0)
        object->ground_polygon_index = index;
    object->ground_contact |= 1;
    if (mode == 0)
        return 1;
    zoid->grounded = 1;
    normal = &grdcNormal[polygon->normal_index];
    if (mode == 2 || mode == 3) {
        for (i = 0; i < 3; i++) {
            cur[i] = zoid->position[i];
            prev[i] = zoid->field_1C24[i];
            top[i] = object->joint->matrix[i][3];
        }
        for (k = 0; k < 10; k++) {
            dist = 0.1 * (10 - k);
            for (i = 0; i < 3; i++) {
                back[i] = prev[i];
                test[i] = top[i];
            }
            sLinier3d(back, cur, dist);
            for (i = 0; i < 3; i++)
                test[i] -= cur[i] - back[i];
            y = zdColPosY(test, 0);
            if (!(y > test[1]))
                break;
        }
        for (i = 0; i < 3; i++)
            zoid->position[i] = back[i];
        if (flag != 0 && zoid->field_1EAE == 0xFFFF)
            zoid->field_1EAE = setCoPoly(index);
        zdSetXYZ(zoid);
    }
#ifdef ZOIDS_PORT64
    k = 0; /* with no base joint the original passed whatever its register held */
#endif
    if (object->base_joint != 0) {
        push = 0.2f;
        for (k = 0; k < 40; k++) {
            if (flag != 0) {
                for (i = 0; i < 3; i++) {
                    object->base_joint->matrix[i][3] += push * (&normal->x)[i];
                    object->joint->matrix[i][3] += push * (&normal->x)[i];
                }
            } else {
                for (i = 0; i < 3; i++) {
                    object->base_joint->matrix[i][3] += push * -(&normal->x)[i];
                    object->joint->matrix[i][3] += push * -(&normal->x)[i];
                }
            }
            PSMTXInverse(object->joint->matrix, object->inverse);
            if (zdGrdCoPo00(object, polygon) == 0)
                break;
        }
        sGlobal2Local(object->base_joint);
        HSD_JObjSetScaleX(object->base_joint, 1.0f);
        HSD_JObjSetScaleY(object->base_joint, 1.0f);
        HSD_JObjSetScaleZ(object->base_joint, 1.0f);
    }
    zoid->field_1C8C += zdCoGrdRot(zoid, object, normal, k);
    if (mode >= 2)
        i = 0;
    rate = 0.07f;
    if (mode <= 1)
        rate = 0.001f;
    if (flag != 0) {
        for (i = 0; i < 3; i++) {
            if (i == 1 && mode == 3)
                continue;
            zoid->joint->matrix[i][3] += (f32)k * (rate * (&normal->x)[i]) * zdHalf();
            zoid->position[i] += (f32)k * (rate * (&normal->x)[i]) * zdHalf();
        }
    } else {
        for (i = 0; i < 3; i++) {
            if (i == 1 && mode == 3)
                continue;
            zoid->joint->matrix[i][3] += (f32)k * (rate * -(&normal->x)[i]) * zdHalf();
            zoid->position[i] += (f32)k * (rate * -(&normal->x)[i]) * zdHalf();
        }
    }
    if (mode >= 2) {
        for (i = 0; i < 3; i++) {
            if (i == 1)
                continue;
            diff = 0.3 * (zoid->joint->child->matrix[i][3]
                                  - ((JointPose *)zoid->pose)->child->matrix[i][3]); /* port64: was *(f32 *)(*(u8 **)(pose + 4) + 0x40 + i * 16) */
            zoid->position[i] -= diff;
            zoid->joint->matrix[i][3] -= diff;
        }
    }
    zdSetXYZ(zoid);
    return 1;
}
#pragma pop
void zdGrCoMovePoly(ZoidState *zoid, u16 index, s32 flag)
{
}
extern void zdGrCoMovePoly(ZoidState *zoid, u16 index, s32 flag);
extern void angLimit(f32 *angle);

s32 zdGroundPoly(ZoidState *zoid, s16 index, GroundPolygon *polygon, s32 flag)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) {
        Vec3 movement = {0, 0, 0};
        s32 count = 0;
        s32 hit = zdGroundPoly_vs3(zoid, index, polygon, &movement, &count, flag);
        if (count) for (s32 i = 0; i < 3; ++i) zoid->position[i] += (&movement.x)[i] / count;
        return hit;
    }
#endif
    s32 *data = (s32 *)zoid->anim_data;
    s32 part;
    f32 scale;
    s32 dead;
    f32 angle;
    const f64 turn_limit = 2.0 * 3.1415926 * 0.5 / 360.0;

    scale = 0.0f;
    if (data != 0)
        scale = *(s32 *)((u8 *)data + 0xCC);
    zoid->field_1C8C = 0.0f;
    if (zdGroundCoPoly(zoid, (CoObj *)zoid->body_coobj, index, polygon, 0, flag) == 0)
        return 0;
    zdGroundCoPoly(zoid, (CoObj *)zoid->bust_coobj, index, polygon, data[2], flag);
    zdGroundCoPoly(zoid, (CoObj *)zoid->neck_coobj, index, polygon, data[1], flag);
    zdGroundCoPoly(zoid, (CoObj *)zoid->head_coobj, index, polygon, data[0], flag);
    for (part = 0; part < 8; part++)
        zdGroundCoPoly(zoid, (CoObj *)zoid->tail_coobjs[part], index, polygon, (data + 4)[part], flag);
    dead = 0;
    zdGroundCoPoly(zoid, (CoObj *)zoid->hip_coobj, index, polygon, data[3], flag);
    zdGroundCoPoly(zoid, (CoObj *)zoid->l_arm1_coobj, index, polygon, data[14], flag);
    zdGroundCoPoly(zoid, (CoObj *)zoid->r_arm1_coobj, index, polygon, data[16], flag);
    zdGroundCoPoly(zoid, (CoObj *)zoid->l_leg1_coobj, index, polygon, data[18], flag);
    zdGroundCoPoly(zoid, (CoObj *)zoid->r_leg1_coobj, index, polygon, data[20], flag);
    zdGroundCoPoly(zoid, (CoObj *)zoid->l_arm2_coobj, index, polygon, data[15], flag);
    zdGroundCoPoly(zoid, (CoObj *)zoid->r_arm2_coobj, index, polygon, data[17], flag);
    zdGroundCoPoly(zoid, (CoObj *)zoid->l_leg2_coobj, index, polygon, data[19], flag);
    zdGroundCoPoly(zoid, (CoObj *)zoid->r_leg2_coobj, index, polygon, data[21], flag);
    zdGrCoMovePoly(zoid, zoid->field_1EAE, flag);
    angle = zoid->field_1C8C;
    angLimit(&angle);
    if (angle < -turn_limit)
        angle = -turn_limit;
    if (angle > turn_limit)
        angle = turn_limit;
    zoid->field_1C8C = angle;
    zoid->heading = zoid->heading + angle;
    return 1;
}
s32 zdGroundTBL(ZoidState *zoid, u16 *table)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) {
        Vec3 movement = {0, 0, 0};
        s32 count = 0;
        s32 hit = zdGroundTBL_vs3(zoid, table, &movement, &count, 1);
        if (count) for (s32 i = 0; i < 3; ++i) zoid->position[i] += (&movement.x)[i] / count;
        return hit;
    }
#endif
    HSD_JObj *joint;
    s32 material;
    GroundMask *mask;
    s32 unused;
    s32 hit;
    GroundPolygon *polygon;
    u16 index;

    joint = 0;
    if (joint == 0) {
        joint = zoid->field_1A7C;
    }
    if (joint == 0) {
        joint = zoid->joint->child;
    }
    if (joint == 0) {
        joint = zoid->camera_joint;
    }
    if (joint == 0) {
        unused = 0;
    }
    (void)unused;
    (void)unused;
    (void)unused;
    (void)unused;
    (void)unused;
    (void)unused;
    (void)unused;
    (void)unused;
    (void)unused;
    (void)unused;
    (void)unused;
    (void)unused;
    (void)unused;
    (void)unused;
    (void)unused;
    hit = 0;
    while (1) {
        index = *table;
        table++;
        if (index == 0xFFFF) {
            return hit;
        }
        polygon = &grdcPolygon[index];
        material = polygon->material;
        mask = &grdcMat[material];
        if ((mask->bits[0] & 0x17) != 0) {
            if (zdGroundPoly(zoid, index, polygon, 1)) {
                hit = 1;
            }
        }
    }
}
extern void PSMTXMultVecArray(f32 m[3][4], Vec3 *src, Vec3 *dst, u32 count);
extern Vec3 CubeTBL[9];
extern void ZoidCoObjMtxI(ZoidState *zoid);
extern s32 zdGroundTBL(ZoidState *zoid, u16 *table);
extern void sLinier3d(f32 *current, f32 *target, f32 fraction);


s32 ZoidGround(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return ZoidGround_vs3(zoid);
#endif
    u16 *list[101];
    Vec3 points[9];
    f32 cur[3];
    f32 prev[3];
    s32 i;
    s32 j;
    s32 n;
    u16 *table;
    s32 hit;
    u8 *co;
    s32 dead;
    void *anim;
    f32 sweep;

    dead = 0;
    if (zoid == (void *)0)
        return 0;
    anim = zoid->anim_data;
    if (anim == 0)
        return 0;
    zoid->field_1EAE = GROUND_POLYGON_NONE;
    co = zoid->body_coobj;
    if (*(HSD_JObj **)co == (void *)0)
        return 0;
    PSMTXMultVecArray((*(HSD_JObj **)co)->matrix, CubeTBL, points, 9);
    for (i = 0, n = 0; i < 9; i++) {
        table = sColPosTBL(&points[i]);
        if (table != (void *)0) {
            for (j = 0; j < n; j++) {
                if (list[j] == table)
                    break;
            }
            if (j == n)
                list[n++] = table;
        }
    }
    if (n == 0)
        return 0;
    for (i = n; i < 9; i++)
        list[i] = 0;
    ZoidCoObjMtxI(zoid);
    hit = 0;
    for (i = 0; i < n; i++) {
        table = list[i];
        if (table != (void *)0 && zdGroundTBL(zoid, table) != 0)
            hit = 1;
    }
    zdSetXYZ(zoid);
    sMakeMatrix(zoid->joint);
    if (zoid->field_1A7C != 0) {
        GroundMask dead_mask = {{3, 0, 0, 0}};

        for (i = 0; i < 3; i++) {
            cur[i] = zoid->field_1A7C->matrix[i][3];
            prev[i] = zoid->field_1A80[i];
        }
        zoid->field_1A98 = 0;
        {
            GroundMask mask2;
            GroundMask mask = {{0x17, 0, 0, 0}};

            mask2 = mask;
            sweep = sColPt((Vec3 *)prev, (Vec3 *)cur, &mask2);
        }
        if (lit_4347[0] != sweep) {
            sLinier3d(prev, cur, sweep);
            zoid->field_1A98 = 1;
            zoid->field_1C90[0] = 0.0f;
            zoid->field_1C90[1] = 0.0f;
            zoid->field_1C90[2] = 0.0f;
        }
        if (zoid->field_1A98 != 0) {
            (void)0;
        }
        if (*(u32 *)(zoid->head_coobj + CO_OFF(0x18)) & 1) {
            (void)0;
        }
        zdSetXYZ(zoid);
    }
    dead = dead;
    return hit;
}

}
