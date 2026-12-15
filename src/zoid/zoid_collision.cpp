extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "zoid_internal.h"
#include "ground_collision.h"
#define lit_485 "jobj.h"
#define lit_486 "jobj"

void zdCoObjOFF(void *object)
{
    HSD_JObj *joint;
    if (object != (void *)0) {
        joint = *(HSD_JObj **)object;
        if (joint != (void *)0)
            HSD_JObjSetFlags(joint, 0x10);
    }
}

void ZoidCoObjOFF(ZoidState *zoid)
{
    s32 i;

    if (zoid == (void *)0) {
        return;
    }
    if (zoid->joint == (void *)0) {
        return;
    }
    zdCoObjOFF(&zoid->head_coobj);
    zdCoObjOFF(&zoid->neck_coobj);
    zdCoObjOFF(&zoid->bust_coobj);
    zdCoObjOFF(&zoid->hip_coobj);
    for (i = 0; i < 8; i++) {
        zdCoObjOFF(&zoid->tail_coobjs[i]);
    }
    zdCoObjOFF(&zoid->l_arm1_coobj);
    zdCoObjOFF(&zoid->l_arm2_coobj);
    zdCoObjOFF(&zoid->r_arm1_coobj);
    zdCoObjOFF(&zoid->r_arm2_coobj);
    zdCoObjOFF(&zoid->l_leg1_coobj);
    zdCoObjOFF(&zoid->l_leg2_coobj);
    zdCoObjOFF(&zoid->r_leg1_coobj);
    zdCoObjOFF(&zoid->r_leg2_coobj);
    zdCoObjOFF(&zoid->l_foot_coobj);
    zdCoObjOFF(&zoid->r_foot_coobj);
}
extern void HSD_JObjClearFlags(HSD_JObj *joint, u32 flags);
extern void HSD_JObjSetFlags(HSD_JObj *joint, u32 flags);
extern void HSD_JObjDisp(HSD_JObj *jobj, void *mtx, u32 flags, u32 rendermode);

typedef struct CoObjMtxV2 {
    HSD_JObj *joint;
    u8 reserved_04[CO_OFF(0x34) - sizeof(HSD_JObj *)];
    f32 inverse[3][4];
} CoObjMtxV2;

void zdCoObjMtxI(void *object)
{
    if (object != (void *)0 && ((CoObjMtxV2 *)object)->joint != (void *)0)
        PSMTXInverse(((CoObjMtxV2 *)object)->joint->matrix, ((CoObjMtxV2 *)object)->inverse);
}

void ZoidCoObjMtxI(ZoidState *zoid)
{
    s32 i;
    if (zoid != (void *)0 && zoid->joint != (void *)0) {
        zdCoObjMtxI(zoid->body_coobj);
        zdCoObjMtxI(zoid->bust_coobj);
        zdCoObjMtxI(zoid->neck_coobj);
        zdCoObjMtxI(zoid->head_coobj);
        zdCoObjMtxI(zoid->hip_coobj);
        for (i = 0; i < 8; i++)
            zdCoObjMtxI(zoid->tail_coobjs[i]);
        zdCoObjMtxI(zoid->l_arm1_coobj);
        zdCoObjMtxI(zoid->r_arm1_coobj);
        zdCoObjMtxI(zoid->l_arm2_coobj);
        zdCoObjMtxI(zoid->r_arm2_coobj);
        zdCoObjMtxI(zoid->l_leg1_coobj);
        zdCoObjMtxI(zoid->l_leg2_coobj);
        zdCoObjMtxI(zoid->r_leg1_coobj);
        zdCoObjMtxI(zoid->r_leg2_coobj);
        for (i = 0; i < 10; i++) {
            ZoidAttackObject *attack = &zoid->attack_objects[i];
            if (attack->joint != (void *)0)
                PSMTXInverse(attack->joint->matrix, attack->inverse);
        }
    }
}
extern void ZoidCoObjMtxI(ZoidState *zoid);
extern void sMissileZoid(void);

#define Zoid ((ZoidState *)Zoid)
void ZoidCoObjAll(void)
{
    s32 i;

    for (i = 0; i < 16; i++) {
        ZoidCoObjMtxI(&Zoid[i]);
    }
    for (i = 0; i < 16; i++) {
    }
    sMissileZoid();
}
#undef Zoid
extern void HSD_JObjSetupMatrixSub(HSD_JObj *joint);

#pragma push
#pragma dont_inline off
#pragma auto_inline off
void sMakeMatrix(HSD_JObj *joint)
{
    if (joint != (void *)0) {
        if (joint != 0 && HSD_JObjMtxIsDirty(joint))
            HSD_JObjSetupMatrixSub(joint);
        for (joint = joint->child; joint != 0; joint = joint->next)
            sMakeMatrix(joint);
    }
}
#pragma pop
#define Zoid ((ZoidState *)Zoid)
void ZoidAllMat(void)
{
    s32 i;
    for (i = 0; i < 16; i++) {
        if (Zoid[i].joint != (void *)0) {
            zdSetXYZ(&Zoid[i]);
            sMakeMatrix(Zoid[i].joint);
        }
    }
}
#undef Zoid
#define object ((CoObj *)co)
void ZoidCoBAK(ZoidState *zoid, u8 *co)
{
    s32 axis;

    if (zoid == (void *)0) {
        return;
    }
    if (zoid->joint == 0) {
        return;
    }
    if (object == (void *)0) {
        return;
    }
    if (object->joint == (void *)0) {
        return;
    }
    for (axis = 0; axis < 3; axis++) {
        object->movement[axis] = object->joint->matrix[axis][3] - object->position[axis];
        object->position[axis] = object->joint->matrix[axis][3];
        if (object->base_joint != 0) {
            object->base_position[axis] = object->base_joint->matrix[axis][3];
        }
    }
    object->field_9C = object->joint->matrix[1][3];
}
#undef object
void zdSearchPosPoly(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { zdSearchPosPoly_vs3(zoid); return; }
#endif
    u16 selector;
    GroundPolygon *polygon;
    s32 vertex;
    s32 i;

    if (zoid != 0 && zoid->joint != 0) {
        zdColPosY(zoid->position, &selector);
        if (selector == 0xFFFF) {
            polygon = grdcPolygon;
            vertex = polygon->vertices[0];
            for (i = 0; i < 3; i++) {
                zoid->position[i] = ((f32 *)&grdcVtx[vertex])[i];
            }
        }
    }
}
extern void ZoidCoBAK(ZoidState *zoid, u8 *co);


void zdCoStartPos(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { zdCoStartPos_vs3(zoid); return; }
#endif
    s32 axis;

    zdSetXYZ(zoid);
    sMakeMatrix(zoid->joint);
    ZoidCoBAK(zoid, zoid->body_coobj);
    ZoidCoBAK(zoid, zoid->head_coobj);
    ZoidCoBAK(zoid, zoid->neck_coobj);
    ZoidCoBAK(zoid, zoid->bust_coobj);
    ZoidCoBAK(zoid, zoid->hip_coobj);
    ZoidCoBAK(zoid, zoid->tail_coobjs[0]);
    ZoidCoBAK(zoid, zoid->l_arm1_coobj);
    ZoidCoBAK(zoid, zoid->r_arm1_coobj);
    ZoidCoBAK(zoid, zoid->l_leg1_coobj);
    ZoidCoBAK(zoid, zoid->r_leg1_coobj);
    ZoidCoBAK(zoid, zoid->l_arm2_coobj);
    ZoidCoBAK(zoid, zoid->r_arm2_coobj);
    ZoidCoBAK(zoid, zoid->l_leg2_coobj);
    ZoidCoBAK(zoid, zoid->r_leg2_coobj);
    for (axis = 0; axis < 3; axis++) {
        zoid->field_1C24[axis] = zoid->position[axis];
    }
}

#define Zoid ((ZoidState *)Zoid)

void ZoidInertia(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidInertia_vs3(zoid); return; }
#endif
    s32 axis;

    if (zoid != (void *)0 && zoid->joint != (void *)0) {
        zoid->displacement[1] -= 0.025;
        if (zoid->grounded != 0 || zoid->field_1EB0 != 0 || zoid->field_1EB2 != 0 || zoid->field_1EAE != 0xFFFF) {
            for (axis = 0; axis < 3; axis++) {
                if (axis == 1) {
                    zoid->displacement[1] -= 0.005000000000000001;
                }
                zoid->displacement[axis] *= 0.59;
            }
        }
        if (zoid->field_1EB0 != 0 || zoid->field_1EB2 != 0) {
            for (axis = 0; axis < 3; axis++) {
                zoid->displacement[axis] = 0.0f;
            }
        }
        for (axis = 0; axis < 3; axis++) {
            zoid->position[axis] += zoid->displacement[axis];
        }
    }
}
#undef Zoid

void ZoidCoObjMove(CoObj *object, f32 *movement, f32 damage)
{
    f32 (*world)[4];
    f32 (*base)[4];
    s32 axis;

    if (object != (void *)0 && object->joint != (void *)0 && object->base_joint != (void *)0) {
        world = object->joint->matrix;
        base = object->base_joint->matrix;
        for (axis = 0; axis < 3; axis++) {
            world[axis][3] += movement[axis];
            base[axis][3] += movement[axis];
        }
        PSMTXInverse(world, object->inverse);
        sGlobal2Local(object->base_joint);
        object->health -= (s32)damage;
        if (object->health < 0) {
            object->health = 0;
        }
    }
}
typedef struct CoObjCC {
    HSD_JObj *joint;
    HSD_JObj *base_joint;
    u8 reserved_08[0x14 - 0x08];
    u32 object_contact;
    u8 reserved_18[0x34 - 0x18];
    f32 inverse[3][4];
} CoObjCC;

extern s32 sTouchCube(HSD_JObj *a, HSD_JObj *b);
extern s32 sChkCubeInCube(f32 matrix[3][4], f32 inverse[3][4]);
extern u32 PSMTXInverse(f32 src[3][4], f32 dst[3][4]);

#pragma push
#pragma dont_inline off
static inline f32 ccSqrtf(f32 x)
{
    volatile f32 y;

    if (x > 0.0f) {
        f64 guess = __frsqrte((f64)x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        y = (f32)(x * guess);
        return y;
    }
    return x;
}

s32 ZoidCoObjCoObj(CoObjCC *a, CoObjCC *b, s32 flags)
{
    f32 pa[3];
    f32 pb[3];
    f32 mid[3];
    f32 d[3];
    f32 s[3];
    f32 len;
    s32 i;
    s32 k;

    if (a == (void *)0)
        return 0;
    if (b == (void *)0)
        return 0;
    if (a->joint == (void *)0)
        return 0;
    if (b->joint == (void *)0)
        return 0;
    if (sTouchCube(a->joint, b->joint) == 0)
        return 0;
    if (sChkCubeInCube(a->joint->matrix, b->inverse) == 0 && sChkCubeInCube(b->joint->matrix, a->inverse) == 0)
        return 0;
    if (a->base_joint == (void *)0)
        return 1;
    if (b->base_joint == (void *)0)
        return 1;
    len = 0.0f;
    for (k = 0; k < 3; k++) {
        pa[k] = a->joint->matrix[k][3];
        pb[k] = b->joint->matrix[k][3];
        mid[k] = (pa[k] + pb[k]) / 2.0f;
        d[k] = pb[k] - pa[k];
        len += d[k] * d[k];
    }
    len = ccSqrtf(len) / 0.02;
    if (0.0f == len)
        return 1;
    if (flags == 0)
        return 1;
    a->object_contact |= 1;
    b->object_contact |= 1;
    for (i = 1; i < 20; i++) {
        for (k = 0; k < 3; k++) {
            s[k] = i * (d[k] / len);
            a->joint->matrix[k][3] = pa[k] - s[k];
            b->joint->matrix[k][3] = pb[k] + s[k];
        }
        PSMTXInverse(a->joint->matrix, a->inverse);
        PSMTXInverse(b->joint->matrix, b->inverse);
        if (sChkCubeInCube(a->joint->matrix, b->inverse) == 0 && sChkCubeInCube(b->joint->matrix, a->inverse) == 0)
            break;
    }
    for (k = 0; k < 3; k++) {
        a->base_joint->matrix[k][3] -= s[k];
        b->base_joint->matrix[k][3] += s[k];
    }
    sGlobal2Local(a->base_joint);
    sGlobal2Local(b->base_joint);
    return 1;
}
#pragma pop
#define Zoid ((ZoidState *)Zoid)

void ZoidZdCoObjBodyAll(void)
{
    s32 dead;
    s32 i;
    ZoidState *zoid;
    ZoidState *other;
    s32 j;

    for (i = 0; i < 16; i++) {
        zoid = &Zoid[i];

        if (zoid->joint != (void *)0 && *(HSD_JObj **)zoid->body_coobj != (void *)0) {
            ZoidCoObjMtxI(zoid);
        }
    }
    for (i = 0; i < 16; i++) {
        zoid = &Zoid[i];

        if (zoid->joint != (void *)0 && *(HSD_JObj **)zoid->body_coobj != (void *)0) {
            for (j = 0; j < 16; j++) {
                if (i != j && (other = &Zoid[j])->joint != (void *)0 && *(HSD_JObj **)other->body_coobj != (void *)0) {
                    dead = dead;
                    dead = 0;
                    other->contact[i] = (zoid->contact[j] = ZoidCoObjCoObj((CoObjCC *)zoid->body_coobj, (CoObjCC *)other->body_coobj, 0));
                }
            }
        }
    }
}
#undef Zoid

s32 zdCoObj(ZoidState *zoid, CoObjCC *obj)
{
    s32 i;
    s32 secondary_hit;
    s32 hit;

    if (zoid == (void *)0)
        return 0;
    if (zoid->joint == (void *)0)
        return 0;
    if (obj == (void *)0)
        return 0;
    if (obj->joint == (void *)0)
        return 0;
    secondary_hit = 0;
    hit = 0;
    if (ZoidCoObjCoObj(obj, (CoObjCC *)zoid->head_coobj, 1)) {
        secondary_hit = 1;
    }
    for (i = 0; i < 8; i++) {
        if (ZoidCoObjCoObj(obj, (CoObjCC *)zoid->tail_coobjs[i], 1)) {
            secondary_hit = 1;
        }
    }
    if (ZoidCoObjCoObj(obj, (CoObjCC *)zoid->l_arm2_coobj, 1)) {
        secondary_hit = 1;
    }
    if (ZoidCoObjCoObj(obj, (CoObjCC *)zoid->r_arm2_coobj, 1)) {
        secondary_hit = 1;
    }
    if (ZoidCoObjCoObj(obj, (CoObjCC *)zoid->l_leg2_coobj, 1)) {
        secondary_hit = 1;
    }
    if (ZoidCoObjCoObj(obj, (CoObjCC *)zoid->r_leg2_coobj, 1)) {
        secondary_hit = 1;
    }
    if (ZoidCoObjCoObj(obj, (CoObjCC *)zoid->neck_coobj, 1) != 0)
        hit = 1;
    if (ZoidCoObjCoObj(obj, (CoObjCC *)zoid->bust_coobj, 1) != 0)
        hit = 1;
    if (ZoidCoObjCoObj(obj, (CoObjCC *)zoid->hip_coobj, 1) != 0)
        hit = 1;
    if (ZoidCoObjCoObj(obj, (CoObjCC *)zoid->l_arm1_coobj, 1) != 0)
        hit = 1;
    if (ZoidCoObjCoObj(obj, (CoObjCC *)zoid->r_arm1_coobj, 1) != 0)
        hit = 1;
    if (ZoidCoObjCoObj(obj, (CoObjCC *)zoid->l_leg1_coobj, 1) != 0)
        hit = 1;
    if (ZoidCoObjCoObj(obj, (CoObjCC *)zoid->r_leg1_coobj, 1) != 0)
        hit = 1;
    return hit;
}


s32 ZoidZdCoObj(ZoidState *zoid, ZoidState *other)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return ZoidZdCoObj_vs3(zoid, other);
#endif
    s32 hit;
    s32 i;
    s32 secondary_hit;

    if (zoid == (void *)0) {
        return 0;
    }
    if (zoid->joint == (void *)0) {
        return 0;
    }
    if (other == (void *)0) {
        return 0;
    }
    if (other->joint == (void *)0) {
        return 0;
    }
    if (sTouchCube(*(HSD_JObj **)zoid->body_coobj, *(HSD_JObj **)other->body_coobj) == 0) {
        return 0;
    }
    secondary_hit = 0;
    hit = 0;
    if (zdCoObj(zoid, (CoObjCC *)&other->head_coobj)) {
        secondary_hit = 1;
    }
    for (i = 0; i < 8; i++) {
        if (zdCoObj(zoid, (CoObjCC *)other->tail_coobjs[i])) {
            secondary_hit = 1;
        }
    }
    if (zdCoObj(zoid, (CoObjCC *)&other->l_arm2_coobj)) {
        secondary_hit = 1;
    }
    if (zdCoObj(zoid, (CoObjCC *)&other->r_arm2_coobj)) {
        secondary_hit = 1;
    }
    if (zdCoObj(zoid, (CoObjCC *)&other->l_leg2_coobj)) {
        secondary_hit = 1;
    }
    if (zdCoObj(zoid, (CoObjCC *)&other->r_leg2_coobj)) {
        secondary_hit = 1;
    }
    if (zdCoObj(zoid, (CoObjCC *)&other->neck_coobj) != 0) {
        hit = 1;
    }
    if (zdCoObj(zoid, (CoObjCC *)&other->bust_coobj) != 0) {
        hit = 1;
    }
    if (zdCoObj(zoid, (CoObjCC *)&other->hip_coobj) != 0) {
        hit = 1;
    }
    if (zdCoObj(zoid, (CoObjCC *)&other->l_arm1_coobj) != 0) {
        hit = 1;
    }
    if (zdCoObj(zoid, (CoObjCC *)&other->r_arm1_coobj) != 0) {
        hit = 1;
    }
    if (zdCoObj(zoid, (CoObjCC *)&other->l_leg1_coobj) != 0) {
        hit = 1;
    }
    if (zdCoObj(zoid, (CoObjCC *)&other->r_leg1_coobj) != 0) {
        hit = 1;
    }
    return hit;
}

#pragma push
#pragma dont_inline off
#pragma auto_inline off
f32 zdCoCoMinR0(u8 *pa, u8 *pb, Vec3 *direction, void *amax, void *bmax)
{
#define a ((CoObj3 *)pa)
#define b ((CoObj3 *)pb)
#define a_max ((s32)(sptr)amax)
#define b_max ((s32)(sptr)bmax)
    HSD_JObj *ja;
    HSD_JObj *jb;
    f32 distance;
    f32 radius;
    f32 depth;
    f32 delta;
    s32 i;

    if (a == (void *)0) {
        return 0.0f;
    }
    if (b == (void *)0) {
        return 0.0f;
    }
    ja = *(HSD_JObj **)a;
    jb = *(HSD_JObj **)b;
    if (ja == (void *)0) {
        return 0.0f;
    }
    if (jb == (void *)0) {
        return 0.0f;
    }
    distance = 0.0f;
    for (i = 0; i < 3; i++) {
        delta = ja->matrix[i][3] - jb->matrix[i][3];
        distance += delta * delta;
        ((f32 *)direction)[i] = delta;
    }
    distance = sjSqrtf(distance);
    if (0.0f == distance) {
        return 0.0f;
    }
    radius = a->minimum_scale;
    if (a_max == 1) {
        radius = a->maximum_scale;
    }
    if (b_max == 0) {
        radius += b->minimum_scale;
    } else {
        radius += b->maximum_scale;
    }
    depth = radius - distance;
    if (depth <= 0.0f) {
        return 0.0f;
    }
    for (i = 0; i < 3; i++) {
        ((f32 *)direction)[i] = ((f32 *)direction)[i] * depth / distance;
    }
    return depth;
#undef a
#undef b
#undef a_max
#undef b_max
}
#pragma pop
extern f32 zdCoCoMinR0(u8 *a, u8 *b, Vec3 *direction, void *c, void *d);
extern f32 sLenPoint3dR(f32 *point);


f32 zdCoCoMinR(ZoidState *a, ZoidState *b)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return zdCoCoMinR_vs3(a, b);
#endif
    f32 distance[6][6];
    u8 *parts_a[9];
    u8 *parts_b[9];
    Vec3 direction;
    Vec3 push;
    u8 *part_a;
    u8 *part_b;
    u8 *info_a;
    u8 *info_b;
    u8 *ctrl_a;
    u8 *ctrl_b;
    void *vec_a;
    void *vec_b;
    s32 flag_a;
    s32 flag_b;
    s32 i;
    s32 j;
    s32 k;
    f32 d;
    f32 max;
    f32 d2;
    f32 plus;
    f32 minus;
    f32 mass_a;
    f32 mass_b;
    f32 total;

    part_a = 0;
    part_b = 0;
    info_a = (u8 *)a->slider_info;
    ctrl_a = (u8 *)a->field_2090;
    ctrl_b = (u8 *)b->field_2090;
    vec_a = *(void **)(ctrl_a + 0x150);
    vec_b = *(void **)(ctrl_b + 0x150);
    info_b = (u8 *)b->slider_info;
    if (info_a != 0) {
        if (info_a[0x70D] == 0)
            part_a = a->hip_coobj;
        if (info_a[0x70D] == 2)
            part_a = a->bust_coobj;
    }
    if (info_b != 0) {
        if (info_b[0x70D] == 0)
            part_b = b->hip_coobj;
        if (info_b[0x70D] == 2)
            part_b = b->bust_coobj;
    }
    flag_a = 0;
    if (part_a != 0 && *(u32 *)(part_a + CO_OFF(0x18)) != 0)
        flag_a = 1;
    flag_b = 0;
    if (part_b != 0 && *(u32 *)(part_b + CO_OFF(0x18)) != 0)
        flag_b = 1;
    parts_a[0] = a->hip_coobj;
    parts_b[0] = b->hip_coobj;
    parts_a[1] = a->bust_coobj;
    parts_b[1] = b->bust_coobj;
    parts_a[2] = a->neck_coobj;
    parts_b[2] = b->neck_coobj;
    parts_a[3] = a->r_leg1_coobj;
    parts_b[3] = b->r_leg1_coobj;
    parts_a[4] = a->l_leg1_coobj;
    parts_b[4] = b->l_leg1_coobj;
    parts_a[5] = a->head_coobj;
    parts_b[5] = b->head_coobj;
    for (k = 0; k < 3; k++)
        (&push.x)[k] = 0.0f;
    max = -1.0f;
    for (i = 0; i < 6; i++) {
        for (j = 0; j < 6; j++) {
            d = zdCoCoMinR0(parts_a[i], parts_b[j], &direction, vec_a, vec_b);
            distance[i][j] = d;
            if (0.0f != d && (-1.0f == max || max < d)) {
                max = d;
                for (k = 0; k < 3; k++)
                    (&push.x)[k] = (&direction.x)[k];
            }
        }
    }
    if (flag_a != 0 && flag_b != 0)
        return 0.0f;
    if (max <= 0.0f)
        return 0.0f;
    d = sLenPoint3dR(&push.x);
    if (d <= lit_1423[0])
        return 0.0f;
    if (max > lit_2740[0]) {
        max = 1.0f;
        for (k = 0; k < 3; k++)
            (&push.x)[k] *= max / d;
    }
    mass_a = a->field_20C0;
    mass_b = b->field_20C0;
    total = mass_a + mass_b;
    if (total <= 0.1) {
        mass_a = 1.0f;
        mass_b = 1.0f;
        total = 2.0f;
    }
    if (flag_a != 0) {
        mass_a = 0.0f;
        mass_b = 1.0f;
        total = 1.0f;
    }
    if (flag_b != 0) {
        mass_a = 1.0f;
        mass_b = 0.0f;
        total = 1.0f;
    }
    mass_a = mass_a / total;
    mass_b = mass_b / total;
    for (k = 0; k < 3; k++) {
        d2 = (&push.x)[k];
        plus = d2;
        minus = d2;
        a->position[k] += plus * mass_b;
        b->position[k] -= minus * mass_a;
    }
    plus = zdColPosY(a->position, 0);
    if (a->position[1] < plus)
        a->position[1] = plus;
    minus = zdColPosY(b->position, 0);
    if (b->position[1] < minus)
        b->position[1] = minus;
    return max;
}

extern s32 zdAtkZdZdDmgHp(ZoidState *zoid);
extern s32 ZoidZdCoAtack(void *attack, ZoidState *zoid, s32 effect, s32 damage);
extern void ZoidCoAtackDmg(ZoidState *zoid, void *attack, ZoidState *target, s32 hit);
extern s32 ZoidWpCoAtk(void *attack, ZoidState *zoid, s32 a, s32 b);
extern void ZoidCoWpAtackDmg(Weapon3 *weapon, void *inverse, ZoidState *zoid);
extern s32 ZoidZdCoObj(ZoidState *zoid, ZoidState *other);
extern f32 zdCoCoMinR(ZoidState *zoid, ZoidState *other);
#define Zoid ((ZoidState *)Zoid)

#pragma push
#pragma dont_inline off
f32 HSD_JObjGetScaleX(HSD_JObj *jobj)
{
    jobj ? (void)0 : __assert(lit_485, 899, lit_486);
    return jobj->scale.x;
}

f32 HSD_JObjGetScaleY(HSD_JObj *jobj)
{
    jobj ? (void)0 : __assert(lit_485, 911, lit_486);
    return jobj->scale.y;
}

f32 HSD_JObjGetScaleZ(HSD_JObj *jobj)
{
    jobj ? (void)0 : __assert(lit_485, 923, lit_486);
    return jobj->scale.z;
}


void ZoidZdAll(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidZdAll_vs3(); return; }
#endif
    s32 team;
    s32 attack_index;
    s32 type;
    s32 damage;
    s32 attack_effect;
    s32 weapon_b;
    s32 weapon_a;
    s32 i;
    ZoidState *other2;
    HSD_JObj *ajoint;
    s32 k2;
    s32 hit;
    Weapon3 *weapon;
    ZoidState *other;
    ZoidState *zoid;
    ZoidAttackObject *attack;
    s32 j;
    HSD_JObj *jobj;
    s32 k;
    f32 ratio;
    f32 range;

    for (i = 0; i < 16; i++) {
        zoid = &Zoid[i];
        hit = 0;
        if (zoid->joint == (void *)0) {
            continue;
        }
        attack_index = -1;
        type = zoid->type;
        if (zoid->action >= 13 && zoid->action <= 22) {
            attack_index = zoid->action - 13;
        }
        if (zoid->jump_phase != 0 && zoid->jump_attack_phase != 0) {
            attack_index = 5;
        }
        if (attack_index != -1) {
            attack_effect = Tea_zoiddat[type].attack_hit_effects[attack_index];
        } else {
            attack_effect = Tea_zoiddat[type].attack_hit_effects[11];
        }
        damage = zdAtkZdZdDmgHp(zoid);
        for (j = 0; j < 16; j++) {
            if (i == j || zoid->contact[j] == 0 || (other = &Zoid[j])->joint == (void *)0 || other->field_1E50 != 0) {
                continue;
            }
            for (k = 0; k < 10; k++) {
                attack = &zoid->attack_objects[k];
                (void)hit;
                (void)hit;
                if (attack == (void *)0 || (ajoint = attack->joint) == (void *)0) {
                    continue;
                }
                if ((s8)attack->touched[j] != 0) {
                    continue;
                }
                if (ajoint->scale.x <= 0.1 || ajoint->scale.y <= 0.1 || ajoint->scale.z <= 0.1) {
                    continue;
                }
                if (gameStartF != 0) {
                    continue;
                }
                if (gametime < 15) {
                    continue;
                }
                if (other->armor < 1) {
                    other->armor = 1;
                }
                ratio = 10.0 * (f32)damage / (f32)other->armor;
                if ((hit = ZoidZdCoAtack(attack, other, attack_effect, (s32)ratio))) {
                    attack->touched[j] = 1;
                    ZoidCoAtackDmg(zoid, attack, other, hit);
                }
            }
            if (hit != 0) {
                break;
            }
        }
    }

    for (i = 0; i < 16; i++) {
        zoid = &Zoid[i];
        if (zoid->joint == (void *)0) {
            continue;
        }
        hit = 0;
        for (j = 0; j < 100; j++) {
            weapon = &sWeapon[j];
            (void)other;
            if (weapon->active == 0 || weapon->owner == zoid) {
                continue;
            }
            for (k = 0; k < 12; k++) {
                jobj = weapon->inverses[k].joint;
                weapon_a = Tea_partsdat[weapon->type].hit_b;
                weapon_b = Tea_partsdat[weapon->type].hit_a;
                if (jobj == (void *)0) {
                    continue;
                }
                if (HSD_JObjGetScaleX(jobj) < 0.1) {
                    continue;
                }
                if (HSD_JObjGetScaleY(jobj) < 0.1) {
                    continue;
                }
                if (HSD_JObjGetScaleZ(jobj) < 0.1) {
                    continue;
                }
                if (gameStartF != 0) {
                    continue;
                }
                if (gametime < 15) {
                    continue;
                }
                if ((hit = ZoidWpCoAtk(&weapon->inverses[k], zoid, weapon_a, weapon_b))) {
                    ZoidCoWpAtackDmg(weapon, &weapon->inverses[k], zoid);
                    break;
                }
            }
            if (hit != 0) {
                break;
            }
        }
    }

    for (i = 0; i < 16; i++) {
        zoid = &Zoid[i];
        if (zoid->joint != (void *)0) {
            zoid->field_1EB2 = zoid->field_1EB0;
            zoid->field_1EB0 = 0;
        }
    }
    for (i = 0; i < 16; i++) {
        zoid = &Zoid[i];
        if (zoid->joint == (void *)0) {
            continue;
        }
        for (j = i; j < 16; j++) {
            if (i == j || zoid->contact[j] == 0 || (other = &Zoid[j])->joint == (void *)0) {
                continue;
            }
            if (ZoidZdCoObj(zoid, other) == 0) {
                continue;
            }
            zdCoCoMinR(zoid, other);
            zoid->field_1EB0 |= bitTBL[j];
            other->field_1EB0 |= bitTBL[i];
            ZoidCopyAnim(zoid);
            ZoidCopyAnim(other);
            zoid->interpolation_remaining = 10;
            zoid->interpolation_duration = 15;
            other->interpolation_remaining = 10;
            other->interpolation_duration = 15;
        }
    }

    for (i = 0; i < 16; i++) {
        zoid = &Zoid[i];
        if (zoid->joint == (void *)0) {
            continue;
        }
        type = zoid->type;
        range = zoid->field_1EF8;
        for (j = 0; j < 16; j++) {
            zoid->target_visibility[j] = 0;
            if (i == j || (other = &Zoid[j])->joint == (void *)0) {
                continue;
            }
            if (zoid->slot == other->slot) {
                zoid->target_visibility[j] = 1;
            } else if (!(range < zoid->distances[j]) && other->stel_state != 2 && zoid->enemy_smoke_timer == 0) {
                zoid->target_visibility[j] = 1;
            }
            if (j == 0)
                AI_TRACE("[ai radar] z=%d player_distance=%.1f range=%.1f visible=%d stealth=%d smoke=%d pos=(%.1f,%.1f)\n",
                         i, zoid->distances[j], (f32)range, zoid->target_visibility[j],
                         other->stel_state, zoid->enemy_smoke_timer, zoid->position[0], zoid->position[2]);
        }
    }

    for (i = 0; i < 16; i++) {
        zoid = &Zoid[i];
        if (zoid->joint == (void *)0) {
            continue;
        }
        team = zoid->slot;
        if (zoid->enemy_smoke_timer != 0) {
            continue;
        }
        for (j = 0; j < 16; j++) {
            if (i == j || zoid->target_visibility[j] == 0) {
                continue;
            }
            for (k2 = 0; k2 < 16; k2++) {
                if (i != k2 && j != k2 && team == (other2 = &Zoid[k2])->slot) {
                    other2->target_visibility[j] = 1;
                    (void)other2;
                }
            }
        }
    }

    for (i = 0; i < 16; i++) {
        zoid = &Zoid[i];
        if (zoid->joint == (void *)0) {
            continue;
        }
        if (zoid->target_pending != 0) {
            if (zoid->target_visibility[zoid->target_slot] == 0) {
                zoid->target_pending = 0;
            }
            if (zoid->distances[zoid->target_slot] > zoid->search_range) {
                zoid->target_pending = 0;
            }
        }
    }
}
#pragma pop
#undef Zoid
#define co ((CoObj *)object)
void zdDownBodyCoMove(void *object, f32 *move)
{
    s32 i;
    HSD_JObj *base;

    if (co == 0) {
        return;
    }
    if (co->joint == 0) {
        return;
    }
    if (move == 0) {
        return;
    }
    base = co->base_joint;
    if (base == 0) {
        return;
    }
    for (i = 0; i < 3; i++) {
        base->matrix[i][3] += move[i];
        co->joint->matrix[i][3] += move[i];
    }
    sGlobal2Local(co->base_joint);
}
#undef co
extern void zdDownBodyCoMove(void *object, f32 *move);

void zdDownBodyMove(ZoidState *zoid, f32 *move)
{
    s32 i;

    if (zoid == 0)
        return;
    if (zoid->joint == 0)
        return;
    if (move == 0)
        return;
    for (i = 0; i < 3; i++) {
        zoid->joint->matrix[i][3] += move[i];
        zoid->position[i] += move[i];
    }
    zdDownBodyCoMove(zoid->head_coobj, move);
    zdDownBodyCoMove(zoid->neck_coobj, move);
    zdDownBodyCoMove(zoid->bust_coobj, move);
    zdDownBodyCoMove(zoid->hip_coobj, move);
    zdDownBodyCoMove(zoid->l_arm1_coobj, move);
    zdDownBodyCoMove(zoid->r_arm1_coobj, move);
    zdDownBodyCoMove(zoid->l_leg1_coobj, move);
    zdDownBodyCoMove(zoid->r_leg1_coobj, move);
    zdDownBodyCoMove(zoid->l_arm2_coobj, move);
    zdDownBodyCoMove(zoid->r_arm2_coobj, move);
    zdDownBodyCoMove(zoid->l_leg2_coobj, move);
    zdDownBodyCoMove(zoid->r_leg2_coobj, move);
    zdDownBodyCoMove(zoid->tail_coobjs[0], move);
    zdDownBodyCoMove(zoid->tail_coobjs[1], move);
}
extern f32 *grdcGetNormal(u16 selector);
extern void zdDownBodyMove(ZoidState *zoid, f32 *move);

#pragma push
#pragma dont_inline off
f32 zdDownBody(ZoidState *zoid, CoObj *co)
{
    Vec3 position;
    u16 sel;
    f32 slide[3];
    f32 radius;
    f32 floor_y;
    f32 depth;
    f32 s;
    f32 *normal;
    s32 i;

    if (zoid == (void *)0)
        return 0.0f;
    if (zoid->joint == (void *)0)
        return 0.0f;
    if (co == (void *)0)
        return 0.0f;
    if (co->joint == (void *)0)
        return 0.0f;
    if (co->base_joint == (void *)0)
        return 0.0f;
    radius = co->minimum_scale;
    for (i = 0; i < 3; i++) {
        (&position.x)[i] = co->joint->matrix[i][3];
    }
    floor_y = zdColPosY(&position.x, &sel);
    depth = floor_y - (position.y - radius);
    if (depth < -0.1)
        depth = -0.1f;
    if (depth > 0.1)
        depth = 0.1f;
    co->base_joint->matrix[1][3] += depth;
    if (co->base_joint->matrix[1][3] < floor_y)
        co->base_joint->matrix[1][3] = floor_y;
    normal = grdcGetNormal(sel);
    if (normal != 0 && normal[1] < 0.5) {
        for (i = 0; i < 3; i++) {
            s = 0.02 * normal[i];
            slide[i] = s;
        }
        zdDownBodyMove(zoid, slide);
    }
    sGlobal2Local(co->base_joint);
    HSD_JObjSetScaleX(co->base_joint, 1.0f);
    HSD_JObjSetScaleY(co->base_joint, 1.0f);
    HSD_JObjSetScaleZ(co->base_joint, 1.0f);
    return depth;
}
#pragma pop
namespace { extern const f64 lit_4774[1]; }

#pragma push
#pragma dont_inline off
void zdDownBodyIK(ZoidState *zoid, CoObj *co, f32 offset)
{
    Vec3 position;
    u16 sel;
    f32 slide[3];
    f32 floor_y;
    f32 depth;
    f32 s;
    f32 *normal;
    HSD_JObj *joint;
    s32 i;

    joint = co->joint;
    if (joint == 0)
        return;
    if (zoid == (void *)0)
        return;
    if (zoid->joint == (void *)0)
        return;
    for (i = 0; i < 3; i++) {
        (&position.x)[i] = joint->matrix[i][3];
    }
    floor_y = zdColPosY(&position.x, &sel);
    depth = floor_y - (position.y + offset);
    if (depth < -0.1)
        depth = -0.1f;
    if (depth > 0.1)
        depth = 0.1f;
    joint->matrix[1][3] += depth;
    normal = grdcGetNormal(sel);
    if (normal != 0 && normal[1] < 0.5) {
        for (i = 0; i < 3; i++) {
            s = lit_4774[0] * normal[i];
            slide[i] = s;
        }
        zdDownBodyMove(zoid, slide);
    }
    sGlobal2Local(joint);
    HSD_JObjSetScaleX(joint, 1.0f);
    HSD_JObjSetScaleY(joint, 1.0f);
    HSD_JObjSetScaleZ(joint, 1.0f);
}
#pragma pop
namespace { extern const f32 lit_4813[1]; }
extern f32 beSide(f32 value, f32 target, f32 step);


void ZoidDownBody(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidDownBody_vs3(zoid); return; }
#endif
    f32 cur[3];
    void *anim;
    u16 *info;
    HSD_JObj *joint;
    s32 i;
    f32 y;
    f32 ground;
    f32 sum;

    if (zoid == (void *)0)
        return;
    if (zoid->joint == (void *)0)
        return;
    info = zoid->slider_info;
    anim = zoid->anim_data;
    if (info == 0)
        return;
    if (zoid->death_pending == 0)
        return;
    joint = 0;
    if (joint == 0)
        joint = *(HSD_JObj **)zoid->hip_coobj;
    if (joint == 0)
        joint = zoid->buckle_joint;
    if (joint == 0)
        joint = zoid->camera_joint;
    y = zoid->position[1];
    ground = zdColPosY(zoid->position, 0);
    if (y > ground) {
        if (y - ground < 1.0f)
            zoid->launch_velocity[1] = 0.0f;
        if (zoid->launch_velocity[1] > 0.0f)
            zoid->launch_velocity[1] = 0.0f;
        zoid->launch_velocity[1] -= 0.025;
        zoid->position[1] += zoid->launch_velocity[1];
    }
    if (zoid->ground_normal != 0) {
        zoid->position[0] += lit_1423[0] * zoid->ground_normal[0];
        zoid->position[2] += lit_1423[0] * zoid->ground_normal[2];
    }
    y = y;
    sum = 0.0f;
    sum += zdDownBody(zoid, (CoObj *)zoid->head_coobj);
    sum += zdDownBody(zoid, (CoObj *)zoid->neck_coobj);
    sum += zdDownBody(zoid, (CoObj *)zoid->hip_coobj);
    sum += zdDownBody(zoid, (CoObj *)zoid->tail_coobjs[0]);
    sum += zdDownBody(zoid, (CoObj *)zoid->tail_coobjs[1]);
    zdDownBodyIK(zoid, (CoObj *)&zoid->feet[0], 0.0f);
    zdDownBodyIK(zoid, (CoObj *)&zoid->feet[1], 0.0f);
    zdDownBodyIK(zoid, (CoObj *)&zoid->feet[2], zoid->feet[2].offset);
    zdDownBodyIK(zoid, (CoObj *)&zoid->feet[3], zoid->feet[3].offset);
    if (zoid->death_started == 0)
        zoid->position[1] += sum / 10.0f;
    zdSetXYZ(zoid);
    sMakeMatrix(zoid->joint);
    for (i = 0; i < 3; i++)
        cur[i] = joint->matrix[i][3];
    ground = zdColPosY(cur, 0);
    y = ground - (cur[1] - 0.7);
    if (y > 0.0f) {
        zoid->height_offset += y;
        if (zoid->height_offset > 2.0f)
            zoid->height_offset = 2.0f;
    }
    if (((u8 *)info)[0x70B] & 4)
        zoid->height_offset = beSide(zoid->height_offset, 0.0f, lit_4813[0]);
    zdSetXYZ(zoid);
    sMakeMatrix(zoid->joint);
}
void zdGrdCoON(ZoidState *zoid, CoObj *co, s32 flag)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { zdGrdCoON_vs3(zoid, co, flag); return; }
#endif
    u16 selector;
    f32 position[3];
    f32 depth;
    f32 height;
    s32 axis;

    if (co != (void *)0 && co->joint != (void *)0) {
        for (axis = 0; axis < 3; axis++) {
            position[axis] = co->joint->matrix[axis][3];
        }
        depth = zdColPosY(position, &selector);
        if (selector == 0xFFFF) {
            return;
        }
        co->ground_y = depth;
        height = depth - position[1];
        if (height >= 0.0f) {
            zoid->grounded = 1;
            if (zoid->max_ground_depth < height) {
                zoid->max_ground_depth = height;
            }
        }
        if (flag != 0 && (u32)co->ground_contact != 0) {
            zoid->grounded = 1;
        }
    }
}
extern void zdGrdCoON(ZoidState *zoid, CoObj *object, s32 mode);


void ZoidGrdON(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidGrdON_vs3(zoid); return; }
#endif
    ZoidControlData *control;

    control = (ZoidControlData *)zoid->anim_data;
    if (control != 0 && zoid != (void *)0 && zoid->joint != (void *)0) {
        zoid->grounded = 0;
        zoid->max_ground_depth = 0.0f;
        zdGrdCoON(zoid, (CoObj *)zoid->body_coobj, 0);
        zdGrdCoON(zoid, (CoObj *)zoid->head_coobj, control->ground_modes[0] >= 2);
        zdGrdCoON(zoid, (CoObj *)zoid->neck_coobj, control->ground_modes[1] >= 2);
        zdGrdCoON(zoid, (CoObj *)zoid->bust_coobj, 1);
        zdGrdCoON(zoid, (CoObj *)zoid->hip_coobj, 1);
        zdGrdCoON(zoid, (CoObj *)zoid->l_arm1_coobj, 1);
        zdGrdCoON(zoid, (CoObj *)zoid->r_arm1_coobj, 1);
        zdGrdCoON(zoid, (CoObj *)zoid->l_leg1_coobj, 1);
        zdGrdCoON(zoid, (CoObj *)zoid->r_leg1_coobj, 1);
        zdGrdCoON(zoid, (CoObj *)zoid->l_arm2_coobj, 0);
        zdGrdCoON(zoid, (CoObj *)zoid->r_arm2_coobj, 0);
        zdGrdCoON(zoid, (CoObj *)zoid->l_leg2_coobj, 0);
        zdGrdCoON(zoid, (CoObj *)zoid->r_leg2_coobj, 0);
        if (zoid->grounded != 0) {
            zoid->grounded_frames++;
        } else {
            zoid->grounded_frames = 0;
        }
    }
}

#pragma force_active on
namespace { __declspec(section ".sdata2") extern const f64 lit_4774[1] = { 0.015 }; }
namespace { __declspec(section ".sdata2") extern const f32 lit_4813[1] = { 0.075f }; }
#pragma force_active off

}
