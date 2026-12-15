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

#include "ttl_main_vs3_internal.h"
#include "game_save.h"
#include "ttl_internal.h"
#include "../../port/src/port_vanilla_config.h"
#ifdef ZOIDS_PORT64
#include "joint.h"
#include "dvd_file.h"
#define TTL_JOBJ_FLAGS(j) ((j)->flags)
#define TTL_JOBJ_ROT_Y(j) ((j)->rotation[1])
#define TTL_JOBJ_SCALE_X(j) ((j)->scale.x)
#define TTL_JOBJ_TRANS_X(j) ((j)->translation.x)
#define TTL_JOBJ_TRANS_Y(j) ((j)->translation.y)
#else
#define TTL_JOBJ_FLAGS(j) (((u32 *)(j))[5])
#define TTL_JOBJ_ROT_Y(j) (((f32 *)(j))[8])
#define TTL_JOBJ_SCALE_X(j) (((f32 *)(j))[11])
#define TTL_JOBJ_TRANS_X(j) (((f32 *)(j))[14])
#define TTL_JOBJ_TRANS_Y(j) (((f32 *)(j))[15])
#endif
#ifdef ZOIDS_PORT64
#include "../../port/src/port_ui_game.h"
#include "../../port/src/port_game.h"
#include "../../port/src/port_main_menu.h"
#include "../../port/src/port_debug.h"
#include "../zoid/zoid_vs3.h"
#endif

#include "ttl_main_internal.h"

char *GetMenuMsgAdr(s16 msg)
{
    s32 next;
    s32 offset;

    offset = TXT_Menu[msg];
    next = TXT_Menu[msg + 1];
    if (msg == -1)
        return 0;
    return (char *)TXT_Menu_dat + offset;
}
void SetMenuMsgAdr(s16 msg, char *dst)
{
    static s16 nn[1] = {-2};
    s32 offset = 0;
    s32 next = 0;

    if (msg != nn[0]) {
        if (msg == -1) {
            strcpy(dst, " ");
        } else {
            offset = TXT_Menu[msg];
            next = TXT_Menu[msg + 1];
            strcpy(dst, (char *)TXT_Menu_dat + offset);
        }
    }
}
#undef lit_2083
#define lit_2083 " "
s32 menuYesNo(s32 point, char *msg1, char *msg2)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return menuYesNo_vs3(point, msg1, msg2);
#endif
    s16 ret = 0;

    strcpy(menudispyesnostr1, msg1);
    strcpy(menudispyesnostr2, msg2);
    if (sPad1->field_59 || sPad2->field_59) {
        SeSelectB();
        return 1;
    }
    if (sPad1->field_5A || sPad2->field_5A) {
        SeSelectB();
        return 0;
    }
    return point;
}

void menuYesNoSetStr(char *str1, char *str2)
{
    strcpy(menudispyesnostr1, str1);
    strcpy(menudispyesnostr2, str2);
}

void MessageBox(char *msg)
{
    s16 unused = 0;

    strcpy(menudispyesnostr1, msg);
    strcpy(menudispyesnostr2, "WAIT MSG");
    menudispyesnoflag = 1;
}
#undef lit_2351
#define lit_2351 "WAIT MSG"
#pragma force_active on
}
