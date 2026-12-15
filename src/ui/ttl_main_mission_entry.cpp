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

#define lit_3942 "ZoidNum=%d\n"

void menu_sDispMissionEntryPilotZoidList(void)
{
    s32 unused0 = 0;
    HSD_JObj *src = 0;
    HSD_JObj *dst = 0;
    s32 idx = 6;
    s16 i = 0;

    if (menumode >= 5) {
        HSD_JObjDisp(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, 2, -1, -1, -1), 0, 7, 0);
        HSD_JObjDisp(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, 2, 0, -1, -1), 0, 7, 0);
        HSD_JObjDisp(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, 2, 1, -1, -1), 0, 7, 0);
        HSD_JObjDisp(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, 2, 2, -1, -1), 0, 7, 0);
        if (menumode == 5 || menumode == 6) {
            for (i = 0; i < menufarmmh[menumode]; i++) {
                menu_sDispBattleEntryPersonListDisp(IveSave[0].persons[i + menufarmst[menumode]], i);
            }
        }
        if (menumode == 7 || menumode == 8) {
            for (i = 0; i < menufarmmh[menumode]; i++) {
                menu_sDispBattleEntryZoidListDisp(IveSave[0].owned_zoids[i + menufarmst[menumode]], i);
            }
        }
        if ((s32)menucuranm[0] == 1) {
            SetAnimArc2((MenuArchive *)menu1p, 7, 0);
            menucuranm[0] = 2;
        }
        if ((s32)menucuranm[0] == 2) {
            if (jobjAnim(((MenuArchive *)menu1p)->joints[7]) != 0) {
                menucuranm[0] = 3;
            }
        } else if ((s32)menucuranm[0] == 3) {
            SetAnimArc2((MenuArchive *)menu1p, 7, 0);
            jobjAnim(((MenuArchive *)menu1p)->joints[7]);
            menucuranm[0] = 2;
        }
        src = GetChild(((MenuArchive *)menu1p)->joints[6], 0, 2, 4, menufarmsl[menumode], -1);
        dst = GetChild(((MenuArchive *)menu1p)->joints[7], 0, 1, -1, -1, -1);
        jobjCopyPos(src, dst);
        HSD_JObjDisp(dst, 0, 7, 0);
        dst = dst;
    }
}

void menu_sDispMisEntryPersonPartnerZoidPic(void)
{
    s32 a = 0;
    s32 b = 0;
    s32 c = 0;
    s32 d = 0;
    s16 e = 0;
    s32 f = 5;
    s32 g = 2;
    s16 pilot = 0;

    pilot = IveSave[0].field_1600;
    if (pilot != -1) {
        ttljobjcopyposdispall(GetChild(((MenuArchive *)menu1p)->joints[6], 0, 0, -1, -1, -1), GetChild(menu_personp[pilot] != 0 ? ((MenuArchive *)menu_personp[pilot])->joints[0] : 0, 0, 0, -1, -1, -1));
    }
    ttljobjcopyposdispall(GetChild(((MenuArchive *)menu1p)->joints[6], 0, 0, 2, -1, -1), GetChild(((MenuArchive *)menu_zoidp[IveSave[0].field_15F4])->joints[0], 0, 0, -1, -1, -1));
}

void menu_sDispMisEntryPersonPartner(void)
{
    s32 x = 0;
    s32 anim = 0;
    s32 flag = 0;
    s32 y = 0;
    s32 k = 5;
    s32 idx = 2;
    s16 i = 0;
    u8 anm[12] = {0, 1, 4, 1, 2, 3, 3, 0, 0, 0, 0, 0};

    for (i = 0; i < 3; i++) {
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
            sSetAnim1(menu1p, k, GetChild(((MenuArchive *)menu1p)->joints[k], 0, idx, -1, -1, -1), anm[menufarmanm[idx]]);
        }
    }
    anim = 0;
    flag = 0;
    for (i = 0; i < 3; i++) {
        idx = i;
        if (menumodeanm[idx] == 2) {
            if (flag == 0) {
                anim = jobjAnim(((MenuArchive *)menu1p)->joints[k]);
                flag = 1;
            }
            if (anim != 0) {
                menumodeanm[idx] = 3;
                menuanmend = 1;
            }
        }
    }
    if (menumodeanm[idx] == 3) {
        idx = idx;
    }
    for (i = 0; i < 3; i++) {
        idx = i;
        if (menufarmanm[idx] != 7) {
            jobjDispAll(GetChild(((MenuArchive *)menu1p)->joints[k], 0, idx, -1, -1, -1));
        }
    }
}

void menu_MissionSet_EntryPersonPartnerExit(void)
{
    s16 i = 0;

    if (menumode == 2) {
        for (i = 0; i < 3; i++) {
            if (i == menufarmcl[2]) {
                menufarmanm[i] = 4;
            } else {
                menufarmanm[i] = 1;
            }
        }
        if ((u8)menuZoidBattleModeSingleTeam == 0) {
            menufarmanm[1] = 7;
        }
    } else if (menumode == 3) {
        menufarmanm[0] = 5;
        menufarmanm[1] = 3;
        menufarmanm[2] = 3;
        if ((u8)menuZoidBattleModeSingleTeam == 0) {
            menufarmanm[1] = 7;
        }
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

s32 menufncZoidMission_MenuEntry(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return menufncZoidMission_MenuEntry_vs3();
#endif
    s32 u20;
    s32 u1c;
    s32 u18;
    s32 u14;
    s32 u10;
    s32 u0c;
    s8 u08;
    s32 i = 0;
    s16 zd1 = 0;
    s32 d1 = 0;
    s16 x = 0;
    s32 d2 = 0;

    u20 = 0;
    u1c = 0;
    u18 = -0xf0;
    u14 = 0;
    u10 = 0;
    u0c = 0;
    u08 = 0;

    menuCursor = 0;
    menuParticles = 0;
    menumode = 3;
    for (i = 0; i < 20; i++) {
        menumodeanm[i] = 0;
    }
    for (i = 0; i < 20; i++) {
        menufarmanm[i] = 0;
    }
    menucuranm[0] = 1;
    vsyncN = 0;
    menuSetTitle(1);
    TEA_setvsync();
    menufarmmode = 1;
    menufarmcl[2] = 0;
    menufarmsl[2] = 0;
    menufarmst[2] = 0;
    if (menuZoidBattleModeSingleTeam == 1) {
        menufarmmh[2] = 2;
        menufarmmn[2] = 2;
    } else {
        menufarmmh[2] = 1;
        menufarmmn[2] = 1;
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
        menufarmmh[i] = 6;
        menufarmmn[i] = 2;
    }
    if (GameMode.field_2C == 1 && GameMode.map == 0) {
        for (i = 0; i < 71; i++) {
                d2 = -menufarmcl[3] + -menumode;
        }
    }
    IveSave[0].owned_zoid_count = 0;
                -menumode;
    for (i = 0; i < 30; i++) {
        if (IveSave[0].owned_zoids[i] < 0)
            break;
    }
    IveSave[0].owned_zoid_count = i;
    menufarmsl[5] = 0;
    menufarmmn[5] = IveSave[0].person_count;
    if (menufarmmn[5] < menufarmmh[5])
        menufarmmh[5] = menufarmmn[5];
    menufarmst[5] = -1;
    menufarmsl[6] = 0;
    menufarmmn[6] = IveSave[0].person_count;
    if (menufarmmn[6] < menufarmmh[6])
        menufarmmh[6] = menufarmmn[6];
    menufarmmn[6] = 3;
    menufarmmh[6] = 3;
    menufarmst[6] = -1;
    menufarmsl[7] = IveSave[0].zoid_slot;
    menufarmmn[7] = IveSave[0].owned_zoid_count;
    menufarmmh[7] = 8;
    if (menufarmmn[7] < menufarmmh[7])
        menufarmmh[7] = menufarmmn[7];
    menufarmst[7] = -1;
    menufarmsl[8] = IveSave[0].partner_slot;
    menufarmmn[8] = IveSave[0].owned_zoid_count;
    menufarmmh[8] = 8;
    if (menufarmmn[8] < menufarmmh[8])
        menufarmmh[8] = menufarmmn[8];
    menufarmst[8] = -1;
    OSReport(lit_3942, IveSave[0].owned_zoid_count);
    menufarmmh[6] = 3;
    menufarmmn[5] = IveSave[0].person_count;
    menufarmmn[6] = IveSave[0].person_count;
    IveSave[4].field_15F4 = IveSave[0].field_15F4;
    IveSave[4].field_15FA = IveSave[0].field_15FA;
    zd1 = IveSave[0].field_15F4;
    x = IveSave[0].field_1600;
    menuZoidBattleModeSingleTeam = 0;
    menuZoidBattleStage = -2;
    for (i = 0; i < IveSave[0].person_count; i++) {
        if (IveSave[0].field_1600 == IveSave[0].persons[i]) {
            menufarmcl[5] = (s16)i;
            menufarmsl[5] = (s16)i;
            menufarmst[5] = -1;
            IveSave[0].field_1604 = (s16)i;
            break;
        }
    }
    for (i = 0; i < IveSave[0].person_count; i++) {
        if (IveSave[0].field_1602 == IveSave[0].persons[i]) {
            menufarmcl[6] = (s16)i;
            menufarmsl[6] = (s16)i;
            menufarmst[6] = -1;
            IveSave[0].field_1606 = (s16)i;
            break;
        }
    }
    menu_MissionSet_EntryPersonPartnerExit();
    ttl_WeaponAllMount(IveSave[0].zoid_slot);
    for (;;) {
        sPadAll();
        menu_sDispSetButton();
        if (menumode <= 2) {
            menufarmcl[menumode] = TEA_menufnc(&menufarmsl[menumode], &menufarmst[menumode], menufarmmn[menumode], menufarmmh[menumode]);
        }
        if (menumode >= 5) {
            menufarmcl[menumode] = TEA_menufnc(&menufarmsl[menumode], &menufarmst[menumode], menufarmmn[menumode], menufarmmh[menumode]);
        }
        menu_MissionSet_EntryPersonPartnerExit();
        menu_sDispMissionEntry();
        ttl_misent_detailsetparam();
        if (sPad1->field_5E) {
            SeCancel();
            if (menumode == 2) {
                d1 = -(-(-(-(-(-(-menumode))))));
                continue;
            }
            if (menumode == 3) {
                menumode = 2;
                menufarmcl[2] = menufarmsl[2] = 2;
            } else if (menumode == 5) {
                IveSave[0].field_1600 = x;
                menumode = 3;
            } else if (menumode == 7) {
                IveSave[0].field_15F4 = zd1;
                menumode = 3;
            }
            continue;
        }
        if (sPad1->pressed_a) {
            switch (menumode) {
            case 2:
                if (menufarmcl[menumode] == 2) {
                    SeRet();
                    menumode = -1;
                    menufncZoidBattle_BattleMenuReturn();
                    if (menuZoidBattleStage == -1) {
                        menuZoidBattleStage = 0;
                        GameMode.win = 1;
                    }
                    return 0x68;
                } else if (menufarmcl[2] == 0) {
                    SeRet();
                    menumode = 3;
                    if (menuZoidBattleStage == -1) {
                        menufarmcl[3] = 0;
                        menumode = 5;
                    } else {
                        menufarmcl[3] = 1;
                        IveSave[0].field_15F8 = IveSave[0].zoid_slot;
                        menumode = 7;
                    }
                }
                break;
            case 3:
                SeRet();
                if (menufarmcl[3] == 0) {
                    menumode = 5;
                    IveSave[0].field_1600 = IveSave[0].persons[menufarmcl[menumode]];
                }
                if (menufarmcl[3] == 1) {
                    menumode = 7;
                }
                break;
            case 5:
                SeRet();
                x = IveSave[0].field_1600;
                menumode = 3;
                TEA_VoiceOn((u8)IveSave[0].field_1600, 1);
                menumode = 3;
                break;
            case 7:
                SeRet();
                if (zd1 == IveSave[0].owned_zoids[menufarmcl[menumode]]) {
                    d2 = 0;
                    menumode = 2;
                    continue;
                }
                i = menumode;
                d1 = menufarmcl[3];
                (void)(menufarmcl[3] + 1);
                -(-menufarmcl[3]);
                IveSave[0].field_15F4 = IveSave[0].owned_zoids[menufarmcl[menumode]];
                menumode = 3;
                SeLiftStart();
                menu_StageUpDownFlag = 0;
                menuDetailMode = 0;
                while (menu_sDispBattleStageDown(1) == 0) {
                    menu_sDispMissionEntry();
                }
                SeLiftStop();
                ttl_WeaponAllUnMount(IveSave[0].field_15F8);
                ZoidWeaponPurge(&Zoid[0]);
                ZoidPurge(&Zoid[0]);
                IveSave[0].zoid_slot = menufarmcl[7];
                IveSave[0].field_15F4 = IveSave[0].owned_zoids[IveSave[0].zoid_slot];
                ZoidInitC(&Zoid[0], IveSave[0].field_15F4, IveSave[0].zoid_color[IveSave[0].zoid_slot]);
                ZoidSetAnim((ZoidState *)&Zoid, 0x67);
                ttl_WeaponAllMount(IveSave[0].zoid_slot);
                SeLiftStart();
                menu_StageUpDownFlag = 0;
                menuDetailMode = 0;
                while (menu_sDispBattleStageDown(0) == 0) {
                    menu_sDispMissionEntry();
                }
                SeLiftStop();
                zd1 = IveSave[0].field_15F4;
                dlgzoidno = IveSave[0].field_15F4;
                menumode = 3;
                break;
            }
        }
        if (sPad1->field_4F || sPad1->field_53) {
            if (menuZoidBattleModeSingleTeam == 1) {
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
            if (menumode == 5) {
                IveSave[0].field_1600 = IveSave[0].persons[menufarmcl[menumode]];
            }
        } else if (sPad1->field_50 || sPad1->field_54) {
            if (menumode == 2 && menufarmcl[2] >= 2) {
                menufarmcl[2] = menufarmsl[2] = 2;
            }
            if (menuZoidBattleModeSingleTeam == 1 && menumode == 3) {
                menumode = 4;
                menufarmcl[2] = menufarmsl[2] = 1;
            }
            if (menumode == 3 || menumode == 4)
                SeSelectB();
            if (menumode == 5) {
                IveSave[0].field_1600 = IveSave[0].persons[menufarmcl[menumode]];
                OSReport("person=%d pos=%d \n", IveSave[0].field_1600, menufarmcl[menumode]);
            }
        } else {
            if (sPad1->field_51 || sPad1->field_55) {
                if (menumode == 2 && menufarmcl[2] == 2) {
                    menumode = 3;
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
                    } else if (menufarmcl[menumode] == 1) {
                        menumode = 2;
                        menufarmcl[2] = menufarmsl[2] = 2;
                    }
                }
            }
        }
        i = -(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(menumode)))))))))))))))))))))))))))))))))))))))))))))))))))))))))))));
        i = -i + -(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(i)))))))))))))))))))))))))))))));
    }
}
#undef lit_8122
#define lit_8122 "person=%d pos=%d \n"

void ttl_misent_detailsetparam(void)
{
    if (menumode == 2) {
        if (menufarmcl[2] == 0)
            menumode = 3;
        menuDetailMode = 0;
        detCustm(-1);
        if (menufarmcl[2] == 2)
            detCustm(IveSave[0].zoid_slot);
    }
    if (menumode == 3) {
        if (menufarmcl[menumode] == 0)
            detPerson(IveSave[0].field_1600);
        if (menufarmcl[menumode] == 1)
            detCustm(IveSave[0].zoid_slot);
    }
    if (menumode == 5)
        detPerson(IveSave[0].field_1600);
    if (menumode == 7)
        detCustm(menufarmcl[7]);
}

}
