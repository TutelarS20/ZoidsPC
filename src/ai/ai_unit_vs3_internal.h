#ifndef ZOIDS_AI_UNIT_VS3_INTERNAL_H
#define ZOIDS_AI_UNIT_VS3_INTERNAL_H

/* Private declarations for the VS III split of ai_unit.cpp. */
#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifdef ZOIDS_PORT64
/* State shared with ai_unit.cpp. */
struct AiVs3Extra {
    s16 timer_de, timer_e0;
    s32 flight_e4;
    s16 field_e8, target_ea;
    s32 flight_cycle_ec;
};
extern AiVs3Extra ai_vs3_extra[16];
extern int ai_prologue_vs3_initializing;

/* Entry points shared across the split. */
s32 zdAI_cmpHigh_vs3(s32 index);
s32 zdAI_setHigh_vs3(s32 index, s32 mode);
void aiFlightProc_vs3(s32 index);
void aiPrologue_vs3(s32 index);
void ai_vs3(s32 index);
s16 aiEnemySearch_ReturnDistance_vs3(s32 index);
void aiZoidRunWallEscape_vs3(s16 index);
void aiZoidRunMode_vs3(s16 index, s16 a, s16 b, s16 c);
void aiZoidStep_vs3(s16 index, s16 deg);
void aiZoidJump_vs3(s16 index);
s32 aiActSuspend_FarWepStep_vs3(s16 index);
s32 aiActSuspend_FarWep_vs3(s16 index);
s32 aiActSuspend_EnemyAtck_vs3(s16 index);
s32 aiActSuspend_ObstaclePrecipice_vs3(s16 index, s16 param);
s32 aiActSuspend_Obstacle_vs3(s16 index, s16 param);
s32 aiActSuspend_SquarelyPerson_vs3(s16 index, s16 param);
s32 aiActSuspend_Partner_vs3(s16 index, s16 partner);
s32 aiActSuspend_EnemySupplement_vs3(s16 index);
void aiWepAtck_vs3(s16 index);
s32 aiNextWeapon_vs3(s32 index);
void aiWepChange_vs3(s16 index);
void aiWepChangeManual_vs3(s16 index);
void aiGrapAtck_vs3(s16 index);
#endif

#ifdef __cplusplus
}
#endif

#endif
