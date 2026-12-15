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

#include "missile.h"
#define ZOID_VS3_SHARED_HELPERS
#include "zoid_vs3_internal.h"
#undef ZOID_VS3_SHARED_HELPERS

typedef struct ZoidDataA {
    u8 reserved_000[0x34];
    u8 us_pad_0034[0x14];
    u8 reserved_000_us[0x6B2 - 0x34];
    s16 attack_ranges[12];
    s16 attack_angles_a[12];
    s16 attack_angles[12];
    u8 reserved_6FA[0x7E8 - 0x6FA];
} ZoidDataA;

extern s32 sWeaponGetAnim(s32 weapon);
extern void sWeaponLoopOFF(s32 weapon);
extern void sWeaponSetAnim(s32 weapon, s32 animation);
extern void sWeaponStopOFF(s32 weapon);
extern void zdWeaponFireVoice(ZoidState *zoid);
extern void sEffectSet(s32 type, s32 mode, f32 *position, HSD_JObj *source, struct ZoidState *zoid);
extern void zdWeaponSightClearAll(ZoidState *zoid);
extern "C++" s32 searchZoid1_vs3(ZoidState *zoid, s32 index);
extern f32 ZoidCalcAngle(ZoidState *zoid, Vec3 *target);
extern "C++" s32 hitCalcEasy_vs3(ZoidState *zoid, s32 damage);
extern void zdWeaponActLoop(ZoidState *zoid);
extern s32 zdWeaponNow(ZoidState *zoid);
extern void zdOptionLoop(ZoidState *zoid);
extern void zdSmokeRecv(ZoidState *zoid);
extern s32 grdObjAliveN(s32 index);
extern void zdLockOnOff(ZoidState *zoid);
extern u64 Zoid[16 * sizeof(ZoidState) / sizeof(u64)];

#define Zoid ((ZoidState *)Zoid)

void zdEffectMount_vs3(ZoidState *zoid, s32 mount, s32 effect)
{
    HSD_JObj *joint;
    s32 mode = 2;
    if (effect <= 0 || effect >= 0x88 || !zoid || !zoid->joint || mount >= 28)
        return;
    if (Tea_effectdat[effect].kind == EFFECT_KIND_ZOID) {
        mode = 3;
        mount = -1;
    }
    if (mount < 0) mount = -1;
    if (mount > 27) mount = 27;
    if (mount == 27) joint = zoid->joint->child;
    else if (mount == -1) joint = zoid->joint;
    else joint = zoid->weapon_slots[mount].joint;
    if (joint) sEffectSet(effect, mode, 0, joint, zoid);
}

void ZoidSearchNextTarget_vs3(ZoidState *zoid)
{
    if (!zoid || !zoid->joint || zoid->death_started) return;
    s32 index = zoid->target_slot;
    for (s32 i = 0; i < 16; ++i) {
        if (++index >= 16 || index < 0) index = 0;
        if (searchZoid1_vs3(zoid, index)) {
            zoid->target_slot = index;
            zoid->target_pending = 1;
            zdWeaponSightClearAll(zoid);
            return;
        }
    }
    zoid->target_pending = 0;
}

void zdLen_vs3(s32 a, s32 b)
{
    f32 distance = 0.0f, horizontal = 0.0f;
    if (a != b) {
        for (s32 k = 0; k < 3; ++k) {
            f32 diff = Zoid[a].joint->matrix[k][3] - Zoid[b].joint->matrix[k][3];
            f32 square = diff * diff;
            distance += square;
            if (k != 1) horizontal += square;
        }
        if (distance > 0.0f) distance = sjSqrtf(distance);
        if (horizontal > 0.0f) horizontal = sjSqrtf(horizontal);
    }
    Zoid[a].distances[b] = Zoid[b].distances[a] = distance;
    zoid_vs3(&Zoid[a])->horizontal_distances_1f48[b] = horizontal;
    zoid_vs3(&Zoid[b])->horizontal_distances_1f48[a] = horizontal;
}

void zdAtk_vs3(ZoidState *zoid)
{
    if (zoid == 0 || zoid->joint == 0) return;
    s32 attack = zoid->action >= 14 && zoid->action <= 22 ? zoid->action - 13 : 0;
    f32 range = ((ZoidDataA *)Tea_zoiddat)[zoid->type].attack_ranges[attack];
    f32 half_angle = (2.0 * 3.1415926 *
        (f32)((ZoidDataA *)Tea_zoiddat)[zoid->type].attack_angles[attack] / 360.0) * 0.5;
    for (s32 i = 0; i < 16; ++i) {
        ZoidState *target = &Zoid[i];
        zoid->attack_in_range[i] = 0;
        if (target->joint != 0 && target->death_started == 0 &&
            target->slot != zoid->slot && zoid->distances[i] <= range &&
            absf(zoid->position[1] - target->position[1]) <= 15.0) {
            f32 angle = ZoidCalcAngle(zoid, (Vec3 *)target->position);
            if (angle != 100.0f && absf(angle) <= half_angle)
                zoid->attack_in_range[i] = 1;
        }
    }
}

s32 hitCalc_vs3(ZoidState *attacker, s32 damage, ZoidState *zoid)
{
    if (attacker && zoid && attacker->joint && zoid->joint) {
        damage = hitCalcEasy_vs3(zoid, damage + attacker->melee_power_bonus - zoid->armor);
        if (damage < 10)
            damage = 10;
    }
    return damage;
}

s32 hitCalc2_vs3(ZoidState *attacker, s32 damage, ZoidState *target)
{
    if (attacker && target && attacker->joint && target->joint) {
        damage = hitCalcEasy_vs3(target, damage - target->armor);
        if (damage < 10)
            damage = 10;
    }
    return damage;
}

void zdWeaponActLoop_vs3(ZoidState *zoid)
{
    zdWeaponActLoop_impl(zoid, true);
}

bool zdWeaponMountReady_vs3(const ZoidState *zoid)
{
    const s32 selected = zoid->weapon_mount;
    if (selected < 0 || selected >= 20 || zoid->selected_weapon_mount != selected)
        return false;
    const WeaponMount &mount = zoid->weapon_mounts[selected];
    return mount.active && mount.state >= 2 && mount.state <= 5;
}

void zdWeaponFire1_vs3(ZoidState *zoid)
{
    if (!zoid || !zoid->joint) return;
    ZoidControlData *control = (ZoidControlData *)zoid->anim_data;
    if (!control || (!control->field_0100 && zoid->field_1DA0 != -1)) return;
    if (!zdWeaponMountReady_vs3(zoid)) return;
    s32 selected = zoid->weapon_mount;
    WeaponMount *mount = &zoid->weapon_mounts[selected];
    s32 input = control->field_0140[selected];
    if ((input == 3 || input == 4) &&
        (zoid->jump_phase || zoid->action == 0x1a || zoid->action == 0x19 ||
         zoid->action == 0x17 || zoid->action == 0x18)) return;
    s32 state = mount->state;
    if (state != 3) mount->state = 3;
    if (selected != WEAPON_MOUNT_SUPER_ATTACK) zdWeaponFireVoice(zoid);
    zoid->anim1_frames = 0;
    s32 first = selected, last = selected + 1;
    if (selected == WEAPON_MOUNT_SUPER_ATTACK && !zoid->mount_has_weapon[19]) {
        first = 0;
        last = 10;
    }
    for (s32 i = first; i < last; ++i) {
        WeaponMount *m = &zoid->weapon_mounts[i];
        if (!m->active || zoid->super_attack_input) continue;
        for (s32 j = 0; j < 4; ++j) {
            if (!m->entries[j].active) continue;
            s32 slot = m->entries[j].slot;
            // VS3: unsure: ignore out-of-range weapon slots instead of accessing adjacent fields.
            if (slot < 0 || slot >= (s32)(sizeof(zoid->weapon_slots) / sizeof(zoid->weapon_slots[0]))) continue;
            if (zoid->death_started) {
                sWeaponLoopOFF(zoid->weapon_slots[slot].weapon);
            } else if (sWeaponGetAnim(zoid->weapon_slots[slot].weapon) == 1) {
                sWeaponSetAnim(zoid->weapon_slots[slot].weapon, 2);
                sWeaponLoopOFF(zoid->weapon_slots[slot].weapon);
                sWeaponStopOFF(zoid->weapon_slots[slot].weapon);
            } else {
                sWeaponStopOFF(zoid->weapon_slots[slot].weapon);
                sWeaponLoopOFF(zoid->weapon_slots[slot].weapon);
            }
        }
    }
}

void zdSmokeRecv_vs3(ZoidState *zoid)
{
    if (!zoid || !zoid->joint) return;
    u16 *timer = (u16 *)((u8 *)zoid + ZS_1D50);
    if (*timer) --*timer;
    if (zoid->enemy_smoke_timer) {
        --zoid->enemy_smoke_timer;
        zoid->target_pending = 0;
        if (zoid->ai) *(s32 *)((u8 *)zoid->ai + 0x48) = -1;
    }
}

void zdLockOnOff_vs3(ZoidState *zoid)
{
    if (!zoid || !zoid->joint || zoid->death_started) return;
    if (!zoid->target_pending) {
        zoid->target_slot = 0;
    } else {
        u32 index = (u8)zoid->target_slot;
        if (index >= 16 || Zoid[index].lock_frames > 60) {
            zoid->target_slot = 0;
            zoid->target_pending = 0;
        }
    }
    ZoidVs3Ext *ext = zoid_vs3(zoid);
    if (!ext->b_1e87) ext->object_index_1e89 = 0;
    else if (!grdObjAliveN(ext->object_index_1e89)) {
        ext->object_index_1e89 = 0;
        ext->b_1e87 = 0;
    }
}

void ZoidWeaponActLoop_vs3(void)
{
    for (s32 i = 0; i < 16; ++i) {
        ZoidState *zoid = &Zoid[i];
        if (zoid->joint != 0) {
            void *anim = zoid->anim_data;
            zdLockOnOff(zoid);
            zdWeaponNow(zoid);
            zdWeaponActLoop(zoid);
            zdOptionLoop(zoid);
            zdSmokeRecv(zoid);
            ZoidVs3Ext *ext = zoid_vs3(zoid);
            ext->flight_mode_170 = ext->option6_16c != 0 ||
                (anim != 0 && *(s32 *)((u8 *)anim + 0xF8) == 3);
        }
    }
}

void zdAtack1_vs3(ZoidState *zoid)
{
    if (zoid == 0 || zoid->joint == 0) return;
    zoid->requested_action = zoid_vs3(zoid)->flight_mode_170 ? 0x34 : 0xd;
}

#undef Zoid
}
#endif
