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

#ifdef ZOIDS_PORT64
extern "C" {
int port_window_threaded(void);
void port_ui_title_footer(void);
void port_ui_title_press_start(void);
}
#endif

void menu_sDispStart(void)
{
    s32 a0 = 0;
    s32 a1 = 0;
    s32 a2 = 0;
    s32 a3 = 0;
    HSD_JObj *j = 0;

#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) {
        HSD_StartRender(0);
        HSD_SetZSortMode(1, 1);
        if (menu_back1p != NULL && HSD_CObjSetCurrent(((MenuArchive *)menu_back1p)->cobj) != 0) {
            HSD_LObjSetCurrentAll(((MenuArchive *)menu_back1p)->lobj);
            HSD_LObjSetupInit(((MenuArchive *)menu_back1p)->cobj);
            GXSetCullMode(2);
            j = GetChild(((MenuArchive *)menu_back1p)->joints[0], 0, -1, -1, -1, -1);
            jobjDispAll(j);
            jobjAnim(j);
            HSD_CObjEndCurrent();
            GXSetCullMode(2);
        }
    }
#endif
    if (menu1p != NULL) {
#ifdef ZOIDS_PORT64
        if (!PORT_IS_VS3)
#endif
        HSD_StartRender(0);
        if (HSD_CObjSetCurrent(((MenuArchive *)menu1p)->cobj) != 0) {
            BL_MENU_CAMERA("title");
            HSD_LObjSetCurrentAll(((MenuArchive *)menu1p)->lobj);
            HSD_LObjSetupInit(((MenuArchive *)menu1p)->cobj);
            GXSetCullMode(0);
            if (menumode != 0) {
                menu_sDispStartPushStart();
                menu_sDispZoidEmpireCountry();
                menu_sDispZoidBattleNewGameLoadGame();
                menu_sDispZoidBattleSingleTeamGame();
                menu_StartScrollBigCoreBlock();
                menu_sDispStartBG_Base();
#ifdef ZOIDS_PORT64
                /* port64: the legal lines (joint 0) are drawn by the port's interface, sharp at
                   any resolution and with the port's credit */
                if (port_window_threaded() && !port_ui_panels_off())
                    port_ui_title_footer();
                else
#endif
                jobjDispAll(GetChild(((MenuArchive *)menu1p)->joints[0], 0, -1, -1, -1, -1));
                menu_sDispStartMainMenu();
                menu_sDispZoidVSGame();
                menu_sDispStartPushLogo();
                if (menumode != 0 && menumode > 1) {
                    menu_sDispStartMsgWin();
                }
            }
            menu_sDispStartWhiteInWhiteOut();
            HSD_CObjEndCurrent();
            GXSetCullMode(2);
        }
        HSD_EndRender();
#ifdef ZOIDS_PORT64
        if (PORT_IS_VS3 && (!port_ui_game_ready() || port_ui_dialogs_off())) {
            HSD_StartRender(0);
            if (HSD_CObjSetCurrent(((MenuArchive *)menu1p)->cobj) != 0) {
                HSD_LObjSetCurrentAll(((MenuArchive *)menu1p)->lobj);
                HSD_LObjSetupInit(((MenuArchive *)menu1p)->cobj);
                GXSetCullMode(0);
                if (menumode > 1 && menudispwinstr[0] != 0) {
                    sPutFontRectC(menudispwinstr,
                                 GetChild(((MenuArchive *)menu1p)->joints[7], 0, 0, -1, -1, -1),
                                 GetChild(((MenuArchive *)menu1p)->joints[7], 0, 0, 0, -1, -1),
                                 (GXColor){ 255, 255, 255, 255 }, (GXColor){ 0, 0, 0, 0 }, 0, 2);
                }
                HSD_CObjEndCurrent();
                GXSetCullMode(2);
            }
            HSD_EndRender();
        }
#endif
        debugmenudraw();
        vsyncN++;
    }
}

void menu_sDispStartBG_Base(void)
{
    jobjDispAll(GetChild(((MenuArchive *)menu1p)->joints[10], 0, -1, -1, -1, -1));
}

void menu_StartScrollBigCoreBlock(void)
{
    HSD_JObj *a;
    HSD_JObj *b;
    HSD_JObj *c;
    HSD_JObj *d;

    if (menu1p != 0) {
        a = ((MenuArchive *)menu1p)->joints[11];
        b = ((MenuArchive *)menu1p)->joints[12];
        c = ((MenuArchive *)menu1p)->joints[13];
        d = ((MenuArchive *)menu1p)->joints[14];
        jobjDispAll(GetChild(a, 0, -1, -1, -1, -1));
        jobjDispAll(GetChild(b, 0, -1, -1, -1, -1));
        jobjDispAll(GetChild(c, 0, -1, -1, -1, -1));
        jobjDispAll(GetChild(d, 0, -1, -1, -1, -1));
        jobjAnim(a);
        jobjAnim(b);
        jobjAnim(c);
        jobjAnim(d);
        sMakeMatrix(a);
    }
}

void menu_sDispStartPushStart(void)
{
    s32 a = 0;
    s32 b = 0;
    s32 k = 1;
    s32 dead = 0;
    s32 joint = 0;
    s32 c = 0;

    if (menu1p != NULL && menumode != 0 && menumode <= 1) {
        if ((u8)menutitleanm[0].state != menutitleanm[0].prev) {
            menutitleanm[0].mode = 1;
            menutitleanm[0].prev = menutitleanm[0].state;
        }
        if (menutitleanm[0].mode == 1) {
            menutitleanm[0].mode = 2;
            SetAnimArc2((MenuArchive *)menu1p, k, menutitleanm[0].state);
        }
        if (menutitleanm[0].mode == 2) {
            joint = jobjAnim(((MenuArchive *)menu1p)->joints[1]);
            if (joint != 0) {
                menutitleanm[0].mode = 3;
                menuanmend = 1;
                if (menutitleanm[0].state == 2) {
                    menutitleanm[0].prev = 2;
                    menutitleanm[0].mode = 0;
                    return;
                }
                if (menutitleanm[0].state == 0) {
                    menutitleanm[0].state = 1;
                    menutitleanm[0].mode = 2;
                } else if (menutitleanm[0].state == 1) {
                    menutitleanm[0].state = 3;
                    menutitleanm[0].mode = 2;
                } else if (menutitleanm[0].state == 3) {
                    menutitleanm[0].state = 3;
                    menutitleanm[0].mode = 1;
                }
                SetAnimArc2((MenuArchive *)menu1p, k, menutitleanm[0].state);
                jobjAnim(((MenuArchive *)menu1p)->joints[1]);
            }
            sMakeMatrix(((MenuArchive *)menu1p)->joints[1]);
        }
        if (menutitleanm[0].mode != 0) {
#ifdef ZOIDS_PORT64
            if (port_window_threaded() && !port_ui_panels_off()) {
                port_ui_title_press_start();
                if (PORT_IS_VS3 || !port_dbg_int("native_text")) return;
            }
#endif
            HSD_JObjDispAll(GetChild(((MenuArchive *)menu1p)->joints[k], 0, -1, -1, -1, -1), 0, 7, 0);
        }
    }
    dead = 0;
    dead = dead;
}

void menu_sDispStartPushLogo(void)
{
    s32 a = 0;
    s32 b = 0;
    s32 c = 0;
    s32 j = 9;
    s32 i = 9;
    s32 dead = 0;
    s32 anim = 0;

    if (menu1p != NULL) {
        if (menutitleanm[i].state != menutitleanm[i].prev) {
            menutitleanm[i].mode = 1;
            menutitleanm[i].prev = menutitleanm[i].state;
        }
        if (menutitleanm[i].mode == 1) {
            menutitleanm[i].mode = 2;
            SetAnimArc2((MenuArchive *)menu1p, j, menutitleanm[i].state);
        }
        if (menutitleanm[i].mode == 2) {
            anim = jobjAnim(((MenuArchive *)menu1p)->joints[j]);
            if (anim != 0) {
                menutitleanm[i].mode = 3;
                menuanmend = 1;
                if (menutitleanm[i].state == 1 || menutitleanm[i].state == 3) {
                    if (menutitleanm[i].state == 1) {
                        menutitleanm[i].state = 2;
                    }
                    if (menutitleanm[i].state == 3) {
                        menutitleanm[i].state = 0;
                    }
                    SetAnimArc2((MenuArchive *)menu1p, j, menutitleanm[i].state);
                    jobjAnim(((MenuArchive *)menu1p)->joints[j]);
                } else if (menutitleanm[i].state == 0 || menutitleanm[i].state == 2) {
                    if (menutitleanm[i].state == 0) {
                        menutitleanm[i].mode = 2;
                    }
                    if (menutitleanm[i].state == 3) {
                        menutitleanm[i].mode = 2;
                    }
                    SetAnimArc2((MenuArchive *)menu1p, j, menutitleanm[i].state);
                    jobjAnim(((MenuArchive *)menu1p)->joints[j]);
                }
            }
            sMakeMatrix(((MenuArchive *)menu1p)->joints[j]);
        }
        if (menutitleanm[i].mode != 0) {
            HSD_JObjDispAll(GetChild(((MenuArchive *)menu1p)->joints[j], 0, -1, -1, -1, -1), 0, 7, 0);
        }
    }
    dead = 0;
    dead = dead;
}

void menu_sDispStartMainMenu(void)
{
    s32 a = 0;
    s32 b = 0;
    s32 i = 0;
    s32 dead = 0;
    s32 joint = 0;
    s16 k = 2;

    if (menu1p != NULL && menumode == 2) {
        i = 2;
        if ((u8)menutitleanm[i].state != menutitleanm[i].prev) {
            menutitleanm[i].mode = 1;
            menutitleanm[i].prev = menutitleanm[i].state;
        }
        if (menutitleanm[i].mode == 1) {
            menutitleanm[i].mode = 2;
            SetAnimArc2((MenuArchive *)menu1p, k, menutitleanm[i].state);
        }
        if (menutitleanm[i].mode == 2) {
            joint = jobjAnim(((MenuArchive *)menu1p)->joints[k]);
            if (joint != 0) {
                menutitleanm[i].mode = 3;
                menuanmend = 1;
                if (menutitleanm[i].state == 2)
                    return;
                if (menutitleanm[i].state == 0) {
                    menutitleanm[i].state = 1;
                    menutitleanm[i].mode = 2;
                }
                SetAnimArc2((MenuArchive *)menu1p, k, menutitleanm[i].state);
                jobjAnim(((MenuArchive *)menu1p)->joints[k]);
            }
            sMakeMatrix(((MenuArchive *)menu1p)->joints[k]);
        }
        dead = 0;
        (void)dead;
#ifdef ZOIDS_PORT64
        if (port_window_threaded() && !port_ui_panels_off()) {
            port_title_menu(2);
            if (PORT_IS_VS3 || !port_dbg_int("native_text")) return;
        }
#endif
        HSD_JObjDispAll(GetChild(((MenuArchive *)menu1p)->joints[k], 0, -1, -1, -1, -1), 0, 7, 0);
    }
}

void menu_sDispZoidBattleNewGameLoadGame(void)
{
    s32 d0 = 0;
    s32 idx = 0;
    s32 dead = 0;
    s32 d1 = 0;
    s32 j = 0;
    s16 sel = 3;

    if (menu1p != NULL && menumode == 3) {
        idx = 3;
        if (menutitleanm[idx].state != menutitleanm[idx].prev) {
            menutitleanm[idx].mode = 1;
            menutitleanm[idx].prev = menutitleanm[idx].state;
        }
        if (menutitleanm[idx].mode == 1) {
            menutitleanm[idx].mode = 2;
            SetAnimArc2((MenuArchive *)menu1p, sel, menutitleanm[idx].state);
        }
        if (menutitleanm[idx].mode == 2) {
            j = jobjAnim(((MenuArchive *)menu1p)->joints[sel]);
            if (j != 0) {
                menutitleanm[idx].mode = 3;
                menuanmend = 1;
                if (menutitleanm[idx].state == 2) {
                    return;
                }
                if (menutitleanm[idx].state == 0) {
                    menutitleanm[idx].state = 1;
                    menutitleanm[idx].mode = 2;
                }
                SetAnimArc2((MenuArchive *)menu1p, sel, menutitleanm[idx].state);
                jobjAnim(((MenuArchive *)menu1p)->joints[sel]);
            }
            sMakeMatrix(((MenuArchive *)menu1p)->joints[sel]);
        }
#ifdef ZOIDS_PORT64
        if (port_window_threaded() && !port_ui_panels_off()) {
            port_title_menu(3);
            if (PORT_IS_VS3 || !port_dbg_int("native_text")) return;
        }
#endif
        HSD_JObjDispAll(GetChild(((MenuArchive *)menu1p)->joints[sel], 0, -1, -1, -1, -1), NULL, 7, 0);
    }
    dead = 0;
    dead = dead;
}

void menu_sDispZoidBattleSingleTeamGame(void)
{
    s32 d0 = 0;
    s32 d1 = 0;
    s32 idx = 0;
    s32 dead = 0;
    s32 j = 0;
    s16 sel = 4;

    if (menu1p != NULL && menumode == 4) {
        dead = 0;
        (void)dead;
        idx = sel;
        if (menutitleanm[idx].state != menutitleanm[idx].prev) {
            menutitleanm[idx].mode = 1;
            menutitleanm[idx].prev = menutitleanm[idx].state;
        }
        if (menutitleanm[idx].mode == 1) {
            menutitleanm[idx].mode = 2;
            SetAnimArc2((MenuArchive *)menu1p, sel, menutitleanm[idx].state);
        }
        if (menutitleanm[idx].mode == 2) {
            j = jobjAnim(((MenuArchive *)menu1p)->joints[sel]);
            if (j != 0) {
                menutitleanm[idx].mode = 3;
                menuanmend = 1;
                if (menutitleanm[idx].state == 2) {
                    return;
                }
                if (menutitleanm[idx].state == 0) {
                    menutitleanm[idx].state = 1;
                    menutitleanm[idx].mode = 2;
                }
                SetAnimArc2((MenuArchive *)menu1p, sel, menutitleanm[idx].state);
                jobjAnim(((MenuArchive *)menu1p)->joints[sel]);
            }
            sMakeMatrix(((MenuArchive *)menu1p)->joints[sel]);
        }
        HSD_JObjDispAll(GetChild(((MenuArchive *)menu1p)->joints[sel], 0, -1, -1, -1, -1), NULL, 7, 0);
    }
}

void menu_sDispZoidVSGame(void)
{
    s32 d0 = 0;
    s32 d1 = 0;
    s32 idx = 0;
    s32 dead = 0;
    s32 j = 0;
    s16 sel = 5;

    if (menu1p != NULL && menumode == 5) {
        dead = 0;
        (void)dead;
        idx = sel;
        if (menutitleanm[idx].state != menutitleanm[idx].prev) {
            menutitleanm[idx].mode = 1;
            menutitleanm[idx].prev = menutitleanm[idx].state;
        }
        if (menutitleanm[idx].mode == 1) {
            menutitleanm[idx].mode = 2;
            SetAnimArc2((MenuArchive *)menu1p, sel, menutitleanm[idx].state);
        }
        if (menutitleanm[idx].mode == 2) {
            j = jobjAnim(((MenuArchive *)menu1p)->joints[sel]);
            if (j != 0) {
                menutitleanm[idx].mode = 3;
                menuanmend = 1;
                if (menutitleanm[idx].state == 2) {
                    return;
                }
                if (menutitleanm[idx].state == 0) {
                    menutitleanm[idx].state = 1;
                    menutitleanm[idx].mode = 2;
                }
                SetAnimArc2((MenuArchive *)menu1p, sel, menutitleanm[idx].state);
                jobjAnim(((MenuArchive *)menu1p)->joints[sel]);
            }
            sMakeMatrix(((MenuArchive *)menu1p)->joints[sel]);
        }
#ifdef ZOIDS_PORT64
        if (port_window_threaded() && !port_ui_panels_off()) {
            port_title_menu(5);
            if (PORT_IS_VS3 || !port_dbg_int("native_text")) return;
        }
#endif
        HSD_JObjDispAll(GetChild(((MenuArchive *)menu1p)->joints[sel], 0, -1, -1, -1, -1), NULL, 7, 0);
    }
}

void menu_sDispZoidEmpireCountry(void)
{
    s32 a = 0;
    s32 i = 0;
    s32 dead = 0;
    s32 joint = 0;
    s32 b = 0;
    s16 k = 6;

    if (menu1p != NULL && menumode == 6) {
        i = k;
        if ((u8)menutitleanm[i].state != menutitleanm[i].prev) {
            menutitleanm[i].mode = 1;
            menutitleanm[i].prev = menutitleanm[i].state;
        }
        if (menutitleanm[i].mode == 1) {
            menutitleanm[i].mode = 2;
            SetAnimArc2((MenuArchive *)menu1p, k, menutitleanm[i].state);
        }
        if (menutitleanm[i].mode == 2) {
            joint = jobjAnim(((MenuArchive *)menu1p)->joints[k]);
            if (joint != 0) {
                menutitleanm[i].mode = 3;
                menuanmend = 1;
                if (menutitleanm[i].state == 2)
                    return;
                if (menutitleanm[i].state == 0) {
                    menutitleanm[i].state = 1;
                    menutitleanm[i].mode = 2;
                }
                SetAnimArc2((MenuArchive *)menu1p, k, menutitleanm[i].state);
                jobjAnim(((MenuArchive *)menu1p)->joints[k]);
            }
            sMakeMatrix(((MenuArchive *)menu1p)->joints[k]);
        }
#ifdef ZOIDS_PORT64
        if (port_window_threaded() && !port_ui_panels_off()) {
            port_title_menu(6);
            if (PORT_IS_VS3 || !port_dbg_int("native_text")) return;
        }
#endif
        HSD_JObjDispAll(GetChild(((MenuArchive *)menu1p)->joints[k], 0, -1, -1, -1, -1), 0, 7, 0);
    }
    dead = 0;
    dead = dead;
}
void menu_sDispStartMsgWin(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) {
        menu_sDispStartMsgWin_vs3();
        return;
    }
#endif
    s32 a = 0;
    s32 b = 0;
    s32 c = 0;
    char text[200];
    HSD_JObj *child = 0;
    s32 dead = 0;

#ifdef ZOIDS_PORT64
    if (port_ui_game_ready() && !port_ui_panels_off()) {
        port_ui_title_message(menudispwinstr);
        if (!port_dbg_int("native_text")) return;
    }
#endif
    if (menu1p != NULL) {
        child = GetChild(((MenuArchive *)menu1p)->joints[7], 0, -1, -1, -1, -1);
        SetAnimArc2((MenuArchive *)menu1p, 7, 1);
        jobjAnim(((MenuArchive *)menu1p)->joints[7]);
        HSD_JObjDispAll(child, 0, 7, 0);
        if (menudispwinstr != NULL && menudispwinstr[0] != 0) {
            sprintf(text, "%s ", menudispwinstr);
            sPutFontRectC(text, GetChild(((MenuArchive *)menu1p)->joints[7], 0, 0, -1, -1, -1),
                         GetChild(((MenuArchive *)menu1p)->joints[7], 0, 0, 0, -1, -1),
                         (GXColor){ 255, 255, 255, 255 }, (GXColor){ 0, 0, 0, 0 }, 0, 2);
            dead = 1;
        }
    }
}

void menu_sDispStartWhiteInWhiteOut(void)
{
    s32 a = 0;
    s32 b = 0;
    s32 c = 0;
    s32 dead = 0;
    s32 jobj = 0;

    if (menu1p == NULL) {
        return;
    }
    if (menutitleanm[1].state != menutitleanm[1].prev) {
        menutitleanm[1].mode = 1;
        menutitleanm[1].prev = menutitleanm[1].state;
    }
    if (menutitleanm[1].mode == 3) {
        return;
    }
    if (menutitleanm[1].mode == 1) {
        menutitleanm[1].mode = 2;
        SetAnimArc2((MenuArchive *)menu1p, 8, menutitleanm[1].state);
    }
    if (menutitleanm[1].mode == 2) {
        jobj = jobjAnim(((MenuArchive *)menu1p)->joints[8]);
        if (jobj != 0) {
            if (menutitleanm[1].state == 0) {
                menutitleanm[1].state = 2;
                menutitleanm[1].mode = 2;
            } else if (menutitleanm[1].state == 1) {
                menutitleanm[1].state = 3;
                menutitleanm[1].mode = 2;
            }
            SetAnimArc2((MenuArchive *)menu1p, 8, menutitleanm[1].state);
            jobjAnim(((MenuArchive *)menu1p)->joints[8]);
            menuanmend = 1;
            return;
        }
        sMakeMatrix(((MenuArchive *)menu1p)->joints[8]);
    }
    HSD_JObjDispAll(GetChild(((MenuArchive *)menu1p)->joints[8], 0, -1, -1, -1, -1), 0, 7, 0);
    dead = dead;
}

void menu_BlackInWhite(void)
{
    menutitleanm[1].mode = 1;
    menutitleanm[1].state = 0;
    menutitleanm[1].prev = 1;
    do {
        menu_sDispStart();
    } while (menutitleanm[1].state != 2);
}

void menu_BlackInWhiteSet(void)
{
    menutitleanm[1].mode = 1;
    menutitleanm[1].state = 0;
    menutitleanm[1].prev = 1;
}

void menu_WhiteOutBlack(void)
{
    menutitleanm[1].mode = 1;
    menutitleanm[1].state = 1;
    menutitleanm[1].prev = 0;
    do {
        menu_sDispStart();
    } while (menutitleanm[1].state != 3);
}

}
