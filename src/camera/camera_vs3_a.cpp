#ifdef ZOIDS_PORT64
extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "types.h"
#define ZoidState ZoidStateV3
#define ZoidStateSizeCheck ZoidStateSizeCheckV3
#define FootJoint FootJointV3
#define FootJointSizeCheck FootJointSizeCheckV3
#define Zoid ZoidV3
#define CoObj CoObjV3
#define CoObjSizeCheck CoObjSizeCheckV3
#include "zoid3.h"
#undef ZoidState
#undef ZoidStateSizeCheck
#undef FootJoint
#undef FootJointSizeCheck
#undef Zoid
#undef CoObj
#undef CoObjSizeCheck
#include "math_support.h"
#include "angle.h"
#include "lobj.h"

#ifdef ZOIDS_PORT64
/* port64: which game the engine runs picks the voice-file naming scheme (VS3 vs Battle Legends) */
#include "../../port/src/port_game.h"
#include "../../port/src/port_debug.h"
#include "../zoid/zoid_vs3.h"
#include "../../port/include/port_debug_menu_bridge.h"
#endif

#include "camera_internal.h"

#include "camera_vs3_internal.h"

typedef struct GroundMask {
    u8 bits[4];
} GroundMask;

typedef struct CamMine {
    s32 mode;
    s32 half;
    u8 reserved_08[0x10];
    f32 focus_heading;
    u8 reserved_14[0x38];
    s8 mount_blocked[0x14];
    s8 mount_hidden[0x14];
    f32 mount_positions[0x14][3];
    s32 mount_times[0x14];
    u8 zp_gap_end[0x4];
} CamMine;

typedef struct CamMount {
    s32 slot;
    s32 angle;
    s32 distance;
    s32 height;
} CamMount;
extern ZoidState Zoid[16];
extern f32 atan2f(f32 y, f32 x);
extern void angLimit(f32 *angle);
extern f32 sinf(f32 x);
extern f32 cosf(f32 x);
extern f32 sColPosAndY(Vec3 *point, u16 *selector, GroundMask *mask);
extern f32 sColPtAll(f32 *first, f32 *second, GroundMask *mask);
extern void camSameTime(CameraState2 *camera);
extern void camInEnemy(CameraState2 *camera, ZoidState *zoid);
extern void searchCamBetterOn(CameraState2 *camera);
extern void searchCamBetterOff(CameraState2 *camera);
extern s32 searchCamBetterOnAtk(CameraState2 *camera, ZoidState *zoid, s32 slot);
extern void setCamTgtLockON(CameraState2 *camera);
extern void setCamTgtLockOFF(CameraState2 *camera);
extern void sCameraCalcET(CameraState2 *camera);
extern void camPara(CameraState2 *camera);
extern void camLimit(CameraState2 *camera);
extern s32 sCamBallOut(CameraState2 *camera, f32 radius);
extern s32 linierCamLimitXZ(CameraState2 *camera, f32 limit);
extern void linierCamXZ(CameraState2 *camera, s32 mode);
extern void camCockpit(CameraState2 *camera, ZoidState *zoid);
extern f32 HSD_CObjGetFov(void *cobj);
extern void HSD_CObjSetFov(void *cobj, f32 fov);
extern void HSD_CObjSetInterest(void *cobj, Vec3 *interest);
extern void HSD_CObjSetEyePosition(void *cobj, Vec3 *position);
extern void sCameraCalc(CameraState2 *camera);
extern f32 acosf(f32 x);
extern f32 sLenJobj(HSD_JObj *a, HSD_JObj *b);
extern s32 sctblLen;
extern s32 sCamNN;
extern s32 sCamNS;
extern s32 camZdLimit2(CameraState2 *camera, ZoidState *zoid);
extern s32 chkPos(f32 *a, f32 *b);
extern struct HSD_Shadow *makeShadow(HSD_LObj *light);
extern void HSD_ShadowAddObject(struct HSD_Shadow *shadow, HSD_JObj *jobj);
extern void HSD_ShadowSetActive(struct HSD_Shadow *shadow, int active);
extern s32 sCameraIn2(CameraState2 *camera, HSD_JObj *joint);
extern f32 sLenPoint3dR(Vec3 *point);
extern s32 GameMode[];
extern f32 sLiner(f32 a, f32 b, f32 t);
extern void HSD_ShadowRemove(struct HSD_Shadow *shadow);
void camInMine(CamMine *camera, ZoidState *zoid);

typedef struct CamObjInfo CamObjInfo;
typedef struct CamObj {
    CamObjInfo *class_info;
    u16 reference_count;
} CamObj;
struct CamObjInfo {
    u8 pad[HSD_CLASSINFO_RELEASE_OFS]; /* port64: was 0x30 */
    void (*release)(CamObj *object);
    void (*destroy)(CamObj *object);
};

static inline s32 camera_reference_decrement(void *object)
{
    s32 result;

    result = (u64)(((CamObj *)object)->reference_count == (u16)0xFFFF);
    if (result) {
        return result;
    }
    result = (((CamObj *)object)->reference_count == (u16)0);
    ((CamObj *)object)->reference_count--;
    return result;
}

static inline void camera_unreference(void *object)
{
    if (object != 0 && camera_reference_decrement(object)) {
        if (object != 0) {
            ((CamObj *)object)->class_info->release((CamObj *)object);
            ((CamObj *)object)->class_info->destroy((CamObj *)object);
        }
    }
}

#pragma dont_inline off
static inline f32 calcSqrt(f32 value)
{
    if (value > lit_377[0]) {
        f64 estimate = __frsqrte(value);
        volatile f32 result;

        estimate = lit_489[0] * estimate * (lit_490[0] - estimate * estimate * value);
        estimate = lit_489[0] * estimate * (lit_490[0] - estimate * estimate * value);
        estimate = lit_489[0] * estimate * (lit_490[0] - estimate * estimate * value);
        estimate = lit_489[0] * estimate * (lit_490[0] - estimate * estimate * value);
        result = value * estimate;
        return result;
    }
    return value;
}

static inline f32 cameraSin(f32 angle)
{
    return sinf(angle);
}

static inline f32 cameraCos(f32 angle)
{
    return cosf(angle);
}

#ifdef ZOIDS_PORT64
void sCameraReset_vs3(CameraState2 *camera)
{
    register void *camera_unreference_object;

    u32 i;

    if (camera != (void *)0) {
        if (camera->shadow != 0) {
            HSD_ShadowRemove(camera->shadow);
            camera->shadow = 0;
        }
        if (camera->cobj != 0) {
            {
                camera_unreference_object = camera->cobj;
                camera_unreference(camera_unreference_object);
            }
            camera->cobj = 0;
        }
        camera->zoid = 0;
        camera->field_1C0 = 0;
        camera->focus_distance = lit_377[0];
        *(f32 *)camera->reserved_01C = lit_377[0];
        camera->focus_heading[0] = lit_377[0];
        camera->focus_heading[2] = 2 * (3.1415926 * 10.0f) / 360.0;
        camera->field_2F9 = 0;
        camera->death_or_legacy_scope = 0;
        camera->scope_on_vs3 = 0;
        for (i = 0; (i << 20) != 0; i++) {
            *(s32 *)((u8 *)camera + CS_0164 + 4 * i) = 120;
        }
    }
}
#endif

#ifdef ZOIDS_PORT64
/* VS III camera mounts can name the center joint, and fall back to the body. */
static HSD_JObj *cameraMountJoint_vs3(CameraState2 *camera, ZoidState *zoid)
{
    s32 slot;
    HSD_JObj *joint;
    if (zoid->field_2090 == 0 || camera->mount_index < 0 || camera->mount_index >= 20)
        return 0;
    slot = ((CameraMountInfo *)zoid->field_2090)[camera->mount_index].joint_slot;
    if (slot == -1)
        joint = zoid->field_1ACC;
    else if (slot >= 0 && slot < 30)
        joint = zoid->weapon_slots[slot].joint;
    else
        return 0;
    if (joint == 0)
        joint = *(HSD_JObj **)zoid->body_coobj;
    if (joint == 0)
        joint = zoid->joint;
    return joint;
}

void sCameraCalcET_vs3(CameraState2 *camera)
{
    HSD_JObj *joint;
    f32 planar, length;
    s32 i;
    if (camera == 0 || camera->cobj == 0 || camera->zoid == 0)
        return;
    joint = cameraMountJoint_vs3(camera, camera->zoid);
    if (joint == 0)
        return;
    for (i = 0; i < 3; i++)
        (&camera->direction.x)[i] = (&camera->focus.x)[i] - joint->matrix[i][3];
    planar = calcSqrt(camera->direction.z * camera->direction.z + camera->direction.x * camera->direction.x);
    length = sLenPoint3dR(&camera->direction);
    if (length != 0.0f) {
        camera->focus_elevation = acosf(planar / length);
        camera->focus_heading[0] = atan2f(camera->direction.x, camera->direction.z);
    }
}
#endif

#ifdef ZOIDS_PORT64
extern HSD_JObj *grdObjGetJObj(s32 index);

void setCamTgtLockOFF_vs3(CameraState2 *camera)
{
    ZoidState *zoid;
    HSD_JObj *joint;
    f32 angle, distance, horizontal, position[3];
    s32 i;
    if (camera == 0 || (zoid = camera->zoid) == 0 || zoid->joint == 0)
        return;
    joint = cameraMountJoint_vs3(camera, zoid);
    if (joint == 0)
        return;
    angle = zoid->heading;
    distance = camera->focus_distance;
    if (distance < 0.5f)
        distance = 0.5f;
    camera->focus_heading[0] = angle;
    angLimit(&angle);
    for (i = 0; i < 3; i++)
        position[i] = joint->matrix[i][3];
    horizontal = distance;
    if (zoid_vs3(zoid)->flight_mode_170 != 0)
        horizontal *= cosf(zoid->high_angle);
    position[0] += horizontal * sinf(angle);
    position[2] += horizontal * cosf(angle);
    position[1] += 2.0f;
    if (zoid_vs3(zoid)->flight_mode_170 != 0)
        position[1] -= distance * sinf(zoid->high_angle);
    for (i = 0; i < 3; i++)
        (&camera->focus.x)[i] = position[i];
}

void setCamTgtLockON_vs3(CameraState2 *camera)
{
    ZoidState *zoid;
    HSD_JObj *joint, *target = 0;
    ZoidVs3Ext *ext;
    f32 ratio, length;
    s32 i;
    if (camera == 0 || (zoid = camera->zoid) == 0 || zoid->joint == 0)
        return;
    joint = cameraMountJoint_vs3(camera, zoid);
    if (joint == 0)
        return;
    ext = zoid_vs3(zoid);
    if (zoid->target_pending != 0 && zoid->target_slot < 16)
        target = Zoid[zoid->target_slot].camera_joint;
    if (ext->b_1e87 != 0) {
        target = grdObjGetJObj(ext->object_index_1e89);
        if (target == 0) {
            ext->b_1e87 = 0;
            return;
        }
    }
    if (target == 0)
        return;
    ratio = camera->focus_distance / 200.0f;
    length = sLenJobj(target, joint);
    if (length * ratio < 10.0f && length > 1.0f)
        ratio = 10.0f / length;
    for (i = 0; i < 3; i++)
        (&camera->focus.x)[i] = target->matrix[i][3] * ratio + joint->matrix[i][3] * (1.0f - ratio);
}
#endif

#pragma dont_inline on
#ifdef ZOIDS_PORT64
void camPara_vs3(CameraState2 *camera)
{
    s32 i;
    if (camera == 0 || camera->zoid == 0 || cameraMountJoint_vs3(camera, camera->zoid) == 0)
        return;
    for (i = 0; i < 3; i++)
        (&camera->relative_origin.x)[i] = (&camera->mount_positions[camera->mount_index].x)[i];
}
#endif

#ifdef ZOIDS_PORT64
s32 camZdLimit2_vs3(CameraState2 *camera, ZoidState *zoid)
{
    if (!zoid || !zoid->joint || !camera)
        return 0;
    s32 *mount = (s32 *)((u8 *)zoid->field_2090 + camera->mount_index * 16);
    HSD_JObj *joint = *mount == -1 ? zoid->field_1ACC : zoid->weapon_slots[*mount].joint;
    if (!joint)
        joint = *(HSD_JObj **)zoid->body_coobj;
    if (!joint)
        joint = zoid->joint;
    if (camera->zoid == zoid && joint && mount[2] < 10)
        return sCameraIn2(camera, joint);
    s32 result = sCameraIn2(camera, zoid->joint);
    result |= sCameraIn2(camera, zoid->head_base_joint);
    result |= sCameraIn2(camera, zoid->hip_base_joint);
    result |= sCameraIn2(camera, zoid->feet[2].joint);
    result |= sCameraIn2(camera, *(HSD_JObj **)zoid->tail_coobjs[0]);
    return result;
}
#endif

#ifdef ZOIDS_PORT64
void camInEnemy_vs3(CameraState2 *camera, ZoidState *zoid)
{
    HSD_JObj *target = 0;
    if (!zoid)
        return;
    if (zoid->target_pending) {
        ZoidState *enemy = &Zoid[zoid->target_slot];
        if (!enemy->joint)
            return;
        target = enemy->camera_joint;
    }
    ZoidVs3Ext *ext = zoid_vs3(zoid);
    if (ext->b_1e87)
        target = grdObjGetJObj(ext->object_index_1e89);
    if (target)
        for (s32 i = 0; i < 20; i++)
            camera->mount_hidden[i] = 0;
}
#endif

#pragma dont_inline off
#ifdef ZOIDS_PORT64
void camInMine_vs3(CamMine *camera, ZoidState *zoid)
{
    s32 k;
    s32 i;
    HSD_JObj *joint;
    CamMount *mount;
    HSD_JObj *target_joint;
    ZoidVs3Ext *ext;
    s32 slot;
    CamMount *control;
    CamMount *mounts;
    f32 distance;
    f32 height;
    f32 offset;
    f32 fraction;
    f32 range;
    f32 y;
    f32 mine[3];
    f32 pos[3];
    f32 angle;
    void *anim;

    if (zoid == (void *)0)
        return;
    ext = zoid_vs3(zoid);
    mounts = (CamMount *)zoid->field_2090;
    control = mounts;
    anim = zoid->anim_data;
    for (i = 0; i < 20; i++) {
        mount = &control[i];
        joint = mount->slot == -1 ? zoid->field_1ACC : zoid->weapon_slots[mount->slot].joint;
        if (joint == (void *)0) {
            camera->mount_blocked[i] = 1;
            continue;
        }
        if (zoid->target_pending != 0 || ext->b_1e87)
            angle = camera->focus_heading + (f32)mount->angle * 3.1415926 * 2.0 / 360.0;
        else
            angle = zoid->heading + (f32)mount->angle * 3.1415926 * 2.0 / 360.0;
        angLimit(&angle);
        for (k = 0; k < 3; k++) {
            camera->mount_positions[i][k] = joint->matrix[k][3];
            mine[k] = joint->matrix[k][3];
        }
        distance = (f32)mount->distance;
        height = (f32)mount->height;
        if (distance <= 5.0f && height < 50.0f)
            height = 50.0f;
        camera->mount_positions[i][0] += distance * cameraSin(angle);
        camera->mount_positions[i][2] += distance * cameraCos(angle);
        camera->mount_positions[i][1] += height - 30.0;
        target_joint = 0;
        range = 0.0f;
        if (zoid->target_pending) {
            slot = zoid->target_slot;
            target_joint = Zoid[slot].camera_joint;
            range = zoid->distances[slot];
        }
        if (ext->b_1e87) {
            target_joint = grdObjGetJObj(ext->object_index_1e89);
            range = sLenJobj(target_joint, joint);
        }
        if ((zoid->target_pending || ext->b_1e87) && range != 0.0f &&
            mount->distance != 0 && target_joint && zoid->camera_joint) {
            offset = (f32)mount->distance * ((target_joint->matrix[1][3] - zoid->camera_joint->matrix[1][3]) / range);
            if (offset < -15.0f)
                offset = -15.0f;
            camera->mount_positions[i][1] -= offset;
            GroundMask mask = {{0, 255, 0, 0}};
            y = 1.0f + sColPosAndY((Vec3 *)camera->mount_positions[i], 0, &mask);
            if (y > camera->mount_positions[i][1])
                camera->mount_positions[i][1] = y;
        }
        for (k = 0; k < 3; k++)
            pos[k] = camera->mount_positions[i][k];
        {
            GroundMask copy2;
            GroundMask mask2 = {{0, 255, 0, 0}};

            copy2 = mask2;
            fraction = sColPtAll(mine, camera->mount_positions[i], &copy2);
        }
        camera->mount_blocked[i] = 10000.0f != fraction;
        if (10000.0f == fraction)
            camera->mount_blocked[i] = 0;
        else
            camera->mount_blocked[i] = 1;
        str00[i] = camera->mount_blocked[i] ? 'x' : '0' + i % 10;
        if (camera->mount_blocked[i]) {
            (void)0;
        }
    }
    for (i = 0; i < 20; i++) {
        if (camera->mount_blocked[i])
            camera->mount_times[i] = 0;
    }
}
#endif

#pragma dont_inline on
#ifdef ZOIDS_PORT64
void camLimit_vs3(CameraState2 *camera)
{
    ZoidState *zoid;
    ZoidState *target;
    s32 zoid_flags;
    s32 target_flags;
    f32 middle;

    middle = sctblLen;
    if (sCamNN == 2) {
        (void)0;
    }
    if (sCamNN == 2 && sCamNS == 0) {
        middle = sctblLen / 2;
    }
    if (camera != (void *)0 && (zoid = camera->zoid, zoid != (void *)0) && zoid->joint != (void *)0) {
        zoid_flags = camZdLimit2(camera, zoid);
        if (zoid->target_pending != 0) {
            target = &Zoid[zoid->target_slot];
            if (target != 0 && target->joint == (void *)0) {
                target = 0;
            }
            target_flags = camZdLimit2(camera, target);
        } else if (zoid_vs3(zoid)->b_1e87) {
            target_flags = sCameraIn2(camera, grdObjGetJObj(zoid_vs3(zoid)->object_index_1e89));
        } else {
            target_flags = 0;
        }
        if (camera->field_1E4 <= 0x3C) {
            if (target_flags & 0xF) {
                camera->focus_distance += lit_489[0];
            } else if (zoid_flags & 0xF) {
                camera->field_1BC = 0x3C;
                camera->focus_distance -= 0.2;
            } else {
                if (camera->focus_distance > 100.0f) {
                    camera->focus_distance -= 0.02;
                }
                if (camera->focus_distance < 100.0f) {
                    camera->focus_distance += 0.02;
                }
            }
            if (camera->focus_distance <= lit_377[0]) {
                camera->focus_distance = lit_377[0];
            }
            if (camera->focus_distance >= 200.0f) {
                camera->focus_distance = 200.0f;
            }
        }
    }
}

#endif

#ifdef ZOIDS_PORT64
extern f32 *grdObjGetPt_vs3(s32 index);

void camSameTime_vs3(CameraState2 *camera)
{
    if (!camera || !camera->zoid || !camera->zoid->joint)
        return;
    ZoidState *zoid = camera->zoid;
    ZoidVs3Ext *ext = zoid_vs3(zoid);
    camera->field_1E4++;
    if (!chkPos(camera->prev_zoid_pos, zoid->position))
        camera->field_1E4 = 0;
    s32 slot = (u8)zoid->target_slot;
    if (slot >= 16)
        zoid->target_pending = 0;
    f32 *target = 0;
    if (zoid->target_pending && Zoid[slot].joint)
        target = Zoid[slot].position;
    if (ext->b_1e87)
        target = grdObjGetPt_vs3(ext->object_index_1e89);
    if (target && !chkPos(camera->prev_target_pos, target))
        camera->field_1E4 = 0;
    for (s32 i = 0; i < 3; i++) {
        camera->prev_zoid_pos[i] = zoid->position[i];
        if (target)
            camera->prev_target_pos[i] = target[i];
    }
}
#endif

#ifdef ZOIDS_PORT64
void linierCamXZ_vs3(CameraState2 *camera, s32 snap)
{
    f32 eye_rate = 0.15f;
    f32 interest_rate = 0.35f;
    if (snap == 0) {
        eye_rate = (f32)(eye_rate * 0.1);
        interest_rate = (f32)(interest_rate * 0.1);
    }
    for (s32 i = 0; i < 3; i++) {
        camera->interest[i] = sLiner((&camera->focus.x)[i], camera->interest[i], interest_rate);
        camera->eye[i] = sLiner((&camera->relative_origin.x)[i], camera->eye[i], eye_rate);
    }
}
#endif

#ifdef ZOIDS_PORT64
s32 searchCamBetterOnAtk_vs3(CameraState2 *camera, ZoidState *zoid, s32 slot)
{
    s32 mount;
    s32 flag;
    s32 index;
    f32 angle;
    f32 magnitude;

    mount = camera->mount_index;
    flag = 0;
    if (mount == 0x12 || mount == 0x13)
        flag = 1;
    if (zoid == 0)
        return 0x14;
    if (zoid->joint == 0)
        return 0x14;
    if (zoid->field_1DA0 == -1)
        return 0x14;
    if (zoid->field_1DA0 == 5)
        return 0x14;
    if (zoid->jump_phase != 0)
        return 0x14;
    if (zoid->action == 0)
        return 0x14;
    if (zoid->field_1DD4 != 0)
        return 0x14;
    if (slot == -1000)
        return 0x14;
    if (zoid->distances[slot] > 60.0f)
        return 0x14;
    if (camera->mount_blocked[mount] != 0)
        return 0x14;
    if (flag != 0)
        return mount;
    if (zoid->attack_target != slot)
        return 0x14;
    angle = zoid->target_angles[slot];
    magnitude = angle;
    *(u32 *)&magnitude &= 0x7FFFFFFF;
    if (magnitude > 1.2217304555555555)
        return 0x14;
    if (angle >= lit_377[0])
        index = 0x12;
    else
        index = 0x13;
    if (camera->mount_blocked[index] != 0 || camera->mount_hidden[index] != 0)
        return 0x14;
    camera->mount_index = 0;
    return index;
}
#endif

#ifdef ZOIDS_PORT64
static s32 searchCamBetterOnAtkObj_vs3(CameraState2 *camera, ZoidState *zoid, s32 slot)
{
    s32 mount = camera->mount_index;
    if (!zoid || !zoid->joint || zoid->field_1DA0 == -1 || zoid->field_1DA0 == 5 ||
        zoid->jump_phase || !zoid->action || zoid->field_1DD4 || slot == -1000 ||
        camera->mount_blocked[mount])
        return 20;
    if (mount == 18 || mount == 19)
        return mount;
    grdObjGetPt_vs3(slot);
    if (camera->mount_blocked[18] || camera->mount_hidden[18])
        return 20;
    camera->mount_index = 0;
    return 18;
}

void searchCamBetterOn_vs3(CameraState2 *camera)
{
    s32 dead;
    s32 slot;
    s32 i;
    s32 j;
    ZoidState *zoid;

    dead = 0;
    slot = -1000;
    zoid = camera->zoid;
    j = 20;
    if (zoid != 0) {
        if (zoid->target_pending) {
            slot = zoid->target_slot;
            j = searchCamBetterOnAtk(camera, zoid, slot);
        }
        if (zoid_vs3(zoid)->b_1e87) {
            slot = zoid_vs3(zoid)->object_index_1e89;
            j = searchCamBetterOnAtkObj_vs3(camera, zoid, slot);
        }
    }
    i = 20;
    dead = 0;
    if (j != 20)
        i = j;
    if (i == 20) {
        for (i = 0, j = 10; i < 20; i++, j++) {
            if (j >= 20)
                j = 0;
            if (camera->mount_times[j] >= 60 && !camera->mount_blocked[j] && !camera->mount_hidden[j])
                break;
        }
    }
    if (i == 20) {
        for (i = 0, j = 10; i < 20; i++, j++) {
            if (j >= 20)
                j = 0;
            if (camera->mount_times[j] >= 60 && !camera->mount_blocked[j])
                break;
        }
    }
    if (i == 20) {
        for (i = 0, j = 10; i < 20; i++, j++) {
            if (j >= 20)
                j = 0;
            if (camera->mount_times[j] >= 60 && !camera->mount_hidden[j])
                break;
        }
    }
    if (i == 20) {
        for (i = 0, j = 10; i < 20; i++, j++) {
            if (j >= 20)
                j = 0;
            if (!camera->mount_blocked[j])
                break;
        }
    }
    if (i == 20)
        j = 10;
    if (camera->mount_index != j) {
        camera->mount_index = j;
        camera->field_1E4 = 0;
        camera->mount_timer = 0;
        camera->focus_distance = 45.0F;
        // VS3: unsure: sentinel -1000 cannot index the host array safely.
        if (slot >= 0 && slot < 16) {
            if (camera->zoid_distance[slot] > 200.0f)
                camera->focus_distance = 10.0f;
        }
        camera->field_1BC = 60;
    }
}
#endif

#ifdef ZOIDS_PORT64
void sCameraON_vs3(CameraState2 *camera)
{
    sCameraFollow_vs3(camera, 0);
}

void sCameraFollow_vs3(CameraState2 *camera, int snap)
{

    s32 flag;
    s32 i;
    void *table;
    ZoidState *zoid;
    s32 pad1;
    u8 *entry;
    s32 pad2;
    s32 mount;
    GroundMask mask = {{0, 255, 0, 0}};

    if (camera != (void *)0 && camera->cobj != (void *)0 && (zoid = camera->zoid, zoid != (void *)0)) {
        table = zoid->field_2090;
        if (table != 0)
            entry = (u8 *)table + camera->mount_index * 16;
        else
            entry = 0;
        flag = 0;
        for (i = 0; i < 20; i++) {
            camera->mount_times[i]++;
            if (camera->mount_times[i] > 36000)
                camera->mount_times[i] = 36000;
        }
        camSameTime(camera);
        camInMine((CamMine *)camera, zoid);
        camInEnemy(camera, zoid);
        camera->mount_timer++;
        mount = camera->mount_index;
        if (mount == 20)
            mount = 0;
        if (zoid->target_pending != 0) {
            if (camera->mount_blocked[mount] != 0 || camera->mount_hidden[mount] != 0)
                flag = 1;
        } else {
            if (camera->mount_blocked[mount] != 0)
                flag = 1;
        }
        if (camera->mount_timer > 120)
            flag = 1;
        if (camera->mount_timer > 60 && entry != 0 && *(s32 *)(entry + 8) <= 5)
            flag = 1;
        if (camera->mount_timer > 60 && zoid->target_pending != 0 && camera->mount_index < 10)
            flag = 1;
        if ((GameMode[1] == 2 || GameMode[1] == 3) && GameMode[2] == 1)
            flag = 0;
        if (flag != 0) {
            if (zoid->target_pending != 0)
                searchCamBetterOn(camera);
            else
                searchCamBetterOff(camera);
        }
        if ((GameMode[1] == 2 || GameMode[1] == 3) && GameMode[2] == 1)
            camera->mount_index = 13;
        if (zoid->target_pending != 0 || zoid_vs3(zoid)->b_1e87) {
            setCamTgtLockON(camera);
            sCameraCalcET(camera);
        } else {
            setCamTgtLockOFF(camera);
        }
        angLimit(camera->focus_heading);
        camPara(camera);
        camLimit(camera);
        if (camera->field_1BC != 0)
            camera->field_1BC--;
        pad1 = 3;
        pad2 = 3;
        sCamBallOut(camera, 10.0f);
        if (linierCamLimitXZ(camera, 5.0f) != 0)
            camera->field_1BC = 180;
        if (zoid->current_animation == 5)
            camera->field_1BC = 180;
        if (zoid->current_animation == 8)
            camera->field_1BC = 180;
        if (snap) {
            // The previous camera and the recovered mount can be an arena apart.
            for (i = 0; i < 3; ++i) {
                camera->eye[i] = (&camera->relative_origin.x)[i];
                camera->interest[i] = (&camera->focus.x)[i];
            }
        } else if (camera->field_1BC != 0) {
            linierCamXZ(camera, 1);
        }
        if (mount == 20)
            camCockpit(camera, camera->zoid);
        if (60.0f != HSD_CObjGetFov(camera->cobj))
            HSD_CObjSetFov(camera->cobj, 60.0f);
        HSD_CObjSetInterest(camera->cobj, (Vec3 *)camera->interest);
        HSD_CObjSetEyePosition(camera->cobj, (Vec3 *)camera->eye);
        sCameraCalc(camera);
        for (i = 0; i < 3; i++) {
            camera->saved_eye[i] = camera->eye[i];
            camera->saved_interest[i] = camera->interest[i];
        }
    }
}
#endif

#ifdef ZOIDS_PORT64
void sCameraSetShadow_vs3(CameraState2 *camera)
{
    HSD_LObj *light;
    HSD_LObj *next;

    if (camera != (void *)0 && camera->cobj != (void *)0 && GameMode[1] != 5) {
        light = camera->lights;
        while (light != 0) {
            if ((light->flags & LOBJ_TYPE_MASK) != LOBJ_AMBIENT) {
                camera->shadow = makeShadow(light);
                HSD_ShadowAddObject(camera->shadow, camera->zoid->joint);
                HSD_ShadowSetActive(camera->shadow, 0);
                break;
            }
            if (light == (void *)0)
                next = 0;
            else
                next = light->next;
            light = next;
        }
    }
}
#endif

#ifdef ZOIDS_PORT64
void zdSuperAtackAng_vs3(ZoidState *zoid, CameraState2 *camera)
{
    if (zoid == 0 || zoid->joint == 0 || zoid->anim_data == 0)
        return;

    ZoidControlData *data = (ZoidControlData *)zoid->anim_data;
    s32 mount = zoid->weapon_mount;
    s32 state = mount == -1 ? 0 : zoid->weapon_mounts[mount].state;
    s32 kind = mount == -1 ? 0 : data->field_0140[mount];
    if (zoid->animation_frame == 0)
        kind = 0;
    s32 active = kind == 2 && (state == 1 || state == 2 || state == 3 || state == 6);
    f32 limit = 0.3490658402442932f;
    f32 angle;

    if (active) {
        f32 rate = (f32)(*(s32 *)((u8 *)data + 0xDC) / 1000.0);
        angle = (f32)(-(double)zoid->field_1C74 * ((2.0 * 3.1415926 * (double)rate) / 360.0));
        if (camera->scope_on_vs3 != 0)
            angle = (f32)((double)(angle * camera->fov) / 60.0);
        angle += zoid->heading;
        angLimit(&angle);
        zoid->heading = angle;

        angle = (f32)(-(double)zoid->field_1C78 * ((2.0 * 3.1415926 * (double)rate) / 360.0));
        if (camera->scope_on_vs3 != 0)
            angle = (f32)((double)(angle * camera->fov) / 60.0);
        angle += zoid->high_angle;
    } else {
        angle = zoid->high_angle;
        if (zoid_vs3(zoid)->flight_mode_170 == 0) {
            if (angle < 0.0f) {
                angle = (f32)((double)angle + 0.026179938333333336);
                if (angle > 0.0f)
                    angle = 0.0f;
            }
            if (angle > 0.0f) {
                angle = (f32)((double)angle - 0.026179938333333336);
                if (angle < 0.0f)
                    angle = 0.0f;
            }
        } else {
            limit = 1.0471975803375244f;
        }
    }
    angLimit(&angle);
    if (angle > limit)
        angle = limit;
    if (angle < -limit)
        angle = -limit;
    zoid->high_angle = angle;
}
#endif

#ifdef ZOIDS_PORT64
s32 zdSatkOk_vs3(ZoidState *zoid)
{
    s32 anim;
    s32 mode;

    if (zoid == 0)
        return 0;
    if (zoid->joint == 0)
        return 0;
    if (zoid->weapon_mount == 0x13 && *(s32 *)((u8 *)zoid + ZS_1738) == 2)
        return 1;
    mode = zoid->action;
    switch (mode) {
    case 1:
    case 2:
    case 23:
    case 24:
    case 25:
    case 26:
    case 52:
        return 0;
    }
    anim = zoid->current_animation;
    switch (anim) {
    case 4:
    case 5:
    case 8:
        return 0;
    }
    if (zoid->field_1C90[2] > 0.1 || zoid->field_1C90[0] > 0.1)
        return 0;
    if (zoid->action != 0)
        return 0;
    if (zoid->field_1DAC != 0)
        return 0;
    if (zoid->field_1DB0 <= 0xF)
        return 0;
    if (zoid->field_1DD4 != 0)
        return 0;
    return 1;
}
#endif
}
#endif
