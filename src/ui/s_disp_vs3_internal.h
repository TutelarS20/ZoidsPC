#ifndef ZOIDS_S_DISP_VS3_INTERNAL_H
#define ZOIDS_S_DISP_VS3_INTERNAL_H

/* Private declarations for the VS III split of s_disp.cpp. */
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
#define NULL 0
#define JOBJ_MTX_INDEP_SRT 0x02000000
#define JOBJ_USER_DEF_MTX 0x800000
#define JOBJ_MTX_DIRTY 0x40

typedef struct ZoidState {
    u8 pad_0000[0x20];
    s32 type;
    s32 person;
    u8 pad_0028[0x30];
    HSD_JObj *joint;
    u8 pad_0044[0x134];
    s32 health;
    s32 max_health;
    s16 option_type;
    u8 option_use_state;
    u8 option_use_previous;
    s16 option_energy_max;
    s16 option_energy;
    u8 pad_015C[0x10];
    CoDamage damages[6];
    u8 zp_gap_01B4[0x4];
    u8 pad_01B4[0x378];
    HSD_JObj *head_joint;
    u8 pad_04FC[0xA0];
    HSD_JObj *neck_joint;
    u8 pad_0598[0xA0];
    HSD_JObj *bust_joint;
    u8 pad_0634[0xA0];
    HSD_JObj *hip_joint;
    u8 pad_06D0[0xCC0];
    s32 super_attack_enabled;
    s32 super_attack_cooldown;
    u8 pad_129C[0x54];
    s32 field_12F0;
    u8 pad_12F4[8];
    s32 weapon_mount;
    s32 weapon_mount_count;
    s32 selected_weapon_mount;
    s32 field_1374;
    WeaponMount weapon_mounts[0x14];
    u8 pad_176C[0xF0];
    WeaponSlot weapon_slots[0x1E];
    HSD_JObj *camera_joint;
    u8 pad_19C8[0x90];
    HSD_JObj *buckle_joint;
    u8 pad_1A34[0x160];
    f32 position[3];
    u8 pad_1B74[0x4C];
    f32 heading;
    f32 high_angle;
    u8 pad_1BC8[0x64];
    u8 us_pad_1C2C[0xC];
    f32 knockback[3];
    u8 pad_1C38[0x78];
    s32 requested_action;
    u8 pad_1CB4[0x90];
    u16 ally_smoke_timer;
    u16 enemy_smoke_timer;
    s32 field_1E50;
    u8 pad_1D4C[4];
    s32 health_bar_timer;
    u8 pad_1D54[0x10];
    s32 death_started;
    u8 pad_1D68[0x10];
    s32 rumble_timer;
    u8 index;
    u8 slot;
    u8 target_pending;
    u8 target_slot;
    u8 pad_1D80[0x1A];
    u16 ground_polygon;
    u8 pad_1D9C[0x18];
    s32 option_active;
    s32 stel_state;
    u8 pad_1DB0[0x20];
    f32 field_1EF8;
    f32 search_range;
    u8 pad_1DD8[8];
    f32 distances[0x10];
    u8 pad_1E20[0x10];
    u8 attack_in_range[0x10];
    u8 pad_1E40[0x160];
} ZoidState;

typedef char ZoidStateSizeCheck[sizeof(ZoidState) == 0x2230 ? 1 : -1];

typedef struct ZoidName2 {
    u8 bytes[0x7FC];
} ZoidName2;

typedef struct CameraState2 CameraState2;

typedef struct WeaponCamera {
    s32 mode;
    s32 half;
    u8 reserved_08[P64SZ(0x580, 0x59C)]; /* CameraState2.target_marker_count */
    s32 target_marker_count;
} WeaponCamera;

typedef struct PartEntry3 {
    u8 reserved_00[0x33];
    char english_name[0xC7];
    s16 icon;
    u8 reserved_FC[0x124 - 0xFC];
} PartEntry3;

extern PartEntry3 Tea_partsdat[];
extern s32 sCamNN;
#ifdef ZOIDS_PORT64
extern "C" s32 port_menu_scene_active(void);
/* Port HUD anchoring: shift the following draws to the picture's edges on wide
   windows. Declared with C linkage like in ttl_main.cpp. */
extern "C" void port_gx_set_anchor(int anchor);
/* the battle HUD's timer and HP bar (sDisp1pA) are drawn by the port's interface
   (port/ui hud.rml) from what the game publishes every frame. */
#include "../../port/src/port_ui_game.h"
#include "../../port/src/port_game.h"
#include "../../port/src/port_debug.h"
#include "../zoid/zoid_vs3.h"
extern HSD_JObj *grdObjGetJObj(s32 index);
extern s32 sCameraJobjPt2d(CameraState2 *camera, HSD_JObj *joint, s32 *screen_point);
struct StageInfo_vs3 {
    s16 x, y, z, radius;
    u8 reserved[8];
    s8 clip, absolute;
    u8 rest[0x60 - 0x12];
    u8 terminator;
};
extern StageInfo_vs3 Stg;
extern "C" int port_dbg_int(const char *name);
/* the HUD data s1pWeapon fills; sDisp1pA points it at its struct while it publishes */
/* One full-screen view only; split screen keeps its 4:3 layout. */
static inline void s1pAnchor(int a)
{
    if (sCamNN == 1)
        port_gx_set_anchor(a);
}
#endif
extern s32 sCamNS;
extern s32 vsyncN;
extern void HSD_JObjDisp(HSD_JObj *joint, void *a, s32 b, s32 c);
extern s32 sWeaponGetNumber(ZoidState *zoid, s32 selected);
extern s32 sWeaponGetMountBullet(ZoidState *zoid, s32 index);
extern void putAscJobjLR_sp(HSD_JObj *joint, s32 a, char *text, s32 b, f32 c);

extern ZoidState Zoid[16];
extern ZoidName2 Tea_zoiddat[];
extern ModelArchive *dsp1p;
extern void HSD_JObjSetMtxDirtySub(HSD_JObj *joint);
extern void __assert(const char *file, s32 line, const char *expr);
extern HSD_JObj *GetChild(HSD_JObj *joint, s32 first, s32 second, s32 third, s32 fourth, s32 fifth);
extern s32 sCameraPt2d(CameraState2 *camera, Vec3 *position, s32 *screen_point);
extern void jobjDisp(HSD_JObj *joint);
extern void jobjCopyPos(HSD_JObj *source, HSD_JObj *target);
extern void jobjDispAll(HSD_JObj *joint);
extern void sMakeMatrix(HSD_JObj *joint);
extern void putAscJobj(HSD_JObj *joint, s32 font, char *text);
extern s32 sprintf(char *buffer, const char *format, ...);
extern ModelArchive *dspDemoPress;
extern ModelArchive *dspFilter;
extern ModelArchive *dspPos00;
extern s32 dspPartnerMsg;
extern s32 dspPartnerMsgM;
extern s32 dspPartnerMsgTm;
extern s32 dspPartnerMsgV;
extern s32 gameEndF;
extern s32 gameTime;
extern s32 jobjAnim(HSD_JObj *joint);
extern s32 onTime;
extern void PartnerFaceV(s32 message, s32 duration, s32 mode, s32 value);
extern void sDispOrderAnim(void *arg);
extern void sDispPartnerAnim(void *arg);
extern void sDispPurgePartsBP(void);
extern void sDispPurgePartsContinue(void);
extern void sDispPurgePartsGame(void);
extern void sDispPurgePartsMessage(void);
extern void sDispPurgePartsPause(void);

typedef f32 Mtx[3][4];

typedef struct GameModeS {
    s32 reserved_00;
    s32 game_type;
    s32 reserved_08;
    s32 win;
    u8 reserved_10[0x38];
} GameModeS;

extern GameModeS GameMode;
extern ModelArchive *dspRader;
extern s32 nowStage;
extern s32 radarLen[];
extern void jobjCopyPosS(HSD_JObj *source, HSD_JObj *target);
extern struct HSD_TObj *searchTObjN(HSD_JObj *joint, s32 *index);
extern void texScrollMtx(struct HSD_TObj *tobj, Mtx matrix);
extern void PSMTXTrans(Mtx matrix, f32 x, f32 y, f32 z);
extern void s1pRaderMapZoid(ZoidState *zoid, s32 kind, HSD_JObj *joint);

typedef struct RaderCamera {
    u8 pad_000[P64SZ(0x1C4, 0x1D0)];
    ZoidState *zoid;
    u8 pad_1C8[P64SZ(0x260 - 0x1C8, 0x278 - 0x1D8)];
    f32 yaw;
} RaderCamera;

extern ModelArchive *dspPoint;
extern void sCameraRela(RaderCamera *camera, Vec3 *point, Vec3 *out);
extern f64 __frsqrte(f64);

#include "gx_tev.h"

typedef struct PadState PadState;

typedef struct PauseCamera {
    u8 pad_000[P64SZ(0x1E8, 0x1F8)];
    PadState *pad;
} PauseCamera;

typedef struct MapInfoS {
    char farm[0x20];
    u8 reserved_0020[8];
    char title[0x64];
    char victory_text[0x50];
} MapInfoS;

extern ModelArchive *dspPause;
extern ModelArchive *dspBP;
extern ModelArchive *dspMessage;
extern ModelArchive *dspOrder;
extern ModelArchive *dspWarn;
extern ModelArchive *dspContinue;
extern s32 pause;
extern s32 menuRet;
extern PadState *sPad1;
extern PadState *sPad2;
extern MapInfoS mgI;
extern void sDispGameFilter(s32 index, s32 mode);
extern void HiddenParts(HSD_JObj *joint, s32 hidden);
extern void sSetAnim1(ModelArchive *archive, s32 model, HSD_JObj *joint, s32 animation);
extern void sPutFontRect(char *text, HSD_JObj *top_left, HSD_JObj *bottom_right, GXColor color, GXColor shadow, s32 alpha, s32 flags);

typedef struct ParabolaWeapon {
    s32 active;
    u8 pad_04[8];
    s32 field_0C;
    ModelArchive *archive;
    s32 field_14;
    u8 zp_gap_0018[0x4];
    u8 pad_18[0x40];
    ZoidState *owner;
} ParabolaWeapon;

extern s32 sWeaponGetBarrelParabola(ParabolaWeapon *weapon, Vec3 *position, f32 distance);

typedef struct ScopeCamera {
    u8 pad_000[P64SZ(0x1C4, 0x1D0)];
    ZoidState *zoid;
    u8 pad_1C8[P64SZ(0x2FA - 0x1C8, 0x312 - 0x1D8)];
    s8 scope_on;
    s8 scope_on_vs3;
    f32 fov;
} ScopeCamera;

extern ModelArchive *dspScope;
extern ModelArchive *dspPartner;
extern s32 dspPartnerMsgA;
extern s32 dspPartnerMsgB;
extern s32 dspPartnerMsgF;
extern void zdVoiceScG(ZoidState *zoid, s32 voice);
extern s32 anmFilter[5];
extern HSD_JObj *jobjFilter[5];
extern ModelArchive *dspSearch;
extern HSD_JObj *dspJobjEx3[4];
extern s32 dspAnmEx3[4];
extern s32 dspAnmEx3n[4];
extern s32 dspPartnerMsgTm2;
extern s32 dspOrderAI;

typedef struct DispCamera {
    s32 mode;
    s32 half;
    struct HSD_LObj *lights;
    u8 pad_00C[P64SZ(0x1B8, 0x1C0)];
    ZoidState *zoid;
    u8 pad_1C8[0x20];
    PadState *pad;
    u8 pad_1EC[0x58];
    struct HSD_CObj *cobj;
} DispCamera;
extern s32 pBak;
void sDispPause(PauseCamera *camera);
#define JOBJ_USE_QUATERNION 0x20000
static inline s32 HSD_JObjMtxIsDirty(HSD_JObj *jobj)
{
    jobj ? (void)0 : __assert("jobj.h", 605, "jobj");
    return !(jobj->flags & JOBJ_USER_DEF_MTX) && (jobj->flags & JOBJ_MTX_DIRTY);
}

static inline void HSD_JObjSetMtxDirty(HSD_JObj *jobj)
{
    if (jobj != NULL && !HSD_JObjMtxIsDirty(jobj))
        HSD_JObjSetMtxDirtySub(jobj);
}

static inline void HSD_JObjSetScaleX(HSD_JObj *jobj, f32 value)
{
    jobj ? (void)0 : __assert("jobj.h", 805, "jobj");
    jobj->scale.x = value;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT))
        HSD_JObjSetMtxDirty(jobj);
}
#undef lit_544
#define lit_544 "jobj.h"
#undef lit_545
#define lit_545 "jobj"
static inline f32 HSD_JObjGetScaleX(HSD_JObj *jobj)
{
    jobj ? (void)0 : __assert(lit_544, 899, lit_545);
    return jobj->scale.x;
}

static inline void HSD_JObjAddTranslationX(HSD_JObj *jobj, f32 x)
{
    jobj ? (void)0 : __assert(lit_544, 1109, lit_545);
    jobj->translation.x += x;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT))
        HSD_JObjSetMtxDirty(jobj);
}

static inline void HSD_JObjAddTranslationY(HSD_JObj *jobj, f32 y)
{
    jobj ? (void)0 : __assert(lit_544, 1120, lit_545);
    jobj->translation.y += y;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT))
        HSD_JObjSetMtxDirty(jobj);
}

static inline void HSD_JObjSetRotationZ(HSD_JObj *jobj, f32 z)
{
    jobj ? (void)0 : __assert(lit_544, 716, lit_545);
    !(jobj->flags & JOBJ_USE_QUATERNION) ? (void)0 : __assert(lit_544, 717, "!(jobj->flags & JOBJ_USE_QUATERNION)");
    jobj->rotation[2] = z;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT))
        HSD_JObjSetMtxDirty(jobj);
}
static inline f32 sqrtf(f32 x, volatile f32 *y)
{
    if (x > 0.0f) {
        f64 guess = __frsqrte((f64)x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        *y = (f32)(x * guess);
        return *y;
    }
    return x;
}
static inline void HSD_JObjSetScaleY(HSD_JObj *jobj, f32 value)
{
    jobj ? (void)0 : __assert(lit_544, 819, lit_545);
    jobj->scale.y = value;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT))
        HSD_JObjSetMtxDirty(jobj);
}

static inline void HSD_JObjSetTranslateX(HSD_JObj *jobj, f32 value)
{
    jobj ? (void)0 : __assert(lit_544, 952, lit_545);
    jobj->translation.x = value;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT))
        HSD_JObjSetMtxDirty(jobj);
}

static inline void HSD_JObjSetTranslateY(HSD_JObj *jobj, f32 value)
{
    jobj ? (void)0 : __assert(lit_544, 966, lit_545);
    jobj->translation.y = value;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT))
        HSD_JObjSetMtxDirty(jobj);
}
#include "ground_collision.h"

typedef struct SearchCamera {
    u8 pad_000[P64SZ(0x214, 0x228)]; /* CameraState2.eye */
    Vec3 eye;
    u8 pad_220[P64SZ(0x40, 0x278 - 0x234)]; /* CameraState2.yaw */
    f32 yaw;
} SearchCamera;

typedef struct MgState2 {
    u8 pad_0000[0x2AA4];
    s32 kind;
} MgState2;

extern MgState2 *mgP;
extern f32 calcAng(Vec3 *from, Vec3 *to);
static inline void HSD_JObjSetRotationY(HSD_JObj *jobj, f32 y)
{
    jobj ? (void)0 : __assert(lit_544, 696, lit_545);
    !(jobj->flags & JOBJ_USE_QUATERNION) ? (void)0 : __assert(lit_544, 697, "!(jobj->flags & JOBJ_USE_QUATERNION)");
    jobj->rotation[1] = y;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT))
        HSD_JObjSetMtxDirty(jobj);
}
typedef struct StraightWeapon {
    s32 active;
    u8 pad_04[8];
    s32 field_0C;
    ModelArchive *archive;
    s32 field_14;
    u8 zp_gap_0018[0x4];
    u8 pad_18[0x40];
    ZoidState *owner;
    u8 pad_3C[0x478];
    f32 range;
    u8 zp_gap_end[0x4];
} StraightWeapon;

extern s32 sWeaponGetBarrel(StraightWeapon *weapon, Vec3 *position, f32 distance);
static inline f32 fabsf(f32 *value)
{
    return (*(u32 *)value &= 0x7FFFFFFF, *value);
}
typedef struct HomeMarker {
    f32 position[3];
    s32 locked;
    u8 pad_10[4];
    ZoidState *target;
    void *source;
    HSD_JObj *joint;
    s32 field_20;
} HomeMarker;

typedef struct HomeWeapon {
    s32 active;
    u8 pad_04[8];
    s32 field_0C;
    u8 pad_10[8];
    s32 field_14;
    u8 zp_gap_0018[0x4];
    u8 pad_18[0x40];
    ZoidState *owner;
    u8 pad_3C[0x478];
    f32 range;
    u8 pad_3F0[0xC];
    s32 marker_count;
    u8 pad_400[8];
    u8 zp_gap_0408[0x4];
    HomeMarker markers[1]; /* port64: same 64-bit layout as WeaponMarker3 (0x38 each), indexed past [0] */
} HomeWeapon;
typedef struct TgtWeapon {
    u8 pad_000[0x4EC];
    s32 kind;
    u8 pad_3FC[0x470];
} TgtWeapon;

extern TgtWeapon sWeapon[];
static inline f32 HSD_JObjGetScaleY(HSD_JObj *jobj)
{
    jobj ? (void)0 : __assert(lit_544, 911, lit_545);
    return jobj->scale.y;
}
typedef struct OrderData {
    u8 pad_00[0x8C];
    s32 field_8C;
} OrderData;
#include "game_person_data.h"
typedef struct MessageCamera {
    s32 mode;
    s32 half;
    u8 pad_008[0x1C8];
    ZoidState *zoid;
} MessageCamera;
#define PAD_START(p) (*(s8 *)((u8 *)(p) + 0x4E))
typedef struct PausePad {
    u8 pad_00[0x42];
    s8 field_42;
    u8 pad_43[5];
    s8 field_48;
    u8 pad_49[5];
    s8 field_4E;
    u8 pad_4F[8];
    s8 field_57;
    s8 field_58;
    u8 pad_59[4];
    s8 pressed_a;
    s8 pressed_b;
} PausePad;

#ifdef ZOIDS_PORT64
void sDispLoadParts_vs3(s32 mode, s32 flag);
void sDispPurgePartsGame_vs3(void);
void s1pZdHP_vs3(DispCamera *camera, ZoidState *zoid, ModelArchive *display, HSD_JObj *parent);
void s1pRaderMapZoid_vs3(ZoidState *zoid, s32 kind, HSD_JObj *joint);
void s1pRaderMap_vs3(ZoidState *zoid, HSD_JObj *joint, HSD_JObj *base);
void s1pSearch_vs3(SearchCamera *camera, ZoidState *zoid, HSD_JObj *joint);
void s1pWeapon_vs3(WeaponCamera *camera, ZoidState *zoid, HSD_JObj *joint);
void s1pTarget_vs3(CameraState2 *camera, ZoidState *zoid);
void s1pWp1TgtStraight_vs3(WeaponCamera *camera, StraightWeapon *weapon, f32 distance);
void s1pWp1TgtParabola_vs3(WeaponCamera *camera, ParabolaWeapon *weapon, f32 distance);
void s1pWpTgt__vs3(WeaponCamera *disp, ZoidState *zoid, s32 mount);
void sDispArea_vs3(DispCamera *camera, HSD_JObj *joint);
void sDispScope_vs3(ScopeCamera *camera, HSD_JObj *joint);
void sDispOrderAnim_vs3(void *arg);
void sDisp1pA_vs3(DispCamera *camera);
void sDispGameFilter_vs3(s32 index, s32 mode);
void sDispMessageMe_vs3(MessageCamera *camera);
void sDispContinue_vs3(void *enable);
void sDispPause_vs3(PauseCamera *camera);
void sDispPauseProc_vs3(void);
void sDispBP_vs3(void *enable);
void sDispNext_vs3(DispCamera *enable);
void sDisp_vs3(DispCamera *camera);
extern struct PortHud *port_hud_out;
extern Mtx dspMtx;
void sDispMessage(DispCamera *camera);
#endif

#endif
