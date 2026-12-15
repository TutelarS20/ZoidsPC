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
extern const f64 lit_490[1];
extern const f32 lit_491[1];
#else
namespace { __declspec(section ".sdata2") extern const f32 lit_377[1] = { 0.0f }; }
namespace { __declspec(section ".sdata2") extern const f64 lit_489[1] = { 0.5 }; }
namespace { __declspec(section ".sdata2") extern const f64 lit_490[1] = { 3.0 }; }
namespace { __declspec(section ".sdata2") extern const f32 lit_491[1] = { 1.0f }; }
#endif
extern void camInMine(CamMine *camera, ZoidState *zoid);

void camSameTime(CameraState2 *camera)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) {
        camSameTime_vs3(camera);
        return;
    }
#endif
    s32 slot;
    ZoidState *zoid;
    ZoidState *enemy;
    s32 i;

    if (camera != 0 && (zoid = camera->zoid) != 0 && zoid->joint != 0) {
        camera->field_1E4++;
        if (chkPos(camera->prev_zoid_pos, zoid->position) == 0)
            camera->field_1E4 = 0;
        slot = zoid->target_slot;
        if (slot < 0 || slot >= 16)
            zoid->target_pending = 0;
        enemy = 0;
        if (zoid->target_pending != 0) {
            enemy = &Zoid[slot];
            if (enemy->joint == 0)
                enemy = 0;
        }
        if (enemy != 0) {
            if (chkPos(camera->prev_target_pos, enemy->position) == 0)
                camera->field_1E4 = 0;
        }
        for (i = 0; i < 3; i++) {
            camera->prev_zoid_pos[i] = zoid->position[i];
            if (enemy != 0)
                camera->prev_target_pos[i] = enemy->position[i];
        }
    }
}
void sCameraLenZoid(CameraState2 *camera)
{
    s32 i;
    s32 axis;

    for (i = 0; i < 16; i++) {
        ZoidState *zoid = &Zoid[i];
        camera->zoid_distance[i] = 1000000000.0F;
        if (zoid->joint != (void *)0) {
            Vec3 delta;
            for (axis = 0; axis < 3; axis++)
                ((f32 *)&delta)[axis] = camera->eye[axis] - zoid->camera_joint->matrix[axis][3];
            camera->zoid_distance[i] = PSVECMag(&delta);
        }
    }
}

void camCockpit(CameraState2 *camera, ZoidState *zoid)
{
    HSD_JObj *joint;
    s32 axis;

    if (camera == (void *)0)
        return;
    if (zoid == (void *)0)
        return;
    if (zoid->joint == (void *)0)
        return;
    joint = zoid->weapon_slots[19].joint;
    if (joint == 0)
        return;
    for (axis = 0; axis < 3; axis++) {
        f32 translation = joint->matrix[axis][3];
        camera->eye[axis] = translation;
        camera->interest[axis] = translation + 10.0F * joint->matrix[axis][0];
    }
}

void sCameraON(CameraState2 *camera)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { sCameraON_vs3(camera); return; }
#endif
    s32 linierCamXZ_mode;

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
        if (flag != 0) {
            if (zoid->target_pending != 0)
                searchCamBetterOn(camera);
            else
                searchCamBetterOff(camera);
        }
        if ((GameMode[1] == 2 || GameMode[1] == 3) && GameMode[2] == 1)
            camera->mount_index = 13;
        if (zoid->target_pending != 0) {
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
        if (camera->field_1BC != 0) {
            linierCamXZ_mode = 1;
            linierCamXZ(camera, linierCamXZ_mode);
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

void camDispZoid(CameraState2 *camera, ZoidState *zoid, u8 *control)
{
}
void zdSuperAtackAng(ZoidState *zoid, CameraState2 *camera)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { zdSuperAtackAng_vs3(zoid, camera); return; }
#endif
    ZoidControlData *data;
    f32 angle;
    s32 kind;
    f32 limit;
    s32 flag;
    s32 mount;
    s32 state;

    flag = 0;
    limit = 0.3490658402442932f;
    if (zoid == 0)
        return;
    if (zoid->joint == 0)
        return;
    data = (ZoidControlData *)zoid->anim_data;
    if (data == 0)
        return;
    mount = zoid->weapon_mount;
    if (mount == -1) {
        kind = 0;
        state = 0;
    } else {
        state = zoid->weapon_mounts[mount].state;
        kind = data->field_0140[mount];
    }
    if (zoid->animation_frame == 0)
        kind = 0;
    if (mount == -1)
        kind = 0;
    if (kind == 2) {
        if (state == 2 || state == 3 || state == 1 || state == 6)
            flag = 1;
    }
    if (mount == -1)
        flag = 0;
    if (flag != 0) {
        angle = -zoid->field_1C74 * (2.0 * (3.1415926 * (f32)(*(s32 *)((u8 *)data + 0xDC) / 1000.0)) / 360.0);
        if (camera->death_or_legacy_scope != 0)
            angle = angle * camera->fov / 60.0;
        angle = angle + zoid->heading;
        angLimit(&angle);
        zoid->heading = angle;
    }
    if (flag != 0) {
        angle = -zoid->field_1C78 * (2.0 * (3.1415926 * (f32)(*(s32 *)((u8 *)data + 0xDC) / 1000.0)) / 360.0);
        if (camera->death_or_legacy_scope != 0)
            angle = angle * camera->fov / 60.0;
        angle = angle + zoid->high_angle;
    } else {
        angle = zoid->high_angle;
        if (angle < lit_377[0]) {
            angle += 0.026179938333333336;
            if (angle > lit_377[0])
                angle = lit_377[0];
        }
        if (angle > lit_377[0]) {
            angle = angle - 0.026179938333333336;
            if (angle < lit_377[0])
                angle = lit_377[0];
        }
    }
    angLimit(&angle);
    if (angle > limit)
        angle = limit;
    if (angle < -limit)
        angle = -limit;
    zoid->high_angle = angle;
}


s32 zdSatkOk(ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return zdSatkOk_vs3(zoid);
#endif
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

#pragma dont_inline off
static inline f32 absf(f32 value)
{
    *(u32 *)&value &= 0x7FFFFFFF;
    return value;
}

static inline f32 camSqrt(f32 value)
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


void sCameraCtrl(CameraState2 *camera)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { sCameraCtrl_vs3(camera); return; }
#endif
    s32 i;
    s32 old;
    AiState2 *ai;
    u8 *control;
    s32 command;
    ZoidState *zoid;
    s32 index;
    s32 roll;
    s32 saved;
    s8 held;
    f32 angle;
    s8 started;
    s32 mode;
    s32 old_scope;
    f32 delta;
    s32 person;
    void *scope;
    s32 mount;
    PadState2 *pad;
    ZoidState *partner;
    f32 scale;
    f32 x;
    f32 y;
    f32 length;
    f32 yaw;
    f32 previous;
    f32 magnitude;
    f32 sx;
    f32 sy;

    if (camera != (void *)0 && camera->cobj != (void *)0 && (pad = camera->pad) != (void *)0) {
        zoid = camera->zoid;
        control = 0;
        if (zoid != 0) {
            control = (u8 *)zoid->anim_data;
        }
        if (sCamMuteki != 0) {
            zoid->health = zoid->max_health;
            gameTime = -1;
        }
        if (sCamMuteki == 2) {
            for (i = 0; i < 16; i++) {
                if (Zoid[i].joint != (void *)0) {
                    Zoid[i].health = Zoid[i].max_health;
                }
            }
        }
        scale = (f32)padBy / 100.0;
        if (zoid->booster_on != 0) {
            scale = 4.0 * ((f32)padBy / 100.0);
        }
        index = camera->target_index;
        saved = camera->field_1B4;
        sCameraTargetZoid(camera, &Zoid[index]);
        if (zoid != 0) {
            pad->rumble = zoid->rumble_timer != 0;
        } else {
            pad->rumble = 0;
        }
        if (rumble == 0) {
            pad->rumble = 0;
        }
        /* Vanilla rain spawn sites: see port/WEATHER-RAIN-NOTES.md. */
        if (port_config_rain_mode() == 0 && nowStage == 16 && vsyncN % 30 == 0) {
            sEffectSet(0x6A, 1, 0, zoid->joint, zoid);
        }
        camDispZoid(camera, zoid, control);
        camera->field_1B4 = saved;
        zoid->super_attack_input = pad->held_42 != 0 && pad->held_45 != 0;
        if ((s8)zoid->option_use_state != 0) {
            zoid->super_attack_input = 0;
        }
        if (zoid->death_started != 0) {
            zoid->super_attack_input = 0;
        }
        if (zdSatkOk(zoid) == 0) {
            zoid->super_attack_input = 0;
        }
        if (pad->pressed_5e != 0) {
            camera->zoid->requested_action = 2;
        }
        if (pad->pressed_61 != 0) {
            zdWeaponChg(zoid);
        }
        if (zoid->super_attack_input == 0) {
            if (pad->held_42 != 0 && zoid->field_1DA0 == -1 && zoid->weapon_mount == zoid->selected_weapon_mount) {
                zdWeaponFireON(zoid);
            } else {
                zdWeaponFireOFF(zoid);
            }
            if (pad->pressed_60 != 0) {
                zdAtack1(zoid);
            }
        }
        if (camera->death_or_legacy_scope != 0) {
            if (pad->held_40 != 0) {
                camera->fov += 0.3;
            }
            if (pad->held_41 != 0) {
                camera->fov -= 0.3;
            }
            zoid->target_pending = 0;
            zoid->requested_action = 0;
        } else {
            if (pad->pressed_5c != 0) {
                ZoidSearchNextTarget(camera->zoid);
            }
            if (pad->pressed_5b != 0 && camera->zoid != 0) {
                camera->zoid->target_pending = 0;
            }
        }
        if (camera->fov > 45.0f) {
            camera->fov = 45.0f;
        }
        if (camera->fov < lit_491[0]) {
            camera->fov = lit_491[0];
        }
        zoid->option_use_state = pad->held_47;
        if (zoid->death_started != 0) {
            zoid->option_use_state = 0;
        }
        sy = pad->substick_y;
        sx = pad->substick_x;
        magnitude = sx * sx + sy * sy;
        held = camera->substick_held;
        if (magnitude < 0.1) {
            held = 0;
        }
        if (magnitude > 0.3) {
            held = 1;
        }
        started = held != 0 && camera->substick_held == 0;
        camera->substick_held = held;
        if (started != 0) {
            angle = atan2f(-sx, sy);
            if (control != 0 && *(s32 *)(control + 0xF8) != 3) {
                zdStep0f(zoid, angle + camera->yaw - zoid->heading);
            } else if (absf(sx) > absf(sy)) {
                zdStep0f(zoid, angle + camera->yaw - zoid->heading);
            }
        }
        if (control != 0 && *(s32 *)(control + 0xF8) == 3) {
            if (absf(sx) < absf(sy)) {
                zoid->high_angle = sy;
            }
        }
        if (zoid != 0 && zoid->index == 0 && Zoid[2].joint != 0 && zoid->slot == Zoid[2].slot) {
            partner = &Zoid[2];
            ai = (AiState2 *)partner->ai;
            if (partner->death_started != 0) {
                ai = 0;
            }
            if (ai != 0 && mgI[0x3218] == 0) {
                old = ai->previous_command;
                dspPartnerMsgTm2++;
                if (dspPartnerMsgF == 0) {
                    ai->previous_command = 0;
                }
                if (dspPartnerMsgTm == 0) {
                    ai->command = 0;
                    command = -1;
                    if (pad->pressed_51 != 0) {
                        command = 3;
                    }
                    if (pad->pressed_52 != 0) {
                        command = 4;
                    }
                    if (pad->pressed_51 != 0) {
                        ai->command = 3;
                    }
                    if (pad->pressed_52 != 0) {
                        ai->command = 4;
                    }
                    if (pad->pressed_4f != 0) {
                        if (zoid->target_pending != 0) {
                            command = 1;
                        }
                        if (zoid->target_pending != 0) {
                            ai->command = 1;
                        }
                    }
                    if (ai->command == 1 && zoid->target_pending == 0) {
                        command = 0;
                    }
                    if (ai->command == 1 && zoid->target_pending == 0) {
                        ai->command = 0;
                    }
                    if (pad->pressed_50 != 0) {
                        command = 2;
                    }
                    if (pad->pressed_50 != 0) {
                        ai->command = 2;
                    }
                    if (zoid->death_started != 0) {
                        ai->command = old;
                    }
                    if (old != ai->command && ai->command != 0) {
                        person = partner->person;
                        if (dspPartnerMsgF == 0) {
                            roll = HSD_Randi(0x65);
                            if (roll <= Tea_persondat[person].field_38) {
                                dspPartnerMsgTm2 = 0;
                                PartnerFaceV(5, 60, person, 11);
                            } else {
                                ai->command = old;
                                PartnerFaceV(4, 60, person, 10);
                            }
                            dspPartnerMsgF = 0x258;
                        } else {
                            ai->command = old;
                            PartnerFaceV(4, 60, person, 10);
                        }
                    }
                    if (ai->command != 0) {
                        ai->previous_command = ai->command;
                    }
                    if (command != -1) {
                        dspOrderAI = command;
                        dspOrderTm = 0x78;
                    }
                    if (dspPartnerMsgTm2 > 0x258 && ai->command == 0 && dspOrderAI > 0) {
                        dspPartnerMsgTm2 = 0;
                        ai->command = dspOrderAI;
                        if (ai->command == 1 && zoid->target_pending == 0) {
                            ai->command = 0;
                        }
                    }
                }
            }
        }
        if (control != 0) {
            mount = zoid->weapon_mount;
            old_scope = camera->death_or_legacy_scope;
            mode = *(s32 *)(control + 0x140 + mount * 4);
            camera->death_or_legacy_scope = zoid->animation_frame == 2;
            scope = zdWeaponScope(zoid, mount);
            if (scope == 0) {
                scope = zoid->field_1BEC;
            }
            if (scope == 0) {
                camera->death_or_legacy_scope = 0;
            }
            if (zoid->field_1364 != 0) {
                camera->death_or_legacy_scope = 0;
            }
            if (mount != zoid->selected_weapon_mount) {
                camera->death_or_legacy_scope = 0;
            } else if (zoid->weapon_mounts[mount].state <= 1) {
                camera->death_or_legacy_scope = 0;
            }
            camera->scope = scope;
            if (camera->death_or_legacy_scope != 0 && old_scope == 0) {
                camera->fov = 45.0f;
            }
        }
        y = pad->stick_y * scale;
        x = pad->stick_x * scale;
        length = camSqrt(x * x + y * y);
        if (length < 0.16) {
            zdSuperAtackAng(zoid, camera);
            if (((AiState2 *)zoid->ai)->field_40 != 0) {
                return;
            }
            zoid->field_1C54 = lit_377[0];
            zoid->field_1C74 = lit_377[0];
            zoid->field_1C78 = lit_377[0];
            return;
        }
        zoid->field_1C54 = length;
        angle = atan2f(-x, y);
        previous = zoid->stick_angle;
        angLimit(&angle);
        yaw = camera->yaw;
        zoid->step_heading = angle + yaw;
        zoid->stick_angle = angle;
        zoid->field_1C74 = x;
        zoid->field_1C78 = y;
        angLimit(&zoid->step_heading);
        delta = angle - previous;
        angLimit(&delta);
        if (lit_377[0] == length) {
            zoid->stick_frames = lit_377[0];
        } else {
            zoid->stick_frames += lit_491[0];
        }
        if (lit_377[0] == length) {
            zoid->stick_steady_frames = lit_377[0];
        } else if (absf(delta) > DEG2RAD_D(10.0)) {
            zoid->stick_steady_frames = lit_377[0];
        } else {
            zoid->stick_steady_frames += lit_491[0];
        }
        zdSuperAtackAng(zoid, camera);
    }
}
#pragma dont_inline on

void camOnScope(CameraState2 *camera)
{
    ZoidState *zoid;
    HSD_JObj *joint;
    f32 (*matrix)[4];
    f32 eye[3];
    f32 interest[3];
    s32 i;

    zoid = camera->zoid;
    if (zoid == 0)
        return;
    if (zoid->joint == 0)
        return;
    joint = (HSD_JObj *)camera->scope;
    if (joint == 0)
        return;
    matrix = joint->matrix;
    for (i = 0; i < 3; i++) {
        eye[i] = matrix[i][3];
        interest[i] = matrix[i][3] + 10.0F * matrix[i][0];
    }
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) {
        HSD_JObj *barrel;
        zdWeaponScope(zoid, zoid->weapon_mount, &barrel);
        if (barrel) {
            const auto &muzzle = barrel->matrix;
            f32 axis_length_sq = 0.0f, along_axis = 0.0f;
            for (i = 0; i < 3; i++) {
                axis_length_sq += muzzle[i][0] * muzzle[i][0];
                along_axis += (eye[i] - muzzle[i][3]) * muzzle[i][0];
            }
            // Put the sight on the firing axis at the original eye depth.
            if (axis_length_sq > 0.0001f) {
                along_axis /= axis_length_sq;
                for (i = 0; i < 3; i++) {
                    eye[i] = muzzle[i][3] + along_axis * muzzle[i][0];
                    interest[i] = eye[i] + 10.0f * muzzle[i][0];
                }
            }
        }
    }
#endif
    for (i = 0; i < 3; i++) {
        camera->interest[i] = interest[i];
        camera->eye[i] = eye[i];
    }
    HSD_CObjSetFov(camera->cobj, camera->fov);
    HSD_CObjSetInterest(camera->cobj, (Vec3 *)camera->interest);
    HSD_CObjSetEyePosition(camera->cobj, (Vec3 *)camera->eye);
    sCameraCalc(camera);
}

typedef struct StartEntry {
    s32 index;
    s32 field_04;
    s32 radius;
    s32 height;
} StartEntry;

extern s32 gameStartTm;

#pragma dont_inline off
static inline GroundMask startMaskA(void)
{
    return (GroundMask){{3, 0, 0, 0}};
}

static inline GroundMask startMaskB(void)
{
    return (GroundMask){{0, 255, 0, 0}};
}

static inline f32 startPt(f32 *eye, f32 *interest)
{
    GroundMask maskB;
    maskB = startMaskB();
    return sColPt((Vec3 *)eye, (Vec3 *)interest, &maskB);
}

void camOnStart(CameraState2 *camera)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { camOnStart_vs3(camera); return; }
#endif
    s32 idx;
    s32 i;
    s32 moved;
    StartEntry *entry;
    HSD_JObj *joint;
    StartEntry *table;
    s32 index;
    s32 radius;
    s32 height;
    f32 (*m)[4];
    f32 angle;
    void *data;
    f32 floor_y;
    GroundMask maskA;
    f32 sine_angle;
    f32 cosine_angle;
    ZoidState *zoid;

    idx = 0;
    if (camera != 0 && camera->cobj != 0 && (zoid = camera->zoid, zoid != 0) && zoid->joint != 0
        && (table = (StartEntry *)zoid->field_2090, data = zoid->anim_data, table != 0)) {
        if (zoid->action != 50) {
            zoid->requested_action = 50;
            zoid->action = 50;
        }
        entry = &table[idx];
        index = entry->index;
        radius = entry->radius;
        height = entry->height - 30;
        joint = zoid->weapon_slots[index].joint;
        if (joint == (void *)0)
            joint = zoid->joint;
#ifdef ZOIDS_PORT64
        m = joint->matrix; /* the world matrix (offset 0x44 only in the 32-bit layout) */
#else
        m = (f32 (*)[4])((u8 *)joint + 0x44);
#endif
        angle = 3.1415926 + zoid->heading;
        angle += 2.0 * (3.1415926 * (f32)(360.0 * gameStartTm / 300.0)) / 360.0;
        angLimit(&angle);
        for (i = 0; i < 3; i++) {
            camera->eye[i] = m[i][3];
            camera->interest[i] = m[i][3];
        }
        sine_angle = angle;
        camera->eye[0] += radius * sinf(sine_angle);
        cosine_angle = angle;
        camera->eye[2] += radius * cosf(cosine_angle);
        camera->eye[1] += height;
        maskA = startMaskA();
        floor_y = 5.0f + sColPosAndY((Vec3 *)camera->eye, 0, &maskA);
        if (camera->eye[1] < floor_y)
            camera->eye[1] = floor_y;
        moved = 0;
        i = 0;
        while (10000.0f != startPt(camera->eye, camera->interest)) {
            camera->eye[1] += lit_491[0];
            i++;
            moved = 1;
            if (i > 10)
                break;
        }
        if (moved != 0)
            camera->eye[1] += 0.2;
        if (60.0f != HSD_CObjGetFov(camera->cobj))
            HSD_CObjSetFov(camera->cobj, 60.0f);
        HSD_CObjSetInterest(camera->cobj, (Vec3 *)camera->interest);
        HSD_CObjSetEyePosition(camera->cobj, (Vec3 *)camera->eye);
        sCameraCalc(camera);
    }
}
#pragma dont_inline on
void camOnWin(CameraState2 *camera)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { camOnWin_vs3(camera); return; }
#endif
    s32 idx;
    s32 i;
    StartEntry *entry;
    HSD_JObj *joint;
    StartEntry *table;
    s32 index;
    s32 radius;
    s32 height;
    f32 (*m)[4];
    f32 angle;
    void *data;
    f32 sine_angle;
    f32 cosine_angle;
    ZoidState *zoid;

    idx = 0;
    if (camera != 0 && camera->cobj != 0 && (zoid = camera->zoid, zoid != 0) && zoid->joint != 0
        && camera->field_2F9 != 0
        && (table = (StartEntry *)zoid->field_2090, table != 0)) {
        data = zoid->anim_data;
        entry = &table[idx];
        index = entry->index;
        radius = entry->radius;
        height = entry->height - 30;
        joint = zoid->weapon_slots[index].joint;
        if (joint == (void *)0)
            joint = zoid->joint;
#ifdef ZOIDS_PORT64
        m = joint->matrix; /* the world matrix (offset 0x44 only in the 32-bit layout) */
#else
        m = (f32 (*)[4])((u8 *)joint + 0x44);
#endif
        angle = (f32)(f64)zoid->heading;
        angle = angle + 2.0 * (3.1415926 * (f32)(360.0 * vsyncN / 300.0)) / 360.0;
        angLimit(&angle);
        for (i = 0; i < 3; i++) {
            camera->eye[i] = m[i][3];
            camera->interest[i] = m[i][3];
        }
        sine_angle = angle;
        camera->eye[0] += radius * sinf(sine_angle);
        cosine_angle = angle;
        camera->eye[2] += radius * cosf(cosine_angle);
        camera->eye[1] += height;
        if (60.0f != HSD_CObjGetFov(camera->cobj))
            HSD_CObjSetFov(camera->cobj, 60.0f);
        HSD_CObjSetInterest(camera->cobj, (Vec3 *)camera->interest);
        HSD_CObjSetEyePosition(camera->cobj, (Vec3 *)camera->eye);
        sCameraCalc(camera);
    }
}

}
