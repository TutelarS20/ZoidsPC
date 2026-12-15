#ifndef ZOID_ACT_INTERNAL_H
#define ZOID_ACT_INTERNAL_H

/* Private Battle Legends split of zoid_act.cpp; include inside the units' C linkage block. */
#include "zoid_act_vs3_internal.h"

extern f32 sinf(f32 x);
extern f32 cosf(f32 x);

static inline f32 wsinf(f32 x)
{
    return sinf(x);
}

static inline f32 wcosf(f32 x)
{
    return cosf(x);
}

extern const f64 lit_859[1];

extern void ZoidWalkSusumu(ZoidState *zoid);
extern void ZoidSusumuV(ZoidState *zoid);

extern void flyZoid(ZoidState *zoid);
extern void dmgZoid(ZoidState *zoid);
extern f32 sLenPoint3dR(f32 *point);
extern void ZoidToFly(ZoidState *zoid);
extern void ZoidSiseiFace(ZoidState *zoid);
extern f32 zdColPosY(f32 *point, u16 *selector);
extern void zdChgNormal(ZoidState *zoid);
extern void zdLinierTm(ZoidState *zoid, s32 frames);
extern void ZoidWalk(ZoidState *zoid);
extern void ZoidSuberi(ZoidState *zoid);
extern void zdZuri(ZoidState *zoid);
extern void ZoidJump(ZoidState *zoid);
extern void zdModeGene(ZoidState *zoid);
extern void ZoidTurnR(ZoidState *zoid, s32 mode);
extern void ZoidTurnL(ZoidState *zoid, s32 mode);
extern void ZoidStop1(ZoidState *zoid);
extern void ZoidDash1(ZoidState *zoid);
extern void ZoidActAtack(ZoidState *zoid);
extern void ZoidActStep(ZoidState *zoid);
extern void ZoidActDmg2(ZoidState *zoid);
extern void ZoidActDmg3(ZoidState *zoid);
extern void ZoidActDeadly(ZoidState *zoid);
extern void ZoidActDead(ZoidState *zoid);
extern void ZoidActDeath(ZoidState *zoid);
extern void ZoidActMotion(ZoidState *zoid);
extern void ZoidActWin(ZoidState *zoid);
extern void angLimit(f32 *angle);
void ZoidMove(ZoidState *zoid);
extern void ZoidActStepF(ZoidState *zoid);

#endif
