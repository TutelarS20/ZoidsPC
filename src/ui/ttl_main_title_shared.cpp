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

#define lit_2030 "\n"

void menu_sDispStartYesNo(void)
{
    s32 a = 0;
    s32 b = 0;
    s32 c = 0;
    s32 d = 0;
    s32 e = 0;

    HSD_StartRender(0);
    HSD_SetZSortMode(0, 0);
    if (HSD_CObjSetCurrent(menu_yesnop->cobj) != 0) {
        BL_MENU_CAMERA("message");
        HSD_LObjSetCurrentAll(menu_yesnop->lobj);
        HSD_LObjSetupInit(menu_yesnop->cobj);
        GXSetCullMode(0);
        menu_sDispYesNoMenu();
        HSD_CObjEndCurrent();
        GXSetCullMode(2);
    }
    HSD_EndRender();
    debugmenudraw();
    vsyncN++;
}

namespace { extern const char lit_5594[7]; }

void menuSetTitle(s16 title)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3 && title == 10) { menuSetTitle_vs3(title); return; }
#endif
    s16 i = 0;
    register s32 dead;
    dead = 0;

    menutitleanm[0].mode = 1;
    menutitleanm[0].state = 0;
    menutitleanm[0].prev = 2;
    menutitleanm[0].reserved = 0;
    for (i = 1; i < 7; i++) {
        menutitleanm[i].mode = 3;
        menutitleanm[i].state = 2;
        menutitleanm[i].prev = 2;
        menutitleanm[i].reserved = 1;
    }
    menutitleguide[0] = title;
    if (title == 0) {
        menutitleguide[1] = 0;
        menutitleguide[2] = 1;
        menutitleguide[3] = -1;
        menutitleguide[4] = 2;
        menutitleguide[5] = 5;
        menutitleguide[6] = 6;
    }
    if (title == 1) {
        menutitleguide[1] = -1;
        menutitleguide[2] = -1;
        menutitleguide[3] = -1;
        menutitleguide[4] = 0;
        menutitleguide[5] = 1;
        menutitleguide[6] = 2;
    }
    if (title == 2) {
        menutitleguide[1] = 0;
        menutitleguide[2] = 1;
        menutitleguide[3] = 2;
        menutitleguide[4] = 3;
        menutitleguide[5] = 5;
        menutitleguide[6] = 9;
    }
    if (title == 3) {
        menutitleguide[1] = 0;
        menutitleguide[2] = 1;
        menutitleguide[3] = -1;
        menutitleguide[4] = 2;
        menutitleguide[5] = 5;
        menutitleguide[6] = -1;
    }
    if (title == 101) {
        menutitleguide[1] = -1;
        menutitleguide[2] = -1;
        menutitleguide[3] = -1;
        menutitleguide[4] = 0;
        menutitleguide[5] = 1;
        menutitleguide[6] = 2;
    }
    if (title == 101) {
        title = 0;
        menutitleguide[0] = title;
    }
    for (i = 1; i < 7; i++) {
        if (menutitleguide[i] == -1) {
            menutitleanm[i].mode = 0;
            menutitleanm[i].state = 2;
            menutitleanm[i].prev = 2;
        } else {
            menutitleanm[i].mode = 1;
            menutitleanm[i].state = 0;
            menutitleanm[i].prev = 2;
        }
        OSReport(lit_5594, menutitleanm[i].mode, menutitleanm[i].state);
    }
    OSReport(lit_2030);
}
namespace { extern const char lit_5594[7]; }

void menuSetTitleButton(s16 button)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3 && (button == 102 || button == 103)) { menuSetTitleButton_vs3(button); return; }
#endif
    s16 i = 0;
    s16 j = 0;

    for (i = 1; i < 7; i++) {
        menutitleanm[i].mode = 3;
        menutitleanm[i].state = 2;
        menutitleanm[i].prev = 2;
        menutitleanm[i].reserved = 1;
        j = j;
    }
    if (button == 0) {
        menutitleguide[1] = 0;
        menutitleguide[2] = 1;
        menutitleguide[3] = -1;
        menutitleguide[4] = 2;
        menutitleguide[5] = 5;
        menutitleguide[4] = -1;
        menutitleguide[5] = -1;
        menutitleguide[6] = -1;
    }
    if (button == 1) {
        menutitleguide[1] = 2;
        menutitleguide[2] = 5;
        menutitleguide[3] = -1;
        menutitleguide[4] = 0;
        menutitleguide[5] = 1;
        menutitleguide[6] = -1;
    }
    if (button == 2) {
        menutitleguide[1] = 0;
        menutitleguide[2] = 1;
        menutitleguide[3] = 2;
        menutitleguide[4] = 3;
        menutitleguide[5] = 4;
        menutitleguide[6] = 5;
    }
    if (button == 3) {
        menutitleguide[1] = 0;
        menutitleguide[2] = 1;
        menutitleguide[3] = -1;
        menutitleguide[4] = 4;
        menutitleguide[5] = 5;
        menutitleguide[6] = -1;
    }
    if (button == 10) {
        menutitleguide[1] = -1;
        menutitleguide[2] = -1;
        menutitleguide[3] = -1;
        menutitleguide[4] = 1;
        menutitleguide[5] = -1;
        menutitleguide[6] = -1;
    }
    if (button == 11) {
        menutitleguide[1] = -1;
        menutitleguide[2] = -1;
        menutitleguide[3] = -1;
        menutitleguide[4] = 0;
        menutitleguide[5] = 1;
        menutitleguide[6] = -1;
    }
    if (button == 12) {
        menutitleguide[1] = -1;
        menutitleguide[2] = -1;
        menutitleguide[3] = -1;
        menutitleguide[4] = 0;
        menutitleguide[5] = -1;
        menutitleguide[6] = -1;
    }
    if (button == 13) {
        menutitleguide[1] = -1;
        menutitleguide[2] = -1;
        menutitleguide[3] = -1;
        menutitleguide[4] = -1;
        menutitleguide[5] = -1;
        menutitleguide[6] = -1;
    }
    if (button == 101) {
        menutitleguide[1] = -1;
        menutitleguide[2] = -1;
        menutitleguide[3] = -1;
        menutitleguide[4] = 0;
        menutitleguide[5] = 1;
        menutitleguide[6] = 2;
    }
    for (i = 1; i < 7; i++) {
        if (menutitleguide[i] == -1) {
            menutitleanm[i].mode = 0;
            menutitleanm[i].state = 2;
            menutitleanm[i].prev = 2;
        } else {
            menutitleanm[i].mode = 1;
            menutitleanm[i].state = 0;
            menutitleanm[i].prev = 2;
        }
        OSReport(lit_5594, menutitleanm[i].mode, menutitleanm[i].state);
    }
    OSReport(lit_2030);
}

void menuHiddenTitle(void)
{
    s16 i = 0;
    s16 dead = 0;

    i = 1;
    menutitleanm[0].state = 2;
    for (; i < 7; i++) {
        if (menutitleguide[i] != -1)
            menutitleanm[i].state = 2;
        dead = 1;
    }
}

#pragma force_active on
namespace { __declspec(section ".sdata2") extern const char lit_5594[7] = "%d:%d "; }
#pragma force_active off
}
