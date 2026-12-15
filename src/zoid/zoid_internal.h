#ifndef ZOIDS_ZOID_INTERNAL_H
#define ZOIDS_ZOID_INTERNAL_H

/* Private Battle Legends split; include inside the zoid units' C linkage block. */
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

#define ZOID_VS3_SHARED_HELPERS
#include "zoid_vs3_internal.h"
#undef ZOID_VS3_SHARED_HELPERS
typedef char ZoidStateSizeCheck[sizeof(ZoidState) == 0x2230 ? 1 : -1];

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
extern PartDat3 Tea_partsdat[];
extern Weapon3 sWeapon[100];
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
extern u8 sCamera[];
extern CamTmpV2 *camTmp;
extern void *binB(void *pack, s32 index);
extern void camVoiceOn(s32 person, s32 voice);
extern void sWeaponMount(s32 part, ZoidState *zoid, s32 slot, s32 mount);
extern void zdOptionUse3(ZoidState *zoid);
extern f32 sColRealPt(Vec3 *start, Vec3 *end, GroundMask *mask);
extern u32 PSMTXInverse(Mtx src, Mtx inv);
extern void zdCoObjMtxI(void *object);
extern void HSD_MtxGetRotation(f32 matrix[3][4], Vec3 *rotation);
extern void HSD_MtxGetScale(f32 matrix[3][4], Vec3 *scale);
extern void HSD_MtxGetTranslate(Mtx matrix, Vec3 *translation);
extern s32 HSD_MtxInverseConcat(Mtx inverse, Mtx source, Mtx destination);
extern void PSMTXCopy(f32 source[3][4], f32 destination[3][4]);
void ZoidAllPutXZ(void);
typedef struct CoObj3 {
    HSD_JObj *joint;
    HSD_JObj *base_joint;
    f32 minimum_scale;
    f32 maximum_scale;
    f32 radius;
    u8 pad_14[0x54];
    s32 health;
    s32 maximum_health;
} CoObj3;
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
extern MapInfoV2 mgI;
extern char *getenv(const char *name);
extern float strtof(const char *text, char **end);
extern void port_log(const char *fmt, ...);

extern u64 Zoid[16 * sizeof(ZoidState) / sizeof(u64)];
extern GameZoidV2 GameZoid[16];
extern f32 zdColPosY(f32 *point, u16 *selector);
extern void HSD_ShadowAddObject(HSD_Shadow *shadow, HSD_JObj *joint);
extern void PSMTXConcat(f32 a[3][4], f32 b[3][4], f32 ab[3][4]);
extern void PSMTXMultVec(f32 matrix[3][4], Vec3 *source, Vec3 *destination);
extern void angLimit(f32 *angle);
extern void sLinier3d(f32 *current, f32 *target, f32 fraction);
extern void PSMTXRotRad(f32 m[3][4], s8 axis, f32 rad);
extern void PSMTXMultVecSR(f32 m[3][4], Vec3 *src, Vec3 *dst);
extern f32 sinf(f32 x);
extern f32 cosf(f32 x);
extern void HSD_JObjClearFlags(HSD_JObj *joint, u32 flags);
extern void HSD_JObjSetFlags(HSD_JObj *joint, u32 flags);
extern void HSD_JObjDisp(HSD_JObj *jobj, void *mtx, u32 flags, u32 rendermode);
extern void sGlobal2Local(HSD_JObj *joint);
extern f32 sLenPoint3dR(f32 *point);
extern void HSD_JObjReqAnimAll(HSD_JObj *joint, f32 frame);
extern void HSD_JObjAnimAll(HSD_JObj *joint);
extern u32 zdsMotTBL[1338];
extern void HSD_JObjDispAll(HSD_JObj *joint, void *a, s32 b, s32 c);
void zdWeaponForceFireOnOff_(ZoidState *zoid, s32 selected, s32 on);
extern void HSD_JObjSetMtxDirtySub(HSD_JObj *joint);
#ifdef ZOIDS_PORT64
extern u32 port_gx_exchange_kind(u32 kind);
#define PORT_ZOID_KIND_BEGIN() u32 port_zoid_kind = port_gx_exchange_kind(5)
#define PORT_ZOID_KIND_END() port_gx_exchange_kind(port_zoid_kind)
#else
#define PORT_ZOID_KIND_BEGIN()
#define PORT_ZOID_KIND_END()
#endif

/* zoid_voice.cpp */
void zdVoiceScG(ZoidState *zoid, s32 voice);

/* zoid_shadow.cpp */
void ZoidShadowLo(void *shadow, ZoidState *zoid);

/* zoid_effects.cpp */
void zdEffectMount(ZoidState *zoid, s32 mount, s32 effect);
void zdSmokeRecv(ZoidState *zoid);

/* zoid_ground.cpp */
f32 zdPosY(ZoidState *zoid, u16 *selector);
f32 zdGetBasePoly(ZoidState *zoid, f32 *point);

/* zoid_damage.cpp */
s32 ZoidZdCoAtack(void *atk, ZoidState *zoid, s32 effect, s32 flags);
s32 zdAtkZdZdDmgHp(ZoidState *zoid);
void ZoidCoAtackDmg(ZoidState *attacker, void *attack, ZoidState *zoid, s32 flag);
s32 ZoidWpCoAtk(void *attack, ZoidState *zoid, s32 effect, s32 damage);
void ZoidCoWpAtackDmg(Weapon3 *weapon, void *co, ZoidState *zoid);

/* zoid_collision.cpp */
void ZoidCoObjOFF(ZoidState *zoid);
void ZoidCoObjMtxI(ZoidState *zoid);
f32 HSD_JObjGetScaleX(HSD_JObj *jobj);

/* zoid_anim.cpp */
void ZoidCopyMatReset(ZoidState *zoid);
s32 zdGetAnimNum(ZoidState *zoid, HSD_JObj *joint);
void ZoidSetAnim(ZoidState *zoid, s32 animation);
void zdLinierTm(ZoidState *zoid, s32 duration);
void calcBaseF(ZoidState *zoid);
void zdLinierReset(ZoidState *zoid, HSD_JObj *joint);

/* zoid_ik.cpp */
void ik3d(ZoidState *zoid, FootJoint *foot);
void ik3dOn(ZoidState *zoid, FootJoint *foot);
void sSetRxRzF(ZoidState *zoid, FootJoint *front, FootJoint *back, f32 *rx, f32 *rz);
void chkDeep(FootJoint *foot, s32 *found, f32 *minimum);
void chkDeepCo(void *coobj, s32 *found, f32 *depth);
void calcBaseB(ZoidState *zoid);

/* zoid_init.cpp */
void ZoidWeaponPurge(ZoidState *zoid);
f32 HSD_JObjGetTranslationY(HSD_JObj *jobj);
s32 ZoidInit_(ZoidState *zoid, s32 type, s32 usb);
s32 ZoidInit(ZoidState *zoid, s32 type);
s32 ZoidInitC(ZoidState *zoid, s32 type, s32 color);

/* zoid_loadout.cpp */
void zdLoadOption(ZoidState *zoid, s32 part);

/* zoid_display.cpp */
void ZoidAllDisp(void);
s32 ZoidColor(ZoidState *zoid, s32 color, s32 mode);

/* zoid_weapon_mount.cpp */
s32 zdWeaponWpON(ZoidState *zoid, WeaponMount *mount);
s32 zdWeaponWpOFF(ZoidState *zoid, WeaponMount *mount);
s32 zdWeaponWpForceOFF(ZoidState *zoid, WeaponMount *mount);
void zdSearchSight(ZoidState *zoid, s32 index);
s32 zdWp1Slider(ZoidState *zoid, s32 index, s32 flag);
s32 zdWpSlider(ZoidState *zoid, s32 slot);
s32 zdWeaponNow(ZoidState *zoid);
s32 zdWeaponColor(ZoidState *zoid, s32 slot, s32 color);

/* zoid_weapon_fire.cpp */
void zdWeaponFire1(ZoidState *zoid);
void zdWeaponFireOFF(ZoidState *zoid);

/* zoid_target.cpp */
void zdWeaponSightClearAll(ZoidState *zoid);

/* zoid_pose.cpp */
f32 absf(f32 value);
void zdChgNormal(ZoidState *zoid);

#endif
