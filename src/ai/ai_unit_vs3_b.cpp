#ifdef ZOIDS_PORT64
extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "types.h"
#include "ai_trace.h"
#ifdef ZOIDS_PORT64
#include "../../port/src/port_game.h"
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
typedef struct GameModeInfo3 { u8 pad_00[4]; s32 f04; s32 f08; } GameModeInfo3;
typedef struct ZoidAIState3 {
    s32 nearest[16];
    u8 pad_0040[0x34];
    s32 f74;
    u8 pad_0078[0x18];
    s32 f90;
    u8 pad_0094[0x16C];
} ZoidAIState3;
typedef char ZoidAIState3SizeCheck[sizeof(ZoidAIState3) == 0x200 ? 1 : -1];
typedef struct TeaZoid { u8 pad_000[0x34 - 0x0];
 u8 us_pad_0034[0x14];
 u8 pad_000_us[0x6B2 - 0x34]; s16 f6C6; u8 pad_6B4[0x7E8 - 0x6B4]; } TeaZoid;
typedef char TeaZoidSizeCheck[sizeof(TeaZoid) == 0x7FC ? 1 : -1];
extern s32 zdAI_Look(s32 index);
extern void aiActSuspend_zoid(s16 index);
extern s32 zdAI_IsAtack(s32 index);
extern void zdAI_Atack1(s32 index);
extern s16 aiNoWallSetPar(s16 index, s16 a);
extern void zdAI_RunAng(s32 index, s32 degrees);
extern void zdAI_StopAngRun(s32 index, s32 degrees);
extern GameModeInfo3 GameMode;
extern f32 zdAI_goY(s32 index, s32 degrees, f32 distance);
extern void zdAI_Jump(s32 index);
extern s32 aiDontMove(s32 index);
extern s32 zdAI_coHead(s32 index);
extern s32 zdAI_IsTurn(s32 index);
extern void zdAI_Step(s32 index, s32 degrees);
extern void zdAI_WeaponChgSlot(s32 index, s32 slot);
extern void zdAI_SetLockZoid(s32 index);
extern void aiZoidRun_ResetCommand(s16 index);
extern void zdAI_stopNow(s32 index);
extern void aiZoidRunMode(s16 index, s16 a, s16 b, s16 c);
extern void zdAI_SetAngleON(s32 index, s32 degrees);
extern void zdAI_SetAngleSpd(s32 index, s32 speed);
extern void zdAI_SetLen(s32 index, f32 distance);
extern void zdAI_SetLenIn(s32 index, f32 distance);
extern void zdAI_SetLenOut(s32 index, f32 distance);
extern void aiWepAtck(s16 index);
extern s32 zdAI_IsFire(s32 index);
extern s32 zdAI_IsTarget(s32 index);
extern s32 zdAI_IsAtackMineN(s32 index);
extern void aiOpt1Use(s16 index);
extern f64 __fabs(f64 value);
extern s32 zdAI_goWall(s32 index, s32 distance, s32 degrees);
extern s32 zdAI_lenStep(s32 index);
extern s32 zdAI_freeAng(s32 index, s32 angle);
extern void aiZoidRunWallEscape(s16 index);
extern TeaZoid Tea_zoiddat[];
extern s32 zdAI_WeaponSlotGetID(s32 index, s32 slot);
extern s32 zdAI_WeaponSlotBullet(s32 index, s32 slot);
extern s32 aiWepSearchSlot(s32 index, s32 type_a, s32 type_b);
extern s16 aiNextWeaponScan(s32 index);
extern void aiWepChangeManual(s16 index);
extern TeaAi Tea_aidat[];
extern TeaPart Tea_partsdat[];
extern TeaBullet Tea_bulletdat[];
extern s32 zdAI_WeaponGetID(s32 index);
extern s64 OSGetTime(void);
extern u32 __OSBusClock;
extern void aiZoidJump(s16 index);
extern void aiZoidStep(s16 index, s16 a);
extern void zdAI_Run(s32 index, s32 degrees);
extern s32 zdAI_WeaponChg(s32 index);
extern s32 zdAI_WeaponBullet(s32 index);
void aiZoidRunWallEscape(s16 index);
void aiZoidRunMode(s16 index, s16 a, s16 b, s16 c);
void aiZoidStep(s16 index, s16 deg);
void aiZoidJump(s16 index);
void aiWepAtck(s16 index);
void aiWepAtckFire(s32 index);
s32 aiNextWeapon(s32 index);
void aiWepChangeManual(s16 index);
void aiGrapAtck(s16 index);
extern AiData3 aiDat[16];
#include "ai_unit_vs3_internal.h"

#ifdef ZOIDS_PORT64
void aiZoidRunMode_vs3(s16 index, s16 a, s16 b, s16 c)
{
    s16 mode = a;
    s16 s1a = 0;
    s16 s18 = 1;
    s32 x14 = 0;
    s32 x10 = 0;
    s32 err = 0;
    s16 wep = 0;
    s16 bul = 0;
    s16 sign = 0;
    s16 sign2 = 0;
    s16 len = c;
    f64 d0;
    f64 d1;
    f64 d2;
    f64 d3;
    f64 d4;
    f64 d5;
    f64 d6;
    f64 d7;

    switch (b) {
    case 0:
        if (aiDat[index].fB6 < 9999 && aiDat[index].fB6 != -1) {
            d0 = (f64)aiDat[index].f42;
            if (__fabs(d0) < 30.0) {
                if (aiDat[index].fB6 > 300) {
                    zdAI_SetLenIn(index, 250.0f);
                    zdAI_SetAngleSpd(index, -40);
                } else if (aiDat[index].fB6 > 250) {
                    zdAI_SetLenIn(index, 200.0f);
                    zdAI_SetAngleSpd(index, 40);
                } else if (aiDat[index].fB6 > 200) {
                    zdAI_SetLenIn(index, 150.0f);
                    zdAI_SetAngleSpd(index, -30);
                } else if (aiDat[index].fB6 > 150) {
                    zdAI_SetLenIn(index, 100.0f);
                    zdAI_SetAngleSpd(index, 40);
                } else if (aiDat[index].fB6 > 100) {
                    zdAI_SetLenIn(index, 80.0f);
                    zdAI_SetAngleSpd(index, -50);
                } else if (aiDat[index].fB6 > 80) {
                    zdAI_SetLenIn(index, 50.0f);
                    zdAI_SetAngleSpd(index, 50);
                } else {
                    zdAI_SetLenIn(index, 1.0f);
                    if (aiDat[index].f42 < 0) {
                        zdAI_SetAngleON(index, -80);
                    } else {
                        zdAI_SetAngleON(index, 80);
                    }
                }
            } else if (aiDat[index].f84 > 0) {
                sign = aiDat[index].fB6;
                if ((s16)aiDat[index].fB6 < aiDat[index].f3E) {
                    zdAI_SetLenIn(index, 1.0f);
                    zdAI_SetAngleON(index, 180);
                } else {
                    zdAI_SetLenIn(index, (f32)aiDat[index].f3E);
                    if (Zoid[index].health < Zoid[index].field_0150) {
                        zdAI_SetAngleSpd(index, -30);
                    } else {
                        zdAI_SetAngleSpd(index, 10);
                    }
                }
                aiDat[index].f84 = Tea_aidat[index].f5E;
                aiDat[index].f84 = 180;
            } else {
                if (aiDat[index].f30 <= 0) {
                    zdAI_SetLenIn(index, (f32)aiDat[index].f3E);
                    zdAI_SetAngleON(index, 90);
                    aiDat[index].f30 = 240;
                } else {
                    zdAI_SetLenIn(index, (f32)aiDat[index].f3E);
                    zdAI_SetAngleON(index, 270);
                }
                aiDat[index].f84 = Tea_aidat[index].f5E;
                aiDat[index].f84 = 180;
            }
        } else {
            err = 1;
        }
        break;
    case 1:
        if (aiDat[index].fB6 < 9999 && aiDat[index].fB6 != -1) {
            if (aiDat[index].f88 <= 0) {
                d1 = (f64)aiDat[index].f42;
                if (__fabs(d1) < 30.0 && aiDat[index].fB6 < 120) {
                    if (aiDat[index].fB6 > 100) {
                        if (aiDat[index].f42 < 0) {
                            zdAI_SetAngleSpd(index, -50);
                        } else {
                            zdAI_SetAngleSpd(index, 50);
                        }
                    } else {
                        if (aiDat[index].f42 < 0) {
                            zdAI_SetAngleON(index, -120);
                        } else {
                            zdAI_SetAngleON(index, 120);
                        }
                    }
                    if (aiDat[index].fB6 < 40) {
                        zdAI_SetLenOut(index, 40.0f);
                    } else if (aiDat[index].fB6 < 60) {
                        zdAI_SetLenOut(index, 60.0f);
                    } else if (aiDat[index].fB6 < 80) {
                        zdAI_SetLenOut(index, 80.0f);
                    } else if (aiDat[index].fB6 < 100) {
                        zdAI_SetLenOut(index, 100.0f);
                    } else {
                        zdAI_SetLenOut(index, 120.0f);
                    }
                } else {
                    zdAI_SetLenOut(index, 100.0f);
                    d2 = (f64)aiDat[index].f42;
                    if (__fabs(d2) > 45.0) {
                        if (aiDat[index].f42 < 0) {
                            zdAI_SetAngleON(index, -120);
                        } else {
                            zdAI_SetAngleON(index, 120);
                        }
                    } else {
                        if (aiDat[index].f42 < 0) {
                            zdAI_SetAngleON(index, -90);
                        } else {
                            zdAI_SetAngleON(index, 90);
                        }
                    }
                }
                if (aiDat[index].f84 <= 0) {
                    aiDat[index].f84 = Tea_aidat[index].f5E;
                }
            }
        } else {
            err = 1;
        }
        break;
    case 2:
        zdAI_SetLockZoid(index);
        if (Tea_aidat[index].f05 == 0) {
            zdAI_SetAngleSpd(index, -10);
        } else {
            zdAI_SetAngleSpd(index, 10);
        }
        sign = sign;
        aiDat[index].f84 = Tea_aidat[index].f5E;
        break;
    case 3:
        if (aiDat[index].f64 != 0 || zdAI_coHead(index) != 0) {
            aiZoidRunWallEscape(index);
        } else {
            aiZoidRunWallEscape(index);
        }
        aiDat[index].f84 = 15;
        break;
    case 4:
        zdAI_SetAngleON(index, 180);
        aiDat[index].f84 = 18;
        break;
    case 5:
        if (aiDat[index].fB6 < 9999 && aiDat[index].fB6 != -1) {
            wep = zdAI_WeaponGetID(index);
            bul = Tea_partsdat[wep].f5C;
            zdAI_SetLenIn(index, (f32)Tea_bulletdat[bul].f0E);
            d3 = (f64)aiDat[index].f42;
            if (!(__fabs(d3) > 45.0)) {
                if (aiDat[index].f42 < 0) {
                    zdAI_SetAngleON(index, -90);
                } else {
                    zdAI_SetAngleON(index, 90);
                }
            }
            aiDat[index].f84 = Tea_aidat[index].f5E;
        } else {
            err = 1;
        }
        break;
    case 6:
        sign = 1;
        if (aiDat[index].fD0 % 30 < 15) {
            sign = -1;
        }
        if (aiDat[index].fB6 < 9999 && aiDat[index].fB6 != -1) {
            d4 = (f64)aiDat[index].f42;
            if (__fabs(d4) < 30.0 && len + 60 < aiDat[index].fB6) {
                if (aiDat[index].fB6 > 300) {
                    zdAI_SetLenIn(index, 250.0f);
                    zdAI_SetAngleSpd(index, -40);
                } else if (aiDat[index].fB6 > 250) {
                    zdAI_SetLenIn(index, 200.0f);
                    zdAI_SetAngleSpd(index, 40);
                } else if (aiDat[index].fB6 > 200) {
                    zdAI_SetLenIn(index, 150.0f);
                    zdAI_SetAngleSpd(index, -40);
                } else if (aiDat[index].fB6 > 150) {
                    zdAI_SetLenIn(index, 100.0f);
                    zdAI_SetAngleSpd(index, 40);
                } else if (aiDat[index].fB6 > 100) {
                    zdAI_SetLenIn(index, 80.0f);
                    zdAI_SetAngleSpd(index, -50);
                } else if (aiDat[index].fB6 > 80) {
                    zdAI_SetLenIn(index, 50.0f);
                    zdAI_SetAngleSpd(index, 50);
                } else {
                    zdAI_SetLenIn(index, 1.0f);
                    if (aiDat[index].f42 < 0) {
                        zdAI_SetAngleON(index, -90);
                    } else {
                        zdAI_SetAngleON(index, 90);
                    }
                }
            } else {
                zdAI_SetLen(index, (f32)len);
                zdAI_SetAngleSpd(index, sign * 10);
            }
            if (aiDat[index].f84 <= 0) {
                aiDat[index].f84 = Tea_aidat[index].f5E;
            }
            err = 0;
        } else {
            err = 1;
        }
        break;
    case 7:
        if (aiDat[index].fB6 < 9999 && aiDat[index].fB6 != -1) {
            if (aiDat[index].f30 <= 0) {
                sign = aiDat[index].fB6;
                if ((s16)aiDat[index].fB6 <= aiDat[index].f3E) {
                    zdAI_Look(index);
                    aiDat[index].f30 = 240;
                } else {
                    zdAI_SetLenIn(index, (f32)aiDat[index].f3E);
                    d5 = (f64)aiDat[index].f42;
                    if (!(__fabs(d5) > 45.0)) {
                        if (aiDat[index].f42 < 0) {
                            zdAI_SetAngleON(index, 80);
                        } else {
                            zdAI_SetAngleON(index, -80);
                        }
                    }
                }
                aiDat[index].f84 = Tea_aidat[index].f5E;
            }
        } else {
            err = 1;
        }
        break;
    case 8:
        sign2 = 1;
        if (aiDat[index].fD0 % 30 < 15) {
            sign2 = -1;
        }
        if (aiDat[index].fB6 < 9999 && aiDat[index].fB6 != -1) {
            if (len - 40 > aiDat[index].fB6) {
                if (aiDat[index].fB6 < 100) {
                    d6 = (f64)aiDat[index].f42;
                    if (__fabs(d6) < 30.0) {
                        if (aiDat[index].f42 < 0) {
                            zdAI_SetAngleON(index, -120);
                        } else {
                            zdAI_SetAngleON(index, 120);
                        }
                    } else {
                        if (aiDat[index].f42 < 0) {
                            zdAI_SetAngleSpd(index, -50);
                        } else {
                            zdAI_SetAngleSpd(index, 50);
                        }
                        zdAI_SetLen(index, (f32)len);
                        if (aiDat[index].f84 <= 0) {
                            aiDat[index].f84 = Tea_aidat[index].f5E;
                        }
                        break;
                    }
                } else {
                    if (aiDat[index].f42 < 0) {
                        zdAI_SetAngleON(index, -120);
                    } else {
                        zdAI_SetAngleON(index, 120);
                    }
                }
                if (aiDat[index].fB6 < 40) {
                    zdAI_SetLenOut(index, 40.0f);
                } else if (aiDat[index].fB6 < 60) {
                    zdAI_SetLenOut(index, 60.0f);
                } else if (aiDat[index].fB6 < 80) {
                    zdAI_SetLenOut(index, 80.0f);
                } else if (aiDat[index].fB6 < 100) {
                    zdAI_SetLenOut(index, 100.0f);
                } else {
                    zdAI_SetLenOut(index, 120.0f);
                }
            } else if (len + 40 < aiDat[index].fB6) {
                if (aiDat[index].fB6 > 300) {
                    zdAI_SetLenIn(index, 300.0f);
                    zdAI_SetAngleSpd(index, -50);
                } else if (aiDat[index].fB6 > 250) {
                    zdAI_SetLenIn(index, 250.0f);
                    zdAI_SetAngleSpd(index, 50);
                } else if (aiDat[index].fB6 > 200) {
                    zdAI_SetLenIn(index, 200.0f);
                    zdAI_SetAngleSpd(index, -40);
                } else if (aiDat[index].fB6 > 150) {
                    zdAI_SetLenIn(index, 150.0f);
                    zdAI_SetAngleSpd(index, 40);
                } else if (aiDat[index].fB6 > 120) {
                    zdAI_SetLenIn(index, 120.0f);
                    zdAI_SetAngleSpd(index, -50);
                } else if (aiDat[index].fB6 > 100) {
                    zdAI_SetLenIn(index, 100.0f);
                    zdAI_SetAngleSpd(index, 50);
                } else if (aiDat[index].fB6 > 80) {
                    zdAI_SetLenIn(index, 80.0f);
                    zdAI_SetAngleSpd(index, -50);
                } else if (aiDat[index].fB6 > 60) {
                    zdAI_SetLenIn(index, 60.0f);
                    zdAI_SetAngleSpd(index, 50);
                } else if (aiDat[index].fB6 > 40) {
                    zdAI_SetLenIn(index, 40.0f);
                    zdAI_SetAngleSpd(index, -50);
                } else {
                    zdAI_SetLenIn(index, 1.0f);
                    if (aiDat[index].f42 < 0) {
                        zdAI_SetAngleON(index, -120);
                    } else {
                        zdAI_SetAngleON(index, 120);
                    }
                }
            } else {
                zdAI_SetLen(index, (f32)len);
                d7 = (f64)aiDat[index].f42;
                if (__fabs(d7) < 30.0) {
                    if (aiDat[index].f42 < 0) {
                        zdAI_SetAngleON(index, -120);
                    } else {
                        zdAI_SetAngleON(index, 120);
                    }
                } else {
                    if (aiDat[index].f42 < 0) {
                        zdAI_SetAngleSpd(index, -50);
                    } else {
                        zdAI_SetAngleSpd(index, 50);
                    }
                }
            }
            if (aiDat[index].f84 <= 0) {
                aiDat[index].f84 = Tea_aidat[index].f5E;
            }
            err = 0;
        } else {
            err = 1;
        }
        break;
    default:
        break;
    }
    if (err) {
        aiDat[index].fD8 = 0;
        aiDat[index].fB8 = 0;
        aiZoidRun_ResetCommand(index);
    }
}
#endif

#ifdef ZOIDS_PORT64
void aiZoidStep_vs3(s16 index, s16 deg)
{
    // The original reads the clock twice even though the results are unused.
    (void)OSGetTime();
    (void)OSGetTime();
    if (aiDat[index].f7A > 0) return;
    if (Tea_aidat[index].fCE == 1) {
        aiDat[index].f7A = Tea_aidat[index].f5C;
        aiDat[index].fD8++;
        return;
    }
    s32 dist = zdAI_lenStep(index);
    s16 ang = deg < 0 ? deg + 360 : deg;
    bool check = GameMode.f04 == 2 && GameMode.f08 == 1;
    if (ai_vs3_extra[index].flight_e4) check = false;
    s16 height;
    s16 height_far = 0;
    if (check) {
        height = (s16)(s32)zdAI_goY(index, ang, (f32)(0.5 * (f32)dist));
        height_far = (s16)(s32)zdAI_goY(index, ang, (f32)(1.5 * (f32)dist));
    } else {
        height = (s16)(s32)zdAI_goY(index, ang, (f32)dist);
    }
    if (zdAI_goWall(index, Tea_aidat[index].f48, ang) == 1) return;
    if (height < -Tea_aidat[index].fD0) return;
    if (check) {
        if (height_far < -Tea_aidat[index].fD0) return;
        if ((s16)(s32)zdAI_goY(index, ang - 10, (f32)dist) < -Tea_aidat[index].fD0) return;
        if ((s16)(s32)zdAI_goY(index, ang + 10, (f32)dist) < -Tea_aidat[index].fD0) return;
    }
    zdAI_Step(index, deg);
    aiDat[index].f7A = Tea_aidat[index].f5C;
    aiDat[index].fD8++;
}
#endif

#ifdef ZOIDS_PORT64
void aiZoidJump_vs3(s16 index)
{
    if (Tea_aidat[index].fCE == 1) return;
    bool check = GameMode.f04 == 2 && GameMode.f08 == 1;
    s32 distance = check ? zdAI_lenStep(index) : 0;
    if (ai_vs3_extra[index].flight_e4) check = false;
    if (aiDat[index].f72 > 0) return;
    if (check) {
        const s32 angles[] = { 0, 180, 90, 270 };
        for (s32 i = 0; i < 4; ++i)
            if ((s16)(s32)zdAI_goY(index, angles[i], (f32)distance) < -Tea_aidat[index].fD0) return;
    }
    zdAI_Jump(index);
    aiDat[index].f72 = Tea_aidat[index].f5A;
}
#endif

#ifdef ZOIDS_PORT64
// VS3 aiDat+0xe4 is initialized from the VS3 zoid table's flight flag.
static s32 ai_vs3_flight(s16 index)
{
    return ((u8 *)Tea_zoiddat)[Zoid[index].type * 0x7fc + 0x7d2] == 1;
}

s32 aiActSuspend_FarWepStep_vs3(s16 index)
{
    s32 range = Tea_aidat[index].f44;
    if (range < 40) range = 50;
    if (aiDat[index].f32 == -1 || aiDat[index].f32 == 9999 ||
        aiDat[index].f32 > range || aiDontMove(index)) return 0;
    if (ai_vs3_flight(index)) {
        aiZoidStep(index, 90);
        aiOpt1Use(index);
        return 0;
    }
    if (!Tea_aidat[index].f19) return 0;
    aiOpt1Use(index);
    if (aiDat[index].fB6 >= 9999 || aiDat[index].fB6 == -1 ||
        aiDat[index].fB6 > (s32)(1.2 * (f64)aiDat[index].f3E) ||
        __fabs((f64)aiDat[index].f42) >= 30.0) {
        aiZoidStep(index, (Tea_aidat[index].f4A + aiDat[index].f36) % 360);
    } else if (aiDat[index].f3A < 0) {
        aiZoidStep(index, aiDat[index].f3A % 360 + 360);
    } else {
        aiZoidStep(index, aiDat[index].f3A % 360);
    }
    return 1;
}
#endif

#ifdef ZOIDS_PORT64
s32 aiActSuspend_FarWep_vs3(s16 index)
{
    s32 range = Tea_aidat[index].f44;
    s32 result = 0;
    const s32 flight = ai_vs3_extra[index].flight_e4;
    if (range < 40) range = 50;
    if (aiDat[index].f32 == -1 || aiDat[index].f32 == 9999 ||
        aiDat[index].f32 > range) return 0;
    if (flight && Tea_aidat[index].fDC && Tea_aidat[index].fDD)
        zdAI_setHigh_vs3(index, 1);
    if (Tea_aidat[index].f18 == 1) {
        aiOpt1Use(index);
        if (aiDat[index].fC0 == 0) {
            aiActSuspend_zoid(index);
            if (flight)
                zdAI_Run(index, (aiDat[index].f36 + 180) % 360);
            else
                zdAI_RunAng(index, aiDat[index].f36);
            aiWepAtck(index);
            result = 1;
            if ((OSGetTime() * 8) / ((__OSBusClock / 4) / 125000) % 100 == 0)
                return 1;
        }
        aiWepAtck(index);
    }
    if (aiDontMove(index)) return 0;
    if (Tea_aidat[index].f15 == 1 && aiDat[index].f88 < 1) {
        aiActSuspend_zoid(index);
        if (aiDat[index].fC0 == 0) {
            if (flight)
                zdAI_Run(index, (aiDat[index].f36 + 180) % 360);
            else
                zdAI_StopAngRun(index, aiDat[index].f36);
        } else {
            aiZoidRunMode(index, -1, 2, -1);
            result = 1;
        }
        aiDat[index].f30 = 180;
        aiDat[index].f82 = Tea_aidat[index].f50;
    }
    if (Tea_aidat[index].f16 == 1) {
        aiActSuspend_zoid(index);
        if (aiDat[index].fC0 == 0) {
            if (flight)
                zdAI_Run(index, (aiDat[index].f36 + 180) % 360);
            else
                zdAI_StopAngRun(index, aiDat[index].f36);
        } else {
            aiZoidRunMode(index, -1, 0, -1);
            result = 1;
        }
        aiDat[index].f30 = 180;
        aiDat[index].f82 = 180;
        if (aiDat[index].fD2 < 4) aiOpt1Use(index);
    }
    if (Tea_aidat[index].f17 == 1) {
        if (aiDat[index].f88 < 1) {
            aiActSuspend_zoid(index);
            aiZoidRunMode(index, -1, 1, -1);
            aiDat[index].f30 = 180;
            result = 1;
            aiDat[index].f82 = Tea_aidat[index].f50;
        }
        aiOpt1Use(index);
    }
    return result;
}
#endif

#ifdef ZOIDS_PORT64
s32 aiActSuspend_EnemyAtck_vs3(s16 index)
{
    s32 result = 0;
    s16 mine = 0;
    s16 ang = aiDat[index].f3A;
    s16 rnd = (s16)(((OSGetTime() * 8) / ((__OSBusClock / 4) / 125000)) % 360);

    if (aiDat[index].f6C == 0) {
        return 0;
    }
    mine = zdAI_IsAtackMineN(index);
    if (mine == -1) {
        return 0;
    }
    if ((s32)Tea_aidat[index].f23 == 1 && aiDat[index].fC0 == 0) {
        return 0;
    }
    if (Tea_aidat[index].f11) {
        aiWepAtck(index);
        if (aiDat[index].fD2 == 5) {
            aiOpt1Use(index);
        }
    }
    if (aiDontMove(index)) {
        return 0;
    }
    if (ai_vs3_extra[index].flight_e4 && Tea_aidat[index].fDC && Tea_aidat[index].fDD) {
        zdAI_setHigh_vs3(index, 1);
    }
    if (Tea_aidat[index].f0F && aiDat[index].f72 <= 0) {
        if (aiDat[index].fD2 == 1) {
            aiOpt1Use(index);
        }
        if (aiDat[index].fD2 == 5) {
            aiOpt1Use(index);
        }
        zdAI_Jump(index);
        aiDat[index].f72 = Tea_aidat[index].f5A;
    }
    if (Tea_aidat[index].f10) {
        if (aiDat[index].fD2 == 1) {
            aiOpt1Use(index);
        }
        if (aiDat[index].f7A <= 0) {
            aiZoidStep(index, ang);
        }
    }
    if (Tea_aidat[index].f12) {
        if (aiDat[index].fD4 <= 0) {
            aiActSuspend_zoid(index);
            aiZoidRunMode(index, -1, 1, -1);
            result = 1;
        }
        if (aiDat[index].fD2 != 1) {
            aiOpt1Use(index);
        }
    }
    if (Tea_aidat[index].f13 && aiDat[index].fD6 <= 0) {
        aiDat[index].f86 = Tea_aidat[index].f5E;
    }
    return result;
}

#endif

#ifdef ZOIDS_PORT64
s32 aiActSuspend_ObstaclePrecipice_vs3(s16 index, s16 param)
{
    if (aiDontMove(index) || ai_vs3_flight(index) || aiDat[index].f64 != 1) return 0;
    if (zdAI_IsTurn(index) == 0) {
        aiActSuspend_zoid(index);
        if ((s16)(s32)zdAI_goY(index, 0, (f32)Tea_aidat[index].f48) < -Tea_aidat[index].fD0) {
            zdAI_stopNow(index);
            zdAI_StopAngRun(index, aiNoWallSetPar(index, 20));
            aiDat[index].f68 = 1;
            aiDat[index].f82 = 120;
        }
    } else {
        if ((s16)(s32)zdAI_goY(index, 0, (f32)(Tea_aidat[index].f48 * 2)) < -Tea_aidat[index].fD0) {
            zdAI_Run(index, (s32)(1.5 * aiNoWallSetPar(index, 20)));
            return 1;
        }
        if ((s16)(s32)zdAI_goY(index, 0, (f32)Tea_aidat[index].f48) < -Tea_aidat[index].fD0) {
            zdAI_stopNow(index);
            zdAI_StopAngRun(index, aiNoWallSetPar(index, 20));
        }
    }
    return 1;
}
#endif

#ifdef ZOIDS_PORT64
s32 aiActSuspend_Obstacle_vs3(s16 index, s16 param)
{
    if (aiDontMove(index)) return 0;
    if (aiDat[index].f68 == 1) {
        if (aiDat[index].f60 == 0) {
            aiDat[index].f68 = 0;
            s32 turning = zdAI_IsTurn(index);
            aiActSuspend_zoid(index);
            zdAI_Run(index, 0);
            aiDat[index].f30 = turning ? 60 : 180;
            aiDat[index].f82 = turning ? 30 : 180;
            if (Tea_aidat[index].f34 == 1) aiDat[index].f82 = 60;
            return 0;
        }
    } else if (aiDat[index].f60 == 0) {
        aiDat[index].f68 = 0;
    }
    if (aiDat[index].f60 != 1) return 0;
    if (aiDat[index].f64 == 0) {
        if (zdAI_coHead(index)) {
            if (zdAI_IsTurn(index) == 0) {
                zdAI_StopAngRun(index, aiNoWallSetPar(index, 30));
                aiDat[index].f82 = 120;
                aiDat[index].f30 = 120;
                return 1;
            }
        } else {
            if (aiDat[index].f30 > 0) return 0;
            if (param == 0) {
                if (aiDat[index].fDA > 180) {
                    aiActSuspend_zoid(index);
                    aiZoidRunWallEscape(index);
                    aiDat[index].f82 = 120;
                } else if (zdAI_IsTurn(index) == 0) {
                    aiActSuspend_zoid(index);
                    zdAI_StopAngRun(index, aiNoWallSetPar(index, 30));
                    aiDat[index].f82 = 120;
                }
            } else {
                aiActSuspend_zoid(index);
                zdAI_Run(index, aiNoWallSetPar(index, 30));
                aiDat[index].f82 = 180;
            }
        }
    } else if (param == 0) {
        if (!ai_vs3_flight(index)) {
            if (zdAI_IsTurn(index) == 0) {
                aiActSuspend_zoid(index);
                zdAI_StopAngRun(index, aiNoWallSetPar(index, 20));
                aiDat[index].f82 = 60;
            }
            return 1;
        }
    } else {
        aiDat[index].f82 = 60;
        if (zdAI_freeAng(index, Tea_aidat[index].f48)) {
            zdAI_Run(index, 0);
            aiDat[index].f82 = 60;
            aiDat[index].f68 = 0;
            return 1;
        }
    }
    aiDat[index].f68 = 1;
    return 1;
}
#endif

#ifdef ZOIDS_PORT64
s32 aiActSuspend_SquarelyPerson_vs3(s16 index, s16 param)
{
    if (aiDat[index].fC0 != 0 && aiDat[index].f54 != 0) {
        if (Tea_aidat[index].f0C) aiWepAtck(index);
        aiDontMove(index);
    }
    return 0;
}
#endif

#ifdef ZOIDS_PORT64
s32 aiActSuspend_Partner_vs3(s16 index, s16 partner)
{
    aiDontMove(2);
    return 0;
}
#endif

#ifdef ZOIDS_PORT64
s32 aiActSuspend_EnemySupplement_vs3(s16 index)
{
    s32 mode = ((ZoidAIState3 *)Zoid[index].ai)->f90;
    if (mode == 0) mode = 5;
    if (aiDat[index].fC0 == 0 || aiDontMove(index)) return 0;
    if (mode != 5) {
        aiActSuspend_zoid(index);
        switch (mode) {
        case 1:
            aiZoidRunMode(index, -1, 0, -1);
            aiWepAtck(index);
            break;
        case 2:
            aiZoidRunMode(index, -1, 0, -1);
            break;
        case 3:
            aiWepAtck(index);
            aiZoidRunMode(index, -1, 8, 140);
            aiWepAtck(index);
            break;
        case 4:
            aiZoidRunMode(index, -1, aiDat[index].fD0 % 30 < 15 ? 0 : 7, -1);
            break;
        }
        return 1;
    }
    if (Tea_aidat[index].fDC)
        zdAI_setHigh_vs3(index, aiDat[index].fB6 < Tea_aidat[index].fE8 ? 1 : 2);
    if (ai_vs3_extra[index].flight_e4 && ai_vs3_extra[index].timer_de <= 0)
        return 0;
    if (Tea_aidat[index].f25) {
        aiActSuspend_zoid(index);
        aiZoidRunMode(index, -1, 0, -1);
    } else if (Tea_aidat[index].f27) {
        aiActSuspend_zoid(index);
        aiZoidRunMode(index, -1, 6, Tea_aidat[index].f28);
    } else if (Tea_aidat[index].f26) {
        aiActSuspend_zoid(index);
        aiZoidRunMode(index, -1, 5, -1);
    } else {
        return 0;
    }
    return 1;
}
#endif

#ifdef ZOIDS_PORT64
void aiWepAtck_vs3(s16 index)
{
    s16 bullet = 0, kind = 0;
    s16 weapon = zdAI_WeaponGetID(index);
    if (weapon >= 0) bullet = (s16)Tea_partsdat[weapon].f5C;
    bool special = false;
    if (bullet >= 0) {
        kind = Tea_bulletdat[bullet].f12;
        special = Tea_bulletdat[bullet].f2A != 0;
    }
    if (!special) {
        if (Tea_aidat[index].f01 == 1 && (kind == 0 || kind == 2) &&
            Tea_aidat[index].fF3 == 1) {
            if (zdAI_IsFire(index)) aiWepAtckFire(index);
            return;
        }
        if (aiDat[index].f54 == 1) {
            if (Tea_aidat[index].f01 == 1 && (kind == 0 || kind == 2))
                aiWepAtckFire(index);
            if (Tea_aidat[index].f01 == 1 && kind == 6 && zdAI_IsTarget(index))
                aiWepAtckFire(index);
            if (Tea_aidat[index].f03 == 1 && (kind == 1 || kind == 5))
                aiWepAtckFire(index);
        } else {
            if (Tea_aidat[index].f03 == 1 && (kind == 1 || kind == 5) && zdAI_IsTarget(index))
                aiWepAtckFire(index);
            if (Tea_aidat[index].f01 == 1 && (kind == 0 || kind == 2) && zdAI_IsTarget(index))
                aiWepAtckFire(index);
        }
    }
    s16 target = ai_vs3_extra[index].target_ea;
    if (ai_vs3_extra[index].flight_e4 && kind == 2 && special && target != -1 &&
        Tea_aidat[index].fE4 <= aiDat[index].fB6) {
        /* VS3: unsure: recompute zdLen's cached +1f48 at attack time. */
        f32 dx = Zoid[index].joint->matrix[0][3] - Zoid[target].joint->matrix[0][3];
        f32 dz = Zoid[index].joint->matrix[2][3] - Zoid[target].joint->matrix[2][3];
        if ((s16)(s32)__builtin_sqrtf(dx * dx + dz * dz) < Tea_aidat[index].fEA)
            aiWepAtckFire(index);
    }
}
#endif

#ifdef ZOIDS_PORT64
s32 aiNextWeapon_vs3(s32 index)
{
    s32 bullet = 0;
    if (aiDat[index].f78 > 0)
        return 0;
    for (s32 tries = 0; tries < 28; ++tries) {
        zdAI_WeaponChg(index);
        bullet = zdAI_WeaponBullet(index);
        if (bullet != 0)
            break;
    }
    s32 ready = bullet != 0;
    aiDat[index].f78 = 180;
    aiDat[index].f8C = ready;
    return ready;
}
#endif

#ifdef ZOIDS_PORT64
void aiWepChange_vs3(s16 index)
{
    if (Tea_aidat[index].f64) { aiWepChangeManual(index); return; }
    if (!ai_vs3_extra[index].flight_e4) {
        aiNextWeapon(index);
        aiDat[index].f78 = Tea_aidat[index].f58;
        aiDat[index].f76 = 0;
        return;
    }
    s16 distance = 9999, bullet = 0, kind = 0;
    bool special = false;
    s16 target = ai_vs3_extra[index].target_ea;
    if (target != -1) {
        // VS3: unsure: reconstruct the VS III-only cached horizontal distance.
        f32 dx = Zoid[index].joint->matrix[0][3] - Zoid[target].joint->matrix[0][3];
        f32 dz = Zoid[index].joint->matrix[2][3] - Zoid[target].joint->matrix[2][3];
        distance = (s16)(s32)__builtin_sqrtf(dx * dx + dz * dz);
    }
    s8 slot;
    if (aiDat[index].f54 && Tea_aidat[index].fE8 <= aiDat[index].fB6 &&
        aiDat[index].fB6 < Tea_aidat[index].fEC && zdAI_cmpHigh_vs3(index)) {
        slot = (s8)Tea_aidat[index].fE6;
        s16 id = (s16)zdAI_WeaponSlotGetID(index, slot);
        if (id >= 0) bullet = (s16)Tea_partsdat[id].f5C;
        if (bullet >= 0) { kind = Tea_bulletdat[bullet].f12; special = Tea_bulletdat[bullet].f2A != 0; }
        if (!((kind == 0 || kind == 2 || !special) && zdAI_WeaponSlotBullet(index, slot) > 0))
            slot = (s8)aiWepSearchSlot(index, 0, 2);
        if (slot != aiDat[index].fAE) {
            zdAI_WeaponChgSlot(index, slot); aiDat[index].f78 = Tea_aidat[index].f58;
            aiDat[index].fAE = slot; aiDat[index].f76 = 0;
        }
        if (zdAI_WeaponBullet(index) > 0) return;
    }
    if (Tea_aidat[index].fE4 <= aiDat[index].fB6 && distance < Tea_aidat[index].fEA) {
        slot = (s8)Tea_aidat[index].fE2;
        s16 id = (s16)zdAI_WeaponSlotGetID(index, slot);
        if (id >= 0) bullet = (s16)Tea_partsdat[id].f5C;
        if (bullet >= 0) { kind = Tea_bulletdat[bullet].f12; special = Tea_bulletdat[bullet].f2A != 0; }
        if (!(kind == 2 && special && zdAI_WeaponSlotBullet(index, slot) > 0))
            slot = (s8)aiWepSearchSlot(index, 2, 2);
        if (slot != aiDat[index].fAE) {
            zdAI_WeaponChgSlot(index, slot); aiDat[index].f78 = Tea_aidat[index].f58;
            aiDat[index].fAE = slot; aiDat[index].f76 = 0;
        }
        if (zdAI_WeaponBullet(index) > 0) return;
    }
    slot = (s8)(aiDat[index].fB6 < Tea_aidat[index].fF0 ? Tea_aidat[index].fEE : Tea_aidat[index].fEF);
    s16 id = (s16)zdAI_WeaponSlotGetID(index, slot);
    if (id >= 0) bullet = (s16)Tea_partsdat[id].f5C;
    if (bullet >= 0) kind = Tea_bulletdat[bullet].f12;
    if (!((kind == 1 || kind == 6) && zdAI_WeaponSlotBullet(index, slot) > 0))
        slot = (s8)aiWepSearchSlot(index, 1, 6);
    if (slot != aiDat[index].fAE) {
        zdAI_WeaponChgSlot(index, slot); aiDat[index].f78 = Tea_aidat[index].f58;
        aiDat[index].fAE = slot; aiDat[index].f76 = 0;
    }
    if (zdAI_WeaponBullet(index) < 1) {
        slot = (s8)aiNextWeaponScan(index);
        if (slot != -1 && slot != aiDat[index].fAE) {
            aiDat[index].f78 = Tea_aidat[index].f58; aiDat[index].fAE = slot; aiDat[index].f76 = 0;
        }
    }
}
#endif

#ifdef ZOIDS_PORT64
void aiWepChangeManual_vs3(s16 index)
{
    s16 count = 0, best = -1;
    for (s16 i = 1; i < 10; ++i) {
        ++count;
        if (!Tea_aidat[index].f66[i]) break;
    }
    if (count == 9 && Tea_aidat[index].f66[9])
        count = 10;
    for (s16 i = 0; i < count; ++i)
        if (Tea_aidat[index].f66[i] <= aiDat[index].fD0) best = i;
    if (best == -1 || best == count - 1) {
        aiDat[index].fCC = (u32)(OSGetTime() / (__OSBusClock / 4));
        aiDat[index].fD0 = (s16)(OSGetTime() / (__OSBusClock / 4) - aiDat[index].fCC);
        aiDat[index].fD0 = 0;
        best = 0;
    }
    s16 chosen = aiDat[index].fC0 == 1 && aiDat[index].fB6 < Tea_aidat[index].f7A[best]
        ? Tea_aidat[index].fA2[best] : Tea_aidat[index].fB6[best];
    if (chosen != aiDat[index].fAE) {
        zdAI_WeaponChgSlot(index, chosen);
        aiDat[index].f78 = Tea_aidat[index].f58;
        aiDat[index].fAE = chosen;
        aiDat[index].f76 = 0;
    }
}
#endif

#ifdef ZOIDS_PORT64
void aiGrapAtck_vs3(s16 index)
{
    s16 rnd = (s16)(((OSGetTime() * 8) / ((__OSBusClock / 4) / 125000)) % 51);
    const char *reject = 0;
    if (!Tea_aidat[index].f00) reject = "ai_disabled_f00";
    else if (aiDat[index].f64 == 1) reject = "terrain_f64";
    else if (!aiDat[index].f54) reject = "f54";
    else if (!zdAI_IsAtack(index)) reject = "no_attack_target";
    else if (aiDat[index].f80 > 0) reject = "cooldown_f80";
    if (reject) {
        if (port_ai_log_enabled())
            port_ai_log("frame=%llu slot=%d decision=aiGrapAtck caller=%s result=reject reason=%s f00=%d f64=%d f54=%d cooldown=%d timer=%d roll=%d f07=%d f09=%d f2A=%d\n",
                        ai_log_frame, index, ai_vs3_extra[index].flight_e4 ? "aiFlightProc_vs3" : "ai_vs3",
                        reject, Tea_aidat[index].f00, aiDat[index].f64, aiDat[index].f54,
                        aiDat[index].f80, aiDat[index].f7E, rnd, Tea_aidat[index].f07,
                        Tea_aidat[index].f09, Tea_aidat[index].f2A);
        return;
    }
    if (aiDat[index].f7E < 0) aiDat[index].f7E = Tea_aidat[index].f4C;
    if (!ai_vs3_extra[index].flight_e4) {
        if (rnd >= Tea_aidat[index].f2A / 2) aiZoidJump(index);
    } else if (!Tea_aidat[index].f09) {
        if (rnd >= (100 - Tea_aidat[index].f07) / 2 ||
            rnd >= Tea_aidat[index].f2A / 2) {
            if (port_ai_log_enabled())
                port_ai_log("frame=%llu slot=%d decision=aiGrapAtck caller=aiFlightProc_vs3 result=reject reason=flight_roll roll=%d f07=%d f2A=%d\n",
                            ai_log_frame, index, rnd, Tea_aidat[index].f07, Tea_aidat[index].f2A);
            return;
        }
    }
    if (port_ai_log_enabled())
        port_ai_log("frame=%llu slot=%d decision=aiGrapAtck caller=%s result=request roll=%d f07=%d f09=%d f2A=%d cooldown=%d timer=%d\n",
                    ai_log_frame, index, ai_vs3_extra[index].flight_e4 ? "aiFlightProc_vs3" : "ai_vs3",
                    rnd, Tea_aidat[index].f07, Tea_aidat[index].f09,
                    Tea_aidat[index].f2A, aiDat[index].f80, aiDat[index].f7E);
    zdAI_Atack1(index);
}
#endif
}
#endif
