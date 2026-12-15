#ifndef ZOIDS_S_DISP_INTERNAL_H
#define ZOIDS_S_DISP_INTERNAL_H

/* Private declarations for the Battle Legends split of s_disp.cpp. */
#include "types.h"
#include "s_disp_vs3_internal.h"

extern void SetAnimArc2(ModelArchive *archive, s32 model, s32 selected);
extern HSD_JObj *GetChild(HSD_JObj *joint, s32 first, s32 second, s32 third, s32 fourth, s32 fifth);
extern void HSD_JObjDisp(HSD_JObj *joint, void *a, s32 b, s32 c);
extern MessageCamera sCamera[];
extern s32 winF;
#ifdef ZOIDS_PORT64
extern s32 bp4pNm[10];
#endif
extern void sDispLoadPartsMessage(void);
extern s32 getEndF(HSD_JObj *joint);
extern s32 HSD_Randi(s32 maximum);
extern "C" int port_menu_scene_active(void);

void s1pWeapon(WeaponCamera *camera, ZoidState *zoid, HSD_JObj *joint);
void s1pTimer(HSD_JObj *joint);
void s1pTarget(CameraState2 *camera, ZoidState *zoid);
void sDispBP(void *enable);

#endif
