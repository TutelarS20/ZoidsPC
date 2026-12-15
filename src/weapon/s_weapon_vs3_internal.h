#ifndef ZOIDS_S_WEAPON_VS3_INTERNAL_H
#define ZOIDS_S_WEAPON_VS3_INTERNAL_H

/* Private declarations for the VS III split of s_weapon.cpp. */
#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifdef ZOIDS_PORT64
struct ZoidState;
struct WeaponState3;
struct HSD_JObj;
struct ModelArchive;

/* Entry points shared across the split. */
s32 sWeaponSetN_vs3(ModelArchive *archive, s32 type, s32 model, ZoidState *zoid, s32 slot, s32 ammo);
s32 sWeaponGetMountBullet_vs3(ZoidState *zoid, s32 index);
void sWeaponFire_vs3(WeaponState3 *weapon);
s32 sWeaponGetBarrelParabola_vs3(WeaponState3 *weapon, Vec3 *out, f32 distance);
void sWeaponAnim_vs3(WeaponState3 *weapon);
void sWeaponMove_vs3(WeaponState3 *weapon);
void sWeaponDisp_vs3(WeaponState3 *weapon);
void sWeaponSearchSightCam_vs3(WeaponState3 *weapon, ZoidState *zoid);
void sLsrSet_vs3(HSD_JObj *source, ModelArchive *archive);
void sLsrMove_vs3(void);

/* File-local dependencies shared with the original unit. */
s32 sWeaponGetBarrelParabola_impl(WeaponState3 *weapon, Vec3 *out, f32 distance);
#ifdef PORT_GAME_API
void log_mod_weapon_fire(WeaponState3 *weapon);
#endif
#endif

#ifdef __cplusplus
}
#endif

#endif
