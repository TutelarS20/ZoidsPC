#ifndef ZOIDS_MAIN_UNIT_VS3_INTERNAL_H
#define ZOIDS_MAIN_UNIT_VS3_INTERNAL_H

/* Private declarations for the VS III split of main_unit.cpp. */
#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifdef ZOIDS_PORT64
struct ZoidState;

/* Data shared with main_unit.cpp. */
extern u32 fixt[];
extern const char lit_902[21];

/* Entry points shared across the split. */
void batFlag_vs3(void);
void mainLoop_vs3(void);
void main_vs3(void);
s32 calcEndBattle_vs3(void);
s32 calcEndMission_vs3(void);
s32 calcEndVs4p_vs3(void);
s32 calcEnd_vs3(void);
s32 gameWin_vs3(void);
void game1_vs3(void);
void draw1_vs3(s32 first_camera);
s32 putBP_vs3(void);
void voiceSet_vs3(s32 who);
void zdOnGround_vs3(ZoidState *zoid);
s32 fixGet_vs3(void);
#endif

#ifdef __cplusplus
}
#endif

#endif
