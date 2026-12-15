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
#define lit_888 "MenuZoidBattle\n"

s32 menufncZoidBattle_BattleMenu(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return menufncZoidBattle_BattleMenu_vs3();
#endif
    s32 u0 = 0;
    s32 u1 = 0;
    s32 u2 = -240;
    s16 u3 = 0;
    s16 u4 = 0;
    s32 u5 = 0;
    s32 u6 = 0;
    f32 pos[3];
    s32 dead;
    s32 dead2;
    s32 i = 0;
    s32 a = 0;
    s32 ret = 0;
    s32 b = 0;
    GXColor color;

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
    OSReport(lit_888);
    vsyncN = 0;
    TeaMenuBGM(3);
    pos[0] = menu_zoideyecam[0];
    pos[1] = menu_zoideyecam[1] + lookCamY;
    pos[2] = menu_zoideyecam[2];
    menuSetTitle(0);
    TEA_setvsync();
    menufarmmode = 0;
    i = 5;
    menumodeanm[0] = 0;
    menufarmanm[0] = 0;
    menufarmcl[0] = 0;
    menufarmsl[0] = 0;
    menufarmst[0] = 0;
    menufarmmh[0] = 5;
    menufarmmn[0] = 5;
    menufarmcl[1] = 0;
    menufarmsl[1] = 0;
    menufarmst[1] = 0;
    menufarmmh[1] = 2;
    menufarmmn[1] = 2;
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
    menufarmcl[i] = 0;
    menufarmsl[i] = 0;
    menufarmst[i] = 0;
    menufarmmh[i] = 3;
    menufarmmn[i] = 3;
    menubackanm[0].state = 1;
    menubackanm[0].cur = 1;
    menubackanm[0].old = 0;
    menuDetailMode = 1;
    detCustm(IveSave[0].zoid_slot);
    detSaveNoSet(0);
    menu_sDispSaveLoadMenuSet(-1);
    ttl_WeaponAllMount(IveSave[0].zoid_slot);
    eyeCamPos();
    SetMenuMsgAdr(50, menudispwinstr);
    OSReport("Menu CamPos x=%f y=%f z=%f \n", menubackcampos[0], menubackcampos[1], menubackcampos[2]);
    menuSortPartsHave();
    for (i = 1; i <= 9; i++) {
        menufarmanm[i] = 0;
    }
    memcpy(&IveSave[4], &IveSave[0], sizeof(GameSaveRecord));
    for (i = 0; i <= 7; i++) {
        menumodeanm[i] = 1;
        menufarmanm[i] = 0;
    }
    flag_AllHavePartsListanm[1] = 0;
    menu_sDispSetButton();
    menuSetTitle(0);
    menu_TITLE_disp(1);
    while (1) {
        sPadAll();
        if (menumodeanm[0] == 0) {
            sPad1->pressed_a = 0;
            sPad1->field_5E = 0;
            sPad1->field_63 = 0;
            sPad1->field_60 = 0;
            sPad1->field_62 = 0;
            sPad1->field_5B = 0;
            sPad1->field_5C = 0;
            sPad1->field_57 = 0;
            sPad1->field_58 = 0;
            sPad1->field_59 = 0;
            sPad1->field_5A = 0;
        }
        menu_sDispSetButton();
        menufarmcl[menumode] = TEA_menufnc(&menufarmsl[menumode], &menufarmst[menumode], menufarmmn[menumode], menufarmmh[menumode]);
        ttl_batfarm_msgsetparam();
        menu_sDispBattleFarm();
        if (sPad1->field_5C) {
            flag_AllHavePartsList++;
            continue;
        }
        if (sPad1->field_61) {
            if (menumodeanm[0] == 0)
                menumodeanm[0] = 1;
            else
                menumodeanm[0] = 0;
            continue;
        }
        if (sPad1->field_62) {
            menufarmanm[0] = 2;
            detCustm(IveSave[0].zoid_slot);
            continue;
        }
        if (sPad1->field_5E) {
            if (menumode > 0) {
                menumode--;
            } else {
                SeCancel();
                continue;
            }
            SeCancel();
            continue;
        }
        if (sPad1->pressed_a || sPad1->pressed_a) {
            switch (menumode) {
            case 0:
                if (menufarmcl[0] == 4) {
                    SeRet();
                    menudispyesnopoint = 1;
                    menudispyesnoflag = 1;
                    do {
                        sPadAll();
                        menudispyesnopoint = menuYesNo(menudispyesnopoint, GetMenuMsgAdr(72), lit_574);
                        menu_sDispBattleFarm();
                    } while (!sPad1->pressed_a);
                    SeRet();
                    menudispyesnoflag = 0;
                    if (menudispyesnopoint == 0)
                        continue;
                    sCamNN2 = 2;
                    if ((u8)menuZoidBattleModeSingleTeam == 1)
                        sCamNN2 = 2;
                    if ((u8)menuZoidBattleModeSingleTeam == 0) {
                        IveSave[0].field_1602 = IveSave[0].field_15FA = -1;
                    }
                    menuZoidBattleGo();
                    menu_TITLE_disp(0);
                    TeaBgm(-1);
                    HSD_VISetBlack(1);
                    for (i = 0; i < 1; i++) {
                        sPadAll();
                        VIWaitForRetrace();
                        HSD_VICopyXFB(0);
                        HSD_VISetXFBDrawDone();
                    }
                    ttl_WeaponAllUnMount(IveSave[0].zoid_slot);
                    ttlMenuAllPurge();
                    menuretno = 9999;
                    dspLoadF = 1;
                    return 210;
                } else if (menufarmcl[0] == 0) {
                    SeRet();
                    menu_TITLE_disp(0);
                    menuSetTitle(menufarmcl[0] + 2);
                    menufncZoidBattle_BattleMenuSet();
                    menuSetTitle(0);
                    menu_TITLE_disp(1);
                    detCustm(IveSave[0].zoid_slot);
                } else if (menufarmcl[0] == 1) {
                    SeRet();
                    menu_TITLE_disp(0);
                    menuSetTitle(menufarmcl[0] + 2);
                    menufncZoidBattle_BattleMenuShop();
                    menuSetTitle(0);
                    menu_TITLE_disp(1);
                    detCustm(IveSave[0].zoid_slot);
                } else if (menufarmcl[0] == 2) {
                    SeRet();
                    menu_TITLE_disp(0);
                    menuSetTitle(menufarmcl[0] + 2);
                    menuSetTitleButton(10);
                    menufncZoidBattle_MapInfo();
                    menuSetTitle(0);
                    menu_TITLE_disp(1);
                } else {
                    SeRet();
                    menu_TITLE_disp(0);
                    menuSetTitle(menufarmcl[0] + 2);
                    menu_TITLE_disp(1);
                    menufarmanm[5] = 5;
                    menumodeanm[5] = 1;
                    menu_sDispSaveLoadMenuSet(-3);
                    while (menudispslwindow[0].anim != 2)
                        menu_sDispBattleFarm();
                    menumode = 5;
                    menu_sDispSaveLoadMenuSet(menufarmcl[menumode]);
                    menuSetTitleButton(11);
                    menu_sDispBattleFarm();
                    while (1) {
                        menuDetailMode = 0;
                        sPadAll();
                        menufarmcl[menumode] = TEA_menufnc(&menufarmsl[menumode], &menufarmst[menumode], menufarmmn[menumode], menufarmmh[menumode]);
                        ttl_batfarm_msgsetparam();
                        menu_sDispBattleFarm();
                        if (sPad1->field_5E) {
                            SeCancel();
                            break;
                        }
                        if (sPad1->pressed_a) {
                            SeRet();
                            if (menufarmcl[menumode] == 0) {
                                menu_SlotOn[0] = TEA_mcChkSlotNoMsg(0);
                                if (menu_SlotOn[0] == 0) {
                                    TEA_mcMsg(0, 0x47c);
                                    continue;
                                }
                                memcpy(&IveSaveFlagBak, &IveSaveFlag, sizeof(GameSaveRecord));
                                if (ttlMemCardChkStartNew() == 0) {
                                    memcpy(&IveSaveFlag, &IveSaveFlagBak, sizeof(GameSaveRecord));
                                    continue;
                                }
                                IveSave[0].field_1C87 = 1;
                                ret = ttlMenuBatSaveLoad(1);
                                memcpy(&IveSaveFlag, &IveSaveFlagBak, sizeof(GameSaveRecord));
                                menuSetTitle(menufarmcl[0] + 2);
                                menu_sDispSetButton();
                                menu_sDispSaveLoadMenuSet(-1);
                                menu_sDispBattleFarm();
                                menu_sDispSaveLoadMenuSet(menufarmcl[menumode]);
                                menu_sDispBattleFarm();
                            } else if (menufarmcl[menumode] == 1) {
                                memcpy(&IveSaveFlagBak, &IveSaveFlag, sizeof(GameSaveRecord));
                                menu_SlotOn[0] = TEA_mcChkSlotNoMsg(0);
                                if (menu_SlotOn[0] == 0) {
                                    TEA_mcMsg(0, 0x47c);
                                    continue;
                                }
                                if (ttlMemCardChkStartNew() == 0) {
                                    memcpy(&IveSaveFlag, &IveSaveFlagBak, sizeof(GameSaveRecord));
                                    continue;
                                }
                                IveSave[0].field_1C87 = 1;
                                ret = ttlMenuBatSaveLoad(0);
                                if (ret == 1) {
                                    ttl_WeaponAllUnMount(IveSave[0].zoid_slot);
                                    if ((u8)menuZoidBattleModeSingleTeam == 1)
                                        ttl_WeaponAllUnMount(IveSave[0].partner_slot);
                                    ZoidPurge(&Zoid[0]);
                                    memcpy(&IveSave[0], &IveSave[2], sizeof(GameSaveRecord));
                                    menuZoidBattle_SaveData_AddData();
                                    if (IveSave[0].field_1C87 == 0) {
                                        TeaBgm(-1);
                                        ttlMenuAllPurge();
                                        return 200;
                                    }
                                    dspLoadF = 1;
                                    TeaMenuBGM(3);
                                    ZoidInitC(&Zoid[0], IveSave[0].field_15F4, IveSave[0].zoid_color[IveSave[0].zoid_slot]);
                                    ZoidSetAnim(&Zoid[0], 103);
                                    jobjAnim(Zoid[0].joint);
                                    ttl_WeaponAllMount(IveSave[0].zoid_slot);
                                    menuZoidBattleModeSingleTeam = IveSave[0].single_team;
                                    if ((u8)menuZoidBattleModeSingleTeam == 0) {
                                        IveSave[0].partner_slot = -1;
                                        IveSave[0].field_15FA = -1;
                                    } else {
                                        IveSave[0].field_15FA = IveSave[0].owned_zoids[IveSave[0].partner_slot];
                                    }
                                    menuSortPartsHave();
                                    GameMode.map = IveSave[0].stage;
                                    menuZoidBattleStage = IveSave[0].stage;
                                    GameMode.field_28 = IveSave[0].map_no;
                                    GameMode.game_type = IveSave[0].field_1C8C = 1;
                                    menuZoidBattleModeSingleTeam = IveSave[0].single_team;
                                    GameMode.field_24 = IveSave[0].field_1C89 % 3;
                                    rdMapInfo(0, GameMode.field_24 + GameMode.map * 3);
                                    detCustm(IveSave[0].zoid_slot);
                                } else {
                                    memcpy(&IveSaveFlag, &IveSaveFlagBak, sizeof(GameSaveRecord));
                                }
                                menuSetTitle(menufarmcl[0] + 2);
                                menu_sDispSetButton();
                                menu_sDispSaveLoadMenuSet(-1);
                                ttl_batfarm_msgsetparam();
                                menu_sDispBattleFarm();
                                menu_sDispSaveLoadMenuSet(menufarmcl[menumode]);
                                menu_sDispBattleFarm();
                            } else if (menufarmcl[menumode] == 2) {
                                menudispyesnopoint = 1;
                                menudispyesnoflag = 1;
                                do {
                                    sPadAll();
                                    menudispyesnopoint = menuYesNo(menudispyesnopoint, lit_574, GetMenuMsgAdr(100));
                                    menu_sDispBattleFarm();
                                } while (!sPad1->pressed_a);
                                SeRet();
                                menudispyesnoflag = 0;
                                if (menudispyesnopoint != 0) {
                                    for (i = 0; i < 1; i++) {
                                        GXColor zero = { 0, 0, 0, 0 };
                                        s32 dead3;
                                        s32 dead4;

                                        color = zero;
                                        HSD_VIData.bg_color = color;
                                        VIWaitForRetrace();
                                        HSD_VICopyXFB(0);
                                        HSD_VISetXFBDrawDone();
                                    }
                                    ttl_WeaponAllUnMount(IveSave[0].zoid_slot);
                                    ttlMenuAllPurge();
                                    OSReport("MenuEnd \n");
                                    strcpy(menudispwinstr, lit_574);
                                    menudispyesnoflag = 0;
                                    strcpy(menudispyesnostr1, lit_574);
                                    strcpy(menudispyesnostr2, lit_574);
                                    GameMode.field_38 = 1;
                                    dspLoadF = 1;
#ifdef ZOIDS_PORT64
                                    return 8;
#else
                                    resetSkipOp();
#endif
                                } else {
                                    menuSetTitle(menufarmcl[0] + 2);
                                    menu_sDispSetButton();
                                    menu_sDispSaveLoadMenuSet(-1);
                                    menu_sDispBattleFarm();
                                    menu_sDispSaveLoadMenuSet(menufarmcl[menumode]);
                                    menu_sDispBattleFarm();
                                }
                            }
                            IveSave[0].field_1C87 = 0;
                        }
                        if (sPad1->field_4F || sPad1->field_53)
                            menu_sDispSaveLoadMenuSet(menufarmcl[menumode]);
                        if (sPad1->field_50 || sPad1->field_54)
                            menu_sDispSaveLoadMenuSet(menufarmcl[menumode]);
                    }
                    menumode = 0;
                    menu_sDispSaveLoadMenuSet(-2);
                    menu_TITLE_disp(0);
                    menuSetTitle(0);
                    menu_TITLE_disp(1);
                }
                break;
            case 1:
                if (menufarmcl[1] == 0) {
                    SeRet();
                    menuanmend = 0;
                    OSReport("MenuZoidBattle Entry On\n");
                    menumode = -1;
                    menuHiddenTitle();
                    menu_TITLE_disp(0);
                    OSReport("MenuZoidBattle Entry Ok\n");
                    menufarmmode = 1;
                    ttl_WeaponAllUnMount(IveSave[0].zoid_slot);
                    return 205;
                }
                if ((u8)menuZoidBattleModeSingleTeam == 1) {
                    SeLiftStart();
                    menu_sDispBattleFarmStageDown(1);
                    SeLiftStop();
                    ttl_WeaponAllUnMount(IveSave[0].zoid_slot);
                    ZoidWeaponPurge(&Zoid[0]);
                    ZoidWeaponPurge(&Zoid[0]);
                    ttl_WeaponAllUnMount(IveSave[0].zoid_slot);
                    ZoidPurge(&Zoid[0]);
                    memcpy(&IveSave[2], &IveSave[0], sizeof(GameSaveRecord));
                    IveSave[0].field_1600 = IveSave[0].field_1602;
                    IveSave[0].field_1602 = IveSave[2].field_1600;
                    IveSave[0].field_15F4 = IveSave[0].field_15FA;
                    IveSave[0].field_15FA = IveSave[2].field_15F4;
                    IveSave[0].zoid_slot = IveSave[0].partner_slot;
                    IveSave[0].partner_slot = IveSave[2].zoid_slot;
                    detCustm(IveSave[0].zoid_slot);
                    ZoidInitC(&Zoid[0], IveSave[0].field_15F4, IveSave[0].zoid_color[IveSave[0].zoid_slot]);
                    ZoidSetAnim(&Zoid[0], 103);
                    ttl_WeaponAllMount(IveSave[0].zoid_slot);
                    SeLiftStart();
                    menu_sDispBattleFarmStageDown(0);
                    SeLiftStop();
                } else {
                    SeRet();
                }
                break;
            case 2:
                if (menufarmcl[1] == 0)
                    menumode = 3;
                else
                    menumode = 4;
                TEA_HotReset(0);
                break;
            }
        }
        if (sPad1->field_4F) {
            (void)0;
        }
        if (sPad1->field_4F) {}
        if (sPad1->field_50 || sPad1->field_54) {
            (void)0;
        }
        if ((sPad1->field_51 || sPad1->field_55) && menumode == 0) {
            OSReport("MenuZoidBattle Entry\n");
            menumode = 1;
            menufarmcl[menumode] = 0;
            menufarmsl[menumode] = 0;
            menufarmst[menumode] = 0;
        }
        if ((sPad1->field_52 || sPad1->field_56) && menumode != 0) {
            OSReport("MenuZoidBattle Farm\n");
            if (menumode > 1) {
                menuerasewait(0);
                menuSetTitle(0);
            }
            menumode = 0;
            menufarmmode = 0;
        }
        if (sPad1->field_63) {}
        if (sPad1->field_63) {}
        if (sPad1->field_63)
            puts("PUSH START");
        a = a;
        b = b;
    }
}
#undef lit_5332
#define lit_5332 "Menu CamPos x=%f y=%f z=%f \n"
#undef lit_5333
#define lit_5333 "MenuEnd \n"
#undef lit_5334
#define lit_5334 "MenuZoidBattle Entry On\n"
#undef lit_5335
#define lit_5335 "MenuZoidBattle Entry Ok\n"
#undef lit_5336
#define lit_5336 "MenuZoidBattle Entry\n"
#undef lit_5337
#define lit_5337 "MenuZoidBattle Farm\n"
#undef lit_5338
#define lit_5338 "PUSH START"

s32 menu_sDispBattleStageDown(s32 mode)
{
    if (mode == 1)
        menubackanm[0].cur = 2;
    else
        menubackanm[0].cur = 3;
    return menu_StageUpDownFlag;
}

void menuZoidBattleSetStage_fromnowstage(void)
{
    menuZoidBattleSetStage_PersonSelect(0);
}

void menuZoidBattleSetStage_PersonSelect(s32 mode)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { menuZoidBattleSetStage_PersonSelect_vs3(mode); return; }
#endif
    s16 person = 0;
    s16 group = 0;
    s16 map = 0;

    if ((s8)IveSave[0].next_stage >= 12)
        IveSave[0].next_stage = 0;
    group = (s8)IveSave[0].next_stage * 3;
    if (mode != 0) {
        person = *(s16 *)((u8 *)&Tea_persondat[IveSave[0].field_1600] + 0x2E);
    } else {
        person = (s8)IveSave[0].field_1C89 % 3;
    }
    if (person < 0)
        person = 0;
    if (person > 2)
        person = 0;
    map = person + group;
    rdMapInfo(0, map);
    IveSave[0].field_1C89 = group + person;
    GameZoid[5].field_58 = enemyChara[0];
    GameZoid[6].field_58 = enemyChara[1];
    GameMode.field_28 = menu_BatMapData[group + person].map;
    IveSave[0].map_no = menu_BatMapData[group + person].map;
    GameMode.map = (s8)IveSave[0].next_stage;
    GameMode.field_24 = person;
}

void menuZoidBattleGo(void)
{
    s16 unused0 = 0;
    s16 unused1 = 0;
    s16 i = 0;
    s16 zoid = 0;
    s16 k;
    s32 dead1 = 0;
    s32 dead2 = 0;

    for (i = 0; i < 10; i++) {
        GameZoid[i].type = -1;
    }
    GameZoid[0].type = IveSave[0].field_15F4;
    GameZoid[0].field_58 = IveSave[0].field_1600;
    zoid = IveSave[0].zoid_slot;
    menuZoidBattleGoPartsOptSet_GameZoid(0, 0, zoid, 0);
    if ((u8)menuZoidBattleModeSingleTeam == 1) {
        menuZoidBattleGoPartsOptSet_GameZoid(1, 0, IveSave[0].partner_slot, 1);
    } else {
        GameZoid[1].type = -1;
        GameZoid[1].field_58 = -1;
        GameZoid[1].color = IveSave[0].zoid_color[zoid];
        for (i = 0; i < 10; i++) {
            GameZoid[1].mounts[i] = -1;
            GameZoid[1].mount_colors[i] = 0;
        }
        GameZoid[1].field_5E = -1;
        for (i = 0; i < 3; i++) {
            GameZoid[1].field_60[i] = -1;
        }
    }
    dead1 = 0;
    dead2 = 0;
    for (k = 0; k < 100; k++) {
        i = (OSGetTime() / ((__OSBusClock / 4) / 1000)) % IveSave[0].person_count;
        zoid = IveSave[0].persons[i];
        if (IveSave[0].field_1600 != zoid) {
            if (IveSave[0].field_1602 != zoid) {
                break;
            }
        }
    }
    menuZoidBattleSetStage_fromnowstage();
}

s16 TEA_menufnc(s16 *a, s16 *b, s16 c, s16 d)
{
    s16 tmp = 0;

    if (*b == -1) {
        tmp = *a;
        *b = *a;
        *a = 0;
        if (*a + *b > c - d) {
            *a = *b;
            *b = c - d;
        } else {
            *a = tmp;
            *b = 0;
        }
        if (*a + 1 > d) {
            if (*a + d >= c) {
                *b = c - d;
                *a = tmp - *b;
            } else {
                *b = tmp;
                *a = 0;
            }
        } else {
            *b = 0;
        }
        OSReport("menupSet=%d maxh=%d menust=%d maxn=%d\n", *a, d, *b, c);
    }
    if (sPad1->field_57 != 0) {
        SeSelectB();
        if (*a == 0) {
            if (*b > 0) {
                *b = *b - 1;
            }
            OSReport("Menu UP menup=%d max=%d menust=%d maxn=%d\n", *a, d, *b, c);
            return *b;
        }
        *a = *a - 1;
        OSReport("Menu UP menup=%d max=%d menust=%d maxn=%d\n", *a, d, *b, c);
        return *b + *a;
    }
    if (sPad1->field_58 != 0) {
        SeSelectB();
        if (*a == d - 1) {
            if (*a + *b >= c - 1) {
                return *b + *a;
            }
            *b = *b + 1;
            OSReport("Menu Down Lst menup=%d max=%d menust=%d maxn=%d\n", *a, d, *b, c);
            return *b + *a;
        }
        *a = *a + 1;
        OSReport("Menu Down menup=%d max=%d menust=%d maxn=%d\n", *a, d, *b, c);
        return *b + *a;
    }
    if (sPad1->field_5A != 0) {
        SeSelectB();
    }
    if (sPad1->field_59 != 0) {
        SeSelectB();
    }
    return *b + *a;
}
#undef lit_5463
#define lit_5463 "menupSet=%d maxh=%d menust=%d maxn=%d\n"
#undef lit_5464
#define lit_5464 "Menu UP menup=%d max=%d menust=%d maxn=%d\n"
#undef lit_5465
#define lit_5465 "Menu Down Lst menup=%d max=%d menust=%d maxn=%d\n"
#undef lit_5466
#define lit_5466 "Menu Down menup=%d max=%d menust=%d maxn=%d\n"
s16 TEA_menufnc2p(sptr a, sptr b, s16 c, s16 d)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return TEA_menufnc2p_vs3(a, b, c, d);
#endif
    s16 sv = 0;

    if ((*(s16 *)b) == -1) {
        sv = (*(s16 *)a);
        (*(s16 *)b) = (*(s16 *)a);
        (*(s16 *)a) = 0;
        if ((*(s16 *)a) + (*(s16 *)b) > c - d) {
            (*(s16 *)a) = (*(s16 *)b);
            (*(s16 *)b) = c - d;
        } else {
            (*(s16 *)a) = sv;
            (*(s16 *)b) = 0;
        }
        if ((*(s16 *)a) + 1 > d) {
            if ((*(s16 *)a) + d >= c) {
                (*(s16 *)b) = c - d;
                (*(s16 *)a) = sv - (*(s16 *)b);
            } else {
                (*(s16 *)b) = sv;
                (*(s16 *)a) = 0;
            }
        } else {
            (*(s16 *)b) = 0;
        }
        OSReport("menup2Set=%d maxh=%d menust=%d maxn=%d\n", (*(s16 *)a), d, (*(s16 *)b), c);
    }
    if (sPad2->field_57) {
        SeSelectB();
        if ((*(s16 *)a) == 0) {
            if ((*(s16 *)b) > 0) {
                (*(s16 *)b) = (*(s16 *)b) - 1;
            }
            OSReport("Menu2 UP menup=%d max=%d menust=%d maxn=%d\n", (*(s16 *)a), d, (*(s16 *)b), c);
            return (*(s16 *)b);
        }
        (*(s16 *)a) = (*(s16 *)a) - 1;
        OSReport("Menu2 UP menup=%d max=%d menust=%d maxn=%d\n", (*(s16 *)a), d, (*(s16 *)b), c);
        return (*(s16 *)b) + (*(s16 *)a);
    } else if (sPad2->field_58) {
        SeSelectB();
        if ((*(s16 *)a) == d - 1) {
            if ((*(s16 *)a) + (*(s16 *)b) >= c - 1) {
                return (*(s16 *)b) + (*(s16 *)a);
            }
            (*(s16 *)b) = (*(s16 *)b) + 1;
            OSReport("Menu Down Last menup=%d max=%d\n", (*(s16 *)a), d);
            return (*(s16 *)b) + (*(s16 *)a);
        }
        (*(s16 *)a) = (*(s16 *)a) + 1;
        OSReport("Menu Down ok menup=%d max=%d\n", (*(s16 *)a), d);
        return (*(s16 *)b) + (*(s16 *)a);
    } else if (sPad2->field_5A) {
        SeSelectB();
    }
    if (sPad2->field_59) {
        SeSelectB();
    }
    return (*(s16 *)b) + (*(s16 *)a);
}
#undef lit_5501
#define lit_5501 "menup2Set=%d maxh=%d menust=%d maxn=%d\n"
#undef lit_5502
#define lit_5502 "Menu2 UP menup=%d max=%d menust=%d maxn=%d\n"
#undef lit_5503
#define lit_5503 "Menu Down Last menup=%d max=%d\n"
#undef lit_5504
#define lit_5504 "Menu Down ok menup=%d max=%d\n"

s32 TEA_menufnc12p(s16 *a, s16 *b, s16 c, s16 d)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return TEA_menufnc12p_vs3(a, b, c, d);
#endif
    s32 dead;

    dead = 0;
    (void)a;
    (void)a;
    if (*b == -1) {
        *b = (dead = *b, *a);
        *a = 0;
        if (*a + *b > c - d) {
            *b = c - d;
            *a = d - 1;
        } else {
            *a = 0;
        }
    }
    if (sPad1->field_57 != 0 || sPad2->field_57 != 0) {
        SeSelectB();
        if (*a == 0) {
            if (*b > 0) {
                *b = *b - 1;
                OSReport("menus=%d:menup=%d menu=%d \n", *b, *a, *b);
                return *b;
            }
            *b = c - d;
            *a = d - 1;
            OSReport("menus=%d:menup=%d menu=%d \n", *b, *a, (s16)(*b + *a));
            return *b + *a;
        }
        *a = *a - 1;
        OSReport("menus=%d:menup=%d menu=%d \n", *b, *a, (s16)(*b + *a));
        return *b + *a;
    }
    if (sPad1->field_58 != 0 || sPad2->field_58 != 0) {
        SeSelectB();
        if (*a == d - 1) {
            if (*a + *b >= c - 1) {
                *a = 0;
                *b = 0;
                OSReport("menus=%d:menup=%d menu=%d \n", *b, *a, (s16)(*b + *a));
                return *b + *a;
            }
            *b = *b + 1;
            OSReport("menus=%d:menup=%d menu=%d \n", *b, *a, (s16)(*b + *a));
            return *b + *a;
        }
        *a = *a + 1;
        OSReport("menus=%d:menup=%d menu=%d \n", *b, *a, (s16)(*b + *a));
        return *b + *a;
    }
    if (sPad1->pressed_a) {
        (void)0;
    }
    if (sPad1->field_5E) {
        (void)0;
    }
    if (sPad2->field_5A != 0) {
        SeSelectB();
    }
    if (sPad2->field_59 != 0) {
        SeSelectB();
    }
    return *b + *a;
}
#undef lit_5539
#define lit_5539 "menus=%d:menup=%d menu=%d \n"

void menuerasewait(s16 index)
{
    menuanmend = 0;
    menufarmanm[index] = 2;
    while (menuanmend == 0)
        menu_sDispBattleFarm();
    menuanmend = 0;
    index = 0;
}

void menu_TITLE_disp(s32 mode)
{
    s16 i = 0;

    i = 1;
    menuanmend = 0;
    menutitleanm[0].mode = 1;
    for (; i < 7; i++) {
        menutitleanm[i].mode = 1;
    }
    if (mode == 1) {
        menutitleanm[0].state = 0;
        i = 1;
        for (; i < 7; i++) {
            menutitleanm[i].state = 0;
        }
    } else {
        menutitleanm[0].state = 2;
        i = 1;
        for (; i < 7; i++) {
            menutitleanm[i].state = 2;
        }
    }
    while (menuanmend == 0) {
        menu_sDispSetButton();
        menu_sDispBattleFarm();
        i++;
    }
    menuanmend = 0;
}
}
