extern "C" {
#include "ai_unit_internal.h"
#ifdef ZOIDS_PORT64
#include "battle_ai.h"
extern s32 gametime;
static unsigned ai_seed;
void battle_ai_seed(unsigned seed) { ai_seed = seed; }
unsigned battle_ai_seconds(void) { return (unsigned)gametime / 60; }
unsigned battle_ai_random(void)
{
    // Same generator as HSD_Randi, private to gameplay decisions.
    ai_seed = ai_seed * 214013u + 2531011u;
    return ai_seed >> 16;
}
#endif
#ifdef ZOIDS_PORT64
extern s32 sWeaponGetNumber(ZoidState *zoid, s32 mount);
extern s32 sWeaponGetMountBullet(ZoidState *zoid, s32 mount);

s32 zdAI_WeaponSlotGetID(s32 index, s32 slot)
{
    if (index < 0 || index >= 16 || !Zoid[index].joint)
        return -1;
    // VS3: unsure: the shared BL weapon layout has only 20 mounts, not 28.
    if (slot < 0 || slot >= 20)
        return -1;
    return sWeaponGetNumber(&Zoid[index], slot);
}

s32 zdAI_WeaponSlotBullet(s32 index, s32 slot)
{
    if (index < 0 || index >= 16 || slot < 0 || slot >= 20)
        return 0;
    return sWeaponGetMountBullet(&Zoid[index], slot);
}

s32 aiWepSearchSlot(s32 index, s32 type_a, s32 type_b)
{
    for (s32 slot = 0; slot < 10; ++slot) {
        if (slot == aiDat[index].fAE)
            continue;
        s32 id = zdAI_WeaponSlotGetID(index, slot);
        if (id < 0 || Tea_partsdat[id].f5C < 0)
            continue;
        s16 type = Tea_bulletdat[Tea_partsdat[id].f5C].f12;
        if (zdAI_WeaponSlotBullet(index, slot) > 0 &&
            (type == type_a || type == type_b))
            return slot;
    }
    for (s32 slot = 0; slot < 10; ++slot) {
        s32 id = zdAI_WeaponSlotGetID(index, slot);
        if (id < 0 || Tea_partsdat[id].f5C < 0)
            continue;
        s16 type = Tea_bulletdat[Tea_partsdat[id].f5C].f12;
        if (type == type_a || type == type_b)
            return slot;
    }
    aiNextWeapon(index);
    return 0;
}

s16 aiNextWeaponScan(s32 index)
{
    for (s32 slot = 0; slot < 10; ++slot) {
        s32 id = zdAI_WeaponSlotGetID(index, slot);
        if (id >= 0 && Tea_partsdat[id].f5C >= 0 &&
            zdAI_WeaponSlotBullet(index, slot) > 0) {
            zdAI_WeaponChgSlot(index, slot);
            aiDat[index].f78 = 180;
            return (s16)slot;
        }
    }
    aiDat[index].f8C = 0;
    return -1;
}

/* Matches the host weapon layout in s_weapon.cpp, not the VS III DOL stride. */
typedef struct AiWeaponInverse {
    HSD_JObj *joint;
    f32 inverse[3][4];
    u8 pad_34[4];
    u8 zp_gap_end[4];
} AiWeaponInverse;
typedef struct AiWeaponMarker {
    f32 position[3];
    s32 locked;
    s32 field_10;
    u8 zp_gap_0014[4];
    ZoidState *target;
    void *source;
    HSD_JObj *joint;
    s32 object_index;
    u8 zp_gap_end[4];
} AiWeaponMarker;
typedef struct AiWeaponState {
    s32 active;
    u32 flags, state_flags;
    s32 type;
    void *archive;
    s32 model;
    u8 zp_gap_0018[4];
    void *pose;
    HSD_JObj *mount_joint, *link_joint, *link_target;
    HSD_JObj *pre_link_joint, *pre_link_target, *target_joint, *scope_joint;
    ZoidState *owner;
    u8 pad_3C[8];
    HSD_JObj *barrels[12];
    HSD_JObj *trace_joints[13];
    f32 trace_positions[13][3];
    u8 zp_gap_0144[4];
    AiWeaponInverse inverses[12];
    s32 animation, ammo;
    f32 range, rate;
    s32 color, bullet_kind, marker_count, marker_cursor;
    s16 drain;
    u8 pad_406[2];
    u8 zp_gap_0408[4];
    AiWeaponMarker markers[20];
} AiWeaponState;
extern AiWeaponState sWeapon[100];

s32 zdAI_IsFire(s32 index)
{
    if (index < 0 || index >= 16 || !Zoid[index].joint ||
        Zoid[index].death_started)
        return 0;
    s32 weapon_index = sWeaponGetMountIndex(&Zoid[index], Zoid[index].weapon_mount);
    if (weapon_index < 0 || weapon_index >= 100)
        return 0;
    AiWeaponState *weapon = &sWeapon[weapon_index];
    if (weapon->active == 0 || weapon->marker_count < 0 || weapon->marker_count > 20)
        return 0;
    for (s32 i = 0; i < weapon->marker_count; ++i) {
        AiWeaponMarker *marker = &weapon->markers[i];
        if (marker->joint && marker->locked &&
            (!marker->target ||
             (marker->target->joint && !marker->target->death_started)))
            return 1;
    }
    return 0;
}

/* VS III adds these fields after the BL AI record. Other AI ports must share them. */
AiVs3Extra ai_vs3_extra[16];

void ai_log_summary(s32 index)
{
    static int last_action[16];
    static void *last_owner[16];
    ZoidState *z = &Zoid[index];
    s32 *state = (s32 *)z->ai;
    s32 target = z->target_slot;
    s32 attack = z->action >= 14 && z->action <= 22 ? z->action - 13 : 0;
    s16 *ranges = (s16 *)((u8 *)&Tea_zoiddat[z->type] + 0x6c6);
    s16 *angles = ranges + 24;
    if (last_owner[index] != z->ai) {
        last_owner[index] = z->ai;
        last_action[index] = z->action;
        port_ai_log("frame=%llu slot=%d action_initial=%d\n", ai_log_frame, index, z->action);
    } else if (last_action[index] != z->action) {
        port_ai_log("frame=%llu slot=%d action_change=%d->%d observation=frame_start\n",
                    ai_log_frame, index, last_action[index], z->action);
        last_action[index] = z->action;
    }
    if (ai_log_frame % 30 == 0) {
        port_ai_log("frame=%llu slot=%d type=%d action=%d request=%d mode=%d flags=0x%x routine=%s cycle=%d route=%d state=%d next=%d target=%d distance=%.3f angle_rad=%.4f melee_range=%d half_angle_deg=%.1f\n",
                    ai_log_frame, index, z->type, z->action, z->requested_action,
                    state[16], (unsigned)state[17],
                    ai_vs3_extra[index].flight_e4 ? "aiFlightProc_vs3" : "ai_vs3",
                    ai_vs3_extra[index].flight_cycle_ec, Tea_aidat[index].f34,
                    aiDat[index].fAA, aiDat[index].fAC, target,
                    target < 16 ? z->distances[target] : -1.0,
                    target < 16 ? z->target_angles[target] : 100.0,
                    ranges[attack], angles[attack] * 0.5);
    }
}

void ai_log_range_details(s32 index)
{
    ZoidState *z = &Zoid[index];
    s32 t = z->target_slot;
    if (t >= 16) return;
    ZoidState *other = &Zoid[t];
    s32 attack = z->action >= 14 && z->action <= 22 ? z->action - 13 : 0;
    s16 *ranges = (s16 *)((u8 *)&Tea_zoiddat[z->type] + 0x6c6);
    float angle = z->target_angles[t];
    float dy = z->position[1] - other->position[1];
    float half_angle = ranges[24 + attack] * (3.1415926f / 360.0f);
    const char *reason = !other->joint ? "no_joint" :
        other->death_started ? "dead" :
        other->slot == z->slot ? "same_team" :
        z->distances[t] > ranges[attack] ? "range" :
        (dy > 15.0f || dy < -15.0f) ? "height" :
        (angle > half_angle || angle < -half_angle) ? "facing" :
        other->field_1E50 ? "target_status" : "flag_or_angle_unavailable";
    port_ai_log("frame=%llu slot=%d check=target_geometry target=%d reason=%s distance=%.3f range=%d angle_rad=%.4f half_angle_rad=%.4f height_delta=%.3f target_status=%d\n",
                ai_log_frame, index, t, reason, z->distances[t], ranges[attack],
                angle, half_angle, dy, other->field_1E50);
}

#endif
extern s32 aiCom[7];
extern s32 DEV_PRT_BUF[20];
extern void zdAI_UseOption(s32 index);
#pragma force_active on
AiData3 aiDat[16];
s32 DEV_PRT_BUF[20];
s32 aiCom[7];
#pragma force_active off
void DEV_EXPRINT(char *str, s32 index)
{
    if (index == 2) {
        printf("%d : ", index);
        printf(str);
    }
}
#undef lit_374
#define lit_374 "%d : "

#ifdef ZOIDS_PORT64
int ai_prologue_vs3_initializing;
#endif
void aiPrologue(s32 index)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3 && !ai_prologue_vs3_initializing) {
        aiPrologue_vs3(index);
        return;
    }
#endif
    ZoidState *zoid;

    OSReport("AI Start \n");
    ZeroMemory(&aiDat[index], sizeof(AiData3));
    aiDat[index].f00 = 0;
    aiDat[index].f28 = 0;
    aiDat[index].f2C = 0;
    aiDat[index].f30 = 0;
    aiDat[index].f3C = 20;
    aiDat[index].f3E = 30;
    aiDat[index].f40 = 25;
    aiDat[index].f42 = 0;
    aiDat[index].f38 = 0;
    aiDat[index].f44 = 1;
    aiDat[index].f46 = 1;
    aiDat[index].f48 = 7;
    aiDat[index].f4A = 2;
    aiDat[index].f4C = 1;
    aiDat[index].f50 = 0;
    aiDat[index].f52 = 0;
    aiDat[index].f54 = 0;
    aiDat[index].f58 = 0;
    aiDat[index].f60 = 0;
    aiDat[index].f68 = 0;
    aiDat[index].f6C = 0;
    aiDat[index].f70 = 0;
    aiDat[index].f34 = 0;
    aiDat[index].f72 = 90;
    aiDat[index].f74 = 60;
    aiDat[index].f78 = 180;
    aiDat[index].f7A = 110;
    aiDat[index].f7C = 300;
    aiDat[index].f7E = 30;
    aiDat[index].f80 = 120;
    aiDat[index].f82 = 60;
    aiDat[index].f86 = -1;
    aiDat[index].f8C = 1;
    aiDat[index].f90 = 0;
    aiDat[index].f94 = 0;
    aiDat[index].f98 = 0;
    aiDat[index].f9C = 0;
    aiDat[index].fA0 = 0;
    aiDat[index].fA4 = 1;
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
    aiDat[index].fE0 = 0;
    TEA_SetTimerInit();
    if (index < 0) {
        return;
    }
    if (index >= 16) {
        return;
    }
    zoid = &Zoid[index];
    TEA_aitypeload(index, Zoid[index].field_20A0);
    aiDat[index].fE0 = 0;
    aiDat[index].f30 = 0;
    aiDat[index].f3E = Tea_zoiddat[zoid->type].f6C6;
    aiDat[index].fD2 = zoid->option_type;
    zdAI_Look(index);
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) {
        aiDat[index].fCC = battle_ai_seconds();
        aiDat[index].fD0 = 0;
    } else
#endif
    {
        aiDat[index].fCC = OSGetTime() / (__OSBusClock / 4);
        aiDat[index].fD0 = OSGetTime() / (__OSBusClock / 4) - aiDat[index].fCC;
    }
    aiDat[index].fAA = -1;
    aiDat[index].fBC = 1;
    aiDat[index].f84 = 0;
}
#undef lit_387
#define lit_387 "AI Start \n"

void aiEpilogue(s32 index)
{
    ZeroMemory(&aiDat[index], sizeof(AiData3));
}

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
#pragma push
#pragma dont_inline off
#pragma auto_inline off
static inline s16 aiTeaDA(s32 i) { return TEAX(i).fDA; }
void ai(s32 index)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ai_vs3(index); return; }
#endif
    char *mode_names[6] = { "\x96\xb3\x82\xb5", "\x94\xbc\x8c\x61\x93\xe0", "\x94\xbc\x8c\x61\x8a\x4f", "\x8a\x70\x93\x78\x88\xdb\x8e\x9d", "\x8e\xfc\x82\xe9", "" };
    char *cmd_names[8] = { "\x96\xb3\x82\xb5", "\x93\x47\x82\xf0\x92\x54\x82\xb7", "targetSet", "Next\x93\x47", "\x95\x90\x8a\xed\x95\xcf\x8d\x58", "\x82\x50\x94\xad\x8e\xcb", "\x8a\x69\x93\xac\x8d\x55\x8c\x82", "" };
    s32 unk28 = 0;
    f32 fl = 0.0f;
    s32 ang = 0;
    s32 unk16 = 0;
    s32 suspend = 1;
    ZoidAIState3 *aist;
    s32 dead = 0;
    ZoidState *zoid;
    s16 rnd = (s16)(((OSGetTime() * 8) / ((__OSBusClock / 4) / 125000)) % 100);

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
    dead = index;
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
    if (aiDat[index].f38 < -TEAX(index).fD0) {
        aiDat[index].f60 = 1;
        aiDat[index].f64 = 1;
    }
    (void)(aiDat[index].f58 == 0);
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
    if (aiDat[index].fD0 != (s16)(OSGetTime() / (__OSBusClock / 4) - aiDat[index].fCC)) {
        aiDat[index].fD0 = OSGetTime() / (__OSBusClock / 4) - aiDat[index].fCC;
        if (vcSeekMode == 0 && TEAX(index).fDA > 0 && aiTeaDA(index) < (s32)aiDat[index].fD0) {
            TEA_aitypeload(index, TEAX(index).fD8);
            aiDat[index].fCC = OSGetTime() / (__OSBusClock / 4);
            aiDat[index].fD0 = OSGetTime() / (__OSBusClock / 4) - aiDat[index].fCC;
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
        }
    }
    if (aiDat[index].f30 > 0) {
        aiDat[index].f30--;
    }
    (void)(aiDat[index].fE0 == 0);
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
    aiDat[index].f52++;
    if (0.0f == zoid->speed) {
        aiDat[index].fDA++;
    } else {
        aiDat[index].fDA = 0;
    }
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3 && ai_vs3_extra[index].flight_e4) {
        aiFlightProc_vs3(index);
        return;
    }
#endif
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
        aiDat[index].fD8 = 0;
        aiDat[index].fB8 = 0;
        aiZoidRun_ResetCommand(index);
    }
    suspend = aiActSuspend_Obstacle(index, zoid->speed);
    aiActSuspend_FarWepStep(index);
    if (aiTerritoryCheck(index) == 1) {
        return;
    }
    if (aiDat[index].f68 == 1 && aiDat[index].f64 == 1) {
        return;
    }
    dead = index;
    aiActOrbitChk(index);
    if (aiDat[index].f82 > 0) {
        return;
    }
    if (index != 2 || aiActSuspend_Partner(aist->f90, aist->f74) == 0) {
        suspend = aiActSuspend_EnemySupplement(index);
    } else {
        return;
    }
    switch (aiDat[index].fE0) {
    case 0:
        if (aiActSuspend_SquarelyPerson(index, zoid->target_slot) != 0) {
            (void)0;
        } else {
        }
        aiDat[index].fE0++;
        break;
    case 1:
        aiActSuspend_FarWep(index);
        aiDat[index].fE0++;
        break;
    case 2:
        if (aiActSuspend_EnemyAtck(index) == 1) {
            (void)0;
        }
        aiDat[index].fE0++;
        break;
    case 3:
        aiDat[index].fE0++;
        break;
    case 4:
        if (0.0f == zoid->speed) {
            aiActSuspend_ZoidStoped(index);
        }
        aiDat[index].fE0++;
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
        aiDat[index].fE0++;
        break;
    default:
        if (suspend == 0) {
            aiZoidRun(index);
        }
        aiDat[index].fE0 = 0;
        break;
    }
}
#undef TEAX
#pragma pop
#undef lit_392
#define lit_392 "\x96\xb3\x82\xb5"
#undef lit_393
#define lit_393 "\x94\xbc\x8c" "a\x93\xe0"
#undef lit_394
#define lit_394 "\x94\xbc\x8c" "a\x8aO"
#undef lit_395
#define lit_395 "\x8ap\x93x\x88\xdb\x8e\x9d"
#undef lit_396
#define lit_396 "\x8e\xfc\x82\xe9"
#undef lit_397
#define lit_397 ""
#undef lit_399
#define lit_399 "\x93G\x82\xf0\x92T\x82\xb7"
#undef lit_400
#define lit_400 "targetSet"
#undef lit_401
#define lit_401 "Next\x93G"
#undef lit_402
#define lit_402 "\x95\x90\x8a\xed\x95\xcf\x8dX"
#undef lit_403
#define lit_403 "\x82P\x94\xad\x8e\xcb"
#undef lit_404
#define lit_404 "\x8ai\x93\xac\x8dU\x8c\x82"

void aiWepAtck(s16 index)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { aiWepAtck_vs3(index); return; }
#endif
    s16 id = 0;
    s16 bullet = 0;
    s16 type = 0;

    id = zdAI_WeaponGetID(index);
    if (id >= 0) {
        bullet = Tea_partsdat[id].f5C;
    }
    if (bullet >= 0) {
        type = Tea_bulletdat[bullet].f12;
    }
    if (aiDat[index].f54 == 1) {
        if ((s32)Tea_aidat[index].f01 == 1 && type == 0) {
            aiWepAtckFire(index);
        }
        if ((s32)Tea_aidat[index].f01 == 1 && type == 2) {
            aiWepAtckFire(index);
        }
        if ((s32)Tea_aidat[index].f03 == 1 && type == 1) {
            aiWepAtckFire(index);
        }
    } else {
        if ((s32)Tea_aidat[index].f03 == 1 && type == 1 && zdAI_IsTarget(index)) {
            aiWepAtckFire(index);
        }
        if ((s32)Tea_aidat[index].f01 == 1 && (type == 0 || type == 2) && zdAI_IsTarget(index)) {
            aiWepAtckFire(index);
        }
    }
}

void aiWepAtckFire(s32 index)
{
#ifdef ZOIDS_PORT64
    /* A single press would otherwise be spent while the next mount is deploying. */
    if (PORT_IS_BL_CAMPAIGN && aiDat[index].f74 < 0 && !zdAI_WeaponMountReady_vs3(index))
        return;
#endif
    s16 id = 0;
    s16 bullet = 0;
    s16 type = 0;

    id = zdAI_WeaponGetID(index);
    if (id >= 0) {
        bullet = Tea_partsdat[id].f5C;
    }
    if (bullet >= 0) {
        type = Tea_bulletdat[bullet].f12;
    }
    if (aiDat[index].f76 <= 0) {
        if (type == 1) {
            if (aiDat[index].f74 < 0) {
                aiDat[index].f74 = Tea_aidat[index].f54;
                zdAI_WeaponFire1(index);
            }
            if (aiDat[index].f74 > 0 && (s32)Tea_aidat[index].f04 == 1) {
                zdAI_WeaponFireON(index);
                zdAI_WeaponFire1(index);
            }
        } else {
            if (aiDat[index].f74 < 0) {
                aiDat[index].f74 = Tea_aidat[index].f54;
                zdAI_WeaponFire1(index);
            }
            if (aiDat[index].f74 > 0 && (s32)Tea_aidat[index].f02 == 1) {
                zdAI_WeaponFireON(index);
                zdAI_WeaponFire1(index);
            }
        }
    }
}
s32 aiNextWeapon(s32 index)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return aiNextWeapon_vs3(index);
#endif
    s32 tries = 0;
    s32 bullet = 0;
    s32 ready = 1;

    if (aiDat[index].f78 > 0)
        return 0;
    for (tries = 0; tries < 28; tries++) {
        zdAI_WeaponChg(index);
        bullet = zdAI_WeaponBullet(index);
        if (bullet != 0)
            break;
    }
    if (bullet == 0)
        ready = 0;
    aiDat[index].f8C = ready;
    aiDat[index].f78 = 180;
    return ready;
}
void aiWepChange(s16 index)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { aiWepChange_vs3(index); return; }
#endif
    if (Tea_aidat[index].f64) {
        aiWepChangeManual(index);
        return;
    }
    aiNextWeapon(index);
    aiDat[index].f78 = Tea_aidat[index].f58;
    aiDat[index].f76 = 0;
}

void aiWepChangeManual(s16 index)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { aiWepChangeManual_vs3(index); return; }
#endif
    s16 i = 0;
    s16 best = 0;
    s16 cnt = 0;
    s16 chosen = -1;
    s16 old = aiDat[index].fD0;

    best = 0;
    cnt = 0;
    for (i = 1; i < 10; i++) {
        cnt++;
        if (Tea_aidat[index].f66[i] == 0) {
            break;
        }
    }
    if (cnt == 9 && Tea_aidat[index].f66[9] != 0) {
        cnt = 10;
    }
    for (i = 0; i < cnt; i++) {
        if (old >= Tea_aidat[index].f66[i]) {
            best = i;
        }
    }
    if (aiDat[index].fC0 == 1) {
        if (aiDat[index].fB6 < Tea_aidat[index].f7A[best]) {
            chosen = Tea_aidat[index].fA2[best];
        } else {
            chosen = Tea_aidat[index].fB6[best];
        }
    } else {
        chosen = Tea_aidat[index].fB6[best];
    }
    if (chosen != aiDat[index].fAE) {
        zdAI_WeaponChgSlot(index, chosen);
        aiDat[index].f78 = Tea_aidat[index].f58;
        aiDat[index].fAE = chosen;
        aiDat[index].f76 = 0;
    }
}
void aiOpt1Use(s16 index)
{
    if ((s32)Tea_aidat[index].fCB == 1) {
        zdAI_UseOption(index);
    }
}

void aiGrapAtck(s16 index)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { aiGrapAtck_vs3(index); return; }
#endif
    s16 a = 0;
    s16 b = 0;
    s16 c = 0;
    s16 rnd = (s16)(((OSGetTime() * 8) / ((__OSBusClock / 4) / 125000)) % 51);
    s32 d = 0;

    if (Tea_aidat[index].f00 != 0 && Tea_aidat[index].f09 != 0 && aiDat[index].f64 != 1 && aiDat[index].f54 != 0 && zdAI_IsAtack(index) && aiDat[index].f80 <= 0 && rnd < (100 - Tea_aidat[index].f07) / 2) {
        if (aiDat[index].f7E < 0) {
            aiDat[index].f7E = Tea_aidat[index].f4C;
        }
        if (rnd >= Tea_aidat[index].f2A / 2) {
            aiZoidJump(index);
        }
        zdAI_Atack1(index);
    }
}
}
