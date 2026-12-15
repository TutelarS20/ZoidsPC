#ifdef ZOIDS_PORT64
#include "../../port/src/port_menu_scope.h"
extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "types.h"
#ifndef MODELARCHIVE_MODELS_OFS /* port64: include/port64/static_desc.h */
#define MODELARCHIVE_MODELS_OFS 0x3C
#endif

#define NULL ((void *)0)

#include "game_save.h"
#include "ttl_internal.h"
#include "../../port/src/port_vanilla_config.h"
#include "joint.h"
#include "dvd_file.h"
#define TTL_JOBJ_FLAGS(j) ((j)->flags)
#define TTL_JOBJ_ROT_Y(j) ((j)->rotation[1])
#define TTL_JOBJ_SCALE_X(j) ((j)->scale.x)
#define TTL_JOBJ_TRANS_X(j) ((j)->translation.x)
#define TTL_JOBJ_TRANS_Y(j) ((j)->translation.y)
#include "../../port/src/port_ui_game.h"
#include "../../port/src/port_game.h"
#include "../../port/src/port_main_menu.h"
#include "../../port/src/port_debug.h"
#include "../zoid/zoid_vs3.h"
#include "ttl_main_vs3_internal.h"

extern HSD_JObj *GetChild(HSD_JObj *joint, s32 a, s32 b, s32 c, s32 d, s32 e);
extern s32 menudispyesnoflag;
extern s32 menudispyesnopoint;
extern u8 menuZoidBattleModeSingleTeam;
extern PadState * sPad1;
extern void sPadAll(void);
extern void SeRet(void);
extern PadState * sPad2;
extern void SeSelectB(void);
extern void jobjCopyPos(HSD_JObj *src, HSD_JObj *dst);
extern void HSD_JObjDispAll(HSD_JObj *joint, void *mtx, u32 flags, u32 rendermode);
extern void SeConfirm(void);
extern s32 SeOn(s32 se);
extern s32 menuSE_FLAG_ON;
extern s32 menuSE_FLAG_L;
extern s32 menuSE_FLAG_R;
extern s16 TEA_menufnc2p0(sptr a, sptr b, s16 c, s16 d, s32 e, s32 f);
extern void menu_sDispBattleShop(void);
extern PadState sPad[4];
extern void menu_sDispVsFistFarm(void);
extern void menuseon_down(void);
extern void menuseon_up(void);
extern s32 menuYesNoMask(s32 point, char *msg1, char *msg2, s32 pad1, s32 pad2, s32 pad3, s32 pad4);
extern s16 menufarmcl[20];
extern s8 menuvsmode[2];
extern s16 ttl_vs_modeLR;
extern s32 chkMapBP(s32 player);
extern s32 menuYesNo(s32 point, char *msg1, char *msg2);
char *GetMenuMsgAdr(s16 msg);
void MessageBox(char *msg);
extern void * menu1p;

#ifdef ZOIDS_PORT64
s32 menuYesNo_vs3(s32 point, char *msg1, char *msg2)
{
    return menuYesNoMask(point, msg1, msg2, 1, 1, 1, 1);
}
#endif

#ifdef ZOIDS_PORT64
s16 TEA_menufnc2p_vs3(sptr a, sptr b, s16 c, s16 d)
{
    return TEA_menufnc2p0(a, b, c, d, 0, 0);
}
#endif

#ifdef ZOIDS_PORT64
s32 TEA_menufnc12p_vs3(s16 *a, s16 *b, s16 c, s16 d)
{
    if (*b == -1) {
        *b = *a;
        *a = 0;
        if (*b > c - d) {
            *b = c - d;
            *a = d - 1;
        }
    }
    if (sPad1->field_57 || sPad2->field_57) {
        if (*a == 0) {
            if (*b < 1) { *b = c - d; *a = d - 1; }
            else --*b;
        } else --*a;
        menuseon_up();
    } else if (sPad1->field_58 || sPad2->field_58) {
        if (*a != d - 1) ++*a;
        else if (*a + *b < c - 1) ++*b;
        else { *a = 0; *b = 0; }
        menuseon_down();
    } else {
        if (sPad2->field_5A && menuSE_FLAG_ON) {
            if (menuSE_FLAG_R) SeSelectB();
            menuSE_FLAG_R = 1;
        }
        if (sPad2->field_59 && menuSE_FLAG_ON) {
            if (menuSE_FLAG_L) SeSelectB();
            menuSE_FLAG_L = 1;
        }
    }
    menuSE_FLAG_ON = 1;
    return *b + *a;
}
#endif

#ifdef ZOIDS_PORT64
void MessageBoxBatShop_vs3(char *msg)
{
    MessageBox(msg);
    SeConfirm();
    do {
        sPadAll();
        sPad2->field_47 = 0;
        sPad2->field_62 = 0;
        menu_sDispBattleShop();
    } while (sPad1->pressed_a == 0 && sPad1->field_5E == 0);
    SeOn(0x6F);
    menudispyesnoflag = 0;
}
#endif

#ifdef ZOIDS_PORT64
void menu_sDispVsFarmPlayer1IconEnt_vs3(void)
{
    if (((u8)menuZoidBattleModeSingleTeam != 0 || ttl_vs_modeLR == 0) && menuvsmode[0] == 8) {
        HSD_JObj *src = GetChild(((MenuArchive *)menu1p)->joints[3], 0, 3, 1, -1, -1);
        HSD_JObj *dst = GetChild(((MenuArchive *)menu1p)->joints[5], 0, 1, -1, -1, -1);
        jobjCopyPos(src, dst);
        HSD_JObjDispAll(dst, 0, 7, 0);
    }
}
#endif

#ifdef ZOIDS_PORT64
void menu_sDispVsFarmPlayer2IconEnt_vs3(void)
{
    if (((u8)menuZoidBattleModeSingleTeam != 0 || ttl_vs_modeLR == 1) && menuvsmode[ttl_vs_modeLR] == 9) {
        HSD_JObj *source = GetChild(((MenuArchive *)menu1p)->joints[3], 0, 3, 2, -1, -1);
        HSD_JObj *target = GetChild(((MenuArchive *)menu1p)->joints[5], 0, 0, -1, -1, -1);
        jobjCopyPos(source, target);
        HSD_JObjDispAll(target, 0, 7, 0);
    }
}
#endif

#ifdef ZOIDS_PORT64
s32 fistMenuCheckBP_vs3(void)
{
    for (s32 i = 0; i < 2; ++i) {
        s32 player = menuZoidBattleModeSingleTeam == 0 ? 0 : i;
        if (menufarmcl[player] == 3 && chkMapBP(i)) {
            menufarmcl[player] = 2;
            SeRet();
            menudispyesnopoint = menudispyesnoflag = 1;
            do {
                sPadAll();
                menudispyesnopoint = menuYesNo(menudispyesnopoint, GetMenuMsgAdr(0xe), (char *)"A");
                menu_sDispVsFistFarm();
            } while (!sPad[player].pressed_a);
            menudispyesnoflag = 0;
            sPadAll();
            return 1;
        }
    }
    return 0;
}
#endif
}
#endif
