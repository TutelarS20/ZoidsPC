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
#include "../../port/src/net_internal.h"
#include "../../port/game/net_story_farm.h"
#include "../../port/src/mod/mod_api.h"
#include "../../port/src/port_main_menu.h"
#include "../../port/src/port_debug.h"
#include "../zoid/zoid_vs3.h"
#include "ttl_main_vs3_internal.h"

extern int printf(const char *format, ...);
extern void OSReport(const char *format, ...);
extern void TeaBgm(s16 track);
extern ZoidState Zoid[16];
extern void ZoidPurge(ZoidState *zoid);
extern void HSD_VIWaitXFBFlush(void);
extern GameModeState GameMode;
extern s32 menudispyesnoflag;
extern s32 menudispyesnopoint;
extern u8 menuZoidBattleModeSingleTeam;
extern PadState * sPad1;
extern s32 sCamNN2;
extern s32 dspLoadF;
extern void HSD_VISetBlack(s32 black);
extern void memcopy(void *dst, void *src, s32 size);
extern void *memcpy(void *dst, const void *src, u32 size);
extern void menuSetTitle(s16 title);
extern void menuSetTitleButton(s16 button);
extern void sPadAll(void);
extern void SeRet(void);
extern void debug11(void);
extern void VIWaitForRetrace(void);
extern s32 vsyncN;
extern void HSD_VICopyXFB(s32 a);
extern void HSD_VISetXFBDrawDone(void);
extern s32 menuCursor;
extern s32 menuParticles;
extern int puts(const char *s);
extern s32 menuretno;
extern void ZoidWeaponPurge(ZoidState *zoid);
extern char *strcpy(char *dst, const char *src);
extern PadState * sPad2;
extern char menudispyesnostr1[180];
extern char menudispyesnostr2[180];
extern void HSD_VIWaitEFBFlush(void);
extern HSD_VIStatus HSD_VIData;
extern void TEA_mcMsg(s32 slot, s32 msg);
extern s32 TEA_mcChkSlotNoMsg(s32 slot);
extern s32 menuSE_FLAG_ON;
extern s32 menuSE_FLAG_U;
extern s32 menuSE_FLAG_D;
extern s32 menuSE_FLAG_L;
extern s32 menuSE_FLAG_R;
extern s32 menuanmend;
extern s16 menuDetailMode;
extern s16 menumode;
extern void TEA_VoiceOn(u8 character, s32 voice);
extern void ZoidSetAnim(ZoidState *zoid, s32 anim);
extern void *rdMapInfo(s32 mode, s32 map);
extern void SeCancel(void);
extern "C++" s32 chkMapFly_vs3(s32 slot);
extern void menu_sDispSetButton(void);
extern GameSaveRecord IveSave[9];
extern GameSaveRecord IveSaveFlag;
extern s8 menuZoidBattleStage;
extern void menu_sDispMisFarm(void);
extern void SeLiftStart(void);
extern void SeLiftStop(void);
extern void ttl_WeaponAllUnMount(s16 slot);
extern s64 OSGetTime(void);
extern u8 menumodeanm[20];
extern u8 menufarmanm[20];
extern u8 menufarmanmold[20];
extern s16 menufarmcl[20];
extern s16 menufarmsl[20];
extern s16 menufarmst[20];
extern s16 menufarmmh[20];
extern s16 menufarmmn[20];
extern ButtonAnim menubackanm[20];
extern s8 menufarmmode;
extern u8 menucuranm[2];
extern s32 menuYesNo(s32 point, char *msg1, char *msg2);
extern void TEA_setvsync(void);
extern f32 menubackcampos[3];
extern void VISetBlack(s32 black);
extern void TEA_HotReset(u32 code);
extern void menuZoidBattleGo(void);
extern void menuSortPartsHave(void);
extern s32 menufncZoidBattle_BattleMenuSet(void);
extern s16 dlgzoidno;
void TeaMenuBGM(s16 setno);
void ttlMenuAllPurge(void);
void ttlMenuAllPurgeMission(void);
void ttlMenuLoadBack(s32 kind);
void ttlMenuLoadZoid(void);
void ttlMenuLoadPersonBanner(void);
void ttlMenuLoadZoidBanner(void);
void ttl_HaveSortHuman(s16 save);
void ttl_WeaponAllMount(s16 slot);
char *GetMenuMsgAdr(s16 msg);
void menu_sDispSaveLoadMenuSet(s16 mode);
s32 ttlMemCardChkStartNew(void);
s32 ttlMenuBatSaveLoad(s32 mode);
void menufncZoidBattle_BattleMenuReturn(bool keep_garage_hud = false);
s32 menu_sDispBattleStageDown(s32 mode);
s16 TEA_menufnc0(s16 *a, s16 *b, s16 n, s16 m, s32 f1, s32 f2);
s16 TEA_menufnc(s16 *a, s16 *b, s16 c, s16 d);
void menuerasewait(s16 index);
void menuHiddenTitle(void);
void menufncZoidMission_MapInfo(void);
void menu_TITLE_dispMis(s32 mode);
void MissionLoadInitData(void);
void ttl_misfarm_msgsetparam(void);
void menu_sDispMissionEntry(void);
void menu_MissionSet_EntryPersonPartnerExit(void);
void ttl_misent_detailsetparam(void);
void detSaveNoSet(s16 no);
void detCustm(s32 no);
extern s16 flag_AllHavePartsList;
extern s16 flag_AllHavePartsListold;
extern GameZoidEntry GameZoid[16];
extern GameSaveRecord IveSaveFlagBak;
extern s32 menu_SlotOn[2];
extern s32 menu_StageUpDownFlag;
extern SaveLoadWindow menudispslwindow[3];
extern char menudispwinstr[400];
extern PersonDataEntry Tea_persondat[121];
extern ZoidDataEntry Tea_zoiddat[300];
extern u32 __OSBusClock;
extern s32 ZoidInitC(ZoidState *zoid, s32 type, s32 color);
#define lit_574 ""
#define ZC_BUS_CLOCK __OSBusClock
#define lit_3942 "ZoidNum=%d\n"
#define lit_5332 "Menu CamPos x=%f y=%f z=%f \n"
#define lit_5333 "MenuEnd \n"
#define lit_5334 "MenuZoidBattle Entry On\n"
#define lit_5335 "MenuZoidBattle Entry Ok\n"
#define lit_5336 "MenuZoidBattle Entry\n"
#define lit_5337 "MenuZoidBattle Farm\n"
#define lit_8122 "person=%d pos=%d \n"

#ifdef ZOIDS_PORT64
// VS3: unsure: save/load retains the port's host backend and mapped save records.
static bool confirm_mission_launch()
{
    if (!net_story_role()) {
        menudispyesnopoint = 1;
        menudispyesnoflag = 1;
        do {
            sPadAll();
            menudispyesnopoint = menuYesNo(menudispyesnopoint, GetMenuMsgAdr(0x48), lit_574);
            menu_sDispMisFarm();
        } while (!sPad1->pressed_a);
        SeRet();
        menudispyesnoflag = 0;
        return menudispyesnopoint != 0;
    }
    if (!story_farm_set_ready(true)) {
        SeCancel();
        return false;
    }
    while (!story_farm_peer_ready()) {
        sPadAll();
        if (!story_farm_tick()) {
            GameMode.game_type = 9;
            return false;
        }
        menu_sDispMisFarm();
        if (!story_farm_peer_ready() && (sPad1->field_5E || sPad1->pressed_a)) {
            story_farm_set_ready(false);
            SeCancel();
            return false;
        }
    }
    return true;
}

s32 menufncMission_Menu_vs3(void)
{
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
    s32 blackTm = 0;
    const s16 hubTitle = PORT_IS_VS3 ? 10 : 0;
    int system_menu = port_story_system(net_story_role());
    s16 bgm = GameMode.field_2C + 22;
    s32 x0;
    s32 x1;
    GXColor color;

    OSGetTime() / (ZC_BUS_CLOCK / 4);
    x0 = menufarmanm[i];
    menuCursor = 0;
    menuParticles = 0;
    menumode = 0;
    menu_sDispSaveLoadMenuSet(-1);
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
    bgm = (PORT_IS_BL_CAMPAIGN && GameMode.field_2C == 1) ? 1 : 2;
    TeaMenuBGM(bgm);
    debug11();
    vsyncN = 0;
    GameMode.map = IveSave[0].stage;
    IveSave[0].next_stage = IveSave[0].stage;
    GameMode.field_28 = (s8)ttl_mission_stage_map_no(IveSave[0].stage);
    menuZoidBattleModeSingleTeam = 0;
    IveSave[0].owned_zoid_count = 0;
    for (i = 0; i < 30; i++) {
        if (IveSave[0].owned_zoids[i] < 0)
            break;
    }
    IveSave[0].owned_zoid_count = i;
    story_farm_open();
    menuSetTitle(hubTitle);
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
    VISetBlack(1);
    blackTm = 0;
    ttl_WeaponAllMount(IveSave[0].zoid_slot);
    menuSortPartsHave();
    OSReport("mis-start-disp-00---------------\n");
    menu_sDispSetButton();
    OSReport("mis-start-disp-01---------------\n");
    menuSetTitle(hubTitle);
    OSReport("mis-start-disp-02---------------\n");
    menu_TITLE_dispMis(1);
    OSReport("mis-start-disp-03---------------\n");
    menu_sDispMisFarm();
    OSReport("mis-start-disp-04---------------\n");
    detCustm(IveSave[0].zoid_slot);
    detSaveNoSet(0);
    menuSE_FLAG_ON = menuSE_FLAG_L = menuSE_FLAG_R = menuSE_FLAG_U = menuSE_FLAG_D = 1;
    dspLoadF = 0;
    for (;;) {
        bgm = bgm;
        bgm = bgm;
        bgm = bgm;
        x0 = x0;
        x1 = x1;
        if (GameMode.game_type == 9 || !story_farm_tick()) {
            GameMode.game_type = 9;
            return 9999;
        }
        if (++blackTm > 5) VISetBlack(0);
        sPadAll();
        sPad2->field_47 = 0;
        sPad2->field_62 = 0;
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
        if (menumode == 0) {
            menuSE_FLAG_L = 1; menuSE_FLAG_R = 0;
            menuSE_FLAG_U = menufarmcl[0] != 1;
        } else if (menumode == 1) {
            menuSE_FLAG_L = 0; menuSE_FLAG_R = 1;
        }
        menu_sDispSetButton();
        menufarmcl[menumode] = TEA_menufnc(&menufarmsl[menumode], &menufarmst[menumode], menufarmmn[menumode], menufarmmh[menumode]);
        if (sPad1->field_5C) {
            flag_AllHavePartsList++;
            continue;
        }
        if (sPad1->field_61) {
            VISetBlack(0);
            flag_AllHavePartsList = flag_AllHavePartsListold = 0;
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
            if (flag_AllHavePartsList == 0) continue;
        }
        ttl_misfarm_msgsetparam();
        menu_sDispMisFarm();
        if (sPad1->field_62)
            detCustm(IveSave[0].zoid_slot);
        if (sPad1->field_5E) {
            VISetBlack(0);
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
            VISetBlack(0);
            menuSE_FLAG_ON = menuSE_FLAG_L = menuSE_FLAG_R = menuSE_FLAG_U = menuSE_FLAG_D = 1;
            switch (menumode) {
            case 0:
                if (menufarmcl[0] == 4) {
                    SeRet();
                    if (chkMapFly_vs3(0)) {
                        menudispyesnopoint = 1;
                        menudispyesnoflag = 1;
                        do {
                            sPadAll();
                            menudispyesnopoint = menuYesNo(menudispyesnopoint, GetMenuMsgAdr(0x76), "A");
                            menu_sDispMisFarm();
                        } while (!sPad1->pressed_a);
                        menudispyesnoflag = 0;
                        SeRet();
                        continue;
                    }
                    if (!confirm_mission_launch()) continue;
                    if ((u8)menuZoidBattleModeSingleTeam == 1)
                        sCamNN2 = 2;
                    else
                        sCamNN2 = 1;
                    GameMode.map = IveSave[0].stage;
                    IveSave[0].next_stage = IveSave[0].stage;
                    GameMode.field_28 = (s8)ttl_mission_stage_map_no(IveSave[0].stage);
                    puts("ZOID BATTLE GO");
                    menuZoidBattleGo();
                    GameMode.field_28 = (s8)ttl_mission_stage_map_no(GameMode.map);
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
                    IveSave[0].map_no = (s16)ttl_mission_stage_map_no(IveSave[0].stage);
                    IveSave[4].map_no = IveSave[0].map_no;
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
                    menuSetTitle(hubTitle);
                    menu_TITLE_dispMis(1);
                } else if (menufarmcl[0] == 2) {
                    SeRet();
                    menu_TITLE_dispMis(0);
                    menuSetTitle(menufarmcl[0] + 2);
                    menuSetTitleButton(10);
                    menufncZoidMission_MapInfo();
                    menuSetTitle(hubTitle);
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
                    menufarmmh[5] = menufarmmn[5] = port_system_count(system_menu, 1);
                    menu_sDispSaveLoadMenuSet(menufarmcl[menumode]);
                    menuSetTitleButton(11);
                    menu_sDispMisFarm();
                    for (;;) {
                        menuDetailMode = 0;
                        sPadAll();
                        if (!story_farm_tick()) {
                            port_farm_config_close();
                            GameMode.game_type = 9;
                            return 9999;
                        }
                        if (vs3_farm_system_input(system_menu, ttl_misfarm_msgsetparam, menu_sDispMisFarm))
                            continue;
                        if (sPad1->field_5E) {
                            SeCancel();
                            break;
                        }
                        if (sPad1->pressed_a) {
                            SeRet();
                            if (menufarmcl[5] == PORT_SYSTEM_ROOM) {
                                if (net_story_role() == NET_HOST) net_story_close_room();
                                system_menu = port_story_system(net_story_role());
                                break;
                            }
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
                                    GameMode.field_28 = (s8)ttl_mission_stage_map_no(IveSave[0].stage);
                                    IveSave[4].stage = GameMode.map;
                                    IveSave[4].next_stage = GameMode.map;
                                    IveSave[0].field_1C8D = 0;
                                    GameMode.field_2C = (s8)IveSave[0].country;
                                    ttlMenuAllPurgeMission();
                                    bgm = (PORT_IS_BL_CAMPAIGN && GameMode.field_2C == 1) ? 1 : 2;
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
                                    dspLoadF = 0;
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
                                    return 8;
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
                    menuSetTitle(hubTitle);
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
                menuSetTitle(hubTitle);
            }
            menumode = 0;
            menufarmmode = 0;
        }
    }
}
#endif

#ifdef ZOIDS_PORT64
s32 menufncZoidMission_MenuEntry_vs3(void)
{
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
        for (i = 0; i < 120; i++) {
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
    // The VS II sorter discards VS III pilots above ID 71. Keep the
    // mission script's roster and order on both online seats.
    if (!net_story_role()) ttl_HaveSortHuman(0);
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
    s32 mode_before_exit = 3;
    for (;;) {
        sPadAll();
        sPad2->field_47 = 0;
        sPad2->field_62 = 0;
        const bool menu_focus = menumode == 2 || menumode == 3;
        if (menu_focus)
            entry_move_focus(false, mode_before_exit);
        menu_sDispSetButton();
        if (menumode < 2) {
            menufarmcl[menumode] = TEA_menufnc(&menufarmsl[menumode], &menufarmst[menumode], menufarmmn[menumode], menufarmmh[menumode]);
        }
        if (menumode >= 5) {
            menufarmcl[menumode] = TEA_menufnc0(&menufarmsl[menumode], &menufarmst[menumode], menufarmmn[menumode], menufarmmh[menumode], 1, 1);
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
        // Mission has no shop. X converts one owned chassis and uses the
        // normal selection/lift path to remount the same paint and equipment.
        bool swapped = false;
        if (!net_story_role() && menumode == 7 && sPad1->field_60) {
            int slot = menufarmcl[7];
            if (slot >= 0 && slot < IveSave[0].owned_zoid_count && slot < 30) {
                auto &id = IveSave[0].owned_zoids[slot];
                const int next = port_campaign_cycle(id);
                if (next != id) {
                    OSReport("mods: mission chassis %d changed %d -> %d\n",slot,id,next);
                    id = (s16)next;
                    swapped = true;
                }
            }
        }
        if (sPad1->pressed_a || swapped) {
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
                if (!swapped && zd1 == IveSave[0].owned_zoids[menufarmcl[menumode]]) {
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
        if (menumode == 5 && !menu_focus &&
            (sPad1->field_4F || sPad1->field_53 || sPad1->field_50 || sPad1->field_54))
            IveSave[0].field_1600 = IveSave[0].persons[menufarmcl[5]];
        i = -(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(menumode)))))))))))))))))))))))))))))))))))))))))))))))))))))))))))));
        i = -i + -(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(i)))))))))))))))))))))))))))))));
    }
}
#undef lit_8122
#define lit_8122 "person=%d pos=%d \n"

#endif

#ifdef ZOIDS_PORT64
void ttl_demoflagset_vs3(s16 fl, s16 dat)
{
    if (fl < 0 || fl >= 50) OSReport("FLAG ERR fl=%d dat=%d\n", fl, dat);
    if (fl < 100) {
        // VS3: unsure: malformed negative or oversized scenario flags are ignored.
        if (fl >= 0 && fl < (s32)sizeof(IveSave[0].system_flags)) {
            IveSave[0].system_flags[fl] = dat;
            IveSave[4].system_flags[fl] = dat;
        }
    } else {
        s32 index = fl - 100;
        if (index < (s32)sizeof(IveSaveFlag.system_flags)) {
            IveSaveFlag.system_flags[index] = dat;
            printf("SystemFlag[%d]=%d SET\n", index, (s32)IveSaveFlag.system_flags[index]);
        }
    }
    if (fl == 0 && dat == 100) {
        IveSave[0].stage = dat;
        GameMode.map = dat;
    }
    OSReport("FLAG SET FL=%d D=%d\n", fl, dat);
}
#endif
}
#endif
