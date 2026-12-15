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

extern int sprintf(char *buffer, const char *format, ...);
extern s32 menudispyesnoflag;
extern s32 menudispyesnopoint;
extern PadState * sPad1;
extern void sPadAll(void);
extern void SeRet(void);
extern PadState * sPad2;
extern void menu_sDispBattleShop(void);
extern s32 menuYesNo(s32 point, char *msg1, char *msg2);
char *GetMenuMsgAdr(s16 msg);
extern char menuyesnoshopmsg[80];

#ifdef ZOIDS_PORT64
void menufncShopyesno_vs3(s32 buy)
{
    char text[204];

    menudispyesnoflag = 1;
    do {
        sPadAll();
        sPad2->field_47 = 0;
        sPad2->field_62 = 0;
        if (buy != 0)
            sprintf(text, "%s\n%s", menuyesnoshopmsg, GetMenuMsgAdr(0x4B));
        else
            sprintf(text, "%s\n%s", menuyesnoshopmsg, GetMenuMsgAdr(0x4C));
        menudispyesnopoint = menuYesNo(menudispyesnopoint, text, "");
        menu_sDispBattleShop();
    } while (sPad1->pressed_a == 0);
    SeRet();
    menudispyesnoflag = 0;
}
#endif

#ifdef ZOIDS_PORT64
s32 menufncZoidBattle_BattleMenuShop_vs3(void)
{
    return menufncZoidBattle_BattleMenuShop_impl(true);
}
#endif
}
#endif
