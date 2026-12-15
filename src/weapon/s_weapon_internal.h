#ifndef ZOIDS_S_WEAPON_INTERNAL_H
#define ZOIDS_S_WEAPON_INTERNAL_H

/* Private prologue for the Battle Legends split of s_weapon.cpp.
   Include inside the weapon units' C linkage block. */

#include "types.h"
#include "joint.h"
#include "model_archive.h"
#ifdef ZOIDS_PORT64
#include "../../port/src/port_game.h"
#include "../zoid/zoid_vs3.h"
extern void port_garage_portrait_bounds_add_weapon(void *root);
#if defined(ENABLE_DEBUG_MENU) || defined(PORT_GAME_API)
#include "../../port/include/port_debug_menu_bridge.h"
#endif
#endif

#include "s_weapon_vs3_internal.h"

typedef struct WeaponSlot {
    s32 weapon;
    s32 field_04;
    HSD_JObj *joint;
} WeaponSlot;
typedef struct WeaponMountEntry {
    s32 active;
    s32 slot;
    s32 field_08;
} WeaponMountEntry;
typedef struct WeaponMount {
    s32 active;
    s32 state;
    WeaponMountEntry entries[4];
} WeaponMount;
typedef struct ZoidState {
    char name[0x20];
    s32 type;
    s32 person;
    void *field_0028;
    void *camera;
    u8 pad_0030[0x20];
    HSD_JObj *joint;
    u8 pad_0044[0x13E8];
    s32 mount_has_weapon[0x14];
    u8 pad_12F4[8];
    s32 weapon_mount;
    u8 pad_1300[0xC];
    WeaponMount weapon_mounts[0x14];
    u8 pad_176C[0xF0];
    WeaponSlot weapon_slots[0x1E];
    __INTPTR_TYPE__ camera_joint;
    u8 pad_19C8[0x1F8];
    f32 position[3];
    u8 pad_1B74[0xB8];
    u8 us_pad_1C2C[0xC];
    u8 pad_1B74_us[0x11A];
    u16 enemy_smoke_timer;
    u8 pad_1D48[0x1C];
    s32 death_started;
    u8 pad_1D68[0x14];
    u8 index;
    u8 slot;
    u8 target_pending;
    u8 target_slot;
    u8 pad_1D80[0x38];
    s32 stel_state;
    u8 pad_1DB0[0x30];
    f32 distances[0x10];
    u8 pad_1E20[0x164];
    s32 bullet_power_bonus;
    u8 pad_1F74[0x18];
} ZoidState;
extern ZoidState Zoid[];

typedef struct WeaponInverse3 {
    HSD_JObj *joint;
    f32 inverse[3][4];
    u8 pad_34[4];
    u8 zp_gap_end[0x4];
} WeaponInverse3;
typedef struct WeaponMarker3 {
    f32 position[3];
    s32 locked;
    s32 field_10;
    u8 zp_gap_0014[0x4];
    ZoidState *target;
    void *source;
    HSD_JObj *joint;
    s32 object_index;
    u8 zp_gap_end[0x4];
} WeaponMarker3;
typedef struct WeaponState3 {
    s32 active;
    u32 flags;
    u32 state_flags;
    s32 type;
    ModelArchive *archive;
    s32 model;
    u8 zp_gap_0018[0x4];
    void *pose;
    HSD_JObj *mount_joint;
    HSD_JObj *link_joint;
    HSD_JObj *link_target;
    HSD_JObj *pre_link_joint;
    HSD_JObj *pre_link_target;
    HSD_JObj *target_joint;
    HSD_JObj *scope_joint;
    ZoidState *owner;
    u8 pad_3C[8];
    HSD_JObj *barrels[0xC];
    HSD_JObj *trace_joints[0xD];
    f32 trace_positions[0xD][3];
    u8 zp_gap_0144[0x4];
    WeaponInverse3 inverses[0xC];
    s32 animation;
    s32 ammo;
    f32 range;
    f32 rate;
    s32 color;
    s32 bullet_kind;
    s32 marker_count;
    s32 marker_cursor;
    s16 drain;
    u8 pad_406[2];
    u8 zp_gap_0408[0x4];
    WeaponMarker3 markers[0x14];
} WeaponState3;
typedef struct PartData3 {
    u8 pad_00[0x48];
    char model_name[8];
    u8 pad_50[0x5C - 0x50];
    s32 bullets[2];
    u32 flags;
    u8 pad_68[4];
    s16 power;
    s16 range;
    s16 ammo;
    u8 pad_72[2];
    s16 marker_count;
    s16 rate;
    u8 pad_78[0xEE - 0x78];
    s16 cam_a[3];
    s16 cam_b[3];
    u8 pad_FA[0x124 - 0xFA];
} PartData3;
typedef struct BulletData3 {
    u8 pad_00[0xC];
    s16 speed;
    u8 pad_0E[4];
    s16 trace;
    u8 pad_14[0x1E - 0x14];
    s16 fire_effect;
    u8 pad_20[0x4C - 0x20];
} BulletData3;
typedef struct ImageDesc3 {
    void *image;
    u16 width;
    u16 height;
    s32 format;
} ImageDesc3;
typedef struct TObj3 {
    u8 pad_00[P64SZ(0x58, 0x68)];
    ImageDesc3 *imagedesc;
} TObj3;

typedef struct Lsr2 {
    HSD_JObj *source;
    f32 start[3][4];
    f32 end[3][4];
    void *archive;
} Lsr2;
typedef struct Lsr1_3 {
    f32 start[3][4];
    f32 end[3][4];
    HSD_JObj *joint;
    HSD_JObj *start_joint;
    HSD_JObj *end_joint;
} Lsr1_3;

typedef struct Missile2 {
    u8 pad_00[0x20];
    HSD_JObj *joint;
    u8 pad_20[0xD4];
    s32 purge_timer;
    s32 hit;
    u8 pad_E4[0xD4];
} Missile2;

extern WeaponState3 sWeapon[100];
extern Missile2 missileStart[200];
extern s32 vsyncN;
extern Lsr2 sLsr[11];
extern Lsr1_3 sLsr1[400];
extern PartData3 Tea_partsdat[];
extern BulletData3 Tea_bulletdat[];
extern void __assert(const char *file, s32 line, const char *expr);
extern void HSD_JObjSetMtxDirtySub(HSD_JObj *joint);
extern void sGlobal2Local(HSD_JObj *joint);
extern void sMakeMatrix(HSD_JObj *joint);
extern void PSMTXInverse(f32 src[3][4], f32 inv[3][4]);
extern void PSMTXCopy(f32 src[3][4], f32 dst[3][4]);
extern s32 sprintf(char *buffer, const char *format, ...);
extern void OSReport(const char *format, ...);
extern HSD_JObj *searchArcJoint2(ModelArchive *archive, s32 model, char *name);
extern HSD_JObj *makeJobj(void);
extern void stCopyObj(HSD_JObj *source, void *pose);
extern void stCopyMatMobj(HSD_JObj *source, void *pose);
extern void HSD_JObjAnimAll(HSD_JObj *joint);
extern s32 getEndF(HSD_JObj *joint);
extern void sLsr1Set(Lsr2 *lsr);
extern void sLsr1Purge(Lsr1_3 *beam);
extern void sEffectSet(s32 type, s32 mode, f32 *position, HSD_JObj *source, ZoidState *zoid);
extern ModelArchive *LoadArc2USB(char *name);
typedef struct GroundMask {
    u8 bits[4];
} GroundMask;
extern f32 sColRealPt(Vec3 *a, Vec3 *b, GroundMask *mask);
extern f32 sLiner(f32 target, f32 current, f32 fraction);
extern f32 sLenPoint3dR(f32 *point);
extern f32 sLenJobj(HSD_JObj *a, HSD_JObj *b);
extern void *getAnimAobj(HSD_JObj *joint);
extern u32 HSD_AObjGetFlags(void *aobj);
extern void free(void *p);
extern void sLinier3d(f32 *current, f32 *target, f32 fraction);
extern void *camTmp;
extern struct HSD_Fog *fogG;
extern void HSD_FogSet(struct HSD_Fog *fog);
extern void HSD_JObjDispAll(HSD_JObj *joint, void *matrix, u32 passes, u32 flags);
extern void stSetFlag(HSD_JObj *joint, void *pose, f32 opacity);
void sWeaponDisp(WeaponState3 *weapon);
void sWeaponSetPer00(s32 index, f32 opacity);
extern void camSeTmJobj(void *camera, s32 x, void *joint, s32 y);
extern void setAnimRate(HSD_JObj *joint, f32 rate);
extern s32 jobjAnim(HSD_JObj *joint);
extern void stCopyMatReset(HSD_JObj *joint, void *pose);
extern void stStJobjUnref(void *pose);
extern void sWeaponPurgeD(ModelArchive *archive);
extern void PurgeArc2(ModelArchive *archive);
extern void PurgeArc(ModelArchive *archive);
extern void ZeroMemory(void *memory, s32 size);
extern void *sReadFileU(char *name, s32 mode);
extern void putErr(const char *msg);
extern TObj3 *searchTObj(void *jobj);
extern s32 calc_doltexture_size(s32 format, s32 w, s32 h);
extern s32 SetTex2(void *data, void *dest, s32 size);
extern s32 grdObjAliveN(s32 index);
extern s32 grdObjGetMax(void);
extern s32 grdObjGetGrp(s32 index);
extern HSD_JObj *grdObjGetJObj(s32 index);
extern s32 sCameraPt2d(void *camera, Vec3 *position, s32 *screen_point);
extern s32 sCameraJobjPt2d(void *camera, HSD_JObj *joint, s32 *screen_point);
extern void sMissileFire(ZoidState *owner, ZoidState *target_zoid, void *target_missile, s32 lock, f32 matrix[3][4], s32 bullet, s32 extra_damage);

extern f64 __frsqrte(f64 value);

namespace { extern const f32 lit_753[1]; extern const f64 lit_754[1]; extern const f64 lit_755[1]; extern const f64 lit_756[1]; }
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
#pragma dont_inline on

void sWeaponPurge(s32 weapon);
s32 sWeaponGetBullet(s32 weapon);
s32 sWeaponSetN(ModelArchive *archive, s32 type, s32 model, ZoidState *zoid, s32 slot, s32 ammo);
void sWeaponTarget(WeaponState3 *weapon, HSD_JObj *target);
void sWeaponTargetColli(WeaponState3 *weapon);
void sWeaponSight(WeaponState3 *weapon);
void sWeaponTrace(WeaponState3 *weapon);
void sWeaponFire(WeaponState3 *weapon);
void sWeaponSetAnim(s32 weapon, s32 animation);
s32 sWpSearchSight1z(WeaponState3 *weapon, ZoidState *zoid, ZoidState *target);
s32 sWpSearchSight1g(WeaponState3 *weapon, ZoidState *zoid, s32 index);
#undef lit_689
#define lit_689 "jobj.h"
#undef lit_690
#define lit_690 "jobj"

#endif
