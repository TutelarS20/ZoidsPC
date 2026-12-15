#ifndef ZOIDS_S_MISSILE_INTERNAL_H
#define ZOIDS_S_MISSILE_INTERNAL_H

/* Private prologue for the Battle Legends split of s_missile.cpp.
   Include inside the missile units' C linkage block. */

#include "types.h"
#include "joint.h"
#include "aobj.h"
#include "model_archive.h"
#include "object.h"
#include "ground_collision.h"
#ifdef ZOIDS_PORT64
#include "zoid_collision.h"
#endif
#ifdef ZOIDS_PORT64
#include "../../port/src/port_game.h"
#ifdef ENABLE_DEBUG_MENU
#include "../../port/include/port_debug_menu_bridge.h"
#endif
#endif

typedef struct BulletDat {
    u8 pad_00[8];
    s32 damage;
    s16 speed;
    u8 pad_0E[4];
    s16 kind;
    u8 pad_14[2];
    s16 trace_rate;
    u8 pad_18[2];
    s16 zoid_hit;
    s16 hit_effect;
    s16 fire_effect;
    s16 se;
    u8 pad_22[6];
    s16 turn_angle;
    u8 pad_2A[0x22];
} BulletDat;
typedef f32 MisMtx[3][4];

#include "s_missile_vs3_internal.h"
typedef struct MisAi3 {
    u8 pad_00[0x84];
    s32 missile_hit;
} MisAi3;
typedef struct MisZoid3 {
    u8 pad_0000[0x58];
    HSD_JObj *joint;
    u8 pad_0044[0x134];
    s32 health;
    s32 max_health;
    s16 option_type;
    u8 option_use_state;
    u8 option_use_previous;
    s16 option_energy_max;
    s16 option_energy;
    u8 pad_015C[0x32C];
    u8 body_coobj[0xA8];
    u8 head_coobj[0xA8];
    u8 neck_coobj[0xA8];
    u8 bust_coobj[0xA8];
    u8 hip_coobj[0xA8];
    u8 tail_coobjs[8][0xA8];
    u8 l_arm1_coobj[0xA8];
    u8 l_arm2_coobj[0xA8];
    u8 r_arm1_coobj[0xA8];
    u8 r_arm2_coobj[0xA8];
    u8 l_leg1_coobj[0xA8];
    u8 l_leg2_coobj[0xA8];
    u8 r_leg1_coobj[0xA8];
    u8 r_leg2_coobj[0xA8];
    u8 pad_1128[0x208];
    s32 weapon_mount;
    u8 pad_1300[0x73C];
    HSD_JObj *camera_joint;
    u8 pad_19C8[0x1F8];
    f32 position[3];
    u8 pad_1B74[0xB8];
    u8 us_pad_1C2C[0xC];
    f32 knockback[3];
    u8 pad_1C38[0x10C];
    s16 ally_smoke_timer;
    s16 enemy_smoke_timer;
    s32 field_1E50;
    u8 pad_1D4C[4];
    s32 health_bar_timer;
    u8 pad_1D54[0x24];
    s32 rumble_timer;
    u8 index;
    u8 slot;
    u8 pad_1D7E[0x4A];
    s32 interpolation_remaining;
    s32 interpolation_duration;
    s32 kills;
    s32 field_1EF0;
    s32 field_1EF4;
    u8 pad_1DD0[8];
    s32 armor;
    u8 pad_1DDC[0x164];
    MisAi3 *ai;
    u8 pad_1F34[0x1C];
    s32 field_20C0;
    u8 pad_1F54[0x38];
} MisZoid3;
typedef struct Missile3 {
    s32 flags;
    s32 bullet;
    s32 kind;
    s32 zoid_hit;
    s32 hit_ground;
    s32 animation;
    ModelArchive *archive;
    HSD_JObj *joint;
    MisZoid3 *owner;
    s32 owner_weapon_mount;
    u8 zp_gap_0028[0x4];
    MisZoid3 *target_zoid;
    struct Missile3 *target_missile;
    s32 lock;
    u8 zp_gap_0034[0x4];
    void *field_3C;
    f32 speed;
    f32 turn_rate;
    f32 matrix[3][4];
    f32 previous[3][4];
    f32 step_length;
    f32 inverse[3][4];
    s32 update_count;
    s32 damage;
    s32 purge_timer;
    s32 hit;
    f32 max_speed;
    f32 accel;
    u8 pad_EC[4];
    s32 proc;
    s32 proc_delay;
    HSD_JObj *beam_joints[7];
    f32 beam_positions[7][3];
    u8 zp_gap_0168[0x4];
    HSD_JObj *a1_joint;
    struct HSD_LObj *light;
    s8 hit_zoids[0x10];
    s32 se;
    s32 se_playing;
    u32 se_voice;
    u8 zp_gap_end[0x4];
} Missile3;

typedef struct WeaponInverse3 {
    HSD_JObj *joint;
    f32 inverse[3][4];
    u8 pad_34[4];
    u8 zp_gap_end[0x4];
} WeaponInverse3;
typedef struct WeaponState3 {
    s32 active;
    u8 pad_04[0x5C];
    MisZoid3 *owner;
    u8 pad_3C[0x170];
    WeaponInverse3 inverses[0xC];
    u8 pad_3E4[0x20];
    s16 drain;
    u8 pad_406[0x466];
} WeaponState3;

extern WeaponState3 sWeapon[100];
extern ModelArchive *missileFile[130];
extern Missile3 missileStart[200];
extern void *missBinB2;
extern s32 misALL;
extern s32 nowMJ;
extern s32 sLightMis;
extern s32 misMAX;
extern s32 nowMX;
extern BulletDat Tea_bulletdat[];
extern s32 SE_TableList[];
extern ModelArchive *sEfctLight;
extern void ZeroMemory(void *ptr, u32 size);
extern HSD_JObj *CopyJoint2(void *archive, s32 model);
extern HSD_JObj *searchJobjJoint(void *archive, HSD_JObj *joint, char *name);
extern void PSMTXRotRad(MisMtx m, char axis, f32 rad);
extern void PSMTXConcat(MisMtx a, MisMtx b, MisMtx ab);
extern void sGlobal2Local(HSD_JObj *joint);
extern void sMakeMatrix(HSD_JObj *joint);
extern struct HSD_LObj *LoadArc2Light(void *archive, s32 index);
extern void HSD_JObjSetMtxDirtySub(HSD_JObj *joint);
extern void __assert(const char *file, s32 line, const char *expr);
extern f32 HSD_Randf(void);
extern void sMissileSetAnim(Missile3 *missile, s32 animation);
extern void sEffectSet(s32 type, s32 mode, f32 *position, HSD_JObj *source, void *zoid);
extern void PSMTXMultVec(MisMtx m, Vec3 *src, Vec3 *dst);
extern s32 HSD_Randi(s32 maximum);
extern void HSD_JObjRemoveAnimAll(HSD_JObj *joint);
extern void HSD_JObjAddAnimAll(HSD_JObj *joint, struct HSD_AnimJoint *anim, struct HSD_MatAnimJoint *mat, struct HSD_ShapeAnimJoint *shape);
extern void HSD_JObjReqAnimAll(HSD_JObj *joint, f32 frame);
extern void setAnimRate(HSD_JObj *joint, f32 rate);
extern void jobjUnrefAll(HSD_JObj *joint);
extern void HSD_LObjAddCurrent(struct HSD_LObj *lobj);
extern HSD_AObj *getAnimAobj(HSD_JObj *joint);
extern void HSD_JObjAnimAll(HSD_JObj *joint);
extern u32 HSD_AObjGetFlags(HSD_AObj *aobj);
extern void setAnimFrame(HSD_JObj *joint, f32 frame);
extern s32 usbForce;
extern void *sReadFileU(char *name, s32 mode);
extern ModelArchive *sMissileLoad(s32 index, BulletDat *dat);
extern void *binB2(void *pack, s32 index, s32 *size);
extern ModelArchive *LoadArc2B(void *data, s32 size, BulletDat *name);
extern void HSD_JObjDispAll(HSD_JObj *joint, void *cobj, u32 flags, u32 rendermode);

#pragma dont_inline off
static inline s32 HSD_JObjMtxIsDirty(HSD_JObj *jobj)
{
    jobj ? (void)0 : __assert("jobj.h", 605, "jobj");
    return !(jobj->flags & 0x800000) && (jobj->flags & 0x40);
}
#define HSD_JObjSetMtxDirty(jobj) \
    do { \
        if ((jobj) != 0 && !HSD_JObjMtxIsDirty(jobj)) \
            HSD_JObjSetMtxDirtySub(jobj); \
    } while (0)
static inline f32 HSD_JObjGetScaleX(HSD_JObj *jobj)
{
    jobj ? (void)0 : __assert("jobj.h", 899, "jobj");
    return jobj->scale.x;
}
static inline void HSD_JObjSetScaleX(HSD_JObj *jobj, f32 value)
{
    jobj ? (void)0 : __assert("jobj.h", 805, "jobj");
    jobj->scale.x = value;
    if (!(jobj->flags & 0x02000000))
        HSD_JObjSetMtxDirty(jobj);
}
static inline void HSD_JObjSetTranslateX(HSD_JObj *jobj, f32 value)
{
    jobj ? (void)0 : __assert("jobj.h", 952, "jobj");
    jobj->translation.x = value;
    if (!(jobj->flags & 0x02000000))
        HSD_JObjSetMtxDirty(jobj);
}
static inline void HSD_JObjSetTranslateY(HSD_JObj *jobj, f32 value)
{
    jobj ? (void)0 : __assert("jobj.h", 966, "jobj");
    jobj->translation.y = value;
    if (!(jobj->flags & 0x02000000))
        HSD_JObjSetMtxDirty(jobj);
}
static inline void HSD_JObjSetTranslateZ(HSD_JObj *jobj, f32 value)
{
    jobj ? (void)0 : __assert("jobj.h", 980, "jobj");
    jobj->translation.z = value;
    if (!(jobj->flags & 0x02000000))
        HSD_JObjSetMtxDirty(jobj);
}
#pragma dont_inline on
extern f32 sLiner(f32 a, f32 b, f32 t);
extern void free(void *memory);
extern void sAtack(Missile3 *missile);
extern void sHitOn(Missile3 *missile);
extern void sMissilePrologueU(s32 usb);
extern void sMissilePurge(Missile3 *missile);
extern void sMove(Missile3 *missile);
extern f32 sMissileZoid1a(Missile3 *missile, MisZoid3 *zoid, void *object, s32 push);
extern void ZoidCopyAnim(MisZoid3 *zoid);
extern s32 hitCalc2(MisZoid3 *attacker, s32 damage, MisZoid3 *zoid);
extern void zdVoiceSc(MisZoid3 *zoid, s32 voice);
extern MisZoid3 Zoid[];
extern s32 chk12(u8 *object, HSD_JObj *target, f32 range);
extern f32 sColPosY(Vec3 *point, u16 *selector);
extern f32 sLenPoint3dR(Vec3 *point);
extern void HSD_LObjSetPosition(struct HSD_LObj *lobj, Vec3 *position);
extern u32 PSMTXInverse(MisMtx src, MisMtx inv);
extern void misProc(Missile3 *missile);
extern void msFlyTrace(Missile3 *missile);
extern s32 sAObjAnimeAll(HSD_JObj *joint);
extern s32 sDivLineVn(Vec3 *start, Vec3 *end, s32 axis, f32 value, Vec3 *out);
extern f32 sLenJobj(HSD_JObj *first, HSD_JObj *second);
extern f32 atan2f(f32 y, f32 x);
extern void sMissileZoid1Smoke(Missile3 *missile, MisZoid3 *zoid);
extern s32 sMissileAtk(Missile3 *missile, WeaponInverse3 *target);
extern f32 sLenPoint3d(Vec3 *first, Vec3 *second);
extern void sLinier3d(Vec3 *first, Vec3 *second, f32 distance);
extern void LoadArcAnimModel2(ModelArchive *archive, HSD_JObj *joint, s32 model, s32 animation);
extern f32 ZoidCalcAngle(MisZoid3 *zoid, Vec3 *point);
typedef struct MisCoObj {
    HSD_JObj *joint;
    u8 pad_04[P64SZ(0x34, 0x3C) - sizeof(HSD_JObj *)]; /* port64: inverse sits after the 8-byte-wider head */
    f32 inverse[3][4];
} MisCoObj;
extern f32 sColCube4LineConnect(Vec3 *first, Vec3 *second);
extern void ZoidCoObjMove(void *object, Vec3 *move, f32 ratio);
extern HSD_JObj *grdObjGetJObj(s32 index);
extern void misProc00(Missile3 *missile, Vec3 *target);
extern void misProc01(Missile3 *missile, Vec3 *target);
extern void misProc02(Missile3 *missile, Vec3 *target);
extern void misProcAT20(Missile3 *missile, Vec3 *target);
extern void misProcAT50(Missile3 *missile, Vec3 *target);

#pragma dont_inline off
static inline f32 sqrt4(f32 x, volatile f32 *y)
{
    f64 guess;
    if (x > 0.0f) {
        guess = __frsqrte(x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        *y = x * guess;
        return *y;
    }
    return x;
}
#pragma dont_inline on

#endif
