#ifdef ZOIDS_PORT64
extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "types.h"
#include "game_save.h"
#include "../ai/ai_trace.h"
#ifdef ZOIDS_PORT64
#include "../../port/src/port_game.h"
#include "../../port/include/port_host.h"
void port_paint_set_instance_ex(int id, const char *model, int owner, float hp_ratio);
void port_paint_clear_instance(void);
#include "zoid_vs3.h"
#if defined(ENABLE_DEBUG_MENU) || defined(PORT_GAME_API)
#include "../../port/include/port_debug_menu_bridge.h"
#endif
#endif
#define ZoidState ZoidStateV3
#define ZoidStateSizeCheck ZoidStateSizeCheckV3
#define FootJoint FootJointV3
#define FootJointSizeCheck FootJointSizeCheckV3
#define Zoid ZoidV3
#define CoObj CoObjV3
#define CoObjSizeCheck CoObjSizeCheckV3
#include "zoid3.h"
/* port64: the coobj views in this file keep the GameCube offsets with joint and base_joint
   widened: a field at 32-bit offset X (X >= 8) sits at X + 8 */
#define CO_OFF(x) P64SZ((x), (x) + 8)
#undef ZoidState
#undef ZoidStateSizeCheck
#undef FootJoint
#undef FootJointSizeCheck
#undef Zoid
#undef CoObj
#undef CoObjSizeCheck
typedef struct CoObj {
    HSD_JObj *joint, *base_joint;
    f32 minimum_scale, maximum_scale;
    s32 object_contact;
    u8 pad_14[4];
    s32 ground_contact;
    u8 reserved_1C[8];
    u16 ground_polygon_index;
    u8 reserved_26[0xE];
    f32 inverse[3][4];
    u32 field_64;
    s32 health, maximum_health;
    f32 position[3];
    f32 base_position[3];
    f32 movement[3];
    f32 ground_y;
    f32 field_9C;
} CoObj;
#include "aobj.h"
#include "archive.h"
#include "class.h"
typedef f32 Mtx[3][4];
typedef struct HSD_Shadow HSD_Shadow;
#include "game_zoid_data.h"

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

typedef struct ZoidState {
    char name[0x20];
    s32 type;
    s32 person;
    void *field_0028;
    void *camera;
    struct HSD_Archive *archive;
    ModelAnimationTable *animations;
    void *field_0038;
    void *field_003C;
    HSD_JObj *joint;
    JointPose *pose;
    struct HSD_AObj *aobj;
    u8 pad_004C[0x38];
    HSD_JObj *field_0080;
    u8 pad_0084[0x18];
    HSD_JObj *field_009C;
    u8 pad_00A0[0x18];
    HSD_JObj *field_00B8;
    u8 pad_00BC[0x18];
    HSD_JObj *field_00D4;
    u8 pad_00D8[0x18];
    HSD_JObj *field_00F0;
    u8 pad_00F4[0x18];
    HSD_JObj *field_010C;
    u8 pad_0110[0x18];
    HSD_JObj *field_0128;
    u8 pad_012C[0x18];
    HSD_JObj *field_0144;
    u8 pad_0148[4];
    s32 health;
    s32 max_health;
    s16 option_type;
    s8 option_use_state;
    s8 option_use_previous;
    s16 option_energy_max;
    s16 option_energy;
    s16 option_start_cost;
    s16 option_hold_cost;
    s16 option_recharge;
    s16 booster_on;
    s16 additional_parts[3];
    u8 pad_016A[2];
    CoDamage damages[6];
    u8 zp_gap_01B4[0x4];
    ZoidAttackObject attack_objects[0xA];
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
    u8 l_foot_coobj[0x9C];
    u8 r_foot_coobj[0x9C];
    HSD_JObj *body_base_joint;
    HSD_JObj *head_base_joint;
    HSD_JObj *neck_base_joint;
    HSD_JObj *bust_base_joint;
    HSD_JObj *hip_base_joint;
    HSD_JObj *tail_base_joints[8];
    s32 super_attack_enabled;
    s32 super_attack_cooldown;
    s32 super_attack_input;
    s32 face_lock;
    s32 mount_has_weapon[0x14];
    s32 field_1360;
    s32 field_1364;
    s32 weapon_mount;
    s32 weapon_mount_count;
    s32 selected_weapon_mount;
    s32 field_1374;
    WeaponMount weapon_mounts[0x14];
    WeaponMountEntry mount_extra[0x14];
    WeaponSlot weapon_slots[0x1E];
    HSD_JObj *camera_joint;
    f32 clip_point[3];
    f32 field_1A40[3];
    s32 ground_turn;
    f32 field_1A78;
    HSD_JObj *field_1A7C;
    f32 field_1A80[3];
    s32 field_1A98;
    f32 field_1A9C[3];
    f32 field_1AA8;
    HSD_JObj *spik_joints[6];
    HSD_JObj *f_base_joint;
    HSD_JObj *b_base_joint;
    HSD_JObj *field_1ACC;
    HSD_JObj *buckle_joint;
    HSD_JObj *field_1AD4;
    HSD_JObj *field_1AD8;
    HSD_JObj *field_1ADC;
    HSD_JObj *field_1AE0;
    f32 senter_translation_y;
    f32 senter_translation_z;
    u8 pad_1A4C[4];
    u8 zp_gap_1A50[0x4];
    FootJoint feet[4];
    f32 ground_normal_sum[3];
    s32 ground_normal_count;
    s32 foot_count;
    s32 field_1B34;
    s32 death_pending;
    s32 field_1BE4;
    f32 field_1BE8;
    u8 zp_gap_1B44[0x4];
    HSD_JObj *field_1BEC;
    f32 ground_height;
    f32 field_19FC;
    f32 field_1BF8;
    s32 field_1BFC;
    s32 foot_contacts;
    s32 grounded;
    s32 grounded_frames;
    f32 max_ground_depth;
    f32 position[3];
    f32 field_1C24[3];
    f32 height_offset;
    s32 field_1C34;
    f32 height_offset_speed;
    f32 child_translation_y;
    s32 field_1C40;
    s32 movement_flags;
    s32 field_1C48;
    u8 pad_1B9C[4];
    f32 step_heading;
    u8 pad_1BA4[0x1C];
    f32 heading;
    f32 high_angle;
    f32 field_1C84;
    u8 pad_1BCC[4];
    f32 field_1C8C;
    f32 field_1C90[3];
    u8 pad_1BE0[4];
    f32 steer;
    u8 pad_1BE8[4];
    f32 face_yaw;
    f32 face_pitch;
    f32 ground_rx;
    f32 ground_rz;
    f32 f_base_rx;
    f32 f_base_rz;
    u8 pad_1C04[0x1C];
    f32 launch_velocity[3];
    u8 us_pad_1C2C[0xC];
    f32 knockback[3];
    f32 field_1D20[3];
    f32 field_1D2C;
    f32 displacement[3];
    u8 pad_1C54[0x58];
    s32 field_1DA0;
    s32 requested_action;
    s32 action;
    s32 field_1DAC;
    s32 field_1DB0;
    s32 action_phase;
    s32 gene_frames;
    u8 pad_1CC8[4];
    s32 jump_phase;
    s32 jump_attack_phase;
    f32 velocity[3];
    s32 field_1DD4;
    s32 current_animation;
    u8 pad_1CE8[8];
    s32 attack_index;
    s32 field_1DF8;
    f32 child_matrix[3][4];
    f32 heading_delta;
    s32 anim1_frames;
    f32 animation_end_frame;
    s32 animation_stopped;
    s32 animation_looped;
    f32 anim_current_frame;
    s32 animation_frame;
    u8 pad_1D44[2];
    u16 enemy_smoke_timer;
    s32 field_1E50;
    s32 field_1E54;
    s32 health_bar_timer;
    s32 field_1E5C;
    s32 field_1E60;
    s32 field_1E64;
    s32 field_1E68;
    s32 death_started;
    s32 lock_frames;
    s32 field_1E74;
    s32 field_1E78;
    s32 field_1E7C;
    s32 rumble_timer;
    u8 index;
    u8 slot;
    u8 target_pending;
    u8 target_slot;
    u8 pad_1D80[2];
    u8 field_1E9A;
    u8 pad_1D83[1];
    s32 field_1E9C;
    s32 field_1EA0;
    u8 pad_1D8C[8];
    u16 field_1EAE;
    u16 field_1EB0;
    u16 field_1EB2;
    u16 ground_polygon;
    u8 pad_1D9C[4];
    u8 zp_gap_1DAC[0x4];
    struct GroundMask *ground_material;
    f32 *ground_normal;
    s32 option_active;
    s32 stel_state;
    s32 previous_stel_state;
    u8 pad_1DB4[8];
    s32 interpolation_remaining;
    s32 interpolation_duration;
    s32 kills;
    s32 field_1EF0;
    s32 field_1EF4;
    f32 field_1EF8;
    f32 search_range;
    s32 armor;
    s32 field_1F04;
    f32 distances[0x10];
    u8 contact[0x10];
    u8 attack_in_range[0x10];
    u8 target_visibility[0x10];
    f32 target_angles[0x10];
    f32 field_1FF8[0x18];
    f32 field_2058;
    f32 field_205C;
    s32 field_2060;
    u8 zp_gap_1F08[0x4];
    u16 *slider_info;
    u16 slider_positions[0x14];
    void *field_2090;
    void *anim_data;
    struct ZoidAIState *ai;
    s32 ai_active;
    s32 field_20A0;
    s32 gene_x;
    s32 gene_z;
    s32 field_20B4;
    s32 field_20B8;
    s32 field_20BC;
    s32 field_20C0;
    s32 field_20C4;
    s32 radar_range_bonus;
    s32 search_range_bonus;
    u8 pad_1F60[4];
    s32 armor_bonus;
    s32 field_20D8;
    s32 speed_bonus;
    s32 bullet_power_bonus;
    s32 melee_power_bonus;
    s32 turn_bonus;
    s32 field_20EC;
    u8 pad_1F80[4];
    s32 field_20F4;
    s32 field_20F8;
} ZoidState;

#include "ground_collision.h"
#define ZOID_VS3_SHARED_HELPERS
#include "zoid_vs3_internal.h"
#undef ZOID_VS3_SHARED_HELPERS

typedef struct CoObjCC {
    HSD_JObj *joint;
    HSD_JObj *base_joint;
    u8 reserved_08[0x14 - 0x08];
    u32 object_contact;
    u8 reserved_18[0x34 - 0x18];
    f32 inverse[3][4];
} CoObjCC;


typedef struct CoObjPolyV2 {
    HSD_JObj *joint;
    u8 reserved_04[CO_OFF(0x14) - sizeof(HSD_JObj *)];
    s32 ground_contact;
    s32 object_contact;
    s32 field_1C;
    u8 reserved_20[4];
    u16 ground_polygon_index;
} CoObjPolyV2;

typedef struct CoObjInvV2 {
    u8 reserved_00[CO_OFF(0x34)];
    f32 inverse[3][4];
} CoObjInvV2;

extern s32 bitTBL[];
extern void sMakeMatrix(HSD_JObj *joint);
extern void zdSetXYZ(ZoidState *zoid);
extern u32 PSMTXInverse(Mtx src, Mtx inv);
extern f32 zdColPosY(f32 *point, u16 *selector);
extern f32 zdGetBasePoly(ZoidState *zoid, f32 *point);
extern void sGlobal2Local(HSD_JObj *joint);
extern void sLinier3d(f32 *current, f32 *target, f32 fraction);
extern void PSMTXRotRad(f32 m[3][4], s8 axis, f32 rad);
extern void PSMTXMultVecSR(f32 m[3][4], Vec3 *src, Vec3 *dst);
extern f32 *grdcGetNormal(u16 selector);
extern "C++" void sSetRxRzFt_vs3(ZoidState *, FootJoint *, FootJoint *, f32 *, f32 *);
extern f32 sLenPoint3dR(f32 *point);
extern void ZoidPutXZ(ZoidState *zoid);
extern void ZoidPutLandingXZ(ZoidState *zoid);
extern void ZoidPutJumpingXZ(ZoidState *zoid);
extern void angLimit(f32 *angle);
extern void PSMTXMultVec(f32 matrix[3][4], Vec3 *source, Vec3 *destination);
extern void ZoidCoObjMtxI(ZoidState *zoid);
extern void ZoidCoBAK(ZoidState *zoid, u8 *co);
extern s32 sTouchCube(HSD_JObj *a, HSD_JObj *b);
extern s32 zdCoObj(ZoidState *zoid, CoObjCC *obj);
extern f32 zdCoCoMinR0(u8 *pa, u8 *pb, Vec3 *direction, void *amax, void *bmax);
extern void zdGrdCoON(ZoidState *zoid, CoObj *co, s32 flag);
extern void zdSearchTop(ZoidState *zoid);
extern f32 sinf(f32 x);
extern f32 cosf(f32 x);
extern f32 atan2f(f32 y, f32 x);
extern s32 sCubeInPoly(s32 count, Vec3 *vertices);
extern s32 zdGrdCoPo00(CoObj *object, GroundPolygon *polygon);
extern f32 zdCoGrdRot(ZoidState *zoid, CoObj *object, Vec3 *direction, s32 count);
extern "C++" u16 *zdColPosTBL_vs3(HSD_JObj *joint);
extern void PSMTXMultVecArray(f32 m[3][4], Vec3 *src, Vec3 *dst, u32 count);
extern Vec3 CubeTBL[9];
extern "C++" void zdGrBallMovePoly_vs3(ZoidState *, u16, Vec3 *, s32 *, s32);
extern u64 Zoid[16 * sizeof(ZoidState) / sizeof(u64)];

// VS3: unsure: the collision bitmap is shared rather than stored per zoid.
static u8 zdGroundSeen_vs3[0x2000];
static u32 zdGroundDuplicates_vs3;
#define Zoid ((ZoidState *)Zoid)

f32 zdPosY_vs3(ZoidState *zoid, u16 *selector)
{
    f32 pos[3] = { zoid->position[0], zoid->position[1], zoid->position[2] };
    return zdColPosY(pos, selector);
}

void sSetRxRzF_vs3(ZoidState *zoid, FootJoint *front, FootJoint *back, f32 *rx, f32 *rz)
{
    f32 position[3], ground_rx = *rx, ground_rz = *rz, foot_rx = *rx, foot_rz = *rz;
    u16 polygon;
    if (!back->joint) return;
    for (int i = 0; i < 3; ++i)
        position[i] = (front->joint->matrix[i][3] + back->joint->matrix[i][3]) * 0.5f;
    zdColPosY(position, &polygon);
    Vec3 *normal = (Vec3 *)grdcGetNormal(polygon);
    if (normal) {
        sColGetRxRz(normal, zoid->heading, &ground_rx, &ground_rz);
        sSetRxRzFt_vs3(zoid, front, back, &foot_rx, &foot_rz);
        *rx = (ground_rx + foot_rx) * 0.5f;
        *rz = ground_rz;
    }
}

void ZoidPutJumpingXZ_vs3(ZoidState *zoid)
{
    if (zoid != 0 && zoid->joint != 0)
        zdGetBasePoly(zoid, zoid->position);
    ZoidPutJumpingXZ_core(zoid);
}

void ZoidAllPutXZ_vs3(void)
{
    for (s32 i = 0; i < 16; i++) {
        ZoidState *zoid = &Zoid[i];
        u8 *anim = (u8 *)zoid->anim_data;
        if (!zoid->joint || !anim || *(s32 *)(anim + 0xF8) == 3 || zoid_vs3(zoid)->flight_mode_170 != 0)
            continue;
        s32 state = zoid->jump_phase;
        if (state == 0) ZoidPutXZ(zoid);
        else if ((state < 4 && zoid->field_1C90[2] != 0.0f) || (state & 0xF0) == 0x10)
            ZoidPutJumpingXZ(zoid);
        else ZoidPutLandingXZ(zoid);
    }
}

void zdSearchPosPoly_vs3(ZoidState *zoid)
{
    u16 selector;
    if (zoid != 0 && zoid->joint != 0) {
        zdColPosY(zoid->position, &selector);
        if (selector == 0xFFFF) {
            for (s32 i = 0; i < 3; i++)
                zoid->position[i] = grdcPolygon
                    ? ((f32 *)&grdcVtx[grdcPolygon->vertices[0]])[i] : 0.0f;
        }
    }
}

void zdCoStartPos_vs3(ZoidState *zoid)
{
    zdSetXYZ(zoid);
    sMakeMatrix(zoid->joint);
    ZoidCoBAK(zoid, zoid->body_coobj);
    ZoidCoBAK(zoid, zoid->head_coobj);
    ZoidCoBAK(zoid, zoid->neck_coobj);
    ZoidCoBAK(zoid, zoid->bust_coobj);
    ZoidCoBAK(zoid, zoid->hip_coobj);
    ZoidCoBAK(zoid, zoid->tail_coobjs[0]);
    ZoidCoBAK(zoid, zoid->l_arm1_coobj);
    ZoidCoBAK(zoid, zoid->r_arm1_coobj);
    ZoidCoBAK(zoid, zoid->l_leg1_coobj);
    ZoidCoBAK(zoid, zoid->r_leg1_coobj);
    ZoidCoBAK(zoid, zoid->l_arm2_coobj);
    ZoidCoBAK(zoid, zoid->r_arm2_coobj);
    ZoidCoBAK(zoid, zoid->l_leg2_coobj);
    ZoidCoBAK(zoid, zoid->r_leg2_coobj);
    for (s32 i = 0; i < 3; ++i) {
        zoid->field_1C24[i] = zoid->position[i];
        zoid_vs3(zoid)->safe_position_1ebc[i] = zoid->position[i];
    }
}

void ZoidInertia_vs3(ZoidState *zoid)
{
    if (!zoid || !zoid->joint) return;
    zoid->displacement[1] -= 0.025;
    if (zoid->grounded || zoid->field_1EB0 || zoid->field_1EB2 || zoid->field_1EAE != 0xffff) {
        for (s32 axis = 0; axis < 3; ++axis) {
            if (axis == 1) zoid->displacement[1] -= 0.005000000000000001;
            zoid->displacement[axis] *= 0.59;
        }
    }
    if (zoid->field_1EB0 || zoid->field_1EB2)
        for (s32 axis = 0; axis < 3; ++axis) zoid->displacement[axis] = 0.0f;
    for (s32 axis = 0; axis < 3; ++axis) zoid->position[axis] += zoid->displacement[axis];
    zdGetBasePoly(zoid, zoid->position);
}

s32 ZoidZdCoObj_vs3(ZoidState *zoid, ZoidState *other)
{
    s32 hit;
    s32 i;
    s32 secondary_hit;

    if (zoid == (void *)0) {
        return 0;
    }
    if (zoid->joint == (void *)0) {
        return 0;
    }
    if (other == (void *)0) {
        return 0;
    }
    if (other->joint == (void *)0) {
        return 0;
    }
    if (sTouchCube(*(HSD_JObj **)zoid->body_coobj, *(HSD_JObj **)other->body_coobj) == 0) {
        return 0;
    }
    // The shared bitTBL only covers 14 entries. VS III tracks all 16 Zoid slots.
    static_assert(__builtin_offsetof(ZoidState, index) == ZS_1D88);
    if (other->index < 16)
        zoid_vs3(zoid)->contact_flags_1eb4 |= (u16)(1u << other->index);
    if (zoid->index < 16)
        zoid_vs3(other)->contact_flags_1eb4 |= (u16)(1u << zoid->index);
    secondary_hit = 0;
    hit = 0;
    if (zdCoObj(zoid, (CoObjCC *)&other->head_coobj)) {
        secondary_hit = 1;
    }
    for (i = 0; i < 8; i++) {
        if (zdCoObj(zoid, (CoObjCC *)other->tail_coobjs[i])) {
            secondary_hit = 1;
        }
    }
    if (zdCoObj(zoid, (CoObjCC *)&other->l_arm2_coobj)) {
        secondary_hit = 1;
    }
    if (zdCoObj(zoid, (CoObjCC *)&other->r_arm2_coobj)) {
        secondary_hit = 1;
    }
    if (zdCoObj(zoid, (CoObjCC *)&other->l_leg2_coobj)) {
        secondary_hit = 1;
    }
    if (zdCoObj(zoid, (CoObjCC *)&other->r_leg2_coobj)) {
        secondary_hit = 1;
    }
    if (zdCoObj(zoid, (CoObjCC *)&other->neck_coobj) != 0) {
        hit = 1;
    }
    if (zdCoObj(zoid, (CoObjCC *)&other->bust_coobj) != 0) {
        hit = 1;
    }
    if (zdCoObj(zoid, (CoObjCC *)&other->hip_coobj) != 0) {
        hit = 1;
    }
    if (zdCoObj(zoid, (CoObjCC *)&other->l_arm1_coobj) != 0) {
        hit = 1;
    }
    if (zdCoObj(zoid, (CoObjCC *)&other->r_arm1_coobj) != 0) {
        hit = 1;
    }
    if (zdCoObj(zoid, (CoObjCC *)&other->l_leg1_coobj) != 0) {
        hit = 1;
    }
    if (zdCoObj(zoid, (CoObjCC *)&other->r_leg1_coobj) != 0) {
        hit = 1;
    }
    return hit;
}

f32 zdCoCoMinR_vs3(ZoidState *a, ZoidState *b)
{
    f32 distance[6][6];
    u8 *parts_a[9];
    u8 *parts_b[9];
    Vec3 direction;
    Vec3 push;
    u8 *part_a;
    u8 *part_b;
    u8 *info_a;
    u8 *info_b;
    u8 *ctrl_a;
    u8 *ctrl_b;
    void *vec_a;
    void *vec_b;
    s32 flag_a;
    s32 flag_b;
    s32 i;
    s32 j;
    s32 k;
    f32 d;
    f32 max;
    f32 d2;
    f32 plus;
    f32 minus;
    f32 mass_a;
    f32 mass_b;
    f32 total;

    part_a = 0;
    part_b = 0;
    info_a = (u8 *)a->slider_info;
    ctrl_a = (u8 *)a->field_2090;
    ctrl_b = (u8 *)b->field_2090;
    vec_a = *(void **)(ctrl_a + 0x150);
    vec_b = *(void **)(ctrl_b + 0x150);
    info_b = (u8 *)b->slider_info;
    if (info_a != 0) {
        if (info_a[0x70D] == 0)
            part_a = a->hip_coobj;
        if (info_a[0x70D] == 2)
            part_a = a->bust_coobj;
    }
    if (info_b != 0) {
        if (info_b[0x70D] == 0)
            part_b = b->hip_coobj;
        if (info_b[0x70D] == 2)
            part_b = b->bust_coobj;
    }
    flag_a = 0;
    if (part_a != 0 && *(u32 *)(part_a + CO_OFF(0x18)) != 0)
        flag_a = 1;
    flag_b = 0;
    if (part_b != 0 && *(u32 *)(part_b + CO_OFF(0x18)) != 0)
        flag_b = 1;
    parts_a[0] = a->hip_coobj;
    parts_b[0] = b->hip_coobj;
    parts_a[1] = a->bust_coobj;
    parts_b[1] = b->bust_coobj;
    parts_a[2] = a->neck_coobj;
    parts_b[2] = b->neck_coobj;
    parts_a[3] = a->r_leg1_coobj;
    parts_b[3] = b->r_leg1_coobj;
    parts_a[4] = a->l_leg1_coobj;
    parts_b[4] = b->l_leg1_coobj;
    parts_a[5] = a->head_coobj;
    parts_b[5] = b->head_coobj;
    for (k = 0; k < 3; k++)
        (&push.x)[k] = 0.0f;
    max = -1.0f;
    for (i = 0; i < 6; i++) {
        for (j = 0; j < 6; j++) {
            d = zdCoCoMinR0(parts_a[i], parts_b[j], &direction, vec_a, vec_b);
            distance[i][j] = d;
            if (0.0f != d && (-1.0f == max || max < d)) {
                max = d;
                for (k = 0; k < 3; k++)
                    (&push.x)[k] = (&direction.x)[k];
            }
        }
    }
    if (flag_a != 0 && flag_b != 0)
        return 0.0f;
    if (max <= 0.0f)
        return 0.0f;
    d = sLenPoint3dR(&push.x);
    if (d <= lit_1423[0])
        return 0.0f;
    if (max > lit_2740[0]) {
        max = 1.0f;
        for (k = 0; k < 3; k++)
            (&push.x)[k] *= max / d;
    }
    mass_a = a->field_20C0;
    mass_b = b->field_20C0;
    if (a->death_started) mass_a *= 10.0f;
    if (b->death_started) mass_b *= 10.0f;
    total = mass_a + mass_b;
    if (total <= 0.1) {
        mass_a = 1.0f;
        mass_b = 1.0f;
        total = 2.0f;
    }
    if (flag_a != 0) {
        mass_a = 0.0f;
        mass_b = 1.0f;
        total = 1.0f;
    }
    if (flag_b != 0) {
        mass_a = 1.0f;
        mass_b = 0.0f;
        total = 1.0f;
    }
    mass_a = mass_a / total;
    mass_b = mass_b / total;
    for (k = 0; k < 3; k++) {
        d2 = (&push.x)[k];
        plus = d2;
        minus = d2;
        a->position[k] += plus * mass_b;
        b->position[k] -= minus * mass_a;
    }
    u16 poly_a, poly_b;
    plus = zdColPosY(a->position, &poly_a);
    if (a->position[1] < plus)
        a->position[1] = plus;
    minus = zdColPosY(b->position, &poly_b);
    if (b->position[1] < minus)
        b->position[1] = minus;
    return max;
}

void zdGrdCoON_vs3(ZoidState *zoid, CoObj *co, s32 flag)
{
    if (!co || !co->joint) return;
    f32 pos[3];
    for (s32 i = 0; i < 3; ++i) pos[i] = co->joint->matrix[i][3];
    u16 selector;
    f32 depth = zdColPosY(pos, &selector);
    if (zoid_vs3(zoid)->flight_mode_170 && pos[1] + 1.0f <= depth) {
        selector = 0xFFFF;
        depth = pos[1] - 0.1f;
    }
    if (selector == 0xFFFF) return;
    co->ground_y = depth;
    f32 height = depth - pos[1];
    if (height >= 0.0f) {
        zoid->grounded = 1;
        if (zoid->max_ground_depth < height) zoid->max_ground_depth = height;
    }
    if (flag && co->ground_contact) zoid->grounded = 1;
}

void ZoidGrdON_vs3(ZoidState *zoid)
{
    if (zoid == 0 || zoid->anim_data == 0 || zoid->joint == 0)
        return;
    ZoidControlData *control = (ZoidControlData *)zoid->anim_data;
    const bool was_grounded = zoid->grounded != 0;
    zoid->grounded = 0;
    zoid->max_ground_depth = 0.0f;
    zdSearchTop(zoid);
    zdGrdCoON(zoid, (CoObj *)zoid->body_coobj, 0);
    zdGrdCoON(zoid, (CoObj *)zoid->head_coobj, control->ground_modes[0] >= 2);
    zdGrdCoON(zoid, (CoObj *)zoid->neck_coobj, control->ground_modes[1] >= 2);
    zdGrdCoON(zoid, (CoObj *)zoid->bust_coobj, 1);
    zdGrdCoON(zoid, (CoObj *)zoid->hip_coobj, 1);
    zdGrdCoON(zoid, (CoObj *)zoid->l_arm1_coobj, 1);
    zdGrdCoON(zoid, (CoObj *)zoid->r_arm1_coobj, 1);
    zdGrdCoON(zoid, (CoObj *)zoid->l_leg1_coobj, 1);
    zdGrdCoON(zoid, (CoObj *)zoid->r_leg1_coobj, 1);
    zdGrdCoON(zoid, (CoObj *)zoid->l_arm2_coobj, 0);
    zdGrdCoON(zoid, (CoObj *)zoid->r_arm2_coobj, 0);
    zdGrdCoON(zoid, (CoObj *)zoid->l_leg2_coobj, 0);
    zdGrdCoON(zoid, (CoObj *)zoid->r_leg2_coobj, 0);
    if (!zoid->grounded && zdWalkingQuadruped_vs3(zoid)) {
        const Vec3 root = {zoid->position[0], zoid->position[1], zoid->position[2]};
        u16 surface;
        f32 floor;
        if ((zdWalkableFloor_vs3(root, 1.75f, &surface, &floor) &&
             zdWalkingOnFloor_vs3(zoid, surface, floor)) ||
            zdWalkingAcrossSeam_vs3(zoid, zoid->ground_polygon, &floor))
            zoid->grounded = 1;
    }
    if (!zoid->grounded && control->field_00F4 == 4 &&
        control->field_00F8 == 0 && zdMeleeOnFloor_vs3(zoid, was_grounded))
        zoid->grounded = 1;
    if (zoid->grounded != 0)
        zoid->grounded_frames++;
    else
        zoid->grounded_frames = 0;
}

void zdStep0f_vs3(ZoidState *zoid, f32 angle)
{
    if (!zoid || !zoid->joint || !zoid->anim_data) return;
    s32 action = zoid->action;
    if (action == 0x2a || action == 0x2b ||
        (zoid->requested_action >= 0x1b && zoid->requested_action <= 0x28) ||
        (action >= 0x1b && action <= 0x28)) return;
    if ((action >= 0xd && action <= 0x1a) ||
        (action >= 0x2d && action <= 0x30) || zoid->jump_phase) {
        zoid->requested_action = 0;
        return;
    }
    angLimit(&angle);
    f32 heading = zoid->heading + angle;
    zoid->launch_velocity[0] = (f32)(0.8 * (double)zoid->displacement[0] + sinf(heading));
    zoid->launch_velocity[2] = (f32)(0.8 * (double)zoid->displacement[2] + cosf(heading));
    if (zoid_vs3(zoid)->flight_mode_170) {
        f32 speed = (f32)((double)(f32)*(s32 *)((u8 *)zoid->anim_data + 0xd0) / 40.0);
        f32 *step = (f32 *)zoid->us_pad_1C2C;
        step[0] = speed * sinf(heading);
        step[2] = speed * cosf(heading);
        zoid->launch_velocity[0] = zoid->displacement[0];
        zoid->launch_velocity[1] = 0.0f;
        zoid->launch_velocity[2] = zoid->displacement[2];
        if (angle >= 0.0f && (double)angle < 0.78539815) angle = 0.8028514385223389f;
        if (angle <= 0.0f && (double)angle > -0.78539815) angle = -0.8028514385223389f;
        if ((double)angle > 2.35619445) angle = 2.3387410640716553f;
        if ((double)angle < -2.35619445) angle = -2.3387410640716553f;
    }
    f32 magnitude = absf(angle);
    zoid->requested_action = magnitude < 0.78539815 ? 0x2d :
        magnitude > 2.35619445 ? 0x2e : angle > 0.0f ? 0x30 : 0x2f;
}

void zdStep1_vs3(ZoidState *zoid, s32 degrees)
{
    zdStep0f_vs3(zoid, (f32)((2.0 * 3.1415926 * (f32)degrees) / 360.0));
}

f32 zdGoYA_vs3(ZoidState *zoid, f32 angle, f32 distance)
{
    if (!zoid || !zoid->joint) return 0.0f;
    if (distance == 0.0f) {
        if (zoid->ground_polygon == GROUND_POLYGON_NONE) return 0.0f;
        Vec3 normal;
        f32 mtx[3][4];
        Vec3 *ground = &grdcNormal[grdcPolygon[zoid->ground_polygon].normal_index];
        PSMTXRotRad(mtx, 'Y', -zoid->heading - angle);
        PSMTXMultVecSR(mtx, ground, &normal);
        return -atan2f(normal.z, normal.y);
    }
    f32 target[3] = {zoid->position[0], zoid->position[1], zoid->position[2]};
    f32 origin_y = zoid->position[1];
    if (zoid_vs3(zoid)->flight_mode_170 == 0)
        target[1] = origin_y = zoid->ground_height;
    target[0] += distance * sinf(angle + zoid->heading);
    target[2] += distance * cosf(angle + zoid->heading);
    u16 selector;
    target[1] = zdColPosY(target, &selector);
    return atan2f(target[1] - origin_y, distance);
}

static void jobjTrans_vs3(HSD_JObj *joint, const f32 *delta)
{
    if (!joint) return;
    for (s32 i = 0; i < 3; ++i) joint->matrix[i][3] += delta[i];
    for (HSD_JObj *child = joint->child; child; child = child->next)
        jobjTrans_vs3(child, delta);
}

static void jobjTransT_vs3(HSD_JObj *joint, const f32 *position)
{
    f32 delta[3];
    for (s32 i = 0; i < 3; ++i) delta[i] = position[i] - joint->matrix[i][3];
    joint->translation.x = position[0];
    joint->translation.y = position[1];
    joint->translation.z = position[2];
    jobjTrans_vs3(joint, delta);
}

void zdSetXYZ2_vs3(ZoidState *zoid)
{
    f32 position[3] = { zoid->position[0], zoid->position[1] + zoid->height_offset, zoid->position[2] };
    jobjTransT_vs3(zoid->joint, position);
}

void zdGroundCoPolyClear_vs3(ZoidState *zoid, u8 *co)
{
    CoObjPolyV2 *object = (CoObjPolyV2 *)co;
    if (!zoid || !object->joint) return;
    object->ground_polygon_index = 0xffff;
    object->field_1C = object->object_contact;
    object->object_contact = 0;
    object->ground_contact = 0;
    // VS3: unsure: preserve the extra contact countdown in the BL padding slot.
    s32 *timer = (s32 *)object->reserved_20;
    if (*timer) --*timer;
}

s32 zdGrdCoPo00_vs3(CoObj *object, GroundPolygon *polygon)
{
    Vec3 local[6];
    if (!object) return 0;
    s32 count = polygon->vertex_count;
    for (s32 i = 0; i < count; ++i)
        PSMTXMultVec(((CoObjInvV2 *)object)->inverse, &grdcVtx[polygon->vertices[i]], &local[i]);
    return sCubeInPoly(count, local);
}

f32 zdCoGrdRot_vs3(ZoidState *zoid, CoObj *object, Vec3 *direction, s32 count)
{
    if (!object || !object->joint) return 0.0f;
    HSD_JObj *center = zoid->joint->child;
    f32 x = object->joint->matrix[0][3] - center->matrix[0][3];
    f32 z = object->joint->matrix[2][3] - center->matrix[2][3];
    f32 new_x = x + (f32)count * direction->x;
    f32 new_z = z + (f32)count * direction->z;
    if ((x == 0.0f && z == 0.0f) || (x == new_x && z == new_z)) return 0.0f;
    f32 angle = (f32)((double)(atan2f(new_x, new_z) - atan2f(x, z)) / 60.0);
    angLimit(&angle);
    return angle;
}

s32 zdGroundCoPoly_vs3(ZoidState *zoid, CoObj *object, s16 index, GroundPolygon *polygon,
                               s32 mode, Vec3 *movement, s32 *count, f32 weight)
{
    if (!object->joint) return 0;
    Vec3 *normal = &grdcNormal[polygon->normal_index];
    bool regular = !(zoid->action > 0x0c && zoid->action < 0x12) &&
                   !(zoid->field_1360 && zoid->weapon_mount == 19);
    if (mode == 2 || mode == 3) {
        Vec3 start, end;
        for (s32 i = 0; i < 3; ++i) {
            (&start.x)[i] = zoid->joint->child->matrix[i][3];
            (&end.x)[i] = object->joint->matrix[i][3];
        }
        // VS III starts this sweep at the terrain probe's Y, not the root's Y.
        // On a floor plane the latter can produce a spurious fraction-0 hit.
        if (zoid->field_1A7C) start.y = zoid->field_1A7C->matrix[1][3];
        GroundMask mask = {{0x1f, 0, 0, 0}};
        if (sColPt00(&start, &end, polygon, &mask) != 10000.0f) {
            s32 distance = (s32)(regular ? weight * 0.25 : weight / 10.0);
            for (s32 i = 0; i < 3; ++i)
                if (i != 1 || mode != 3) (&movement->x)[i] += (f32)distance * (&normal->x)[i];
            ++*count;
            object->ground_polygon_index = index;
            object->ground_contact |= 1;
            zoid->grounded = 1;
        }
    }
    if (!zdGrdCoPo00(object, polygon)) return 0;
    object->ground_polygon_index = index;
    object->ground_contact |= 1;
    if (!mode) return 1;
    zoid->grounded = 1;
    s32 k;
    for (k = 0; k < 40; ++k) {
        for (s32 i = 0; i < 3; ++i) {
            if (object->base_joint) object->base_joint->matrix[i][3] += 0.2f * (&normal->x)[i];
            object->joint->matrix[i][3] += 0.2f * (&normal->x)[i];
        }
        PSMTXInverse(object->joint->matrix, object->inverse);
        if (!zdGrdCoPo00(object, polygon)) break;
    }
    if (object->base_joint) {
        sGlobal2Local(object->base_joint);
        HSD_JObjSetScaleX(object->base_joint, 1.0f);
        HSD_JObjSetScaleY(object->base_joint, 1.0f);
        HSD_JObjSetScaleZ(object->base_joint, 1.0f);
    }
    if (k) zoid->field_1C8C += zdCoGrdRot(zoid, object, normal, 1);
    if (!zoid->ground_turn && k) {
        f32 rate = mode < 2 ? 0.002f : 0.14f;
        for (s32 i = 0; i < 3; ++i)
            if (i != 1 || mode != 3)
                (&movement->x)[i] += weight * ((f32)k * rate * (&normal->x)[i] * 0.5f);
        ++*count;
        if (mode > 1) {
            for (s32 i = 0; i < 3; ++i)
                if (i != 1)
                    (&movement->x)[i] -= (f32)(0.1 * (f32)((f32)(0.3 *
                        (zoid->joint->child->matrix[i][3] - zoid->pose->child->matrix[i][3])) * (double)weight));
            ++*count;
        }
    }
    return 1;
}

s32 zdGroundPoly_vs3(ZoidState *zoid, s16 index, GroundPolygon *polygon, Vec3 *movement, s32 *count, s32 mode)
{
    s32 *data = (s32 *)zoid->anim_data;
    s32 limit = zoid_vs3(zoid)->field_1c14 ? 1 : 3;
    if (!zdGroundCoPoly_vs3(zoid, (CoObj *)zoid->body_coobj, index, polygon, 0, movement, count, 1.0f)) return 0;
    zdGroundCoPoly_vs3(zoid, (CoObj *)zoid->bust_coobj, index, polygon, data[2], movement, count, 3.0f);
    zdGroundCoPoly_vs3(zoid, (CoObj *)zoid->neck_coobj, index, polygon, data[1], movement, count, 2.0f);
    if (sCamNN != 4) {
        zdGroundCoPoly_vs3(zoid, (CoObj *)zoid->head_coobj, index, polygon, data[0], movement, count, 0.7f);
        for (s32 i = 0; i < 8; ++i)
            zdGroundCoPoly_vs3(zoid, (CoObj *)zoid->tail_coobjs[i], index, polygon, data[i+4], movement, count, 0.7f);
    }
    zdGroundCoPoly_vs3(zoid, (CoObj *)zoid->hip_coobj, index, polygon, data[3], movement, count, 2.0f);
    u8 *parts[] = {zoid->l_arm1_coobj, zoid->r_arm1_coobj, zoid->l_leg1_coobj, zoid->r_leg1_coobj,
                   zoid->l_arm2_coobj, zoid->r_arm2_coobj, zoid->l_leg2_coobj, zoid->r_leg2_coobj};
    s32 slots[] = {14,16,18,20,15,17,19,21};
    for (s32 i = 0; i < 8; ++i) {
        s32 part_mode = data[slots[i]] < limit ? data[slots[i]] : limit;
        zdGroundCoPoly_vs3(zoid, (CoObj *)parts[i], index, polygon, part_mode, movement, count, i < 4 ? 1.0f : 0.7f);
    }
    zdGrBallMovePoly_vs3(zoid, (u16)index, movement, count, mode);
    f32 angle = zoid->field_1C8C;
    angLimit(&angle);
    if (angle < -0.008726646111111111) angle = -0.008726646192371845f;
    if (angle > 0.008726646111111111) angle = 0.008726646192371845f;
    zoid->field_1C8C = angle;
    return 1;
}

static void zdCgTblClear_vs3(ZoidState *zoid)
{
    (void)zoid;
    for (s32 i = 0; i < 0x2000; ++i) zdGroundSeen_vs3[i] = 0;
    zdGroundDuplicates_vs3 = 0;
}

static u32 zdCgTblChk2_vs3(ZoidState *zoid, u16 index)
{
    (void)zoid;
    u8 *seen = &zdGroundSeen_vs3[index >> 3];
    u8 bit = (u8)bitTBL[index & 7];
    u32 result = *seen & bit;
    *seen |= bit;
    return result;
}

static s32 addPolyList_vs3(s32 count, u16 *table, u16 **list)
{
    if (table && count < 100) {
        s32 i = 0;
        while (i < count && list[i] != table) ++i;
        if (i == count) list[count++] = table;
    }
    return count;
}

s32 zdGroundTBL_vs3(ZoidState *zoid, u16 *table, Vec3 *movement, s32 *count, s32 mode)
{
    s32 hit = 0;
    u16 index;
    while ((index = *table++) != 0xffff) {
        if (zdCgTblChk2_vs3(zoid, index)) {
            ++zdGroundDuplicates_vs3;
        } else {
            GroundPolygon *polygon = &grdcPolygon[index];
            if ((grdcMat[polygon->material].bits[0] & 0x17) &&
                zdGroundPoly_vs3(zoid, (s16)index, polygon, movement, count, mode))
                hit = 1;
        }
    }
    return hit;
}

s32 ZoidGround_vs3(ZoidState *zoid)
{
    u16 *list[101] = {};
    Vec3 points[9], point, transformed;
    Vec3 movement = {0, 0, 0};
    s32 hit_count = 0;
    f32 previous[3], current[3];
    s32 count = 0, hit = 0;
    if (!zoid || !zoid->anim_data || !zoid->slider_info) return 0;

    // VS3 runtime offsets map to named 64-bit ZoidState fields (see zoidmap.txt).
    zoid->field_1EAE = GROUND_POLYGON_NONE;
    if (!zoid->body_coobj || !*(HSD_JObj **)zoid->body_coobj) return 0;
    // Only actions 0x0d..0x11 use the melee collision position, not forward step 0x17.
    bool mode = zoid->action < 0x0d || zoid->action > 0x11;
    if (zoid->field_1360 && zoid->weapon_mount != -1) {
        s32 ring = zoid->weapon_mount == 19 ? 0 : zoid->weapon_mount + 1;
        if (((s8 *)zoid->slider_info)[ring * 0x10 + 8] == 1) return 0;
        mode = false;
    }
    zoid_vs3(zoid)->ground_flags_1eac = 0;
    PSMTXMultVecArray((*(HSD_JObj **)zoid->body_coobj)->matrix, CubeTBL, points, 9);
    zdCgTblClear_vs3(zoid);
    for (s32 i = 0; i < 9; ++i) count = addPolyList_vs3(count, sColPosTBL(&points[i]), list);
    HSD_JObj *extra[] = {
        *(HSD_JObj **)zoid->head_coobj, *(HSD_JObj **)zoid->neck_coobj,
        *(HSD_JObj **)zoid->bust_coobj, *(HSD_JObj **)zoid->hip_coobj, zoid->joint
    };
    for (s32 i = 0; i < 5; ++i)
        if (extra[i]) count = addPolyList_vs3(count, zdColPosTBL_vs3(extra[i]), list);
    for (s32 i = 0; i < 100; ++i) {
        point.x = 0.5f - (f32)(i % 10) * 0.1f; point.y = 0.0f;
        point.z = 0.5f - (f32)(i / 10) * 0.1f;
        PSMTXMultVecArray((*(HSD_JObj **)zoid->body_coobj)->matrix, &point, &transformed, 1);
        count = addPolyList_vs3(count, sColPosTBL(&transformed), list);
    }
    if (!count) return 0;
    ZoidCoObjMtxI(zoid);
    zoid->field_1C8C = 0.0f;
    for (s32 i = 0; i < count; ++i) {
        u16 *table = list[i];
        if (table && zdGroundTBL_vs3(zoid, table, &movement, &hit_count, mode)) hit = 1;
    }
    f32 speed = (f32)zoid->field_20C0;
    if (speed < 100.0f) speed = 100.0f;
    f32 scale = (zoid->action >= 0x22 && zoid->action <= 0x2b)
        ? (100.0f / speed) * (speed > 100.0f ? 0.3f : 1.0f) : 1.0f;
    if (mode) {
        for (s32 i = 0; i < 3; ++i) current[i] = zoid->position[i];
    } else {
        HSD_JObj *joint = zoid->joint->child;
        for (s32 i = 0; i < 3; ++i) current[i] = joint->matrix[i][3];
    }
    bool changed = false;
    if (hit_count > 0) {
        const Vec3 root = {current[0], current[1], current[2]};
        u16 floor_poly;
        f32 floor_y;
        const bool walking = mode && zdWalkingQuadruped_vs3(zoid) &&
            ((zdWalkableFloor_vs3(root, 1.75f, &floor_poly, &floor_y) &&
              zdWalkingOnFloor_vs3(zoid, floor_poly, floor_y)) ||
             zdWalkingAcrossSeam_vs3(zoid, zoid->ground_polygon, &floor_y));
        for (s32 i = 0; i < 3; ++i) {
            (&movement.x)[i] *= 10.0f / (f32)hit_count;
            current[i] += scale * (&movement.x)[i];
        }
        if (walking) {
            /* Keep the horizontal collision response. Its vertical component
               can push a grounded body above the ramp and trigger a fall. */
            const Vec3 moved = {current[0], floor_y, current[2]};
            u16 surface;
            f32 y;
            if (zdWalkableFloor_vs3(moved, 1.75f, &surface, &y) &&
                !(grdcMat[grdcPolygon[surface].material].bits[0] & 4))
                current[1] = y;
        }
        if (mode) for (s32 i = 0; i < 3; ++i) zoid->position[i] = current[i];
        else for (s32 i = 0; i < 3; ++i) zoid->joint->child->matrix[i][3] = current[i];
        if (!zoid_vs3(zoid)->timer_1ccc) {
            for (s32 i = 0; i < 3; ++i) zoid_vs3(zoid)->anti_vector_1cc0[i] = scale * (&movement.x)[i];
            zoid_vs3(zoid)->timer_1ccc = 30;
        }
        changed = true;
    }
    u16 selector;
    zdColPosY(current, &selector);
    if (selector == 0xffff) {
        for (s32 i = 0; i < 3; ++i) {
            if (mode) zoid->position[i] = current[i] = zoid->field_1C24[i];
            else {
                zoid->joint->child->matrix[i][3] = current[i] = ((ZoidAnimRyV2 *)zoid)->child_matrix[i][3];
            }
        }
        changed = true;
    }
    if (changed) {
        if (mode) zdSetXYZ2_vs3(zoid);
        else {
            sGlobal2Local(zoid->joint->child);
            HSD_JObjSetMtxDirtySub(zoid->joint->child);
        }
    }
    if (sCamNN == 4) zoid->field_1C8C = 0.0f;
    if (zoid->field_1C8C != 0.0f) {
        // VS3 +0x1c7c maps to BL +0x1bc0, ZoidState::heading.
        zoid->heading += zoid->field_1C8C;
        zdSetXYZ(zoid);
    }
    sMakeMatrix(zoid->joint);
    if (zoid->field_1A7C) {
        for (s32 i = 0; i < 3; ++i) {
            current[i] = zoid->field_1A7C->matrix[i][3];
            previous[i] = zoid->field_1A80[i];
        }
        zoid->field_1A98 = 0;
        GroundMask mask = {{0x17, 0, 0, 0}};
        f32 sweep = sColPt((Vec3 *)previous, (Vec3 *)current, &mask);
        if (sweep != lit_4347[0]) {
            sLinier3d(previous, current, sweep);
            zoid->field_1A98 = 1;
            zoid->field_1C90[0] = zoid->field_1C90[1] = zoid->field_1C90[2] = 0.0f;
        }
    }
    return hit;
}

#undef Zoid
}
#endif
