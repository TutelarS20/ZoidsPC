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
#include "../../port/game/net_zoids_visual.h"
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
#pragma force_active on
u64 sCamera[4 * sizeof(CameraState2) / sizeof(u64)]; /* 4 cameras; was 712 = 4 * 0x590 / 8 */
IntSeE IntSe[32];
char vcSeekStr[200];
char vcSeekNow[200];
u8 vcSeekIfo[60];
RrrBuf rrrbuf;
#ifdef ZOIDS_PORT64
/* port64: typed versions of the descriptor blobs below (0x80129578 / 0x8012958C are the
   two WObj descriptors); same values: 640x480 viewport and scissor, near 1.1, far 14000,
   fov 60, aspect 1.33 */
static P64WObjDesc camNormal_pos_wobjdesc = { 0, { 20.0f, 20.0f, 20.0f }, 0 };
static P64WObjDesc camNormal_interest_wobjdesc = { 0, { 0.0f, 0.0f, 0.0f }, 0 };
P64CameraDescPerspective cameraNormal = { 0, 0x0000, 0x0001, { 0, 640, 0, 480 }, { 0, 640, 0, 480 },
                                          &camNormal_pos_wobjdesc, &camNormal_interest_wobjdesc,
                                          0.0f, 0, 1.1f, 14000.0f, 60.0f, 1.33f };
#else
static u32 camNormal_pos_wobjdesc[5] = {
    0x00000000, 0x41A00000, 0x41A00000, 0x41A00000, 0x00000000,
};
static u32 camNormal_interest_wobjdesc[5] = {
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
};
u32 cameraNormal[14] = {
    0x00000000, 0x00000001, 0x00000280, 0x000001E0, 0x00000280, 0x000001E0, 0x80129578, 0x8012958C,
    0x00000000, 0x00000000, 0x3F8CCCCD, 0x465AC000, 0x42700000, 0x3FAA3D71,
};
#endif
s32 sctblMin1a[4] = {
    50, 590, 30, 400, 
};
s32 sctblMin2a[4] = {
    50, 590, 25, 190, 
};
s32 sctblMin2b[4] = {
    50, 590, 265, 440, 
};
s32 sctblMin3a[4] = {
    5, 315, 50, 400, 
};
s32 sctblMin3b[4] = {
    325, 635, 50, 400, 
};
s32 sctblMax1a[4] = {
    130, 400, 100, 360, 
};
s32 sctblMax2a[4] = {
    130, 400, 50, 170, 
};
s32 sctblMax2b[4] = {
    130, 400, 290, 420, 
};
s32 sctblMax3a[4] = {
    25, 305, 100, 360, 
};
s32 sctblMax3b[4] = {
    335, 625, 100, 360, 
};
#ifdef ZOIDS_PORT64
/* port64: debug-menu entries {label, kind, value, 0}; 0x802F14D0 = sLightMis, 0x802F1508 = sLightEfct */
extern s32 sLightMis;
extern u32 sLightEfct;
typedef struct P64DebugMenuItem { const char *label; s32 kind; void *value; s32 pad; } P64DebugMenuItem;
static P64DebugMenuItem mnStage_1727[4] = {
    { "\x92" "e\x83\x89\x83" "C\x83g", 4, &sLightMis, 0 },
    { "\x83G\x83t\x83" "F\x83N\x83g(\x82\xdc\x82\xbe)", 4, &sLightEfct, 0 },
    { "esc", 1, (void *)(sptr)-1, 0 },
    { 0, 0, 0, 0 },
};
#else
static u32 mnStage_1727[16] = {
    0x8011CF24, 0x00000004, 0x802F14D0, 0x00000000, 0x8011CF30, 0x00000004, 0x802F1508, 0x00000000,
    0x802F3500, 0x00000001, 0xFFFFFFFF, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
};
#endif
u32 radarLen[269] = {
    0x00000BB8, 0x000007D0, 0x000007D0, 0x00000BB8, 0x00000BB8, 0x000007D0, 0x000008FC, 0x000008FC, 
    0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 
    0x00000834, 0x00000DAC, 0x00000BB8, 0x000003E8, 0x000009C4, 0x000009C4, 0x00000708, 0x00000DAC, 
    0x000004B0, 0x000006A4, 0x000009C4, 0x000009C4, 0x000008FC, 0x000009C4, 0x00000BB8, 0x00001F40, 
    0x00000320, 0x00000320, 0x00000BB8, 0x00000320, 0x000009C4, 0x00000BB8, 0x00000320, 0x000009C4, 
    0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 
    0x00000BB8, 0x00000BB8, 0x000006A4, 0x00000DAC, 0x000004B0, 0x00000BB8, 0x00000BB8, 0x00000BB8, 
    0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 
    0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 
    0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 
    0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 
    0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 
    0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 
    0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 
    0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 
    0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 
    0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 
    0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 
    0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 
    0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 
    0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 
    0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 
    0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 
    0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 
    0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 
    0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 
    0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 
    0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 
    0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 
    0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 
    0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 
    0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 
    0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 
    0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 0x00000BB8, 
};
static const u64 lit_462[4] = {
    0x00000140000000F0ULL, 0x0000014000F001E0ULL, 0x01400280000000F0ULL, 0x0140028000F001E0ULL, 
};
static const u64 lit_463[4] = {
    0x00000140000000F0ULL, 0x0000014000F001E0ULL, 0x01400280000000F0ULL, 0x0140028000F001E0ULL, 
};
#ifdef ZOIDS_PORT64
__declspec(section ".sdata2") extern const f32 lit_377[1] = { 0.0f };
#else
namespace { __declspec(section ".sdata2") extern const f32 lit_377[1] = { 0.0f }; }
#endif
#pragma force_active off
#ifndef ZOIDS_PORT64
namespace { extern const f32 lit_377[1]; }
#endif
extern PadState2 sPad[];
extern uptr sCamNormal;
extern void *HSD_CObjLoadDesc(void *desc);

void sCameraInit(void)
{
    s32 i;

    sCamNormal = (uptr)HSD_CObjLoadDesc(&cameraNormal);
    for (i = 0; i < 4; i++) {
        ZeroMemory(&sCam[i], sizeof(CameraState2));
        sCam[i].pad = &sPad[i];
        sCam[i].field_1B4 = 3;
        sCam[i].focus_heading[0] = lit_377[0];
        sCam[i].focus_heading[2] = 0.2617994f;
        sCam[i].focus_elevation = lit_377[0];
        sCam[i].focus_distance = lit_377[0];
    }
}
#pragma push
#pragma dont_inline off
#ifndef ZOIDS_PORT64
namespace { extern const f32 lit_377[1]; }
#endif
extern void HSD_ShadowRemove(struct HSD_Shadow *shadow);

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

void sCameraReset(CameraState2 *camera)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { sCameraReset_vs3(camera); return; }
#endif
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
        for (i = 0; (i << 20) != 0; i++) {
            *(s32 *)((u8 *)camera + CS_0164 + 4 * i) = 120;
        }
    }
}
#pragma pop
#ifndef ZOIDS_PORT64
namespace { extern const f32 lit_377[1]; extern const f64 lit_489[1]; extern const f64 lit_490[1]; extern const f32 lit_491[1]; }
#endif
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


void sCameraCalcET(CameraState2 *camera)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) {
        sCameraCalcET_vs3(camera);
        return;
    }
#endif
    ZoidState *zoid;
    HSD_JObj *joint;
    void *anim;
    s32 *mount;
    u8 *control;
    s32 axis;
    f32 planar;
    f32 length;
    f32 z;
    f32 x;

    if (camera != (void *)0 && camera->cobj != (void *)0 && (zoid = camera->zoid) != (void *)0
        && (control = (u8 *)zoid->field_2090, anim = zoid->anim_data, mount = (s32 *)(control + camera->mount_index * 16),
            (joint = zoid->weapon_slots[*mount].joint) != (void *)0)) {
        for (axis = 0; axis < 3; axis++)
            (&camera->direction.x)[axis] = (&camera->focus.x)[axis] - joint->matrix[axis][3];
        z = camera->direction.z;
        x = camera->direction.x;
        planar = calcSqrt(z * z + x * x);
        length = sLenPoint3dR(&camera->direction);
        if (lit_377[0] != length) {
            camera->focus_elevation = acosf(planar / length);
            camera->focus_heading[0] = atan2f(x, z);
        }
    }
}
#pragma dont_inline on
void sCameraRela(CameraState2 *camera, Vec3 *position, Vec3 *relative)
{
    f32 dx;
    f32 dz;
    f32 cosine;
    f32 sine;
    f32 cosine_angle;
    f32 sine_angle;
    ZoidState *zoid;

    cosine_angle = camera->yaw;
    cosine = cosf(cosine_angle);
    sine_angle = camera->yaw;
    sine = sinf(sine_angle);
    zoid = camera->zoid;
    if (zoid != (void *)0 && zoid->joint != (void *)0) {
        dz = position->z - camera->eye[2];
        dx = position->x - camera->eye[0];
        relative->x = -dx * cosine + dz * sine;
        relative->z = dx * sine + dz * cosine;
    }
}
#pragma force_active on
static const u32 lit_446[2] = {
    0x00000140, 0x000001E0, 
};
static const u32 lit_447[2] = {
    0x01400280, 0x000001E0, 
};
static const u32 lit_448[2] = {
    0x00000140, 0x000001E0, 
};
static const u32 lit_449[2] = {
    0x01400280, 0x000001E0, 
};
static const f32 lit_453[1] = { 0.665f };
static const u64 lit_454[1] = {
    0x00000280000000F0ULL, 
};
static const u64 lit_455[1] = {
    0x0000028000F001E0ULL, 
};
static const u64 lit_456[1] = {
    0x00000280000000F0ULL, 
};
static const u64 lit_457[1] = {
    0x0000028000F001E0ULL, 
};
static const f32 lit_461[1] = { 2.66f };
#ifdef ZOIDS_PORT64
__declspec(section ".sdata2") extern const f64 lit_489[1] = { 0.5 };
__declspec(section ".sdata2") extern const f64 lit_490[1] = { 3.0 };
__declspec(section ".sdata2") extern const f32 lit_491[1] = { 1.0f };
#else
namespace { __declspec(section ".sdata2") extern const f64 lit_489[1] = { 0.5 }; }
namespace { __declspec(section ".sdata2") extern const f64 lit_490[1] = { 3.0 }; }
namespace { __declspec(section ".sdata2") extern const f32 lit_491[1] = { 1.0f }; }
#endif
#pragma force_active off
void camPara(CameraState2 *camera)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) {
        camPara_vs3(camera);
        return;
    }
#endif
    ZoidState *zoid;
    CameraMountInfo *mount;
    CameraMountInfo *mounts;
    HSD_JObj *joint;
    void *anim;
    s32 i;

    if (camera == (void *)0)
        return;
    zoid = camera->zoid;
    if (zoid == (void *)0)
        return;
    mounts = (CameraMountInfo *)zoid->field_2090;
    anim = zoid->anim_data;
    mount = mounts + camera->mount_index;
    joint = zoid->weapon_slots[mount->joint_slot].joint;
    if (joint == (void *)0)
        return;
    for (i = 0; i < 3; i++)
        (&camera->relative_origin.x)[i] = (&camera->mount_positions[camera->mount_index].x)[i];
}
void camInEnemy(CameraState2 *camera, ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { camInEnemy_vs3(camera, zoid); return; }
#endif
    ZoidState *target;
    s32 i;
    Vec3 pa;
    Vec3 pb;
    Vec3 pc;
    void *anim;
    void *control;
    Vec3 pd;
    f32 len;
    f32 ang;

    if (zoid == (void *)0)
        return;
    anim = zoid->anim_data;
    control = zoid->field_2090;
    if (zoid->target_pending == 0)
        return;
    target = &Zoid[zoid->target_slot];
    if (target == 0)
        return;
    if (target->joint == 0)
        return;
    if (zoid->camera_joint == 0 || target->camera_joint == 0)
        OSReport("jobjLook=NULL\n");
    for (i = 0; i < 20; i++)
        camera->mount_hidden[i] = 0;
}
#undef lit_725
#define lit_725 "jobjLook=NULL\n"
#pragma force_active on
#ifdef ZOIDS_PORT64
/* port64: camInMine writes into this through str00; GameCube .rodata is writable */
static char lit_727[21] = "01234567890123456789";
#else
static const char lit_727[21] = "01234567890123456789";
#endif
static const u64 lit_1453[2] = {
    0x0000000A00000276ULL, 0x0000000A000001B8ULL, 
};
static const u64 lit_1454[2] = {
    0x0000000A00000276ULL, 0x0000000A000000E6ULL, 
};
static const u64 lit_1455[2] = {
    0x0000000A00000276ULL, 0x000000FA000001D6ULL, 
};
static const u64 lit_1456[2] = {
    0x0000008200000190ULL, 0x0000006400000168ULL, 
};
static const u64 lit_1457[2] = {
    0x0000008200000190ULL, 0x0000003C000000B4ULL, 
};
static const u64 lit_1458[2] = {
    0x0000008200000190ULL, 0x0000012C000001A4ULL, 
};
s32 sctblLen = 20;
#pragma force_active off
#ifdef ZOIDS_PORT64
char *str00 = (char *)lit_727;
#else
static char *str00 = (char *)lit_727;
#endif

#pragma dont_inline off
static inline f32 cameraSin(f32 angle)
{
    return sinf(angle);
}

static inline f32 cameraCos(f32 angle)
{
    return cosf(angle);
}

void camInMine(CamMine *camera, ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { camInMine_vs3(camera, zoid); return; }
#endif
    s32 k;
    s32 i;
    HSD_JObj *joint;
    CamMount *mount;
    ZoidState *target;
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
    mounts = (CamMount *)zoid->field_2090;
    control = mounts;
    anim = zoid->anim_data;
    for (i = 0; i < 20; i++) {
        mount = &control[i];
        joint = zoid->weapon_slots[mount->slot].joint;
        if (joint == (void *)0) {
            camera->mount_blocked[i] = 1;
            continue;
        }
        if (zoid->target_pending != 0)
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
        if (zoid->target_pending != 0) {
            target = &Zoid[slot = zoid->target_slot];
            range = zoid->distances[slot];
            if (range != lit_377[0] && mount->distance != 0 && target->camera_joint != 0 && zoid->camera_joint != 0) {
                offset = (f32)mount->distance * ((target->camera_joint->matrix[1][3] - zoid->camera_joint->matrix[1][3]) / range);
                if (offset < -15.0f)
                    offset = -15.0f;
                camera->mount_positions[i][1] -= offset;
                {
                    GroundMask copy;
                    GroundMask mask = {{0, 255, 0, 0}};

                    copy = mask;
                    y = lit_491[0] + sColPosAndY((Vec3 *)camera->mount_positions[i], 0, &copy);
                    if (y > camera->mount_positions[i][1])
                        camera->mount_positions[i][1] = y;
                }
            }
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
#pragma dont_inline on
#undef lit_797
#define lit_797 "F\x1c@"





void sCameraSetShadow(CameraState2 *camera)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { sCameraSetShadow_vs3(camera); return; }
#endif
    HSD_LObj *light;
    HSD_LObj *next;

    if (camera != (void *)0 && camera->cobj != (void *)0) {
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
void sCameraSetShadowAll(void)
{
    s32 i;
    for (i = 0; i < 4; i++)
        sCameraSetShadow(&sCam[i]);
}
void sCameraMatrix(CameraState2 *camera)
{
    f32 (*inverse)[4];

    GXGetProjectionv(camera->projection);
    GXGetViewportv(camera->viewport);
    HSD_CObjGetViewingMtx(((CameraState2 *)camTmp)->cobj, camera->view);
    inverse = HSD_CObjGetInvViewingMtxPtr(((CameraState2 *)camTmp)->cobj);
    PSMTXCopy(inverse, camera->inverse_view);
}


s32 sCameraPt2d(CameraState2 *camera, Vec3 *position, s32 *screen_point)
{
    f32 depth;
    ScreenPoint screen;
    GXProject(position->x, position->y, position->z,
              camera->view, camera->projection, camera->viewport,
              &screen.x, &screen.y, &depth);
    screen_point[0] = screen.x;
    screen_point[1] = screen.y;
    if (depth < 1.0)
        return 1;
    return 0;
}
s32 sCameraJobjPt2d(CameraState2 *camera, HSD_JObj *joint, s32 *screen_point)
{
    f32 depth;
    ScreenPoint screen;
    if (joint == 0)
        return 0;
    GXProject(joint->matrix[0][3], joint->matrix[1][3], joint->matrix[2][3],
              camera->view, camera->projection, camera->viewport,
              &screen.x, &screen.y, &depth);
    screen_point[0] = screen.x;
    screen_point[1] = screen.y;
    if (depth < 1.0)
        return 1;
    return 0;
}

#ifdef ZOIDS_PORT64
extern f32 HSD_CObjGetNear(void *cobj);
extern f32 HSD_CObjGetFar(void *cobj);
extern void C_MTXPerspective(f32 matrix[4][4], f32 fov, f32 aspect, f32 near, f32 far);

// The host draws only one channel. Each pilot still needs a current
// projection for the native sight search before the next draw.
void zb_update_camera_projections(void)
{
    for (int i = 0; i < sCamNN; ++i) {
        auto &camera = sCam[i];
        auto *cobj = camera.cobj;
        if (!cobj) continue;
        f32 p[4][4];
        C_MTXPerspective(p, HSD_CObjGetFov(cobj), 4.0f / 3.0f,
                         HSD_CObjGetNear(cobj), HSD_CObjGetFar(cobj));
        HSD_CObjGetViewingMtx(cobj, camera.view);
        const f32 projection[] = { 0.f, p[0][0], p[0][2], p[1][1], p[1][2], p[2][2], p[2][3] };
        const f32 viewport[] = { 0.f, 0.f, 640.f, 480.f, 0.f, 1.f };
        __builtin_memcpy(camera.projection, projection, sizeof projection);
        __builtin_memcpy(camera.viewport, viewport, sizeof viewport);
    }
}

int zb_camera_lock_match(const void *camera, const float aim[3], const float target[3])
{
    auto *cam = (CameraState2 *)camera;
    if (!cam->cobj) return 0;
    auto &view = cam->view;
    auto &projection = cam->projection;
    auto &viewport = cam->viewport;
    f32 ax, ay, az, bx, by, bz;
    GXProject(aim[0], aim[1], aim[2], view, projection, viewport, &ax, &ay, &az);
    GXProject(target[0], target[1], target[2], view, projection, viewport, &bx, &by, &bz);
    return az >= 0.f && az < 1.f && bz >= 0.f && bz < 1.f &&
           ax >= bx - 10.f && ax <= bx + 10.f && ay >= by - 10.f && ay <= by + 10.f;
}
#endif

void sCameraShadowAll(void)
{
    s32 i;

    if (nowShadow == 0) {
        for (i = 0; i < 4; i++) {
            camTmp = &sCam[i];
            if (sCam[i].cobj != (void *)0 && sCam[i].lights != (void *)0 && sCam[i].shadow != (void *)0)
                shadowRendering(sCam[i].shadow, sCam[i].target_index);
        }
    }
}
void sCameraPurge(void)
{
    s32 i;
    CameraState2 *camera;
    for (i = 0; i < 4; i++) {
        camera = &sCam[i];
        sCameraReset(camera);
    }
}

void IntSePrologue(void)
{
    s32 i;

    for (i = 0; i < 32; i++) {
        IntSe[i].se = 0;
    }
    vcSeekStr[0] = 0;
    vcSeekNow[0] = 0;
    vcSeekMode = 0;
    ZeroMemory(vcSeekIfo, 60);
}

s32 camVoiceSeekCB(void *arg)
{
    s32 a;
    s32 x;
    s32 b;
    if (vcSeekMode == 1)
        vcSeekMode = 2;
    x = (s32)(sptr)arg;
    return 0;
}

s32 camVoiceSeekFile(char *name)
{
    s32 entry;

    sReadPre();
    HSD_AudioStreamVolume(0);
    HSD_AudioStreamStop(0);
    vcSeekNow[0] = 0;
    entry = DVDConvertPathToEntrynum(name);
    if (entry == -1)
        return 0;
    if (DVDFastOpen(entry, vcSeekIfo) == 0)
        return 0;
    vcSeekMode = 1;
    if (DVDReadAsyncPrio(vcSeekIfo, &rrrbuf, 0x100, 0, (void *)camVoiceSeekCB, 0) == 0) {
        DVDClose(vcSeekIfo);
        vcSeekMode = 0;
        return 0;
    }
    strcpy(vcSeekNow, name);
    return 1;
}

void camVoiceClose(void)
{
    sReadPre();
    HSD_AudioStreamVolume(0);
    HSD_AudioStreamStop(0);
    vcSeekStr[0] = 0;
    if (vcSeekMode != 0) {
        DVDClose(vcSeekIfo);
        vcSeekMode = 0;
    }
}

void camVoiceSeekInt(void)
{
    switch (vcSeekMode) {
    case 0:
        if (vcSeekStr[0] != 0)
            camVoiceSeekFile(vcSeekStr);
        break;
    case 1:
        break;
    case 2:
        DVDClose(vcSeekIfo);
        if (StrCmp(vcSeekStr, vcSeekNow) != 0) {
            sReadPre();
            TEA_VoiceFilePlay(vcSeekNow, TEA_VOICEVOL, 0);
            vcSeekStr[0] = 0;
        }
        vcSeekNow[0] = 0;
        vcSeekMode = 3;
        vcSeekMode2 = 15;
        break;
    case 3:
        if (vcSeekMode2 != 0)
            vcSeekMode2--;
        else
            vcSeekMode = 0;
        break;
    default:
        vcSeekMode = 0;
        break;
    }
}
s32 camVoiceSeek(const char *name)
{
    strcpy(vcSeekStr, name);
    return 0;
}
void camVoiceOn(s32 a, s32 b)
{
    char buf[256];

#ifdef ZOIDS_PORT64
    sprintf(buf, PORT_IS_VS3 ? "voice/%03d/%03d_%02d.adp" : "voice/%02d/V%02d_%02d.adp", a, a, b);
#else
    sprintf(buf, "voice/%02d/V%02d_%02d.adp", a, a, b);
#endif
    camVoiceSeek(buf);
}
#undef lit_1542
#define lit_1542 "voice/%02d/V%02d_%02d.adp"
#pragma force_active on
static const char lit_1728[9] = "\x92" "e\x83\x89\x83" "C\x83g";
static const char lit_1729[17] = "\x83G\x83t\x83" "F\x83N\x83g(\x82\xdc\x82\xbe)";
#pragma force_active off
void camVoiceNow(s32 a, s32 b)
{
    char buf[256];

#ifdef ZOIDS_PORT64
    sprintf(buf, PORT_IS_VS3 ? "voice/%03d/%03d_%02d.adp" : "voice/%02d/V%02d_%02d.adp", a, a, b);
#else
    sprintf(buf, lit_1542, a, a, b);
#endif
    sReadPre();
    TEA_VoiceFilePlay(buf, TEA_VOICEVOL, 0);
}

void IntSeClose(void)
{
    s32 i;

    for (i = 0; i < 32; i++) {
        if (IntSe[i].se != 0 && IntSe[i].delay != -1) {
            IntSe[i].delay = -1;
            IntSe[i].timer = 0;
            IntSe[i].se = 0;
        }
    }
    camVoiceClose();
}
void IntSeClear(void)
{
    s32 i;
    s32 flag;
    u32 handle;

    flag = 0;
    camVoiceSeekInt();
    if (vsyncN & 1)
        flag = 1;
    for (i = 0; i < 32; i++) {
        if (IntSe[i].se != 0 && IntSe[i].delay != -1) {
            if (IntSe[i].delay == 0) {
                if (flag == 0) {
                    IntSe[i].delay = -1;
                    handle = TEA_SeOnF((u16)IntSe[i].se, IntSe[i].x, IntSe[i].z);
                    IntSe[i].handle = handle;
                    flag = 1;
                }
            } else {
                IntSe[i].delay--;
            }
        }
    }
    for (i = 0; i < 32; i++) {
        if (IntSe[i].se != 0 && IntSe[i].delay == -1) {
            if (IntSe[i].timer != 0)
                IntSe[i].timer--;
            if (IntSe[i].timer == 0 && (vsyncN & 3) == 0) {
                handle = HSD_AudioSFXCheck(IntSe[i].handle);
                if (handle == -1) {
                    IntSe[i].timer = 0;
                    IntSe[i].se = 0;
                }
            }
        }
    }
}
s32 IntSeSetTm(s16 se, f32 distance, f32 x, f32 z, s32 delay)
{
    s32 i;
    s32 dead;

    if (delay == -1)
        delay = 0;
    for (i = 0; i < 32; i++) {
        if (IntSe[i].se != 0 && se == IntSe[i].se && delay == IntSe[i].delay && IntSe[i].distance <= 1.3 * distance)
            return 0;
    }
    for (i = 0; i < 32; i++) {
        if (IntSe[i].se == 0) {
            IntSe[i].distance = distance;
            IntSe[i].se = se;
            IntSe[i].x = x;
            IntSe[i].z = z;
            IntSe[i].timer = 15;
            IntSe[i].delay = delay;
            IntSe[i].handle = -1;
            dead = -1;
            return dead;
        }
    }
    dead = dead;
    return 0;
}
s32 camSeTm(CameraState2 *camera, s16 sound, Vec3 *point, s32 volume)
{
    Vec3 relative;
    f32 distance;
    s16 id;

    if (sound <= 0)
        return 0;
    if (GameMode[1] != 2) {
        sCameraRela(camera, point, &relative);
        distance = relative.x * relative.x + relative.z * relative.z;
        if (distance > 90000.0F)
            return 0;
    } else {
        relative.x = lit_377[0];
        relative.z = 100.0F;
        distance = 100.0F;
    }
    id = SE_TableList[sound];
    if (id < 0)
        return 0;
    return IntSeSetTm(id, distance, relative.x, -relative.z, volume);
}
#undef lit_1623
#define lit_1623 "G\xaf\xc8"
s32 camSe(CameraState2 *camera, s16 sound, Vec3 *point)
{
    return camSeTm(camera, sound, point, -1);
}
s32 camSeTmJobj(CameraState2 *camera, s16 sound, HSD_JObj *joint, s32 time)
{
    f32 point[3];
    s32 i;
    if (joint == 0)
        return 0;
    for (i = 0; i < 3; i++)
        point[i] = joint->matrix[i][3];
    return camSeTm(camera, sound, (Vec3 *)point, time);
}
#pragma force_active on
s32 sCamMuteki;
s32 vcSeekMode2;
s32 vcSeekMode;
s32 sCamNS;
u32 sCamNN2;
s32 sCamNN;
uptr sCamNormal;
u32 sLightEfct = 0x00000001;
static const char lit_1730[4] = "esc";
#pragma force_active off
}
