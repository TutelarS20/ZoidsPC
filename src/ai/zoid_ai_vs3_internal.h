#ifndef ZOIDS_ZOID_AI_VS3_INTERNAL_H
#define ZOIDS_ZOID_AI_VS3_INTERNAL_H

/* Private declarations for the VS III split of zoid_ai.cpp. */
#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifdef ZOIDS_PORT64
struct ZoidState;

/* Entry points shared across the split. */
void zdExecAI_vs3(ZoidState *zoid);
void ZoidAI_vs3(void);
s32 zdAI_WeaponBullet_vs3(s32 index);
s32 zdAI_SearchEnemy_vs3(s32 index);
void zdAI_SetZoid0_vs3(s32 index, s32 target);
s32 zdAI_IsTurn_vs3(s32 index);
void zdAI_Run_vs3(s32 index, s32 degrees);
void zdAI_RunAng_vs3(s32 index, s32 degrees);
void zdAI_StopAngRun_vs3(s32 index, s32 degrees);
void zdAI_SetLen1_vs3(s32 index, f32 distance, u32 radius_mode);
void zdAI_SetAngle_vs3(s32 index, s32 angle_mode, s32 degrees, s32 speed);
s32 zdAI_IsAtack_vs3(s32 index);
void zdAI_Step_vs3(s32 index, s32 degrees);
s32 zdAI_Look_vs3(s32 index);
f32 zdAI_goY_vs3(s32 index, s32 degrees, f32 distance);
s32 zdAI_goWall_vs3(s32 index, s32 distance, s32 degrees);
s32 zdAI_AngZoidME2_vs3(s32 index, s32 target);
s32 zdAI_AngZoidEM_vs3(s32 index);
void zdAI_stopNow_vs3(s32 index);
s32 zdAI_freeAng_vs3(s32 index, s32 angle);

/* File-local dependencies shared with the original unit. */
void zdExecAI(ZoidState *zoid);
void goFrom(ZoidState *zoid);
#endif

#ifdef __cplusplus
}
#endif

#endif
