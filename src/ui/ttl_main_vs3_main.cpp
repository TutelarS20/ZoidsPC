#ifdef ZOIDS_PORT64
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

#include "game_save.h"
#include "ttl_internal.h"
#include "../../port/src/port_vanilla_config.h"
#include "joint.h"
#include "dvd_file.h"
#define TTL_JOBJ_FLAGS(j) ((j)->flags)
#define TTL_JOBJ_ROT_Y(j) ((j)->rotation[1])
#define TTL_JOBJ_SCALE_X(j) ((j)->scale.x)
#define TTL_JOBJ_TRANS_X(j) ((j)->translation.x)
#define TTL_JOBJ_TRANS_Y(j) ((j)->translation.y)
#include "../../port/src/port_ui_game.h"
#include "../../port/src/port_game.h"
#include "../../port/src/mod/mod_api.h"
#include "../../port/src/port_main_menu.h"
#include "../../port/src/port_debug.h"
#include "../../port/src/net_zoids_campaign.h"
#include "../../port/src/net_squad_garage.h"
#include "../../port/src/net_zoids_round.h"
#include "../../port/src/net_zoids_preview.h"
#include "../zoid/zoid_vs3.h"
#include "ttl_main_vs3_internal.h"

extern int printf(const char *format, ...);
extern void OSReport(const char *format, ...);
extern void TeaBgm(s16 track);
extern GameModeState GameMode;
extern s32 menudispyesnoflag;
extern s32 menudispyesnopoint;
extern YesNoAnim menudispyesnoanm;
extern s16 menusaveloadslot;
extern u8 menuZoidBattleModeSingleTeam;
extern PadState * sPad1;
extern s32 flag_saveok;
extern s32 sCamNN;
extern s32 sCamNN2;
extern s32 dspLoadF;
extern void PSMTXTrans(Mtx m, f32 x, f32 y, f32 z);
extern HSD_LObj *HSD_LObjLoadDesc(void *desc);
extern void HSD_LObjRemoveAll(HSD_LObj *lobj);
extern void HSD_VISetBlack(s32 black);
extern void memcopy(void *dst, void *src, s32 size);
extern void *memcpy(void *dst, const void *src, u32 size);
extern void menuSetTitle(s16 title);
extern void menuSetTitleButton(s16 button);
extern void sPadAll(void);
extern void menu_sDispStartYesNo(void);
extern void menu_sDispStart(void);
extern void SeCancel(void);
extern void SeRet(void);
extern void EndeFin(void);
extern void debug11(void);
extern s32 TEA_mcFileOldFileExist(s32 channel);
extern void HSD_AudioSFXKeyOffAll(void);
extern void VIWaitForRetrace(void);
extern void ttlMovie(char *path, s32 skip);
extern void gRefresh(void);
extern s32 menufncMainMenu(void);
extern s32 menufncStoryMode01(void);
extern s32 menufncZoidBattle02Hokyu(void);
extern void ttlMenu_sDispMissionHokyu(void);
extern s32 menufncMission_Menu(void);
extern s32 menufncZoidMission_MenuEntry(void);
extern s32 menufncZoidBattle02(void);
extern s32 menufncZoidBattle01Human(void);
extern s32 menufncZoidBattle_BattleMenu(void);
extern s32 menufncZoidBattle_BattleMenuEntry(void);
extern s32 menufncZoidBattle_HumanBattleMenuEntry(void);
extern void ttlMenu_sDispBattleNextYokok(void);
extern s32 menufncZoidBattleEnd(void);
extern int port_menu_take_classic_return(void);
extern void menuZoidVS_NonSaveData_InitData(s16 side);
extern void menuZoidFist_NonSaveData_InitData(s16 side);
extern s32 menufncZoidVsMenu(void);
extern s32 menufncZoidVsMenuEntry(void);
extern s32 menufncZoidVsFistMenu(void);
extern void testbitsetmenu_zoid(void);
extern GameSaveRecord IveSave[9];
extern GameSaveRecord IveSaveFlag;
extern s32 menuYesNo(s32 point, char *msg1, char *msg2);
void TeaMenuBGM(s16 setno);
void ttlMenuAllPurge(void);
void ttlMenuLoadZoid(void);
void ttlMain_MissionFlagChkSet(void);
void ttlMain_BattleFlagChkSet(void);
char *GetMenuMsgAdr(s16 msg);
s32 ttlMemCardChkStartNew(void);
void ttlMenuPurgeSaveLoad(void);
void ttlMenuLoadSaveLoad(void);
s32 ttlMenuBatSaveLoad(s32 mode);
s32 ttlMenuSystemMemCardSave(void);
void menuZoidBattleSetStage_fromnowstage(void);
s32 menufncZoidVs01(void);
extern GameZoidEntry GameZoid[16];
extern GameSaveRecord IveSaveFlagBak;
extern BatMapEntry menu_BatMapData[37];
extern void ttlMenuOption(void);
extern ZoidDataEntry Tea_zoiddat[300];
extern HSD_LObj * ttlLight;
extern s8 menuZoidBattleStage;
extern void *rdMapInfo(s32 mode, s32 number);

#ifdef ZOIDS_PORT64
void ttlMain_vs3(void)
{
    static int scene_session;
    s32 i;
    s32 menu = 0;
    s32 played = 0;
    int scene_row = scene_request;
    scene_request = -1;
    if (port_menu_take_classic_return()) {
        scene_session = 0;
        GameMode.game_type = 0;
        GameMode.win = 0;
        menu = 8;
    } else if (zoids_campaign_entry_open()) {
        GameMode.game_type = 1;
        GameMode.win = 0;
        menu = 200;
    } else if (squad_farm_ready() &&
               zoids_lobby_state() == ZOIDS_STATE_LOBBY &&
               zoids_campaign_native_open()) {
        menu = zoids_round_open_farm();
        GameMode.game_type = 1;
        GameMode.win = 0;
    } else if (squad_campaign_active()) {
        GameMode.game_type = 9;
        GameMode.win = 0;
        menu = 9999;
    } else if (scene_row >= 0) {
        scene_session = 1;
        GameMode.game_type = 0;
        GameMode.win = 0;
        menu = 8;
    } else if (scene_session && GameMode.win == 0 && GameMode.game_type != 5) {
        /* Return from a battle with a result keeps the vanilla post-battle menus. */
        GameMode.game_type = 9;
        menu = 9999;
    }

    ttl_sync_card_filename();
    menudispyesnoflag = 0;
    PSMTXTrans(dspMtx, 0.0f, 0.0f, 0.0f);
    if (ttlLight == NULL)
        ttlLight = HSD_LObjLoadDesc(&infinite_light);
    HSD_VISetBlack(0);
    OSReport("GameStart01 GameMode.Type=%d GameMode.win=%d \n", GameMode.game_type, GameMode.win);
    if (GameMode.game_type == 5)
        menu = 700;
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
            if (GameMode.map < 100) {
                menu = 101;
                GameMode.map++;
                IveSave[0].next_stage++;
                IveSave[0].stage++;
                menuZoidBattleModeSingleTeam = IveSave[0].single_team;
                OSReport("GameStartMis Win Next %d\n", IveSave[0].next_stage);
            } else {
                OSReport("after epilogue ---");
                GameMode.map = 0;
                ttlMain_MissionFlagChkSet();
                menuSetTitle(0);
                menuSetTitleButton(13);
                ttlMenuLoadSaveLoad();
                menudispyesnoflag = 1;
                menudispyesnopoint = 1;
                do {
                    sPadAll();
                    menudispyesnopoint = menuYesNo(menudispyesnopoint, "", GetMenuMsgAdr(0x4d));
                    menu_sDispStartYesNo();
                } while (sPad1->pressed_a == 0);
                SeRet();
                menudispyesnoflag = 0;
                if (menudispyesnopoint == 1) {
                    IveSave[0].field_1C87 = 0;
                    IveSave[0].stage = 0;
                    IveSave[0].field_1C8D = 0;
                    GameMode.map = 0;
                    memcpy(&IveSaveFlagBak, &IveSaveFlag, sizeof(GameSaveRecord));
                    memcpy(&IveSave[3], &IveSaveFlag, sizeof(GameSaveRecord));
                    if (ttlMemCardChkStartNew() != 0) {
                        memcpy(IveSaveFlag.system_flags, IveSaveFlagBak.system_flags, 0x32);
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
                menu = 8;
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
            IveSave[0].money += GameMode.bp_earned;
            IveSave[4].money += GameMode.bp_earned;
            menu = 230;
            IveSave[0].play_time += GameMode.gametime;
            IveSave[4].play_time += GameMode.gametime;
            ttlMain_BattleFlagChkSet();
            if (GameMode.map > 8) {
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
                SeRet();
                menudispyesnoflag = 0;
                if (menudispyesnopoint == 1) {
                    ttlMain_BattleFlagChkSet();
                    memcpy(&IveSaveFlagBak, &IveSaveFlag, sizeof(GameSaveRecord));
                    OSReport("END GAME save system end \n");
                    menuSetTitle(2);
                    menuSetTitleButton(11);
                    while (ttlMemCardChkStartNew() != 0) {
                        ttlMain_BattleFlagChkSet();
                        ttlMenuSystemMemCardSave();
                        IveSave[0].field_1C87 = 0;
                        IveSave[0].stage = 0;
                        IveSave[0].field_1C89 = 0;
                        IveSave[0].map_no = menu_BatMapData[0].map;
                        IveSave[0].field_1C8D = 0;
                        IveSave[0].next_stage = 0;
                        GameMode.map = 0;
                        if (ttlMenuBatSaveLoad(1) == 1 || flag_saveok == 1)
                            break;
                    }
                }
                EndeFin();
                OSReport("save end \n");
                ttlMenuPurgeSaveLoad();
                menudispyesnoflag = 0;
                GameMode.win = 0;
                menu = 8;
            } else {
                GameMode.map++;
                IveSave[0].stage = GameMode.map;
                menuZoidBattleModeSingleTeam = IveSave[0].single_team;
                IveSave[0].next_stage = IveSave[0].stage;
                OSReport("GameStart Win Next %d time=%d bp=%d\n", IveSave[0].stage, IveSave[0].play_time, IveSave[0].money);
            }
        }
        if (GameMode.win == 3) {
            memcopy(&IveSave[0], &IveSave[4], sizeof(GameSaveRecord));
            menu = 230;
            IveSave[0].play_time += GameMode.gametime;
            menuZoidBattleModeSingleTeam = IveSave[0].single_team;
            OSReport("GameStart loss Continue stage=%d\n", IveSave[0].next_stage);
        }
    }
    if (GameMode.game_type == 2 || GameMode.game_type == 3) {
        if (GameMode.win == 0) {
            IveSave[0].single_team = 1;
            menuZoidBattleModeSingleTeam = 1;
        } else {
            memcopy(&IveSave[0], &IveSave[4], sizeof(GameSaveRecord));
            memcopy(&IveSave[1], &IveSave[5], sizeof(GameSaveRecord));
            if (GameMode.field_08 == 0)
                menu = 306;
            else
                menu = 606;
            sCamNN2 = 2;
            sCamNN = 2;
            menuZoidBattleModeSingleTeam = IveSave[0].single_team;
        }
    }
    if (GameMode.game_type == 5 && GameMode.win != 0) {
        memcopy(&IveSave[0], &IveSave[4], sizeof(GameSaveRecord));
        memcopy(&IveSave[1], &IveSave[5], sizeof(GameSaveRecord));
        memcopy(&IveSave[2], &IveSave[6], sizeof(GameSaveRecord));
        memcopy(&IveSave[3], &IveSave[7], sizeof(GameSaveRecord));
        menu = 700;
    }
    OSReport("GameStart02\n");
    for (;;) {
        if (!squad_campaign_active() && IveSave[0].money > 999999999)
            IveSave[0].money = 999999999;
        debug11();
        OSReport("menu=%d type=%d win=%d ", menu, GameMode.game_type, GameMode.win);
        if (menu == 101 || menu == 107 || menu == 200 || menu == 222) {
            port_campaign_variants_begin();
            port_vs_precache();
        }
        switch (menu) {
        case 0:
            menudispyesnoanm.anim = 1;
            menudispyesnoanm.state = 1;
            if (GameMode.field_38 == 0) {
                menusaveloadslot = 0;
                if (ttlMemCardChkStartNew() == 0) {
                    for (i = 0; i < 30; i++) {
                        HSD_AudioSFXKeyOffAll();
                        VIWaitForRetrace();
                    }
                } else if (IveSaveFlag.system_flags[49] == 0 &&
                           (IveSaveFlag.system_flags[49] = (s8)TEA_mcFileOldFileExist(0),
                            IveSaveFlag.system_flags[49] == 1)) {
                    ttlMenuSystemMemCardSave();
                }
                menu = 3;
            } else if (GameMode.field_38 == 1) {
                menu = 8;
            } else {
                ttlMemCardChkStartNew();
                menu = 8;
            }
            break;
        case 1:
            menu = 8;
            break;
        case 2:
            if (played) {
                GameMode.game_type = 9;
                menu = 9999;
                played = 0;
            } else {
                ttlMovie("movie/zoid_vs.thp", 1);
                played = 1;
                menu = 8;
            }
            break;
        case 3:
            HSD_AudioSFXKeyOffAll();
            ttlMovie("movie/TomyLogo.THP", 0);
            for (i = 0; i < 10; i++) {
                HSD_AudioSFXKeyOffAll();
                VIWaitForRetrace();
            }
            HSD_AudioSFXKeyOffAll();
            menu = 4;
            break;
        case 4:
            HSD_AudioSFXKeyOffAll();
            ttlMovie("movie/SHOUEISHA.THP", 1);
            for (i = 0; i < 10; i++) {
                HSD_AudioSFXKeyOffAll();
                VIWaitForRetrace();
            }
            HSD_AudioSFXKeyOffAll();
            menu = 2;
            break;
        case 5:
            HSD_AudioSFXKeyOffAll();
            ttlMovie("thpdemo/rebirth.thp", 1);
            menu = 1;
            break;
        case 8:
            port_vs_variants_end();
            // Return through the normal title dispatcher without restarting the port.
            GameMode.win = 0;
            GameMode.game_type = 0;
            if (scene_session && scene_row < 0) {
                /* Back to the title after post-battle/VS menus: the 3D scene is the title. */
                GameMode.game_type = 9;
                menu = 9999;
                break;
            }
            gRefresh();
            menu = menufncPushStart_vs3(scene_row);
            scene_row = -1;
            break;
        case 10:
            port_vs_variants_end();
            menu = menufncMainMenu();
            break;
        case 100:
            menu = menufncStoryMode01();
            OSReport("Mission DEMO \x8fI\x97\xb9 \n");
            if (IveSave[0].stage == 100) {
                GameMode.map = 100;
                GameZoid[0].type = IveSave[0].owned_zoids[IveSave[0].zoid_slot];
                OSReport("Mission DEMO 100 %s\n", Tea_zoiddat[GameZoid[0].type].name);
                menu = 9999;
            } else {
                GameMode.map = IveSave[0].stage;
            }
            break;
        case 101:
            menufncStoryMode01();
            OSReport("Mission DEMOb \x8fI\x97\xb9 \n");
            if (IveSave[0].stage == 100) {
                GameZoid[0].type = IveSave[0].owned_zoids[IveSave[0].zoid_slot];
                OSReport("Mission DEMO 100 %s\n", Tea_zoiddat[GameZoid[0].type].name);
                GameMode.map = 100;
                menu = 9999;
                break;
            }
            GameMode.map = IveSave[0].stage;
            menufncZoidBattle02Hokyu();
            ttlMenu_sDispMissionHokyu();
            ttlMenuLoadZoid();
            /* fall through */
        case 104:
            menu = menufncMission_Menu();
            break;
        case 105:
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
            menu = menufncMission_Menu();
            break;
        case 200:
            menufncZoidBattle01Human();
            menu = 220;
            break;
        case 204:
            menu = menufncZoidBattle_BattleMenu();
            break;
        case 205:
            menu = menufncZoidBattle_BattleMenuEntry();
            break;
        case 210:
            menu = menufncZoidBattleEnd();
            break;
        case 220:
            menu = menufncZoidBattle_HumanBattleMenuEntry();
            printf("Save GameMode NormalEASY= %d %d", IveSave[0].system_flags[21], IveSave[4].system_flags[21]);
            break;
        case 221:
            TeaMenuBGM(8);
            IveSave[0].next_stage = IveSave[0].stage;
            menuZoidBattleSetStage_fromnowstage();
            ttlMenu_sDispBattleNextYokok();
            /* fall through */
        case 222:
            if (!zoids_preview_play()) {
                zoids_campaign_stop();
                GameMode.game_type = 9;
                menu = 9999;
                break;
            }
            menufncZoidBattle02();
            menu = 204;
            break;
        case 230:
            menu = 221;
            break;
        case 300:
            port_vs_variants_begin();
            port_vs_precache();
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
        case 310:
            menu = menufncZoidBattleEnd();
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
        case 700:
            menu = menufncZoidVs4pLoadFile_vs3();
            menu = 704;
            break;
        case 704:
            menu = menufncZoidVs4pMenu_vs3();
            break;
        case 706:
            menu = menufncZoidVs4pLoadFile_vs3();
            menu = 704;
            break;
        case 800:
            menu = menufncZoidGalleryMenu_vs3();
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
            if (zoids_campaign_native_active())
                zoids_campaign_native_close();
            else if (!squad_campaign_active())
                memcopy(&IveSave[4], &IveSave[0], sizeof(GameSaveRecord));
            ttlMenuAllPurge();
            dspLoadF = 1;
            return;
        default:
            menu = 1;
            break;
        }
    }
}
#endif
}
#endif
