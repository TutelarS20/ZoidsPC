#ifdef ZOIDS_PORT64
extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "types.h"
#include "ai_trace.h"
#include "ai_motion_vs3.h"
#include "port64/zoidstate_offsets.h"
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
    u8 pad_1D9C[0x4c];
    s32 field_1F04;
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
static_assert(__builtin_offsetof(ZoidState, field_1F04) == ZS_1DE8, "speed from zdCalcEpi");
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
static_assert(__builtin_offsetof(TeaAi, fF2) == 0xF2, "VS III AI speed percentage byte");
typedef char TeaAiTailOffsetCheck[__builtin_offsetof(TeaAi, vs3_tail_0148) == 0x148 ? 1 : -1];
#else
typedef char TeaAiSizeCheck[sizeof(TeaAi) == 0x148 ? 1 : -1];
#endif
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
extern void zdAI_pointAng(s32 index, s32 a, s32 b, s32 *out_x, s32 *out_z);
extern void zdAI_goPoint(s32 index, f32 x, f32 z);
extern s32 zdAI_Look(s32 index);
extern void aiActSuspend_zoid(s16 index);
extern s32 aiObjectWall(s16 index, s16 degrees);
extern s16 aiNoWallSetPar(s16 index, s16 a);
extern void zdAI_RunAng(s32 index, s32 degrees);
extern void zdAI_StopAngRun(s32 index, s32 degrees);
extern f32 zdAI_goY(s32 index, s32 degrees, f32 distance);
extern s32 aiDontMove(s32 index);
extern s32 zdAI_coHead(s32 index);
extern s32 zdAI_IsTurn(s32 index);
extern void zdAI_Step(s32 index, s32 degrees);
extern s32 aiZoidRunTargetAttain(s16 index);
extern void aiZoidRun_ResetCommand(s16 index);
extern void zdAI_SetLenIn(s32 index, f32 distance);
extern void aiWepAtck(s16 index);
extern void aiWepChange(s16 index);
extern s32 aiActSuspend_Partner(s16 a, s16 b);
extern s32 aiActSuspend_FarWep(s16 index);
extern s32 aiActSuspend_SquarelyPerson(s16 index, s16 param);
extern void aiZoidRun(s16 index);
extern s32 zdAI_WarningArea(s32 index);
extern s32 zdAI_goWall(s32 index, s32 distance, s32 degrees);
extern TeaZoid Tea_zoiddat[];
extern void ZeroMemory(void *address, u32 size);
extern s32 TEA_aitypeload(s16 index, s16 type);
extern s32 zdAI_SearchEnemy(s32 index);
extern s32 zdAI_AngZoidME2(s32 index, s32 target);
extern void zdAI_TargetSet(s32 index, s32 target);
extern void zdAI_SetZoid0(s32 index, s32 target);
extern s32 aiEnemyRaderSight(s16 index, s16 dist, s16 ang);
extern s32 aiEnemySupplement_AfterMove(s16 index);
extern TeaAi Tea_aidat[];
#include "battle_ai.h"
extern u32 __OSBusClock;
extern void zdAI_Run(s32 index, s32 degrees);
s32 aiEnemyRaderSight(s16 index, s16 dist, s16 ang);
s32 TEA_aitypeload(s16 index, s16 type);
s16 aiEnemySearch_ReturnDistance(s32 index);
s32 aiTerritoryCheck(s32 index);
void aiTargetFinalDestinationMode(s16 index);
void aiActOrbitChk(s32 index);
s32 aiActSuspend_FarWepStep(s16 index);
s32 aiActSuspend_FarWep(s16 index);
s32 aiActSuspend_EnemyAtck(s16 index);
s32 aiActSuspend_ObstaclePrecipice(s16 index, s16 param);
s32 aiActSuspend_Obstacle(s16 index, s16 param);
s32 aiActSuspend_ZoidStoped(s16 index);
s32 aiActSuspend_EnemySupplement(s16 index);
void aiWepAtck(s16 index);
void aiWepChange(s16 index);
void aiGrapAtck(s16 index);
extern AiData3 aiDat[16];
extern void *mgP;
void aiPrologue(s32 index);
extern f32 zdAI_ComeMissile(s32 index);
extern f32 zdAI_ComeMissileAng(s32 index, s32 *out);
extern s32 zdAI_AngZoidEM(s32 index);
extern s32 zdAI_IsAtackMine(s32 index);
extern void zdAI_WeaponFireOFF(s32 index);
extern s32 aiActSuspend_EscTurn(s16 index);
extern s32 vcSeekMode;
typedef struct TeaAiX {
    u8 pad_0000[0x48];
    s16 f48;
    u8 pad_004A[0x4];
    s16 f4E;
    u8 pad_0050[0x2];
    s16 f52;
    u8 pad_0054[0x2];
    s16 f56;
    u8 pad_0058[0x74];
    s16 fCC;
    s16 fCE;
    s16 fD0;
    u8 pad_00D2[0x6];
    s16 fD8;
    s16 fDA;
    u8 pad_00DC[0x4];
    s16 fE0;
    u8 pad_00E2[0x66];
} TeaAiX;
#define TEAX(i) (*(TeaAiX *)(Tea_aidat + i))
#include "ai_unit_vs3_internal.h"

s32 zdAI_cmpHigh_vs3(s32 index)
{
    if (index < 0 || index >= 16 || !Zoid[index].joint || !Zoid[index].ai)
        return 1;
    ZoidState *self = &Zoid[index];
    s32 target = *(s32 *)((u8 *)self->ai + 0x48);
    if (target < 0 || target >= 16 || Zoid[target].slot == self->slot ||
        !Zoid[target].joint)
        target = self->target_slot;
    if (target < 0 || target >= 16 || Zoid[target].slot == self->slot ||
        !Zoid[target].joint)
        return 1;
    f32 difference = self->position[1] - Zoid[target].position[1];
    return !(__builtin_fabsf(difference) >= 10.0f);
}

s32 zdAI_setHigh_vs3(s32 index, s32 mode)
{
    if (index < 0 || index >= 16 || !Zoid[index].joint || !Zoid[index].ai)
        return 1;
    if (mode < 1 || mode > 2)
        return 0;
    ZoidVs3Ext *ext = zoid_vs3(&Zoid[index]);
    ext->ai_high_mode_98 = mode;
    ext->ai_high_status_ac = 0;
    if (mode == 1 && mgP) {
        const s32 *bounds = (const s32 *)((const u8 *)mgP + 0x3250);
        f32 y = Zoid[index].position[1];
        if (y <= (f32)bounds[0] && (f32)bounds[1] <= y)
            ext->ai_high_status_ac = 1;
    }
    return 1;
}

static void zdAI_setSpeed_vs3(s32 index, s32 speed)
{
    if (index < 0 || index >= 16 || !Zoid[index].joint ||
        !Zoid[index].ai || !Zoid[index].anim_data)
        return;
    const s32 base_speed = Zoid[index].field_1F04;
    AI3 *state = (AI3 *)Zoid[index].ai;
    state->move_speed = (f32)((base_speed / 100.0) * speed / 100.0);
    AI_TRACE("[ai speed] z=%d base=%d percent=%d speed=%.4f\n", index, base_speed, speed, state->move_speed);
}

static void aiActFlightZoidHigh_vs3(s16 index)
{
    if (Tea_aidat[index].fDC != 0) zdAI_setHigh_vs3(index, 1);
}

static void aiActFlightZoidLow_vs3(s16 index)
{
    if (Tea_aidat[index].fDC != 0 && aiDat[index].fC0 != 0)
        zdAI_setHigh_vs3(index, 2);
}

static s32 aiActSuspend_ObstacleFlight_vs3(s16 index, s16 speed)
{
    AiData3 *a = &aiDat[index];
    (void)speed;
    if (aiDontMove(index)) return 0;
    if (a->f68 == 1) {
        if (a->f60 == 0) {
            a->f68 = 0;
            aiActFlightZoidLow_vs3(index);
            return 0;
        }
        if (a->f82 == 0) aiActFlightZoidHigh_vs3(index);
    } else if (a->f60 == 0) {
        a->f68 = 0;
    }
    if (a->f60 == 1) {
        aiActFlightZoidHigh_vs3(index);
        if (!zdAI_coHead(index)) {
            aiActFlightZoidHigh_vs3(index);
            aiActSuspend_zoid(index);
            zdAI_Run(index, aiNoWallSetPar(index, 45));
            a->f68 = 1;
            return 0;
        }
        if (!zdAI_IsTurn(index)) {
            aiActSuspend_zoid(index);
            zdAI_StopAngRun(index, aiNoWallSetPar(index, 45));
            a->f82 = a->f30 = 120;
            a->f68 = 1;
            return 1;
        }
        aiActFlightZoidHigh_vs3(index);
        zdAI_Step(index, 90);
        return 0;
    }
    if (!zdAI_coHead(index)) return 0;
    zdAI_Run(index, aiNoWallSetPar(index, 45));
    aiActFlightZoidHigh_vs3(index);
    zdAI_Step(index, 90);
    return 1;
}

void aiFlightProc_vs3(s32 index)
{
    if (index < 0 || index >= 16 || !Zoid[index].joint) return;
    AiData3 *a = &aiDat[index];
    ZoidAIState3 *state = (ZoidAIState3 *)Zoid[index].ai;
    s32 &cycle = ai_vs3_extra[index].flight_cycle_ec;
    if (a->f78 == 0) aiWepChange(index);
    if (a->f76 == 0) aiWepAtck(index);
    aiGrapAtck(index);
    aiTargetFinalDestinationMode(index);
    if (a->fD6 > 0) --a->fD6;
    if (a->fD6 == 0) {
        a->fD6 = -1;
        a->fD8 = a->fB8 = 0;
        aiZoidRun_ResetCommand(index);
    }
    aiActSuspend_ObstacleFlight_vs3(index, (s16)Zoid[index].speed);
    aiActSuspend_FarWepStep(index);
    if (aiTerritoryCheck(index) == 1) return;
    aiActOrbitChk(index);
    if (index == 2 && aiActSuspend_Partner((s16)state->f90, (s16)state->f74)) return;
    s32 suspend = aiActSuspend_EnemySupplement(index);
    switch (cycle) {
    case 0: aiActSuspend_SquarelyPerson(index, Zoid[index].target_slot); ++cycle; break;
    case 1: aiActSuspend_FarWep(index); ++cycle; break;
    case 2: aiActSuspend_EnemyAtck(index); ++cycle; break;
    case 3: ++cycle; break;
    case 4:
        if (Zoid[index].speed == 0.0f) aiDontMove(index);
        ++cycle;
        break;
    case 5:
        if (zdAI_WarningArea(index) == 1 && a->f30 <= 0) {
            aiActSuspend_zoid(index);
            if (a->fC0 == 0) {
                aiZoidRun(index);
                zdAI_goPoint(index, 0.0f, 0.0f);
            } else {
                zdAI_SetLenIn(index, 10.0f);
                if (a->f76 == 0) aiWepAtck(index);
            }
            a->f82 = a->f30 = a->f84 = 120;
        }
        ++cycle;
        break;
    default:
        if (!suspend) aiZoidRun(index);
        cycle = 0;
        break;
    }
}

static s32 aiActSuspend_SquarelyEnemy_vs3(s16 index)
{
    AiData3 *a = &aiDat[index];
    if (!a->f58 || (a->f3A >= -149 && a->f3A < 0) ||
        (a->f3A > 0 && a->f3A < 150))
        return 0;
    if (a->f88 == 0 && a->f82 == 0 && a->f7A < 1 && a->f54 == 0) {
        a->f82 = 120;
        a->f7A = 120;
        ai_vs3_extra[index].field_e8 = 60;
        zdAI_Look(index);
        return 1;
    }
    return 0;
}

void aiPrologue_vs3(s32 index)
{
    ai_prologue_vs3_initializing = 1;
    aiPrologue(index);
    ai_prologue_vs3_initializing = 0;
    if (index < 0 || index >= 16) return;
    ZeroMemory(&ai_vs3_extra[index], sizeof(ai_vs3_extra[index]));
    ai_vs3_extra[index].target_ea = -1;
    ai_vs3_extra[index].flight_e4 =
        ((u8 *)&Tea_zoiddat[Zoid[index].type])[0x7d2] == 1;
    if (!aiDontMove(index)) {
        zdAI_Run(index, 0);
        // BL's shorter profiles have no speed percentage. Keep the initial 1.0 there.
        if (!PORT_IS_BL_CAMPAIGN)
            zdAI_setSpeed_vs3(index, Tea_aidat[index].fF2);
    }
}

#pragma push
#pragma dont_inline off
#pragma auto_inline off
static inline s16 aiTeaDA(s32 i) { return TEAX(i).fDA; }
#ifdef ZOIDS_PORT64
void ai_vs3(s32 index)
{
    s32 ang = 0;
    s32 suspend = 1;
    ZoidAIState3 *aist;
    ZoidState *zoid;
    s16 rnd = (s16)(((s32)battle_ai_random()) % 100);

    if (index < 0) {
        return;
    }
    if (index >= 16) {
        return;
    }
    zoid = &Zoid[index];
    if (zoid->joint == (void *)0) {
        return;
    }
    aist = (ZoidAIState3 *)zoid->ai;
    aiDat[index].f32 = zdAI_ComeMissile(index);
    if (aiDat[index].f32 != -1) {
        zdAI_ComeMissileAng(index, &ang);
        aiDat[index].f36 = ang;
    }
    aiDat[index].fB6 = aiEnemySearch_ReturnDistance(index);
    AI_TRACE("[ai acquire] z=%d distance=%d sight=%d angle=%d route=%d current=%d next=%d\n",
             index, aiDat[index].fB6, aiDat[index].fC0, aiDat[index].f3A,
             Tea_aidat[index].f34, aiDat[index].fAA, aiDat[index].fAC);
    aiZoidRunTargetAttain(index);
    aiDat[index].f60 = 0;
    aiDat[index].f64 = 0;
    aiDat[index].f38 = zdAI_goY(index, 0, Tea_aidat[index].f48);
    if (aiDat[index].f38 > TEAX(index).fD0) {
        aiDat[index].f60 = 1;
    } else if (zdAI_goWall(index, Tea_aidat[index].f48, 0) == 1) {
        aiDat[index].f60 = 1;
    }
    if (!ai_vs3_extra[index].flight_e4) {
        if (aiDat[index].f38 < -TEAX(index).fD0) {
            aiDat[index].f60 = 1;
            aiDat[index].f64 = 1;
        }
    } else if (aiDat[index].f38 < 0) {
        aiDat[index].f38 = 0;
    }
    aiDat[index].f58 = 0;
    if (aiDat[index].fC0 == 1) {
        ang = zdAI_AngZoidEM(index);
        if (ang > -30 && ang < 30) {
            aiDat[index].f58 = 1;
        }
    }
    if (zdAI_IsAtackMine(index) == 1) {
        aiDat[index].f6C = 1;
    } else {
        aiDat[index].f6C = 0;
    }
    if (zoid->health == 0) {
        return;
    }
    const u32 now = battle_ai_seconds();
    if (aiDat[index].fD0 != (s16)(now - aiDat[index].fCC)) {
        aiDat[index].fD0 = (s16)(now - aiDat[index].fCC);
        if (vcSeekMode == 0 && TEAX(index).fDA > 0 && aiTeaDA(index) < (s32)aiDat[index].fD0) {
            TEA_aitypeload(index, TEAX(index).fD8);
            aiDat[index].fCC = now;
            aiDat[index].fD0 = 0;
            aiDat[index].fD8 = 0;
            aiDat[index].fB8 = 0;
            aiDat[index].fBC = 1;
            aiDat[index].f28 = 1;
            aiDat[index].f84 = 0;
            aiDat[index].fA8 = -1;
            aiDat[index].fAA = -1;
            aiDat[index].fAC = 0;
            aiDat[index].fAE = -1;
            aiDat[index].fB0 = 0;
            aiDat[index].fB2 = 0;
            aiDat[index].fB4 = 100;
            aiDat[index].fB8 = 0;
            aiDat[index].fBC = 1;
            aiDat[index].fC0 = 0;
            aiDat[index].fCA = 3000;
            aiDat[index].fC4 = 0;
            aiDat[index].f32 = -1;
            aiDat[index].fD6 = 0;
            aiDat[index].fD8 = 0;
            aiDat[index].f5C = 0;
            aiDat[index].fDA = 0;
            aiDat[index].fDC = 0;
            ai_vs3_extra[index].field_e8 = 0;
            ai_vs3_extra[index].target_ea = -1;
        }
    }
    if (aiDat[index].f30 > 0) {
        aiDat[index].f30--;
    }
    AiVs3Extra *ext = &ai_vs3_extra[index];
    if (ext->flight_e4) {
        if (ext->timer_e0 > 0) --ext->timer_e0;
        else if (ext->timer_e0 == 0) ext->timer_e0 = -1;
        if (ext->timer_de > 0) --ext->timer_de;
        else if (ext->timer_de == 0) {
            ext->timer_de = -1;
            ext->timer_e0 = TEAX(index).fE0;
        }
    }
    if (aiDat[index].f78 > 0) {
        aiDat[index].f78--;
    }
    if (aiDat[index].f74 > 0) {
        aiDat[index].f74--;
    }
    if (aiDat[index].f74 == 0) {
        zdAI_WeaponFireOFF(index);
        aiDat[index].f76 = TEAX(index).f56;
        aiDat[index].f74 = -1;
    }
    if (aiDat[index].f76 > 0) {
        aiDat[index].f76--;
    }
    if (aiDat[index].fB8 > 0) {
        aiDat[index].fB8--;
    }
    if (aiDat[index].f7E > 0) {
        aiDat[index].f7E--;
    }
    if (aiDat[index].f7E == 0) {
        aiDat[index].f80 = TEAX(index).f4E;
        aiDat[index].f7E = -1;
    }
    if (aiDat[index].f72 > 0) {
        aiDat[index].f72--;
    }
    if (aiDat[index].f80 > 0) {
        aiDat[index].f80--;
    }
    if (aiDat[index].f7A > 0) {
        aiDat[index].f7A--;
    }
    if (aiDat[index].f84 > 0) {
        aiDat[index].f84--;
    }
    if (aiDat[index].f86 > 0) {
        aiDat[index].f86--;
    }
    if (aiDat[index].f88 > 0) {
        aiDat[index].f88--;
    }
    if (aiDat[index].f84 == 0) {
        aiDat[index].f28 = 1;
        aiDat[index].f68 = 0;
        aiDat[index].f84 = -1;
        aiDat[index].f88 = TEAX(index).f52;
        aiDat[index].fD4 = TEAX(index).fCC;
    }
    if (aiDat[index].f86 == 0) {
        aiActSuspend_EscTurn(index);
        aiDat[index].f86 = -1;
    }
    if (aiDat[index].fD4 > 0) {
        aiDat[index].fD4--;
    }
    if (aiDat[index].f82 > 0) {
        aiDat[index].f82--;
    }
    if (zoid->health == zoid->field_0150) ++aiDat[index].f52;
    if (zoid->health < zoid->field_0150) aiDat[index].f52 = 0;
    if (0.0f == zoid->speed) {
        aiDat[index].fDA++;
    } else {
        aiDat[index].fDA = 0;
    }
    if (ext->flight_e4) {
        aiFlightProc_vs3(index);
        return;
    }
    if (aiDat[index].f78 == 0) {
        aiWepChange(index);
    }
    if (aiDat[index].f76 == 0) {
        aiWepAtck(index);
    }
    aiGrapAtck(index);
    if (aiActSuspend_ObstaclePrecipice(index, zoid->speed) == 1) {
        return;
    }
    if (zdAI_IsTurn(index) != 0) {
        if (aiDat[index].f82 > 0) {
            return;
        }
        aiDat[index].f82 = 2;
        return;
    }
    aiTargetFinalDestinationMode(index);
    if (aiDat[index].fD6 > 0) {
        aiDat[index].fD6--;
    }
    if (aiDat[index].fD6 == 0) {
        aiDat[index].fD6 = -1;
        aiDat[index].fD8 = aiDat[index].fB8 = 0;
        aiZoidRun_ResetCommand(index);
        return;
    }
    if (ext->field_e8 > 0) --ext->field_e8;
    if (ext->field_e8 == 0) {
        ext->field_e8 = -1;
        aiZoidRun_ResetCommand(index);
        return;
    }
    if (ext->field_e8 < 1)
        suspend = aiActSuspend_Obstacle(index, zoid->speed);
    aiActSuspend_FarWepStep(index);
    if (ext->field_e8 <= 0 && suspend == 0 && aiTerritoryCheck(index) == 1)
        return;
    if (aiDat[index].f68 == 1 && aiDat[index].f64 == 1)
        return;
    aiActOrbitChk(index);
    if (aiDat[index].f82 > 0)
        return;
    if (index == 2 && aiActSuspend_Partner((s16)aist->f90, (s16)aist->f74))
        return;
    if (suspend == 0 && ext->field_e8 < 1)
        suspend = aiActSuspend_EnemySupplement(index);
    switch (ext->flight_cycle_ec) {
    case 0:
        if (aiActSuspend_SquarelyPerson(index, zoid->target_slot) == 0)
            aiActSuspend_SquarelyEnemy_vs3(index);
        ext->flight_cycle_ec++;
        break;
    case 1:
        aiActSuspend_FarWep(index);
        ext->flight_cycle_ec++;
        break;
    case 2:
        if (aiActSuspend_EnemyAtck(index) == 1) {
            (void)0;
        }
        ext->flight_cycle_ec++;
        break;
    case 3:
        ext->flight_cycle_ec++;
        break;
    case 4:
        if (0.0f == zoid->speed) {
            aiActSuspend_ZoidStoped(index);
        }
        ext->flight_cycle_ec++;
        break;
    case 5:
        if (zdAI_WarningArea(index) == 1 && aiDat[index].f30 <= 0) {
            aiActSuspend_zoid(index);
            if (aiDat[index].fC0 != 0) {
                zdAI_SetLenIn(index, 10.0f);
                if (aiDat[index].f76 == 0) {
                    aiWepAtck(index);
                }
            } else {
                zdAI_goPoint(index, 0.0f, 0.0f);
            }
            aiDat[index].f82 = 120;
            aiDat[index].f30 = 120;
            aiDat[index].f84 = 120;
        }
        ext->flight_cycle_ec++;
        break;
    default:
        if (suspend == 0) {
            aiZoidRun(index);
        }
        ext->flight_cycle_ec = 0;
        break;
    }
}
#endif

#pragma pop

#ifdef ZOIDS_PORT64
s16 aiEnemySearch_ReturnDistance_vs3(s32 index)
{
    AiData3 *a = &aiDat[index];
    AiVs3Extra *e = &ai_vs3_extra[index];
    s32 mode = ((ZoidAIState3 *)Zoid[index].ai)->f90;
    if (mode == 0) mode = 5;
    if (Tea_aidat[index].f62 < a->f52)
        a->f54 = a->f5C = a->fC0 = 0;
    if (e->timer_e0 > 0) {
        a->f54 = a->f5C = a->fC0 = 0;
        return 9999;
    }
    if (zdAI_SearchEnemy(index) != -1 && mode >= 3) {
        for (s32 i = 0; i < 16; ++i) {
            s32 tgt = ((ZoidAIState3 *)Zoid[index].ai)->nearest[i];
            if (tgt == -1 || Zoid[index].slot == Zoid[tgt].slot || Zoid[tgt].health <= 0)
                continue;
            if (tgt != Tea_aidat[index].fD6 && Tea_aidat[index].fD5 == 1 &&
                index != Tea_aidat[index].fD6)
                continue;
            s32 distance = (s32)Zoid[index].distances[tgt];
            s32 angle = (s32)(360.0 * (Zoid[index].target_angles[tgt] / 6.2831852));
            if (zdAI_goWall(index, distance, angle < 0 ? angle + 360 : angle) != 0)
                continue;
            a->fC0 = aiEnemyRaderSight(index, (s16)distance, (s16)angle);
            e->target_ea = -1;
            if (a->fC0) {
                e->target_ea = tgt;
                if (e->flight_e4 && e->timer_de < 0 && e->timer_e0 < 1)
                    e->timer_de = Tea_aidat[index].fDE;
                if (aiEnemySupplement_AfterMove(index) && a->f82 <= 0)
                    zdAI_SetZoid0(index, tgt);
                a->f42 = zdAI_AngZoidME2(tgt, index);
                zdAI_TargetSet(index, tgt);
                return (s16)distance;
            }
        }
        if (mode != 3 && mode != 4) {
            a->f54 = a->f5C = a->fC0 = 0;
            zdAI_TargetSet(index, -1);
            return 9999;
        }
    } else if (mode >= 3) {
        a->f54 = a->f5C = a->fC0 = 0;
        zdAI_TargetSet(index, -1);
        return 9999;
    }
    /* The target byte uses 0xff as the no-target sentinel. */
    s32 tgt = Zoid[0].target_slot == 0xff ? -1 : Zoid[0].target_slot;
    if (mode != 2) {
        if (a->f82 <= 0) zdAI_SetZoid0(index, tgt == -1 ? 0 : tgt);
        if (tgt != -1) zdAI_TargetSet(index, tgt);
        a->f42 = zdAI_AngZoidME2(tgt == -1 ? 0 : tgt, index);
        a->fC0 = 1;
    } else {
        if (a->f82 <= 0) zdAI_SetZoid0(index, 0);
        if (tgt != -1) zdAI_TargetSet(index, tgt);
    }
    if (tgt == -1) tgt = 0;
    s16 distance = (s16)(s32)Zoid[index].distances[tgt];
    s16 angle = (s16)(s32)(360.0 * (Zoid[index].target_angles[tgt] / 6.2831852));
    if (mode == 2) a->fC0 = aiEnemyRaderSight(index, distance, angle);
    else aiEnemyRaderSight(index, distance, angle);
    a->fB6 = distance;
    a->f3A = angle;
    a->fC0 = 1;
    return distance;
}
#endif

#ifdef ZOIDS_PORT64
void aiZoidRunWallEscape_vs3(s16 index)
{
    s16 mode = Tea_aidat[index].f05 == 1 ? 1 : 0;
    s16 sign = mode == 1 ? -1 : 1;
    if (Tea_aidat[index].f05 == 2) mode = 2;
    if (mode != 2) {
        aiDat[index].f84 = 15;
        s16 angle;
        for (angle = 30; angle < 190; angle += 10)
            if (aiObjectWall(index, angle * sign) == 0) break;
        if (ai_vs3_extra[index].flight_e4)
            zdAI_RunAng(index, angle * sign);
        else
            zdAI_StopAngRun(index, angle * sign);
        aiDat[index].f30 = 20;
        aiDat[index].f84 = 15;
    } else {
        s16 angle = aiNoWallSetPar(index, 12);
        if (ai_vs3_extra[index].flight_e4) {
            zdAI_RunAng(index, angle);
        } else {
            s32 y = 0, x = 0;
            zdAI_pointAng(index, angle, 200, &y, &x);
            zdAI_goPoint(index, (f32)y, (f32)x);
        }
        aiDat[index].f30 = 120;
        aiDat[index].f84 = 15;
        aiDat[index].f82 = 120;
    }
}
#endif
}
#endif
