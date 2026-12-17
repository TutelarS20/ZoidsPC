#ifdef ZOIDS_PORT64
extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "types.h"
#include "game_save.h"
#include "../../port/game/net_zoids_visual.h"
#include "../../port/game/net_zoids_vfx.h"
#include "../ai/ai_trace.h"
#ifdef ZOIDS_PORT64
#include "../../port/src/port_game.h"
#include "../../port/src/mod/variant_mesh.h"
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

#include "game_mode.h"
#include "ground_collision.h"
#include "random.h"
#define ZOID_VS3_SHARED_HELPERS
#include "zoid_vs3_internal.h"
#undef ZOID_VS3_SHARED_HELPERS

typedef struct VoiceEntry {
    u8 flags;
    s8 kind;
    u16 value;
    s8 choices[4];
} VoiceEntry;
typedef struct CamTmpV2 {
    u8 pad_000[0x258];
    void *cobj;
    u8 pad_248[0xB2];
    s8 lod_flag;
    u8 pad_2FB[0xD];
    f32 zoid_distance[0x10];
} CamTmpV2;

typedef struct FlyLimbs {
    u8 pad_000[0x70];
    ZoidLimb limbs[9];
} FlyLimbs;


typedef struct SdPEV2 {
    u8 pad_00[8];
    u8 z_comp;
} SdPEV2;
typedef struct SdMObjV2 {
    u8 pad_00[P64SZ(0x10, 0x20)];
    SdPEV2 *pe;
} SdMObjV2;
typedef struct SdDObjV2 {
    u8 pad_00[P64SZ(8, 0x10)];
    SdMObjV2 *mobj;
} SdDObjV2;

extern s32 sprintf(char *buffer, const char *format, ...);
extern void OSReport(const char *format, ...);
extern void sMakeMatrix(HSD_JObj *joint);
extern void *getAnimAobj(HSD_JObj *joint);
extern void zdSetXYZ(ZoidState *zoid);
extern void ZoidSetAnim(ZoidState *z, s32 n);
extern ModelArchive *sdTest;
extern s32 gameEndF;
extern CamTmpV2 *camTmp;
extern void *binB(void *pack, s32 index);
extern void camVoiceOn(s32 person, s32 voice);
extern f32 sLiner(f32 value, f32 target, f32 fraction);
extern "C++" f32 sRotLinear_vs3(f32, f32, f32);
extern f32 zdColPosY(f32 *point, u16 *selector);
extern void *sReadFileU(char *name, s32 usb);
extern s32 zdVoiceScriptCalc(VoiceEntry *entry, ZoidState *zoid, s32 a, s32 b);
extern void sGlobal2Local(HSD_JObj *joint);
extern void ZoidTo(ZoidState *zoid, ZoidLimb *limb, s32 ground);
extern void ZoidToF(ZoidLimb *limb, ZoidLimb *target, f32 rate);
extern void ZoidToDownF(ZoidLimb *limb, ZoidLimb *target, f32 rate);
extern s32 gameStartTm;
extern void setAnimRate(HSD_JObj *joint, f32 value);
extern void setAnimFrame(HSD_JObj *joint, f32 value);
extern void setAnimStop(HSD_JObj *joint);
extern void sAddAnimAllXor2ANIM(ZoidState *zoid, s32 index);
extern void zdAddAnimRy(ZoidState *zoid);
extern void zdClearAtkTouch(ZoidState *zoid);
extern void camSeTm(void *camera, s16 id, Vec3 *position, s32 volume);
extern void zdEffectMount(ZoidState *zoid, s32 mount, s32 effect);
extern void zdAnimEffect(ZoidState *zoid, s32 animation);
extern void HSD_JObjReqAnimAll(HSD_JObj *joint, f32 frame);
extern void ZoidAnim(ZoidState *zoid);
extern void zdLinierTm(ZoidState *zoid, s32 duration);
extern void zdClearAnimRy(HSD_JObj *joint, u32 flags);
extern void zdAtkTransOFF(ZoidState *zoid);
extern u32 HSD_AObjGetFlags(HSD_AObj *aobj);
extern void HSD_JObjAnimAll(HSD_JObj *joint);
extern void zdLinierReset(ZoidState *zoid, HSD_JObj *joint);
extern void PSMTXRotRad(f32 m[3][4], s8 axis, f32 rad);
extern void PSMTXMultVecSR(f32 m[3][4], Vec3 *src, Vec3 *dst);
extern void PSMTXConcat(f32 a[3][4], f32 b[3][4], f32 ab[3][4]);
extern f32 angLimitAbs(f32 value, f32 limit);
extern void ik3dOn(ZoidState *zoid, FootJoint *foot);
extern void HSD_JObjSetFlags(HSD_JObj *joint, u32 flags);
extern void ZoidCoObjOFF(ZoidState *zoid);
extern void HSD_JObjClearFlags(HSD_JObj *joint, u32 flags);
extern void ZoidSmallDisp(ZoidState *zoid);
extern s32 zdClip(s32 flag, f32 matrix[3][4], ZoidState *zoid, Vec3 *out);
extern void *HSD_CObjGetViewingMtxPtr(void *cobj);
extern void HSD_JObjDispAll(HSD_JObj *joint, void *a, s32 b, s32 c);
extern u32 dbgZoidColi;
extern void zdDispCursor(void);
extern void HSD_ShadowAddObject(HSD_Shadow *shadow, HSD_JObj *joint);
extern s32 zdShadowLo(void *shadow, u8 *object);
extern void zdShadowLoChk(void *shadow, u8 *object);
extern void zdGetBodyPt(ZoidState *zoid, Vec3 *point);
extern "C++" f32 sColPosLessAndY_vs3(Vec3 *, u16 *, GroundMask *, f32);
extern void sdZoidParts(ZoidState *zoid);
extern s32 nowShadow;
extern u32 zdsMotTBL[1338];
extern "C" s32 port_menu_scene_active(void);
extern u32 port_gx_exchange_kind(u32 kind);
extern u64 Zoid[16 * sizeof(ZoidState) / sizeof(u64)];

#define Zoid ((ZoidState *)Zoid)
#define PORT_ZOID_KIND_BEGIN() u32 port_zoid_kind = port_gx_exchange_kind(5)
#define PORT_ZOID_KIND_END() port_gx_exchange_kind(port_zoid_kind)
#define PORT_PAINT_OWNER(i, z) port_paint_owner((i), (z))
#define PORT_PAINT_BEGIN(i, z) port_paint_set_instance_ex((i), (z)->name, PORT_PAINT_OWNER((i), (z)), (z)->max_health > 0 ? (float)(z)->health/(z)->max_health : 1.f)
#define PORT_PAINT_END() port_paint_clear_instance()

void ZoidLinerAnimXor_vs3(HSD_JObj *joint, JointPose *pose, f32 fraction, ZoidState *zoid)
{
    s32 index;
    s32 row;
    s32 col;

    if (joint == (void *)0) {
        return;
    }
    if (pose == (void *)0) {
        return;
    }
    for (index = 0; index < 10; index++) {
        if (zoid->attack_objects[index].joint == joint) {
            return;
        }
    }
    if (zoid->spik_joints[5] == joint) {
        return;
    }
    joint->translation.x = sLiner(joint->translation.x, pose->translation.x, fraction);
    joint->translation.y = sLiner(joint->translation.y, pose->translation.y, fraction);
    joint->translation.z = sLiner(joint->translation.z, pose->translation.z, fraction);
    joint->rotation[0] = sRotLinear_vs3(joint->rotation[0], pose->rotation[0], fraction);
    joint->rotation[1] = sRotLinear_vs3(joint->rotation[1], pose->rotation[1], fraction);
    joint->rotation[2] = sRotLinear_vs3(joint->rotation[2], pose->rotation[2], fraction);
    joint->scale.x = sLiner(joint->scale.x, pose->scale.x, fraction);
    joint->scale.y = sLiner(joint->scale.y, pose->scale.y, fraction);
    joint->scale.z = sLiner(joint->scale.z, pose->scale.z, fraction);
    for (row = 0; row < 3; row++) {
        for (col = 0; col < 4; col++) {
            joint->matrix[row][col] = sLiner(joint->matrix[row][col], pose->matrix[row][col], fraction);
        }
    }
    if (joint->flags & 0x1000) {
        return;
    }
    joint = joint->child;
    pose = pose->child;
    while (joint != 0) {
        if (joint == (void *)0 || pose == (void *)0) {
            return;
        }
        ZoidLinerAnimXor_vs3(joint, pose, fraction, zoid);
        joint = joint->next;
        pose = pose->next;
    }
}

void zdVoiceScript_vs3(ZoidState *zoid)
{
    char path[100];
    if (zoid->joint != 0) {
        sprintf(path, "chara/v_sc/man%03d.sc", zoid->person);
        zoid->field_0028 = sReadFileU(path, 0);
        OSReport("voice script [%s] %s \n", path, zoid->field_0028 != 0 ? "OK" : "GGG not dound");
    }
}

s32 zdVoiceScriptCalc_vs3(VoiceEntry *entry, ZoidState *zoid, s32 a, s32 b)
{
    if (!entry) return -1;
    for (s32 i = 0; i < 20; ++i, ++entry) {
        bool match = false;
        switch (entry->kind) {
        case 0: return -1;
        case 1: match = true; break;
        case 2: match = entry->value == zoid->person; break;
        case 3: match = entry->value == zoid->type; break;
        // VS3: unsure: absent partner/target indices are rejected rather than reading before Zoid.
        case 4: match = a >= 0 && a < 16 && entry->value == Zoid[a].person; break;
        case 5: match = a >= 0 && a < 16 && entry->value == Zoid[a].type; break;
        case 6: match = b >= 0 && b < 16 && entry->value == Zoid[b].person; break;
        case 7: match = b >= 0 && b < 16 && entry->value == Zoid[b].type; break;
        case 8:
            match = entry->value == zoid->field_1E68;
            if (match) zoid->field_1E68 = -1;
            break;
        case 9:
            match = entry->value == zoid->field_1E64;
            if (match) zoid->field_1E64 = -1;
            break;
        }
        if (match) return entry->choices[(entry->flags & 1) ? HSD_Randi(4) : 0];
    }
    return -1;
}

void zdVoiceSc_vs3(ZoidState *zoid, s32 id)
{
    VoiceEntry *script;
    s32 flag;
    s32 team;
    s32 index;
    s32 i;
    ZoidState *other;
    s32 target;
    s32 voice;

    if (!zoid || !zoid->joint || !zoid->field_0028) return;
    if (id == 14 && !zb_route_friendly_hit(zoid->index)) return;
    script = (VoiceEntry *)binB(zoid->field_0028, id);
    if (!script) {
        OSReport("no script ---------[%d] \n", id);
        return;
    }

    flag = GameMode.game_type == 2 || GameMode.game_type == 3;
    if (!flag && (zoid == &Zoid[zb_local_voice_slot()] || zoid == &Zoid[2])) flag = 1;
    if (!flag) {
        if (!camTmp || camTmp->zoid_distance[zoid->index] > 500.0f) return;
    }

    team = zoid->slot;
    index = -1;
    for (i = 0; i < 16; ++i) {
        other = &Zoid[i];
        if (other != zoid && other->joint && other->slot == team) {
            index = i;
            break;
        }
    }
    target = zoid->target_pending ? zoid->target_slot : -1;
    if (target != -1 && Zoid[target].joint) target = -1;
    voice = zdVoiceScriptCalc(script, zoid, index, target);
    OSReport("voice man[%d] script[%d] set %d voice \n", zoid->person, id, voice);
    if (voice != -1) camVoiceOn(zoid->person, voice);
}

void ZoidTo_vs3(ZoidState *zoid, ZoidLimb *limb, s32 ground)
{
    HSD_JObj *joint;
    f32 y;
    f32 *position;
    f32 saved[3];
    s32 i;

    if (zoid == (void *)0)
        return;
    if (zoid->joint == (void *)0)
        return;
    if (limb == (void *)0)
        return;
    joint = limb->joint;
    if (joint == (void *)0)
        return;
    position = limb->position;
    for (i = 0; i < 3; i++)
        saved[i] = joint->matrix[i][3];
    for (i = 0; i < 3; i++)
        position[i] = joint->matrix[i][3];
    y = zdColPosY(position, 0);
    if (zoid->field_1AA8 < y && zoid_vs3(zoid)->flight_mode_170 != 0 && position[1] < y)
        y = position[1];
    if (position[1] < y)
        position[1] = y;
    for (i = 0; i < 3; i++)
        joint->matrix[i][3] = position[i];
    sGlobal2Local(joint);
    HSD_JObjSetScaleX(joint, 1.0f);
    HSD_JObjSetScaleY(joint, 1.0f);
    HSD_JObjSetScaleZ(joint, 1.0f);
}

void ZoidToFly_vs3(ZoidState *zoid)
{
    s32 flag;
    f32 rate;
    s32 i;

    if (sCamNN == 4) return;
    flag = 0;
    rate = 0.1f;
    if (zoid->action >= 0xD && zoid->action <= 0x16) {
        flag = 1;
    }
    if (flag != 0) {
        rate = 1.0f;
    }
    if (gameStartTm < 4 && zoid->action == 0x32) {
        rate = 1.0f;
    }
    ZoidTo(zoid, &((FlyLimbs *)zoid)->limbs[8], flag);
    if (zoid->death_pending != 0) {
        ZoidToDownF(&((FlyLimbs *)zoid)->limbs[1], &((FlyLimbs *)zoid)->limbs[8], rate);
    } else {
        ZoidToF(&((FlyLimbs *)zoid)->limbs[1], &((FlyLimbs *)zoid)->limbs[8], rate);
    }
    for (i = 2; i < 8; i++) {
        if (zoid->death_pending != 0) {
            ZoidToDownF(&((FlyLimbs *)zoid)->limbs[i], &((FlyLimbs *)zoid)->limbs[i - 1], rate);
        } else {
            ZoidToF(&((FlyLimbs *)zoid)->limbs[i], &((FlyLimbs *)zoid)->limbs[i - 1], rate);
        }
    }
}

void zdSetXYZ_vs3(ZoidState *zoid)
{
    f32 heading = zoid->heading;
    f32 pitch = zoid->high_angle;
    f32 root_pitch = pitch;
    f32 buckle_pitch = 0.0f;
    const bool split_pitch = *(s32 *)((u8 *)zoid->anim_data + 0xf8) == 3;

    zdSetXYZ2_vs3(zoid);
    if ((double)absf(heading) < 0.017453292222222222)
        heading = heading < 0.0f ? -0.01745329238474369f : 0.01745329238474369f;
    HSD_JObjSetRotationY(zoid->joint, heading);
    if (split_pitch) {
        root_pitch = 0.0f;
        buckle_pitch = pitch;
        if ((double)absf(pitch) >= 0.34906584444444444) {
            if (pitch <= 0.0f) {
                buckle_pitch = -0.3490658402442932f;
                root_pitch = (f32)(0.34906584444444444 + (double)pitch);
            } else {
                buckle_pitch = 0.3490658402442932f;
                root_pitch = (f32)((double)pitch - 0.34906584444444444);
            }
        }
    }
    HSD_JObjSetRotationX(zoid->joint, root_pitch);
    if (split_pitch)
        HSD_JObjSetRotationX(zoid->buckle_joint, buckle_pitch);
}

void *getAnimAobj_vs3(HSD_JObj *joint)
{
    if (!joint) return 0;
    if (joint->animation) return joint->animation;
    for (HSD_JObj *child = joint->child; child; child = child->next) {
        void *aobj = getAnimAobj_vs3(child);
        if (aobj) return aobj;
    }
    struct DObjAobjView {
        HSD_Class parent;
        void *next;
        void *mobj;
        void *pobj;
        void *aobj;
    };
    DObjAobjView *dobj = (DObjAobjView *)joint->display_object;
    return dobj ? dobj->aobj : 0;
}

void zdAddAnimRy_vs3(ZoidState *zoid)
{
    if (zoid && zoid->joint && zoid->joint->child) {
        ZoidAnimRyV2 *anim = (ZoidAnimRyV2 *)zoid;
        u16 polygon;
        // VS3: unsure: reuse the existing BL animation matrix view and its host offset.
        for (s32 i = 0; i < 3; ++i) zoid->position[i] = anim->child_matrix[i][3];
        zdColPosY(zoid->position, &polygon);
        if (polygon == 0xffff)
            for (s32 i = 0; i < 3; ++i) zoid->position[i] = zoid_vs3(zoid)->safe_position_1ebc[i];
        zoid->heading += anim->heading_delta;
        zoid->height_offset = 0.0f;
    }
}

void zdAnimEffect_vs3(ZoidState *zoid, s32 animation)
{
    s32 effect = Tea_zoiddat[zoid->type].animation_effects[animation];
    s32 mount = Tea_zoiddat[zoid->type].animation_effect_mounts[animation];
    s32 sound = Tea_zoiddat[zoid->type].animation_sounds[animation];
    s32 volume = Tea_zoiddat[zoid->type].animation_sound_delays[animation];
    if (sound > 0 && gameEndF < 3) camSeTm(camTmp, sound, (Vec3 *)zoid->position, volume);
    if (effect > 0 && effect < 0x88 && mount < 0x1c) zdEffectMount(zoid, mount, effect);
}

void ZoidSetAnim_vs3(ZoidState *zoid, s32 animation)
{
    void *data;
    s32 current;
    ModelAnimationTable *animations;
    HSD_AObj *aobj;

    if (zoid == (void *)0)
        return;
    if (zoid->joint == (void *)0)
        return;
    if (animation < 0) {
        OSReport("zoid anim setAnim=(%d)error \n", animation);
        return;
    }
    switch (animation) {
    case 1:
    case 2:
    case 10:
    case 11:
    case 12:
        break;
    default:
        zoid->field_2060 = 0;
    }
    zoid->field_1C48 = 0;
    if (animation == 0x67) animation = 0x40;
    if (animation > 0x65)
        animation = 0;
    switch (animation) {
    case 0x43:
    case 0x44:
        zoid->attack_index = 0;
        break;
    case 0x45:
    case 0x46:
        zoid->attack_index = 1;
        break;
    case 0x47:
    case 0x48:
        zoid->attack_index = 2;
        break;
    case 0x49:
    case 0x4A:
        zoid->attack_index = 3;
        break;
    case 0x4B:
    case 0x4C:
        zoid->attack_index = 4;
        break;
    case 0x41:
        zoid->attack_index = 5;
        break;
    case 0x42:
        zoid->attack_index = 5;
        break;
    case 0x3E:
        zoid->attack_index = 7;
        break;
    default:
        zoid->attack_index = -1;
        break;
    }
    zoid_vs3(zoid)->anim_attack_flag_1df4 = animation > 0x42 && animation < 0x52;
    zdAnimEffect(zoid, animation);
    data = zoid->anim_data;
    zdClearAtkTouch(zoid);
    current = zoid->current_animation;
    if (zdsMotTBL[current] & 8)
        zdAddAnimRy(zoid);
    zoid->interpolation_remaining = 15;
    zoid->interpolation_duration = 15;
    zoid->field_1C40 = 0;
    zoid->current_animation = animation;
    zoid_vs3(zoid)->anim_selected_1de4 = animation;
    animations = zoid->animations;
    (void)-1.0f;
    if (animations->models != (void *)0 && animations->models[0]->joint_animations != (void *)0) {
        sAddAnimAllXor2ANIM(zoid, animation);
        zoid->aobj = (HSD_AObj *)getAnimAobj(zoid->joint->child);
        if (zoid->aobj == 0) {
            zoid->animation_end_frame = 0.0f;
        } else {
            aobj = zoid->aobj;
            zoid->animation_end_frame = HSD_AObjGetEndFrame(aobj);
        }
        zoid->animation_stopped = 0;
        HSD_JObjReqAnimAll(zoid->joint, 0.0f);
        zoid->field_1A40[0] = 0.0f;
        zoid->field_1A40[1] = 0.0f;
        zoid->field_1A40[2] = 0.0f;
#ifdef ZOIDS_PORT64
        if (PORT_IS_VS3) {
            ZoidVs3Ext *ext = zoid_vs3(zoid);
            for (s32 i = 0; i < 3; i++) {
                ext->child_anim_previous_1a4c[i] = 0.0f;
                ext->child_anim_current_1a64[i] = 0.0f;
            }
            ext->anim_rate_1de8 = 1.0f;
        }
#endif
        setAnimRate(zoid->joint->child, 1.0f);
        ZoidAnim(zoid);
    }
}

void zdAtkTransOFF_vs3(ZoidState *zoid)
{
    if (zoid == 0 || zoid->joint == 0 || zoid->joint->child == 0) return;
    if (zoid->ground_turn == 0 && zoid_vs3(zoid)->init_field_1a74 == 0) return;
    if (zoid->ground_turn != 0) --zoid->ground_turn;
    HSD_JObj *joint = zoid->joint->child;
    HSD_JObjSetTranslateX(joint, zoid->field_1A40[0]);
    HSD_JObjSetTranslateY(joint, zoid->field_1A40[1]);
    HSD_JObjSetTranslateZ(joint, zoid->field_1A40[2]);
}

static void zdChildAnmBak_vs3(ZoidState *zoid)
{
    if (!zoid || !zoid->joint || !zoid->joint->child) return;
    ZoidVs3Ext *ext = zoid_vs3(zoid);
    HSD_JObj *child = zoid->joint->child;
    f32 current[3] = { child->translation.x, child->translation.y, child->translation.z };
    for (s32 i = 0; i < 3; i++) {
        ext->child_anim_previous_1a4c[i] = ext->child_anim_current_1a64[i];
        ext->child_anim_current_1a64[i] = current[i];
        ext->child_anim_delta_1a58[i] = current[i] - ext->child_anim_previous_1a4c[i];
    }
}

static void zdChildAnmDif_vs3(ZoidState *zoid)
{
    if (!zoid || !zoid->joint || !zoid->joint->child ||
        zoid->current_animation <= 0x42 || zoid->current_animation >= 0x52) return;
    HSD_JObj *child = zoid->joint->child;
    ZoidVs3Ext *ext = zoid_vs3(zoid);
    HSD_JObjSetTranslateX(child, zoid->field_1A40[0] + ext->child_anim_delta_1a58[0]);
    HSD_JObjSetTranslateY(child, zoid->field_1A40[1] + ext->child_anim_delta_1a58[1]);
    HSD_JObjSetTranslateZ(child, zoid->field_1A40[2] + ext->child_anim_delta_1a58[2]);
}

void ZoidAnim_vs3(ZoidState *zoid)
{
    if (!zoid || !zoid->joint || zoid->animation_stopped || zoid->death_pending) return;
    f32 frame = zoid->aobj ? HSD_AObjGetCurrentFrame(zoid->aobj) : 0.0f;
    HSD_JObjAnimAll(zoid->joint);
    zoid->animation_stopped = 0;
    zoid->anim_current_frame = zoid->aobj ? HSD_AObjGetCurrentFrame(zoid->aobj) : 0.0f;
    zoid->animation_looped = 0;
    bool loop = (HSD_AObjGetFlags(zoid->aobj) & 0x04000000) != 0;
    if (loop) {
        if (zoid->current_animation == 5 || zoid->current_animation == 4) zdClearAtkTouch(zoid);
        zoid->animation_looped = 1;
        if (!(zdsMotTBL[zoid->current_animation] & 2)) zdAnimEffect(zoid, zoid->current_animation);
    }
    if (loop && (zdsMotTBL[zoid->current_animation] & 2)) {
        zoid_vs3(zoid)->anim_rate_1de8 = 1.0f;
        setAnimRate(zoid->joint, 1.0f);
        setAnimFrame(zoid->joint, frame);
        setAnimStop(zoid->joint);
        setAnimRate(zoid->joint, 0.0f);
        zoid_vs3(zoid)->anim_rate_1de8 = 0.0f;
        HSD_JObjAnimAll(zoid->joint);
        zoid->animation_stopped = 1;
    }
    zdChildAnmBak_vs3(zoid);
    zoid->child_translation_y = HSD_JObjGetTranslationY(zoid->joint->child);
    zdChildAnmDif_vs3(zoid);
    zdAtkTransOFF(zoid);
    if (zoid->ground_normal_count == 0) zoid->field_1C40++;
    else zoid->field_1C40 = 0;
    if (zoid->child_translation_y > 0.3) {
        zoid->movement_flags = (zoid->movement_flags << 1) | 1;
        zoid->field_1C48 = 1;
    }
    if (zoid->child_translation_y < 0.01) zoid->movement_flags <<= 1;
    zoid->movement_flags = (u8)zoid->movement_flags;
    if (zdsMotTBL[zoid->current_animation] & 0x80)
        zdClearAnimRy(zoid->joint, zdsMotTBL[zoid->current_animation]);
    zdSetXYZ(zoid);
}

unsigned zb_cloak_alpha(int slot);
unsigned zb_ally_smoke(int slot);
void zb_trace_actions(unsigned tick)
{
    for (int i = 0; i < 16; ++i) {
        const auto &z = Zoid[i];
        if (!z.joint) continue;
        port_log("SIM action %u %d %d %d %d %d %d %d %d %d %d %d %u %u\n", tick, i, z.action,
                 z.current_animation, z.weapon_mount, z.option_type, z.option_use_state,
                 z.booster_on, z.stel_state, z.enemy_smoke_timer, z.option_energy, z.super_attack_input,
                 zb_cloak_alpha(i), zb_ally_smoke(i));
    }
}

int zb_capture_motion(int slot, ZbMotion *out)
{
    const ZoidState &z = Zoid[slot];
    out->clip = -1;
    if (!z.joint || !z.joint->child) return 0;
    if (z.aobj && z.current_animation >= 0 && z.current_animation <= 0x65) {
        out->clip = z.current_animation;
        out->frame = z.anim_current_frame;
    }
    out->height = z.height_offset;
    out->pitch = z.high_angle;
    const Vec3 &child = z.joint->child->translation;
    out->child[0] = child.x;
    out->child[1] = child.y;
    out->child[2] = child.z;
    return 1;
}

int zb_effect_mount_id(const struct ZoidState *z, const HSD_JObj *source)
{
    if (!z || !z->joint || !source) return ZB_FX_WORLD;
    if (source == z->joint) return ZB_FX_ROOT;
    if (source == z->joint->child) return ZB_FX_CHILD;
    for (int i = 0; i < 30; ++i)
        if (source == z->weapon_slots[i].joint) return i;
    return ZB_FX_WORLD;
}

HSD_JObj *zb_effect_mount(int slot, int mount)
{
    const ZoidState &z = Zoid[slot];
    if (!z.joint) return 0;
    if (mount == ZB_FX_ROOT) return z.joint;
    if (mount == ZB_FX_CHILD) return z.joint->child;
    return mount < 30 ? z.weapon_slots[mount].joint : 0;
}

int zb_dash_or_boost(const struct ZoidState *z)
{
    return z->booster_on || z->action == 0x2c ||
           (z->action >= 0x17 && z->action <= 0x1a);
}

const HSD_JObj *zb_dash_anchor(int slot)
{
    const ZoidState &z = Zoid[slot];
    if (!z.joint || z.death_started || !zb_dash_or_boost(&z)) return 0;
    return z.f_base_joint ? z.f_base_joint : z.joint;
}

int zb_present_motion(int slot, const ZbMotion *motion, int bind)
{
    ZoidState &z = Zoid[slot];
    if (!z.joint || !z.joint->child) return 0;
    if (motion->clip >= 0) {
        /* Bind/sample HSD directly. ZoidSetAnim/ZoidAnim would also manipulate
           root motion, attack contacts and effects, and advance a local clock. */
        if (bind || z.current_animation != motion->clip) {
            sAddAnimAllXor2ANIM(&z, motion->clip);
            z.aobj = (HSD_AObj *)getAnimAobj(z.joint->child);
            z.current_animation = motion->clip;
        }
        zb_sample_pose_animation(z.joint, motion->frame);
        if (zdsMotTBL[motion->clip] & 0x80)
            zdClearAnimRy(z.joint, zdsMotTBL[motion->clip]);
    }
    z.height_offset = motion->height;
    z.high_angle = motion->pitch;
    HSD_JObjSetTranslateX(z.joint->child, motion->child[0]);
    HSD_JObjSetTranslateY(z.joint->child, motion->child[1]);
    HSD_JObjSetTranslateZ(z.joint->child, motion->child[2]);
    return motion->clip >= 0 && z.aobj != 0;
}

// Replica cameras read the local Zoid, while the reticle reads the host HUD.
void zb_present_target(int slot, int target)
{
    if (slot < 0 || slot >= 16) return;
    auto &pilot = Zoid[slot];
    pilot.target_pending = pilot.joint && !pilot.death_started &&
        target >= 0 && target < 16 && Zoid[target].joint &&
        !Zoid[target].death_started && Zoid[target].slot != pilot.slot;
    if (pilot.target_pending) pilot.target_slot = target;
}

void zb_capture_pilot_hud(int slot, ZbHud *out)
{
    const ZoidState &z = Zoid[slot];
    for (int i = 0; i < 20; ++i) out->mount_ammo[i] = -1;
    out->target = out->selected = out->engaged = -1;
    if (!z.joint) return;
    out->hp = z.health > 0 && !z.death_started ? z.health : 0;
    out->max_hp = z.max_health > 0 ? z.max_health : 100;
    for (int i = 0; i < 6; ++i) {
        out->part_hp[i] = z.damages[i].health;
        out->part_max[i] = z.damages[i].maximum_health;
    }
    out->option_type = z.option_type;
    out->energy = z.option_energy;
    out->max_energy = z.option_energy_max;
    out->option_ready = z.option_energy_max == z.option_energy || z.option_use_state != 0;
    out->mount_count = z.weapon_mount_count;
    out->engaged = z.weapon_mount;
    out->selected = z.selected_weapon_mount;
    /* The stock panel displays the first active ordinary mount when the
       selection is neutral or the EX sentinel. Resolve it on the host. */
    if (out->selected == -1 || out->selected == 19) {
        out->selected = -1;
        for (int i = 0; i < 10; ++i)
            if (z.weapon_mounts[i].active) { out->selected = i; break; }
    }
    if (out->selected >= 0 && out->selected < 20 &&
        !z.weapon_mounts[out->selected].active) out->selected = -1;
    out->radar_range = z.search_range;
    out->map_range = z.field_1EF8;
    for (int i = 0; i < 16; ++i) {
        const ZoidState &other = Zoid[i];
        if (!other.joint || other.death_started || other.health <= 0) continue;
        if (i == slot || other.option_active != 2) {
            out->radar_visible |= 1u << i;
            if (i == slot || z.distances[i] <= out->map_range) out->map_visible |= 1u << i;
        }
        if (other.slot != z.slot && z.distances[i] <= out->radar_range)
            out->radar_battle = 1;
        if (i == slot || other.slot == z.slot || other.stel_state == 2) continue;
        if (z.attack_in_range[i] == 1 && other.field_1E50 == 0) out->in_range |= 1u << i;
        if (z.target_pending && z.target_slot == i) out->target = i;
    }
}

void ik3d_vs3(ZoidState *zoid, FootJoint *foot)
{
    Vec3 point;
    f32 ry;
    f32 ty;
    u16 selector;
    u16 original_selector;
    Vec3 normal;
    Vec3 front;
    f32 m[3][4];
    f32 diff;
    f32 (*mtx)[4];
    HSD_JObj *joint;
    Vec3 *n;
    f32 offset;
    f32 y;
    f32 val;
    f32 zero_a;
    f32 zero_b;
    s32 mode;
    s32 hit;
    s32 i;

    (void)0.3;
    hit = 0;
    if (foot == (void *)0)
        return;
    foot->flags &= ~FOOT_FLAG_CONTACT;
    joint = foot->joint;
    if (joint == (void *)0)
        return;
    mode = zoid->current_animation;
    if (mode == 2)
        mode = 1;
    offset = foot->offset;
    mtx = joint->matrix;
    ty = HSD_JObjGetTranslationY(joint);
    point.x = mtx[0][3];
    point.y = foot->height - offset;
    point.z = mtx[2][3];
    y = zdColPosY(&point.x, &selector);
    original_selector = selector;
    if (y > zoid->field_1AA8) {
        selector = GROUND_POLYGON_NONE;
        y = point.y - 10.0f;
    }
    if (zoid->field_1DD4 != 0 || zoid_vs3(zoid)->step_timer_1dd8 != 0)
        mtx[1][3] = (mtx[1][3] + (y + offset)) / 2.0f;
    foot->ground_polygon_index = selector;
    foot->ground = y;
    foot->depth = y - point.y;
    if (zoid->death_pending != 0)
        return;
    zero_a = 0.0f;
    zero_b = 0.0f;
    ry = ik3dGetRotationY(joint);
    if (mode != 1) {
        if (foot->field_2C < 0.0f)
            foot->field_2C += 0.1;
        if (foot->field_2C >= 0.0f)
            foot->field_2C = 0.0f;
    }
    if (original_selector != GROUND_POLYGON_NONE &&
        (y > mtx[1][3] || y >= point.y))
        hit = 1;
    if (hit == 0) {
        foot->rot_z = 1.0f;
        foot->rot_x = 1.0f;
    }
    foot->no_contact_frames++;
    if (hit != 0) {
        zoid->grounded = 1;
        foot->no_contact_frames = 0;
        val = 0.002 + (y + offset);
        mtx[1][3] = val;
        foot->flags |= FOOT_FLAG_CONTACT | FOOT_FLAG_SUPPORTED;
        if (selector != GROUND_POLYGON_NONE) {
            n = &grdcNormal[grdcPolygon[selector].normal_index];
            zoid->ground_normal_count++;
            for (i = 0; i < 3; i++)
                zoid->ground_normal_sum[i] += (&n->x)[i];
            normal.x = n->x;
            normal.y = n->y;
            normal.z = n->z;
            front.x = mtx[0][1];
            front.y = mtx[1][1];
            front.z = mtx[2][1];
            PSMTXRotRad(m, 'Y', -zoid->heading);
            PSMTXMultVecSR(m, &normal, &normal);
            PSMTXMultVecSR(m, &front, &front);
            if (normal.x < front.x) {
                if (foot->rot_z < 0.0f)
                    foot->rot_z = -0.95 * foot->rot_z;
                if (foot->rot_z < lit_1883[0])
                    foot->rot_z = 0.001f;
                PSMTXRotRad(m, 'Z', 0.017453292f * foot->rot_z);
                PSMTXConcat(mtx, m, mtx);
            }
            if (normal.x > front.x) {
                if (foot->rot_z > 0.0f)
                    foot->rot_z = -0.95 * foot->rot_z;
                if (foot->rot_z > -0.001)
                    foot->rot_z = -0.001f;
                PSMTXRotRad(m, 'Z', 0.017453292f * foot->rot_z);
                PSMTXConcat(mtx, m, mtx);
            }
            if (normal.z > front.z) {
                if (foot->rot_x < 0.0f)
                    foot->rot_x = -0.95 * foot->rot_x;
                if (foot->rot_x < lit_1883[0])
                    foot->rot_x = 0.001f;
                PSMTXRotRad(m, 'X', 0.017453292f * foot->rot_x);
                PSMTXConcat(mtx, m, mtx);
            }
            if (normal.z < front.z) {
                if (foot->rot_x > 0.0f)
                    foot->rot_x = -0.95 * foot->rot_x;
                if (foot->rot_x > -0.001)
                    foot->rot_x = -0.001f;
                PSMTXRotRad(m, 'X', 0.017453292f * foot->rot_x);
                PSMTXConcat(mtx, m, mtx);
            }
            foot->field_14 = zero_a;
            foot->field_18 = zero_b;
        }
        ik3dSetTranslateX(joint, 0.0f);
        sGlobal2Local(joint);
        zero_a = ik3dGetRotationX(joint);
        zero_b = ik3dGetRotationZ(joint);
        zero_a = angLimitAbs(zero_a, 0.7853981f);
        zero_b = angLimitAbs(zero_b, 0.7853981f);
        HSD_JObjSetRotationX(joint, zero_a);
        HSD_JObjSetRotationZ(joint, zero_b);
    } else {
        if (mtx[1][3] > point.y + zoid->senter_translation_y) {
            mtx[1][3] = point.y + zoid->senter_translation_y;
            ik3dSetTranslateX(joint, 0.0f);
            sGlobal2Local(joint);
        }
    }
    if (foot->no_contact_frames > 15) {
        if (foot->no_contact_frames > 600)
            foot->no_contact_frames = 600;
        foot->flags &= ~FOOT_FLAG_SUPPORTED;
    }
}

void ZoidAllDisp3_vs3(void)
{
    f32 (*view)[4] = (f32 (*)[4])HSD_CObjGetViewingMtxPtr(camTmp->cobj);
    for (s32 i = 0; i < 16; i++) {
        ZoidState *zoid = &Zoid[i];
        Vec3 point;
        if (!zoid->joint || zoid->stel_state != 2) continue;
        s32 lod = camTmp->lod_flag;
        ZoidControlData *control = (ZoidControlData *)zoid->anim_data;
        if (zdClip(lod, view, zoid, &point)) continue;
        zdSetXYZ(zoid);
        bool near = camTmp->zoid_distance[i] < (sCamNN == 4 ? 200.0f : (f32)control->detail_distance);
        port_paint_set_instance_ex(i, zoid->name, PORT_PAINT_OWNER(i, zoid),
                                   zoid->max_health > 0 ? (float)zoid->health/zoid->max_health : 1.f);
        if (lod == 0 && (!near || dbgZoidColi)) ZoidSmallDisp(zoid);
        else {
            ZoidCoObjOFF(zoid);
            port_vs_display(zoid->type, zoid->joint, view);
        }
        port_paint_clear_instance();
    }
}

void ZoidAllDisp_vs3(void)
{
    f32 (*view)[4] = (f32 (*)[4])HSD_CObjGetViewingMtxPtr(camTmp->cobj);
    for (s32 i = 0; i < 16; i++) {
        ZoidState *zoid = &Zoid[i];
        Vec3 point;
        if (!zoid->joint || zoid->stel_state != 0) continue;
        s32 lod = camTmp->lod_flag;
        ZoidControlData *control = (ZoidControlData *)zoid->anim_data;
        if (zdClip(lod, view, zoid, &point)) continue;
        bool near = camTmp->zoid_distance[i] < (sCamNN == 4 ? 200.0f : (f32)control->detail_distance);
        port_paint_set_instance_ex(i, zoid->name, PORT_PAINT_OWNER(i, zoid),
                                   zoid->max_health > 0 ? (float)zoid->health/zoid->max_health : 1.f);
        if (lod == 0 && (!near || dbgZoidColi)) ZoidSmallDisp(zoid);
        else {
            ZoidCoObjOFF(zoid);
            port_vs_display(zoid->type, zoid->joint, view);
        }
        port_paint_clear_instance();
    }
    zdDispCursor();
}

void ZoidAllDispXLU_vs3(void)
{
    f32 (*view)[4] = (f32 (*)[4])HSD_CObjGetViewingMtxPtr(camTmp->cobj);
    for (s32 i = 0; i < 16; i++) {
        ZoidState *zoid = &Zoid[i];
        Vec3 point;
        if (!zoid->joint || zoid->stel_state != 1) continue;
        s32 lod = camTmp->lod_flag;
        ZoidControlData *control = (ZoidControlData *)zoid->anim_data;
        if (zdClip(lod, view, zoid, &point)) continue;
        bool near = camTmp->zoid_distance[i] < (sCamNN == 4 ? 200.0f : (f32)control->detail_distance);
        port_paint_set_instance_ex(i, zoid->name, PORT_PAINT_OWNER(i, zoid),
                                   zoid->max_health > 0 ? (float)zoid->health/zoid->max_health : 1.f);
        if (lod == 0 && (!near || dbgZoidColi)) ZoidSmallDisp(zoid);
        else {
            ZoidCoObjOFF(zoid);
            HSD_JObjDispAll(zoid->joint, 0, 2, 0);
            HSD_JObjDispAll(zoid->joint, 0, 4, 0);
        }
        port_paint_clear_instance();
    }
}

#define co ((CoObj *)object)
s32 zdShadowLo_vs3(void *shadow, u8 *object)
{
    if (!co || !co->joint || !shadow) return 1;
    u16 polygon = co->ground_polygon_index;
    if (polygon != 0xffff && grdcNormal[grdcPolygon[polygon].normal_index].y < 0.5) {
        HSD_JObjSetFlags(co->joint, 0x10);
        return 0;
    }
    HSD_JObjClearFlags(co->joint, 0x10);
    HSD_ShadowAddObject((HSD_Shadow *)shadow, co->joint);
    return 1;
}
#undef co

#define co ((CoObj *)object)
void zdShadowLoChk_vs3(void *shadow, u8 *object)
{
    if (!shadow || !co || !co->joint) return;
    f32 position[3];
    for (s32 i = 0; i < 3; ++i)
        position[i] = co->joint->matrix[i][3];
    u16 polygon;
    GroundMask filter = {{0x1B, 0, 0, 0}};
    f32 ground = sColPosAndY((Vec3 *)position, &polygon, &filter);
    bool ok = ground <= position[1];
    if (polygon != 0xffff && grdcNormal[grdcPolygon[polygon].normal_index].y < 0.5)
        ok = false;
    if (!ok) HSD_JObjSetFlags(co->joint, 0x10);
    else {
        HSD_JObjClearFlags(co->joint, 0x10);
        HSD_ShadowAddObject((HSD_Shadow *)shadow, co->joint);
    }
}
#undef co

void ZoidShadowLo_vs3(void *shadow, ZoidState *zoid)
{
    s32 i;

    if (shadow != (void *)0 && zoid->joint != (void *)0) {
        if (zdShadowLo(shadow, zoid->bust_coobj) != 0) {
            if (zdShadowLo(shadow, zoid->neck_coobj) != 0) {
                zdShadowLo(shadow, zoid->head_coobj);
            }
        }
        zdShadowLo(shadow, zoid->hip_coobj);
        for (i = 0; i < 8; i++) {
            zdShadowLo(shadow, zoid->tail_coobjs[i]);
        }
        zdShadowLo(shadow, zoid->l_arm1_coobj);
        zdShadowLo(shadow, zoid->l_arm2_coobj);
        zdShadowLo(shadow, zoid->r_arm1_coobj);
        zdShadowLo(shadow, zoid->r_arm2_coobj);
        zdShadowLo(shadow, zoid->l_leg1_coobj);
        zdShadowLo(shadow, zoid->l_leg2_coobj);
        zdShadowLo(shadow, zoid->r_leg1_coobj);
        zdShadowLo(shadow, zoid->r_leg2_coobj);
        zdShadowLoChk(shadow, zoid->l_foot_coobj);
        zdShadowLoChk(shadow, zoid->r_foot_coobj);
    }
}

static void zdLinearAnimAllBak1_vs3(HSD_JObj *joint, JointPose *pose)
{
    if (!joint || !pose) return;
    for (s32 i = 0; i < 3; ++i)
        for (s32 j = 0; j < 4; ++j)
            joint->matrix[i][j] = pose->matrix[i][j];
    joint->translation = pose->translation;
    joint->scale = pose->scale;
    for (s32 i = 0; i < 3; ++i) joint->rotation[i] = pose->rotation[i];
    sGlobal2Local(joint);
    joint->translation = pose->translation;
    joint->scale = pose->scale;
    for (s32 i = 0; i < 3; ++i) joint->rotation[i] = pose->rotation[i];
    HSD_JObj *child = joint->child;
    JointPose *child_pose = pose->child;
    while (child && child_pose) {
        zdLinearAnimAllBak1_vs3(child, child_pose);
        child = child->next;
        child_pose = child_pose->next;
    }
}

void zdChgNormal_vs3(ZoidState *zoid)
{
    if (!zoid || !zoid->joint) return;
    ZoidVs3Ext *ext = zoid_vs3(zoid);
    ZoidControlData *control = (ZoidControlData *)zoid->anim_data;
    Vec3 before, after;
    GroundMask mask = {{0x1f, 0, 0, 0}};
    ext->field_1c14 = 1;
    zdSetXYZ(zoid);
    sMakeMatrix(zoid->joint);
    zdGetBodyPt(zoid, &before);
    ZoidSetAnim(zoid, 1);
    zdLinierTm(zoid, 30);
    zoid->height_offset_speed = 0.0f;
    zoid->displacement[1] = 0.0f;
    f32 ground = sColPosLessAndY_vs3((Vec3 *)zoid->position, 0, &mask, zoid->field_1AA8);
    f32 depth = ground - zoid->position[1];
    if (depth > 0.0f) {
        zoid->field_1C24[1] = ground;
        zoid->position[1] = ground;
        zoid->height_offset -= depth;
    }
    zoid->height_offset = 0.0f;
    zdSetXYZ(zoid);
    HSD_JObjAnimAll(zoid->joint);
    sMakeMatrix(zoid->joint);
    zdGetBodyPt(zoid, &after);
    depth = after.y - before.y;
    if (ext->flight_mode_170 || !zoid->ai_active || depth > 0.0f)
        zoid->height_offset -= depth;
    zdSetXYZ2_vs3(zoid);
    if (zoid->pose)
        zdLinearAnimAllBak1_vs3(zoid->joint->child, zoid->pose->child);
    sMakeMatrix(zoid->joint);
    ik3dOn(zoid, &zoid->feet[2]);
    ik3dOn(zoid, &zoid->feet[3]);
    bool front = control->field_00F4 != 2 && !(((u8 *)zoid->slider_info)[0x70b] & 8);
    if (front) {
        ik3dOn(zoid, &zoid->feet[0]);
        ik3dOn(zoid, &zoid->feet[1]);
    }
    zdLinierReset(zoid, zoid->feet[2].joint);
    zdLinierReset(zoid, zoid->feet[3].joint);
    if (front) {
        zdLinierReset(zoid, zoid->feet[0].joint);
        zdLinierReset(zoid, zoid->feet[1].joint);
    }
    zoid->action = 0;
    zoid->requested_action = 0;
    zoid->displacement[0] = zoid->displacement[2] = 0.0f;
}

void sdZoidAll_vs3(void)
{
    // The second check preserves the original wrapped sdTest + 0x3c guard.
    if (nowShadow == 1 && sdTest && (unsigned long long)sdTest != (unsigned long long)-0x3c && sdTest->models[0]) {
        ((SdDObjV2 *)sdTest->models[0]->display_object)->mobj->pe->z_comp = 1;
        for (s32 i = 0; i < 16; ++i) sdZoidParts(&Zoid[i]);
    }
}

#undef Zoid
}
#endif
