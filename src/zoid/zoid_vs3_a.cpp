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
#include "../../port/src/mod/mod_api.h"
#include "../../port/src/net_zoids.h"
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

#include "zoid_collision.h"
#include "zoid_vs3_internal.h"

typedef struct PartDat3 {
    u8 pad_0000[0x78];
    s16 hit_a;
    u8 pad_007A[0xE0 - 0x7A];
    s16 hit_b;
    u8 pad_00E2[0x124 - 0xE2];
} PartDat3;

typedef struct GameZoidV2 {
    s16 type;
    s16 weapons[28];
    s8 color;
    s8 weapon_colors[28];
    u8 pad_57;
    s16 person;
    u8 pad_5A[2];
    s16 option;
    s16 additional_parts[3];
    u8 pad_64[2];
} GameZoidV2;
typedef char GameZoidV2SizeCheck[sizeof(GameZoidV2) == 0x66 ? 1 : -1];

extern PartDat3 Tea_partsdat[];
extern void zdCalcCoDmg(ZoidState *zoid);
extern s32 ZoidColor(ZoidState *zoid, s32 color, s32 flags);
extern void sWeaponMount(s32 part, ZoidState *zoid, s32 slot, s32 mount);
extern "C++" void resetCoDmg_vs3(void *head);
extern s32 ZoidInit(ZoidState *zoid, s32 type);
extern void zdLoadSuperAtackWp(ZoidState *zoid);
extern void zdLoadOption1(ZoidState *zoid, s32 part);
extern void zdLoadOption2(ZoidState *zoid, s32 part);
extern void zdLoadOption3(ZoidState *zoid);
extern void zdLoadOption4(ZoidState *zoid);
extern void zdLoadOption5(ZoidState *zoid);
extern void zdLoadOption(ZoidState *zoid, s32 part);
extern GameZoidV2 GameZoid[16];
extern s32 zdWeaponColor(ZoidState *zoid, s32 slot, s32 color);
extern u8 sPad[9][0x88];
extern s32 zdWp1Slider(ZoidState *zoid, s32 index, s32 flag);
extern void zdWeaponForceFireOnOff_(ZoidState *zoid, s32 selected, s32 on);
extern void zdOptionUseOnOff1(ZoidState *zoid, s32 on);
extern void zdOptionUseOnOff2(ZoidState *zoid, s32 on);


void setCoDmg2_vs3(CoObj *first, CoObj *second, CoDamage *damage)
{
    f32 a = 1000.0f, b = 1000.0f;
    damage->health = damage->maximum_health = 0;
    if (first->maximum_health) {
        damage->health = first->health;
        damage->maximum_health = first->maximum_health;
        a = (f32)first->health / (f32)first->maximum_health;
    }
    if (second->maximum_health)
        b = (f32)second->health / (f32)second->maximum_health;
    if (a != 1000.0f || b != 1000.0f) {
        if (b < a) {
            damage->health = second->health;
            damage->maximum_health = second->maximum_health;
        }
        if (damage->health < 0) damage->health = 0;
    }
}

void ZoidInitParam_vs3(ZoidState *zoid)
{
    if (!zoid || !zoid->joint) return;
    ZoidVs3Ext *ext = zoid_vs3(zoid);
    zoid->health = Tea_zoiddat[zoid->type].health;
    *(s32 *)((u8 *)zoid + ZS_0148) = zoid->health;
    zoid->max_health = zoid->health;
    zoid->field_1E54 = 900;
    ext->walk_block_timer_1cb8 = 0;
    ext->init_field_1a74 = 0;
    resetCoDmg_vs3(zoid->head_coobj);
    zdCalcCoDmg(zoid);
    zoid->requested_action = 0;
    zoid->action = 0;
    zoid->jump_phase = 0;
    zoid->death_pending = 0;
    zoid->death_started = 0;
    zoid->field_1E5C = 0;
    zoid->field_1E74 = 0;
    ext->init_field_148 = 0;
    ext->init_field_14c = 0;
}

void zdLoadOption2_vs3(ZoidState *zoid, s32 part)
{
    if (!zoid || !zoid->anim_data) return;
    s32 slot = Tea_zoiddat[zoid->type].option_two;
    if (slot < 28) {
        zoid->option_type = 2;
        zoid->option_energy_max = *(s32 *)((u8 *)zoid->anim_data + 0xf8) == 3 ? 1600 : 2000;
        zoid->option_energy = 0;
        zoid->option_start_cost = 500;
        zoid->option_hold_cost = 2;
        zoid->option_recharge = 6;
        sWeaponMount(part, zoid, slot, 11);
    }
}

static void zdLoadOption6_vs3(ZoidState *zoid, s32 part)
{
    // Extracted VS III tables may retain the original byte order for this
    // extra field in the reserved BL bytes. Prefer a valid native point.
    const u8 *raw = Tea_zoiddat[zoid->type].reserved_008C;
    u16 slot;
    __builtin_memcpy(&slot, raw, sizeof slot);
    if (slot >= 28) slot = (raw[0] << 8) | raw[1];
    if (slot < 28) {
        zoid->option_type = 6;
        zoid->option_energy_max = 2000;
        zoid->option_energy = 0;
        zoid->option_start_cost = 500;
        zoid->option_hold_cost = 2;
        zoid->option_recharge = 6;
        sWeaponMount(part, zoid, slot, 11);
    }
}

void zdLoadOption_vs3(ZoidState *zoid, s32 part)
{
    if (part <= 0 || !zoid || !zoid->joint) return;
    zoid->field_1EA0 = part;
    u32 flags = *(u32 *)((u8 *)&Tea_partsdat[part] + 0x64);
    zoid->booster_on = 0;
    zoid_vs3(zoid)->option6_16c = 0;
    s32 type = 0;
    if (flags & 1) type = 3;
    if (flags & 2) type = 2;
    if (flags & 4) type = 1;
    if (flags & 0x10) type = 5;
    if (flags & 0x20) type = 4;
    if (flags & 0x200) type = 6;
    zoid->option_type = type;
    if (type == 1) zdLoadOption1(zoid, part);
    if (type == 2) zdLoadOption2(zoid, part);
    if (type == 3) zdLoadOption3(zoid);
    if (type == 4) zdLoadOption4(zoid);
    if (type == 5) zdLoadOption5(zoid);
    if (type == 6) zdLoadOption6_vs3(zoid, part);
}

void ZoidInit1_vs3(ZoidState *zoid, s32 index, s32 slot)
{
    if (!zoid || GameZoid[index].type == -1) return;
    s32 type = GameZoid[index].type;
    if (!ZoidInit(zoid, type)) return;
    zoid->slot = slot;
    zoid->person = GameZoid[index].person;
    s32 color = GameZoid[index].color;
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3 && !color)
        if (const PortVsVariant *v = port_vs_variant(type)) color = v->default_color;
#endif
    if (zoids_lobby_state() != ZOIDS_STATE_PREPARING &&
        !net_zoids_arena_active() && sCamNN > 1 && index < 4 && zoid->index < 9) {
        u8 *pad = sPad[zoid->index];
        if (pad[0] && pad[0x45]) {
            color = 1;
            if (pad[0x32]) color = 2;
            if (pad[0x33]) color = 3;
            if (pad[0x30]) color = 4;
            if (pad[0x31]) color = 5;
        }
    }
    if (color) ZoidColor(zoid, color, 0);
#ifdef ENABLE_DEBUG_MENU
    u8 reserved_groups[10];
    zoid_rt_scan_native_groups(zoid, index, type, reserved_groups);
#endif
    for (s32 i = 0; i < 28; ++i) {
        if (!zoid->weapon_slots[i].joint) continue;
        s32 part = GameZoid[index].weapons[i];
        if (part < 0) continue;
#ifdef ENABLE_DEBUG_MENU
        s32 mount = zoid_rt_pick_weapon_group(zoid, type, part, reserved_groups);
#else
        s32 mount = 0;
        while (mount < 10 && part != Tea_zoiddat[type].mount_parts[mount]) ++mount;
        if (mount == 10) mount = 9;
#endif
        sWeaponMount(part, zoid, i, mount);
        zdWeaponColor(zoid, i, GameZoid[index].weapon_colors[i]);
    }
    zdLoadSuperAtackWp(zoid);
    // VS3: unsure: GameZoid is converted to the port's BL-sized representation.
    zdLoadOption(zoid, GameZoid[index].option);
    if (const PortVsVariant *v = port_vs_variant(type)) {
        // EP maps only to a real equipped option. Never invent a gauge or change ammo.
        if (zoid->option_type && zoid->option_energy_max > 0) {
            if (v->option_energy_permille) {
                int cap = (zoid->option_energy_max * v->option_energy_permille + 500) / 1000;
                zoid->option_energy_max = (s16)(cap > 30000 ? 30000 : cap < 1 ? 1 : cap);
                if (zoid->option_energy > zoid->option_energy_max) zoid->option_energy = zoid->option_energy_max;
            }
            if (v->option_start_percent)
                zoid->option_energy = (s16)((zoid->option_energy_max * v->option_start_percent + 50) / 100);
        }
    }
#ifdef PORT_GAME_API
    extern void port_vs_mount_salvo(void *);
    port_vs_mount_salvo(zoid);
#endif
    for (s32 i = 0; i < 3; ++i) zoid->additional_parts[i] = GameZoid[index].additional_parts[i];
}

static void zdOptionUseOnOff6_vs3(ZoidState *zoid, s32 on)
{
    zoid_vs3(zoid)->option6_16c = (s16)on;
    zdWp1Slider(zoid, 0x10, on);
    zdWeaponForceFireOnOff_(zoid, 0xb, on);
}

void zdOptionUseOnOff_vs3(ZoidState *zoid, s32 on)
{
    if (zoid->option_type == 1)
        zdOptionUseOnOff1(zoid, on);
    if (zoid->option_type == 2)
        zdOptionUseOnOff2(zoid, on);
    if (zoid->option_type == 6)
        zdOptionUseOnOff6_vs3(zoid, on);
}

void zdOptionUseOK_vs3(ZoidState *zoid)
{
    if (zoid->option_type == 2 && zoid->current_animation == 7)
        zoid->option_use_state = 0;
}

}
#endif
