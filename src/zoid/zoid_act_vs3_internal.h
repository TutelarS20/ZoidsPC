#ifndef ZOID_ACT_VS3_INTERNAL_H
#define ZOID_ACT_VS3_INTERNAL_H

/* Private to zoid_act*.cpp; included inside extern "C". */
#include "types.h"
#include "joint.h"
#include "zoid_collision.h"
#include "ground_collision.h"
#include "math_support.h"
#ifdef ZOIDS_PORT64
#include "../../port/src/port_game.h"
#include "../../port/src/port_debug.h"
#include "aobj.h"
#include "zoid_vs3.h"
#endif

/* 32-bit CoObj offset -> its place in a 64-bit collision slot (see src/zoid/zoid.cpp) */
#define CO_OFF(x) P64SZ((x), (x) + 8)
#define DEG(x) (2.0 * (3.1415926 * (x)) / 360.0)

#pragma force_active on
static const u32 lit_1733[5] = {
    0x00000043, 0x00000045, 0x00000047, 0x00000049, 0x0000004B, 
};
static const u32 lit_1734[5] = {
    0x00000044, 0x00000046, 0x00000048, 0x0000004A, 0x0000004C, 
};
static const char lit_1981[14] = "float cancel\n";
#pragma force_active off

static const GroundMask GXColorZoid_vs3 = {{0x1F, 0x00, 0x00, 0x00}};

#pragma force_active on
static const f64 lit_1704[1] = { 10.0 };
#pragma force_active off

#pragma force_active on
static const f32 lit_1977[1] = { 0.08726646f };
static const f32 lit_1978[1] = { 5.0f };
static const f32 lit_1979[1] = { 2.0f };
#pragma force_active off

#pragma force_active on
static const f32 lit_1982[1] = { 0.9f };
#pragma force_active off

typedef struct FootJoint {
    HSD_JObj *joint;
    f32 offset;
    f32 ground;
    f32 height;
    f32 depth;
    f32 field_14;
    f32 field_18;
    f32 rot_z;
    f32 rot_x;
    u32 flags;
    s32 no_contact_frames;
    f32 field_2C;
    u16 ground_polygon_index;
    u8 reserved_32[2];
} FootJoint;

typedef char FootJointSizeCheck[sizeof(FootJoint) == 0x38 ? 1 : -1];

typedef struct ZoidActWeaponSlot {
    HSD_JObj *joint;
    u8 reserved_04[8];
} ZoidActWeaponSlot;

typedef struct ZoidState {
    u8 pad_0000[0x20];
    s32 type;
    u8 pad_0024[0xC];
    void *camera;
    u8 pad_0030[0x20];
    HSD_JObj *joint;
    void *pose;
#ifdef ZOIDS_PORT64
    HSD_AObj *aobj;
    u8 pad_0048[0x120];
#else
    u8 pad_0048[0x128];
#endif
    s32 field_0150;
    s32 health;
    s32 max_health;
    u8 pad_0154[2];
    u8 option_use_state;
    u8 pad_0157[0xB];
    s16 booster_on;
    u8 pad_0164[8];
    CoDamage damages[6];
    u8 zp_gap_01B4[0x4];
    u8 pad_01B4[0x2D0];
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
    u8 pad_1128[0x138];
    HSD_JObj *body_base_joint;
    u8 pad_1264[0x10];
    HSD_JObj *bust_base_joint;
    u8 pad_1270[0x54];
    s32 face_lock;
    u8 pad_12A4[0x50];
    s32 field_1360;
    u8 pad_12F8[4];
    s32 weapon_mount;
    u8 pad_1300[8];
    s32 field_1374;
    u8 pad_130C[0x558];
    ZoidActWeaponSlot weapon_slots[8];
    u8 pad_18C4[0x158];
    __INTPTR_TYPE__ camera_joint;
    u8 pad_19C8[0xC];
    f32 field_1A40[3];
    s32 ground_turn;
    f32 field_1A78;
    HSD_JObj *field_1A7C;
    f32 field_1A80[3];
    u8 pad_19F8[4];
    f32 field_1A9C[3];
    f32 field_1AA8;
    u8 pad_after_1AA8[0x30];
    HSD_JObj *f_base_joint;
    HSD_JObj *b_base_joint;
    HSD_JObj *field_1ACC;
    HSD_JObj *buckle_joint;
    u8 pad_1A34[8];
    HSD_JObj *field_1AD8;
    HSD_JObj *field_1ADC;
    u8 pad_1A40[8];
    f32 senter_translation_y;
    f32 senter_translation_z;
    f32 senter_roll;
    u8 zp_gap_1A50[0x4];
    FootJoint feet[4];
    f32 ground_normal_sum[3];
    s32 ground_normal_count;
    u8 pad_1B30[8];
    s32 death_pending;
    s32 field_1BE4;
    u8 pad_1B40[0x10];
    f32 ground_height;
    f32 field_19FC;
    u8 pad_1B50[4];
    s32 field_1BFC;
    s32 foot_contacts;
    s32 grounded;
    s32 grounded_frames;
    u8 pad_1B64[4];
    f32 position[3];
    f32 field_1C24[3];
    f32 height_offset;
    s32 field_1C34;
    f32 height_offset_speed;
    u8 pad_1B8C[8];
    s32 movement_flags;
    u8 pad_1B98[4];
    s32 field_1C4C;
    f32 step_heading;
    f32 field_1C54;
    f32 field_1C58;
    u8 pad_1BAC[8];
    f32 stick_angle;
    f32 field_1C74;
    u8 pad_1BBC[4];
    f32 heading;
    f32 high_angle;
    f32 field_1C84;
    f32 target_heading;
    u8 pad_1BD0[4];
    f32 field_1C90[3];
    f32 field_1C9C;
    f32 steer;
    f32 f_base_ry;
    f32 face_yaw;
    f32 face_pitch;
    f32 ground_rx;
    f32 ground_rz;
    u8 pad_1BFC[0x10];
    f32 field_1CE8;
    f32 slide_speed;
    f32 field_1CF0;
    s32 slide_frames;
    s32 field_1CF8;
    f32 launch_velocity[3];
    u8 us_pad_1C2C[0xC];
    f32 knockback[3];
    f32 field_1D20[3];
    f32 field_1D2C;
    f32 displacement[3];
    f32 speed;
    f32 previous_displacement[3];
    f32 displacement_change[3];
    u8 pad_1C70[0x3C];
    s32 field_1DA0;
    s32 requested_action;
    s32 action;
    s32 field_1DAC;
    s32 field_1DB0;
    s32 action_phase;
    s32 gene_frames;
    u32 field_1DBC;
    s32 jump_phase;
    s32 jump_attack_phase;
    f32 velocity[3];
    s32 field_1DD4;
    s32 current_animation;
    s32 previous_animation;
    s32 field_1DEC;
    s32 attack_index;
    s32 field_1DF8;
    f32 child_matrix[3][4];
    f32 heading_delta;
    s32 anim1_frames;
    u8 pad_1D30[4];
    s32 animation_stopped;
    s32 animation_looped;
    u8 pad_1D3C[0xC];
    s32 field_1E50;
    s32 field_1E54;
    s32 health_bar_timer;
    s32 field_1E5C;
    u8 pad_1D58[0xC];
    s32 death_started;
    s32 lock_frames;
    u8 pad_1D6C[0xC];
    s32 rumble_timer;
    u8 index;
    u8 slot;
    u8 target_pending;
    u8 target_slot;
    s8 attack_target;
    u8 pad_1D81[3];
    s32 field_1BA4;
    u8 pad_1D88[0xC];
    u16 field_1EAE;
    u16 field_1EB0;
    u16 field_1EB2;
    u16 ground_polygon;
    u16 field_1EBA;
    u8 pad_1D9E[0xE];
    Vec3 *ground_normal;
    u8 pad_1DA8[4];
    s32 stel_state;
    u8 pad_1DB0[0xC];
    s32 interpolation_remaining;
    s32 interpolation_duration;
    u8 pad_1DC4[0x18];
    s32 field_1F04;
    f32 distances[0x10];
    u8 pad_1E20[0x10];
    u8 attack_in_range[0x10];
    u8 pad_1E40[0x10];
    f32 target_angles[0x10];
    u8 pad_1E90[0x6C];
    u8 zp_gap_1F08[0x4];
    u16 *slider_info;
    u8 pad_1F00[0x28];
    void *field_2090;
    void *anim_data;
    struct ZoidAIState *ai;
    s32 ai_active;
    u8 pad_1F38[4];
    s32 gene_x;
    s32 gene_z;
    s32 field_20B4;
    s32 field_20B8;
    s32 field_20BC;
    u8 pad_1F50[0x1C];
    s32 speed_bonus;
    u8 pad_1F70[8];
    s32 turn_bonus;
    u8 pad_1F7C[0x10];
} ZoidState;

typedef char ZoidStateSizeCheck[sizeof(ZoidState) == 0x2230 ? 1 : -1];


static inline f32 absf(f32 value)
{
    *(u32 *)&value &= 0x7FFFFFFF;
    return value;
}


typedef struct ZoidDat3 {
    u8 reserved_000[0x34 - 0x0];
    u8 us_pad_0034[0x14];
    u8 reserved_000_us[0x652 - 0x34];
    s16 attack_effects[12][2];
    s16 attack_effect_mounts[12][2];
    s16 attack_range[24];
    u8 reserved_6E2[0x18];
    s16 attack_tm[24];
    u8 reserved_72A[0xBE];
} ZoidDat3;
extern ZoidDat3 Tea_zoiddat[];

extern void __assert(const char *file, s32 line, const char *expr);
extern void HSD_JObjSetMtxDirtySub(HSD_JObj *joint);
#define JOBJ_MTX_INDEP_SRT 0x02000000
#define JOBJ_USER_DEF_MTX 0x800000
#define JOBJ_MTX_DIRTY 0x40
#define JOBJ_USE_QUATERNION 0x20000
static inline s32 HSD_JObjMtxIsDirty(HSD_JObj *jobj)
{
    jobj ? (void)0 : __assert("jobj.h", 605, "jobj");
    return !(jobj->flags & JOBJ_USER_DEF_MTX) && (jobj->flags & JOBJ_MTX_DIRTY);
}
#define HSD_JObjSetMtxDirty(jobj) \
    do { \
        if ((jobj) != 0 && !HSD_JObjMtxIsDirty(jobj)) \
            HSD_JObjSetMtxDirtySub(jobj); \
    } while (0)
static inline void HSD_JObjSetRotationX(HSD_JObj *jobj, f32 x)
{
    jobj ? (void)0 : __assert("jobj.h", 676, "jobj");
    !(jobj->flags & JOBJ_USE_QUATERNION) ? (void)0 : __assert("jobj.h", 677, "!(jobj->flags & JOBJ_USE_QUATERNION)");
    jobj->rotation[0] = x;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT))
        HSD_JObjSetMtxDirty(jobj);
}
static inline void HSD_JObjSetRotationY(HSD_JObj *jobj, f32 y)
{
    jobj ? (void)0 : __assert("jobj.h", 696, "jobj");
    !(jobj->flags & JOBJ_USE_QUATERNION) ? (void)0 : __assert("jobj.h", 697, "!(jobj->flags & JOBJ_USE_QUATERNION)");
    jobj->rotation[1] = y;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT))
        HSD_JObjSetMtxDirty(jobj);
}
static inline void HSD_JObjSetTranslateX(HSD_JObj *jobj, f32 x)
{
    jobj ? (void)0 : __assert("jobj.h", 952, "jobj");
    jobj->translation.x = x;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT))
        HSD_JObjSetMtxDirty(jobj);
}
static inline void HSD_JObjSetTranslateY(HSD_JObj *jobj, f32 y)
{
    jobj ? (void)0 : __assert("jobj.h", 966, "jobj");
    jobj->translation.y = y;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT))
        HSD_JObjSetMtxDirty(jobj);
}
static inline void HSD_JObjSetTranslateZ(HSD_JObj *jobj, f32 z)
{
    jobj ? (void)0 : __assert("jobj.h", 980, "jobj");
    jobj->translation.z = z;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT))
        HSD_JObjSetMtxDirty(jobj);
}

extern f32 atan2f(f32 y, f32 x);
static inline f32 vector_heading(f32 x, f32 z)
{
    return atan2f(x, z);
}

typedef struct ZoidControlData {
    u8 reserved_000[0xF4];
    s32 field_00F4;
    s32 field_00F8;
    u8 reserved_0FC[0x94];
    s32 attack_chain_length;
} ZoidControlData;
typedef struct AtkTbl5 {
    s32 v[5];
} AtkTbl5;

typedef struct ZoidAnim3 {
    u8 pad_00[0xA8];
    s32 anim7_rate;
    u8 pad_AC[4];
    s32 anim4_rate;
    s32 anim5_min_speed;
    s32 anim5_rate;
    u8 pad_BC[4];
    s32 anim6_rate;
    s32 max_steer;
    u8 pad_C8[0x2C];
    s32 f0F4;
    s32 f0F8;
} ZoidAnim3;

static inline f32 fabsf(f32 *v)
{
    return (*(u32 *)v &= 0x7FFFFFFF, *v);
}


#define GETPOS(z, v) \
    joint = 0; \
    if (joint == 0 && (z)->body_base_joint != 0) \
        joint = (z)->body_base_joint; \
    for (i = 0; i < 3; i++) { \
        if (joint != 0) \
            (v)[i] = joint->matrix[i][3]; \
        else \
            (v)[i] = (z)->position[i]; \
    }


typedef struct ZoidAIMode {
    s32 nearest_enemies[16];
    s32 mode;
#ifdef ZOIDS_PORT64
    u8 reserved_44[0x30];
    s32 lock_target_index;
#endif
} ZoidAIMode;


typedef struct JumpControlData {
    u8 reserved_000[0xF4];
    s32 field_00F4;
    s32 field_00F8;
} JumpControlData;

typedef struct StepControlData {
    u8 reserved_000[0xF8];
    s32 field_00F8;
} StepControlData;

typedef struct ZoidCtl3 {
    u8 pad[0x158];
    s32 f158;
    s32 f15c;
    s32 f160;
} ZoidCtl3;


extern void HSD_JObjSetupMatrixSub(HSD_JObj *joint);

static inline f32 HSD_JObjGetTranslationZ(HSD_JObj *jobj)
{
    jobj ? (void)0 : __assert("jobj.h", 1033, "jobj");
    return jobj->translation.z;
}

static inline void HSD_JObjSetupMatrix(HSD_JObj *jobj)
{
    if (!jobj || !HSD_JObjMtxIsDirty(jobj))
        return;
    HSD_JObjSetupMatrixSub(jobj);
}


typedef struct ZoidLakkaCtl {
    u8 reserved_000[0xF8];
    s32 field_00F8;
} ZoidLakkaCtl;


#ifdef ZOIDS_PORT64
extern void sLinear1D(f32 *value, f32 target, f32 step);
extern "C++" void zdLimitHigh_vs3(ZoidState *zoid);
void ZoidWalkSpeed_vs3(ZoidState *zoid);
void zdFace_vs3(ZoidState *zoid);
s32 ZoidSisei_vs3(ZoidState *zoid);
void ZoidWalkJ_vs3(ZoidState *zoid);
void ZoidWalkJ3_vs3(ZoidState *zoid);
void ZoidWalkSumuSpd_vs3(ZoidState *zoid);
void ZoidWalkSusumu_vs3(ZoidState *zoid);
void ZoidWalkSusumu3_vs3(ZoidState *zoid);
void ZoidSusumuV_vs3(ZoidState *zoid);
void ZoidSusumuStepV_vs3(ZoidState *zoid);
void ZoidSusumuStepVF_vs3(ZoidState *zoid);
void ZoidWalk_vs3(ZoidState *zoid);
void zdJumpMove_vs3(ZoidState *zoid);
void ZoidSuberi_vs3(ZoidState *zoid);
void ZoidJump_vs3(ZoidState *zoid);
void calcAngA_vs3(ZoidState *zoid);
void ZoidStop1_vs3(ZoidState *zoid);
void ZoidTurnR_vs3(ZoidState *zoid, s32 mode);
void ZoidTurnL_vs3(ZoidState *zoid, s32 mode);
void stepMove_vs3(ZoidState *zoid);
void ZoidActFlyB_vs3(ZoidState *zoid);
void ZoidActStep_vs3(ZoidState *zoid);
void ZoidActStepF_vs3(ZoidState *zoid);
void ZoidActDmg2_vs3(ZoidState *zoid);
void ZoidActDmg3_vs3(ZoidState *zoid);
void ZoidActDeadly_vs3(ZoidState *zoid);
void zdGenePos_vs3(ZoidState *zoid);
void zdModeGene_vs3(ZoidState *zoid);
void ZoidActDeath_vs3(ZoidState *zoid);
void flyZoid_vs3(ZoidState *zoid);
void dmgZoid_vs3(ZoidState *zoid);
void zdCalcRot_vs3(ZoidState *zoid);
void ZoidCount_vs3(ZoidState *zoid);
void dashLog(ZoidState *zoid, s32 index, s32 action, s32 request, s32 phase);
void ZoidMove_vs3(ZoidState *zoid);
void ZoidActAtack_vs3(ZoidState *zoid);
void ZoidAllMove_vs3(void);
void zdAtkSubForPull_vs3(ZoidState *zoid, s32 attack);
s32 zdAtkSubLakka_vs3(ZoidState *zoid);
#endif

#endif
