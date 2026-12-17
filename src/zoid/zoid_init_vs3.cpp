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
#include "../../port/include/port_host.h"
#include "../../port/src/net_internal.h"
#include "../../port/src/net_zoids.h"
#include "../../port/game/net_zoids_load.h"
void mission_reset_origins(void);
void mission_origin(int slot, u8 source, u32 source_id);
void port_paint_set_instance_ex(int id, const char *model, int owner, float hp_ratio);
void port_paint_clear_instance(void);
#include "zoid_vs3.h"
#include "../ai/ai_motion_vs3.h"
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

/* VS III init code split out of zoid.cpp (see docs/CODE-LAYOUT.md). */
#include "game_mode.h"

extern s32 gameStartF;
extern s32 gametime;
extern s32 bitTBL[];

extern s32 sprintf(char *buffer, const char *format, ...);
extern void OSReport(const char *format, ...);
extern void __assert(const char *file, s32 line, const char *expr);
extern void MemCpy(u8 *source, u8 *destination, s32 size);
extern void free(void *ptr);
extern void sMakeMatrix(HSD_JObj *joint);
extern void ZoidCopyAnim(ZoidState *zoid);
extern s32 usbForce;
extern s32 sZoidHG;
extern s32 fexistU(char *name, s32 usb);
extern HSD_Archive *TEA_USBFileArchiveLoad(char *name, void **data);
extern HSD_Archive *sLoad(char *name, void **data);
extern void *LoadArc2USB(char *name);
extern void Str2Lows(char *name);
extern HSD_JObj *HSD_JObjLoadJoint(HSD_JObjDesc *description);
extern s32 jobjAnim(HSD_JObj *joint);
extern JointPose *makeJobj(void);
extern void stCopyObj(HSD_JObj *joint, JointPose *pose);
extern void stCopyMatMobj(HSD_JObj *joint, JointPose *pose);
extern HSD_JObj *searchJoint(ZoidState *zoid, const char *name);
extern void searchJointFoot(ZoidState *zoid, FootJoint *foot, const char *name);
extern void searchJointCoObj(ZoidState *zoid, void *part, const char *name, HSD_JObj *joint);
extern void zdCalcCoDmg(ZoidState *zoid);
extern void HiddenParts(HSD_JObj *joint, s32 hidden);
extern void *getAnimAobj(HSD_JObj *joint);
extern void ZoidInitParam(ZoidState *zoid);
extern void *malloc2(u32 size);
extern void ZeroMemory(void *data, u32 size);
extern u8 *sReadFileLenU(char *name, s32 usb, s32 *length);
extern void paramInit(void *control);
extern char *strcpy(char *dst, const char *src);
extern void ZoidPurge(ZoidState *zoid);
extern void HSD_JObjAddAnimAll(HSD_JObj *joint, void *a, void *b, void *c);

#define ZS32(off) (*(s32 *)((u8 *)zoid + (off)))
#define ZJ(off) (*(HSD_JObj **)((u8 *)zoid + (off)))
#define CS32(c, off) (*(s32 *)((u8 *)(c) + (off)))
extern s32 sWeaponEndF(s32 weapon);
extern s32 sWeaponGetAnim(s32 weapon);
extern void sWeaponLoopOFF(s32 weapon);
extern void sWeaponSetAnim(s32 weapon, s32 animation);
extern void sWeaponStopOFF(s32 weapon);
extern void zdWeaponChg(ZoidState *zoid);
extern void zdWeaponFireON_(ZoidState *zoid, s32 selected);
extern void sWeaponLoopON(s32 weapon);
extern void zdWeaponFireVoice(ZoidState *zoid);
extern void zdWeaponFireOFF_(ZoidState *zoid, s32 mount);
extern s32 sWeaponStopF(s32 weapon);
extern void ZoidLinerAnimNextXor(HSD_JObj *joint, JointPose *pose, f32 fraction, ZoidState *zoid);
extern void zdSetXYZ(ZoidState *zoid);
extern void zdSearchTop1(f32 *top, HSD_JObj *joint);
extern s32 zdWp1SliderN(ZoidState *zoid, s32 index, s32 value);
extern void zdCoObjOFF(void *object);
extern void sdDisp1(HSD_JObj *joint);
extern void ftSmoke(ZoidState *zoid, FootJoint *foot, s32 frame);
extern s32 sWeaponColor(s32 weapon, s32 color, s32 unused);
extern void ik3dAnim(ZoidState *zoid, FootJoint *foot);
extern void sEffectSet(s32 type, s32 mode, f32 *position, HSD_JObj *source, struct ZoidState *zoid);
extern s32 ZoidColor(ZoidState *zoid, s32 color, s32 flags);
extern void ZoidSetAnim(ZoidState *z, s32 n);
extern void HSD_AObjSetRate(HSD_AObj *animation, f32 value);
extern void HSD_AObjSetCurrentFrame(HSD_AObj *animation, f32 frame);
extern HSD_JObj *jobjWithAobj(HSD_JObj *joint);
extern JointPose *stSearchJobj(HSD_JObj *joint, JointPose *pose, HSD_JObj *target);
extern void ZoidCopyAnim1(HSD_JObj *joint, JointPose *pose);
extern JointPose *zdSearchBAK(HSD_JObj *joint, JointPose *pose, HSD_JObj *target);
extern void *steMobj;
extern ModelArchive *steFile;
extern void ZoidCopyMatSet(ZoidState *zoid, void *material);
extern void zdWeaponSightClear(ZoidState *zoid, s32 selected);
extern void ZoidCopyMatRet(ZoidState *zoid);
extern ModelArchive *csrFile;
extern ModelArchive *sdTest;
extern s32 csrDispON;
extern s32 csrNum;
extern void jobjDispAll(HSD_JObj *joint);
extern s32 gameEndF;
extern void zdVoiceSc(ZoidState *z, s32 no);
extern void stCopyMatRet(HSD_JObj *joint, JointPose *pose);
extern void stCopyMatReset(HSD_JObj *joint, JointPose *pose);
extern void zdWeaponForceFire1_(ZoidState *zoid, s32 selected);

extern u32 zdsMotTBL[1338];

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

typedef struct ZoidInfo1 {
    s32 type;
    s16 additional_parts[3];
    u8 reserved_0A[0xE];
    s16 weapon_slots[10];
    s16 weapon_parts[10];
    s8 weapon_colors[10];
    s16 option;
    u8 code_hi;
    u8 reserved_4D;
    u8 code_lo;
} ZoidInfo1;

typedef struct MapUnitV2 {
    u8 pad_00[0x20];
    s32 kind;
    u8 pad_24[0xB0 - 0x24];
    s32 x;
    s32 heading;
    s32 z;
    s8 enabled;
    u8 pad_BD[3];
    s32 info;
    u8 pad_C4[0x10C - 0xC4];
    u8 f10C;
    u8 pad_10D;
    u8 f10E;
    u8 pad_10F[2];
    s8 field_111;
    u8 pad_112[0x24C - 0x112];
} MapUnitV2;
typedef struct MapGeneV2 {
    s8 active;
    u8 pad_01[3];
    s32 info;
    u8 pad_08[0x58 - 0x08];
    s32 x;
    s32 z;
    s32 frames;
    s32 count;
} MapGeneV2;
typedef struct MapInfoV2 {
    u8 pad_00[0x12C];
    MapUnitV2 units[17];
    u8 pad_2838[0x2C6C - 0x2838];
    MapGeneV2 genes[10];
} MapInfoV2;

extern GameZoidV2 GameZoid[16];
extern MapInfoV2 mgI;
extern void port_log(const char *fmt, ...);
#ifdef ZOIDS_PORT64
extern "C" int port_net_prepare_mission_map(void)
{
    for (int i = 1; i <= 4; ++i) {
        MapUnitV2 &unit = mgI.units[i];
        port_log("LAN: M021 MapUnit[%d] offset=0x%x kind=%d enabled=%d species=%d pos=(%d,%d) heading=%d\n",
                 i, 0x12C + i * 0x24C, unit.kind, unit.enabled,
                 unit.info, unit.x, unit.z, unit.heading);
    }
    MapUnitV2 &enemy = mgI.units[1];
    MapUnitV2 &first = mgI.units[2];
    MapUnitV2 &second = mgI.units[3];
    MapUnitV2 &third = mgI.units[4];
    if (enemy.kind != 3 || enemy.enabled != 0 ||
        first.kind != 1 || first.enabled != 1 || first.info != 63 ||
        second.kind != 1 || second.enabled != 0 || second.info != 63 ||
        third.kind != 1 || third.enabled != 0 || third.info != 0)
        return 0;
    second.enabled = 1;
    second.field_111 = 0; /* MapUnit human 0 materializes on odd Zoid 1. */
    port_log("LAN: M021 enabling only MapUnit[2] (Shadow Fox); human field_111=%d\n",
             second.field_111);
    return 1;
}
#endif
extern char *getenv(const char *name);
extern "C" s32 port_menu_scene_active(void);
extern f32 zdColPosY(f32 *point, u16 *selector);
extern s32 ZoidColor(ZoidState *zoid, s32 color, s32 flags);
extern void ZoidInit1(ZoidState *zoid, s32 index, s32 team);
extern s32 infoLoadZoid0(ZoidState *zoid, void *info);
extern s32 infoLoadZoid1(ZoidState *zoid, void *info);
extern s32 infoLoadZoid(ZoidState *zoid, void *info);

#include "zoid_vs3_internal.h"

#ifdef ZOIDS_PORT64
extern s32 sCamNN;
s32 ZoidInit__vs3(ZoidState *zoid, s32 type, s32 usb)
{
    char path[120];
    AI3 *ai;
    void *data;
    HSD_JObj *look;
    ZoidControlData *control;
    ModelAnimationTable *scene;
    HSD_Archive *archive;
    s32 j;
    s32 i;
    CameraMountInfo *entry;
    u8 *buf2;
    u8 *cam;
    u8 *slider;

    if (usbForce != 0) {
        usb = 1;
    }
    HSD_JObj *look2;
    ZoidPurge(zoid);
    *zoid_vs3(zoid) = {};
    zoid_vs3(zoid)->ground_object_1eb8 = -1;
    zoid->attack_index = 0;
    zoid->field_1E9A = 0;
    ZS32(ZS_1D94) = 0;
    data = 0;
    bool low = false;
    if (sCamNN == 4) {
        sprintf(path, "zoid/low/%s.dat", Tea_zoiddat[type].model_name);
        low = fexistU(path, usb) != 0;
    }
    if (!low) sprintf(path, lit_586, Tea_zoiddat[type].model_name);
    OSReport("%s\n", path);
    if (fexistU(path, usb) == 0) {
        return 0;
    }
    if (usb != 0) {
        archive = TEA_USBFileArchiveLoad(path, &data);
    } else {
        archive = sLoad(path, &data);
    }
    zoid->archive = archive;
    zoid->type = type;
    if (archive == (void *)0) {
        return 0;
    }
    HSD_ArchiveLoadDepends(archive, 0, 0, 0);
    HSD_ArchiveResolveReference(archive, 0);
    zoid->field_003C = (void *)data;
    scene = (ModelAnimationTable *)HSD_ArchiveGetPublicAddress(archive, "scene_data");
    zoid->animations = scene;
    if (scene == (void *)0) {
        ZoidPurge(zoid);
        return 0;
    }
    strcpy(zoid->name, Tea_zoiddat[type].model_name);
    Str2Lows(zoid->name);
    sprintf(path, "zoid/%s_b.dat", Tea_zoiddat[type].model_name);
    if (usb != 0) {
        zoid->field_0038 = LoadArc2USB(path);
    } else {
        zoid->field_0038 = LoadArc2(path);
    }
    if (zoid->field_0038 == 0) {
        ZoidPurge(zoid);
        return 0;
    }
    if (scene->models != 0) {
        zoid->joint = HSD_JObjLoadJoint(scene->models[0]->joint);
        HSD_JObjAddAnimAll(zoid->joint,
                           scene->models[0]->joint_animations != 0 ? scene->models[0]->joint_animations[0] : (void *)0,
                           scene->models[0]->material_animations != 0 ? scene->models[0]->material_animations[0] : (void *)0,
                           scene->models[0]->shape_animations != 0 ? scene->models[0]->shape_animations[0] : (void *)0);
    }
    jobjAnim(zoid->joint);
    sMakeMatrix(zoid->joint);
    zoid->pose = makeJobj();
    stCopyObj(zoid->joint, zoid->pose);
    stCopyMatMobj(zoid->joint, zoid->pose);
    ZoidCopyAnim(zoid);
    char *names[28] = {
        "mtp_0_joint", "mtp_1_joint", "mtp_2_joint", "mtp_3_joint", "mtp_4_joint", "mtp_5_joint", "mtp_6_joint",
        "mtp_7_joint", "mtp_8_joint", "mtp_9_joint", "BUST1_joint", "HIP1_joint", "L_ARM1_joint", "R_ARM1_joint",
        "L_ARM2_joint", "R_ARM2_joint", "L_HAND_joint", "R_HAND_joint", "NECK1_joint", "HEAD1_joint", "L_LEG1_joint",
        "L_LEG2_joint", "R_LEG1_joint", "R_LEG2_joint", "L_FOOT_joint", "R_FOOT_joint", "TEAL1_joint", 0
    };
    for (i = 0; i < 30; i++) {
        zoid->weapon_slots[i].joint = 0;
    }
    for (i = 0; names[i] != 0; i++) {
        zoid->weapon_slots[i].joint = searchJoint(zoid, names[i]);
    }
    ZJ(P64SZ(0x1B44, 0x1DB8)) = searchJoint(zoid, "scope_joint");
    zoid->f_base_joint = searchJoint(zoid, "f_base_joint");
    zoid->b_base_joint = searchJoint(zoid, "b_base_joint");
    if (zoid->f_base_joint == 0) {
        zoid->f_base_joint = searchJoint(zoid, "base_joint");
    }
    if (zoid->b_base_joint == 0) {
        zoid->b_base_joint = searchJoint(zoid, "base_joint");
    }
    zoid->foot_count = 0;
    searchJointFoot(zoid, &zoid->feet[0], "R_glove_joint");
    searchJointFoot(zoid, &zoid->feet[1], "L_glove_joint");
    searchJointFoot(zoid, &zoid->feet[2], "R_shoe_joint");
    searchJointFoot(zoid, &zoid->feet[3], "L_shoe_joint");
    zoid->field_1ACC = searchJoint(zoid, "senter_joint");
    if (zoid->field_1ACC != 0) {
        zoid->senter_translation_y = HSD_JObjGetTranslationY(zoid->field_1ACC);
        zoid->senter_translation_z = HSD_JObjGetTranslationZ(zoid->field_1ACC);
    }
    ZJ(P64SZ(0x1260, 0x13D0)) = searchJoint(zoid, "berut1_joint");
    ZJ(P64SZ(0x1264, 0x13D8)) = searchJoint(zoid, "cap_joint");
    ZJ(P64SZ(0x1268, 0x13E0)) = searchJoint(zoid, "collar_joint");
    ZJ(P64SZ(0x126C, 0x13E8)) = searchJoint(zoid, "jacket_joint");
    ZJ(P64SZ(0x1270, 0x13F0)) = searchJoint(zoid, "berut1_joint");
    zoid->tail_base_joints[0] = searchJoint(zoid, "fly_joint");
    for (i = 1; i < 8; i++) {
        zoid->tail_base_joints[i] = zoid->tail_base_joints[0];
    }
    ZJ(P64SZ(0x80, 0xA8)) = searchJoint(zoid, "to_fly_joint");
    ZJ(P64SZ(0x9C, 0xC8)) = searchJoint(zoid, "to_to_fly_joint");
    ZJ(P64SZ(0xB8, 0xE8)) = searchJoint(zoid, "to_to_to_fly_joint");
    ZJ(P64SZ(0xD4, 0x108)) = searchJoint(zoid, "to_to_to_to_fly_joint");
    ZJ(P64SZ(0xF0, 0x128)) = searchJoint(zoid, "to_to_to_to_to_fly_joint");
    ZJ(P64SZ(0x10C, 0x148)) = searchJoint(zoid, "to_to_to_to_to_to_fly_joint");
    ZJ(P64SZ(0x128, 0x168)) = searchJoint(zoid, "to_to_to_to_to_to_to_fly_joint");
    ZJ(P64SZ(0x144, 0x188)) = zoid->tail_base_joints[0];
    zoid->buckle_joint = searchJoint(zoid, "buckle_joint");
    ZJ(P64SZ(0x1A34, 0x1C80)) = searchJoint(zoid, "berut1_joint");
    ZJ(P64SZ(0x1A38, 0x1C88)) = searchJoint(zoid, "jacket_joint");
    ZJ(P64SZ(0x1A3C, 0x1C90)) = searchJoint(zoid, "collar_joint");
    ZJ(P64SZ(0x1A40, 0x1C98)) = searchJoint(zoid, "NAVEL_joint");
    zoid_vs3(zoid)->target_joint_1ae4 = searchJoint(zoid, "target_joint");
    searchJointCoObj(zoid, zoid->body_coobj, "c_BODY_joint", ZJ(P64SZ(0x1260, 0x13D0)));
    searchJointCoObj(zoid, zoid->head_coobj, "c_head_joint", ZJ(P64SZ(0x1264, 0x13D8)));
    searchJointCoObj(zoid, zoid->neck_coobj, "c_neck_joint", ZJ(P64SZ(0x1268, 0x13E0)));
    searchJointCoObj(zoid, zoid->bust_coobj, "c_bust_joint", ZJ(P64SZ(0x126C, 0x13E8)));
    searchJointCoObj(zoid, zoid->hip_coobj, "c_hip_joint", ZJ(P64SZ(0x1270, 0x13F0)));
    searchJointCoObj(zoid, zoid->tail_coobjs[0], "c_tail_joint", zoid->tail_base_joints[0]);
    char tail[200];
    for (i = 1; i < 8; i++) {
        sprintf(tail, "c_tail%d_joint", i);
        searchJointCoObj(zoid, zoid->tail_coobjs[i], tail, zoid->tail_base_joints[i]);
    }
    searchJointCoObj(zoid, zoid->l_arm1_coobj, "c_l_arm1_joint", zoid->feet[1].joint);
    searchJointCoObj(zoid, zoid->l_arm2_coobj, "c_l_arm2_joint", zoid->feet[1].joint);
    searchJointCoObj(zoid, zoid->r_arm1_coobj, "c_r_arm1_joint", zoid->feet[0].joint);
    searchJointCoObj(zoid, zoid->r_arm2_coobj, "c_r_arm2_joint", zoid->feet[0].joint);
    searchJointCoObj(zoid, zoid->l_leg1_coobj, "c_l_leg1_joint", zoid->feet[3].joint);
    searchJointCoObj(zoid, zoid->l_leg2_coobj, "c_l_leg2_joint", zoid->feet[3].joint);
    searchJointCoObj(zoid, zoid->r_leg1_coobj, "c_r_leg1_joint", zoid->feet[2].joint);
    searchJointCoObj(zoid, zoid->r_leg2_coobj, "c_r_leg2_joint", zoid->feet[2].joint);
    searchJointCoObj(zoid, zoid->l_foot_coobj, "c_l_foot_joint", zoid->feet[3].joint);
    searchJointCoObj(zoid, zoid->r_foot_coobj, "c_r_foot_joint", zoid->feet[2].joint);
    zdCalcCoDmg(zoid);
    static char *tbl[6] = { "L_spip_joint", "R_spip_joint", "L_spik_joint", "R_spik_joint", "up_WP_joint", "att_E_joint" };
    for (i = 0; i < 6; i++) {
        zoid->spik_joints[i] = searchJoint(zoid, tbl[i]);
        OSReport("joint spik [%s] is %s \n", tbl[i], zoid->spik_joints[i] != 0 ? "on " : "off");
    }
    char attack[200];
    for (i = 0; i < 10; i++) {
        sprintf(attack, "a_%1d_joint", i);
        zoid->attack_objects[i].joint = searchJoint(zoid, attack);
        HiddenParts(zoid->attack_objects[i].joint, 1);
    }
    OSReport("atack... read ! ok \n");
    if (zoid->joint != 0) {
        zoid->aobj = (HSD_AObj *)getAnimAobj(zoid->joint->child);
    }
    *(f32 *)((u8 *)zoid + ZS_1B40) = 1.0f + zoid->senter_translation_y;
    ZS32(ZS_1D90) = 2;
    zoid->field_1EF8 = Tea_zoiddat[type].radar_range;
    ZoidInitParam(zoid);

    s32 length;
    sprintf(path, "zoid/idp/zoid_%03d.prm", port_vs_base_id(type));
#ifdef ZOIDS_PORT64
    s32 control_size = PORT_IS_VS3 ? 0x750 : 0x710;
    buf2 = (u8 *)malloc2(control_size);
#else
    buf2 = (u8 *)malloc2(0x710);
#endif
    control = (ZoidControlData *)buf2;
    zoid->anim_data = control;
    if (control != 0) {
#ifdef ZOIDS_PORT64
        ZeroMemory(buf2, control_size);
#else
        ZeroMemory(buf2, 0x710);
#endif
        paramInit(control);
        buf2 = sReadFileLenU(path, usb, &length);
        if (buf2 == 0) {
            sprintf(path, "zoid/%s.prm", Tea_zoiddat[type].model_name);
            buf2 = sReadFileLenU(path, usb, &length);
        }
        if (buf2 != 0) {
            if (port_vs_base_id(type) != type)
                OSReport("mods: battle variant %d model=%s control=%s joint=%d hp=%d\n",
                         type, Tea_zoiddat[type].model_name, path, zoid->joint != 0, zoid->max_health);
            MemCpy(buf2, (u8 *)control, length);
            free(buf2);
        }
        if (CS32(control, 0x190) == 0) {
            CS32(control, 0x190) = 4;
        }
        if (CS32(control, 0xD0) == 0) {
            CS32(control, 0xD0) = 40;
        }
        if (CS32(control, 0xD4) == 0) {
            CS32(control, 0xD4) = 150;
        }
        if (CS32(control, 0xD8) == 0) {
            CS32(control, 0xD8) = 150;
        }
        if (CS32(control, 0xE4) == 0) {
            CS32(control, 0xE4) = 15;
        }
        if (CS32(control, 0x308) == 0) {
            CS32(control, 0x308) = 250;
        }
#ifdef ZOIDS_PORT64
        if (PORT_IS_VS3)
            ZoidInitControlDefaults_vs3(control);
        // Movement reads the per-instance IDP again every frame, after the catalog preview.
        if (const PortVsVariant *v = port_vs_variant(type)) {
            if (v->speed) CS32(control, 0xBC) = v->speed;
            if (v->turn) CS32(control, 0xC4) = v->turn;
        }
#endif
        for (i = 4; i < 10; i++) {
            control->field_0140[i] = 0;
        }
    }
    zoid->weapon_mount = -1;
    zoid->selected_weapon_mount = 1;
    ai = (AI3 *)malloc2(sizeof(*ai));
    if (ai != 0) {
        ZeroMemory(ai, sizeof(*ai));
        ai->move_speed = 1.0f;
        ai->run_timer = 60;
        zoid->ai = (ZoidAIState *)ai;
    }
    u8 *data2;
    s32 length2;
    sprintf(path, "zoid/mdp/%s.cam", Tea_zoiddat[type].model_name);
    zoid->field_2090 = malloc2(0x164);
    if (zoid->field_2090 != 0) {
        cam = (u8 *)zoid->field_2090;
        ZeroMemory(cam, 0x164);
        if (CS32(cam, 0x158) == 0) {
            CS32(cam, 0x158) = 60;
        }
        if (CS32(cam, 0x15C) == 0) {
            CS32(cam, 0x15C) = 90;
        }
        if (CS32(cam, 0x160) == 0) {
            CS32(cam, 0x160) = 120;
        }
        data2 = sReadFileLenU(path, usb, &length2);
        if (data2 != 0) {
            MemCpy(data2, (u8 *)zoid->field_2090, length2);
            free(data2);
        }
    }
    if (zoid->field_2090 != 0) {
        for (i = 0; i < 20; i++) {
            s32 angles[20] = { 180, 172, 171, 204, 180, 205, 153, 180, 180, 158, 214, 153, 221, 157, 221, 148, 220, 230, 140, 180 };
            s32 distances[20] = { 32, 17, 14, 27, 34, 20, 15, 23, 1, 14, 32, 36, 21, 41, 68, 41, 91, 22, 25, 6 };
            s32 heights[20] = { 39, 28, 27, 30, 41, 35, 30, 43, 35, 24, 38, 40, 46, 50, 65, 63, 85, 30, 30, 40 };
            entry = (CameraMountInfo *)((sptr)zoid->field_2090 + i * 16);
            if (entry->height == 0 || (entry->joint_slot != -1 && zoid->weapon_slots[entry->joint_slot].joint == 0)) {
                entry->angle = angles[i];
                entry->height = heights[i];
                entry->distance = distances[i];
                if (*(void **)((u8 *)zoid + ZS_1948) != 0) {
                    entry->joint_slot = 19;
                } else {
                    for (j = 0; j < 27; j++) {
                        if (zoid->weapon_slots[j].joint != 0) {
                            entry->joint_slot = j;
                            break;
                        }
                    }
                }
            }
            if (entry->angle == 0) {
                entry->angle = 180;
            }
            if (entry->height == 0) {
                entry->height = 30;
            }
            if (entry->distance == 0) {
                entry->distance = 10;
            }
        }
        if (CS32(zoid->field_2090, 0x154) == 0) {
            CS32(zoid->field_2090, 0x154) = 90;
        }
    }
    for (i = 0; i < 20; i++) {
        zoid->slider_positions[i] = 0;
    }
    s32 length3;
    sprintf(path, "zoid/mdp/%s.p_a", Tea_zoiddat[type].model_name);
#ifdef ZOIDS_PORT64
    s32 slider_size = PORT_IS_VS3 ? 0x752 : 0x732;
    slider = (u8 *)malloc2(slider_size);
#else
    slider = (u8 *)malloc2(0x732);
#endif
    zoid->slider_info = (u16 *)slider;
    if (slider != 0) {
#ifdef ZOIDS_PORT64
        ZeroMemory(slider, slider_size);
#else
        ZeroMemory(slider, 0x732);
#endif
        for (i = 0; i < 200; i++) {
            *(u16 *)((u8 *)zoid->slider_info + 0x142 + i * 2) = i;
            *((u8 *)zoid->slider_info + 0x2D2 + i) = 0;
            *((u8 *)zoid->slider_info + 0x39A + i) = 0;
            if (zdsMotTBL[i] & 0x20) {
                *((u8 *)zoid->slider_info + 0x2D2 + i) |= 8;
            }
            if (zdsMotTBL[i] & 0x10) {
                *((u8 *)zoid->slider_info + 0x2D2 + i) |= 4;
            }
            if (zdsMotTBL[i] & 0x40) {
                *((u8 *)zoid->slider_info + 0x2D2 + i) |= 2;
            }
            if (zdsMotTBL[i] & 0x4) {
                *((u8 *)zoid->slider_info + 0x2D2 + i) |= 1;
            }
            if (zdsMotTBL[i] & 0x8) {
                *((u8 *)zoid->slider_info + 0x2D2 + i) |= 0xF0;
            }
            if (zdsMotTBL[i] & 0x1) {
                *((u8 *)zoid->slider_info + 0x39A + i) |= 2;
            }
            if (zdsMotTBL[i] & 0x2) {
                *((u8 *)zoid->slider_info + 0x39A + i) |= 1;
            }
        }
        if (*(u16 *)((u8 *)zoid->slider_info + 0x702) == 0) {
            *(u16 *)((u8 *)zoid->slider_info + 0x702) = 18;
        }
        if (*(u16 *)((u8 *)zoid->slider_info + 0x706) == 0) {
            *(u16 *)((u8 *)zoid->slider_info + 0x706) = 18;
        }
        if (*(u16 *)((u8 *)zoid->slider_info + 0x704) == 0) {
            *(u16 *)((u8 *)zoid->slider_info + 0x704) = 30;
        }
        if (*(u16 *)((u8 *)zoid->slider_info + 0x708) == 0) {
            *(u16 *)((u8 *)zoid->slider_info + 0x708) = 30;
        }
    }
    if (zoid->slider_info != 0) {
        slider = sReadFileLenU(path, usb, &length3);
        if (slider != 0) {
            MemCpy(slider, (u8 *)zoid->slider_info, length3);
            free(slider);
        }
    }
    if (CS32(zoid->anim_data, 0xF4) != 2) {
        ZS32(ZS_1B34) = zoid->foot_count;
    } else {
        ZS32(ZS_1B34) = 2;
    }
    for (i = 0; i < 30; i++) {
        zoid->weapon_slots[i].weapon = -1;
    }
    for (i = 0; i < 20; i++) {
        zoid->weapon_mounts[i].active = 0;
        for (j = 0; j < 4; j++) {
            zoid->weapon_mounts[i].entries[j].slot = -1;
            zoid->weapon_mounts[i].entries[j].active = 0;
        }
        zoid->mount_extra[i].slot = -1;
        zoid->mount_extra[i].active = 0;
    }
    for (i = 0; i < 3; i++) {
        zoid->additional_parts[i] = -1;
    }
    HSD_JObj *buckle;
    buckle = zoid->buckle_joint;
    sMakeMatrix(zoid->joint);
    if (buckle != 0) {
        *(f32 *)((u8 *)zoid + ZS_1B50) = buckle->matrix[1][3] - zoid->joint->matrix[1][3];
    }
    look = 0;
    if (look == 0) look = *(HSD_JObj **)zoid->bust_coobj;
    if (look == 0) look = *(HSD_JObj **)zoid->hip_coobj;
    if (look == 0) look = *(HSD_JObj **)zoid->neck_coobj;
    if (look == 0) look = *(HSD_JObj **)zoid->head_coobj;
    if (look == 0) look = ZJ(P64SZ(0x1A34, 0x1C80));
    if (look == 0) look = ZJ(P64SZ(0x1A38, 0x1C88));
    if (look == 0) look = ZJ(P64SZ(0x1A3C, 0x1C90));
    if (look == 0) look = ZJ(P64SZ(0x1A30, 0x1C78));
    if (look == 0) look = ZJ(P64SZ(0x1A38, 0x1C88));
    if (look == 0) look = *(HSD_JObj **)zoid->body_coobj;
    if (look == 0) OSReport("jobjLook error \n");
    if (look == 0) look = zoid->joint;
    ZJ(P64SZ(0x19C4, 0x1BE0)) = look;
    ZoidControlData *ctrl2;
    ctrl2 = (ZoidControlData *)zoid->anim_data;
    switch (CS32(ctrl2, 0xFC)) {
    case 0:
        look2 = ZJ(P64SZ(0x1A40, 0x1C98));
        break;
    case 1:
        look2 = 0;
        break;
    case 2:
        look2 = ZJ(P64SZ(0x1A3C, 0x1C90));
        break;
    case 3:
        look2 = ZJ(P64SZ(0x1A38, 0x1C88));
        break;
    case 4:
        look2 = ZJ(P64SZ(0x1A34, 0x1C80));
        break;
    case 5:
        look2 = ZJ(P64SZ(0x1A30, 0x1C78));
        break;
    default:
        look2 = 0;
        break;
    }
    if (!look2) look2 = zoid->field_1ACC;
    if (!look2) look2 = zoid->buckle_joint;
    if (!look2) look2 = ZJ(P64SZ(0x1A34, 0x1C80));
    if (!look2) look2 = ZJ(P64SZ(0x1A38, 0x1C88));
    if (!look2) look2 = ZJ(P64SZ(0x1A3C, 0x1C90));
    if (!look2) look2 = ZJ(P64SZ(0x1A40, 0x1C98));
    if (!look2 && zoid->joint) look2 = zoid->joint->child;
    ZJ(P64SZ(0x19E8, 0x1C08)) = look2;
    ZS32(ZS_1CC4) = -1;
    ZS32(ZS_1CC8) = 0;
    OSReport("===================zoid OK============\n");
    return 1;
}


extern u64 Zoid[16 * sizeof(ZoidState) / sizeof(u64)];
#define Zoid ((ZoidState *)Zoid)
extern "C" void port_zoid_pose_forget(void);
void ZoidInitAll_vs3(void)
{
    s32 slots[17];
    s32 i, n, team, cnt = 0;
#ifdef ZOIDS_PORT64
    const int mission_lan = net_mission() == 21 && net_role() != NET_OFF &&
                            GameMode.game_type == 4 && GameMode.map == 21;
    /* M021's validated units[1] is positional only: it places the already
       loaded roster pilot at Zoid[0], even though that record is disabled. */
    const auto destino_no_previsto = [](s32 unit_index, s32 destination) {
        return unit_index != 1 || destination != 0;
    };
    if (GameMode.game_type == 1 && zoids_lobby_state() == ZOIDS_STATE_PREPARING) {
        port_zoid_pose_forget(); zoid_vs3_reset();
        zoids_init_attempt_units();
        return;
    }
    if (mission_lan) mission_reset_origins();
#endif
    port_zoid_pose_forget();
    zoid_vs3_reset();
    for (i = 0; i < 17; ++i) slots[i] = -1;
    if (GameMode.game_type == 9) {
        const char *zoidEnv = getenv("ZOIDS_DEMO_ZOID");
        const char *zoid2Env = getenv("ZOIDS_DEMO_ZOID2");
        s32 zoid0 = demo_env_int(zoidEnv, port_menu_scene_active() ? 34 : -1);
        s32 zoid1 = (zoid2Env && *zoid2Env)
            ? demo_env_int(zoid2Env, -1) : zoid0;
        for (i = 0; i < 16; ++i) GameZoid[i].type = -1;
        if (zoid0 >= 0 && zoid0 < 300 && zoid1 >= 0 && zoid1 < 300) {
            for (i = 0; i < 17; ++i) {
                MapUnitV2 *unit = &mgI.units[i];
                if (unit->kind == 1 && unit->enabled) {
                    /* In type 9, human 1 maps to battle side 0, human 0 to side 1. */
                    if (unit->field_111 == 1) unit->info = zoid0;
                    else if (unit->field_111 == 0) unit->info = zoid1;
                }
            }
        }
        if (port_menu_scene_active()) {
            /* A demo map can contain multiple units for either participant.
               Retain exactly one player-side spawn so delayed units cannot enter
               the menu composition later in the battle. */
            s32 keep = -1;
            for (i = 0; i < 17; ++i) {
                MapUnitV2 *unit = &mgI.units[i];
                if (unit->kind == 1 && unit->enabled && unit->field_111 == 1) {
                    keep = i;
                    break;
                }
            }
            if (keep < 0) {
                for (i = 0; i < 17; ++i) {
                    MapUnitV2 *unit = &mgI.units[i];
                    if (unit->kind == 1 && unit->enabled) {
                        keep = i;
                        break;
                    }
                }
            }
            for (i = 0; i < 17; ++i) {
                MapUnitV2 *unit = &mgI.units[i];
                if (unit->kind != 1) continue;
                if (i == keep) {
                    unit->enabled = 1;
                    unit->field_111 = 1;
                    // Keep the title scene unchanged outside explicit mesh captures.
                    const char *dump = getenv("ZOIDS_DUMP_ZOID");
                    unit->info = dump && *dump && zoid0 >= 0 && zoid0 < 300 &&
                                 Tea_zoiddat[zoid0].model_name[0] ? zoid0 : 34;
                } else {
                    unit->enabled = 0;
                }
            }
        }
    }
    for (i = 0; i < 16; ++i) {
        if (GameZoid[i].type == -1) continue;
        team = i >= 5;
        if (team == 1 && (GameMode.game_type == 1 || GameMode.game_type == 4)) continue;
        n = (i % 5) * 2 + team;
        if (GameMode.game_type == 5) {
            // VS3: unsure: converted GameZoid uses BL's 0x66-byte entry layout.
            team = *(s16 *)GameZoid[i].pad_5A;
            n = i;
        }
        ZoidInit1(&Zoid[n], i, team);
        if (GameMode.game_type == 5) Zoid[n].slot = team;
    }
    for (i = 0; i < 17; ++i) {
        MapUnitV2 *unit = &mgI.units[i];
        ZoidState *zoid = 0;
        if (unit->kind == 1 && unit->enabled) {
            s32 human = unit->field_111;
            n = human + 1;
            if (GameMode.game_type == 9) n &= 1;
#ifdef ZOIDS_PORT64
            if (mission_lan) {
                /* LAN reserves Zoid[0] for the roster and Zoid[1] for the
                   enabled map-human source; never probe beyond that slot. */
                if (human != 0 || n < 0 || n >= 16 || n != 1) {
                    port_log("LAN: rejecting human MapUnit[%d] field_111=%d (slot=%d)\n",
                             i, human, n);
                    continue;
                }
                if (Zoid[n].joint) {
                    port_log("LAN: rejecting occupied human slot %d from MapUnit[%d]\n",
                             n, i);
                    continue;
                }
            } else
#endif
            for (; n < 16 && Zoid[n].joint; n += 2) {}
#ifdef ZOIDS_PORT64
            if (mission_lan && (n < 0 || n >= 16)) continue;
#endif
            if (n >= 16) continue;
            zoid = &Zoid[n];
            if (port_menu_scene_active()) {
                ZoidInfo1 *scene_info = (ZoidInfo1 *)&unit->info;
                s32 part_index;
                /* Map-unit ZoidInfoV2.color is at +0x4F.  A player loadout
                   with no explicit color uses paint 1, not demo CPU paint 0. */
                ((u8 *)&unit->info)[0x4F] = 1;
                /* Type-9 map records carry randomized CPU equipment.  Keep the
                   Saber Tiger and its paint, but use its unequipped default. */
                for (part_index = 0; part_index < 3; ++part_index)
                    scene_info->additional_parts[part_index] = -1;
                for (part_index = 0; part_index < 10; ++part_index) {
                    scene_info->weapon_slots[part_index] = -1;
                    scene_info->weapon_parts[part_index] = -1;
                    scene_info->weapon_colors[part_index] = 0;
                }
                scene_info->option = -1;
            }
            s32 result = infoLoadZoid0(zoid, &unit->info);
            zoid->field_20A0 = unit->f10E + unit->f10C * 256;
            if (!result) continue;
            slots[i] = n;
            zoid->slot = (human + 1) & 1;
            zoid->gene_x = (s16)(u16)unit->x;
            zoid->gene_z = (s16)(u16)unit->z;
            zoid_vs3(zoid)->start_height_20ac = (s16)((u32)unit->x >> 16);
            zoid_vs3(zoid)->start_height_mode_20b0 = *(s8 *)((u8 *)unit + 0xBE);
            zoid->field_20BC = *(s8 *)((u8 *)unit + 0x1FA);
            zoid->field_20B4 = *(s8 *)((u8 *)unit + 0x1FB) * 60;
            zoid->field_20B8 = zoid->field_20B4;
        } else if (unit->kind == 3) {
#ifdef ZOIDS_PORT64
            if (mission_lan &&
                (cnt >= 16 || destino_no_previsto(i, cnt))) {
                port_log("LAN: rejecting unexpected positional unit[%d] destination=%d\n",
                         i, cnt);
                continue;
            }
#endif
            zoid = &Zoid[cnt++];
        } else if (unit->kind == 4) {
#ifdef ZOIDS_PORT64
            if (mission_lan) {
                port_log("LAN: rejecting unexpected kind-4 unit[%d]\n", i);
                continue;
            }
#endif
            zoid = &Zoid[2];
            zoid->field_20A0 = unit->f10E + unit->f10C * 256;
        }
        if (zoid) ZoidStartPos_vs3(zoid, unit);
#ifdef ZOIDS_PORT64
        /* kind 3 only places an already-created Zoid; never rewrite its origin. */
        if (mission_lan && unit->kind == 4 && zoid && zoid->joint)
            mission_origin((s32)(zoid - Zoid), 2, (u32)i); /* MAP_UNIT */
#endif
    }
    for (i = 0; i < 17; ++i) {
        MapUnitV2 *unit = &mgI.units[i];
        n = slots[i];
        if (unit->kind == 1 && unit->enabled && n != -1 && Zoid[n].joint)
            infoLoadZoid1(&Zoid[n], &unit->info);
#ifdef ZOIDS_PORT64
        if (mission_lan && unit->kind == 1 && unit->enabled &&
            n >= 0 && n < 16 && Zoid[n].joint)
            mission_origin(n, 1, (u32)i); /* HUMAN: loadout completed */
#endif
    }
    if (port_menu_scene_active()) {
        const char *pos = getenv("ZOIDS_SCENE_POS");
        const char *heading = getenv("ZOIDS_SCENE_HEADING");
        float x = -400.0f, z = 500.0f, hdeg = 135.0f;
        for (i = 0; i < 17; ++i) {
            n = slots[i];
            if (n < 0 || n >= 16 || !Zoid[n].joint || Zoid[n].slot != 0) continue;
            Zoid[n].position[0] = x;
            Zoid[n].position[2] = z;
            {
                float ground_pos[3];
                u16 selector = 0xFFFF;
                ground_pos[0] = x;
                ground_pos[1] = Zoid[n].position[1];
                ground_pos[2] = z;
                {
                    float ground_y = zdColPosY(ground_pos, &selector);
                    if (selector != 0xFFFF)
                        Zoid[n].position[1] = ground_y + 1.0f;
                    else
                        port_log("scene: default position ground lookup failed; retaining spawn y %.3f\n",
                                 Zoid[n].position[1]);
                }
            }
            if (pos && *pos) {
                const char *end = 0;
                if (scene_env_float(pos, &x, &end) && *end == ',' &&
                    scene_env_float(end + 1, &z, 0)) {
                    float ground_pos[3];
                    u16 selector = 0xFFFF;
                    Zoid[n].position[0] = x;
                    Zoid[n].position[2] = z;
                    ground_pos[0] = x;
                    ground_pos[1] = Zoid[n].position[1];
                    ground_pos[2] = z;
                    {
                        float ground_y = zdColPosY(ground_pos, &selector);
                        if (selector != 0xFFFF)
                            Zoid[n].position[1] = ground_y + 1.0f;
                        else
                            port_log("scene: ZOIDS_SCENE_POS ground lookup failed; retaining spawn y %.3f\n",
                                     Zoid[n].position[1]);
                    }
                } else {
                    port_log("scene: invalid ZOIDS_SCENE_POS; retaining default position\n");
                }
            }
            if (heading && *heading) {
                if (scene_env_float(heading, &hdeg, 0)) {
                    /* Explicit heading override. */
                } else {
                    port_log("scene: invalid ZOIDS_SCENE_HEADING; retaining default heading\n");
                }
            }
            Zoid[n].heading = hdeg * (3.14159265358979323846f / 180.0f);
            scene_log_effective(Zoid[n].position[0], Zoid[n].position[1],
                                Zoid[n].position[2],
                                Zoid[n].heading * (180.0f / 3.14159265358979323846f));
            break;
        }
    }
    {
        const char *force_color = getenv("ZOIDS_FORCE_COLOR");
        if (force_color && *force_color) {
            int color = 0, valid = 1;
            for (const char *p = force_color; *p; ++p) {
                if (*p < '0' || *p > '9' || color > 15) {
                    valid = 0;
                    break;
                }
                color = color * 10 + (*p - '0');
            }
            if (valid && color <= 15) {
                for (i = 0; i < 17; ++i) {
                    n = slots[i];
                    if (n >= 0 && n < 16 && Zoid[n].joint && Zoid[n].slot == 0) {
                        if (ZoidColor(&Zoid[n], color, 0))
                            port_log("ZOIDS_FORCE_COLOR=%d applied to side-0 Zoid %d\n", color, Zoid[n].type);
                        else
                            port_log("ZOIDS_FORCE_COLOR=%d unavailable for side-0 Zoid %d\n", color, Zoid[n].type);
                        break;
                    }
                }
            } else {
                port_log("ZOIDS_FORCE_COLOR ignored: expected 0..15\n");
            }
        }
    }
    if (PORT_IS_BL_CAMPAIGN) {
#ifdef ZOIDS_PORT64
        if (mission_lan) {
            s32 genes_needed = 0, genes_free = 0;
            for (i = 0; i < 10; ++i)
                if (mgI.genes[i].active != 0 && mgI.genes[i].count > 0)
                    ++genes_needed;
            for (n = 1; n < 16; n += 2)
                if (Zoid[n].joint == 0) ++genes_free;
            if (genes_needed > genes_free) {
                port_log("LAN: rejecting gene pool needed=%d free=%d\n",
                         genes_needed, genes_free);
                return;
            }
        }
#endif
        for (i = 0; i < 10; ++i) {
            MapGeneV2 *gene = &mgI.genes[i];
            ZoidState *zoid3;
            if (gene->active == 0 || gene->count <= 0)
                continue;
            for (n = 1; n < 16; n += 2) {
                if (Zoid[n].joint == 0)
                    break;
            }
            if (n >= 16) {
#ifdef ZOIDS_PORT64
                if (mission_lan)
                    port_log("LAN: rejecting full gene pool at gene[%d]\n", i);
#endif
                break;
            }
            zoid3 = &Zoid[n];
            infoLoadZoid(zoid3, &gene->info);
            zoid3->slot = 1;
            zoid3->gene_x = gene->x;
            zoid3->gene_z = gene->z;
            zoid_vs3(zoid3)->start_height_20ac = 0;
            zoid_vs3(zoid3)->start_height_mode_20b0 = 0;
            zoid3->position[0] = (f32)gene->x;
            zoid3->position[2] = (f32)gene->z;
            zoid3->position[1] = 100.0f;
            zoid3->position[1] = 1.0f + zdColPosY(zoid3->position, 0);
            zoid3->field_20BC = gene->count - 1;
            zoid3->field_20B4 = gene->frames * 60;
            zoid3->field_20B8 = zoid3->field_20B4;
#ifdef ZOIDS_PORT64
            if (mission_lan && zoid3->joint)
                mission_origin(n, 3, (u32)i); /* GENE */
#endif
        }
    }
    if (GameMode.game_type == 3) {
        Zoid[1].field_20A0 = Zoid[1].person + (GameMode.win == 0 ? 120 : 260);
        if (Zoid[1].anim_data && *(s32 *)((u8 *)Zoid[1].anim_data + 0xf8) == 3)
            Zoid[1].field_20A0 = Zoid[1].person + 500;
    }
    if (GameMode.game_type == 5)
        for (i = 0; i < 4; ++i)
            if (GameZoid[i].option) Zoid[i].field_20A0 = Zoid[i].person + 120;
    if (GameMode.game_type == 1 && Zoid[2].joint && Zoid[2].anim_data &&
        *(s32 *)((u8 *)Zoid[2].anim_data + 0xf8) == 3)
        Zoid[2].field_20A0 = Zoid[2].person + 500;
#ifdef ZOIDS_PORT64
    if (net_story_role() && net_role() && Zoid[2].joint) {
        bool positioned = false;
        for (int j = 0; j < 17; ++j)
            if (mgI.units[j].kind == 4) positioned = true;
        if (!positioned) {
            for (int k = 0; k < 3; ++k) Zoid[2].position[k] = Zoid[0].position[k];
            Zoid[2].position[0] += 35.f;
            Zoid[2].heading = Zoid[0].heading;
        }
    }
    if (mission_lan) {
        /* LAN roles occupy 0/1; materialized mission genes remain rival team,
           regardless of the normal odd-index gene assignment above. */
        for (i = 0; i < 16; ++i) {
            if (!Zoid[i].joint) continue;
            Zoid[i].slot = i <= 1 ? 0 : 1;
        }
    }
#endif
}
#undef Zoid
#endif

}
