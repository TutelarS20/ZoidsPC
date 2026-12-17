#ifndef ZOIDS_CAMERA_VS3_INTERNAL_H
#define ZOIDS_CAMERA_VS3_INTERNAL_H

/* Private declarations for the VS III split of camera.cpp. */
#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifdef ZOIDS_PORT64
struct CameraState2;
struct ZoidState;
struct CamMine;

/* Data shared with camera.cpp. */
extern const f32 lit_377[1];
extern const f64 lit_489[1];
extern const f64 lit_490[1];
extern const f32 lit_491[1];
extern char *str00;

/* Entry points shared across the split. */
void sCameraReset_vs3(CameraState2 *camera);
void sCameraCalcET_vs3(CameraState2 *camera);
void setCamTgtLockOFF_vs3(CameraState2 *camera);
void setCamTgtLockON_vs3(CameraState2 *camera);
void camPara_vs3(CameraState2 *camera);
s32 camZdLimit2_vs3(CameraState2 *camera, ZoidState *zoid);
void camInEnemy_vs3(CameraState2 *camera, ZoidState *zoid);
void camInMine_vs3(CamMine *camera, ZoidState *zoid);
void camLimit_vs3(CameraState2 *camera);
void camSameTime_vs3(CameraState2 *camera);
void linierCamXZ_vs3(CameraState2 *camera, s32 snap);
s32 searchCamBetterOnAtk_vs3(CameraState2 *camera, ZoidState *zoid, s32 slot);
void searchCamBetterOn_vs3(CameraState2 *camera);
void sCameraON_vs3(CameraState2 *camera);
void sCameraFollow_vs3(CameraState2 *camera, int snap);
void sCameraSetShadow_vs3(CameraState2 *camera);
void zdSuperAtackAng_vs3(ZoidState *zoid, CameraState2 *camera);
s32 zdSatkOk_vs3(ZoidState *zoid);
void sCameraCtrl_vs3(CameraState2 *camera);
void camOnStart_vs3(CameraState2 *camera);
void camOnWin_vs3(CameraState2 *camera);
#endif

#ifdef __cplusplus
}
#endif

#endif
