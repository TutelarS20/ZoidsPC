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
#include "../../port/src/port_main_menu.h"
#include "../../port/src/port_debug.h"
#include "../zoid/zoid_vs3.h"
#include "ttl_main_vs3_internal.h"
#include "../../port/src/net_zoids_campaign.h"
#include "../../port/src/net_squad_garage.h"
#include "../../port/src/net_internal.h"
#include "../../port/src/net_zoids_preview.h"
#include "../../port/game/ttl_main_garage_portraits_internal.h"

extern void OSReport(const char *format, ...);
extern void TeaBgm(s16 track);
extern ZoidState Zoid[16];
extern void ZoidPurge(ZoidState *zoid);
extern GameModeState GameMode;
extern s32 menudispyesnoflag;
extern s32 menudispyesnopoint;
extern u8 menuZoidBattleModeSingleTeam;
extern PadState * sPad1;
extern s32 sCamNN2;
extern s32 dspLoadF;
extern void HSD_VISetBlack(s32 black);
extern void *memcpy(void *dst, const void *src, u32 size);
extern void menuSetTitle(s16 title);
extern void menuSetTitleButton(s16 button);
extern void sPadAll(void);
extern void SeRet(void);
extern void VIWaitForRetrace(void);
extern s32 vsyncN;
extern void HSD_VICopyXFB(s32 a);
extern void HSD_VISetXFBDrawDone(void);
extern s32 menuCursor;
extern s32 menuParticles;
extern int puts(const char *s);
extern s32 menuretno;
extern s32 jobjAnim(HSD_JObj *joint);
extern void menuZoidBattle_SaveData_AddData(void);
extern void ZoidWeaponPurge(ZoidState *zoid);
extern char *strcpy(char *dst, const char *src);
extern PadState * sPad2;
extern char menudispyesnostr1[180];
extern char menudispyesnostr2[180];
extern HSD_VIStatus HSD_VIData;
extern void TEA_mcMsg(s32 slot, s32 msg);
extern s32 TEA_mcChkSlotNoMsg(s32 slot);
extern s32 menuSE_FLAG_ON;
extern s32 menuSE_FLAG_U;
extern s32 menuSE_FLAG_D;
extern s32 menuSE_FLAG_L;
extern s32 menuSE_FLAG_R;
extern s32 menuanmend;
extern void menu_sDispBattleFarm(void);
extern s16 menuDetailMode;
extern s16 menumode;
extern void ZoidSetAnim(ZoidState *zoid, s32 anim);
extern void *rdMapInfo(s32 mode, s32 map);
extern void SeCancel(void);
extern void SetMenuMsgAdr(s16 msg, char *dst);
extern "C++" s32 chkMapFly_vs3(s32 slot);
extern void menu_sDispSetButton(void);
extern GameSaveRecord IveSave[9];
extern GameSaveRecord IveSaveFlag;
extern s8 menuZoidBattleStage;
extern void SeLiftStart(void);
extern void SeLiftStop(void);
extern void ttl_WeaponAllUnMount(s16 slot);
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
extern s32 menuYesNo(s32 point, char *msg1, char *msg2);
extern void TEA_setvsync(void);
extern f32 menubackcampos[3];
extern void VISetBlack(s32 black);
extern void TEA_HotReset(u32 code);
extern void menuZoidBattleGo(void);
extern void menuSortPartsHave(void);
extern s32 menufncZoidBattle_BattleMenuSet(void);
extern s32 menufncZoidBattle_BattleMenuShop(void);
void TeaMenuBGM(s16 setno);
void ttlMenuAllPurge(void);
void ttl_WeaponAllMount(s16 slot);
char *GetMenuMsgAdr(s16 msg);
void menu_sDispSaveLoadMenuSet(s16 mode);
s32 ttlMemCardChkStartNew(void);
s32 ttlMenuBatSaveLoad(s32 mode);
s32 ttlMenuSaveBattleFarm(const GameSaveRecord *flags);
void eyeCamPos(void);
void menu_sDispBattleFarmStageDown(s32 dir);
s16 TEA_menufnc0(s16 *a, s16 *b, s16 n, s16 m, s32 f1, s32 f2);
s16 TEA_menufnc(s16 *a, s16 *b, s16 c, s16 d);
void menuerasewait(s16 index);
void menu_TITLE_disp(s32 mode);
void menuHiddenTitle(void);
void ttl_batfarm_msgsetparam(void);
void menufncZoidBattle_MapInfo(void);
void detSaveNoSet(s16 no);
void detCustm(s32 no);
extern s16 flag_AllHavePartsList;
extern s16 flag_AllHavePartsListold;
extern GameSaveRecord IveSaveFlagBak;
extern f32 lookCamY;
extern s32 menu_SlotOn[2];
extern s16 flag_AllHavePartsListanm[3];
extern f32 menu_zoideyecam[3];
extern SaveLoadWindow menudispslwindow[3];
extern char menudispwinstr[400];
extern s32 ZoidInitC(ZoidState *zoid, s32 type, s32 color);
extern void ttlMenuLoadZoid(void);
#define IveSave (zoids_campaign_native_records())
#define lit_574 ""
#define lit_888 "MenuZoidBattle\n"

#ifdef ZOIDS_PORT64
extern "C++" s32 chkMapFly_vs3(s32 slot);

static void reload_online_farm_zoid(bool mount)
{
    ZoidWeaponPurge(&Zoid[0]);
    ZoidPurge(&Zoid[0]);
    ttlMenuLoadZoid();
    ZoidSetAnim(&Zoid[0], 103);
    if (mount) ttl_WeaponAllMount(IveSave[0].zoid_slot);
    detCustm(IveSave[0].zoid_slot);
    if (GameMode.map != IveSave[0].stage || GameMode.field_24 != IveSave[0].field_1C89 % 4) {
        GameMode.map = menuZoidBattleStage = IveSave[0].stage;
        GameMode.field_24 = IveSave[0].field_1C89 % 4;
        rdMapInfo(0, IveSave[0].field_1C89);
    }
}

static void restore_offline_farm()
{
    zoids_campaign_stop();
    GameMode.game_type = 1;
    GameMode.field_28 = IveSave[0].map_no;
    menuZoidBattleModeSingleTeam = IveSave[0].single_team;
    menufarmmh[1] = menufarmmn[1] = 2;
    menufarmmh[5] = menufarmmn[5] = port_system_count(0, 0);
    reload_online_farm_zoid(true);
    menuSortPartsHave();
    OSReport("FARM ROOM: Battle offline stage=%d bp=%d\n", IveSave[0].stage, IveSave[0].money);
}

const char *port_farm_room_message;

static bool host_battle_room()
{
    const bool enough = IveSave[0].owned_zoid_count >= 2;
    const bool started = enough && squad_host_from_farm();
    const char *error = !enough ? "NEED TWO OWNED ZOIDS  /  B BACK" :
                        !started ? "CANNOT OPEN ROOM  /  B BACK" : nullptr;
    static const char *const seats[] = {"WAITING FOR PLAYERS  /  B CANCEL",
        "2 PLAYERS  /  A START  /  B CANCEL", "3 PLAYERS  /  A START  /  B CANCEL",
        "4 PLAYERS  /  A START  /  B CANCEL"};
    OSReport("FARM ROOM: waiting started=%d\n", started);
    bool joined = false;
    for (;;) {
        sPadAll();
        if (sPad1->field_5E) break;
        port_farm_room_message = error;
        if (!error) {
            zoids_lobby_tick();
            if (!net_zoids_session()) error = "ROOM CLOSED  /  B BACK";
            else if (squad_farm_ready()) { joined = true; break; }
            else if (zoids_lobby_state() == ZOIDS_STATE_CONNECTING) {
                const unsigned guests = zoids_squad_connected();
                port_farm_room_message = seats[guests];
                if (guests && sPad1->pressed_a) zoids_squad_launch();
            } else port_farm_room_message = "SYNCHRONIZING  /  B CANCEL";
        }
        menu_sDispBattleFarm();
    }
    port_farm_room_message = nullptr;
    if (started && !joined) {
        zoids_campaign_stop();
    }
    OSReport("FARM ROOM: joined=%d\n", joined);
    return joined;
}

// Consume CONFIG input before either FARM loop processes A or B.
int vs3_farm_system_input(int online, void (*message)(void), void (*display)(void))
{
    if (port_farm_config_input()) {
        display();
        return 1;
    }
    const int row = TEA_menufnc0(&menufarmsl[5], &menufarmst[5], menufarmmn[5], menufarmmh[5], 0, 1);
    menufarmcl[5] = port_system_action(row, online);
    const bool config = menufarmcl[5] == PORT_SYSTEM_CONFIG;
    if (menufarmcl[5] == PORT_SYSTEM_ROOM)
        strcpy(menudispwinstr, online ? "Close the room and continue offline." : "Invite players into this game.");
    else if (config)
        strcpy(menudispwinstr, "Adjust audio, display, controls and game settings.");
    else
        message();
    display();
    if (!config || sPad1->field_5E || !sPad1->pressed_a) return 0;
    SeRet();
    port_farm_config_open();
    return 1;
}

static bool confirm_online_exit()
{
    char question[] = "End the online session for everyone?";
    menudispyesnopoint = 0;
    menudispyesnoflag = 1;
    bool leave = false;
    while (zoids_lobby_state() == ZOIDS_STATE_LOBBY) {
        sPadAll();
        zoids_campaign_tick();
        if (sPad1->field_5E) break;
        menudispyesnopoint = menuYesNo(menudispyesnopoint, lit_574, question);
        menu_sDispBattleFarm();
        if (sPad1->pressed_a) {
            leave = menudispyesnopoint != 0 && zoids_lobby_state() == ZOIDS_STATE_LOBBY;
            break;
        }
    }
    menudispyesnoflag = 0;
    return leave;
}

static void save_online_farm()
{
    if (zoids_lobby_player() == 0)
        squad_farm_save();
    else
        zoids_campaign_request(ZOIDS_GARAGE_SAVE_REQUEST, 0);
}

static void leave_online_farm()
{
    ttl_WeaponAllUnMount(IveSave[0].zoid_slot);
    if (zoids_lobby_player() > 0) {
        save_online_farm();
        zoids_campaign_tick();
    }
    zoids_campaign_stop();
    const PortOnlineLobbySnapshot closed = {};
    port_main_menu_publish_online(&closed);
    GameMode.game_type = 9;
}

s32 menufncZoidBattle_BattleMenu_vs3(void)
{
    bool online = zoids_campaign_native_active();
    bool native_room = squad_native_host();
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
    s32 blackTm = 0;

    if (online && zoids_campaign_native_refresh())
        reload_online_farm_zoid(false);
    port_precache_farm_faces(&IveSave[0]);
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
    menuSetTitle(10);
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
    menufarmmh[1] = menufarmmn[1] = online ? 1 : 2;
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
    menufarmmh[i] = menufarmmn[i] = port_system_count(online, 0);
    menubackanm[0].state = 1;
    menubackanm[0].cur = 1;
    menubackanm[0].old = 0;
    menuDetailMode = 1;
    VISetBlack(1);
    blackTm = 0;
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
    menuSetTitle(10);
    menu_TITLE_disp(1);
    menuSE_FLAG_ON = menuSE_FLAG_L = menuSE_FLAG_R = menuSE_FLAG_U = menuSE_FLAG_D = 1;
    dspLoadF = 0;
    while (1) {
        if (++blackTm > 5) VISetBlack(0);
        sPadAll();
        if (online) {
            zoids_campaign_tick();
            if (native_room && !squad_native_host()) {
                restore_offline_farm();
                online = native_room = false;
                continue;
            }
            if (zoids_lobby_state() != ZOIDS_STATE_LOBBY) {
                if (zoids_lobby_state() != ZOIDS_STATE_PREPARING) {
                    zoids_campaign_native_close();
                    zoids_campaign_stop();
                    GameMode.game_type = 9;
                }
                ZoidWeaponPurge(&Zoid[0]);
                return 9999;
            }
            // Only replace the working view on the hub, never under a
            // submenu whose current cursor indexes its previous lists.
            if (zoids_campaign_native_refresh()) {
                reload_online_farm_zoid(true);
                menuSortPartsHave();
            }
        }
        sPad2->field_47 = 0; sPad2->field_62 = 0;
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
        if (menumode == 0) { menuSE_FLAG_L = 1; menuSE_FLAG_R = 0; }
        if (menumode == 1) { menuSE_FLAG_L = 0; menuSE_FLAG_R = 1; }
        menu_sDispSetButton();
        menufarmcl[menumode] = TEA_menufnc(&menufarmsl[menumode], &menufarmst[menumode], menufarmmn[menumode], menufarmmh[menumode]);
        ttl_batfarm_msgsetparam();
        menu_sDispBattleFarm();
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
        if (sPad1->field_62) {
            VISetBlack(0);
            menufarmanm[0] = 2;
            detCustm(IveSave[0].zoid_slot);
            continue;
        }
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
        if (sPad1->pressed_a || sPad1->pressed_a) {
            VISetBlack(0);
            menuSE_FLAG_ON = menuSE_FLAG_L = menuSE_FLAG_R = menuSE_FLAG_U = menuSE_FLAG_D = 1;
            switch (menumode) {
            case 0:
                if (menufarmcl[0] == 4) {
                    SeRet();
                    if (online) {
                        squad_farm_toggle();
                        continue; /* Prepare may arrive later, on either peer. */
                    }
                    if (chkMapFly_vs3(0)) {
                        menudispyesnopoint = 1;
                        menudispyesnoflag = 1;
                        do {
                            sPadAll();
                            sPad2->field_47 = 0; sPad2->field_62 = 0;
                            menudispyesnopoint = menuYesNo(menudispyesnopoint, GetMenuMsgAdr(0x76), "A");
                            menu_sDispBattleFarm();
                        } while (!sPad1->pressed_a);
                        menudispyesnoflag = 0;
                        SeRet();
                        continue;
                    }
                    menudispyesnopoint = 1;
                    menudispyesnoflag = 1;
                    do {
                        sPadAll();
                        sPad2->field_47 = 0; sPad2->field_62 = 0;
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
                        sPad2->field_47 = 0; sPad2->field_62 = 0;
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
                    if (online) {
                        zoids_campaign_native_open(); // Also discard uncommitted preview colors.
                        reload_online_farm_zoid(true);
                    }
                    menuSetTitle(10);
                    menu_TITLE_disp(1);
                    detCustm(IveSave[0].zoid_slot);
                } else if (menufarmcl[0] == 1) {
                    SeRet();
                    menu_TITLE_disp(0);
                    menuSetTitle(menufarmcl[0] + 2);
                    menufncZoidBattle_BattleMenuShop();
                    if (online) {
                        zoids_campaign_native_open(); // Discard the native purchase preview.
                        reload_online_farm_zoid(true);
                    }
                    menuSetTitle(10);
                    menu_TITLE_disp(1);
                    detCustm(IveSave[0].zoid_slot);
                } else if (menufarmcl[0] == 2) {
                    SeRet();
                    menu_TITLE_disp(0);
                    menuSetTitle(menufarmcl[0] + 2);
                    menuSetTitleButton(10);
                    menufncZoidBattle_MapInfo();
                    menuSetTitle(10);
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
                    menufarmcl[5] = menufarmsl[5] = menufarmst[5] = 0;
                    menu_sDispSaveLoadMenuSet(menufarmcl[menumode]);
                    menuSetTitleButton(11);
                    menu_sDispBattleFarm();
                    while (1) {
                        menuDetailMode = 0;
                        sPadAll();
                        if (online) {
                            zoids_campaign_tick();
                            if (zoids_lobby_state() != ZOIDS_STATE_LOBBY) {
                                port_farm_config_close();
                                break;
                            }
                        }
                        sPad2->field_47 = 0; sPad2->field_62 = 0;
                        if (vs3_farm_system_input(online, ttl_batfarm_msgsetparam, menu_sDispBattleFarm))
                            continue;
                        if (sPad1->field_5E) {
                            SeCancel();
                            break;
                        }
                        if (sPad1->pressed_a) {
                            SeRet();
                            if (!online && menufarmcl[5] == PORT_SYSTEM_ROOM) {
                                if (host_battle_room()) {
                                    if (!zoids_campaign_native_open()) {
                                        zoids_campaign_stop();
                                        break;
                                    }
                                    zoids_preview_request(-1);
                                    online = native_room = true;
                                    menufarmmh[1] = menufarmmn[1] = 1;
                                    menufarmmh[5] = menufarmmn[5] = port_system_count(1, 0);
                                    menuZoidBattleModeSingleTeam = 0;
                                    reload_online_farm_zoid(true);
                                    menuSortPartsHave();
                                }
                                break;
                            }
                            if (native_room) {
                                const bool save = menufarmcl[5] == 0;
                                if (!save && !confirm_online_exit()) continue;
                                restore_offline_farm();
                                online = native_room = false;
                                if (!save) break;
                            }
                            if (online) {
                                if (menufarmcl[5] == 0) {
                                    save_online_farm();
                                    break;
                                }
                                if (!confirm_online_exit()) continue;
                                leave_online_farm();
                                return 9999;
                            }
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
                                ret = ttlMenuSaveBattleFarm(&IveSaveFlagBak);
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
                                    dspLoadF = 0;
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
                                    GameMode.field_24 = IveSave[0].field_1C89 % 4;
                                    rdMapInfo(0, GameMode.field_24 + GameMode.map * 4);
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
                                    sPad2->field_47 = 0; sPad2->field_62 = 0;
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
                                    return 8;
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
                    menuSetTitle(10);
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
                if (online) {
                    SeCancel(); /* The peer owns the companion slot. */
                    break;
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
                menuSetTitle(10);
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
#endif
}
#endif
