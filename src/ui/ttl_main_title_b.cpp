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

s16 menufncPushStart(void)
{
    s16 d0 = 0;
    s16 d1 = 0;
    s16 d2 = 0;
    s16 r = 0;
    s16 r2 = 0;
    s32 ret = 0;
    s32 i;
    u32 start;

    if (ttlLight != NULL)
        HSD_LObjRemoveAll(ttlLight);
    ttlLight = 0;
    menuCursor = 0;
    menuParticles = 0;
    TEA_SoundMasterVol(127, 0);
    configGet();
    TeaMenuBGM(0);
    ttlMenuLoadParts(6);
    if (menu1p != 0) {
        SetAnimArc2((MenuArchive *)menu1p, 11, 1);
        SetAnimArc2((MenuArchive *)menu1p, 12, 1);
        SetAnimArc2((MenuArchive *)menu1p, 13, 1);
        SetAnimArc2((MenuArchive *)menu1p, 14, 1);
    }
    TEA_SetTimerInit();
    menumodeShop = 0;
    menumode = 0;
    menudispyesnoanm.state = 1;
    menudispyesnoanm.anim = 1;
    menutitleanm[0].mode = 0;
    menutitleanm[0].state = 2;
    menutitleanm[0].prev = 2;
    menutitleanm[9].mode = 0;
    menutitleanm[9].state = 0;
    menutitleanm[9].prev = 0;
    menutitleanm[1].mode = 0;
    menutitleanm[1].state = 2;
    menutitleanm[1].prev = 2;
    menudispwinstr[0] = 0;
    menutitleanm[1].mode = 1;
    menutitleanm[1].state = 3;
    menuanmend = 0;
    menuanmend = 0;
    menumode = 0;
    menutitleanm[0].state = 0;
    menutitleanm[9].mode = 1;
    menu_BlackInWhiteSet();
    while (menutitleanm[1].state != 2)
        menu_sDispStart();
    menumode = 1;
    menu_WhiteOutBlack();
    u8 voice[8] = { 0, 1, 2, 4, 13, 17, 22, 23 };
    TEA_VoiceOn(voice[(u8)VIGetRetraceCount() % 8], 17);
    start = OSGetTime() / (ZC_BUS_CLOCK / 4);
    while (1) {
        sPadAll();
        HSD_Rand();
        if (sPad1->field_63 != 0 || sPad2->field_63 != 0)
            break;
        menu_sDispStart();
        if (OSGetTime() / (ZC_BUS_CLOCK / 4) - start > 30) {
            TeaBgm(-1);
            if (menu1p != NULL)
                PurgeArc2(menu1p);
            menu1p = 0;
            return 2;
        }
    }
    SeRet();
    menuanmend = 0;
    menutitleanm[0].mode = 1;
    menutitleanm[0].state = 2;
    while (1) {
        if (menutitleanm[0].mode == 0)
            break;
        menu_sDispStart();
    }
    menutitleanm[0].mode = 0;
    menuanmend = 0;
    menutitleanm[9].mode = 1;
    menutitleanm[9].state = 0;
    while (1) {
        menu_sDispStart();
        if (menutitleanm[9].state == 2)
            break;
        if (menutitleanm[9].state == 0)
            menutitleanm[9].state = 1;
    }
    menudispwinstr[0] = 0;
    menuanmend = 0;
    menumode = 2;
    while (1) {
        if (menumode == 2) {
            r = menufncPushStartMain();
            if (r == 0) {
                while (1) {
                    r2 = menufncZoidBattleNewGameLoadGame();
                    GameMode.game_type = 4;
                    if (r2 == -1) {
                        menumode = 2;
                        break;
                    } else if (r2 == 0) {
                        GameMode.game_type = 4;
                        gametimestart = OSGetTime() / (ZC_BUS_CLOCK / 4);
                        IveSave[0].play_time = 0;
                        menumode = 6;
                        GameMode.map = 0;
                        IveSave[0].stage = 0;
                        IveSave[0].field_1C8C = 4;
                        r = menufncZoidMissionEmpireCountry();
                        if (r == -1)
                            continue;
                        ttlMenuSystemCardLoad();
                        menuZoidMission_NonSaveData_InitData();
                        GameMode.game_type = 4;
                        GameMode.win = 0;
                        GameMode.field_28 = 0;
                        GameMode.win = 0;
                        menumode = 9999;
                        ret = 101;
                        OSReport("GameStart 101\n");
                        break;
                    } else if (r2 == 1) {
                        GameMode.game_type = 4;
                        GameMode.win = 0;
                        GameMode.map = 0;
                        GameMode.field_28 = 12;
                        memcpy(&IveSaveFlagBak, &IveSaveFlag, sizeof(GameSaveRecord));
                        if (ttlMemCardChkStartNew() == 0) {
                            GameMode.game_type = 4;
                            menumode = 2;
                            memcpy(&IveSaveFlag, &IveSaveFlagBak, sizeof(GameSaveRecord));
                            continue;
                        }
                        if (ttlMenuBatSaveLoad(0) == 1) {
                            for (i = 0; i < 60; i++) {
                                HSD_StartRender(0);
                                HSD_EndRender();
                                debugmenudraw();
                                vsyncN++;
                            }
                            menudispyesnoflag = 0;
                            memcpy(&IveSave[0], &IveSave[2], sizeof(GameSaveRecord));
                            GameMode.map = IveSave[0].stage;
                            rdMapInfo(1, GameMode.map);
                            GameMode.field_28 = IveSave[0].map_no;
                            GameMode.game_type = IveSave[0].field_1C8C = 4;
                            GameMode.win = IveSave[0].field_1C8D = 1;
                            GameMode.field_2C = (s8)IveSave[0].country;
                            menuZoidBattleModeSingleTeam = IveSave[0].single_team = 0;
                            IveSave[0].field_15FA = -1;
                            IveSave[0].field_1602 = 57;
                            if (IveSave[0].field_1C87 == 0) {
                                do {
                                    r = menufncZoidMissionEmpireCountry();
                                } while (r == -1);
                                if ((s32)IveSave[0].country == 1)
                                    GameMode.map = IveSave[0].stage = 0;
                                else
                                    GameMode.map = IveSave[0].stage = 19;
                                rdMapInfo(1, GameMode.map);
                                menuZoidMission_EndSaveData_start();
                                GameMode.game_type = 4;
                                GameMode.win = 0;
                            }
                            OSReport("GameStart Mission stage=%d type=%d win=%d single=%d zoid=%d man=%d \n", IveSave[0].stage, IveSave[0].field_1C8C, IveSave[0].field_1C8D, (s8)IveSave[0].single_team, IveSave[0].field_15F4, IveSave[0].field_1600);
                            if (menu1p != NULL)
                                PurgeArc2(menu1p);
                            menu1p = 0;
                            GameMode.game_type = 4;
                            ret = 107;
                            return ret;
                        }
                        memcpy(&IveSaveFlag, &IveSaveFlagBak, sizeof(GameSaveRecord));
                        GameMode.game_type = 4;
                        menudispyesnoflag = 0;
                    }
                }
            } else if (r == 1) {
                menumode = 3;
            } else if (r == 2) {
                GameMode.field_08 = 0;
                menuZoidBattleModeSingleTeam = 1;
                ret = 300;
                menumode = 5;
            } else if (r == 3) {
                GameMode.field_08 = 1;
                menuZoidBattleModeSingleTeam = 1;
                ret = 600;
                menumode = 5;
            } else if (r == 4) {
                menufncZoid_ConfigMenu();
                memcpy(&IveSaveFlagBak, &IveSaveFlag, sizeof(GameSaveRecord));
                memcpy(&IveSave[3], &IveSaveFlag, sizeof(GameSaveRecord));
                memcpy(&IveSaveFlagBak, &IveSaveFlag, sizeof(GameSaveRecord));
                if (ttlMemCardChkStartNew() == 1) {
                    if (TEA_mcMsgYesNo(0, 0x57) != 0) {
                        if (ttlMenuSaveLoadexistenceDataStartNew0() == 1) {
                            memcpy(&IveSaveFlag, &IveSave[3], sizeof(GameSaveRecord));
                            ttlMenuSystemMemCardSave();
                        }
                    }
                }
                memcpy(&IveSaveFlag, &IveSaveFlagBak, sizeof(GameSaveRecord));
                configGet();
                TeaMenuBGM(0);
            }
        }
        if (menumode == 3) {
            r = menufncZoidBattleNewGameLoadGame();
            if (r == -1)
                menumode = 2;
            menuZoidBattleModeSingleTeam = 1;
            menuZoidBattleStage = -1;
            ret = 200;
            if (r == 0) {
                gametimestart = OSGetTime() / (ZC_BUS_CLOCK / 4);
                ttlMenuSystemCardLoad();
                menuZoidBattle_NonSaveData_InitData();
                GameMode.game_type = 1;
                GameMode.win = 0;
                IveSave[0].next_stage = 0;
                GameMode.map = 0;
                IveSave[0].field_15F4 = IveSave[0].owned_zoids[0];
                IveSave[0].zoid_slot = 0;
                IveSave[0].field_15FA = IveSave[0].owned_zoids[1];
                IveSave[0].partner_slot = 1;
                IveSave[0].field_1600 = 0;
                IveSave[0].field_1602 = 1;
                GameMode.field_2C = (s8)(IveSave[0].country = 0);
                GameMode.game_type = 1;
                GameMode.win = 0;
                GameMode.field_28 = 12;
                GameMode.map = 0;
                IveSave[0].stage = GameMode.map;
                IveSave[0].map_no = GameMode.field_28;
                IveSave[0].field_1C8C = GameMode.game_type;
                IveSave[0].field_1C8D = GameMode.win;
                IveSave[0].single_team = menuZoidBattleModeSingleTeam;
                IveSave[0].play_time = 0;
                break;
            } else if (r == 1) {
                memcpy(&IveSaveFlagBak, &IveSaveFlag, sizeof(GameSaveRecord));
                if (ttlMemCardChkStartNew() == 0) {
                    memcpy(&IveSaveFlag, &IveSaveFlagBak, sizeof(GameSaveRecord));
                    continue;
                }
                GameMode.game_type = 1;
                GameMode.win = 0;
                GameMode.map = 0;
                GameMode.field_28 = 12;
                if (ttlMenuBatSaveLoad(0) == 1) {
                    memcpy(&IveSave[0], &IveSave[2], sizeof(GameSaveRecord));
                    GameMode.map = IveSave[0].stage;
                    menuZoidBattleStage = IveSave[0].stage;
                    GameMode.field_28 = IveSave[0].map_no;
                    GameMode.game_type = IveSave[0].field_1C8C = 1;
                    GameMode.win = IveSave[0].field_1C8D = 1;
                    menuZoidBattleModeSingleTeam = IveSave[0].single_team;
                    GameMode.win = 1;
                    GameMode.field_24 = IveSave[0].field_1C89 % 3;
                    rdMapInfo(0, GameMode.field_24 + GameMode.map * 3);
                    if ((s32)(u8)IveSave[0].field_1C87 == 1)
                        ret = 222;
                    GameMode.field_2C = (menumode = menumode, 0);
                    menuZoidBattle_SaveData_AddData();
                    break;
                }
                memcpy(&IveSaveFlag, &IveSaveFlagBak, sizeof(GameSaveRecord));
                continue;
            }
        }
        if (menumode == 4) {
            r = menufncZoidBattleSingleTeamGame();
            if (r == -1)
                menumode = 3;
            ret = 200;
            if (r == 0)
                break;
            if (r == 1)
                break;
        }
        if (menumode == 5) {
            menuZoidBattleModeSingleTeam = 1;
            r = menufncZoidVSGame();
            if (r == -1)
                menumode = 2;
            if (r == 0) {
                GameMode.game_type = 2;
                sCamNN2 = 2;
                sCamNN = 2;
                menuZoidBattleModeSingleTeam = 1;
                break;
            } else if (r == 1) {
                GameMode.game_type = 2;
                sCamNN2 = 2;
                sCamNN = 2;
                menuZoidBattleModeSingleTeam = 0;
                break;
            }
        }
        if (menumode == 9999)
            break;
    }
    menu_BlackInWhite();
    menumode = 0;
    menu_WhiteOutBlack();
    menuanmend = 0;
    GXColor black;
    black = (GXColor){ 0, 0, 0, 0 };
    HSD_VIData.bg_color = black;
    TeaBgm(-1);
    if (menu1p != NULL)
        PurgeArc2(menu1p);
    menu1p = 0;
    dspLoadF = 1;
    return ret;
}
#undef lit_8929
#define lit_8929 "GameStart 101\n"
#undef lit_8930
#define lit_8930 "GameStart Mission stage=%d type=%d win=%d single=%d zoid=%d man=%d \n"

s16 menufncPushStartMain(void)
{
    s32 unused2;
    s16 k = 2;
    s16 i = 0;
    unused2 = 0;
    register s16 n;
    n = 0;
    register s32 z = 0;
    s32 ret = 0;
    void *obj = 0;
    f32 f31 = 0.0f;
    f32 f28 = 0.0625f;
    f32 f30 = 0.003f;
    f32 f29 = 0.0f;
    s16 unused0 = 0;
    s32 y = 0;
    s32 unused1 = 0;
    s16 msg[6] = {0, 1, 2, 0x74, 3, 0};

    (void)unused2;
    menu1p == 0;
    y = 1;
    obj = searchTObjN(GetChild(((MenuArchive *)menu1p)->joints[k], 0, -1, -1, -1, -1), &y);
    n = 2;
    menumode = 2;
    menutitleanm[n].mode = 0;
    menutitleanm[n].state = 0;
    menutitleanm[n].prev = 2;
    menufarmcl[n] = 1;
    menufarmsl[n] = 1;
    menufarmst[n] = 0;
    menufarmmh[n] = 5;
    menufarmmn[n] = 5;
    f31 = f28 * (f32)menufarmcl[n];
    texScroll(obj, 0.0f, f31, 0.0f);
    menu_sDispStart();
    texScroll(obj, 0.0f, f31, 0.0f);
    menu_sDispStart();
    texScroll(obj, 0.0f, f31, 0.0f);
    texScroll(obj, 0.0f, f31, 0.0f);
    menu_sDispStart();
    menu_sDispStart();
    menu_sDispStart();
    for (;;) {
        sPadAll();
        menufarmcl[menumode] = (u16)TEA_menufnc12p(&menufarmsl[menumode], &menufarmst[menumode], menufarmmn[menumode], menufarmmh[menumode]);
        strcpy(menudispwinstr, GetMenuMsgAdr(msg[menufarmcl[menumode]]));
        if (sPad1->field_5E || sPad2->field_5E)
            SeCancel();
        if (sPad1->pressed_a || sPad2->pressed_a || sPad1->field_63 || sPad2->field_63) {
            if (sPad2->pressed_a || sPad2->field_63) {
                if (menufarmcl[menumode] != 2 && menufarmcl[menumode] != 3)
                    continue;
            }
            if (menufarmcl[menumode] == 0)
                break;
            if (menufarmcl[menumode] == 1)
                break;
            if (menufarmcl[menumode] == 2)
                break;
            if (menufarmcl[menumode] == 3)
                break;
            if (menufarmcl[menumode] == 4)
                break;
        }
        if (sPad1->field_4F || sPad1->field_53 || sPad2->field_4F || sPad2->field_53) {
            SeSelectB();
            f31 = f28 * (f32)menufarmcl[menumode];
            i = 0;
            do {
                f29 = f31 + (19.0f * f30 - (f32)i * f30);
                texScroll(obj, 0.0f, f29, 0.0f);
                menu_sDispStart();
                i++;
            } while (i < 19);
            texScroll(obj, 0.0f, f31, 0.0f);
            menu_sDispStart();
        }
        if (sPad1->field_50 || sPad1->field_54 || sPad2->field_50 || sPad2->field_54) {
            SeSelectB();
            i = 0;
            do {
                texScroll(obj, 0.0f, f31 + (f32)i * f30, 0.0f);
                menu_sDispStart();
                i++;
            } while (i < 19);
            f31 = f28 * (f32)menufarmcl[menumode];
            texScroll(obj, 0.0f, f31, 0.0f);
            menu_sDispStart();
        }
        menu_sDispStart();
    }
    SeRet();
    if (menufarmcl[menumode] == 1 || menufarmcl[menumode] == 2)
        menutitleanm[menumode].state = 2;
    else
        menutitleanm[menumode].state = 3;
    menutitleanm[menumode].state = 2;
    menutitleanm[menumode].mode = 1;
    menuanmend = 0;
    while (menutitleanm[menumode].mode != 3)
        menu_sDispStart();
    ret = menufarmcl[menumode];
    OSReport("menumain end\n");
    return ret;
}
#undef lit_8997
#define lit_8997 "menumain end\n"

s16 menufncZoidBattleNewGameLoadGame(void)
{
#ifdef ZOIDS_PORT64
    return menufncZoidBattleNewGameLoadGame_vs3();
#endif
    s16 p0 = 0;
    s16 p1 = 0;
    s16 p2 = 0;
    s32 z4 = 0;
    s32 dead = 0;
    f32 delay = 0.003f;
    f32 spd = 0.0f;
    f32 kf = 0.0625f;
    s16 jn = 3;
    s32 dead1;
    s16 sel;
    void *obj;
    s32 dead2;

    (menu1p == NULL);
    dead2 = 0;
    sel = 0;
    dead1 = 0;
    obj = 0;
    z4 = 0;
    dead2 = -1;
    dead1 = 0;
    obj = searchTObjN(GetChild(((MenuArchive *)menu1p)->joints[jn], dead1, -1, -1, -1, dead2), &z4);
    spd = 0.0f;
    texScroll(obj, 0.0f, spd, 0.0f);
    menumode = 3;
    menutitleanm[menumode].mode = 1;
    menutitleanm[menumode].state = 0;
    menutitleanm[menumode].prev = 2;
    menufarmcl[menumode] = 0;
    menufarmsl[menumode] = 0;
    menufarmst[menumode] = 0;
    menufarmmh[menumode] = 2;
    menufarmmn[menumode] = 2;
    menuanmend = 0;
    while (1) {
        sPadAll();
        menufarmcl[menumode] = TEA_menufnc(&menufarmsl[menumode], &menufarmst[menumode], menufarmmn[menumode], menufarmmh[menumode]);
        strcpy(menudispwinstr, GetMenuMsgAdr(menufarmcl[menumode] + 6));
        if (menuanmend == 1) {
            if (menutitleanm[menumode].state == 0) {
                menutitleanm[menumode].state = 1;
            }
            menuanmend = 0;
        }
        if (sPad1->field_5E || sPad2->field_5E) {
            SeCancel();
            spd = 0.0f;
            texScroll(obj, 0.0f, spd, 0.0f);
            return -1;
        }
        if (sPad1->pressed_a || sPad2->pressed_a) {
            break;
        }
        if (sPad1->field_4F || sPad1->field_53 || sPad2->field_4F || sPad2->field_53) {
            SeSelectB();
            if (menufarmcl[menumode] == 0) {
                spd = 0.0f;
                texScroll(obj, 0.0f, spd, 0.0f);
            }
        }
        if (sPad1->field_50 || sPad1->field_54 || sPad2->field_50 || sPad2->field_54) {
            SeSelectB();
            if (menufarmcl[menumode] == 1) {
                spd = kf;
                texScroll(obj, 0.0f, spd, 0.0f);
            }
        }
        menu_sDispStart();
    }
    SeRet();
    sel = menufarmcl[menumode];
    return sel;
}

s16 menufncZoidMissionEmpireCountry(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return menufncZoidMissionEmpireCountry_vs3();
#endif
    s16 p0 = 0;
    s16 p1 = 0;
    s16 p2 = 0;
    s32 z4 = 0;
    s32 dead = 0;
    f32 delay = 0.003f;
    f32 spd = 0.0f;
    f32 kf = 0.0625f;
    s16 jn = 6;
    s32 dead1;
    s32 sel;
    void *obj;
    s32 dead2;

    (menu1p == NULL);
    dead2 = 0;
    sel = 0;
    dead1 = 0;
    obj = 0;
    z4 = 0;
    dead2 = -1;
    dead1 = 0;
    obj = searchTObjN(GetChild(((MenuArchive *)menu1p)->joints[jn], dead1, -1, -1, -1, dead2), &z4);
    spd = 0.0f;
    texScroll(obj, 0.0f, spd, 0.0f);
    menumode = 6;
    menutitleanm[menumode].mode = 1;
    menutitleanm[menumode].state = 0;
    menutitleanm[menumode].prev = 2;
    menufarmcl[menumode] = 0;
    menufarmsl[menumode] = 0;
    menufarmst[menumode] = 0;
    menufarmmh[menumode] = 2;
    menufarmmn[menumode] = 2;
    menuanmend = 0;
    while (1) {
        sPadAll();
        menufarmcl[menumode] = TEA_menufnc(&menufarmsl[menumode], &menufarmst[menumode], menufarmmn[menumode], menufarmmh[menumode]);
        strcpy(menudispwinstr, GetMenuMsgAdr(menufarmcl[menumode] + 8));
        if (menuanmend == 1) {
            if (menutitleanm[menumode].state == 0) {
                menutitleanm[menumode].state = 1;
            }
            menuanmend = 0;
        }
        if (sPad1->field_5E || sPad2->field_5E) {
            SeCancel();
            spd = 0.0f;
            texScroll(obj, 0.0f, spd, 0.0f);
            return -1;
        }
        if (sPad1->pressed_a || sPad2->pressed_a) {
            break;
        }
        if (sPad1->field_4F || sPad1->field_53 || sPad2->field_4F || sPad2->field_53) {
            SeSelectB();
            if (menufarmcl[menumode] == 0) {
                spd = 0.0f;
                texScroll(obj, 0.0f, spd, 0.0f);
            }
        }
        if (sPad1->field_50 || sPad1->field_54 || sPad2->field_50 || sPad2->field_54) {
            SeSelectB();
            if (menufarmcl[menumode] == 1) {
                spd = kf;
                texScroll(obj, 0.0f, spd, 0.0f);
            }
        }
        menu_sDispStart();
    }
    SeRet();
    sel = menufarmcl[menumode];
    if (sel == 0) {
        GameMode.field_2C = (s8)(IveSave[0].country = 1);
        GameMode.map = (s8)(IveSave[0].stage = 0);
    }
    if (sel == 1) {
        GameMode.field_2C = (s8)(IveSave[0].country = 2);
        GameMode.map = (s8)(IveSave[0].stage = 19);
    }
    return sel;
}

s16 menufncZoidBattleSingleTeamGame(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return menufncZoidBattleSingleTeamGame_vs3();
#endif
    s16 p0 = 0;
    s16 p1 = 0;
    s16 p2 = 0;
    s32 z4 = 0;
    s32 dead = 0;
    f32 delay = 0.003f;
    f32 spd = 0.0f;
    f32 kf = 0.0625f;
    s16 jn = 4;
    s32 dead1;
    s32 sel;
    void *obj;
    s32 dead2;

    (menu1p == NULL);
    dead2 = 0;
    sel = 0;
    dead1 = 0;
    obj = 0;
    z4 = 0;
    dead2 = -1;
    dead1 = 0;
    obj = searchTObjN(GetChild(((MenuArchive *)menu1p)->joints[jn], dead1, -1, -1, -1, dead2), &z4);
    spd = 0.0f;
    menumode = 4;
    texScroll(obj, 0.0f, spd, 0.0f);
    menutitleanm[menumode].mode = 1;
    menutitleanm[menumode].state = 0;
    menutitleanm[menumode].prev = 2;
    menufarmcl[menumode] = 0;
    menufarmsl[menumode] = 0;
    menufarmst[menumode] = 0;
    menufarmmh[menumode] = 2;
    menufarmmn[menumode] = 2;
    menuanmend = 0;
    while (1) {
        sPadAll();
        menufarmcl[menumode] = TEA_menufnc(&menufarmsl[menumode], &menufarmst[menumode], menufarmmn[menumode], menufarmmh[menumode]);
        if (menuanmend == 1) {
            if (menutitleanm[menumode].state == 0) {
                menutitleanm[menumode].state = 1;
            }
            menuanmend = 0;
        }
        if (sPad1->field_5E || sPad2->field_5E) {
            SeCancel();
            spd = 0.0f;
            texScroll(obj, 0.0f, spd, 0.0f);
            return -1;
        }
        if (sPad1->pressed_a || sPad2->pressed_a) {
            (void)sel;
            break;
        }
        if (sPad1->field_4F || sPad1->field_53 || sPad2->field_4F || sPad2->field_53) {
            SeSelectB();
            if (menufarmcl[menumode] == 0) {
                spd = 0.0f;
                texScroll(obj, 0.0f, spd, 0.0f);
            }
        }
        if (sPad1->field_50 || sPad1->field_54 || sPad2->field_50 || sPad2->field_54) {
            SeSelectB();
            if (menufarmcl[menumode] == 1) {
                spd = kf;
                texScroll(obj, 0.0f, spd, 0.0f);
            }
        }
        menu_sDispStart();
    }
    SeRet();
    sel = menufarmcl[menumode];
    menuZoidBattleModeSingleTeam = sel;
    return sel;
}

s16 menufncZoidVSGame(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return menufncZoidVSGame_vs3();
#endif
    s16 p0 = 0;
    s16 p1 = 0;
    s16 p2 = 0;
    s32 z4 = 0;
    s32 dead = 0;
    f32 delay = 0.003f;
    s16 arr[6] = {12, 13, 14, 0, 0, 0};
    f32 spd = 0.0f;
    f32 kf = 0.0625f;
    s16 jn;
    s32 dead1;
    s32 sel;
    void *obj;
    s32 dead2;

    dead2 = 0;
    jn = 5;
    dead1 = 0;
    sel = 0;
    obj = 0;
    if (menu1p == NULL) {
        OSReport("menu1p\n");
    }
    OSReport("menu VS\n");
    z4 = 0;
    dead2 = -1;
    dead1 = 0;
    obj = searchTObjN(GetChild(((MenuArchive *)menu1p)->joints[jn], 0, -1, -1, -1, -1), &z4);
    spd = 0.0f;
    menumode = jn;
    texScroll(obj, 0.0f, spd, 0.0f);
    menutitleanm[menumode].mode = 1;
    menutitleanm[menumode].state = 0;
    menutitleanm[menumode].prev = 2;
    menufarmcl[menumode] = 0;
    menufarmsl[menumode] = 0;
    menufarmst[menumode] = 0;
    menufarmmh[menumode] = 2;
    menufarmmn[menumode] = 2;
    menuanmend = 0;
    menu_sDispStart();
    while (1) {
        sPadAll();
        menufarmcl[menumode] = TEA_menufnc(&menufarmsl[menumode], &menufarmst[menumode], menufarmmn[menumode], menufarmmh[menumode]);
        strcpy(menudispwinstr, GetMenuMsgAdr(menufarmcl[menumode] + 0x72));
        if (menuanmend == 1) {
            if (menutitleanm[menumode].state == 0) {
                menutitleanm[menumode].state = 1;
            }
            menuanmend = 0;
        }
        if (sPad1->field_5E || sPad2->field_5E) {
            SeCancel();
            texScroll(obj, 0.0f, spd = 0.0f, 0.0f);
            return -1;
        }
        if (sPad1->pressed_a || sPad2->pressed_a) {
            (void)jn;
            break;
        }
        if (sPad1->field_4F || sPad1->field_53 || sPad2->field_4F || sPad2->field_53) {
            SeSelectB();
            if (menufarmcl[menumode] == 0) {
                texScroll(obj, 0.0f, spd = 0.0f, 0.0f);
            }
        }
        if (sPad1->field_50 || sPad1->field_54 || sPad2->field_50 || sPad2->field_54) {
            SeSelectB();
            if (menufarmcl[menumode] == 1) {
                spd = kf;
                texScroll(obj, 0.0f, spd, 0.0f);
            }
        }
        menu_sDispStart();
    }
    SeRet();
    sel = menufarmcl[menumode];
    GameMode.win = 0;
    if (sel == 0) {
        GameMode.game_type = 2;
        sCamNN2 = 2;
        sCamNN = 2;
        menuZoidBattleModeSingleTeam = 1;
    } else {
        GameMode.game_type = 3;
        sCamNN2 = 2;
        sCamNN = 1;
        menuZoidBattleModeSingleTeam = 0;
    }
    ttlMenuSystemCardLoad();
    return sel;
}
#undef lit_9141
#define lit_9141 "menu1p\n"
#undef lit_9142
#define lit_9142 "menu VS\n"

}
