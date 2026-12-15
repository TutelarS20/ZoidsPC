#include "../../port/src/port_menu_scope.h"
extern "C" {
#include "ttl_main_boot_internal.h"

MenuArchive *menuvs4, *menuvs4a, *menuvs4b, *menuvs4c, *menuvs4d, *menuvs4e;

#pragma force_active on
#ifdef ZOIDS_PORT64
extern "C++" { namespace ttl_vs3 {
Mtx dspMtx;
} }
#else
static Mtx dspMtx;
#endif
#ifdef ZOIDS_PORT64
/* port64: typed versions of the blobs below (they hold 32-bit addresses:
   0x8012B368 = infinite_light_pos_wobjdesc, 0x802F152C = shininess) */
static P64WObjDesc infinite_light_pos_wobjdesc = { 0, { 0.0f, 1000.0f, 1000.0f }, 0 };
P64LightDesc infinite_light = { 0, 0, 0x000D, 0x0000, { 0xFF, 0xFF, 0xFF, 0xFF },
                                       &infinite_light_pos_wobjdesc, 0, &shininess };
typedef struct P64MenuStr { const char *text; s32 kind; s32 id; s32 pad; } P64MenuStr;
static P64MenuStr menustrMain_763[7] = {
    { "STORY MODE", 2, 100, 0 }, { "ZOIDS BATTLE MODE", 2, 200, 0 }, { "MISSION REPLAY MODE", 2, 300, 0 },
    { "ZOIDS MUSEUM MODE", 2, 400, 0 }, { "OPTION MODE", 2, 500, 0 }, { "Zoid\x90\xdd\x92\xe8", 2, 9000, 0 },
    { 0, 0, 0, 0 },
};
static P64MenuStr menustrMain_794[3] = {
    { "\x8b\xa4\x98" "a\x8d\x91\x8cR", 2, 103, 0 }, { "\x92\xe9\x8d\x91\x8cR", 2, 104, 0 }, { 0, 0, 0, 0 },
};
#else
static u32 infinite_light_pos_wobjdesc[5] = {
    0x00000000, 0x00000000, 0x447A0000, 0x447A0000, 0x00000000,
};
static u32 infinite_light[7] = {
    0x00000000, 0x00000000, 0x000D0000, 0xFFFFFFFF, 0x8012B368, 0x00000000, 0x802F152C,
};
static u32 menustrMain_763[28] = {
    0x8011D590, 0x00000002, 0x00000064, 0x00000000, 0x8011D59C, 0x00000002, 0x000000C8, 0x00000000, 
    0x8011D5B0, 0x00000002, 0x0000012C, 0x00000000, 0x8011D5C4, 0x00000002, 0x00000190, 0x00000000, 
    0x8011D5D8, 0x00000002, 0x000001F4, 0x00000000, 0x8011D5E4, 0x00000002, 0x00002328, 0x00000000, 
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 
};
static u32 menustrMain_794[12] = {
    0x8011D658, 0x00000002, 0x00000067, 0x00000000, 0x802F35D4, 0x00000002, 0x00000068, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000,
};
#endif
#pragma force_active off
void ttlMain_MissionFlagChkSet(void)
{
    if (GameMode.win == 2) {
        if ((s32)IveSave[0].country == 1)
            IveSaveFlag.system_flags[1] = 1;
        if ((s32)IveSave[0].country == 2)
            IveSaveFlag.system_flags[2] = 1;
        if ((s32)IveSaveFlag.system_flags[1] == 1 && (s32)IveSaveFlag.system_flags[2] == 1)
            IveSaveFlag.system_flags[3] = 1;
        if ((s32)IveSaveFlag.system_flags[3] == 1 && (s32)IveSaveFlag.system_flags[0] == 1)
            IveSaveFlag.system_flags[8] = 1;
    }
}

void ttlMain_BattleFlagChkSet(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ttlMain_BattleFlagChkSet_vs3(); return; }
#endif
    if (GameMode.win == 2) {
        if (GameMode.map >= 11)
            IveSaveFlag.system_flags[0] = 1;
        if ((s32)IveSaveFlag.system_flags[3] == 1 && (s32)IveSaveFlag.system_flags[0] == 1)
            IveSaveFlag.system_flags[8] = 1;
        batFlag();
    }
}

#ifdef ZOIDS_PORT64
/* ---- Zoids VS III (port_game == VS3) ---- */
#endif

void ttlMain(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) {
        ttlMain_vs3();
        return;
    }
#endif
    s32 unused = 0;
    char *movie[6] = { "movie/TomyLogo.THP", "movie/zoid_vs.thp", "", "", "thpdemo/rebirth.thp", "" };
    s8 first = 1;
    s32 i = 0;
    s32 played = 0;
    register s32 menu = 0;

    menudispyesnoflag = 0;
    PSMTXTrans(dspMtx, 0.0f, 0.0f, 0.0f);
    if (ttlLight == NULL)
        ttlLight = HSD_LObjLoadDesc(&infinite_light);
    HSD_VISetBlack(0);
    OSReport("GameStart01\n");
    played = 0;
    if (GameMode.game_type == 4) {
        OSReport("mission --");
        if (GameMode.win == 1) {
            OSReport("1 ");
            menu = 107;
            OSReport("GameStartMis 107\n");
        }
        if (GameMode.win == 2) {
            OSReport("Youre Win\n");
            memcopy(&IveSave[0], &IveSave[4], sizeof(GameSaveRecord));
            if (GameMode.map >= 100) {
                OSReport("after epilogue ---");
                GameMode.map = 0;
                ttlMain_MissionFlagChkSet();
                menuSetTitle(0);
                menuSetTitleButton(13);
                ttlMenuLoadSaveLoad();
                (void)(sPad1->pressed_a, 0);
                menudispyesnoflag = 1;
                (void)(sPad1->pressed_a, 0);
                menudispyesnopoint = menu = 1;
                (void)(sPad1->pressed_a, 0);
                do {
                    sPadAll();
                    menudispyesnopoint = menuYesNo(menudispyesnopoint, "", GetMenuMsgAdr(0x4d));
                    menu_sDispStartYesNo();
                } while (sPad1->pressed_a == 0);
                menu = menudispyesnopoint;
                menudispyesnoflag = 0;
                if (menu == 1) {
                    IveSave[0].field_1C87 = 0;
                    IveSave[0].stage = 0;
                    IveSave[0].field_1C8D = (u8)(menu = 0);
                    (void)(sPad1->pressed_a, 0); (void)(sPad1->pressed_a, 0); GameMode.map = menu = 0;
                    memcpy(&IveSaveFlagBak, &IveSaveFlag, sizeof(GameSaveRecord));
                    memcpy(&IveSave[3], &IveSaveFlag, sizeof(GameSaveRecord));
                    if (ttlMemCardChkStartNew() != 0) {
                        ttlMain_MissionFlagChkSet();
                        ttlMenuSystemMemCardSave();
                        ttlMemCardChkStartNew();
                    }
                }
                EndeFin();
                OSReport("save end \n");
                ttlMenuPurgeSaveLoad();
                menudispyesnoflag = 0;
                GameMode.win = 0;
#ifdef ZOIDS_PORT64
                menu = 8;
#else
                menu = 0;
#endif
            } else {
                GameMode.map++;
                IveSave[0].next_stage++;
                IveSave[0].stage++;
                menuZoidBattleModeSingleTeam = IveSave[0].single_team;
                menu = 101;
                OSReport("GameStartMis Win Next %d\n", IveSave[0].next_stage);
            }
        }
        if (GameMode.win == 3) {
            memcopy(&IveSave[0], &IveSave[4], sizeof(GameSaveRecord));
            GameMode.map = IveSave[0].stage;
            menu = 107;
            menuZoidBattleModeSingleTeam = IveSave[0].single_team;
            OSReport("GameStartMis loss Continue stage=%d\n", IveSave[0].next_stage);
        }
    }
    if (GameMode.game_type == 1) {
        if (GameMode.win == 1)
            menu = 230;
        if (GameMode.win == 2) {
            memcopy(&IveSave[0], &IveSave[4], sizeof(GameSaveRecord));
            IveSave[0].money = IveSave[0].money + GameMode.bp_earned;
            IveSave[4].money += GameMode.bp_earned;
            menu = 230;
            IveSave[0].play_time = IveSave[0].play_time + GameMode.gametime;
            IveSave[4].play_time += GameMode.gametime;
            ttlMain_BattleFlagChkSet();
            if (GameMode.map >= 11) {
                OSReport("Youre Win 12\x96\xca\n");
                OSReport("save load icon\n");
                OSReport("addHuman\n");
                ttlMenuLoadSaveLoad();
                menudispyesnoflag = 1;
                menudispyesnopoint = 1;
                menuSetTitle(2);
                menuSetTitleButton(12);
                do {
                    sPadAll();
                    menudispyesnopoint = menuYesNo(menudispyesnopoint, "", GetMenuMsgAdr(0x4d));
                    menu_sDispStartYesNo();
                } while (sPad1->pressed_a == 0);
                menudispyesnoflag = 0;
                if (menudispyesnopoint == 1) {
                    ttlMain_BattleFlagChkSet();
                    memcpy(&IveSaveFlagBak, &IveSaveFlag, sizeof(GameSaveRecord));
                    OSReport("END GAME save system end \n");
                    menuSetTitle(2);
                    menuSetTitleButton(11);
                    do {
                        if (ttlMemCardChkStartNew() == 0)
                            break;
                        ttlMain_BattleFlagChkSet();
                        ttlMenuSystemMemCardSave();
                        IveSave[0].field_1C87 = 0;
                        IveSave[0].stage = 0;
                        IveSave[0].field_1C89 = 0;
                        IveSave[0].map_no = menu_BatMapData[0].map;
                        IveSave[0].field_1C8D = 0;
                        IveSave[0].next_stage = 0;
                        GameMode.map = 0;
                        if (ttlMenuBatSaveLoad(1) == 1) {
                            flag_saveok;
                            break;
                        }
                    } while (flag_saveok != 1);
                }
                EndeFin();
                OSReport("save end \n");
                ttlMenuPurgeSaveLoad();
                menudispyesnoflag = 0;
                GameMode.win = 0;
#ifdef ZOIDS_PORT64
                menu = 8;
#else
                menu = 0;
#endif
            }
#ifdef ZOIDS_PORT64
            if (menu != 8)
#endif
            {
                GameMode.map++;
                IveSave[0].next_stage = IveSave[0].stage = GameMode.map;
                menuZoidBattleModeSingleTeam = IveSave[0].single_team;
                OSReport("GameStart Win Next %d time=%d bp=%d\n", IveSave[0].next_stage, IveSave[0].play_time, IveSave[0].money);
            }
        }
        if (GameMode.win == 3) {
            memcopy(&IveSave[0], &IveSave[4], sizeof(GameSaveRecord));
            IveSave[0].play_time = IveSave[0].play_time + GameMode.gametime;
            menu = 230;
            menuZoidBattleModeSingleTeam = IveSave[0].single_team;
            OSReport("GameStart loss Continue stage=%d\n", IveSave[0].next_stage);
        }
    }
    if (GameMode.game_type == 2 || GameMode.game_type == 3) {
        if (GameMode.win != 0) {
            memcopy(&IveSave[0], &IveSave[4], sizeof(GameSaveRecord));
            memcopy(&IveSave[1], &IveSave[5], sizeof(GameSaveRecord));
            if (GameMode.field_08 == 0)
                menu = 306;
            else
                menu = 606;
            sCamNN2 = 2;
            sCamNN = 2;
            menuZoidBattleModeSingleTeam = IveSave[0].single_team;
        } else {
            menuZoidBattleModeSingleTeam = IveSave[0].single_team = 1;
        }
    }
    OSReport("GameStart02\n");
    for (;;) {
        if (IveSave[0].money > 999999999)
            IveSave[0].money = 999999999;
        debug11();
        OSReport("menu=%d type=%d win=%d ", menu, GameMode.game_type, GameMode.win);
        switch (menu) {
        case 0:
            menudispyesnoanm.anim = 1;
            menudispyesnoanm.state = 1;
            if (GameMode.field_38 == 0) {
                menusaveloadslot = 0;
                if (ttlMemCardChkStartNew() != 0) {
                    if (IveSaveFlag.system_flags[49] == 0) {
                        IveSaveFlag.system_flags[49] = (s8)TEA_mcFileOldFileExist(0);
                        if ((s32)IveSaveFlag.system_flags[49] == 1)
                            ttlMenuSystemMemCardSave();
                    }
                } else {
                    for (i = 0; i < 30; i++) {
                        HSD_AudioSFXKeyOffAll();
                        VIWaitForRetrace();
                    }
                }
                menu = 3;
                break;
            }
            if (GameMode.field_38 == 1) {
                menu = 8;
                break;
            }
            ttlMemCardChkStartNew();
            menu = 8;
            break;
        case 1:
            menu = 8;
            break;
        case 2:
            if (played == 0) {
                ttlMovie(movie[1], 1);
                played = 1;
                menu = 8;
            } else {
                GameMode.game_type = 9;
                menu = 9999;
                played = 0;
            }
            break;
        case 3:
            HSD_AudioSFXKeyOffAll();
            ttlMovie(movie[0], 0);
            for (i = 0; i < 10; i++) {
                HSD_AudioSFXKeyOffAll();
                VIWaitForRetrace();
            }
            HSD_AudioSFXKeyOffAll();
            menu = 2;
            break;
        case 5:
            HSD_AudioSFXKeyOffAll();
            ttlMovie(movie[4], 1);
            menu = 1;
            break;
        case 8:
#ifdef ZOIDS_PORT64
            GameMode.game_type = 0;
            GameMode.win = 0;
#endif
            gRefresh();
            menu = menufncPushStart();
            break;
        case 10:
            (void)(GameMode.win, 0);
            menu = menufncMainMenu();
            break;
        case 100:
            menu = menufncStoryMode01();
            OSReport("Mission DEMO \x8fI\x97\xb9 \n");
            (void)(sPad1->pressed_a, 0);
            if ((s32)IveSave[0].stage == 100) {
                GameMode.map = 100;
                GameZoid[0].type = IveSave[0].owned_zoids[IveSave[0].zoid_slot];
                OSReport("Mission DEMO 100 %s\n", Tea_zoiddat[GameZoid[0].type].name);
                menu = 9999;
                break;
            }
            GameMode.map = IveSave[0].stage;
            break;
        case 101:
            menufncStoryMode01();
            OSReport("Mission DEMOb \x8fI\x97\xb9 \n");
            if ((s32)IveSave[0].stage == 100) {
                GameZoid[0].type = IveSave[0].owned_zoids[IveSave[0].zoid_slot];
                OSReport("Mission DEMO 100 %s\n", Tea_zoiddat[GameZoid[0].type].name);
                GameMode.map = 100;
                menu = 9999;
                break;
            }
            GameMode.map = IveSave[0].stage;
            (void)(menu * 3);
            menu = -menu;
            menu = (s32)(sptr)&GameMode;
            menufncZoidBattle02Hokyu();
            ttlMenu_sDispMissionHokyu();
            ttlMenuLoadZoid();
        case 104:
            menu = menufncMission_Menu();
            break;
        case 105:
            (void)(sPad1->pressed_a, 0);
            (void)(sPad1->pressed_a, 0);
            (void)(sPad1->pressed_a, 0);
            menu = menufncZoidMission_MenuEntry();
            break;
        case 107:
            OSReport("Mission DATA Load Start\n");
            OSReport("Mission DATA Load Start\n");
            OSReport("Mission DATA Load Start\n");
            OSReport("Mission DATA Load Start\n");
            OSReport("Mission DATA Load Start\n");
            OSReport("Mission DATA Load Start\n");
            OSReport("Mission DATA Load Start\n");
            OSReport("Mission DATA Load Start\n");
            OSReport("Mission DATA Load Start\n");
            OSReport("Mission DATA Load Start\n");
            OSReport("Mission DATA Load Start\n");
            OSReport("Mission DATA Load Start\n");
            menufncZoidBattle02();
            OSReport("Mission DATA Load End\n");
            OSReport("Mission DATA Load End\n");
            OSReport("Mission DATA Load End\n");
            OSReport("Mission DATA Load End\n");
            OSReport("Mission DATA Load End\n");
            OSReport("Mission DATA Load End\n");
            (void)(sPad1->pressed_a, 0);
            menu = menufncMission_Menu();
            break;
        case 200:
            menu = GameMode.win;
            menufncZoidBattle01Human();
            menu = 220;
            break;
        case 204:
            menu = menufncZoidBattle_BattleMenu();
            break;
        case 205:
            menu = menufncZoidBattle_BattleMenuEntry();
            break;
        case 220:
            menu = menufncZoidBattle_HumanBattleMenuEntry();
            break;
        case 221:
            TeaMenuBGM(8);
            IveSave[0].next_stage = IveSave[0].stage;
            menuZoidBattleSetStage_fromnowstage();
            ttlMenu_sDispBattleNextYokok();
        case 222:
            menufncZoidBattle02();
            menu = 204;
            break;
        case 230:
            menu = 221;
            break;
        case 210:
        case 310:
            menu = menufncZoidBattleEnd();
            break;
        case 300:
            menuZoidVS_NonSaveData_InitData(0);
            menuZoidVS_NonSaveData_InitData(1);
            menufncZoidVs01();
            menu = 304;
            break;
        case 304:
            menu = menufncZoidVsMenu();
            break;
        case 305:
            menu = menufncZoidVsMenuEntry();
            break;
        case 306:
            menufncZoidVs01();
            menu = 304;
            break;
        case 400:
            menu = 10;
            break;
        case 500:
            ttlMenuOption();
            menu = 10;
            break;
        case 600:
            menuZoidFist_NonSaveData_InitData(0);
            menuZoidFist_NonSaveData_InitData(1);
            menufncZoidVs01();
            menu = 604;
            break;
        case 604:
            menu = menufncZoidVsFistMenu();
            break;
        case 605:
            menu = menufncZoidVsMenuEntry();
            menu = 604;
            break;
        case 606:
            menufncZoidVs01();
            menu = 604;
            break;
        case 9000:
            testbitsetmenu_zoid();
            menu = 10;
            break;
        case 9999:
            TeaBgm(-1);
            if (ttlLight != NULL)
                HSD_LObjRemoveAll(ttlLight);
            ttlLight = 0;
            memcopy(&IveSave[4], &IveSave[0], sizeof(GameSaveRecord));
            ttlMenuAllPurge();
            dspLoadF = 1;
            return;
        case 106:
        default:
            menu = 1;
            break;
        }
    }
}
#undef lit_572
#define lit_572 "movie/TomyLogo.THP"
#undef lit_573
#define lit_573 "movie/zoid_vs.thp"
#undef lit_575
#define lit_575 "thpdemo/rebirth.thp"
#undef lit_722
#define lit_722 "GameStart01\n"
#undef lit_723
#define lit_723 "mission --"
#undef lit_724
#define lit_724 "1 "
#undef lit_725
#define lit_725 "GameStartMis 107\n"
#undef lit_726
#define lit_726 "Youre Win\n"
#undef lit_727
#define lit_727 "after epilogue ---"
#undef lit_728
#define lit_728 "save end \n"
#undef lit_729
#define lit_729 "GameStartMis Win Next %d\n"
#undef lit_730
#define lit_730 "GameStartMis loss Continue stage=%d\n"
#undef lit_731
#define lit_731 "Youre Win 12\x96\xca\n"
#undef lit_732
#define lit_732 "save load icon\n"
#undef lit_733
#define lit_733 "addHuman\n"
#undef lit_734
#define lit_734 "END GAME save system end \n"
#undef lit_735
#define lit_735 "GameStart Win Next %d time=%d bp=%d\n"
#undef lit_736
#define lit_736 "GameStart loss Continue stage=%d\n"
#undef lit_737
#define lit_737 "GameStart02\n"
#undef lit_738
#define lit_738 "menu=%d type=%d win=%d "
#undef lit_739
#define lit_739 "Mission DEMO \x8fI\x97\xb9 \n"
#undef lit_740
#define lit_740 "Mission DEMO 100 %s\n"
#undef lit_741
#define lit_741 "Mission DEMOb \x8fI\x97\xb9 \n"
#undef lit_742
#define lit_742 "Mission DATA Load Start\n"
#undef lit_743
#define lit_743 "Mission DATA Load End\n"

void ttlMovie(char *path, s32 skip)
{
    s32 i;

    if (ttlLight != NULL)
        HSD_LObjRemoveAll(ttlLight);
    ttlLight = 0;
    TEA_THP_PlaySkip(path, 0, skip);
    PSMTXTrans(dspMtx, 0.0f, 0.0f, 0.0f);
    menucam = &sCamera;
    sCameraSetNormal(menucam);
    ttlLight = HSD_LObjLoadDesc(&infinite_light);
    menucam->lobj = ttlLight;
    HSD_VISetBlack(0);
    for (i = 0; i < 10; i++) {
        sPadAll();
        VIWaitForRetrace();
        HSD_VICopyXFB(0);
        HSD_VISetXFBDrawDone();
    }
    sPadAll();
    sPadInit();
}

#pragma force_active on
static const char lit_764[11] = "STORY MODE";
static const char lit_765[18] = "ZOIDS BATTLE MODE";
static const char lit_766[20] = "MISSION REPLAY MODE";
static const char lit_767[18] = "ZOIDS MUSEUM MODE";
static const char lit_768[12] = "OPTION MODE";
static const char lit_769[9] = "Zoid\x90\xdd\x92\xe8";
#pragma force_active off

s32 menufncMainMenu(void)
{
    s32 unused = 0;

    return 205;
}

#include "ttl_main_garage_models_internal.h"

}
