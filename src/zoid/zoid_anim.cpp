extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "zoid_internal.h"
#include "ground_collision.h"

#define Zoid ((ZoidState *)Zoid)

void ZoidCopyAnim1(HSD_JObj *joint, JointPose *pose)
{
    s32 row, column;
    if (joint != (void *)0 && pose != (void *)0) {
        pose->rotation[0] = joint->rotation[0];
        pose->rotation[1] = joint->rotation[1];
        pose->rotation[2] = joint->rotation[2];
        pose->translation.x = joint->translation.x;
        pose->translation.y = joint->translation.y;
        pose->translation.z = joint->translation.z;
        pose->scale.x = joint->scale.x;
        pose->scale.y = joint->scale.y;
        pose->scale.z = joint->scale.z;
        for (row = 0; row < 3; row++) {
            for (column = 0; column < 4; column++) {
                pose->matrix[row][column] = joint->matrix[row][column];
            }
        }
        if ((joint->flags & 0x1000) != 0)
            return;
        joint = joint->child;
        pose = pose->child;
        while (joint != 0) {
            if (joint == (void *)0 || pose == (void *)0)
                return;
            ZoidCopyAnim1(joint, pose);
            joint = joint->next;
            pose = pose->next;
        }
    }
}
#undef Zoid

void ZoidCopyAnim(ZoidState *zoid)
{
    ZoidCopyAnim1(zoid->joint, zoid->pose);
}
extern f32 sLiner(f32 value, f32 target, f32 fraction);


void ZoidLinerAnimXor(HSD_JObj *joint, JointPose *pose, f32 fraction, ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidLinerAnimXor_vs3(joint, pose, fraction, zoid); return; }
#endif
    s32 index;
    s32 row;
    s32 col;

    if (joint == (void *)0) {
        return;
    }
    if (pose == (void *)0) {
        return;
    }
    for (index = 0; index < 10; index++) {
        if (zoid->attack_objects[index].joint == joint) {
            return;
        }
    }
    if (zoid->spik_joints[5] == joint) {
        return;
    }
    joint->translation.x = sLiner(joint->translation.x, pose->translation.x, fraction);
    joint->translation.y = sLiner(joint->translation.y, pose->translation.y, fraction);
    joint->translation.z = sLiner(joint->translation.z, pose->translation.z, fraction);
    joint->rotation[0] = sLiner(joint->rotation[0], pose->rotation[0], fraction);
    joint->rotation[1] = sLiner(joint->rotation[1], pose->rotation[1], fraction);
    joint->rotation[2] = sLiner(joint->rotation[2], pose->rotation[2], fraction);
    joint->scale.x = sLiner(joint->scale.x, pose->scale.x, fraction);
    joint->scale.y = sLiner(joint->scale.y, pose->scale.y, fraction);
    joint->scale.z = sLiner(joint->scale.z, pose->scale.z, fraction);
    for (row = 0; row < 3; row++) {
        for (col = 0; col < 4; col++) {
            joint->matrix[row][col] = sLiner(joint->matrix[row][col], pose->matrix[row][col], fraction);
        }
    }
    if (joint->flags & 0x1000) {
        return;
    }
    joint = joint->child;
    pose = pose->child;
    while (joint != 0) {
        if (joint == (void *)0 || pose == (void *)0) {
            return;
        }
        ZoidLinerAnimXor(joint, pose, fraction, zoid);
        joint = joint->next;
        pose = pose->next;
    }
}
void ZoidLinerAnimNextXor(HSD_JObj *joint, JointPose *pose, f32 fraction, ZoidState *zoid)
{
    while (joint != 0 && pose != 0) {
        ZoidLinerAnimXor(joint, pose, fraction, zoid);
        joint = joint->next;
        pose = pose->next;
    }
}

void ZoidCopyMatRet(ZoidState *zoid)
{
    stCopyMatRet(zoid->joint, zoid->pose);
}
extern void stCopyMatSet(HSD_JObj *joint, void *material);

void ZoidCopyMatSet(ZoidState *zoid, void *material)
{
    stCopyMatSet(zoid->joint, material);
}

void ZoidCopyMatReset(ZoidState *zoid)
{
    stCopyMatReset(zoid->joint, zoid->pose);
}

#undef lit_1627
#define lit_1627 "!(jobj->flags & JOBJ_USE_QUATERNION)"

void *getAnimAobj(HSD_JObj *joint)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return getAnimAobj_vs3(joint);
#endif
    void *aobj;

    if (joint == (void *)0) {
        return 0;
    }
    if (joint->animation != 0) {
        return joint->animation;
    }
    for (joint = joint->child; joint != 0; joint = joint->next) {
        aobj = getAnimAobj(joint);
        if (aobj != 0) {
            return aobj;
        }
    }
    return 0;
}

void setAnimRate(HSD_JObj *joint, f32 value)
{
    if (joint != (void *)0) {
        if (joint->animation != 0) {
            HSD_AObjSetRate(joint->animation, value);
        }
        for (joint = joint->child; joint != 0; joint = joint->next) {
            setAnimRate(joint, value);
        }
    }
}

void setAnimFrame(HSD_JObj *joint, f32 value)
{
    if (joint != (void *)0) {
        if (joint->animation != 0) {
            HSD_AObjSetCurrentFrame(joint->animation, value);
        }
        for (joint = joint->child; joint != 0; joint = joint->next) {
            setAnimFrame(joint, value);
        }
    }
}

void setAnimStop(HSD_JObj *joint)
{
    setAnimRate(joint, 0.0f);
}

s32 zdGetAnimNum(ZoidState *zoid, HSD_JObj *joint)
{
    JointPose *pose;
    joint = jobjWithAobj(joint);
    pose = stSearchJobj(zoid->joint, zoid->pose, joint);
    if (pose == (void *)0)
        return -1;
    return pose->animation_index;
}
extern void HSD_JObjRemoveAnim(HSD_JObj *joint);
extern void HSD_JObjAddAnim(HSD_JObj *joint, HSD_AnimJoint *animation, HSD_MatAnimJoint *material, HSD_ShapeAnimJoint *shape);

void zdHSD_JObjAddAnim(HSD_JObj *joint, JointPose *pose, s32 number,
                       HSD_AnimJoint *animation, HSD_MatAnimJoint *material,
                       HSD_ShapeAnimJoint *shape)
{
    if (joint != (void *)0) {
        HSD_JObjRemoveAnim(joint);
        HSD_JObjAddAnim(joint, animation, material, shape);
        pose->animation_index = number;
    }
}
struct HSD_AnimJoint {
    struct HSD_AnimJoint *child, *next;
    void *aobjdesc;
    void *robj_anim;
    u32 flags;
};
struct HSD_MatAnimJoint {
    struct HSD_MatAnimJoint *child, *next;
    void *matanim;
};
struct HSD_ShapeAnimJoint {
    struct HSD_ShapeAnimJoint *child, *next;
    void *shapeanimdobj;
};

extern void zdHSD_JObjAddAnim(HSD_JObj *joint, JointPose *pose, s32 number,
                             HSD_AnimJoint *animation, HSD_MatAnimJoint *material,
                             HSD_ShapeAnimJoint *shape);

#define Zoid ((ZoidState *)Zoid)

void zdHSD_JObjAddAnimAll(HSD_JObj *joint, JointPose *pose, s32 number,
                         HSD_AnimJoint *animation, HSD_MatAnimJoint *material,
                         HSD_ShapeAnimJoint *shape)
{
    if (joint != (void *)0) {
        zdHSD_JObjAddAnim(joint, pose, number, animation, material, shape);
        joint = joint ? joint->child : 0;
        animation = animation ? animation->child : 0;
        pose = pose ? pose->child : 0;
        material = material ? material->child : 0;
        shape = shape ? shape->child : 0;
        while (joint != 0 && animation != 0) {
            zdHSD_JObjAddAnimAll(joint, pose, number, animation, material, shape);
            joint = joint->next;
            animation = animation ? animation->next : 0;
            pose = pose ? pose->next : 0;
            material = material ? material->next : 0;
            shape = shape ? shape->next : 0;
        }
    }
}
#undef Zoid
void zdHSD_JObjAddAnimAll2s(HSD_JObj *joint, JointPose *pose, s32 number, sptr animation, sptr material, sptr shape)
{
    if (joint != (void *)0) {
        joint = joint ? joint->child : 0;
        animation = animation ? *(sptr *)animation : 0;
        pose = pose ? pose->child : 0;
        material = material ? *(sptr *)material : 0;
        shape = shape ? *(sptr *)shape : 0;
        zdHSD_JObjAddAnimAll(joint, pose, number, (HSD_AnimJoint *)animation, (HSD_MatAnimJoint *)material,
                             (HSD_ShapeAnimJoint *)shape);
    }
}
typedef struct AnimTablesVS3 {
    s32 pad_0000;
    sptr *table_a; /* port64: tables of animation pointers */
    sptr *table_b;
    sptr *table_c;
} AnimTablesVS3;

typedef struct AnimRefVS3 {
    AnimTablesVS3 *tables;
} AnimRefVS3;

typedef struct AnimLinkVS3 {
    AnimRefVS3 *ref;
} AnimLinkVS3;

typedef struct AnimSetVS3 {
    u8 pad_0000[P64SZ(0x24, 0x28)];
    AnimLinkVS3 *link;
} AnimSetVS3;

extern void zdHSD_JObjAddAnimAll2s(HSD_JObj *joint, JointPose *pose, s32 index, sptr a, sptr b, sptr c);

#define Zoid ((ZoidState *)Zoid)

void sAddAnimAllXor2ANIM(ZoidState *zoid, s32 index)
{
    AnimLinkVS3 *link;
    sptr *table_a; /* port64: tables of animation pointers */
    sptr *table_b;
    sptr *table_c;
    AnimSetVS3 *set;

    if (zoid == (void *)0) {
        return;
    }
    if (zoid->joint == (void *)0) {
        return;
    }
    set = (AnimSetVS3 *)zoid->field_0038;
    if (set == 0) {
        return;
    }
    link = set->link;
    if (link == (void *)0) {
        return;
    }
    table_a = link->ref->tables->table_a;
    table_b = link->ref->tables->table_b;
    table_c = link->ref->tables->table_c;
    if (index > 0x65) {
        index = 0;
    }
    zdHSD_JObjAddAnimAll2s(zoid->joint, zoid->pose, index,
                           table_a != 0 ? table_a[index] : 0,
                           table_b != 0 ? table_b[index] : 0,
                           table_c != 0 ? table_c[index] : 0);
}
#undef Zoid

void zdAddAnimRy(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { zdAddAnimRy_vs3(zoid); return; }
#endif
    HSD_JObj *joint;
    s32 i;

    if (zoid != (void *)0) {
        joint = zoid->joint;
        if (joint != (void *)0 && (joint = joint->child) != (void *)0) {
            for (i = 0; i < 3; i++) {
                zoid->position[i] = ((ZoidAnimRyV2 *)zoid)->child_matrix[i][3];
            }
            zoid->heading += ((ZoidAnimRyV2 *)zoid)->heading_delta;
            zoid->height_offset = 0.0f;
        }
    }
}

void zdClearAtkTouch(ZoidState *zoid)
{
    s32 i, j;
    for (i = 0; i < 10; i++) {
        ZoidAttackObject *attack = &zoid->attack_objects[i];
        if (attack != (void *)0 && attack->joint != 0) {
            for (j = 0; j < 16; j++)
                attack->touched[j] = 0;
        }
    }
}
extern void camSeTm(void *camera, s16 id, Vec3 *position, s32 volume);
extern void zdEffectMount(ZoidState *zoid, s32 mount, s32 effect);

void zdAnimEffect(ZoidState *zoid, s32 animation)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { zdAnimEffect_vs3(zoid, animation); return; }
#endif
    s32 effect = Tea_zoiddat[zoid->type].animation_effects[animation];
    s32 mount = Tea_zoiddat[zoid->type].animation_effect_mounts[animation];
    s32 sound = Tea_zoiddat[zoid->type].animation_sounds[animation];
    s32 volume = Tea_zoiddat[zoid->type].animation_sound_delays[animation];

    if (sound > 0 && gameEndF <= 2) {
        camSeTm(camTmp, sound, (Vec3 *)zoid->position, volume);
    }
    if (effect < 0x88 && effect > 0 && mount < 0x1B && mount >= 0) {
        zdEffectMount(zoid, mount, effect);
    }
}
extern void zdAnimEffect(ZoidState *zoid, s32 anim);
extern void zdAddAnimRy(ZoidState *zoid);
extern void sAddAnimAllXor2ANIM(ZoidState *zoid, s32 animation);
extern void HSD_JObjReqAnimAll(HSD_JObj *joint, f32 frame);
extern void ZoidAnim(ZoidState *zoid);

#pragma push
#pragma dont_inline off

void ZoidSetAnim(ZoidState *zoid, s32 animation)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidSetAnim_vs3(zoid, animation); return; }
#endif
    void *data;
    s32 current;
    ModelAnimationTable *animations;
    HSD_AObj *aobj;

    if (zoid == (void *)0)
        return;
    if (zoid->joint == (void *)0)
        return;
    if (animation < 0) {
        OSReport("zoid anim setAnim=(%d)error \n", animation);
        return;
    }
    switch (animation) {
    case 1:
    case 2:
    case 10:
    case 11:
    case 12:
        break;
    default:
        zoid->field_2060 = 0;
    }
    zoid->field_1C48 = 0;
    if (animation > 0x65)
        animation = 0;
    switch (animation) {
    case 0x43:
        zoid->attack_index = 0;
        break;
    case 0x45:
        zoid->attack_index = 1;
        break;
    case 0x47:
        zoid->attack_index = 2;
        break;
    case 0x49:
        zoid->attack_index = 3;
        break;
    case 0x4B:
        zoid->attack_index = 4;
        break;
    case 0x41:
        zoid->attack_index = 5;
        break;
    case 0x42:
        zoid->attack_index = 5;
        break;
    case 0x3E:
        zoid->attack_index = 7;
        break;
    default:
        zoid->attack_index = -1;
        break;
    }
    zdAnimEffect(zoid, animation);
    data = zoid->anim_data;
    zdClearAtkTouch(zoid);
    current = zoid->current_animation;
    if (zdsMotTBL[current] & 8)
        zdAddAnimRy(zoid);
    zoid->interpolation_remaining = 15;
    zoid->interpolation_duration = 15;
    zoid->field_1C40 = 0;
    zoid->current_animation = animation;
    animations = zoid->animations;
    (void)-1.0f;
    if (animations->models != (void *)0 && animations->models[0]->joint_animations != (void *)0) {
        sAddAnimAllXor2ANIM(zoid, animation);
        zoid->aobj = (HSD_AObj *)getAnimAobj(zoid->joint->child);
        if (zoid->aobj == 0) {
            zoid->animation_end_frame = 0.0f;
        } else {
            aobj = zoid->aobj;
            zoid->animation_end_frame = HSD_AObjGetEndFrame(aobj);
        }
        zoid->animation_stopped = 0;
        HSD_JObjReqAnimAll(zoid->joint, 0.0f);
        zoid->field_1A40[0] = 0.0f;
        zoid->field_1A40[1] = 0.0f;
        zoid->field_1A40[2] = 0.0f;
#ifdef ZOIDS_PORT64
        if (PORT_IS_VS3) {
            ZoidVs3Ext *ext = zoid_vs3(zoid);
            for (s32 i = 0; i < 3; i++) {
                ext->child_anim_previous_1a4c[i] = 0.0f;
                ext->child_anim_current_1a64[i] = 0.0f;
            }
            ext->anim_rate_1de8 = 1.0f;
        }
#endif
        setAnimRate(zoid->joint->child, 1.0f);
        ZoidAnim(zoid);
    }
}
#pragma pop
#undef lit_1692
#define lit_1692 "aobj.h"
#undef lit_1693
#define lit_1693 "aobj"
#undef lit_1813
#define lit_1813 "zoid anim setAnim=(%d)error \n"

void zdLinierTm(ZoidState *zoid, s32 duration)
{
    zoid->interpolation_remaining = duration;
    zoid->interpolation_duration = duration;
}
#pragma push
#pragma dont_inline off
#pragma auto_inline off
void zdClearAnimRy(HSD_JObj *joint, u32 flags)
{
    if (joint != (void *)0 && (joint = joint->child) != (void *)0) {
        if (flags & 4)
            HSD_JObjSetRotationY(joint, 0.f);
        if (flags & 0x10)
            HSD_JObjSetTranslateY(joint, 0.f);
        if (flags & 0x20)
            HSD_JObjSetTranslateX(joint, 0.f);
        if (flags & 0x40)
            HSD_JObjSetTranslateZ(joint, 0.f);
    }
}
#pragma pop
#pragma push
#pragma dont_inline off
#pragma auto_inline off
void zdAtkTransOFF(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { zdAtkTransOFF_vs3(zoid); return; }
#endif
    HSD_JObj *joint;
    f32 x;
    f32 y;
    f32 z;

    if (zoid != 0 && zoid->joint != 0) {
        joint = zoid->joint->child;
        if (joint != 0) {
            if (zoid->ground_turn == 0)
                return;
            zoid->ground_turn--;
            x = zoid->field_1A40[0];
            HSD_JObjSetTranslateX(joint, x);
            y = zoid->field_1A40[1];
            HSD_JObjSetTranslateY(joint, y);
            z = zoid->field_1A40[2];
            HSD_JObjSetTranslateZ(joint, z);
        }
    }
}
#pragma pop
#pragma force_active on

extern const f64 lit_1886[1] = { 60.0 };

#pragma force_active off
namespace { extern const f32 fps60[1]; }
extern void HSD_JObjSetMtxDirtySub(HSD_JObj *joint);
extern void sSetRxRzF(ZoidState *zoid, FootJoint *front, FootJoint *back, f32 *rx, f32 *rz);
extern void sLinear1D(f32 *value, f32 target, f32 step);

#pragma push
#pragma dont_inline off
void calcBaseF(ZoidState *zoid)
{
    ZoidControlData *control;
    u8 *info;
    f32 rx;
    f32 rz;
    f32 step;
    f32 limit;

    if (zoid && zoid->joint != 0 && zoid->f_base_joint != 0) {
        info = (u8 *)zoid->slider_info;
        control = (ZoidControlData *)zoid->anim_data;
        if (info != 0) {
            step = 2.0 * (3.1415926 * ((f32) * (u16 *)(info + 0x702) / fps60[0])) / 360.0;
            limit = 2.0 * (3.1415926 * (f32) * (u16 *)(info + 0x704)) / 360.0;
            if (control->field_00F8 == 1) {
                HSD_JObjSetRotationX(zoid->f_base_joint, zoid->ground_rx);
                HSD_JObjSetRotationZ(zoid->f_base_joint, zoid->ground_rz);
            } else {
                if (control->field_00F4 != 2) {
                    sSetRxRzF(zoid, &zoid->feet[1], &zoid->feet[0], &rx, &rz);
                    if (rx > limit) {
                        rx = limit;
                    }
                    if (rz > limit) {
                        rz = limit;
                    }
                    if (rx < -limit) {
                        rx = -limit;
                    }
                    if (rz < -limit) {
                        rz = -limit;
                    }
                    sLinear1D(&zoid->f_base_rx, rx, step);
                    sLinear1D(&zoid->f_base_rz, rz, step);
                    HSD_JObjSetRotationX(zoid->f_base_joint, zoid->f_base_rx);
                    HSD_JObjSetRotationZ(zoid->f_base_joint, zoid->f_base_rz);
                } else {
                    HSD_JObjSetRotationX(zoid->f_base_joint, zoid->ground_rx);
                    HSD_JObjSetRotationZ(zoid->f_base_joint, zoid->ground_rz);
                }
            }
        }
    }
}
#pragma pop

extern u32 HSD_AObjGetFlags(HSD_AObj *aobj);
extern void setAnimStop(HSD_JObj *joint);
extern void HSD_JObjAnimAll(HSD_JObj *joint);
extern void zdAtkTransOFF(ZoidState *zoid);
extern void zdAnimEffect(ZoidState *zoid, s32 anim);
extern void zdClearAnimRy(HSD_JObj *joint, u32 flags);

#pragma push
#pragma dont_inline off

void ZoidAnim(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidAnim_vs3(zoid); return; }
#endif
    u32 *motion = zdsMotTBL;
    s32 loop;
    HSD_JObj *joint;
    f32 frame;

    if (zoid != (void *)0 && zoid->joint != (void *)0 && zoid->animation_stopped == 0 && zoid->death_pending == 0) {
        if (zoid->aobj == 0) {
            frame = 0.0f;
        } else {
            frame = HSD_AObjGetCurrentFrame(zoid->aobj);
        }
        joint = zoid->joint;
        HSD_JObjAnimAll(joint);
        zdAtkTransOFF(zoid);
        zoid->animation_stopped = 0;
        if (zoid->aobj == 0) {
            zoid->anim_current_frame = 0.0f;
        } else {
            zoid->anim_current_frame = HSD_AObjGetCurrentFrame(zoid->aobj);
        }
        zoid->animation_looped = 0;
        loop = 0;
        if (HSD_AObjGetFlags(zoid->aobj) & 0x04000000) {
            if (zoid->current_animation == 5 || zoid->current_animation == 4) {
                zdClearAtkTouch(zoid);
            }
            zoid->animation_looped = 1;
            loop = 1;
            if (!(motion[zoid->current_animation] & 2)) {
                zdAnimEffect(zoid, zoid->current_animation);
            }
        }
        if (loop != 0 && (motion[zoid->current_animation] & 2)) {
            setAnimRate(zoid->joint, 1.0f);
            setAnimFrame(zoid->joint, frame);
            setAnimStop(zoid->joint);
            setAnimRate(zoid->joint, 0.0f);
            HSD_JObjAnimAll(zoid->joint);
            zdAtkTransOFF(zoid);
            zoid->animation_stopped = 1;
        }
        zoid->child_translation_y = HSD_JObjGetTranslationY(zoid->joint->child);
        if (zoid->ground_normal_count != 0) {
            zoid->field_1C40 = 0;
        } else {
            zoid->field_1C40++;
        }
        if (zoid->child_translation_y > 0.3) {
            zoid->movement_flags = (zoid->movement_flags << 1) | 1;
            zoid->field_1C48 = 1;
        }
        if (zoid->child_translation_y < lit_1423[0]) {
            zoid->movement_flags = zoid->movement_flags << 1;
        }
        zoid->movement_flags = (u8)zoid->movement_flags;
        if (motion[zoid->current_animation] & 0x80) {
            zdClearAnimRy(zoid->joint, motion[zoid->current_animation]);
        }
        zdSetXYZ(zoid);
    }
}
#pragma pop

void zdLinier(ZoidState *zoid)
{
    zdSetXYZ(zoid);
    if (zoid->interpolation_remaining != 0 && zoid->interpolation_duration != 0) {
        f32 fraction = ((f32)zoid->interpolation_duration - (f32)zoid->interpolation_remaining)
                       / (f32)zoid->interpolation_duration;

        ZoidLinerAnimNextXor(zoid->joint->child->child, zoid->pose->child->child, fraction, zoid);
        zoid->interpolation_remaining--;
    }
    if (zoid->interpolation_remaining < 0) {
        zoid->interpolation_remaining = 0;
    }
    if (zoid->interpolation_duration < 0) {
        zoid->interpolation_duration = 0;
    }
}

JointPose *zdSearchBAK(HSD_JObj *joint, JointPose *pose, HSD_JObj *target)
{
    JointPose *found;

    if (joint == (void *)0) {
        return 0;
    }
    if (pose == (void *)0) {
        return 0;
    }
    if (joint == target) {
        return pose;
    }
    joint = joint ? joint->child : 0;
    pose = pose ? pose->child : 0;
    while (joint != 0) {
        found = zdSearchBAK(joint, pose, target);
        if (found != 0) {
            return found;
        }
        joint = joint ? joint->next : 0;
        pose = pose ? pose->next : 0;
    }
    return 0;
}

void zdLinierReset(ZoidState *zoid, HSD_JObj *joint)
{
    JointPose *pose;
    JointPose *search_pose;
    HSD_JObj *search_joint;
    if (joint != (void *)0) {
        search_pose = zoid->pose;
        search_joint = zoid->joint;
        pose = zdSearchBAK(search_joint, search_pose, joint);
        if (pose != (void *)0)
            ZoidCopyAnim1(joint, pose);
    }
}

void sGlobal2Local(HSD_JObj *joint)
{
    Mtx local;

    if (joint->parent != 0)
        HSD_MtxInverseConcat(joint->parent->matrix, joint->matrix, local);
    else
        PSMTXCopy(joint->matrix, local);
    HSD_MtxGetTranslate(local, &joint->translation);
    HSD_MtxGetRotation(local, (Vec3 *)&joint->rotation);
    HSD_MtxGetScale(local, &joint->scale);
}

void ik3dAnim(ZoidState *zoid, FootJoint *foot)
{
    register HSD_JObj *joint;
    register s32 n;

    if (zoid == (ZoidState *)0)
        return;
    if (foot == (FootJoint *)0)
        return;
    n = 0;
    joint = foot->joint;
    if (joint == (HSD_JObj *)0)
        return;
    foot->height = joint->matrix[1][3];
}

void zdFootBak(ZoidState *zoid)
{
    ik3dAnim(zoid, &zoid->feet[2]);
    ik3dAnim(zoid, &zoid->feet[3]);
    ik3dAnim(zoid, &zoid->feet[0]);
    ik3dAnim(zoid, &zoid->feet[1]);
}

namespace { __declspec(section ".sdata2") extern const f32 fps60[1] = { 60.0f }; }

extern void angLimit(f32 *angle);

#define Zoid ((ZoidState *)Zoid)
void ZoidAllAnim(void)
{
    s32 i;

    for (i = 0; i < 16; i++) {
        if (Zoid[i].joint != (void *)0) {
            angLimit(&Zoid[i].heading);
            ZoidCopyAnim(&Zoid[i]);
            ZoidAnim(&Zoid[i]);
        }
    }
}
#undef Zoid

}
