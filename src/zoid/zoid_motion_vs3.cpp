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

/* VS III motion code split out of zoid.cpp (see docs/CODE-LAYOUT.md). */
#include "ground_collision.h"

#define DEG(x) (2.0 * (3.1415926 * (x)) / 360.0)

typedef struct PartDat3 {
    u8 pad_0000[0x78];
    s16 hit_a;
    u8 pad_007A[0xE0 - 0x7A];
    s16 hit_b;
    u8 pad_00E2[0x124 - 0xE2];
} PartDat3;
typedef struct WpInv3 {
    HSD_JObj *joint;
    f32 inverse[3][4];
    u8 pad_34[4];
    u8 zp_gap_end[0x4];
} WpInv3;
typedef struct Weapon3 {
    s32 active;
    u8 pad_04[8];
    s32 type;
    u8 pad_10[0x48];
    __UINTPTR_TYPE__ scope;
    ZoidState *owner;
    u8 pad_3C[8];
    HSD_JObj *barrels[0xC];
    u8 pad_00D0[0x108];
    WpInv3 inverses[0xC];
    u8 pad_3E4[0x14];
    s32 bullet_kind;
    u8 pad_3FC[8];
    s16 drain;
    u8 pad_406[0x466];
} Weapon3;
typedef char Weapon3SizeCheck[sizeof(Weapon3) == 0x960 ? 1 : -1];

extern f32 zdGetBasePoly(ZoidState *zoid, f32 *point);
extern f32 zdColPosY(f32 *point, u16 *selector);
extern void sLinier3d(f32 *current, f32 *target, f32 fraction);
extern void sLinear1D(f32 *value, f32 target, f32 step);
extern void chkDeep(FootJoint *foot, s32 *found, f32 *minimum);
extern void chkDeepCo(void *coobj, s32 *found, f32 *depth);
extern f32 sLenPoint3dR(f32 *point);
extern void zdSetXYZ(ZoidState *zoid);
extern void calcBaseF(ZoidState *zoid);
extern void calcBaseB(ZoidState *zoid);
extern void ik3d(ZoidState *zoid, FootJoint *foot);
extern void sMakeMatrix(HSD_JObj *joint);
extern void sGlobal2Local(HSD_JObj *joint);
extern void HSD_JObjSetMtxDirtySub(HSD_JObj *joint);
extern f32 *grdcGetNormal(u16 selector);
extern f32 beSide(f32 value, f32 target, f32 step);
extern s32 bitTBL[];
extern s32 gameStartF;
extern s32 gametime;
extern s32 ZoidZdCoObj(ZoidState *zoid, ZoidState *other);
extern f32 zdCoCoMinR(ZoidState *zoid, ZoidState *other);
extern s32 zdAtkZdZdDmgHp(ZoidState *zoid);
extern s32 ZoidZdCoAtack(void *attack, ZoidState *zoid, s32 effect, s32 damage);
extern void ZoidCoAtackDmg(ZoidState *zoid, void *attack, ZoidState *target, s32 hit);
extern s32 ZoidWpCoAtk(void *attack, ZoidState *zoid, s32 a, s32 b);
extern void ZoidCoWpAtackDmg(Weapon3 *weapon, void *inverse, ZoidState *zoid);
extern void ZoidCopyAnim(ZoidState *zoid);

extern PartDat3 Tea_partsdat[];
extern Weapon3 sWeapon[100];

#include "zoid_vs3_internal.h"

#ifdef ZOIDS_PORT64
extern "C++" void ik3dF_vs3(ZoidState *zoid, FootJoint *foot);
/* A small gap under the center is safe only when the stance still spans real
   floor. The probes use the joint XZ positions, independent of paw lift. */
static bool zdWalkablePlane_vs3(u16 poly)
{
    if (!grdcCol || poly >= grdcPn) return false;
    const GroundPolygon &surface = grdcPolygon[poly];
    return surface.normal_index < grdcNn && surface.material < grdcMn &&
        grdcNormal[surface.normal_index].y >= 0.5f && !(grdcMat[surface.material].bits[0] & 4);
}

static bool zdStanceSpansFloor_vs3(ZoidState *zoid, u16 poly)
{
    unsigned support = 0;
    for (unsigned i = 0; i < 4; ++i) {
        const HSD_JObj *foot = zoid->feet[i].joint;
        if (!foot) continue;
        Vec3 sample = {foot->matrix[0][3], 0.0f, foot->matrix[2][3]};
        sample.y = sColGetPolyY(poly, &sample);
        u16 surface;
        f32 y;
        if (zdWalkableFloor_vs3(sample, 1.75f, &surface, &y) && zdWalkablePlane_vs3(surface))
            support |= 1u << i;
    }
    return (support & 3u) && (support & 12u);
}

/* The walk-to-attack transition changes action before the next contact
   pass. A turning stride can leave every paw off the floor for that pass.
   Reconfirm support directly under the root, without the walking seam or
   step-up allowances that would let an attack start over a drop. */
bool zdMeleeOnFloor_vs3(ZoidState *zoid, bool was_grounded)
{
    if (zoid->action < 13 || zoid->action > 22 || zoid->jump_phase ||
        zoid->death_pending || zoid_vs3(zoid)->flight_mode_170)
        return false;
    const bool starting = zoid->action == 13 && zoid->action_phase == 0 && was_grounded;
    // During the turn the animation is paused until a landing is reported.
    // The paused pose itself may keep all four feet above a flat floor.
    const bool landing = (zoid->action_phase == 0x11 || zoid->action_phase == 0x12 ||
                          zoid->action_phase == 0x31) && zoid->displacement[1] <= 0.0f;
    if (!starting && !landing) return false;
    const Vec3 root = {zoid->position[0], zoid->position[1], zoid->position[2]};
    u16 poly;
    f32 floor;
    return zdWalkableFloor_vs3(root, 0.25f, &poly, &floor) && zdWalkablePlane_vs3(poly);
}

bool zdWalkingOnFloor_vs3(ZoidState *zoid, u16 poly, f32 floor)
{
    if (!zdWalkingQuadruped_vs3(zoid) || !zdWalkablePlane_vs3(poly))
        return false;

    const f32 gap = absf(zoid->position[1] - floor);
    return gap <= 0.25f || (gap <= 1.75f && zdStanceSpansFloor_vs3(zoid, poly));
}

bool zdWalkingAcrossSeam_vs3(ZoidState *zoid, u16 previous, f32 *floor)
{
    if (!zdWalkingQuadruped_vs3(zoid) || !zdWalkablePlane_vs3(previous))
        return false;

    Vec3 root = {zoid->position[0], zoid->position[1], zoid->position[2]};
    const f32 y = sColGetPolyY(previous, &root);
    if (absf(root.y - y) > 1.75f || !zdStanceSpansFloor_vs3(zoid, previous))
        return false;

    *floor = y;
    return true;
}

bool zdCanLandQuadruped_vs3(ZoidState *zoid)
{
    if (zoid->position[1] <= zoid->ground_height + 1.75f)
        return true;

    const Vec3 root = {zoid->position[0], zoid->position[1], zoid->position[2]};
    u16 surface;
    f32 floor;
    return zdWalkableFloor_vs3(root, 1.75f, &surface, &floor);
}

void ZoidPutXZ_vs3(ZoidState *zoid)
{
    u16 poly;
    HSD_JObj *joint;
    f32 rx;
    f32 rz;
    s32 lifted;
    f32 dead;
    f32 deep;
    s32 found;
    f32 cur[3];
    f32 prev[3];
    f32 back[3];
    f32 top[3];
    f32 test[3];
    f32 pos[3];
    u16 selector;
    Vec3 *normal;
    u8 unused0[20];
    s32 landed;
    u8 *slider;
    s32 count;
    f32 rate;
    f32 low;
    f32 diff;
    f32 dx;
    f32 add;
    f32 add2;
    f32 sum;
    f32 limit;
    f32 y;
    f32 len;
    f32 hit;
    f32 frac;
    f32 probe;
    s32 mode;
    u8 *control;
    HSD_JObj *jobj;
    GroundPolygon *polygon;
    s32 any;
    u8 unused1[16];
    s32 supported;
    s32 all_supported;
    s32 any2;
    s32 i;
    s32 j;
    s32 m;
    s32 k;
    s32 n;

    landed = 0;
    joint = zoid->joint;
    lifted = 0;
    if (zoid == (void *)0)
        return;
    if (zoid->joint == (void *)0)
        return;
    control = (u8 *)zoid->anim_data;
    if (control == 0)
        return;
    slider = (u8 *)zoid->slider_info;
    if (slider == 0)
        return;
    rate = DEG((f32)((f32) * (u16 *)(slider + 0x706) / lit_1886[0]));
    limit = DEG((f32) * (u16 *)(slider + 0x708));
    mode = zoid->current_animation;
    dead = 2.0 + 2.0f * zoid->senter_translation_y;
    if (mode == 2)
        mode = 1;
    const u16 previous_ground = zoid->ground_polygon;
    y = zdGetBasePoly(zoid, zoid->position);
    poly = zoid->ground_polygon;
    // VS3: unsure: the stage-side ground query must populate ground_object_1eb8.
    if (poly == GROUND_POLYGON_NONE && zoid_vs3(zoid)->ground_object_1eb8 != -1)
        y = zoid->position[1] - 100.0f;

    bool walking_support = zdWalkingOnFloor_vs3(zoid, poly, y);
    if (!walking_support && (!zdWalkablePlane_vs3(poly) || absf(zoid->position[1] - y) > 1.75f) &&
        zdWalkingAcrossSeam_vs3(zoid, previous_ground, &y)) {
        walking_support = true;
        zoid->ground_polygon = poly = previous_ground;
    }
    zoid->ground_height = y;
    jobj = zoid->field_1A7C;
    if (jobj != 0) {
        for (j = 0; j < 3; j++)
            pos[j] = jobj->matrix[j][3];
        probe = zdColPosY(pos, &selector);
#ifdef ZOIDS_PORT64
        /* a u16 never equals -1: with no ground below, the GameCube read grdcPolygon[0xFFFF]
           (out of the array, harmless there; normal is not used) */
        if (selector != GROUND_POLYGON_NONE)
#else
        if (selector != -1)
#endif
            polygon = &grdcPolygon[selector];
        else
            polygon = 0;
        if (polygon != 0)
            normal = &grdcNormal[polygon->normal_index];
        else
            normal = 0;
        rx = probe - jobj->matrix[1][3];
        if (rx > 1.0f)
            rx = 0.0f;
        if (rx > 0.0f) {
            if (zoid->death_pending != 0 && rx > 0.025)
                rx = 0.025f;
            if (zoid->action > 12 && zoid->action < 18)
                zoid->position[1] += rx;
            else if (zoid->joint->child)
                zoid->joint->child->translation.y += rx;
        }
    }
    diff = y - zoid->position[1];
    if (!walking_support && diff < zoid->field_19FC - 0.2) {
        lifted = 1;
        diff = zoid->field_19FC - 0.2;
        y = zoid->position[1] + diff;
    }
    low = y;
    if (*(s32 *)(control + 0xF8) != 0 || zoid_vs3(zoid)->flight_mode_170 != 0) {
        any = 0;
        if (*(s32 *)(control + 0xF8) == 2) {
            if (mode == 4 || mode == 5 || mode == 6)
                any = 1;
        } else {
            any = 1;
        }
        if (any) {
            zoid->height_offset = 0.0f;
            landed = 1;
            if (zoid->position[1] < y)
                zoid->position[1] = y;
        }
    }
    if (*(s32 *)(control + 0x108) == 1 && (mode == 5 || mode == 6)) {
        zoid->field_1C34 = 1;
        f32 altitude = zoid->position[1] - zoid->ground_height;
        sLinear1D(&zoid->height_offset, 0.0f, 0.1f);
        lifted = altitude > 1.0f;
        if (lifted) {
            zoid->field_1C34 = 0;
            zoid->field_1BFC = *(s32 *)(control + 0xE4) + 10;
        } else {
            zoid->field_1BFC = 0;
            sLinear1D(&zoid->position[1], y, 0.1f);
        }
        if (altitude <= 0.5) zoid->position[1] = y;
    }
    if (zoid->field_1C34 == 0) {
        found = 0;
        deep = 100.0f;
        sum = 0.0f;
        count = 0;
        supported = 0;
        all_supported = 1;
        if (landed == 0) {
            if (*(s32 *)(control + 0xF4) != 2) {
                if (zoid->feet[0].joint != 0) {
                    chkDeep(&zoid->feet[0], &found, &deep);
                    if (low > zoid->feet[0].ground)
                        low = zoid->feet[0].ground;
                    count++;
                    sum += zoid->feet[0].ground;
                    if (!(zoid->feet[0].flags & FOOT_FLAG_SUPPORTED))
                        all_supported = 0;
                    else
                        supported++;
                }
                if (zoid->feet[1].joint != 0) {
                    chkDeep(&zoid->feet[1], &found, &deep);
                    if (low > zoid->feet[1].ground)
                        low = zoid->feet[1].ground;
                    count++;
                    sum += zoid->feet[1].ground;
                    if (!(zoid->feet[1].flags & FOOT_FLAG_SUPPORTED))
                        all_supported = 0;
                    else
                        supported++;
                }
            }
            if (zoid->feet[2].joint != 0) {
                chkDeep(&zoid->feet[2], &found, &deep);
                if (low > zoid->feet[2].ground)
                    low = zoid->feet[2].ground;
                count++;
                sum += zoid->feet[2].ground;
                if (!(zoid->feet[2].flags & FOOT_FLAG_SUPPORTED))
                    all_supported = 0;
                else
                    supported++;
            }
            if (zoid->feet[3].joint != 0) {
                chkDeep(&zoid->feet[3], &found, &deep);
                if (low > zoid->feet[3].ground)
                    low = zoid->feet[3].ground;
                count++;
                sum += zoid->feet[3].ground;
                if (!(zoid->feet[3].flags & FOOT_FLAG_SUPPORTED))
                    all_supported = 0;
                else
                    supported++;
            }
            if (zoid->feet[2].joint != 0 && zoid->feet[3].joint != 0) {
                if (zoid->feet[2].depth < 0.0f && zoid->feet[3].depth < 0.0f)
                    found = 0;
            }
            if (count < 1) {
                (void)0;
            } else {
                sum = sum / count;
            }
            if (*(s32 *)(control + 0x104)) {
                (void)0;
            }
            add = 0.0002f;
            any2 = 0;
            if (all_supported == 0) {
                if (found == 0 || !(deep > 0.2))
                    any2 = 1;
            }
            if (zoid->feet[3].joint != 0 && !(zoid->feet[3].flags & FOOT_FLAG_CONTACT))
                any2 = 1;
            if (zoid->feet[2].joint != 0 && !(zoid->feet[2].flags & FOOT_FLAG_CONTACT))
                any2 = 1;
            if (any2) {
                if (zoid->height_offset_speed >= 0.0f)
                    zoid->height_offset_speed = 0.0f;
                if (mode == 4 || mode == 5)
                    add *= 0.1;
                zoid->height_offset_speed -= add;
                if (count - supported >= 2)
                    zoid->height_offset_speed -= add;
            }
            if (zoid->height_offset_speed > lit_1423[0])
                zoid->height_offset_speed = 0.01f;
            if (zoid->height_offset_speed < -0.01)
                zoid->height_offset_speed = -0.01f;
            zoid->height_offset += zoid->height_offset_speed;
        }
        if (supported < 2 && *(s32 *)(control + 0xF4) == 4) found = 0;
        if (found != 0) {
            add2 = 0.0f;
            if (deep > lit_1423[0])
                add2 = 0.0001f;
            if (deep > 0.1)
                add2 = 0.02f;
            if (deep > 0.7)
                add2 = 0.01f;
            if (deep > 1.0f)
                add2 = 0.1f;
            if (zoid->field_1DD4 != 0)
                add2 = deep / 10.0;
            if (zoid_vs3(zoid)->step_timer_1dd8 != 0)
                add2 = deep / 20.0;
            zoid->height_offset += add2;
            if (deep - add2 <= 0.0f) zoid->height_offset += deep - add2;
            zoid->height_offset_speed = 0.0f;
        }
        found = 0;
        deep = 0.0f;
        chkDeepCo(zoid->bust_coobj, &found, &deep);
        if (slider[0x70B] & 4) {
            chkDeepCo(zoid->hip_coobj, &found, &deep);
            chkDeepCo(zoid->neck_coobj, &found, &deep);
        }
        if (found != 0 && (slider[0x70B] & 4))
            zoid->height_offset += deep;
        if (zoid->field_1DD4 != 0)
            zoid->field_1DD4--;
        if (zoid_vs3(zoid)->step_timer_1dd8 != 0)
            zoid_vs3(zoid)->step_timer_1dd8--; 
        if (mode > 3 && landed != 0)
            supported = 1;
        if ((supported == 0 && !walking_support) || lifted != 0) {
            zoid->field_1BFC++;
            if (zoid_vs3(zoid)->flight_mode_170 != 0) zoid->field_1BFC = 0;
            if (zoid->field_1360 != 0)
                zoid->field_1BFC = 0;
            if ((slider[0x70F] & 4) && *(u32 *)(zoid->bust_coobj + CO_OFF(0x18)) != 0)
                zoid->field_1BFC = 0;
            if ((slider[0x70F] & 8) && *(u32 *)(zoid->hip_coobj + CO_OFF(0x18)) != 0)
                zoid->field_1BFC = 0;
            if (zoid->field_1BFC > *(s32 *)(control + 0xE4) && zoid->field_1BE4 == 0
                && zoid_vs3(zoid)->flight_mode_170 == 0 && *(s32 *)(control + 0xF8) == 0 && zoid->action != 2 && zoid->action != 1) {
                zoid->action = 1;
                zoid->jump_phase = 32;
                zoid->velocity[0] = 0.0f;
                zoid->velocity[1] = -0.001f;
                zoid->velocity[2] = 0.0f;
                zoid->field_1BFC = 0;
                zoid->action = 2;
                if (0.0f == zoid->displacement[1])
                    zoid->displacement[1] = -0.001f;
                len = sLenPoint3dR(zoid->displacement);
                if (len > 0.7) {
                    for (n = 0; n < 3; n++)
                        zoid->displacement[n] *= 0.7 / len;
                }
                return;
            }
        } else {
            zoid->field_1BFC = 0;
        }
        if (zoid->height_offset < low - y - 2.0f)
            zoid->height_offset = low - y - 2.0f;
        zoid->position[1] = y;
    }
    if (zoid->position[1] > zoid->ground_height && zoid->height_offset < 0.0f) {
        y = zoid->position[1];
        dx = y - zoid->ground_height;
        if (dx > -zoid->height_offset) {
            y += zoid->height_offset;
            zoid->height_offset = 0.0f;
        } else {
            y = zoid->ground_height;
            zoid->height_offset += dx;
        }
        zoid->position[1] = y;
    }
    rx = 0.0f;
    rz = 0.0f;
    if (poly != GROUND_POLYGON_NONE)
        sColGetRxRz(&grdcNormal[grdcPolygon[poly].normal_index], zoid->heading, &rx, &rz);
    if (rx > limit)
        rx = limit;
    if (rz > limit)
        rz = limit;
    if (rx < -limit)
        rx = -limit;
    if (rz < -limit)
        rz = -limit;
    if (*(s32 *)(control + 0xF8) == 1) {
        if (zoid->position[1] > 2.0f + zoid->ground_height) {
            rx = 0.0f;
            rz = 0.0f;
        }
    }
    sLinear1D(&zoid->ground_rx, rx, rate);
    sLinear1D(&zoid->ground_rz, rz, rate);
    zdSetXYZ(zoid);
    calcBaseF(zoid);
    calcBaseB(zoid);
    zdSetXYZ(zoid);
    sMakeMatrix(zoid->joint);
    zoid->ground_normal_count = 0;
    for (m = 0; m < 3; m++)
        zoid->ground_normal_sum[m] = 0.0f;
    if (*(s32 *)(control + 0xF4) != 2) {
        ik3d(zoid, &zoid->feet[0]);
        ik3d(zoid, &zoid->feet[1]);
        if (zoid->field_1360 != 0 && zoid->weapon_mount != -1) {
            s32 next = zoid->weapon_mount == 19 ? 0 : zoid->weapon_mount + 1;
            if (slider[next * 0x10 + 8] == 1 && (slider[0x70b] & 0x10)) {
                ik3dF_vs3(zoid, &zoid->feet[0]);
                ik3dF_vs3(zoid, &zoid->feet[1]);
            }
        }
    }
    ik3d(zoid, &zoid->feet[2]);
    ik3d(zoid, &zoid->feet[3]);
    if (zoid_vs3(zoid)->flags_1c04 & 1) {
        ik3dF_vs3(zoid, &zoid->feet[2]);
        ik3dF_vs3(zoid, &zoid->feet[3]);
        zoid_vs3(zoid)->flags_1c04 &= ~1u;
    }
    if (zoid->field_1BFC < 0)
        zoid->field_1BFC = 0;
    (void)sum;
    (void)sum;
    (void)y;
}



extern u64 Zoid[16 * sizeof(ZoidState) / sizeof(u64)];
#define Zoid ((ZoidState *)Zoid)
extern f32 *grdObjGetPt_vs3(s32 index);
extern f32 sLenPoint3d(f32 *first, f32 *second);
void ZoidZdAll_vs3(void)
{
    s32 team;
    s32 attack_index;
    s32 type;
    s32 damage;
    s32 attack_effect;
    s32 weapon_b;
    s32 weapon_a;
    s32 i;
    ZoidState *other2;
    HSD_JObj *ajoint;
    s32 k2;
    s32 hit;
    Weapon3 *weapon;
    ZoidState *other;
    ZoidState *zoid;
    ZoidAttackObject *attack;
    s32 j;
    HSD_JObj *jobj;
    s32 k;
    f32 ratio;
    f32 range;

    for (i = 0; i < 16; i++) {
        zoid = &Zoid[i];
        hit = 0;
        if (zoid->joint == (void *)0) {
            continue;
        }
        attack_index = -1;
        type = zoid->type;
        if (zoid->action >= 13 && zoid->action <= 22) {
            attack_index = zoid->action - 13;
        }
        if (zoid->jump_phase != 0 && zoid->jump_attack_phase != 0) {
            attack_index = 5;
        }
        if (attack_index != -1) {
            attack_effect = Tea_zoiddat[type].attack_hit_effects[attack_index];
        } else {
            attack_effect = Tea_zoiddat[type].attack_hit_effects[11];
        }
        damage = zdAtkZdZdDmgHp(zoid);
        for (j = 0; j < 16; j++) {
            if (i == j || zoid->contact[j] == 0 || (other = &Zoid[j])->joint == (void *)0 || other->field_1E50 != 0) {
                continue;
            }
            for (k = 0; k < 10; k++) {
                attack = &zoid->attack_objects[k];
                (void)hit;
                (void)hit;
                if (attack == (void *)0 || (ajoint = attack->joint) == (void *)0) {
                    continue;
                }
                if ((s8)attack->touched[j] != 0) {
                    continue;
                }
                if (ajoint->scale.x <= 0.1 || ajoint->scale.y <= 0.1 || ajoint->scale.z <= 0.1) {
                    continue;
                }
                if (gameStartF != 0) {
                    continue;
                }
                if (gametime < 15) {
                    continue;
                }
                if (other->armor < 1) {
                    other->armor = 1;
                }
                if ((hit = ZoidZdCoAtack(attack, other, attack_effect,
                                             (s32)(10.0 * (f32)damage / (f32)other->armor)))) {
                    attack->touched[j] = 1;
                    ZoidCoAtackDmg(zoid, attack, other, hit);
                }
            }
            if (hit != 0) {
                break;
            }
        }
    }

    for (i = 0; i < 16; i++) {
        zoid = &Zoid[i];
        if (zoid->joint == (void *)0) {
            continue;
        }
        hit = 0;
        for (j = 0; j < 100; j++) {
            weapon = &sWeapon[j];
            (void)other;
            if (weapon->active == 0 || weapon->owner == zoid) {
                continue;
            }
            for (k = 0; k < 12; k++) {
                jobj = weapon->inverses[k].joint;
                weapon_a = Tea_partsdat[weapon->type].hit_b;
                weapon_b = Tea_partsdat[weapon->type].hit_a;
                if (jobj == (void *)0) {
                    continue;
                }
                if (HSD_JObjGetScaleX(jobj) < 0.1) {
                    continue;
                }
                if (HSD_JObjGetScaleY(jobj) < 0.1) {
                    continue;
                }
                if (HSD_JObjGetScaleZ(jobj) < 0.1) {
                    continue;
                }
                if (gameStartF != 0) {
                    continue;
                }
                if (gametime < 15) {
                    continue;
                }
                if ((hit = ZoidWpCoAtk(&weapon->inverses[k], zoid, weapon_a, weapon_b))) {
                    ZoidCoWpAtackDmg(weapon, &weapon->inverses[k], zoid);
                    break;
                }
            }
            if (hit != 0) {
                break;
            }
        }
    }

    for (i = 0; i < 16; i++) {
        zoid = &Zoid[i];
        if (zoid->joint != (void *)0) {
            zoid->field_1EB2 = zoid->field_1EB0;
            zoid->field_1EB0 = 0;
            zoid_vs3(zoid)->contact_flags_1eb4 = 0;
        }
    }
    for (i = 0; i < 16; i++) {
        zoid = &Zoid[i];
        if (zoid->joint == (void *)0) {
            continue;
        }
        for (j = i; j < 16; j++) {
            if (i == j || zoid->contact[j] == 0 || (other = &Zoid[j])->joint == (void *)0) {
                continue;
            }
            if (ZoidZdCoObj(zoid, other) == 0) {
                continue;
            }
            zdCoCoMinR(zoid, other);
            zoid->field_1EB0 |= bitTBL[j];
            other->field_1EB0 |= bitTBL[i];
            ZoidCopyAnim(zoid);
            ZoidCopyAnim(other);
            zoid->interpolation_remaining = 10;
            zoid->interpolation_duration = 15;
            other->interpolation_remaining = 10;
            other->interpolation_duration = 15;
        }
    }

    for (i = 0; i < 16; i++) {
        zoid = &Zoid[i];
        if (zoid->joint == (void *)0) {
            continue;
        }
        type = zoid->type;
        range = zoid->field_1EF8;
        for (j = 0; j < 16; j++) {
            zoid->target_visibility[j] = 0;
            if (i == j || (other = &Zoid[j])->joint == (void *)0) {
                continue;
            }
            if (zoid->slot == other->slot) {
                zoid->target_visibility[j] = 1;
            } else if (zoid->distances[j] <= range && other->stel_state != 2 && zoid->enemy_smoke_timer == 0) {
                zoid->target_visibility[j] = 1;
            }
        }
    }

    for (i = 0; i < 16; i++) {
        zoid = &Zoid[i];
        if (zoid->joint == (void *)0) {
            continue;
        }
        team = zoid->slot;
        if (zoid->enemy_smoke_timer != 0) {
            continue;
        }
        for (j = 0; j < 16; j++) {
            if (i == j || zoid->target_visibility[j] == 0) {
                continue;
            }
            for (k2 = 0; k2 < 16; k2++) {
                if (i != k2 && j != k2 && team == (other2 = &Zoid[k2])->slot) {
                    other2->target_visibility[j] = 1;
                    (void)other2;
                }
            }
        }
    }

    for (i = 0; i < 16; i++) {
        zoid = &Zoid[i];
        if (zoid->joint == (void *)0) {
            continue;
        }
        if (zoid->target_pending != 0) {
            if (zoid->target_visibility[zoid->target_slot] == 0) {
                zoid->target_pending = 0;
            }
            if (zoid->distances[zoid->target_slot] > zoid->search_range) {
                zoid->target_pending = 0;
            }
        }
        ZoidVs3Ext *ext = zoid_vs3(zoid);
        if (ext->b_1e87 != 0) {
            f32 *point = grdObjGetPt_vs3(ext->object_index_1e89);
            ext->object_position_1e90 = point;
            if (point == 0) {
                ext->b_1e87 = 0;
            } else {
                ext->object_distance_1e8c = sLenPoint3d(zoid->position, point);
                if (ext->object_distance_1e8c > zoid->search_range)
                    ext->b_1e87 = 0;
            }
        }
    }
    for (i = 0; i < 16; ++i) {
        zoid = &Zoid[i];
        if (zoid->joint != 0) {
            u16 polygon;
            zdColPosY(zoid->position, &polygon);
            // VS3: unsure: match the existing port's mapping of saved position 1ebc.
            if (polygon == 0xffff)
                for (j = 0; j < 3; ++j) zoid->position[j] = zoid->field_1C24[j];
        }
    }
}

static void zdDownSlide_vs3(u16 sel, double scale, s32 *count, f32 *move)
{
    f32 *normal = grdcGetNormal(sel);
    if (normal && normal[1] < 0.5) {
        ++*count;
        for (s32 i = 0; i < 3; ++i)
            move[i] += (f32)(scale * normal[i]);
    }
}

static f32 zdDownBody_vs3(ZoidState *zoid, CoObj *co, s32 *count, f32 *move)
{
    if (!zoid || !zoid->joint || !co || !co->joint || !co->base_joint)
        return 0.0f;
    Vec3 pos, delta, start, end;
    u16 sel;
    for (s32 i = 0; i < 3; ++i)
        (&pos.x)[i] = co->joint->matrix[i][3];
    f32 floor = zdColPosY(&pos.x, &sel);
    f32 depth = floor - (pos.y - co->minimum_scale);
    if (depth < -0.1) depth = -0.1f;
    if (depth > 0.1) depth = 0.1f;
    co->base_joint->matrix[1][3] += depth;
    if (co->base_joint->matrix[1][3] < floor)
        co->base_joint->matrix[1][3] = floor;
    zdDownSlide_vs3(sel, 0.02, count, move);
    sGlobal2Local(co->base_joint);
    HSD_JObjSetMtxDirtySub(co->base_joint);
    for (s32 i = 0; i < 3; ++i)
        (&delta.x)[i] = (&pos.x)[i] - zoid->position[i];
    f32 length = sLenPoint3dR(&delta.x);
    if (length != 0.0f && zoid->joint->child && zoid->field_1A7C) {
        for (s32 i = 0; i < 3; ++i) {
            (&end.x)[i] = (f32)(0.3 * (&delta.x)[i] + (&pos.x)[i]);
            (&start.x)[i] = zoid->joint->child->matrix[i][3];
        }
        end.y = start.y = zoid->field_1A7C->matrix[1][3];
        GroundMask mask = {{0x1f, 0, 0, 0}};
        if (sColPt(&start, &end, &mask) != 10000.0f) {
            ++*count;
            for (s32 i = 0; i < 3; ++i) {
                f32 push = (f32)(0.2 * (f32)(-(&delta.x)[i] / length));
                if (i == 1 && push < 0.0f) push = 0.0f;
                move[i] += push;
            }
        }
    }
    return depth;
}

static void zdDownBodyIK_vs3(ZoidState *zoid, FootJoint *foot, f32 offset, s32 *count, f32 *move)
{
    HSD_JObj *joint = foot->joint;
    if (!joint || !zoid || !zoid->joint) return;
    f32 pos[3]; u16 sel;
    for (s32 i = 0; i < 3; ++i) pos[i] = joint->matrix[i][3];
    f32 depth = zdColPosY(pos, &sel) - (pos[1] + offset);
    if (depth < -0.1) depth = -0.1f;
    if (depth > 0.1) depth = 0.1f;
    joint->matrix[1][3] += depth;
    sGlobal2Local(joint);
    HSD_JObjSetMtxDirtySub(joint);
    zdDownSlide_vs3(sel, 0.015, count, move);
}

void ZoidDownBody_vs3(ZoidState *zoid)
{
    if (!zoid || !zoid->joint || !zoid->slider_info || !zoid->death_pending) return;
    HSD_JObj *joint = ((CoObj *)zoid->hip_coobj)->joint;
    if (!joint) joint = zoid->buckle_joint;
    if (!joint) joint = zoid->camera_joint;
    if (!joint) joint = zoid->joint->child;
    if (!joint) joint = zoid->joint;
    s32 count = 0;
    f32 move[3] = {0, 0, 0};
    u16 sel;
    f32 y = zoid->position[1];
    f32 ground = zdColPosY(zoid->position, &sel);
    if (ground < y) {
        if (y - ground < 1.0f || zoid->launch_velocity[1] > 0.0f)
            zoid->launch_velocity[1] = 0.0f;
        zoid->launch_velocity[1] -= 0.025;
        zoid->position[1] += zoid->launch_velocity[1];
    }
    f32 *normal = grdcGetNormal(sel);
    if (!normal) normal = zoid->ground_normal;
    if (normal) {
        f32 mass = (f32)zoid->field_20C0;
        if (mass < 100.0f) mass = 100.0f;
        zoid->position[0] += (f32)(0.01 * normal[0] * (100.0 / mass));
        zoid->position[2] += (f32)(0.01 * normal[2] * (100.0 / mass));
    }
    f32 sum = 0.0f;
    sum += zdDownBody_vs3(zoid, (CoObj *)zoid->head_coobj, &count, move);
    sum += zdDownBody_vs3(zoid, (CoObj *)zoid->neck_coobj, &count, move);
    sum += zdDownBody_vs3(zoid, (CoObj *)zoid->hip_coobj, &count, move);
    sum += zdDownBody_vs3(zoid, (CoObj *)zoid->tail_coobjs[0], &count, move);
    sum += zdDownBody_vs3(zoid, (CoObj *)zoid->tail_coobjs[1], &count, move);
    for (s32 i = 0; i < 4; ++i)
        zdDownBodyIK_vs3(zoid, &zoid->feet[i], i < 2 ? 0.0f : zoid->feet[i].offset, &count, move);
    if (!zoid->death_started) zoid->position[1] += sum / 10.0f;
    if (count) for (s32 i = 0; i < 3; ++i) zoid->position[i] += move[i] / count;
    zdColPosY(zoid->position, &sel);
    if (sel == GROUND_POLYGON_NONE) {
        const f32 *safe = zoid_vs3(zoid)->safe_position_1ebc;
        for (s32 i = 0; i < 3; ++i) zoid->position[i] = safe[i];
    }
    zdSetXYZ(zoid);
    sMakeMatrix(zoid->joint);
    f32 cur[3];
    for (s32 i = 0; i < 3; ++i) cur[i] = joint->matrix[i][3];
    ground = zdColPosY(cur, 0);
    y = (f32)(ground - (cur[1] - 0.7));
    if (y > 0.0f) {
        zoid->height_offset += y;
        if (zoid->height_offset > 2.0f) zoid->height_offset = 2.0f;
    }
    if (((u8 *)zoid->slider_info)[0x70b] & 4)
        zoid->height_offset = beSide(zoid->height_offset, 0.0f, 0.075f);
    zdSetXYZ(zoid);
    sMakeMatrix(zoid->joint);
    if (zoid->joint->child && zoid->field_1A7C) {
        Vec3 oldpos, newpos, delta, start, end;
        // VS III +0x1e0c is the translation column saved by ZoidAllMove.
        for (s32 i = 0; i < 3; ++i) {
            (&oldpos.x)[i] = zoid->child_matrix[i][3];
            (&newpos.x)[i] = zoid->joint->child->matrix[i][3];
        }
        if (oldpos.x != newpos.x || oldpos.z != newpos.z || ground <= oldpos.y || newpos.y <= ground) {
            f32 dy = zoid->field_1A7C->matrix[1][3] - newpos.y;
            oldpos.y += dy; newpos.y += dy;
            for (s32 i = 0; i < 3; ++i) (&delta.x)[i] = (&newpos.x)[i] - (&oldpos.x)[i];
            f32 length = sLenPoint3dR(&delta.x);
            if (length != 0.0f) {
                const f64 reach = length < 0.7 ? 0.7f : length;
                for (s32 i = 0; i < 3; ++i) {
                    (&start.x)[i] = - (2.0f * (&delta.x)[i] - (&oldpos.x)[i]);
                    (&end.x)[i] = (f32)(reach * ((&delta.x)[i] / length) + (&newpos.x)[i]);
                }
                GroundMask mask = {{0x1f, 0, 0, 0}};
                if (sColPt(&start, &end, &mask) != 10000.0f) {
                    for (s32 i = 0; i < 3; ++i) zoid->position[i] -= (&delta.x)[i];
                    zdSetXYZ(zoid);
                    sMakeMatrix(zoid->joint);
                }
            }
        }
    }
}

#undef Zoid
#endif

}
