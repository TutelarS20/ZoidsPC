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

typedef struct AiState2 {
    u8 pad_00[0x40];
    s32 field_40;
    u8 pad_44[0x8C - 0x44];
    s32 previous_command;
    s32 command;
} AiState2;

typedef struct PersonData2 {
    u8 pad_00[0x38];
    s16 field_38;
    u8 pad_3A[0x68 - 0x3A];
} PersonData2;

typedef struct RrrBuf {
    u8 data[512] __attribute__((aligned(32)));
} RrrBuf;

extern RrrBuf rrrbuf;
extern ZoidState Zoid[16];
extern s32 sCamMuteki;
extern s32 gameTime;
extern s32 padBy;
extern s32 rumble;
extern s32 nowStage;
extern u32 vsyncN;
extern s32 dspPartnerMsgTm;
extern s32 dspPartnerMsgTm2;
extern s32 dspPartnerMsgF;
extern s32 dspOrderAI;
extern s32 dspOrderTm;
extern s8 mgI[];
extern PersonData2 Tea_persondat[];

extern void sCameraTargetZoid(CameraState2 *camera, ZoidState *zoid);
extern void sEffectSet(s32 type, s32 mode, f32 *position, void *source, ZoidState *zoid);
extern void camDispZoid(CameraState2 *camera, ZoidState *zoid, u8 *control);
extern s32 zdSatkOk(ZoidState *zoid);
extern void zdWeaponChg(ZoidState *zoid);
extern void zdWeaponFireON(ZoidState *zoid);
extern void zdWeaponFireOFF(ZoidState *zoid);
extern void zdAtack1(ZoidState *zoid);
extern void ZoidSearchNextTarget(ZoidState *zoid);
extern void zdStep0f(ZoidState *zoid, f32 angle);
extern void *zdWeaponScope(ZoidState *zoid, s32 mount, HSD_JObj **barrel = nullptr);
extern void PartnerFaceV(s32 face, s32 frames, s32 person, s32 voice);
extern s32 HSD_Randi(s32 maximum);
extern void zdSuperAtackAng(ZoidState *zoid, CameraState2 *camera);
extern f32 atan2f(f32 y, f32 x);
extern void angLimit(f32 *angle);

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

extern f32 sinf(f32 x);
extern f32 cosf(f32 x);
extern f32 sColPosAndY(Vec3 *point, u16 *selector, GroundMask *mask);
extern f32 sColPtAll(f32 *first, f32 *second, GroundMask *mask);
extern ModelArchive *dspBP;
extern ModelArchive *dspMessage;
extern ModelArchive *dspOrder;
extern ModelArchive *dspPause;
extern ModelArchive *dspWarn;
extern s32 vcSeekMode;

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
extern f32 sColPt(Vec3 *start, Vec3 *end, GroundMask *mask);
extern f32 acosf(f32 x);
extern f32 sLenJobj(HSD_JObj *a, HSD_JObj *b);
extern s32 sctblLen;
extern s32 sCamNN;
extern s32 sCamNS;
extern s32 camZdLimit2(CameraState2 *camera, ZoidState *zoid);
extern s32 chkPos(f32 *a, f32 *b);

typedef struct IntSeE {
    f32 distance;
    s16 se;
    f32 x;
    f32 z;
    s32 handle;
    s32 timer;
    s32 delay;
} IntSeE;

extern IntSeE IntSe[32];
extern char vcSeekStr[200];
extern char vcSeekNow[200];
extern u8 vcSeekIfo[60];
extern s32 vcSeekMode2;
extern s16 TEA_VOICEVOL;
extern void sReadPre(void);
extern s32 DVDClose(void *info);
extern s32 StrCmp(char *a, char *b);
extern void TEA_VoiceFilePlay(char *name, u8 vol, s32 flag);
extern s32 camVoiceSeekFile(char *name);
extern void HSD_AudioStreamVolume(s32 a);
extern void HSD_AudioStreamStop(s32 a);
extern s32 DVDConvertPathToEntrynum(char *path);
extern s32 DVDFastOpen(s32 entry, void *info);
extern s32 DVDReadAsyncPrio(void *info, void *buf, s32 len, s32 off, void *cb, s32 prio);
extern char *strcpy(char *d, const char *s);
extern s32 camVoiceSeekCB(void *arg);
extern void OSReport(const char *format, ...);
extern void camVoiceClose(void);
extern void sCameraReset(CameraState2 *camera);
extern s32 camVoiceSeek(const char *name);
extern void ZeroMemory(void *p, s32 n);
extern int sprintf(char *s, const char *format, ...);
extern void GXGetProjectionv(f32 *ptr);
extern void GXGetViewportv(f32 *vp);
extern void HSD_CObjGetViewingMtx(void *cobj, f32 (*mtx)[4]);
extern f32 (*HSD_CObjGetInvViewingMtxPtr(void *cobj))[4];
extern void PSMTXCopy(f32 (*src)[4], f32 (*dst)[4]);
extern f32 PSVECMag(Vec3 *vector);
#define sCam ((CameraState2 *)sCamera)

typedef struct ScreenPoint {
    f32 x, y;
} ScreenPoint;
extern s32 nowShadow;
extern void *camTmp;
extern void shadowRendering(void *shadow, s32 index);
extern struct HSD_Shadow *makeShadow(HSD_LObj *light);
extern void HSD_ShadowAddObject(struct HSD_Shadow *shadow, HSD_JObj *jobj);
extern void HSD_ShadowSetActive(struct HSD_Shadow *shadow, int active);
extern s32 TEA_SeOnF(u16 se, f32 x, f32 z);
extern s32 HSD_AudioSFXCheck(s32 handle);
extern void camVoiceSeekInt(void);
extern void GXProject(f32 x, f32 y, f32 z, f32 mtx[3][4], f32 *pm, f32 *vp, f32 *sx, f32 *sy, f32 *sz);
extern s32 sctblMin1a[4];
extern s32 sctblMin2a[4];
extern s32 sctblMin2b[4];
extern s32 sctblMin3a[4];
extern s32 sctblMin3b[4];
extern s32 sctblMax1a[4];
extern s32 sctblMax2a[4];
extern s32 sctblMax2b[4];
extern s32 sctblMax3a[4];
extern s32 sctblMax3b[4];
extern s32 sCameraIn2(CameraState2 *camera, HSD_JObj *joint);
extern f32 sLenPoint3dR(Vec3 *point);
extern s32 GameMode[];
extern void sCameraRela(CameraState2 *camera, Vec3 *position, Vec3 *relative);
extern s32 SE_TableList[];
extern f32 sLiner(f32 a, f32 b, f32 t);
void sCameraCtrl(CameraState2 *camera);

#ifdef ZOIDS_PORT64
extern const f32 lit_377[1];
extern const f64 lit_489[1];
extern const f32 lit_491[1];
#else
namespace { __declspec(section ".sdata2") extern const f32 lit_377[1] = { 0.0f }; }
namespace { __declspec(section ".sdata2") extern const f64 lit_489[1] = { 0.5 }; }
namespace { __declspec(section ".sdata2") extern const f32 lit_491[1] = { 1.0f }; }
#endif
extern s32 sctblLen;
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

#pragma dont_inline off
static inline f32 offCos(f32 x)
{
    return cosf(x);
}


void setCamTgtLockOFF(CameraState2 *camera)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) {
        setCamTgtLockOFF_vs3(camera);
        return;
    }
#endif
    s32 *mount;
    u8 *control;
    ZoidState *zoid;
    HSD_JObj *joint;
    s32 i;
    f32 angle;
    f32 position[3];
    void *anim;
    f32 distance;
    f32 horizontal;

    if (camera != (void *)0 && (zoid = camera->zoid) != (void *)0 && zoid->joint != (void *)0
        && (control = (u8 *)zoid->field_2090, anim = zoid->anim_data, mount = (s32 *)(control + camera->mount_index * 16),
            (joint = zoid->weapon_slots[*mount].joint) != (void *)0)) {
        angle = zoid->heading;
        distance = camera->focus_distance;
        if (distance < lit_489[0])
            distance = 0.5f;
        camera->focus_heading[0] = angle;
        angLimit(&angle);
        for (i = 0; i < 3; i++)
            position[i] = joint->matrix[i][3];
        position[0] += distance * sinf(angle);
        position[2] += distance * offCos(angle);
        position[1] += 2.0f;
        horizontal = distance;
        (void)horizontal;
        for (i = 0; i < 3; i++)
            (&camera->focus.x)[i] = position[i];
    }
}
#pragma dont_inline on
void setCamTgtLockON(CameraState2 *camera)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) {
        setCamTgtLockON_vs3(camera);
        return;
    }
#endif
    s32 *mount;
    u8 *control;
    ZoidState *zoid;
    HSD_JObj *joint;
    ZoidState *enemy;
    void *anim;
    f32 ratio;
    f32 length;
    f32 weight;
    f32 joint_weight;
    s32 i;

    if (camera != (void *)0 && (zoid = camera->zoid) != (void *)0 && zoid->joint != (void *)0
        && (control = (u8 *)zoid->field_2090, anim = zoid->anim_data, mount = (s32 *)(control + camera->mount_index * 16),
            (joint = zoid->weapon_slots[*mount].joint) != (void *)0)) {
        enemy = &Zoid[zoid->target_slot];
        if (enemy == (void *)0) {
            zoid->target_pending = 0;
            return;
        }
        ratio = camera->focus_distance / 200.0f;
        length = sLenJobj(enemy->camera_joint, joint);
        if (length * ratio < 10.0f) {
            if (length > lit_491[0])
                ratio = (f32)(10.0 / length);
        }
        weight = ratio;
        joint_weight = lit_491[0] - weight;
        for (i = 0; i < 3; i++)
            (&camera->focus.x)[i] = enemy->camera_joint->matrix[i][3] * weight + joint->matrix[i][3] * joint_weight;
    }
}

s32 sCameraIn2(CameraState2 *cam, HSD_JObj *jobj)
{
    f32 pp[3];
    s32 sc[2];
    s32 dead;
    s32 outcode;
    s32 *min;
    s32 *max;

    if (jobj == (void *)0)
        return 0;
    GXProject(jobj->matrix[0][3], jobj->matrix[1][3], jobj->matrix[2][3], cam->view, cam->projection, cam->viewport, &pp[0], &pp[1], &pp[2]);
    sc[0] = (s32)pp[0];
    sc[1] = (s32)pp[1];
    if (pp[2] >= 1.0)
        return 0xf;
    min = sctblMin1a;
    max = sctblMax1a;
    if (sCamNN == 2) {
        if (sCamNS == 0) {
            if (cam->half == 0) {
                min = sctblMin2a;
                max = sctblMax2a;
            } else {
                min = sctblMin2b;
                max = sctblMax2b;
            }
        } else {
            if (cam->half == 0) {
                min = sctblMin3a;
                max = sctblMax3a;
            } else {
                min = sctblMin3b;
                max = sctblMax3b;
            }
        }
    }
    dead = 0;
    if (sc[0] < min[0]) {
        outcode = 2;
        return outcode;
    }
    if (sc[0] > min[1]) {
        outcode = 8;
        return outcode;
    }
    if (sc[1] < min[2])
        return 1;
    if (sc[1] > min[3])
        return 4;
    if (sc[0] > max[0] && sc[0] < max[1] && sc[1] > max[2] && sc[1] < max[3])
        return 0x10;
    return 0;
}

s32 camZdLimit2(CameraState2 *camera, ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3)
        return camZdLimit2_vs3(camera, zoid);
#endif
    s32 result;
    s32 index;
    u8 *control;
    s32 *mount;
    HSD_JObj *joint;
    s32 hit;

    if (zoid == (void *)0)
        return 0;
    if (zoid->joint == (void *)0)
        return 0;
    if (camera == (void *)0)
        return 0;
    index = camera->mount_index;
    control = (u8 *)zoid->field_2090;
    mount = (s32 *)(control + index * 16);
    joint = zoid->weapon_slots[*mount].joint;
    if (camera->zoid == zoid && joint != 0 && mount[2] < 10)
        return sCameraIn2(camera, joint);
    result = 0;
    hit = sCameraIn2(camera, zoid->joint);
    result |= hit;
    hit = sCameraIn2(camera, zoid->head_base_joint);
    result |= hit;
    hit = sCameraIn2(camera, zoid->hip_base_joint);
    result |= hit;
    hit = sCameraIn2(camera, zoid->feet[2].joint);
    result |= hit;
    hit = sCameraIn2(camera, *(HSD_JObj **)zoid->tail_coobjs[0]);
    result |= hit;
    return result;
}

void camLimit(CameraState2 *camera)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { camLimit_vs3(camera); return; }
#endif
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
        } else {
            target_flags = 0x10;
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

s32 chkPos(f32 *a, f32 *b)
{
    s32 i;
    f32 diff;
    for (i = 0; i < 3; i++) {
        diff = a[i] - b[i];
        if (i == 1)
            diff = diff / 10.0f;
        if ((s32)diff != 0)
            return 0;
    }
    return 1;
}

s32 linierCamLimitXZ(CameraState2 *camera, f32 radius)
{
    Vec3 *interest = (Vec3 *)camera->interest;
    Vec3 *focus = &camera->focus;
    Vec3 *eye = (Vec3 *)camera->eye;
    Vec3 *origin = &camera->relative_origin;
    f32 limit = radius * radius;
    f32 dist;
    f32 x, y, z;
    z = origin->z - eye->z;
    x = origin->x - eye->x;
    y = origin->y - eye->y;
    dist = x * x + z * z + y * y;
    if (dist > limit)
        return 1;
    z = focus->z - interest->z;
    x = focus->x - interest->x;
    y = focus->y - interest->y;
    dist = x * x + z * z + y * y;
    if (dist > limit / 2.0F / 2.0F)
        return 1;
    return 0;
}

void linierCamXZ(CameraState2 *camera, s32 snap)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) {
        linierCamXZ_vs3(camera, snap);
        return;
    }
#endif
    s32 i;
    f32 eye_rate = 0.3f;
    f32 interest_rate = 0.35f;

    if (snap == 0) {
        snap *= 0.1;
    }
    for (i = 0; i < 3; i++) {
        camera->interest[i] = sLiner((&camera->focus.x)[i], camera->interest[i], interest_rate);
        camera->eye[i] = sLiner((&camera->relative_origin.x)[i], camera->eye[i], eye_rate);
    }
}

#pragma dont_inline off
s32 sCamBallOut(CameraState2 *camera, f32 radius)
{
    f32 length;
    f32 delta[3];
    s32 axis;

    for (axis = 0; axis < 3; axis++)
        delta[axis] = (&camera->focus.x)[axis] - (&camera->relative_origin.x)[axis];
    length = calcSqrt(delta[0] * delta[0] + delta[2] * delta[2]);
    if (length > radius)
        return;
    if (lit_377[0] != length) {
        for (axis = 0; axis < 3; axis++)
            (&camera->focus.x)[axis] = (&camera->relative_origin.x)[axis] + radius * delta[axis] / length;
    }
}
#pragma dont_inline on

void searchCamBetterOff(CameraState2 *camera)
{
    s32 i;

    for (i = 0; i < 20; i++) {
        if (camera->mount_times[i] >= 60) {
            if (!camera->mount_blocked[i])
                break;
        }
    }
    if (i == 20) {
        for (i = 0; i < 20; i++) {
            if (!camera->mount_blocked[i])
                break;
        }
    }
    if (i == 20)
        i = 0;
    if (camera->mount_index != i) {
        camera->mount_index = i;
        camera->field_1E4 = 0;
        camera->mount_timer = 0;
        camera->focus_distance = 10.0F;
        camera->field_1BC = 60;
    }
}

s32 searchCamBetterOnAtk(CameraState2 *camera, ZoidState *zoid, s32 slot)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return searchCamBetterOnAtk_vs3(camera, zoid, slot);
#endif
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
    if (slot == -1)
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

void searchCamBetterOn(CameraState2 *camera)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { searchCamBetterOn_vs3(camera); return; }
#endif
    s32 dead;
    s32 slot;
    s32 i;
    s32 j;
    ZoidState *zoid;

    dead = 0;
    slot = -1;
    zoid = camera->zoid;
    if (zoid != 0)
        slot = zoid->target_slot;
    i = 20;
    dead = 0;
    j = searchCamBetterOnAtk(camera, zoid, slot);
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
        if (slot != -1) {
            if (camera->zoid_distance[slot] > 200.0f)
                camera->focus_distance = 10.0f;
        }
        camera->field_1BC = 60;
    }
}

}
