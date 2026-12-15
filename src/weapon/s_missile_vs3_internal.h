#ifndef ZOIDS_S_MISSILE_VS3_INTERNAL_H
#define ZOIDS_S_MISSILE_VS3_INTERNAL_H

/* Private declarations for the VS III split of s_missile.cpp. */
#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifdef ZOIDS_PORT64
struct Missile3;
struct MisZoid3;
struct WeaponInverse3;

/* Entry points shared across the split. */
void sMissilePrologueU_vs3(s32 usb);
void misProcParabola_vs3(Missile3 *missile);
void misProcGround_vs3(Missile3 *missile);
void misProc_vs3(Missile3 *missile);
void sMissileSetAnim_vs3(Missile3 *missile, s32 selected);
void sMissileSet_vs3(MisZoid3 *owner, MisZoid3 *target_zoid, Missile3 *target_missile, s32 lock, MisMtx mtx, s32 bullet, s32 extra_damage);
void sMissilePurge_vs3(Missile3 *missile);
void sMove_vs3(Missile3 *missile);
void sAtack_vs3(Missile3 *missile);
s32 sMissileAtk_vs3(Missile3 *missile, WeaponInverse3 *target);
s32 sMissileZoid1_vs3(Missile3 *missile, MisZoid3 *zoid);
void sMissileMis1_vs3(Missile3 *missile, Missile3 *other);
void sMissileZoid1Mine_vs3(Missile3 *missile, MisZoid3 *zoid);
void sMissileZoid_vs3(void);
void sMissileLight_vs3(void);
#endif

#ifdef __cplusplus
}
#endif

#endif
