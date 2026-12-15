#ifndef ZOIDS_ZOID_HIGH_VS3_H
#define ZOIDS_ZOID_HIGH_VS3_H

#include "types.h"
#include "joint.h"

struct ZoidState;

void calcHigh_vs3(ZoidState *zoid, void *ai);
void moveHigh_vs3(ZoidState *zoid, void *ai);
void limitHigh_vs3(f32 *position);
void limitHigh2_vs3(f32 *position);
void limitHighAng_vs3(ZoidState *zoid);
f32 limitHighB_vs3(f32 distance);
f32 limitHighH_vs3();
f32 limitHighL_vs3();
void zdLimitHigh_vs3(ZoidState *zoid);
void resetCoDmg_vs3(void *head);
void setCoDmgR_vs3(void *first, void *second);
void zdChgAction_vs3(ZoidState *zoid);
void zdAnimRate_vs3(f32 rate, ZoidState *zoid);
s32 zdCoFlag_vs3(ZoidState *zoid, u32 flags);
void zdSmokeForce_vs3(void *foot);
s32 chkSusumu_vs3(HSD_JObj *joint, f32 *direction);
s32 chkMapFly_vs3(s32 slot);
void ftSlide_vs3(ZoidState *zoid);

#endif
