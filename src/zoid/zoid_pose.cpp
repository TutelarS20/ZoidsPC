extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "zoid_internal.h"
#include "ground_collision.h"

extern void sGlobal2Local(HSD_JObj *joint);
extern void HSD_JObjSetMtxDirtySub(HSD_JObj *joint);

#pragma push
#pragma dont_inline off


void ZoidTo(ZoidState *zoid, ZoidLimb *limb, s32 ground)
{
    HSD_JObj *joint;
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidTo_vs3(zoid, limb, ground); return; }
#endif
    f32 y;
    f32 *position;
    f32 saved[3];
    s32 i;

    if (zoid == (void *)0)
        return;
    if (zoid->joint == (void *)0)
        return;
    if (limb == (void *)0)
        return;
    joint = limb->joint;
    if (joint == (void *)0)
        return;
    position = limb->position;
    for (i = 0; i < 3; i++)
        saved[i] = joint->matrix[i][3];
    for (i = 0; i < 3; i++)
        position[i] = joint->matrix[i][3];
    y = zdColPosY(position, 0);
    if (position[1] < y)
        position[1] = y;
    for (i = 0; i < 3; i++)
        joint->matrix[i][3] = position[i];
    sGlobal2Local(joint);
    HSD_JObjSetScaleX(joint, 1.0f);
    HSD_JObjSetScaleY(joint, 1.0f);
    HSD_JObjSetScaleZ(joint, 1.0f);
}
#pragma pop
extern void sLinier3d(f32 *current, f32 *target, f32 fraction);

#pragma push
#pragma dont_inline off
void ZoidToF(ZoidLimb *limb, ZoidLimb *target, f32 rate)
{
    HSD_JObj *joint;
    HSD_JObj *target_joint;
    f32 *to;
    f32 *from;
    s32 i;

    if (limb == (void *)0) {
        return;
    }
    if (target == (void *)0) {
        return;
    }
    joint = limb->joint;
    target_joint = target->joint;
    if (joint == (void *)0) {
        return;
    }
    if (target_joint == (void *)0) {
        return;
    }
    from = (f32 *)target;
    to = (f32 *)limb;
    sLinier3d(to, from, rate);
    for (i = 0; i < 3; i++) {
        joint->matrix[i][3] = to[i];
    }
    sGlobal2Local(joint);
    HSD_JObjSetScaleX(joint, 1.0f);
    HSD_JObjSetScaleY(joint, 1.0f);
    HSD_JObjSetScaleZ(joint, 1.0f);
}
#pragma pop
extern void sLinier3d(f32 *current, f32 *target, f32 fraction);

#pragma push
#pragma dont_inline off
void ZoidToDownF(ZoidLimb *limb, ZoidLimb *target, f32 rate)
{
    HSD_JObj *joint;
    HSD_JObj *target_joint;
    f32 *to;
    f32 *from;
    s32 k;

    if (limb == (void *)0)
        return;
    if (target == (void *)0)
        return;
    joint = limb->joint;
    target_joint = target->joint;
    if (joint == (void *)0)
        return;
    if (target_joint == (void *)0)
        return;
    to = target->position;
    from = limb->position;
    to[1] = zdColPosY(to, 0);
    sLinier3d(from, to, rate);
    for (k = 0; k < 3; k++)
        joint->matrix[k][3] = from[k];
    sGlobal2Local(joint);
    HSD_JObjSetScaleX(joint, 1.0f);
    HSD_JObjSetScaleY(joint, 1.0f);
    HSD_JObjSetScaleZ(joint, 1.0f);
}
#pragma pop
extern s32 gameStartTm;

typedef struct FlyLimbs {
    u8 pad_000[0x70];
    ZoidLimb limbs[9];
} FlyLimbs;

#define Zoid ((ZoidState *)Zoid)


void ZoidToFly(ZoidState *zoid)
{
    s32 flag;
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidToFly_vs3(zoid); return; }
#endif
    f32 rate;
    s32 i;

    flag = 0;
    rate = 0.1f;
    if (zoid->action >= 0xD && zoid->action <= 0x16) {
        flag = 1;
    }
    if (flag != 0) {
        rate = 1.0f;
    }
    if (gameStartTm < 4 && zoid->action == 0x32) {
        rate = 1.0f;
    }
    ZoidTo(zoid, &((FlyLimbs *)zoid)->limbs[8], flag);
    if (zoid->death_pending != 0) {
        ZoidToDownF(&((FlyLimbs *)zoid)->limbs[1], &((FlyLimbs *)zoid)->limbs[8], rate);
    } else {
        ZoidToF(&((FlyLimbs *)zoid)->limbs[1], &((FlyLimbs *)zoid)->limbs[8], rate);
    }
    for (i = 2; i < 8; i++) {
        if (zoid->death_pending != 0) {
            ZoidToDownF(&((FlyLimbs *)zoid)->limbs[i], &((FlyLimbs *)zoid)->limbs[i - 1], rate);
        } else {
            ZoidToF(&((FlyLimbs *)zoid)->limbs[i], &((FlyLimbs *)zoid)->limbs[i - 1], rate);
        }
    }
}
#undef Zoid
#pragma push
#pragma dont_inline off
#pragma auto_inline off

f32 absf(f32 value)
{
    *(u32 *)&value &= 0x7FFFFFFF;
    return value;
}

#ifdef ZOIDS_PORT64
extern "C" void port_zoid_pose_root_before(HSD_JObj *root);
extern "C" void port_zoid_pose_root_after(HSD_JObj *root);
#endif

void zdSetXYZ(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) {
        if (port_menu_scene_active()) port_zoid_pose_root_before(zoid->joint);
        zdSetXYZ_vs3(zoid);
        if (port_menu_scene_active()) port_zoid_pose_root_after(zoid->joint);
        return;
    }
#endif
    HSD_JObjSetTranslateX(zoid->joint, zoid->position[0]);
    HSD_JObjSetTranslateY(zoid->joint, zoid->position[1] + zoid->height_offset);
    HSD_JObjSetTranslateZ(zoid->joint, zoid->position[2]);
    HSD_JObjSetRotationY(zoid->joint, zoid->heading);
    HSD_JObjSetRotationX(zoid->joint, zoid->high_angle);
}
#pragma pop

void zdGetBodyPt(ZoidState *zoid, Vec3 *point)
{
    HSD_JObj *joint;
    s32 i;

    for (i = 0; i < 3; i++) {
        ((f32 *)point)[i] = zoid->position[i];
    }
    joint = zoid->buckle_joint;
    if (joint == (void *)0) {
        joint = *(HSD_JObj **)zoid->bust_coobj;
    }
    if (joint == (void *)0) {
        joint = *(HSD_JObj **)zoid->hip_coobj;
    }
    if (joint == (void *)0) {
        joint = *(HSD_JObj **)zoid->body_coobj;
    }
    if (joint == (void *)0) {
        joint = *(HSD_JObj **)zoid->bust_coobj;
    }
    if (joint == (void *)0) {
        return;
    }
    for (i = 0; i < 3; i++) {
        ((f32 *)point)[i] = joint->matrix[i][3];
    }
}
extern void ik3dOn(ZoidState *zoid, FootJoint *foot);
extern void HSD_JObjAnimAll(HSD_JObj *joint);


void zdChgNormal(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { zdChgNormal_vs3(zoid); return; }
#endif
    ZoidControlData *control;
    Vec3 body;
    Vec3 body2;
    f32 ground;
    f32 depth;

    if (zoid != (void *)0 && zoid->joint != (void *)0) {
        control = (ZoidControlData *)zoid->anim_data;
        zdSetXYZ(zoid);
        sMakeMatrix(zoid->joint);
        zdGetBodyPt(zoid, &body);
        ZoidSetAnim(zoid, 1);
        zdLinierTm(zoid, 30);
        zoid->height_offset_speed = 0.0f;
        zoid->displacement[1] = 0.0f;
        ground = zdColPosY(zoid->position, 0);
        depth = ground - zoid->position[1];
        if (depth > 0.0f) {
            zoid->field_1C24[1] = ground;
            zoid->position[1] = ground;
            zoid->height_offset -= depth;
        }
        zoid->height_offset = 0.0f;
        zdSetXYZ(zoid);
        HSD_JObjAnimAll(zoid->joint);
        zdSetXYZ(zoid);
        body2.y = zoid->field_1BF8 + (zoid->position[1] + zoid->height_offset);
        zoid->field_1C34 = 0;
        depth = body2.y - body.y;
        if (depth > 0.0f) {
            zoid->height_offset -= depth;
        }
        zdSetXYZ(zoid);
        sMakeMatrix(zoid->joint);
        ik3dOn(zoid, &zoid->feet[2]);
        ik3dOn(zoid, &zoid->feet[3]);
        if (control->field_00F4 != 2) {
            ik3dOn(zoid, &zoid->feet[0]);
            ik3dOn(zoid, &zoid->feet[1]);
        }
        zdLinierReset(zoid, zoid->feet[2].joint);
        zdLinierReset(zoid, zoid->feet[3].joint);
        if (control->field_00F4 != 2) {
            zdLinierReset(zoid, zoid->feet[0].joint);
            zdLinierReset(zoid, zoid->feet[1].joint);
        }
        zoid->action = 0;
        zoid->requested_action = 0;
        zoid->displacement[0] = 0.0f;
        zoid->displacement[2] = 0.0f;
    }
}


}
