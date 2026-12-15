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

#define lit_574 ""
#define lit_5332 "Menu CamPos x=%f y=%f z=%f \n"
#define lit_5333 "MenuEnd \n"
#define lit_5334 "MenuZoidBattle Entry On\n"
#define lit_5335 "MenuZoidBattle Entry Ok\n"
#define lit_5336 "MenuZoidBattle Entry\n"
#define lit_5337 "MenuZoidBattle Farm\n"

void menu_sDispMisFarmModeButton(s16 p0, s16 p1)
{
    s16 limit = 0;
    s32 finished;
    HSD_JObj *source = 0;
    HSD_JObj *target = 0;
    finished = 0;
    s16 i = 0;
    s32 joint_index = 2;
    s32 menu_index = 1;
    u8 animations[6] = {0, 1, 4, 1, 2, 3};

    limit = 9;
    if ((u8)menuZoidBattleModeSingleTeam == 0) {
        limit = 9;
    }
    for (i = 0; i < 20; i++) {
        menufarmjfl[i] = 0;
    }
    for (menu_index = 1; menu_index <= limit; menu_index++) {
        joint_index = menufarmjno[menu_index];
        if (joint_index == -1) {
            continue;
        }
        menufarmjfl[joint_index] = 1;
        if (menufarmanm[menu_index] != menufarmanmold[menu_index]) {
            menumodeanm[menu_index] = 1;
            menufarmanmold[menu_index] = menufarmanm[menu_index];
        }
        if (menumodeanm[menu_index] == 3 && menufarmanm[menu_index] == 0) {
            menufarmanm[menu_index] = 1;
        }
        if (menumodeanm[menu_index] == 3 && menufarmanm[menu_index] == 1) {
            menumodeanm[menu_index] = 1;
        }
        if (menumodeanm[menu_index] == 3 && menufarmanm[menu_index] == 3) {
            menumodeanm[menu_index] = 3;
        }
        if (menumodeanm[menu_index] == 3 && menufarmanm[menu_index] == 4) {
            menumodeanm[menu_index] = 4;
        }
        if (menumodeanm[menu_index] == 3 && menufarmanm[menu_index] == 5) {
            menumodeanm[menu_index] = 5;
        }
        if (menumodeanm[menu_index] == 1) {
            menumodeanm[menu_index] = 2;
            if (menufarmano[menu_index] == 2) {
                sSetAnim1((MenuArchive *)menu1p, joint_index, GetChild(((MenuArchive *)menu1p)->joints[joint_index], 0, 1, -1, -1, -1), animations[menufarmanm[menu_index]]);
            }
            if (menufarmano[menu_index] != 1) {
                sSetAnim1((MenuArchive *)menu1p, joint_index, GetChild(((MenuArchive *)menu1p)->joints[joint_index], 0, menufarmano[menu_index], -1, -1, -1), animations[menufarmanm[menu_index]]);
            }
        }
    }
    for (i = 0; i < 20; i++) {
        if (menufarmjfl[i] == 1) {
            jobjAnim(((MenuArchive *)menu1p)->joints[i]);
        }
    }
    for (menu_index = 1; menu_index <= 9; menu_index++) {
        if (menufarmano[menu_index] == 1) {
            continue;
        }
        joint_index = menufarmjno[menu_index];
        if (joint_index == -1) {
            continue;
        }
        if (menumodeanm[menu_index] == 2) {
            finished = getEndF1(GetChild(((MenuArchive *)menu1p)->joints[joint_index], 0, menufarmano[menu_index], -1, -1, -1));
            if (finished != 0) {
                menumodeanm[menu_index] = 3;
                menuanmend = 1;
            }
        }
        if (menumodeanm[menu_index] == 3) {
            p0 = 0;
            p1 = 0;
        }
        if (menufarmano[menu_index] == 2) {
            source = GetChild(((MenuArchive *)menu1p)->joints[joint_index], 0, 2, -1, -1, -1);
            target = GetChild(((MenuArchive *)menu1p)->joints[joint_index], 0, 1, -1, -1, -1);
            jobjCopyPos(source, target);
#ifdef ZOIDS_PORT64
            if (!port_farm_ui)
#endif
                jobjDispAll(target);
        } else if (menufarmano[menu_index] != 6) {
#ifdef ZOIDS_PORT64
            if (port_farm_ui)
                continue;
#endif
            jobjDispAll(GetChild(((MenuArchive *)menu1p)->joints[joint_index], 0, menufarmano[menu_index], -1, -1, -1));
        }
    }
}

s32 menufncMission_Menu(void)
{
#ifdef ZOIDS_PORT64
    return menufncMission_Menu_vs3();
#endif
    s32 u0 = 0;
    s32 u1 = 0;
    s32 u2 = -240;
    s16 u3 = 0;
    s32 u4 = 0;
    s32 u5 = 0;
    u8 u6 = 0;
    s32 e0;
    s32 e1;
    s32 i = 0;
    s32 ret = 0;
    s16 bgm = GameMode.field_2C + 22;
    s32 x0;
    s32 x1;
    GXColor color;

    OSGetTime() / (ZC_BUS_CLOCK / 4);
    x0 = menufarmanm[i];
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
    OSReport("MenuMission\n");
    ZoidPurge(Zoid);
    HSD_VIWaitXFBFlush();
    HSD_VIWaitXFBFlush();
    HSD_VIWaitXFBFlush();
    if (GameMode.field_2C == 1) {
        bgm = 1;
    } else {
        bgm = 2;
    }
    TeaMenuBGM(bgm);
    debug11();
    vsyncN = 0;
    GameMode.field_28 = menu_MisMapData[GameMode.map].map;
    GameMode.map = IveSave[0].stage;
    IveSave[0].next_stage = IveSave[0].stage;
    GameMode.field_28 = menu_MisMapData[IveSave[0].stage].map;
    menuZoidBattleModeSingleTeam = 0;
    IveSave[0].owned_zoid_count = 0;
    for (i = 0; i < 30; i++) {
        if (IveSave[0].owned_zoids[i] < 0)
            break;
    }
    IveSave[0].owned_zoid_count = i;
    menuSetTitle(0);
    TEA_setvsync();
    menufarmmode = 0;
    menumodeanm[0] = 0;
    menufarmanm[0] = 0;
    menufarmcl[0] = 1;
    menufarmsl[0] = 1;
    menufarmst[0] = 0;
    menufarmmh[0] = 5;
    menufarmmn[0] = 5;
    x0 = x1;
    menufarmcl[1] = 0;
    menufarmsl[1] = 0;
    menufarmst[1] = 0;
    menufarmmh[1] = 1;
    menufarmmn[1] = 1;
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
    ZoidPurge(Zoid);
    HSD_VIWaitXFBFlush();
    HSD_VIWaitXFBFlush();
    HSD_VIWaitXFBFlush();
    IveSave[0].field_15F4 = IveSave[0].owned_zoids[IveSave[0].zoid_slot];
    ZoidInitC(Zoid, IveSave[0].field_15F4, IveSave[0].zoid_color[IveSave[0].zoid_slot]);
    ZoidSetAnim(Zoid, 0x67);
    ttl_WeaponAllMount(IveSave[0].zoid_slot);
    OSReport("Now= %d %d %d \n", IveSave[0].field_15F4, IveSave[0].owned_zoids[IveSave[0].zoid_slot], IveSave[0].zoid_slot);
    OSReport(lit_5332, menubackcampos[0], menubackcampos[1], menubackcampos[2]);
    for (i = 1; i <= 9; i++) {
        menufarmanm[i] = 0;
    }
    memcopy(&IveSave[4], &IveSave[0], sizeof(GameSaveRecord));
    for (i = 0; i <= 7; i++) {
        menumodeanm[i] = 1;
        menufarmanm[i] = 0;
    }
    ttl_WeaponAllMount(IveSave[0].zoid_slot);
    menuSortPartsHave();
    OSReport("mis-start-disp-00---------------\n");
    menu_sDispSetButton();
    OSReport("mis-start-disp-01---------------\n");
    menuSetTitle(0);
    OSReport("mis-start-disp-02---------------\n");
    menu_TITLE_dispMis(1);
    OSReport("mis-start-disp-03---------------\n");
    menu_sDispMisFarm();
    OSReport("mis-start-disp-04---------------\n");
    detCustm(IveSave[0].zoid_slot);
    detSaveNoSet(0);
    for (;;) {
        bgm = bgm;
        bgm = bgm;
        bgm = bgm;
        x0 = x0;
        x1 = x1;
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
        if (sPad1->field_57) {
            if (menumode == 0 && menufarmcl[0] == 0) {
                menufarmcl[0] = menufarmsl[0] = 1;
            }
            continue;
        }
        ttl_misfarm_msgsetparam();
        menu_sDispMisFarm();
        if (sPad1->field_62)
            detCustm(IveSave[0].zoid_slot);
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
        if (sPad1->pressed_a) {
            switch (menumode) {
            case 0:
                if (menufarmcl[0] == 4) {
                    SeRet();
                    menudispyesnopoint = 1;
                    menudispyesnoflag = 1;
                    do {
                        sPadAll();
                        menudispyesnopoint = menuYesNo(menudispyesnopoint, GetMenuMsgAdr(0x48), lit_574);
                        menu_sDispMisFarm();
                    } while (!sPad1->pressed_a);
                    puts("SE RET ");
                    SeRet();
                    menudispyesnoflag = 0;
                    if (menudispyesnopoint == 0)
                        continue;
                    if ((u8)menuZoidBattleModeSingleTeam == 1)
                        sCamNN2 = 2;
                    else
                        sCamNN2 = 1;
                    GameMode.map = IveSave[0].stage;
                    IveSave[0].next_stage = IveSave[0].stage;
                    GameMode.field_28 = menu_MisMapData[IveSave[0].stage].map;
                    puts("ZOID BATTLE GO");
                    menuZoidBattleGo();
                    GameMode.field_28 = menu_MisMapData[GameMode.map].map;
                    puts("BGM\x92\xe2\x8e~");
                    TeaBgm(-1);
                    puts("\x83^\x83" "C\x83g\x83\x8b\x8f\xc1\x82\xb7");
                    menu_TITLE_dispMis(0);
                    HSD_VISetBlack(1);
                    for (i = 0; i < 1; i++) {
                        sPadAll();
                        VIWaitForRetrace();
                        HSD_VICopyXFB(0);
                        HSD_VISetXFBDrawDone();
                    }
                    memcopy(&IveSave[4], &IveSave[0], sizeof(GameSaveRecord));
                    ttlMenuAllPurge();
                    HSD_VIWaitXFBFlush();
                    HSD_VIWaitXFBFlush();
                    HSD_VIWaitXFBFlush();
                    menuretno = 9999;
                    IveSave[4].stage = IveSave[0].stage;
                    IveSave[4].next_stage = IveSave[0].stage;
                    IveSave[0].map_no = menu_MisMapData[IveSave[0].stage].map;
                    IveSave[4].map_no = menu_MisMapData[IveSave[0].stage].map;
                    GameMode.map = IveSave[0].stage;
                    x1 = OSGetTime() / (ZC_BUS_CLOCK / 4); x0 = x1; i = 0; x0 = ~-i;
                    rdMapInfo(1, GameMode.map);
                    HSD_VIWaitEFBFlush();
                    HSD_VIWaitEFBFlush();
                    dspLoadF = 1;
                    return 9999;
                } else if (menufarmcl[0] == 1) {
                    SeRet();
                    menu_TITLE_dispMis(0);
                    menuSetTitle(menufarmcl[0] + 1);
                    menufncZoidBattle_BattleMenuSet();
                    menuSetTitle(0);
                    menu_TITLE_dispMis(1);
                } else if (menufarmcl[0] == 2) {
                    SeRet();
                    menu_TITLE_dispMis(0);
                    menuSetTitle(menufarmcl[0] + 2);
                    menuSetTitleButton(10);
                    menufncZoidMission_MapInfo();
                    menuSetTitle(0);
                    menu_TITLE_dispMis(1);
                } else {
                    SeRet();
                    menu_TITLE_dispMis(0);
                    menuSetTitle(menufarmcl[0] + 2);
                    menu_TITLE_dispMis(1);
                    menufarmanm[5] = 5;
                    menumodeanm[5] = 1;
                    menu_sDispSaveLoadMenuSet(-3);
                    while (menudispslwindow[0].anim != 2)
                        menu_sDispMisFarm();
                    menumode = 5;
                    menufarmcl[menumode] = menufarmsl[menumode] = menufarmst[menumode] = 0;
                    menufarmmh[menumode] = 3;
                    menufarmmn[menumode] = 3;
                    menu_sDispSaveLoadMenuSet(menufarmcl[menumode]);
                    menuSetTitleButton(11);
                    menu_sDispMisFarm();
                    for (;;) {
                        menuDetailMode = 0;
                        sPadAll();
                        menufarmcl[menumode] = TEA_menufnc(&menufarmsl[menumode], &menufarmst[menumode], menufarmmn[menumode], menufarmmh[menumode]);
                        ttl_misfarm_msgsetparam();
                        menu_sDispMisFarm();
                        if (sPad1->field_5E) {
                            SeCancel();
                            break;
                        }
                        if (sPad1->pressed_a) {
                            SeRet();
                            if (menufarmcl[menumode] != 2) {
                                menu_SlotOn[0] = TEA_mcChkSlotNoMsg(0);
                                if (menu_SlotOn[0] == 0) {
                                    TEA_mcMsg(0, 0x47c);
                                    continue;
                                }
                                memcpy(&IveSaveFlagBak, &IveSaveFlag, sizeof(GameSaveRecord));
                                if (!ttlMemCardChkStartNew()) {
                                    memcpy(&IveSaveFlag, &IveSaveFlagBak, sizeof(GameSaveRecord));
                                    continue;
                                }
                            }
                            IveSave[0].field_1C87 = 1;
                            if (menufarmcl[menumode] == 0) {
                                ret = ttlMenuBatSaveLoad(1);
                                MissionLoadInitData();
                                if (ret != 0)
                                    OSReport("man=%s zoid=%s stage=%d:%d\n", Tea_persondat[IveSave[0].field_1600].name, Tea_zoiddat[IveSave[0].field_15F4].name, GameMode.map, IveSave[0].stage);
                                memcpy(&IveSaveFlag, &IveSaveFlagBak, sizeof(GameSaveRecord));
                                menuSetTitle(menufarmcl[0] + 2);
                                menu_sDispSetButton();
                                menu_sDispSaveLoadMenuSet(-1);
                                menu_sDispMisFarm();
                                menu_sDispSaveLoadMenuSet(menufarmcl[menumode]);
                                ttl_misfarm_msgsetparam();
                                menu_sDispMisFarm();
                            }
                            if (menufarmcl[menumode] == 1) {
                                ret = ttlMenuBatSaveLoad(0);
                                MissionLoadInitData();
                                if (ret == 1) {
                                    ttl_WeaponAllUnMount(IveSave[0].zoid_slot);
                                    ZoidPurge(Zoid);
                                    HSD_VIWaitXFBFlush();
                                    memcopy(&IveSave[0], &IveSave[2], sizeof(GameSaveRecord));
                                    GameMode.map = IveSave[0].stage;
                                    IveSave[0].next_stage = GameMode.map;
                                    GameMode.field_28 = menu_MisMapData[IveSave[0].stage].map;
                                    IveSave[4].stage = GameMode.map;
                                    IveSave[4].next_stage = GameMode.map;
                                    IveSave[0].field_1C8D = 0;
                                    GameMode.field_2C = (s8)IveSave[0].country;
                                    ttlMenuAllPurgeMission();
                                    if (GameMode.field_2C == 1) {
                                        bgm = 1;
                                    } else {
                                        bgm = 2;
                                    }
                                    dspLoadF = 1;
                                    TeaMenuBGM(bgm);
                                    ret = IveSave[0].stage;
                                    menubackanm[0].cur = 0;
                                    menubackanm[0].state = 1;
                                    HSD_VIWaitEFBFlush();
                                    dspLoadF = 1;
                                    GameZoid[1].type = IveSave[0].field_15FA;
                                    IveSave[0].field_15FA = -1;
                                    IveSave[0].field_1602 = -1;
                                    ttlMenuLoadBack(6);
                                    ttlMenuLoadZoidBanner();
                                    ttlMenuLoadPersonBanner();
                                    ttlMenuLoadZoid();
                                    OSReport("man=%s zoid=%s stage=%d:%d\n", Tea_persondat[IveSave[0].field_1600].name, Tea_zoiddat[IveSave[0].field_15F4].name, GameMode.map, IveSave[0].stage);
                                    ZoidInitC(Zoid, IveSave[0].field_15F4, IveSave[0].zoid_color[IveSave[0].zoid_slot]);
                                    ZoidSetAnim(Zoid, 0x67);
                                    ttl_WeaponAllMount(IveSave[0].zoid_slot);
                                    rdMapInfo(1, GameMode.map);
                                    menuSetTitle(menufarmcl[0] + 2);
                                    menu_sDispSetButton();
                                    menu_sDispSaveLoadMenuSet(-1);
                                    ttl_misfarm_msgsetparam();
                                    menu_sDispMisFarm();
                                    menu_sDispSaveLoadMenuSet(menufarmcl[menumode]);
                                    menu_sDispMisFarm();
                                    ttl_misfarm_msgsetparam();
                                    menu_StageUpDownFlag = 0;
                                    while (menu_sDispBattleStageDown(0) == 0)
                                        menu_sDispMisFarm();
                                    menuSortPartsHave();
                                } else {
                                    memcpy(&IveSaveFlag, &IveSaveFlagBak, sizeof(GameSaveRecord));
                                }
                            }
                            IveSave[0].field_1C87 = 0;
                            if (menufarmcl[menumode] == 2) {
                                menu_sDispSaveLoadMenuSet(-2);
                                menu_sDispMisFarm();
                                menudispyesnopoint = 1;
                                menudispyesnoflag = 1;
                                do {
                                    sPadAll();
                                    menudispyesnopoint = menuYesNo(menudispyesnopoint, lit_574, GetMenuMsgAdr(100));
                                    menu_sDispMisFarm();
                                } while (!sPad1->pressed_a);
                                SeRet();
                                menudispyesnoflag = 0;
                                if (menudispyesnopoint != 0) {
                                    for (i = 0; i < 1; i++) {
                                        color = (GXColor){ 0, 0, 0, 0 };
                                        HSD_VIData.bg_color = color;
                                        VIWaitForRetrace();
                                        HSD_VICopyXFB(0);
                                        HSD_VISetXFBDrawDone();
                                    }
                                    ttl_WeaponAllUnMount(IveSave[0].zoid_slot);
                                    ttlMenuAllPurge();
                                    OSReport(lit_5333);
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
                                    menu_sDispMisFarm();
                                    menu_sDispSaveLoadMenuSet(menufarmcl[menumode]);
                                    menu_sDispMisFarm();
                                }
                            }
                        }
                        if (sPad1->field_57)
                            menu_sDispSaveLoadMenuSet(menufarmcl[menumode]);
                        if (sPad1->field_58)
                            menu_sDispSaveLoadMenuSet(menufarmcl[menumode]);
                    }
                    menumode = 0;
                    menu_sDispSaveLoadMenuSet(-2);
                    menu_TITLE_dispMis(0);
                    menuSetTitle(0);
                    menu_TITLE_dispMis(1);
                }
                break;
            case 1:
                if (menufarmcl[1] != 0)
                    continue;
                SeRet();
                menuanmend = 0;
                OSReport(lit_5334);
                menumode = -1;
                menuHiddenTitle();
                menu_TITLE_dispMis(0);
                OSReport(lit_5335);
                menufarmmode = 1;
                ttl_WeaponAllUnMount(IveSave[0].zoid_slot);
                HSD_VIWaitEFBFlush();
                HSD_VIWaitEFBFlush();
                return 0x69;
            case 2:
                if (menufarmcl[1] == 0)
                    menumode = 3;
                else
                    menumode = 4;
                x0 = menufarmmode;
                TEA_HotReset(0);
                break;
            }
        }
        if (sPad1->field_57 && menumode == 0 && menufarmcl[0] == 0) {
            menufarmcl[0] = menufarmsl[0] = 1;
        }
        x0 = menufarmcl[0];
        if (sPad1->field_59 && menumode == 0) {
            OSReport(lit_5336);
            menumode = 1;
            menufarmcl[menumode] = 0;
            menufarmsl[menumode] = 0;
            menufarmst[menumode] = 0;
        }
        if (sPad1->field_5A && menumode != 0) {
            OSReport(lit_5337);
            if (menumode > 1) {
                menuerasewait(0);
                menuSetTitle(0);
            }
            menumode = 0;
            menufarmmode = 0;
        }
    }
}
#undef lit_7701
#define lit_7701 "MenuMission\n"
#undef lit_7702
#define lit_7702 "Now= %d %d %d \n"
#undef lit_7703
#define lit_7703 "mis-start-disp-00---------------\n"
#undef lit_7704
#define lit_7704 "mis-start-disp-01---------------\n"
#undef lit_7705
#define lit_7705 "mis-start-disp-02---------------\n"
#undef lit_7706
#define lit_7706 "mis-start-disp-03---------------\n"
#undef lit_7707
#define lit_7707 "mis-start-disp-04---------------\n"
#undef lit_7708
#define lit_7708 "SE RET "
#undef lit_7709
#define lit_7709 "ZOID BATTLE GO"
#undef lit_7710
#define lit_7710 "BGM\x92\xe2\x8e~"
#undef lit_7711
#define lit_7711 "\x83^\x83" "C\x83g\x83\x8b\x8f\xc1\x82\xb7"
#undef lit_7712
#define lit_7712 "man=%s zoid=%s stage=%d:%d\n"

void menuMissionGo(void)
{
    s16 i = 0;
    s16 p = 0;

    for (i = 0; i < 10; i++)
        GameZoid[i].type = -1;
    p = IveSave[0].zoid_slot;
    menuZoidBattleGoPartsOptSet_GameZoid(0, 0, p, 0);
    if ((u8)menuZoidBattleModeSingleTeam == 1) {
        menuZoidBattleGoPartsOptSet_GameZoid(1, 0, IveSave[0].partner_slot, 1);
    } else {
        GameZoid[1].type = -1;
        GameZoid[1].field_58 = -1;
        GameZoid[1].color = IveSave[0].zoid_color[p];
        for (i = 0; i < 28; i++) {
            GameZoid[1].mounts[i] = -1;
            GameZoid[1].mount_colors[i] = 0;
        }
    }
    do {
        i = OSGetTime() / ((ZC_BUS_CLOCK / 4) / 1000) % (s8)IveSave[0].person_count;
        p = IveSave[0].persons[i];
    } while (IveSave[0].field_1600 == p || IveSave[0].field_1602 == p);
    IveSave[2].field_1600 = p;
    switch (IveSave[2].field_1600) {
    case 0:
        IveSave[2].field_15F4 = 3;
        break;
    case 1:
        IveSave[2].field_15F4 = 2;
        break;
    case 2:
        IveSave[2].field_15F4 = 1;
        break;
    case 4:
        IveSave[2].field_15F4 = 5;
        break;
    case 13:
        IveSave[2].field_15F4 = 0;
        break;
    case 17:
        IveSave[2].field_15F4 = 15;
        break;
    case 22:
        IveSave[2].field_15F4 = 23;
        break;
    case 23:
        IveSave[2].field_15F4 = 4;
        break;
    default:
        IveSave[2].field_15F4 = 3;
        break;
    }
    do {
        i = VIGetRetraceCount() % (s8)IveSave[0].person_count;
        p = IveSave[0].persons[i];
        if (IveSave[0].field_1600 == p || IveSave[0].field_1602 == p) {
            i = OSGetTime() / ((ZC_BUS_CLOCK / 4) / 1000) % (s8)IveSave[0].person_count;
            p = IveSave[0].persons[i];
        } else {
            break;
        }
    } while (IveSave[0].field_1600 == p || IveSave[0].field_1602 == p);
    IveSave[3].field_1600 = p;
    switch (IveSave[3].field_1600) {
    case 0:
        IveSave[3].field_15F4 = 3;
        break;
    case 1:
        IveSave[3].field_15F4 = 2;
        break;
    case 2:
        IveSave[3].field_15F4 = 1;
        break;
    case 4:
        IveSave[3].field_15F4 = 5;
        break;
    case 13:
        IveSave[3].field_15F4 = 0;
        break;
    case 17:
        IveSave[3].field_15F4 = 15;
        break;
    case 22:
        IveSave[3].field_15F4 = 23;
        break;
    case 23:
        IveSave[3].field_15F4 = 4;
        break;
    default:
        IveSave[3].field_15F4 = 3;
        break;
    }
    GameZoid[5].field_58 = IveSave[2].field_1600;
    GameZoid[6].field_58 = IveSave[3].field_1600;
    ttl_GameZoidSetZoidDefParts(5, IveSave[2].field_15F4);
    ttl_GameZoidSetZoidDefParts(6, IveSave[3].field_15F4);
    OSReport("z0=%d z1=%d z5=%d z6=%d \n", GameZoid[0].type, GameZoid[1].type, GameZoid[5].type, GameZoid[6].type);
    OSReport("p0=%d p1=%d p2=%d p3=%d \n", GameZoid[0].field_58, GameZoid[1].field_58, GameZoid[5].field_58, GameZoid[6].field_58);
}
#undef lit_7764
#define lit_7764 "z0=%d z1=%d z5=%d z6=%d \n"
#undef lit_7765
#define lit_7765 "p0=%d p1=%d p2=%d p3=%d \n"
#pragma force_active on
u32 demoPicMan[395] = {
    0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x20, 0x20, 
    0x20, 0x20, 0x20, 0x21, 0x21, 0x21, 0x21, 0x21, 
    0x21, 0x22, 0x22, 0x22, 0x22, 0x22, 0x22, 0x23, 
    0x23, 0x23, 0x23, 0x23, 0x23, 0x24, 0x24, 0x24, 
    0x24, 0x2B, 0x26, 0x26, 0x27, 0x27, 0x2D, 0x2D, 
    0x2B, 0x2B, 0x3F, 0x3F, 0x3F, 0x3F, 0x3F, 0x3F, 
    0x3F, 0x3F, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 
    0x40, 0x40, 0x41, 0x41, 0x41, 0x41, 0x41, 0x41, 
    0x41, 0x41, 0x2A, 0x2D, 0x29, 0x29, 0x1F, 0x23, 
    0x3F, 0x40, 0x41, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
};
#pragma force_active off

void menu_TITLE_dispMis(s32 mode)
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
    while (menuanmend == 0) {
        menu_sDispSetButton();
        menu_sDispMisFarm();
        i++;
    }
    menuanmend = 0;
}

void MissionLoadInitData(void)
{
    menuZoidBattleModeSingleTeam = 0;
    IveSave[0].single_team = 0;
    IveSave[0].field_15FA = -1;
    IveSave[0].partner_slot = -1;
    IveSave[0].field_1602 = 0x39;
}

void ttl_misfarm_msgsetparam(void)
{
    if (menumode == 0) {
        if (menufarmcl[0] == 1)
            SetMenuMsgAdr(0x32, menudispwinstr);
        if (menufarmcl[0] == 2)
            SetMenuMsgAdr(0x34, menudispwinstr);
        if (menufarmcl[0] == 3)
            SetMenuMsgAdr(0x35, menudispwinstr);
        if (menufarmcl[0] == 4)
            SetMenuMsgAdr(0x37, menudispwinstr);
    }
    if (menumode == 1 && menufarmcl[1] == 0) {
#ifdef ZOIDS_PORT64
        if (PORT_IS_VS3)
            strcpy(menudispwinstr, "Choose your Zoid for this mission.");
        else
#endif
            SetMenuMsgAdr(0x31, menudispwinstr);
    }
    if (menumode == 5)
        SetMenuMsgAdr(menufarmcl[5] + 0x6E, menudispwinstr);
}

}
