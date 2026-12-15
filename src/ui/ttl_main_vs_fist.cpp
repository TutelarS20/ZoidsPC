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

#define litJP_5845 "MenuZoidBattle Entry On\n"
#define lit_574 ""

void menu_sDispVsFistFarm(void)
{
    s32 unused0 = 0;
    s32 unused1 = 0;
    s32 unused2 = 0;
    s32 unused3 = 0;
    s32 unused4 = 0;

    HSD_StartRender(0);
    HSD_SetZSortMode(1, 1);
    if (menu_back1p != 0) {
        if (HSD_CObjSetCurrent(((MenuArchive *)menu_back1p)->cobj) != 0) {
            BL_MENU_CAMERA("vs_first");
            HSD_LObjSetCurrentAll(((MenuArchive *)menu_back1p)->lobj);
            HSD_LObjSetupInit(((MenuArchive *)menu_back1p)->cobj);
            GXSetCullMode(2);
#ifdef ZOIDS_PORT64
            if (PORT_IS_VS3)
                jobjAnim(((MenuArchive *)menu_back1p)->joints[0]);
#endif
            jobjDispAll(((MenuArchive *)menu_back1p)->joints[0]);
            HSD_CObjEndCurrent();
            GXSetCullMode(2);
        }
    }
    HSD_SetZSortMode(0, 0);
    if (menu1p != 0) {
        if (HSD_CObjSetCurrent(((MenuArchive *)menu1p)->cobj) != 0) {
            BL_MENU_CAMERA("vs_first");
            HSD_LObjSetCurrentAll(((MenuArchive *)menu1p)->lobj);
            HSD_LObjSetupInit(((MenuArchive *)menu1p)->cobj);
            GXSetCullMode(0);
#ifdef ZOIDS_PORT64
            port_menu_header(PORT_TITLE_SETUP);
#else
            menu_sDispBattleFarmTitle();
            menu_sDispBattleFarmTitleSubButton();
#endif
            menu_sDispVsEntryPersonPartnerZoidPic();
            menu_sDispVsEntryPersonZoidStatus();
            menu_sDispVsFarmEntryButton();
            menu_sDispVsFarmStageButton();
            menu_sDispVsFarmBattleButton();
            menu_sDispVsFarmMapInfo();
            jobjAnim(((MenuArchive *)menu1p)->joints[5]);
            menu_sDispVsFarmPlayer1Icon();
            menu_sDispVsFarmPlayer2Icon();
            menu_sDispYesNoMenu();
            HSD_CObjEndCurrent();
            GXSetCullMode(2);
        }
    }
    HSD_EndRender();
    debugmenudraw();
    vsyncN++;
}

s32 menufncZoidVsFistMenu(void)
{
    s32 u0 = 0;
    s32 u1 = 0;
    s32 u2 = -240;
    s32 u3 = 0;
    s32 u4 = 0;
    u8 u5 = 0;
    s32 i = 0;
    s16 bgm = 3;
    s32 dead = 0;
    s16 j = 0;

#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) dspLoadF = 0;
#endif
    menuCursor = 0;
    menuParticles = 0;
    menumode = 0;
    for (i = 0; i < 20; i++) {
        menumodeanm[i] = 0;
    }
    for (i = 0; i < 20; i++) {
        menufarmanm[i] = 2;
        menufarmanmold[i] = 2;
    }
    OSReport("MenuZoidVs\n");
    vsyncN = 0;
    flag_VsFarmPlayer1Icon = 0;
    flag_VsFarmPlayer2Icon = 2;
    bgm = 5;
    vsMapMaxClear();
    TeaMenuBGM(bgm);
    menuSetTitle(0);
    OSReport("title aaaaa");
    menuSetTitleButton(11);
    TEA_setvsync();
    menufarmmode = 0;
    menumodeanm[0] = 0;
    menufarmanm[0] = 0;
    menufarmcl[0] = 0;
    menufarmsl[0] = 0;
    menufarmst[0] = 0;
    menufarmmh[0] = 3;
    menufarmmn[0] = 3;
    menufarmcl[1] = 0;
    menufarmsl[1] = 0;
    menufarmst[1] = 0;
    menufarmmh[1] = 3;
    menufarmmn[1] = 3;
    menufarmcl[2] = 0;
    menufarmsl[2] = 0;
    menufarmst[2] = 0;
    menufarmmh[2] = 2;
    menufarmmn[2] = 2;
    menufarmcl[3] = 0;
    menufarmsl[3] = 0;
    menufarmst[3] = 0;
    menufarmmh[3] = 2;
    menufarmmn[3] = 2;
    menufarmcl[4] = 0;
    menufarmsl[4] = 0;
    menufarmst[4] = 0;
    menufarmmh[4] = 2;
    menufarmmn[4] = 2;
    menubackanm[0].state = 1;
    menubackanm[0].cur = 1;
    menubackanm[0].old = 0;
    stage00 = -1;
    nextStage();
    menu_VsFarmMapLoad(stage00);
    flag_VsFarmEntryButton[1] = 0;
    flag_VsFarmEntryButton[0] = 1;
    flag_VsFarmStageButton[1] = 0;
    flag_VsFarmStageButton[0] = 1;
    flag_VsFarmBattleButton[1] = 0;
    flag_VsFarmBattleButton[0] = 1;
    flag_VsFarmExitButton[1] = 0;
    flag_VsFarmExitButton[0] = 1;
    flag_VsFarmEntryStageBattleExit = 1;
    for (i = 1; i <= 9; i++) {
        menufarmanm[i] = 0;
    }
    memcpy(&IveSave[4], &IveSave[0], sizeof(GameSaveRecord));
    menumodeanm[0] = 1;
    menufarmanm[0] = 0;
    for (i = 1; i <= 7; i++) {
        menumodeanm[i] = 1;
        menufarmanm[i] = 0;
    }
    menucuranm[0] = 1;
    OSReport("VsFarm 01 \n");
    for (;;) {
        dead = 1;
        dead = 0;
        dead = 1;
        if (vsZoidStage()) {
            nextStage();
            menu_VsFarmMapLoad(stage00);
        }
        sPadAll();
        for (j = 0; j < 2; j++) {
#ifdef ZOIDS_PORT64
            if (PORT_IS_VS3) menuSE_FLAG_R = menuSE_FLAG_L = (menufarmcl[j] == 1);
#endif
            if (j == 0 && menufarmcl[j] != 3) {
                menufarmcl[j] = TEA_menufnc(&menufarmsl[j], &menufarmst[j], menufarmmn[j], menufarmmh[j]);
            }
            if (j == 1 && menufarmcl[j] != 3) {
#ifdef ZOIDS_PORT64
                if (PORT_IS_VS3 && menuZoidBattleModeSingleTeam == 0) menuSE_FLAG_ON = 0;
#endif
                menufarmcl[j] = TEA_menufnc2p((sptr)&menufarmsl[j], (sptr)&menufarmst[j], menufarmmn[j], menufarmmh[j]);
            }
        }
        menu_sDispVsFistFarm();
        if ((u8)menuZoidBattleModeSingleTeam == 0) {
            if (sPad2->field_5E || sPad2->pressed_a || sPad2->field_5A || sPad2->field_59)
                continue;
        }
        if (sPad1->field_5E || sPad2->field_5E) {
            if (menufarmcl[0] == 3 && sPad1->field_5E) {
                menufarmcl[0] = 2;
            } else if (menufarmcl[1] == 3 && sPad2->field_5E) {
                menufarmcl[1] = 2;
            } else {
#ifdef ZOIDS_PORT64
                s32 vs3_pad1 = sPad2->field_5E == 0;
                s32 vs3_pad2 = !vs3_pad1 || sPad1->field_5E == 0;
#endif
                menudispyesnoflag = 1;
                menudispyesnopoint = 1;
                do {
                    sPadAll();
#ifdef ZOIDS_PORT64
                    if (PORT_IS_VS3) {
                        if (!vs3_pad1) sPad1->pressed_a = 0;
                        if (!vs3_pad2) sPad2->pressed_a = 0;
                        sPad3->pressed_a = sPad4->pressed_a = 0;
                        menudispyesnopoint = menuYesNoMask(menudispyesnopoint, lit_574, GetMenuMsgAdr(100), vs3_pad1, vs3_pad2, 0, 0);
                    } else
#endif
                    menudispyesnopoint = menuYesNo(menudispyesnopoint, lit_574, GetMenuMsgAdr(100));
                    menu_sDispVsFistFarm();
                } while (!sPad1->pressed_a && !sPad2->pressed_a);
                menudispyesnoflag = 0;
                SeRet();
                if (menudispyesnopoint == 0)
                    continue;
                if (menu1p_map != (void *)0) {
                    PurgeArc2(menu1p_map);
                    menu1p_map = 0;
                }
                TeaBgm(-1);
                ttlMenuAllPurge();
                menuretno = 8;
                GameMode.field_38 = 1;
#ifdef ZOIDS_PORT64
                return 8;
#else
                resetSkipOp();
#endif
            }
        }
        if (menufarmcl[0] == 2 && sPad1->pressed_a)
            menufarmcl[0] = 3;
        if (menufarmcl[1] == 2 && sPad2->pressed_a)
            menufarmcl[1] = 3;
#ifdef ZOIDS_PORT64
        if (PORT_IS_VS3 && fistMenuCheckBP_vs3()) continue;
#endif
        if ((u8)menuZoidBattleModeSingleTeam == 0 && menufarmcl[0] == 3)
            menufarmcl[1] = 3;
        if (menufarmcl[0] == 3 && menufarmcl[1] == 3) {
            SeRet();
            IveSave[0].single_team = menuZoidBattleModeSingleTeam;
            if ((u8)menuZoidBattleModeSingleTeam == 0)
                GameMode.game_type = 3;
            if ((u8)menuZoidBattleModeSingleTeam == 1)
                GameMode.game_type = 2;
            for (i = 0; i < 10; i++) {
                GameZoid[i].type = -1;
            }
            menuZoidBattleGoPartsOptSet_GameZoid(0, 0, IveSave[0].zoid_slot, 0);
            menuZoidBattleGoPartsOptSet_GameZoid(5, 1, IveSave[1].zoid_slot, 0);
            menu_TITLE_dispVsFist(0);
            HSD_VISetBlack(1);
            menu_sDispVsFistFarm();
            if (menu1p_map != (void *)0) {
                PurgeArc2(menu1p_map);
                menu1p_map = 0;
            }
            GameMode.field_28 = stage00;
            GameMode.map = stage00;
            memcpy(&IveSave[4], &IveSave[0], sizeof(GameSaveRecord));
            memcpy(&IveSave[5], &IveSave[1], sizeof(GameSaveRecord));
            GameMode.win = 1;
            TeaBgm(-1);
            ttlMenuAllPurge();
            menuretno = 0x270f;
            return 210;
        }
        if ((menufarmcl[0] == 0 && sPad1->pressed_a) || (menufarmcl[1] == 0 && sPad2->pressed_a)) {
            SeRet();
            menuanmend = 0;
            OSReport((char *)litJP_5845);
            menu_TITLE_dispVsFist(0);
            menufncZoidVsMenuEntry();
            menuSetTitle(0);
            menuSetTitleButton(11);
            menu_sDispVsFistFarm();
            menufarmcl[0] = 0;
            menufarmsl[0] = 0;
            menufarmst[0] = 0;
            menufarmmh[0] = 3;
            menufarmmn[0] = 3;
            menufarmcl[1] = 0;
            menufarmsl[1] = 0;
            menufarmst[1] = 0;
            menufarmmh[1] = 3;
            menufarmmn[1] = 3;
            continue;
        }
        if ((menufarmcl[0] == 1 && sPad1->field_5A) || (menufarmcl[1] == 1 && sPad2->field_5A)) {
            nextStage();
            GameMode.field_28 = stage00;
            menu_VsFarmMapLoad(GameMode.map);
            continue;
        }
        if ((menufarmcl[0] == 1 && sPad1->field_59) || (menufarmcl[1] == 1 && sPad2->field_59)) {
            backStage();
            GameMode.field_28 = stage00;
            menu_VsFarmMapLoad(GameMode.map);
            continue;
        }
    }
}

void menu_TITLE_dispVsFist(s32 mode)
{
    s16 i = 0;

    menuanmend = 0;
    menutitleanm[0].mode = 1;
    for (i = 1; i < 7; i++)
        menutitleanm[i].mode = 1;
    if (mode == 1) {
        menutitleanm[0].state = 0;
        for (i = 1; i < 7; i++)
            menutitleanm[i].state = 0;
    } else {
        menutitleanm[0].state = 2;
        for (i = 1; i < 7; i++)
            menutitleanm[i].state = 2;
    }
    while (menuanmend == 0)
        menu_sDispVsFistFarm();
    menuanmend = 0;
}

}
