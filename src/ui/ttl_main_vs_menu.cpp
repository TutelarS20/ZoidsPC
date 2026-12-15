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

void menu_sDispVsFarm(void)
{
#ifdef ZOIDS_PORT64
    port_vs_ui = !PORT_IS_VS3 && port_ui_game_ready() &&
                 !port_ui_panels_off() && !port_dbg_int("native_text");
#endif
    s32 a = 0;
    s32 b = 0;
    s32 c = 0;
    s32 d = 0;
    s32 e = 0;

#ifdef ZOIDS_PORT64
    if (!PORT_IS_VS3) port_gfx_set_menu_ui("vs_setup");
#endif
    HSD_StartRender(0);
    HSD_SetZSortMode(1, 1);
    if (menu_back1p != 0 && HSD_CObjSetCurrent(((MenuArchive *)menu_back1p)->cobj) != 0) {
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
    HSD_SetZSortMode(0, 0);
    if (menu1p != 0 && HSD_CObjSetCurrent(((MenuArchive *)menu1p)->cobj) != 0) {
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
    HSD_EndRender();
#ifdef ZOIDS_PORT64
    if (!PORT_IS_VS3) {
        PortVsMenu snapshot = {};
        snapshot.screen = PORT_VS_MENU_SETUP;
        for (s32 i = 0; i < PORT_VS_MENU_GUIDES; ++i) snapshot.guides[i] = -1;
        snapshot.header = menutitleguide[0];
        for (s32 i = 0; i < PORT_VS_MENU_GUIDES; ++i) snapshot.guides[i] = menutitleguide[i + 1];
        for (s32 side = 0; side < 2; ++side) {
            PortVsMenuSide *out = &snapshot.side[side];
            GameSaveRecord *save = &IveSave[side];
            out->pilot_id = save->field_1600; out->zoid_id = save->field_15F4;
            out->variant = side == 1 && (u8)menuZoidBattleModeSingleTeam == 0;
            if (out->pilot_id >= 0) {
                const char *src = Tea_persondat[out->pilot_id].name;
                s32 n = 0; while (n < (s32)sizeof(out->pilot_name)-1 && src[n]) { out->pilot_name[n] = src[n]; ++n; }
            }
            if (out->zoid_id >= 0) {
                const char *src = Tea_zoiddat[out->zoid_id].name;
                s32 n = 0; while (n < (s32)sizeof(out->zoid_name)-1 && src[n]) { out->zoid_name[n] = src[n]; ++n; }
            }
            out->cursor = menufarmcl[side]; out->ready = menufarmcl[side] == 3;
            for (int i = 0; i < 3; ++i) out->stat[i] = port_vs_stat[side][i];
            out->total_bp = port_vs_bp[side];
        }
        snapshot.button_visible[0] = flag_VsFarmEntryButton[0] != 0;
        snapshot.button_highlight[0] = flag_VsFarmEntryButton[1];
        snapshot.button_visible[1] = flag_VsFarmStageButton[0] != 0;
        snapshot.button_highlight[1] = flag_VsFarmStageButton[1];
        snapshot.button_visible[2] = flag_VsFarmBattleButton[0] != 0;
        snapshot.button_highlight[2] = flag_VsFarmBattleButton[1];
        snapshot.stage_id = mgP ? mgP->map : stage00;
        if (mgP) {
            const char *name = (const char *)mgP + 0x28;
            const char *desc = (const char *)mgP + 0x272;
            s32 n = 0; while (n < (s32)sizeof(snapshot.stage_name)-1 && name[n]) { snapshot.stage_name[n] = name[n]; ++n; }
            n = 0; while (n < (s32)sizeof(snapshot.stage_description)-1 && desc[n]) { snapshot.stage_description[n] = desc[n]; ++n; }
        }
        snapshot.exit_visible = flag_VsFarmExitButton[0] != 0;
        snapshot.exit_highlight = flag_VsFarmExitButton[1];
        port_ui_vs_menu(&snapshot);
    }
    port_vs_ui = 0;
    port_gfx_set_menu_ui((const char *)0);
#endif
    debugmenudraw();
    vsyncN++;
}

void menu_VsFarmMapLoad(s16 map)
{
    char path[80];

    if (menu1p_map != NULL) {
        PurgeArc2(menu1p_map);
        menu1p_map = 0;
    }
    sprintf(path, "menu/picture/m%02d.dat", mgP->map);
    menu1p_map = LoadArc2(path);
    map = map;
}
#undef lit_9663
#define lit_9663 "menu/picture/m%02d.dat"

void menu_sDispVsFarmMapInfo(void)
{
    s32 idx = 10;
    HSD_JObj *j2 = 0;
    HSD_JObj *j1 = 0;
    s32 a = 0;
    s16 b = 0;
    s16 c = 0;
    s16 d = 0;
    s32 e = 0;

    jobjDisp(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, 0, -1, -1, -1));
    j1 = GetChild(((MenuArchive *)menu1p)->joints[idx], 0, 0, 0, -1, -1);
    j2 = GetChild(((MenuArchive *)menu1p)->joints[idx], 0, 0, 0, 0, -1);
    if (mgP != 0) {
        sPutFontRect((char *)mgP + 0x28, j1, j2, gxWhite, gxBack, 0, 2);
    }
    j1 = GetChild(((MenuArchive *)menu1p)->joints[idx], 0, 0, 2, -1, -1);
    j2 = GetChild(((MenuArchive *)menu1p)->joints[idx], 0, 0, 2, 0, -1);
    if (mgP != 0) {
        sPutFontRect((char *)mgP + 0x272, j1, j2, gxWhite, gxBack, 0, 2);
    }
    jobjDisp(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, 0, 0, -1, -1));
    jobjDisp(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, 0, 2, -1, -1));
    if (menu1p_map != NULL) {
        j1 = GetChild(((MenuArchive *)menu1p)->joints[idx], 0, 0, 1, -1, -1);
        j2 = GetChild(((MenuArchive *)menu1p_map)->joints[0], 0, -1, -1, -1, -1);
        jobjCopyPos(j1, j2);
        jobjDispAll(j2);
    }
}

void menu_sDispVsFarmEntryButton(void)
{
    s16 a = 0;
    s16 b = 0;
    s16 c = 0;
    s32 d = 0;
    s32 idx = 3;
    s32 p = 0;
    s32 dead = 0;
    s32 z = 0;

    if (flag_VsFarmEntryButton[0] != 0) {
        if (flag_VsFarmEntryButton[0] == 1) {
            flag_VsFarmEntryButton[0] = 2;
            SetAnimArc2((MenuArchive *)menu1p, idx, flag_VsFarmEntryButton[1]);
        }
        if (flag_VsFarmEntryButton[0] == 2) {
            p = jobjAnim(((MenuArchive *)menu1p)->joints[idx]);
            sMakeMatrix(((MenuArchive *)menu1p)->joints[idx]);
            if (p != 0) {
                flag_VsFarmEntryButton[0] = 3;
                switch (flag_VsFarmEntryButton[1]) {
                case 0:
                    flag_VsFarmEntryButton[1] = 1;
                    flag_VsFarmEntryButton[0] = 2;
                    break;
                case 5:
                    flag_VsFarmEntryButton[0] = 0;
                    break;
                default:
                    flag_VsFarmEntryButton[0] = 2;
                    break;
                }
                SetAnimArc2((MenuArchive *)menu1p, idx, flag_VsFarmEntryButton[1]);
                jobjAnim(((MenuArchive *)menu1p)->joints[idx]);
            }
        }
        HSD_JObjDispAll(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, z, -1, -1, -1), 0, 7, 0);
    }
    dead = 0;
}

void menu_sDispVsFarmStageButton(void)
{
    s16 a = 0;
    s16 b = 0;
    s16 c = 0;
    s32 d = 0;
    s32 idx = 3;
    s32 jobj = 0;
    s32 dead = 0;
    s32 e = 1;

    if (flag_VsFarmEntryButton[0] == 0) {
        return;
    }
    if (flag_VsFarmEntryButton[0] == 1) {
        flag_VsFarmEntryButton[0] = 2;
        SetAnimArc2((MenuArchive *)menu1p, idx, flag_VsFarmEntryButton[1]);
    }
    if (flag_VsFarmEntryButton[0] == 2) {
        jobj = jobjAnim(((MenuArchive *)menu1p)->joints[idx]);
        sMakeMatrix(((MenuArchive *)menu1p)->joints[idx]);
        if (jobj != 0) {
            flag_VsFarmEntryButton[0] = 3;
            switch (flag_VsFarmEntryButton[1]) {
            case 0:
                flag_VsFarmEntryButton[1] = 1;
                flag_VsFarmEntryButton[0] = 2;
                break;
            case 5:
                flag_VsFarmEntryButton[0] = 0;
                break;
            default:
                flag_VsFarmEntryButton[0] = 2;
                break;
            }
            SetAnimArc2((MenuArchive *)menu1p, idx, flag_VsFarmEntryButton[1]);
            jobjAnim(((MenuArchive *)menu1p)->joints[idx]);
        }
    }
    HSD_JObjDispAll(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, e, -1, -1, -1), 0, 7, 0);
    dead = 0;
}

void menu_sDispVsFarmBattleButton(void)
{
    s16 a = 0;
    s16 b = 0;
    s16 c = 0;
    register s32 idx = 3;
    register s32 ok = 0;
    register s32 dead = 0;
    s32 two = 2;
    s32 d = 0;

    if (flag_VsFarmEntryButton[0] != 0) {
        if (flag_VsFarmEntryButton[0] == 1) {
            flag_VsFarmEntryButton[0] = 2;
            SetAnimArc2((MenuArchive *)menu1p, idx, flag_VsFarmEntryButton[1]);
        }
        if (flag_VsFarmEntryButton[0] == 2) {
            ok = jobjAnim(((MenuArchive *)menu1p)->joints[idx]);
            sMakeMatrix(((MenuArchive *)menu1p)->joints[idx]);
            if (ok != 0) {
                flag_VsFarmEntryButton[0] = 3;
                switch (flag_VsFarmEntryButton[1]) {
                case 0:
                    flag_VsFarmEntryButton[1] = 1;
                    flag_VsFarmEntryButton[0] = 2;
                    break;
                case 5:
                    flag_VsFarmEntryButton[0] = 0;
                    break;
                default:
                    flag_VsFarmEntryButton[0] = 2;
                    break;
                }
                SetAnimArc2((MenuArchive *)menu1p, idx, flag_VsFarmEntryButton[1]);
                jobjAnim(((MenuArchive *)menu1p)->joints[idx]);
            }
        }
        HSD_JObjDispAll(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, two, -1, -1, -1), 0, 7, 0);
    }
}

void menu_sDispVsFarmExitButton(void)
{
    s16 a = 0;
    s16 b = 0;
    s16 c = 0;
    s32 d = 0;
    s32 idx = 3;
    s32 jobj = 0;
    s32 dead = 0;
    s32 e = 3;

    if (flag_VsFarmEntryButton[0] == 0) {
        return;
    }
    if (flag_VsFarmEntryButton[0] == 1) {
        flag_VsFarmEntryButton[0] = 2;
        SetAnimArc2((MenuArchive *)menu1p, idx, flag_VsFarmEntryButton[1]);
    }
    if (flag_VsFarmEntryButton[0] == 2) {
        jobj = jobjAnim(((MenuArchive *)menu1p)->joints[idx]);
        sMakeMatrix(((MenuArchive *)menu1p)->joints[idx]);
        if (jobj != 0) {
            flag_VsFarmEntryButton[0] = 3;
            switch (flag_VsFarmEntryButton[1]) {
            case 0:
                flag_VsFarmEntryButton[1] = 1;
                flag_VsFarmEntryButton[0] = 2;
                break;
            case 5:
                flag_VsFarmEntryButton[0] = 0;
                break;
            default:
                flag_VsFarmEntryButton[0] = 2;
                break;
            }
            SetAnimArc2((MenuArchive *)menu1p, idx, flag_VsFarmEntryButton[1]);
            jobjAnim(((MenuArchive *)menu1p)->joints[idx]);
        }
    }
    HSD_JObjDispAll(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, e, -1, -1, -1), 0, 7, 0);
    dead = 0;
}

void menu_sDispVsFarmPlayer1Icon(void)
{
    s16 a = 0;
    s16 b = 0;
    s16 c = 0;
    s32 d = 0;
    HSD_JObj *target = 0;
    HSD_JObj *source = 0;
    s32 x = 0;
    s32 y = 0;

    x = 0;
    y = 0;
    flag_VsFarmPlayer1Icon = menufarmcl[0];
    if (flag_VsFarmPlayer1Icon == -1)
        return;
    if (flag_VsFarmPlayer1Icon <= 2) {
        source = GetChild(((MenuArchive *)menu1p)->joints[3], 0, flag_VsFarmPlayer1Icon, 1, -1, -1);
        target = GetChild(((MenuArchive *)menu1p)->joints[5], 0, 1, -1, -1, -1);
    } else {
        source = GetChild(((MenuArchive *)menu1p)->joints[6], 0, 0, -1, -1, -1);
        target = GetChild(((MenuArchive *)menu1p)->joints[5], 0, 2, -1, -1, -1);
    }
    jobjCopyPos(source, target);
    jobjDispAll(target);
}

void menu_sDispVsFarmPlayer2Icon(void)
{
    s16 a = 0;
    s16 b = 0;
    s16 c = 0;
    s32 d = 0;
    register HSD_JObj *dst = 0;
    HSD_JObj *src = 0;
    s32 e = 0;
    s32 f = 0;

    e = 0;
    f = 0;
    flag_VsFarmPlayer2Icon = menufarmcl[1];
    if (flag_VsFarmPlayer2Icon != -1 && (u8)menuZoidBattleModeSingleTeam == 1) {
        if (flag_VsFarmPlayer2Icon <= 2) {
            src = GetChild(((MenuArchive *)menu1p)->joints[3], 0, flag_VsFarmPlayer2Icon, 2, -1, -1);
            dst = GetChild(((MenuArchive *)menu1p)->joints[5], 0, 0, -1, -1, -1);
        } else {
            src = GetChild(((MenuArchive *)menu1p)->joints[6], 0, 1, -1, -1, -1);
            dst = GetChild(((MenuArchive *)menu1p)->joints[5], 0, 2, -1, -1, -1);
        }
        jobjCopyPos(src, dst);
        jobjDispAll(dst);
    }
}

s32 vsZoidBig1(s32 player)
{
    s32 zoid;
    s32 key;

    zoid = IveSave[player].field_15F4;
    key = Tea_zoiddat[zoid].sort_key;
    return key == 999;
}

s32 vsZoidBig(void)
{
    if (vsZoidBig1(0) != 0)
        return 1;
    if (vsZoidBig1(1) != 0)
        return 1;
    return 0;
}
s32 vsZoidStage(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return vsZoidStage_vs3();
#endif
    if (mgP == 0)
        return 1;
    if (mgP->field_321B && !IveSaveFlag.system_flags[3])
        return 1;
    if (mgP->field_3219 == 0)
        return 0;
    return vsZoidBig();
}

s32 nextStage(void)
{
    void *info;

    do {
        stage00++;
        info = rdMapInfo(3, stage00);
        if (info == 0) {
            if (vsMapMax > stage00)
                vsMapMax = stage00 - 1;
            stage00 = 0;
            info = rdMapInfo(3, stage00);
        }
        if (info != 0 && vsZoidStage() != 0)
            info = 0;
    } while (info == 0);
    return 1;
}

s32 backStage(void)
{
    void *info;

    do {
        stage00--;
        if (stage00 < 0)
            stage00 = vsMapMax;
        info = rdMapInfo(3, stage00);
        if (info == 0 && vsMapMax > stage00)
            vsMapMax = stage00 - 1;
        if (info != 0 && vsZoidStage() != 0)
            info = 0;
    } while (info == 0);
    return 1;
}

void vsMapMaxClear(void)
{
    vsMapMax = 20;
}

s32 menufncZoidVsMenu(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return menufncZoidVsMenu_vs3();
#endif
    s32 u0 = 0;
    s32 u1 = 0;
    s32 u2 = -240;
    s32 u3 = 0;
    s32 u4 = 0;
    u8 u5 = 0;
    s16 bgm = 3;
    s32 i = 0;
    s32 dead = 0;
    s16 j = 0;

    configBak();
    menuCursor = 0;
    menuParticles = 0;
    vsMapMax = 99;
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
    TeaMenuBGM(4);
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
        bgm = 0;
        if (vsZoidStage()) {
            nextStage();
            menu_VsFarmMapLoad(stage00);
        }
        sPadAll();
        for (j = 0; j < 2; j++) {
            if (j == 0 && menufarmcl[j] != 3) {
                menufarmcl[j] = TEA_menufnc(&menufarmsl[j], &menufarmst[j], menufarmmn[j], menufarmmh[j]);
            }
            if (j == 1 && menufarmcl[j] != 3) {
                menufarmcl[j] = TEA_menufnc2p((sptr)&menufarmsl[j], (sptr)&menufarmst[j], menufarmmn[j], menufarmmh[j]);
            }
        }
        menu_sDispVsFarm();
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
                menudispyesnoflag = 1;
                menudispyesnopoint = 1;
                do {
                    sPadAll();
                    menudispyesnopoint = menuYesNo(menudispyesnopoint, lit_574, GetMenuMsgAdr(100));
                    menu_sDispVsFarm();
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
            menu_TITLE_dispVs(0);
            HSD_VISetBlack(1);
            menu_sDispVsFarm();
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
            configBakRet();
            menuretno = 0x270f;
            return 210;
        }
        if ((menufarmcl[0] == 0 && sPad1->pressed_a) || (menufarmcl[1] == 0 && sPad2->pressed_a)) {
            SeRet();
            menuanmend = 0;
            OSReport((char *)litJP_5845);
            menu_TITLE_dispVs(0);
            menufncZoidVsMenuEntry();
            menuSetTitle(0);
            menuSetTitleButton(11);
            menu_sDispVsFarm();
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
#undef lit_9956
#define lit_9956 "MenuZoidVs\n"
#undef lit_9957
#define lit_9957 "title aaaaa"
#undef lit_9958
#define lit_9958 "VsFarm 01 \n"

void menu_TITLE_dispVs(s32 state)
{
    s16 i = 0;

    menuanmend = 0;
    menutitleanm[0].mode = 1;
    for (i = 1; i < 7; i++)
        menutitleanm[i].mode = 1;
    if (state == 1) {
        menutitleanm[0].state = 0;
        for (i = 1; i < 7; i++)
            menutitleanm[i].state = 0;
    } else {
        menutitleanm[0].state = 2;
        for (i = 1; i < 7; i++)
            menutitleanm[i].state = 2;
    }
    while (menuanmend == 0) {
        menu_sDispVsFarm();
    }
    menuanmend = 0;
}

}
