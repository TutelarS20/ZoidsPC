#ifndef ZOIDS_AI_UNIT_INTERNAL_H
#define ZOIDS_AI_UNIT_INTERNAL_H

#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "types.h"
#include "ai_trace.h"
#ifdef ZOIDS_PORT64
#include "../../port/src/port_game.h"
#include "../../port/src/port_debug.h"
#include "../zoid/zoid_vs3.h"
#endif
#define ZoidState ZoidStateV3
#define ZoidStateSizeCheck ZoidStateSizeCheckV3
#define FootJoint FootJointV3
#define FootJointSizeCheck FootJointSizeCheckV3
#define Zoid ZoidV3
#include "zoid3.h"
#undef ZoidState
#undef ZoidStateSizeCheck
#undef FootJoint
#undef FootJointSizeCheck
#undef Zoid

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
    u8 pad_0000[0x20];
    s32 type;
    u8 pad_0024[0x34];
    HSD_JObj *joint;
    u8 pad_0044[0x130];
    s32 field_0150;
    s32 health;
    s32 max_health;
    s16 option_type;
    u8 pad_0156[0x5D2];
    u8 hip_coobj[0xA8];
    u8 pad_0768[0xC2C];
    s32 face_lock;
    u8 pad_12A4[0x58];
    s32 weapon_mount;
    u8 pad_1300[8];
    s32 field_1374;
    u8 pad_130C[0x754];
    f32 field_1A78;
    HSD_JObj *field_1A7C;
    f32 field_1A80[3];
    u8 pad_19F8[4];
    f32 field_1A9C[3];
    u8 pad_1A08[0x84];
    FootJoint feet[4];
    u8 pad_1B20[0x18];
    s32 death_pending;
    s32 field_1BE4;
    u8 pad_1B40[0x10];
    f32 ground_height;
    u8 pad_1B4C[8];
    s32 field_1BFC;
    s32 foot_contacts;
    s32 grounded;
    u8 pad_1B60[8];
    f32 position[3];
    f32 field_1C24[3];
    u8 pad_1B80[4];
    s32 field_1C34;
    u8 pad_1B88[0x18];
    f32 step_heading;
    u8 pad_1BA4[0x1C];
    f32 heading;
    f32 high_angle;
    u8 pad_1BC8[0x58];
    f32 launch_velocity[3];
    u8 us_pad_1C2C[0xC];
    f32 knockback[3];
    f32 field_1D20[3];
    f32 field_1D2C;
    f32 displacement[3];
    f32 speed;
    u8 pad_1C58[0x54];
    s32 field_1DA0;
    s32 requested_action;
    s32 action;
    s32 field_1DAC;
    s32 field_1DB0;
    s32 action_phase;
    s32 gene_frames;
    u8 pad_1CC8[4];
    s32 jump_phase;
    u8 pad_1CD0[0x10];
    s32 field_1DD4;
    u8 pad_1CE4[0xC];
    s32 attack_index;
    u8 pad_1CF4[0x54];
    s32 field_1E50;
    s32 field_1E54;
    u8 pad_1D50[4];
    s32 field_1E5C;
    u8 pad_1D58[0xC];
    s32 death_started;
    s32 lock_frames;
    u8 pad_1D6C[0x11];
    u8 slot;
    u8 pad_1D7E[1];
    u8 target_slot;
    u8 pad_1D80[0x14];
    u16 field_1EAE;
    u16 field_1EB0;
    u16 field_1EB2;
    u16 ground_polygon;
    u8 pad_1D9C[0x50];
    f32 distances[0x10];
    u8 pad_1E20[0x30];
    f32 target_angles[0x10];
    u8 pad_1E90[0x6C];
    u8 zp_gap_1F08[0x4];
    u16 *slider_info;
    u8 pad_1F00[0x28];
    void *field_2090;
    void *anim_data;
    struct ZoidAIState *ai;
    u8 pad_1F34[4];
    s32 field_20A0;
    u8 pad_1F3C[0x50];
} ZoidState;

typedef char ZoidStateSizeCheck[sizeof(ZoidState) == 0x2230 ? 1 : -1];
#ifdef ZOIDS_PORT64
static_assert(__builtin_offsetof(ZoidState, hip_coobj) == 0x770, "hip collision object offset");
static_assert(sizeof(((ZoidState *)0)->hip_coobj) == 0xa8, "hip collision object stride");
static_assert(__builtin_offsetof(ZoidState, field_1E50) == 0x1fcc, "attack status offset");
static_assert(__builtin_offsetof(ZoidState, field_1E54) == 0x1fd0, "attack status offset");
static_assert(__builtin_offsetof(ZoidState, field_1E5C) == 0x1fd8, "attack status offset");
#endif

extern ZoidState Zoid[16];


//STRUCTS_BEGIN
typedef struct AiData3 {
    s32 f00;
    u8 pad_0004[0x10];
    s32 f14;
    u8 pad_0018[0x10];
    s32 f28;
    s32 f2C;
    s16 f30;
    s16 f32;
    s16 f34;
    s16 f36;
    s16 f38;
    s16 f3A;
    s16 f3C;
    s16 f3E;
    s16 f40;
    s16 f42;
    s16 f44;
    s16 f46;
    s16 f48;
    s16 f4A;
    s32 f4C;
    s16 f50;
    s16 f52;
    s32 f54;
    s32 f58;
    s32 f5C;
    s32 f60;
    s32 f64;
    s32 f68;
    s32 f6C;
    s16 f70;
    s16 f72;
    s16 f74;
    s16 f76;
    s16 f78;
    s16 f7A;
    s16 f7C;
    s16 f7E;
    s16 f80;
    s16 f82;
    s16 f84;
    s16 f86;
    s16 f88;
    u8 pad_008A[0x2];
    s32 f8C;
    s32 f90;
    s32 f94;
    s32 f98;
    s32 f9C;
    s32 fA0;
    s32 fA4;
    s16 fA8;
    s16 fAA;
    s16 fAC;
    s16 fAE;
    s16 fB0;
    s16 fB2;
    s16 fB4;
    s16 fB6;
    s16 fB8;
    u8 pad_00BA[0x2];
    s32 fBC;
    s32 fC0;
    s32 fC4;
    s16 fC8;
    s16 fCA;
    u32 fCC;
    s16 fD0;
    s16 fD2;
    s16 fD4;
    s16 fD6;
    s16 fD8;
    s16 fDA;
    s16 fDC;
    s16 fDE;
    s32 fE0;
} AiData3;
typedef char AiData3SizeCheck[sizeof(AiData3) == 0xE4 ? 1 : -1];
typedef struct TeaAi {
    s8 f00;
    u8 f01;
    u8 f02;
    u8 f03;
    u8 f04;
    s8 f05;
    u8 pad_0006[0x1];
    s8 f07;
    u8 pad_0008[0x1];
    s8 f09;
    s8 f0A;
    u8 pad_000B[0x1];
    s8 f0C;
    u8 pad_000D[0x2];
    s8 f0F;
    s8 f10;
    s8 f11;
    s8 f12;
    s8 f13;
    u8 pad_0014[0x1];
    u8 f15;
    u8 f16;
    u8 f17;
    u8 f18;
    s8 f19;
    u8 pad_001A[0x7];
    u8 f21;
    u8 f22;
    u8 f23;
    u8 pad_0024[0x1];
    s8 f25;
    s8 f26;
    s8 f27;
    s16 f28;
    s8 f2A;
    u8 f2B;
    u8 pad_002C[0x2];
    s16 f2E;
    s16 f30;
    s16 f32;
    u8 f34;
    u8 pad_0035[0x1];
    s16 f36;
    s8 f38;
    u8 pad_0039[0x1];
    s16 f3A;
    s16 f3C;
    s16 f3E;
    u8 f40;
    u8 pad_0041[0x1];
    s16 f42;
    s16 f44;
    u8 pad_0046[0x2];
    s16 f48;
    s16 f4A;
    s16 f4C;
    u8 pad_004E[0x2];
    s16 f50;
    u8 pad_0052[0x2];
    s16 f54;
    u8 pad_0056[0x2];
    s16 f58;
    s16 f5A;
    s16 f5C;
    s16 f5E;
    s16 f60;
    s16 f62;
    s8 f64;
    u8 pad_0065[0x1];
    s16 f66[10];
    s16 f7A[10];
    u8 pad_008E[0x14];
    s16 fA2[10];
    s16 fB6[10];
    u8 pad_00CA[0x1];
    u8 fCB;
    u8 pad_00CC[0x2];
    u8 fCE;
    u8 pad_00CF[0x1];
    s16 fD0;
    u8 pad_00D2[0x3];
    u8 fD5;
    s16 fD6;
    u8 pad_00D8[0x4];
    s8 fDC;
    s8 fDD;
    s16 fDE;
    u8 pad_00E0[0x2];
    u8 fE2;
    u8 pad_00E3[0x1];
    s16 fE4;
    u8 fE6;
    u8 pad_00E7[0x1];
    s16 fE8;
    s16 fEA;
    s16 fEC;
    u8 fEE;
    u8 fEF;
    s16 fF0;
    u8 fF2;
    u8 fF3;
    u8 pad_00F4[0x54];
#ifdef ZOIDS_PORT64
    /* VS III's file and per-slot record extend through offset 0x15f. */
    u8 vs3_tail_0148[0x18];
#endif
} TeaAi;
#ifdef ZOIDS_PORT64
typedef char TeaAiSizeCheck[sizeof(TeaAi) == 0x160 ? 1 : -1];
typedef char TeaAiTailOffsetCheck[__builtin_offsetof(TeaAi, vs3_tail_0148) == 0x148 ? 1 : -1];
#else
typedef char TeaAiSizeCheck[sizeof(TeaAi) == 0x148 ? 1 : -1];
#endif
typedef struct TeaPart {
    u8 pad_0000[0x5C];
    s32 f5C;
    u8 pad_0060[0xC4];
} TeaPart;
typedef char TeaPartSizeCheck[sizeof(TeaPart) == 0x124 ? 1 : -1];
typedef struct TeaBullet {
    u8 pad_0000[0xE];
    s16 f0E;
    u8 pad_0010[0x2];
    s16 f12;
    u8 pad_0014[0x16];
    s16 f2A;
    u8 pad_002C[0x20];
} TeaBullet;
typedef char TeaBulletSizeCheck[sizeof(TeaBullet) == 0x4C ? 1 : -1];
typedef struct ZoidAIState3 {
    s32 nearest[16];
    u8 pad_0040[0x34];
    s32 f74;
    u8 pad_0078[0x18];
    s32 f90;
    u8 pad_0094[0x16C];
} ZoidAIState3;
typedef char ZoidAIState3SizeCheck[sizeof(ZoidAIState3) == 0x200 ? 1 : -1];
//STRUCTS_END
typedef struct TeaRelay { s8 b0; u8 b1; s16 f02[20]; s16 f2A[20]; s16 f52[20]; s16 f7A[20]; s16 fA2[20]; u8 pad[0x194 - 0xCA]; } TeaRelay;
typedef char TeaRelaySizeCheck[sizeof(TeaRelay) == 0x194 ? 1 : -1];
extern TeaRelay Tea_relaydat[];
extern s32 sReadPre(void);
extern s32 sprintf(char *buf, const char *fmt, ...);
extern s32 printf(const char *fmt, ...);
extern s32 puts(const char *s);
extern s32 fexistU(const char *path, s32 mode);
extern void *sReadFileU(const char *path, s32 mode);
extern void *memcpy(void *dst, const void *src, u32 size);
extern void free(void *p);
extern void zdAI_pointAng(s32 index, s32 a, s32 b, s32 *out_x, s32 *out_z);
extern void zdAI_goPoint(s32 index, f32 x, f32 z);
extern s32 zdAI_Look(s32 index);
extern f32 zdAI_lenPoint(s32 index, f32 x, f32 z);
extern void aiActSuspend_zoid(s16 index);
extern void zdAI_WaitMotion(s32 index, s32 motion);
extern s32 zdAI_IsAtack(s32 index);
extern void zdAI_Atack1(s32 index);
extern s32 aiObjectWall(s16 index, s16 degrees);
extern s16 aiNoWallSetPar(s16 index, s16 a);
extern void zdAI_RunAng(s32 index, s32 degrees);
extern void zdAI_StopAngRun(s32 index, s32 degrees);
typedef struct GameModeInfo3 { u8 pad_00[4]; s32 f04; s32 f08; } GameModeInfo3;
extern GameModeInfo3 GameMode;
extern f32 zdAI_goY(s32 index, s32 degrees, f32 distance);
extern void zdAI_Jump(s32 index);
extern s32 aiDontMove(s32 index);
extern void aiActFlightZoidLow(s16 index);
extern void aiActFlightZoidHigh(s16 index);
extern s32 zdAI_coHead(s32 index);
extern s32 zdAI_IsTurn(s32 index);
extern void zdAI_Step(s32 index, s32 degrees);
extern void zdAI_WeaponChgSlot(s32 index, s32 slot);
extern s32 zdAI_angPoint(s32 index, f32 x, f32 z);
extern void zdAI_SetLockZoid(s32 index);
extern s32 aiZoidRunTargetAttain(s16 index);
extern void aiZoidRun_ResetCommand(s16 index);
extern void zdAI_stopNow(s32 index);
extern void zdAI_setHigh(s32 index, s32 flag);
extern void aiZoidRunMode(s16 index, s16 a, s16 b, s16 c);
extern void zdAI_SetAngleON(s32 index, s32 degrees);
extern void zdAI_SetAngleSpd(s32 index, s32 speed);
extern void zdAI_SetLen(s32 index, f32 distance);
extern void zdAI_SetLenIn(s32 index, f32 distance);
extern void zdAI_SetLenOut(s32 index, f32 distance);
extern void DEV_EXPRINT(char *msg, s32 index);
extern void aiWepAtck(s16 index);
extern s32 zdAI_IsFire(s32 index);
extern s32 zdAI_IsTarget(s32 index);
extern s32 zdAI_IsAtackMineN(s32 index);
extern void aiOpt1Use(s16 index);
extern f64 __fabs(f64 value);
extern void aiWepChange(s16 index);
extern s32 aiActSuspend_Partner(s16 a, s16 b);
extern s32 aiActSuspend_FarWep(s16 index);
extern s32 aiActSuspend_SquarelyPerson(s16 index, s16 param);
extern void aiZoidRun(s16 index);
extern s32 zdAI_WarningArea(s32 index);
extern void zdAI_SetLenIn(s32 index, f32 distance);
extern s32 zdAI_goWall(s32 index, s32 distance, s32 degrees);
extern s32 zdAI_lenStep(s32 index);
extern s32 zdAI_freeAng(s32 index, s32 angle);
extern void aiZoidRunWallEscape(s16 index);
typedef struct TeaZoid { u8 pad_000[0x34 - 0x0];
 u8 us_pad_0034[0x14];
 u8 pad_000_us[0x6B2 - 0x34]; s16 f6C6; u8 pad_6B4[0x7E8 - 0x6B4]; } TeaZoid;
typedef char TeaZoidSizeCheck[sizeof(TeaZoid) == 0x7FC ? 1 : -1];
extern TeaZoid Tea_zoiddat[];
extern void OSReport(const char *fmt, ...);
extern void ZeroMemory(void *address, u32 size);
extern void TEA_SetTimerInit(void);
extern s32 TEA_aitypeload(s16 index, s16 type);
extern void *sReadFileLenU(char *name, s32 usb, s32 *size);
extern void zdAI_setSpeed(s32 index, s32 speed);
extern s32 zdAI_WeaponSlotGetID(s32 index, s32 slot);
extern s32 zdAI_WeaponSlotBullet(s32 index, s32 slot);
extern s32 zdAI_cmpHigh(s32 index);
extern s32 aiWepSearchSlot(s32 index, s32 type_a, s32 type_b);
extern s16 aiNextWeaponScan(s32 index);
extern void aiWepChangeManual(s16 index);
extern s32 zdAI_SearchEnemy(s32 index);
extern s32 zdAI_AngZoidME2(s32 index, s32 target);
extern void zdAI_TargetSet(s32 index, s32 target);
extern void zdAI_SetZoid0(s32 index, s32 target);
extern s32 aiEnemyRaderSight(s16 index, s16 dist, s16 ang);
extern s32 aiEnemySupplement_AfterMove(s16 index);
extern void zdAI_rotPoint(s32 index, f32 x, f32 z, f32 distance, f32 angle);
extern void zdAI_WaitMotion(s32 index, s32 motion);
extern TeaAi Tea_aidat[];
extern TeaPart Tea_partsdat[];
extern TeaBullet Tea_bulletdat[];
extern s32 zdAI_WeaponGetID(s32 index);
extern s32 sWeaponGetMountIndex(ZoidState *zoid, s32 selected);
#ifdef ZOIDS_PORT64
extern s32 zdAI_WeaponMountReady_vs3(s32 index);
#endif
extern void zdAI_WeaponFire1(s32 index);
extern void zdAI_WeaponFireON(s32 index);
extern s64 OSGetTime(void);
extern u32 __OSBusClock;
#ifndef ZOIDS_PORT64
__asm__(".set __OSBusClock, 0x800000F8"); /* port64: a real variable in the port layer */
#endif
#ifdef ZOIDS_PORT64
#include "battle_ai.h"
#endif
static inline s64 ai_random_sample(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return battle_ai_random();
#endif
    return (OSGetTime() * 8) / ((__OSBusClock / 4) / 125000);
}
extern void aiZoidJump(s16 index);
extern void aiZoidStep(s16 index, s16 a);
extern void zdAI_Run(s32 index, s32 degrees);

extern s32 zdAI_WeaponChg(s32 index);
extern s32 zdAI_WeaponBullet(s32 index);

s32 aiEnemyRaderSight(s16 index, s16 dist, s16 ang);
s32 TEA_aitypeload(s16 index, s16 type);
s16 aiEnemySearch_ReturnDistance(s32 index);
s32 aiTerritoryCheck(s32 index);
void aiTargetFinalDestinationMode(s16 index);
void aiActOrbitChk(s32 index);
void aiZoidRunWallEscape(s16 index);
void aiZoidRunMode(s16 index, s16 a, s16 b, s16 c);
void aiZoidStep(s16 index, s16 deg);
void aiZoidJump(s16 index);
s32 aiActSuspend_FarWepStep(s16 index);
s32 aiActSuspend_FarWep(s16 index);
s32 aiActSuspend_EnemyAtck(s16 index);
s32 aiActSuspend_ObstaclePrecipice(s16 index, s16 param);
s32 aiActSuspend_Obstacle(s16 index, s16 param);
#include "ai_unit_vs3_internal.h"
s32 aiActSuspend_ZoidStoped(s16 index);
s32 aiActSuspend_EnemySupplement(s16 index);
void aiWepAtck(s16 index);
void aiWepAtckFire(s32 index);
s32 aiNextWeapon(s32 index);
void aiWepChange(s16 index);
void aiWepChangeManual(s16 index);
void aiGrapAtck(s16 index);
s32 aiActSuspend_ObstacleFlight(s16 index, s16 param);
void aiFlightProc(s32 index);
extern AiData3 aiDat[16];

extern s32 aiCom[7];
extern s32 DEV_PRT_BUF[20];

#endif
