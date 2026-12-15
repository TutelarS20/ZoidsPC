#ifndef ZOIDS_COL_VS3_H
#define ZOIDS_COL_VS3_H

#ifdef __cplusplus
extern "C" {
#endif
#include "types.h"
extern "C" {
#include "ground_collision.h"
}
#include "zoid3.h"
#ifdef __cplusplus
}
#endif

s32 hitCalcEasy_vs3(ZoidState *zoid, s32 damage);
f32 sColPtN_vs3(Vec3 *start, Vec3 *end, GroundMask *mask, u16 *polygon);
extern "C" f32 sColPt01n_vs3(Vec3 *start, Vec3 *end, u16 *indices, GroundMask *mask, u16 *polygon);
extern "C" void sColPosGetXZ_vs3(s32 *column, s32 *row, f32 x, f32 z);
f32 sColPosLessAndY_vs3(Vec3 *point, u16 *polygon, GroundMask *mask, f32 maximum);
f32 sAngPoint3dR_vs3(Vec3 *a, Vec3 *b);
f32 sAngPoint3dRb_vs3(Vec3 *a, Vec3 *b);
f32 sLenPoint3dR2_vs3(Vec3 *point);
f32 sRotLinear_vs3(f32 target, f32 current, f32 amount);
void sSetRxRzFt_vs3(ZoidState *zoid, FootJoint *front, FootJoint *back, f32 *rx, f32 *rz);
void ik3dF_vs3(ZoidState *zoid, FootJoint *foot);
s32 searchZoid1_vs3(ZoidState *zoid, s32 index);
void chkTargetZoid_vs3(ZoidState *zoid);
void sZoidTarget_vs3(ZoidState *zoid);
f32 calcAng1_vs3(f32 *point);
extern "C" f32 calcAng1(f32 *point);
struct Missile3;
void sMissileHitOn_vs3(Missile3 *missile);
void getWarn_vs3(f32 *position, f32 *out);
extern "C" void getWarn(f32 *position, f32 *out);
struct WeaponState3;
void sWeaponSetCounter_vs3(s32 index);
void sWeaponSightCom_vs3(WeaponState3 *weapon);
extern "C" void zdGetDeadPoly_vs3(void *zoid, f32 *position);
void zdGrBallMovePoly_vs3(ZoidState *zoid, u16 polygon, Vec3 *movement, s32 *count, s32 mode);
u16 *zdColPosTBL_vs3(HSD_JObj *joint);
void sEffectLight_vs3(void);
struct HSD_LObj;
extern HSD_LObj *sEffectLights_vs3[100];

#endif
