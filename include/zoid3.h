#ifndef ZOIDS_STATE_H
#define ZOIDS_STATE_H

#include "joint.h"
#include "zoid_collision.h"
#include "model_archive.h"

enum ZoidAIMode {
    AI_MODE_NONE,
    AI_MODE_POINT,
    AI_MODE_TARGET,
    AI_MODE_RUN
};

#define AI_RADIUS_MASK 0xF
#define AI_ANGLE_MASK 0xF0
#define AI_ANGLE_SHIFT 4

enum ZoidAIRadius {
    AI_RADIUS_NONE,
    AI_RADIUS_EXACT,
    AI_RADIUS_IN,
    AI_RADIUS_OUT
};

enum ZoidAIAngle {
    AI_ANGLE_NONE,
    AI_ANGLE_KEEP,
    AI_ANGLE_CIRCLE
};

enum ZoidAIPartnerCommand {
    AI_PARTNER_NONE,
    AI_PARTNER_ATTACK_LOCKED,
    AI_PARTNER_COME_NEAR,
    AI_PARTNER_KEEP_DISTANCE,
    AI_PARTNER_CLOSE_COMBAT
};

typedef struct ZoidAIState {
    s32 nearest_enemies[16];
    s32 mode;
    u32 flags;
    s32 target_index;
    Vec3 destination;
    Vec3 field_58;
    f32 target_distance;
    f32 target_angle;
    s32 turn_speed;
    s32 field_70;
    Vec3 goal;
    s32 missile_hit;
    s32 partner_command;
} ZoidAIState;

typedef char ZoidAIStateSizeCheck[sizeof(ZoidAIState) == 0x88 ? 1 : -1];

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

/* weapon_mounts[] indices with a fixed use; zdWeaponChg cycles the selection through 0..9 */
enum ZoidWeaponMountIndex {
    WEAPON_MOUNT_SHIELD = 10,
    WEAPON_MOUNT_BOOSTER = 11,
    WEAPON_MOUNT_SMOKE_MINE = 12,
    WEAPON_MOUNT_SUPER_ATTACK = 19
};

/* option_type values, picked by zdLoadOption from the option part's flags */
enum ZoidOptionType {
    ZOID_OPTION_NONE,
    ZOID_OPTION_SHIELD,
    ZOID_OPTION_BOOSTER,
    ZOID_OPTION_CAMOUFLAGE,
    ZOID_OPTION_SMOKE,
    ZOID_OPTION_MINE
};

/* stel_state values: zdStelON fades the zoid out to ZOID_STEL_ON, zdStelOFF back to ZOID_STEL_OFF */
enum ZoidStelState {
    ZOID_STEL_OFF,
    ZOID_STEL_FADING,
    ZOID_STEL_ON
};

typedef struct WeaponSlot {
    s32 weapon;
    s32 field_04;
    HSD_JObj *joint;
} WeaponSlot;

typedef struct CameraMountInfo {
    s32 joint_slot;
    s32 angle;
    s32 distance;
    s32 height;
} CameraMountInfo;

typedef struct ZoidControlData {
    s32 ground_modes[22];
    u8 reserved_0058[0x40];
    s32 max_senter_roll;
    s32 field_009C;
    s32 field_00A0;
    s32 field_00A4;
    s32 anim6_rate;
    s32 max_reverse_speed;
    s32 anim3_rate;
    s32 anim4_min_speed;
    s32 anim4_rate;
    s32 base_max_speed;
    s32 anim5_rate;
    s32 max_steer;
    s32 max_f_base_ry;
    s32 max_face_yaw;
    s32 step_launch_y;
    s32 acceleration;
    s32 deceleration;
    s32 stick_turn_rate;
    s32 sweep_radius;
    s32 max_unsupported_frames;
    f32 field_00E8;
    f32 field_00EC;
    f32 field_00F0;
    s32 field_00F4;
    s32 field_00F8;
    s32 sweep_joint_index;
    s32 field_0100;
    u8 reserved_0104[0x3C];
    s32 field_0140[20];
    s32 attack_chain_length;
    CameraMountInfo camera_mounts[20];
    u8 reserved_02D4[0x10];
    s32 pull_range_offset;
    u8 reserved_02E8[4];
    s32 dmg3_launch_scale;
    s32 down_input_frames;
    s32 max_down_frames;
    u8 reserved_02F8[0x10];
    s32 detail_distance;
} ZoidControlData;

typedef char ZoidControlDataSizeCheck[sizeof(ZoidControlData) == 0x30C ? 1 : -1];

typedef struct ZoidAttackObject {
    HSD_JObj *joint;
    f32 inverse[3][4];
    u8 touched[0x10];
} ZoidAttackObject;

typedef char ZoidAttackObjectSizeCheck[sizeof(ZoidAttackObject) == 0x48 ? 1 : -1];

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

/* FootJoint.flags: ik3d sets CONTACT and SUPPORTED on ground contact, clears CONTACT on each call and SUPPORTED after 15 frames without contact */
#define FOOT_FLAG_CONTACT 1
#define FOOT_FLAG_SUPPORTED 2
#define FOOT_FLAG_PREVIOUS_CONTACT 4

typedef struct ZoidLimb {
    f32 position[3];
    u8 reserved_0C[0xC];
    HSD_JObj *joint;
} ZoidLimb;

/* action and requested_action values; ZoidMove calls the handler named in each constant */
enum ZoidAction {
    ZOID_ACTION_WALK,
    ZOID_ACTION_JUMP_1,
    ZOID_ACTION_JUMP_2,
    ZOID_ACTION_TURN,
    ZOID_ACTION_TURN_R0,
    ZOID_ACTION_TURN_L0,
    ZOID_ACTION_TURN_R1,
    ZOID_ACTION_TURN_L1,
    ZOID_ACTION_TURN_R2,
    ZOID_ACTION_TURN_L2,
    ZOID_ACTION_STOP,
    ZOID_ACTION_ATTACK_0,
    ZOID_ACTION_ATTACK_1,
    ZOID_ACTION_ATTACK_2,
    ZOID_ACTION_ATTACK_3,
    ZOID_ACTION_ATTACK_4,
    ZOID_ACTION_ATTACK_5,
    ZOID_ACTION_ATTACK_6,
    ZOID_ACTION_ATTACK_7,
    ZOID_ACTION_ATTACK_8,
    ZOID_ACTION_ATTACK_9,
    ZOID_ACTION_STEP_0,
    ZOID_ACTION_STEP_1,
    ZOID_ACTION_STEP_2,
    ZOID_ACTION_STEP_3,
    ZOID_ACTION_DMG2_0,
    ZOID_ACTION_DMG2_1,
    ZOID_ACTION_DMG2_2,
    ZOID_ACTION_DMG2_3,
    ZOID_ACTION_DMG2_4,
    ZOID_ACTION_DMG2_5,
    ZOID_ACTION_DMG2_6,
    ZOID_ACTION_DMG3_0,
    ZOID_ACTION_DMG3_1,
    ZOID_ACTION_DMG3_2,
    ZOID_ACTION_DMG3_3,
    ZOID_ACTION_DMG3_4,
    ZOID_ACTION_DMG3_5,
    ZOID_ACTION_DMG3_6,
    ZOID_ACTION_DEADLY,
    ZOID_ACTION_DEAD,
    ZOID_ACTION_DEATH,
    ZOID_ACTION_DASH,
    ZOID_ACTION_STEP_REQUEST_0,
    ZOID_ACTION_STEP_REQUEST_1,
    ZOID_ACTION_STEP_REQUEST_2,
    ZOID_ACTION_STEP_REQUEST_3
};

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
    u8 pad_004C[0x14];
    f32 field_0060;
    u8 pad_0064[0xC];
    s32 field_006C;
    s32 field_0070;
    u8 pad_0074[0xF4];
    s32 field_0148;
    s32 field_014C;
    s32 field_0150;
    s32 health;
    s32 max_health;
    s16 option_type;
    u8 option_use_state;
    u8 option_use_previous;
    s16 option_energy_max;
    s16 option_energy;
    s16 option_start_cost;
    s16 option_hold_cost;
    s16 option_recharge;
    s16 booster_on;
    s16 field_016C;
    u8 pad_016E[2];
    s32 field_0170;
    s16 additional_parts[3];
    u8 pad_017A[2];
    CoDamage damages[6];
    u8 zp_gap_01C4[0x8];
    u8 attack_objects[0x2D4]; /* port64: was 'ZoidAttackObject[10]', does not fit the real layout */
    u8 body_coobj[0xAC];
    u8 head_coobj[0xAC];
    u8 neck_coobj[0xB0];
    u8 bust_coobj[0xAC];
    u8 hip_coobj[0xAC];
    u8 tail_coobjs[8][0xAC];
    u8 l_arm1_coobj[0xAC];
    u8 l_arm2_coobj[0xAC];
    u8 r_arm1_coobj[0xAC];
    u8 r_arm2_coobj[0xAC];
    u8 l_leg1_coobj[0xAC];
    u8 l_leg2_coobj[0xAC];
    u8 r_leg1_coobj[0xAC];
    u8 r_leg2_coobj[0xA0];
    u8 l_foot_coobj[0xA0];
    u8 r_foot_coobj[0xD4];
    u8 body_base_joint[0x4]; /* port64: was 'HSD_JObj *', does not fit the real layout */
    u8 head_base_joint[0x4]; /* port64: was 'HSD_JObj *', does not fit the real layout */
    u8 pad_12D4[4];
    u8 bust_base_joint[0x4]; /* port64: was 'HSD_JObj *', does not fit the real layout */
    u8 hip_base_joint[0x4]; /* port64: was 'HSD_JObj *', does not fit the real layout */
    u8 tail_base_joints[0x20]; /* port64: was 'HSD_JObj *[8]', does not fit the real layout */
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
    u8 zp_gap_18C8[0x24];
    WeaponSlot weapon_slots[0x1E];
    u8 zp_gap_1A30[0x8];
    __INTPTR_TYPE__ camera_joint;
    u8 clip_point[0x18]; /* port64: was 'f32[3]', does not fit the real layout */
    u8 field_1A40[0x10]; /* port64: was 'f32[3]', does not fit the real layout */
    u8 previous_child_translation[0x14]; /* port64: was 'f32[3]', does not fit the real layout */
    f32 child_translation_delta[3];
    f32 child_translation[3];
    s32 ground_turn;
    s32 field_1A74;
    f32 field_1A78;
    u8 field_1A7C[0x4]; /* port64: was 'HSD_JObj *', does not fit the real layout */
    u8 field_1A80[0x10]; /* port64: was 'f32[3]', does not fit the real layout */
    f32 field_1A8C[3];
    s32 field_1A98;
    f32 field_1A9C[3];
    f32 field_1AA8;
    u8 spik_joints[0x1C]; /* port64: was 'HSD_JObj *[6]', does not fit the real layout */
    u8 f_base_joint[0x4]; /* port64: was 'HSD_JObj *', does not fit the real layout */
    u8 b_base_joint[0x4]; /* port64: was 'HSD_JObj *', does not fit the real layout */
    u8 field_1ACC[0x4]; /* port64: was 'HSD_JObj *', does not fit the real layout */
    u8 buckle_joint[0x4]; /* port64: was 'HSD_JObj *', does not fit the real layout */
    u8 pad_1AD4[4];
    u8 field_1AD8[0x4]; /* port64: was 'HSD_JObj *', does not fit the real layout */
    u8 field_1ADC[0x4]; /* port64: was 'HSD_JObj *', does not fit the real layout */
    u8 pad_1AE0[4];
    u8 field_1AE4[0x4]; /* port64: was 'HSD_JObj *', does not fit the real layout */
    f32 senter_translation_y;
    u8 senter_translation_z[0x8]; /* port64: was 'f32', does not fit the real layout */
    f32 senter_roll;
    f32 senter_roll_speed;
    u8 feet[0xD8]; /* port64: was 'FootJoint[4]', does not fit the real layout */
    f32 ground_normal_sum[3];
    s32 ground_normal_count;
    s32 foot_count;
    u8 pad_1BDC[4];
    s32 death_pending;
    s32 field_1BE4;
    u8 pad_1BE8[4];
    u8 field_1BEC[0x4]; /* port64: was 'void *', does not fit the real layout */
    f32 ground_height;
    f32 field_19FC;
    u8 pad_1BF8[4];
    s32 field_1BFC;
    s32 foot_contacts;
    u32 field_1C04;
    s32 grounded;
    s32 grounded_frames;
    f32 max_ground_depth;
    s32 field_1C14;
    f32 position[3];
    f32 field_1C24[3];
    f32 height_offset;
    s32 field_1C34;
    f32 height_offset_speed;
    f32 child_translation_y;
    s32 field_1C40;
    s32 movement_flags;
    s32 field_1C48;
    s32 field_1C4C;
    f32 step_heading;
    f32 field_1C54;
    f32 field_1C58;
    f32 stick_steady_frames;
    f32 stick_frames;
    f32 stick_angle;
    f32 field_1C68;
    f32 field_1C6C;
    f32 field_1C70;
    f32 field_1C74;
    f32 field_1C78;
    f32 heading;
    f32 high_angle;
    f32 field_1C84;
    u8 pad_1C88[4];
    f32 field_1C8C;
    f32 field_1C90[3];
    f32 field_1C9C;
    s32 field_1CA0;
    f32 steer;
    f32 f_base_ry;
    f32 f_base_ry_speed;
    f32 face_yaw;
    f32 face_pitch;
    s32 field_1CB8;
    f32 field_1CBC;
    f32 field_1CC0[3];
    s32 field_1CCC;
    f32 ground_rx;
    f32 ground_rz;
    f32 f_base_rx;
    f32 f_base_rz;
    u8 pad_1CE0[8];
    f32 field_1CE8;
    f32 slide_speed;
    f32 field_1CF0;
    s32 slide_frames;
    s32 field_1CF8;
    f32 launch_velocity[3];
    f32 step_launch_x;
    f32 step_launch_y;
    f32 step_launch_z;
    f32 knockback[3];
    f32 field_1D20[3];
    f32 field_1D2C;
    f32 displacement[3];
    f32 speed;
    f32 previous_displacement[3];
    f32 displacement_change[3];
    f32 field_1D58;
    f32 field_1D5C;
    f32 field_1D60;
    s32 effect_mounts[5][3];
    s32 field_1DA0;
    s32 requested_action;
    s32 action;
    u8 zp_gap_1DAC[0x4];
    __INTPTR_TYPE__ field_1DAC;
    __INTPTR_TYPE__ field_1DB0;
    s32 action_phase;
    s32 gene_frames;
    u32 field_1DBC;
    s32 jump_phase;
    s32 jump_attack_phase;
    f32 velocity[3];
    s32 field_1DD4;
    s32 field_1DD8;
    s32 current_animation;
    s32 previous_animation;
    s32 field_1DE4;
    f32 anim_rate;
    s32 field_1DEC;
    s32 attack_index;
    s32 field_1DF4;
    s32 field_1DF8;
    s32 field_1DFC;
    f32 child_matrix[3][4];
    f32 heading_delta;
    s32 anim1_frames;
    f32 animation_end_frame;
    s32 animation_stopped;
    s32 animation_looped;
    f32 anim_current_frame;
    s32 animation_frame;
    u16 ally_smoke_timer;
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
    u8 lock_active;
    u8 target_slot;
    u8 lock_obj;
    u8 pad_1E8A[2];
    f32 field_1E8C;
    u8 lock_point[0x4]; /* port64: was 'Vec3 *', does not fit the real layout */
    f32 field_1E94;
    s8 attack_target;
    u8 pad_1E99[1];
    u8 field_1E9A;
    u8 pad_1E9B[5];
    s32 field_1EA0;
    u8 pad_1EA4[8];
    u16 field_1EAC;
    u16 field_1EAE;
    u16 field_1EB0;
    u16 field_1EB2;
    u16 contact_bits;
    u16 ground_polygon;
    u16 field_1EB8;
    u16 field_1EBA;
    f32 previous_position[3];
    u8 ground_material[0x4]; /* port64: was 'struct GroundMask *', does not fit the real layout */
    u8 ground_normal[0x4]; /* port64: was 'Vec3 *', does not fit the real layout */
    s32 option_active;
    s32 stel_state;
    s32 previous_stel_state;
    u32 transparency_flags;
    f32 transformation;
    s32 interpolation_remaining;
    s32 interpolation_duration;
    s32 kills;
    s32 field_1EF0;
    s32 field_1EF4;
    f32 field_1EF8;
    f32 search_range;
    s32 armor;
    s32 field_1F04;
    u8 zp_gap_1F08[0x4];
    u8 distances[0x50]; /* port64: was 'f32[16]', does not fit the real layout */
    f32 field_1F48[0x10];
    u8 contact[0x10];
    u8 attack_in_range[0x10];
    u8 target_visibility[0x10];
    u8 target_angles[0x64]; /* port64: was 'f32[16]', does not fit the real layout */
    u8 field_1FF8[0x70]; /* port64: was 'f32[24]', does not fit the real layout */
    f32 field_2058;
    f32 field_205C;
    s32 field_2060;
    u8 slider_info[0x4]; /* port64: was 'u16 *', does not fit the real layout */
    u8 slider_positions[0x1A]; /* port64: was 'u16[11]', does not fit the real layout */
    u8 pad_207E[0x16];
    u8 field_2090[0x4]; /* port64: was 'void *', does not fit the real layout */
    u8 anim_data[0x4]; /* port64: was 'void *', does not fit the real layout */
    u8 ai[0x4]; /* port64: was 'ZoidAIState *', does not fit the real layout */
    s32 ai_active;
    s32 field_20A0;
    __INTPTR_TYPE__ gene_x;
    s32 gene_z;
    s32 gene_y;
    s32 gene_y_fixed;
    s32 field_20B4;
    s32 field_20B8;
    s32 field_20BC;
    __INTPTR_TYPE__ field_20C0;
    s32 field_20C4;
    s32 radar_range_bonus;
    s32 search_range_bonus;
    s32 field_20D0;
    s32 armor_bonus;
    s32 field_20D8;
    __INTPTR_TYPE__ speed_bonus;
    s32 bullet_power_bonus;
    s32 melee_power_bonus;
    s32 turn_bonus;
    s32 field_20EC;
    u8 pad_20F0[4];
    s32 field_20F4;
    s32 field_20F8;
    u8 cg_table[0x22A0];
    s32 field_40FC;
} ZoidState;

typedef char ZoidStateSizeCheck[sizeof(ZoidState) == 0x4680 ? 1 : -1];

extern ZoidState Zoid[16];

#endif
