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
#include "../../port/src/net_zoids_campaign.h"
#define IveSave (zoids_campaign_native_records())
#endif

#define lit_574 ""
#define lit_3586 "%04d"
#define lit_3646 " %s"

void menu_sDispHumanEntryPersonStatus(void)
{
    s32 s0;
    s32 s1;
    s32 s2;
    s32 s3;
    s32 mode = 0;
    s32 idx = 4;
    char text[0x14];

#ifdef ZOIDS_PORT64
    if (port_be_ui)
        return;
#endif

    s0 = 0;
    s1 = 0;
    s2 = 2;
    s3 = 0;
    mode = 0;
    if (((MenuArchive *)menu1p)->joints[idx] != NULL) {
        jobjDispAll(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, mode, 0, -1, -1));
        if ((u8)menuZoidBattleModeSingleTeam == 1) {
            mode = 1;
            jobjDispAll(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, mode, 0, -1, -1));
        }
        mode = 0;
        putAscJobj(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, mode, 0, 0, -1), 0, Tea_persondat[IveSave[0].field_1600].name);
        jobjDispAll(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, mode, 6, -1, -1));
        sprintf(text, lit_3586, *(s16 *)&Tea_persondat[IveSave[0].field_1600].name[0x22]);
        putAscJobj(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, mode, 6, 0, -1), 2, text);
        jobjDispAll(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, mode, 7, -1, -1));
        sprintf(text, lit_3586, *(s16 *)&Tea_persondat[IveSave[0].field_1600].name[0x20]);
        putAscJobj(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, mode, 7, 0, -1), 2, text);
        jobjDispAll(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, mode, 8, -1, -1));
        sprintf(text, lit_3586, *(s16 *)&Tea_persondat[IveSave[0].field_1600].name[0x24]);
        putAscJobj(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, mode, 8, 0, -1), 2, text);
        if ((u8)menuZoidBattleModeSingleTeam == 1) {
            mode = 1;
            putAscJobj(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, mode, 0, 0, -1), 0, Tea_persondat[IveSave[0].field_1602].name);
            jobjDispAll(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, mode, 6, -1, -1));
            sprintf(text, lit_3586, *(s16 *)&Tea_persondat[IveSave[0].field_1602].name[0x22]);
            putAscJobj(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, mode, 6, 0, -1), 2, text);
            jobjDispAll(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, mode, 7, -1, -1));
            sprintf(text, lit_3586, *(s16 *)&Tea_persondat[IveSave[0].field_1602].name[0x20]);
            putAscJobj(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, mode, 7, 0, -1), 2, text);
            jobjDispAll(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, mode, 8, -1, -1));
            sprintf(text, lit_3586, *(s16 *)&Tea_persondat[IveSave[0].field_1602].name[0x24]);
            putAscJobj(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, mode, 8, 0, -1), 2, text);
        }
    }
}

void menu_sDispBattleHumanEntryPersonPartnerZoidPic(void)
{
    s16 idx = 0;
    HSD_JObj *j1 = 0;
    s32 u18 = 0;
    s32 u14 = 0;
    s16 u10 = 0;
    HSD_JObj *j2 = 0;
    s16 kind = 0;
    s32 u0c = 5;
    s32 u08 = 2;

    idx = IveSave[0].field_1600;
    if (idx != -1) {
        kind = 0;
        jobjDispAll(GetChild(((MenuArchive *)menu1p)->joints[4], 0, kind, 9, -1, -1));
        j1 = GetChild(((MenuArchive *)menu1p)->joints[4], 0, 0, 1, -1, -1);
        j2 = GetChild((menu_personp[idx] != 0) ? *(HSD_JObj **)((u8 *)menu_personp[idx] + MODELARCHIVE_MODELS_OFS) : 0, 0, 0, -1, -1, -1);
        jobjCopyPos(j1, j2);
        jobjDispAll(j2);
    }
    if ((u8)menuZoidBattleModeSingleTeam == 1) {
        idx = IveSave[0].field_1602;
        if (idx != -1) {
            kind = 1;
            jobjDispAll(GetChild(((MenuArchive *)menu1p)->joints[4], 0, kind, 9, -1, -1));
            j1 = GetChild(((MenuArchive *)menu1p)->joints[4], 0, 1, 1, -1, -1);
            j2 = GetChild((menu_personp[idx] != 0) ? *(HSD_JObj **)((u8 *)menu_personp[idx] + MODELARCHIVE_MODELS_OFS) : 0, 0, 0, -1, -1, -1);
            jobjCopyPos(j1, j2);
            jobjDispAll(j2);
        }
    }
}

void menu_sDispBattleHumanEntryPersonPartner(void)
{
    s32 dead1 = 0;
    s32 dead2 = 0;
    s16 i = 0;
    s32 anm = 0;
    s32 flag = 0;
    s32 joint = 3;
    s32 idx = 2;
    u8 tbl[12] = {0, 1, 4, 1, 2, 3, 3, 0, 0, 0, 0, 0};

    for (i = 0; i < 7; i++) {
        idx = i;
        if (menufarmanm[idx] == 7) {
            menumodeanm[idx] = 0;
            menufarmanmold[idx] = menufarmanm[idx];
        }
        if (menufarmanm[idx] != menufarmanmold[idx]) {
            menumodeanm[idx] = 1;
            menufarmanmold[idx] = menufarmanm[idx];
        }
        if (menumodeanm[idx] == 3 && menufarmanm[idx] == 0) {
            menufarmanm[idx] = 1;
        }
        if (menumodeanm[idx] == 3 && menufarmanm[idx] == 1) {
            menumodeanm[idx] = 1;
        }
        if (menumodeanm[idx] == 3 && menufarmanm[idx] == 3) {
            menumodeanm[idx] = 3;
        }
        if (menumodeanm[idx] == 3 && menufarmanm[idx] == 4) {
            menumodeanm[idx] = 4;
        }
        if (menumodeanm[idx] == 3 && menufarmanm[idx] == 5) {
            menumodeanm[idx] = 5;
        }
        if (menumodeanm[idx] == 1) {
            menumodeanm[idx] = 2;
            sSetAnim1(menu1p, joint, GetChild(((MenuArchive *)menu1p)->joints[joint], 0, idx, -1, -1, -1), menufarmanm[idx]);
        }
    }
    anm = 0;
    flag = 0;
    for (i = 0; i < 7; i++) {
        idx = i;
        if (menumodeanm[idx] == 2) {
            if (flag == 0) {
                anm = jobjAnim(((MenuArchive *)menu1p)->joints[joint]);
                flag = 1;
            }
            if (anm != 0) {
                menumodeanm[idx] = 3;
                menuanmend = 1;
            }
        }
    }
    if (menumodeanm[idx] == 3) {
        i = i;
    } else {
    }
    for (i = 0; i < 3; i++) {
        idx = i;
        if (menufarmanm[idx] != 7) {
#ifdef ZOIDS_PORT64
            if (port_be_ui)
                continue;
#endif
            jobjDispAll(GetChild(((MenuArchive *)menu1p)->joints[joint], 0, idx, -1, -1, -1));
        }
    }
}

void menu_sDispBattleHumanEntryPersonZoidStatus(void)
{
    s32 unused0 = 0;
    s32 unused1 = 0;
    s32 unused2 = 2;
    s32 unused3 = 0;
    s32 side = 0;
    s32 kind = 4;

#ifdef ZOIDS_PORT64
    if (port_be_ui)
        return;
#endif

    jobjDispAll(GetChild(((MenuArchive *)menu1p)->joints[kind], 0, 0, 0, -1, -1));
    side = 1;
    jobjDispAll(GetChild(((MenuArchive *)menu1p)->joints[kind], 0, side, 0, -1, -1));
    side = 0;
    putAscJobj(GetChild(((MenuArchive *)menu1p)->joints[kind], 0, side, 0, 0, -1), 1, Tea_persondat[IveSave[0].field_1600].name);
    if ((u8)menuZoidBattleModeSingleTeam == 1) {
        side = 1;
        putAscJobj(GetChild(((MenuArchive *)menu1p)->joints[kind], 0, side, 0, 0, -1), 1, Tea_persondat[IveSave[0].field_1602].name);
    } else {
        side = 1;
        putAscJobj(GetChild(((MenuArchive *)menu1p)->joints[kind], 0, side, 0, 0, -1), 1, "NO ENTRY");
    }
}
#undef lit_6842
#define lit_6842 "NO ENTRY"

void menu_sDispBattleHumanEntryPilotZoidList(void)
{
    HSD_JObj *child1 = 0;
    s32 dead = 0;
    HSD_JObj *child2 = 0;
    s32 k = 4;
    s16 i = 0;

    if (menumode >= 5) {
#ifdef ZOIDS_PORT64
        if (!port_be_ui) {
#endif
        HSD_JObjDisp(GetChild(((MenuArchive *)menu1p)->joints[k], 0, 2, -1, -1, -1), 0, 7, 0);
        HSD_JObjDisp(GetChild(((MenuArchive *)menu1p)->joints[k], 0, 2, 0, -1, -1), 0, 7, 0);
        HSD_JObjDisp(GetChild(((MenuArchive *)menu1p)->joints[k], 0, 2, 1, -1, -1), 0, 7, 0);
        HSD_JObjDisp(GetChild(((MenuArchive *)menu1p)->joints[k], 0, 2, 2, -1, -1), 0, 7, 0);
#ifdef ZOIDS_PORT64
        }
#endif
        if (menumode == 5 || menumode == 6) {
            i = 0;
            while (i < menufarmmh[menumode]) {
                menu_sDispBattleHumanEntryPersonListDisp(IveSave[0].persons[i + menufarmst[menumode]], i);
                i++;
            }
        }
        if ((s32)menucuranm[0] == 1) {
            SetAnimArc2((MenuArchive *)menu1p, 5, 0);
            menucuranm[0] = 2;
        }
        if ((s32)menucuranm[0] == 2) {
            if (jobjAnim(((MenuArchive *)menu1p)->joints[5]) != 0)
                menucuranm[0] = 3;
        } else if ((s32)menucuranm[0] == 3) {
            SetAnimArc2((MenuArchive *)menu1p, 5, 0);
            jobjAnim(((MenuArchive *)menu1p)->joints[5]);
            menucuranm[0] = 2;
        }
        child1 = GetChild(((MenuArchive *)menu1p)->joints[4], 0, 2, 4, menufarmsl[menumode], -1);
        child2 = GetChild(((MenuArchive *)menu1p)->joints[5], 0, 1, -1, -1, -1);
        jobjCopyPos(child1, child2);
#ifdef ZOIDS_PORT64
        if (!port_be_ui)
#endif
        HSD_JObjDisp(child2, 0, 7, 0);
        child2 = child2;
    }
}

void menu_sDispBattleHumanEntryPersonListDisp(s16 idx, s16 y)
{
    s16 a = 0;
    s16 b = 0;
    s16 c = 0;
    s32 d = 0;
    char text[0x3C];
    HSD_JObj *src = 0;
    HSD_JObj *dst = 0;
    s32 dead1 = 0;
    s32 dead2 = 0;

    dead1 = 0;
    dead2 = 0;
    if (menumode == 5 || menumode == 6) {
        if (idx == -1) {
            return;
        }
        src = GetChild(((MenuArchive *)menu1p)->joints[4], 0, 2, 4, y, -1);
        dst = GetChild(((MenuArchive *)menu1p)->joints[4], 0, 2, 3, -1, -1);
        jobjCopyPos(src, dst);
#ifdef ZOIDS_PORT64
        if (!port_be_ui || PORT_IS_VS3)
#endif
        HSD_JObjDispAll(dst, 0, 7, 0);
        src = GetChild(((MenuArchive *)menu1p)->joints[4], 0, 2, 4, y, -1);
        dst = GetChild(menu_personp[idx] ? ((MenuArchive *)menu_personp[idx])->joints[0] : 0, 0, 1, -1, -1, -1);
        jobjCopyPos(src, dst);
#ifdef ZOIDS_PORT64
        if (port_be_ui && !PORT_IS_VS3) {
            char owner[48];
            sprintf(owner, "battle_entry.row_face/%d", y);
            port_ui_publish_subtree(dst, owner, 1, PIC_UNDERLAY);
        } else
#endif
        jobjDispAll(dst);
        sprintf(text, lit_3646, Tea_persondat[idx].name);
#ifdef ZOIDS_PORT64
        if (!port_be_ui)
#endif
        putAscJobj(src, 0, text);
    }
}

void menu_sDispBattleHumanEntryPersonPartnerZoidSelectFrame(void)
{
    s32 a = 0;
    s32 b = 0;
    HSD_JObj *dst = 0;
    HSD_JObj *src = 0;
    s16 x = 0;
    s16 c = 1;
    s16 arr[3] = {1, 0x401, 0x203};
    s16 e = 0;

    if (menumode == 2) {
        if (menufarmcl[menumode] == 2) {
            return;
        }
    }
    if (menumode != 2) {
        return;
    }
    x = menufarmcl[2];
    if ((s32)menucuranm[0] == 1) {
        SetAnimArc2((MenuArchive *)menu1p, 5, 0);
        menucuranm[0] = 2;
    }
    if ((s32)menucuranm[0] == 2) {
        if (jobjAnim(((MenuArchive *)menu1p)->joints[5]) != 0) {
            menucuranm[0] = 3;
        }
    } else if ((s32)menucuranm[0] == 3) {
        SetAnimArc2((MenuArchive *)menu1p, 5, 0);
        jobjAnim(((MenuArchive *)menu1p)->joints[5]);
        menucuranm[0] = 2;
    }
    src = GetChild(((MenuArchive *)menu1p)->joints[4], 0, x, c, -1, -1);
    dst = GetChild(((MenuArchive *)menu1p)->joints[5], 0, 0, -1, -1, -1);
    jobjCopyPos(src, dst);
#ifdef ZOIDS_PORT64
    if (port_be_ui)
        return;
#endif
    HSD_JObjDisp(dst, 0, 7, 0);
}

void menu_BattleSet_HumanEntryPersonPartnerExit(void)
{
    s16 i = 0;

    if (menumode == 2) {
        i = 0;
        for (i = 0; i < 3; i++) {
            menufarmanm[i] = 1;
        }
        if (menufarmcl[2] == 2) {
            menufarmanm[2] = 2;
        }
    } else if (menumode == 3) {
        menufarmanm[0] = 5;
        menufarmanm[1] = 3;
        menufarmanm[2] = 7;
    } else if (menumode == 4) {
        menufarmanm[1] = 5;
        menufarmanm[0] = 3;
        menufarmanm[2] = 7;
    } else if (menumode == 0) {
        menufarmanm[1] = 7;
        menufarmanm[0] = 7;
        menufarmanm[2] = 7;
    } else {
        menufarmanm[2] = 7;
    }
}

s32 menufncZoidBattle_HumanBattleMenuEntry(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return menufncZoidBattle_HumanBattleMenuEntry_vs3();
#endif
    s32 u0 = 0;
    s32 u1 = 0;
    s32 u2 = -240;
    s32 u3 = 0;
    s32 u4 = 0;
    s32 u5 = 0;
    u8 u6 = 0;
    s32 i = 0;
    s32 d8 = 8;
    s32 d0 = 0;
    s32 d1 = 0;
    s16 x = 0;
    s16 y = 0;

    menucuranm[0] = 1;
    menuCursor = 0;
    menuParticles = 0;
    menumode = 2;
    menuZoidBattleModeSingleTeam = 1;
    menuzoidry = -0.7f;
    IveSave[0].single_team = 1;
    for (i = 0; i < 20; i++) {
        menumodeanm[i] = 0;
    }
    for (i = 0; i < 20; i++) {
        menufarmanm[i] = 0;
    }
    vsyncN = 0;
    TeaMenuBGM(6);
    menuSetTitle(0x65);
    TEA_setvsync();
    menufarmmode = 1;
    menufarmcl[2] = 0;
    menufarmsl[2] = 0;
    menufarmst[2] = 0;
    if ((u8)menuZoidBattleModeSingleTeam == 1) {
        menufarmmh[2] = 2;
        menufarmmn[2] = 2;
    } else if (menuZoidBattleStage != -1) {
        menufarmmh[2] = 1;
        menufarmmn[2] = 1;
    } else {
        menufarmmh[2] = 2;
        menufarmmn[2] = 2;
    }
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
    for (i = 5; i <= 8; i++) {
        menufarmcl[i] = 0;
        menufarmsl[i] = 0;
        menufarmst[i] = 0;
        menufarmmh[i] = 8;
        menufarmmn[i] = 2;
    }
    menudispyesnoflag = 0;
    menufarmsl[5] = 0;
    menufarmmn[5] = IveSave[0].person_count;
    if (menufarmmn[5] < menufarmmh[5])
        menufarmmh[5] = menufarmmn[5];
    menufarmst[5] = -1;
    menufarmsl[6] = 0;
    menufarmmn[6] = IveSave[0].person_count;
    if (menufarmmn[6] < menufarmmh[6])
        menufarmmh[6] = menufarmmn[6];
    menufarmst[6] = -1;
    menufarmmh[5] = 8;
    menufarmmh[6] = 8;
    menufarmmn[5] = IveSave[0].person_count;
    menufarmmn[6] = IveSave[0].person_count;
    if (IveSave[0].person_count < 8) {
        menufarmmh[5] = menufarmmh[6] = IveSave[0].person_count;
    }
    IveSave[4].field_15F4 = IveSave[0].field_15F4;
    IveSave[4].field_15FA = IveSave[0].field_15FA;
    x = IveSave[0].field_1600;
    y = IveSave[0].field_1602;
    ttl_HaveSortHuman(0);
    for (i = 0; i < IveSave[0].person_count; i++) {
        if (IveSave[0].field_1600 == IveSave[0].persons[i]) {
            menufarmcl[5] = i;
            menufarmsl[5] = i;
            menufarmst[5] = -1;
            IveSave[0].field_1604 = i;
            break;
        }
    }
    for (i = 0; i < IveSave[0].person_count; i++) {
        if (IveSave[0].field_1602 == IveSave[0].persons[i]) {
            menufarmcl[6] = i;
            menufarmsl[6] = i;
            menufarmst[6] = -1;
            IveSave[0].field_1606 = i;
            break;
        }
    }
    IveSave[0].field_15F4 = IveSave[0].owned_zoids[0];
    IveSave[0].zoid_slot = 0;
    IveSave[0].field_1600 = 0;
    IveSave[0].field_1602 = 1;
    IveSave[0].partner_slot = 1;
    IveSave[0].field_15FA = IveSave[0].owned_zoids[1];
    if (IveSave[0].zoid_slot == 1) {
        IveSave[0].partner_slot = 0;
        IveSave[0].field_15FA = IveSave[0].owned_zoids[0];
    }
    menu_sDispSetButton();
    menu_BattleSet_HumanEntryPersonPartnerExit();
    detSaveNoSet(0);
    for (;;) {
        d8 = 1;
        d0 = 1;
        d1 = 1;
        sPadAll();
        menu_sDispSetButton();
        if (menumode <= 2) {
            menufarmcl[menumode] = TEA_menufnc(&menufarmsl[menumode], &menufarmst[menumode], menufarmmn[menumode], menufarmmh[menumode]);
        }
        if (menumode >= 5) {
            menufarmcl[menumode] = TEA_menufnc(&menufarmsl[menumode], &menufarmst[menumode], menufarmmn[menumode], menufarmmh[menumode]);
        }
        if (menumode == 2 && menufarmcl[2] >= 2) {
            menufarmcl[2] = menufarmsl[2] = 2;
        }
        menu_BattleSet_HumanEntryPersonPartnerExit();
        ttl_batenthuman_detailsetparam();
        menu_sDispBattleHumanEntry();
        if (sPad1->field_5E) {
            SeCancel();
            if (menumode == 2) {
                if (menufarmcl[2] == 1) {
                    SeRet();
                    y = IveSave[0].field_1602;
                    menuZoidBattleModeSingleTeam = 0;
                    IveSave[0].field_1602 = 0x39;
                }
                menufarmcl[menumode] = 2;
                continue;
            } else if (menumode <= 4) {
                menumode = 2;
            } else if (menumode == 5) {
                IveSave[0].field_1600 = x;
                menumode = 3;
                menumode = 2;
            } else if (menumode == 6) {
                IveSave[0].field_1602 = y;
                if ((u8)menuZoidBattleModeSingleTeam == 0)
                    IveSave[0].field_1602 = 0x39;
                menumode = 4;
                menumode = 2;
            }
        }
        if (sPad1->pressed_a) {
            switch (menumode) {
            case 2:
                if (menufarmcl[menumode] == 2) {
                    SeRet();
                    menudispyesnoflag = 1;
                    menudispyesnopoint = 1;
                    do {
                        sPadAll();
                        menudispyesnopoint = menuYesNo(menudispyesnopoint, GetMenuMsgAdr(0x49), lit_574);
                        menu_sDispBattleHumanEntry();
                    } while (!sPad1->pressed_a);
                    SeRet();
                    menudispyesnoflag = 0;
                    if (menudispyesnopoint == 0)
                        continue;
                    menumode = -1;
                    menufncZoidBattle_BattleMenuReturn();
                    IveSave[0].single_team = menuZoidBattleModeSingleTeam;
                    menuZoidBattleStage = 0;
                    GameMode.win = 1;
                    ttlMenuLoadParts(4);
                    ttlMenuLoadZoid();
                    menuZoidBattleSetStage_PersonSelect(1);
                    return 0xdd;
                } else if (menufarmcl[2] == 1) {
                    SeRet();
                    menumode = 4;
                    menufarmcl[4] = 0;
                    menumode = 6;
                } else if (menufarmcl[2] == 0) {
                    SeRet();
                    menumode = 3;
                    menufarmcl[3] = 0;
                    menumode = 5;
                }
                break;
            case 5:
                SeRet();
                if (IveSave[0].persons[menufarmcl[5]] != IveSave[0].field_1602) {
                    IveSave[0].field_1600 = IveSave[0].persons[menufarmcl[5]];
                    x = IveSave[0].field_1600;
                    TEA_VoiceOn((u8)IveSave[0].field_1600, 1);
                }
                menumode = 2;
                break;
            case 6:
                SeRet();
                if (IveSave[0].persons[menufarmcl[6]] != IveSave[0].field_1600) {
                    IveSave[0].field_1602 = IveSave[0].persons[menufarmcl[6]];
                    y = IveSave[0].field_1602;
                    TEA_VoiceOn((u8)IveSave[0].field_1602, 1);
                } else {
                    menumode = 2;
                    continue;
                }
                menuZoidBattleModeSingleTeam = 1;
                menumode = 2;
                break;
            }
        }
        if (sPad1->field_4F || sPad1->field_53) {
            if ((u8)menuZoidBattleModeSingleTeam == 1) {
                if (menumode == 4) {
                    menumode = 3;
                    menufarmcl[2] = menufarmsl[2] = 0;
                }
            } else if (menumode == 2) {
                if (menufarmcl[2] == 1) {
                    menufarmcl[2] = menufarmsl[2] = 0;
                }
            }
            if (menumode == 3 || menumode == 4)
                SeSelectB();
            if (menumode == 7)
                IveSave[0].field_15F4 = IveSave[0].owned_zoids[menufarmcl[menumode]];
            if (menumode == 8)
                IveSave[0].field_15FA = IveSave[0].owned_zoids[menufarmcl[menumode]];
            continue;
        }
        if (sPad1->field_50 || sPad1->field_54) {
            if (menumode == 2 && menufarmcl[2] >= 2) {
                menufarmcl[2] = menufarmsl[2] = 2;
            }
            if ((u8)menuZoidBattleModeSingleTeam == 1 && menumode == 3) {
                menumode = 4;
                menufarmcl[2] = menufarmsl[2] = 1;
            }
            if (menumode == 3 || menumode == 4)
                SeSelectB();
            if (menumode == 7)
                IveSave[0].field_15F4 = IveSave[0].owned_zoids[menufarmcl[menumode]];
            if (menumode == 8)
                IveSave[0].field_15FA = IveSave[0].owned_zoids[menufarmcl[menumode]];
            continue;
        }
        if (sPad1->field_51 || sPad1->field_55) {
            if (menumode == 2 && menufarmcl[2] == 2) {
                menufarmcl[2] = menufarmsl[2] = 0;
            }
            if (menumode == 3 || menumode == 4) {
                SeSelectB();
                if (menufarmcl[menumode] != 0) {
                    menufarmcl[menumode] = menufarmsl[menumode] = 0;
                }
            }
        }
        if (sPad1->field_52 || sPad1->field_56) {
            if (menumode == 2 && menufarmcl[2] != 2) {
                menufarmcl[2] = menufarmsl[2] = 2;
            }
            if (menumode == 3 || menumode == 4) {
                SeSelectB();
                if (menufarmcl[menumode] == 0) {
                    menufarmcl[menumode] = menufarmsl[menumode] = 1;
                }
            }
        }
    }
}

void ttl_batenthuman_detailsetparam(void)
{
    if (menumode == 2) {
        if (menufarmcl[2] == 0) {
            menuDetailMode = 6;
            detPerson(IveSave[0].field_1600);
        }
        if (menufarmcl[2] == 1) {
            if (IveSave[0].field_1602 != 0x39) {
                menuDetailMode = 6;
                detPerson(IveSave[0].field_1602);
            } else {
                menuDetailMode = 0;
            }
            if ((u8)menuZoidBattleModeSingleTeam == 0)
                menuDetailMode = 0;
        }
        if (menufarmcl[2] == 2)
            menuDetailMode = 0;
    }
    if (menumode == 3) {
        menuDetailMode = 6;
        detPerson(IveSave[0].field_1600);
    }
    if (menumode == 4) {
        menuDetailMode = 6;
        detPerson(IveSave[0].field_1602);
    }
    if (menumode == 5) {
        menuDetailMode = 6;
        detPerson(IveSave[0].persons[menufarmcl[5]]);
    }
    if (menumode == 6) {
        menuDetailMode = 6;
        detPerson(IveSave[0].persons[menufarmcl[6]]);
    }
}
}
