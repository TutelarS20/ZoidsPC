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
#include "../../port/src/net_zoids_campaign.h"
#include "../../port/src/net_squad_garage.h"
#include "../../port/src/net_internal.h"
#include "../zoid/zoid_vs3.h"
#include "ttl_main_vs3_internal.h"

extern void OSReport(const char *format, ...);
extern void TeaBgm(s16 track);
extern void PurgeArc2(void *archive);
extern GameModeState GameMode;
extern char *getenv(const char *name);
extern HSD_JObj *GetChild(HSD_JObj *joint, s32 a, s32 b, s32 c, s32 d, s32 e);
extern s32 menudispyesnoflag;
extern MenuArchive *menu_yesnop;
extern s16 menusaveloadslot;
extern void TEA_mcMsgDisp(s32 slot, s16 message);
extern void clrYesNoMsg(void);
extern YesNoAnim menudispyesnoanm;
extern u8 menuZoidBattleModeSingleTeam;
extern PadState * sPad1;
extern s32 sCamNN;
extern s32 sCamNN2;
extern s32 dspLoadF;
extern void HSD_LObjRemoveAll(HSD_LObj *lobj);
extern void *memcpy(void *dst, const void *src, u32 size);
extern void menuSetTitle(s16 title);
extern void menuSetTitleButton(s16 button);
extern void sPadAll(void);
extern void SeRet(void);
extern void TEA_SoundMasterVol(s32 vol, s32 mode);
extern s32 HSD_Rand(void);
extern s16 menufncZoidBattleNewGameLoadGame(void);
extern s16 menufncZoidMissionEmpireCountry(void);
extern void menuZoidMission_NonSaveData_InitData(void);
extern void menufncZoid_ConfigMenu(void);
extern s16 menufncZoidBattleSingleTeamGame(void);
extern s16 menufncZoidVSGame(void);
extern s32 vsyncN;
extern void HSD_StartRender(s32 pass);
extern void HSD_EndRender(void);
extern s32 menuCursor;
extern s32 menuParticles;
extern void SetAnimArc2(MenuArchive *archive, s32 anim, s32 loop);
extern s32 jobjAnim(HSD_JObj *joint);
extern void menuZoidBattle_SaveData_AddData(void);
extern char *strcpy(char *dst, const char *src);
extern PadState * sPad2;
extern void SeSelectB(void);
extern char * MC_FILENAME_MSG;
extern HSD_VIStatus HSD_VIData;
extern s32 TEA_mcMsgYesNo(s32 slot, s32 msg);
extern void HSD_JObjDispAll(HSD_JObj *joint, void *mtx, u32 flags, u32 rendermode);
extern s32 menuSE_FLAG_L;
extern s32 menuSE_FLAG_R;
extern s32 menuanmend;
extern s16 menumode;
extern void TEA_VoiceOn(u8 character, s32 voice);
extern void menu_sDispStart(void);
extern void *rdMapInfo(s32 mode, s32 map);
extern void SeCancel(void);
extern GameSaveRecord IveSave[9];
extern GameSaveRecord IveSaveFlag;
extern s8 menuZoidBattleStage;
extern s64 OSGetTime(void);
extern void *searchTObjN(HSD_JObj *joint, void *p);
extern void texScroll(void *obj, f32 a, f32 b, f32 c);
extern u32 VIGetRetraceCount(void);
extern s16 menufarmcl[20];
extern s16 menufarmsl[20];
extern s16 menufarmst[20];
extern s16 menufarmmh[20];
extern s16 menufarmmn[20];
extern void TEA_SetTimerInit(void);
void TeaMenuBGM(s16 setno);
void ttlMenuLoadParts(s32 kind);
void ttlMenuPurgeBack(void);
void ttlMenuLoadBack(s32 kind);
void debugmenudraw(void);
void menuZoidBattle_NonSaveData_InitData(void);
void menuZoidMission_EndSaveData_start(void);
char *GetMenuMsgAdr(s16 msg);
s32 ttlMemCardChkStartNew(void);
s32 ttlMenuSystemCardLoad(void);
s32 ttlMenuBatSaveLoad(s32 mode);
s32 ttlMenuSaveLoadexistenceDataStartNew0(void);
s32 ttlMenuSystemMemCardSave(void);
s32 ttlMenuSystemMemCardSaveNoMSg(void);
s16 TEA_menufnc(s16 *a, s16 *b, s16 c, s16 d);
void menu_BlackInWhite(void);
void menu_BlackInWhiteSet(void);
void menu_WhiteOutBlack(void);
void configGet(void);
extern GameSaveRecord IveSaveFlagBak;
extern s64 gametimestart;
extern void * menu1p;
extern char menudispwinstr[400];
extern s8 menumodeShop;
extern TitleAnim menutitleanm[20];
extern s16 menutitleguide[8];
extern HSD_LObj * ttlLight;
extern s32 TEA_menufnc12p(s16 *a, s16 *b, s16 c, s16 d);
extern u32 __OSBusClock;
void port_ui_title_menu(int cursor, int count, const char *const *labels);
void port_ui_title_message(const char *message);
void port_ui_title_press_start(void);
#define ZC_BUS_CLOCK __OSBusClock

#ifdef ZOIDS_PORT64
void menuSetTitle_vs3(s16 title)
{
    // Title 10 shares title 0's plate but uses a different guide layout.
    menuSetTitle(0);
    const s16 guide[6] = { 0, 2, -1, 5, 6, -1 };
    for (s32 i = 1; i < 7; ++i) {
        menutitleguide[i] = guide[i - 1];
        menutitleanm[i].mode = guide[i - 1] == -1 ? 0 : 1;
        menutitleanm[i].state = guide[i - 1] == -1 ? 2 : 0;
        menutitleanm[i].prev = 2;
    }
}
#endif

#ifdef ZOIDS_PORT64
void menuSetTitleButton_vs3(s16 button)
{
    menuSetTitleButton(button == 102 ? 3 : 2);
    const s16 guide[6] = { 0, 1, (s16)(button == 102 ? -1 : 2), 8, 10, 11 };
    for (s32 i = 1; i < 7; ++i) {
        menutitleguide[i] = guide[i - 1];
        menutitleanm[i].mode = guide[i - 1] == -1 ? 0 : 1;
        menutitleanm[i].state = guide[i - 1] == -1 ? 2 : 0;
        menutitleanm[i].prev = 2;
    }
}
#endif

#ifdef ZOIDS_PORT64
static const char *const main_menu_vs3[] = { "ZOIDS BATTLE", "MISSION MODE", "VS MODE", "ZOIDS FIST", "ZOIDS MUSEUM", "4P BATTLE", "CONFIG" };
int scene_request = -1;
PortMainMenuChoice scene_choice = {-1, 0, -1};
static int scene_battle_override;
static int scene_return_classic;

int port_menu_scene_battle_override(void)
{
    return __atomic_load_n(&scene_battle_override, __ATOMIC_RELAXED);
}

int port_menu_take_classic_return(void)
{
    if (!scene_return_classic) return 0;
    scene_return_classic = 0;
    __atomic_store_n(&scene_battle_override, 0, __ATOMIC_RELAXED);
    return 1;
}

struct StoryLobby {
    bool pending = false;
    const char *error = nullptr;
    PortMainMenuChoice host_choice{};

    void start(const PortOnlineLobbyActions &action)
    {
        const bool host = action.action == PORT_ONLINE_STORY_HOST;
        host_choice = action.story;
        pending = true;
        if (!net_story_connect(host ? nullptr : action.ipv4, action.story.campaign))
            error = "COULD NOT OPEN CONNECTION";
    }

    const char *tick(PortOnlineLobbySnapshot &view, PortMainMenuChoice &choice)
    {
        int status = error ? 0 : net_story_poll();
        if (status > 0) {
            pending = false;
            view.story_connected = 1;
            if (net_story_role() == NET_HOST) choice = host_choice;
            OSReport("STORY: menu connected role=%d\n", net_story_role());
            return nullptr;
        }
        if (status < 0) error = status == -1 ? "INCOMPATIBLE GAME DATA" : "HOST DID NOT RESPOND";
        if (error) {
            view.state = PORT_ONLINE_LOBBY_ERROR;
            return error;
        }
        view.state = PORT_ONLINE_LOBBY_CONNECTING;
        return net_story_role() == NET_HOST ? "WAITING FOR PLAYER 2" : "CONNECTING TO HOST";
    }
};

static void update_online_menu(PortMainMenuChoice &choice)
{
    static PortOnlineLobbySnapshot online;
    static StoryLobby story;
    enum SquadMenu { Inactive, Hosting, Joining, Failed };
    static SquadMenu squad = Inactive;
    if ((squad == Hosting || squad == Joining) && !squad_campaign_active()) squad = Inactive;
    static const char *const counts[] = {"CO-OP / 1 OF 4", "CO-OP / 2 OF 4", "CO-OP / 3 OF 4", "CO-OP / 4 OF 4"};
    PortOnlineLobbyActions action = {};
    if (port_main_menu_take_online_action(&action)) {
        if (action.action == PORT_ONLINE_STORY_HOST || action.action == PORT_ONLINE_STORY_JOIN) {
            story.start(action);
        } else if (action.action == PORT_ONLINE_LOBBY_CANCEL && story.pending) {
            net_story_disconnect();
            story = {};
        } else if (action.action == PORT_ONLINE_SQUAD_SLOTS) {
            for (int i = 0; i < ZOIDS_ONLINE_SLOTS; ++i) squad_slot(i, &online.slots[i]);
        } else if (action.action == PORT_ONLINE_SQUAD_LAUNCH) {
            zoids_squad_launch();
        } else if (action.action == PORT_ONLINE_SQUAD_HOST || action.action == PORT_ONLINE_SQUAD_JOIN) {
            const bool host = action.action == PORT_ONLINE_SQUAD_HOST;
            squad = host ? Hosting : Joining;
            if (!squad_start(host, &action)) squad = Failed;
        } else if (action.action == PORT_ONLINE_LOBBY_CANCEL) {
            zoids_lobby_cancel();
            zoids_lobby_stop();
            squad = Inactive;
        }
    }
    online.state = PORT_ONLINE_LOBBY_ROLE_SELECT;
    online.can_launch = 0;
    const char *message = "CO-OP / 2-4 PLAYERS / NORMAL";
    online.story_connected = !story.pending && net_story_role() != NET_OFF;
    if (story.pending) {
        message = story.tick(online, choice);
    } else if (squad != Inactive) {
        if (squad != Failed) zoids_lobby_tick();
        if (zoids_lobby_state() == ZOIDS_STATE_PREPARING) return;
        if (squad == Failed || !net_zoids_session()) {
            squad = Failed;
            online.state = PORT_ONLINE_LOBBY_ERROR;
            message = "LAN CONNECTION CLOSED";
        } else {
            online.state = PORT_ONLINE_LOBBY_CONNECTING;
            const unsigned connected = zoids_squad_connected();
            online.can_launch = squad == Hosting && connected > 0 && zoids_lobby_state() == ZOIDS_STATE_CONNECTING;
            message = squad == Hosting ? counts[connected] : "CO-OP / CONNECTING";
        }
    }
    unsigned length = 0;
    if (message)
        while (length + 1 < sizeof online.message && message[length]) {
            online.message[length] = message[length];
            ++length;
        }
    online.message[length] = '\0';
    port_main_menu_publish_online(&online);
}

static int menu_input(unsigned saves, const PortMainMenuSave *save_info, PortMainMenuChoice &choice)
{
    int step = !!(sPad1->field_50 || sPad1->field_54) - !!(sPad1->field_4F || sPad1->field_53);
    int horizontal = !!(sPad1->field_52 || sPad1->field_56) - !!(sPad1->field_51 || sPad1->field_55);
    int tab = !!sPad1->field_5C - !!sPad1->field_5B;
    int sound = port_main_menu_update(step, horizontal, tab, sPad1->pressed_a || sPad1->field_63,
                                     sPad1->field_5E, saves, save_info, &choice);
    if (sound == 1) SeSelectB();
    if (sound == 2) SeRet();
    if (sound == 3) SeCancel();
    return sound;
}

extern "C" int port_farm_config_input(void)
{
    if (!port_farm_config_active()) return 0;
    PortMainMenuChoice choice;
    menu_input(0, nullptr, choice);
    return 1;
}

extern "C" int port_menu_scene_input(void)
{
    // Probe once per scene entry; no reads/writes of active campaign state.
    static unsigned saves;
    static PortMainMenuSave save_info[12];
    static int initialized;
    if (!initialized) {
        for (int i = 0; i < 12; ++i)
            save_info[i] = {};
        for (int i = 0; i < 4; ++i) {
            port_scene_save_info(0, 1, i, &save_info[i]);
            port_scene_save_info(0, 0, i, &save_info[4+i]);
            port_scene_save_info(1, 0, i, &save_info[8+i]);
        }
        saves = port_scene_save_mask(0, 1) |
                (port_scene_save_mask(0, 0) << 4) |
                (port_scene_save_mask(1, 0) << 8);
        initialized = 1;
    }
    PortMainMenuChoice choice;
    menu_input(saves, save_info, choice);
    update_online_menu(choice);
    if (net_story_role() == NET_JOIN && net_story_paired()) {
        __atomic_store_n(&scene_battle_override, 0, __ATOMIC_RELAXED);
        initialized = 0;
        return 1;
    }
    if (zoids_squad_active() && zoids_lobby_state() == ZOIDS_STATE_PREPARING) {
        initialized = 0;
        return 1;
    }
    if (choice.mode == PORT_MAIN_MENU_BACK_TO_CLASSIC) {
        scene_return_classic = 1;
        initialized = 0;
        return 1;
    }
    if (choice.mode >= 0) {
        __atomic_store_n(&scene_battle_override, 0, __ATOMIC_RELAXED);
        scene_choice = choice;
        scene_request = choice.mode;
        initialized = 0;
        OSReport("scene select: %s selector=%d campaign=%d\n",
                 main_menu_vs3[port_main_menu_mode(choice.mode)], choice.selector, choice.campaign);
    }
    if (squad_entry_available() || squad_farm_ready())
        return 1;
    return scene_request >= 0;
}

#endif

#ifdef ZOIDS_PORT64
static s16 port_scene_country_choice(void)
{
    s16 sel = (s16)scene_choice.new_option;
    if (PORT_IS_BL_CAMPAIGN && GameMode.game_type == 4) {
        GameMode.field_2C = (s8)(IveSave[0].country = (s8)(sel == 0 ? 1 : 2));
        GameMode.map = (s8)(IveSave[0].stage = (s8)(sel == 0 ? 0 : 19));
    } else if (GameMode.game_type == 4) {
        GameMode.field_2C = (s8)(IveSave[0].country = 1);
        GameMode.map = (s8)(IveSave[0].stage = 0);
    }
    OSReport("scene country choice=%d campaign=%d\n", sel, PORT_IS_BL_CAMPAIGN);
    return sel;
}

void port_title_menu(s32 mode)
{
    static const char *const main_menu[] = { "MISSION MODE", "ZOIDS BATTLE", "VS MODE", "ZOIDS FIST", "CONFIG" };
    static const char *const new_load[] = { "NEW GAME", "LOAD GAME" };
    static const char *const vs_game[] = { "2P BATTLE", "CPU BATTLE" };
    static const char *const country[] = { "REPUBLIC", "EMPIRE" };
    switch (mode) {
    case 2:
        if (PORT_IS_VS3) port_ui_title_menu(menufarmcl[2], 7, main_menu_vs3);
        else port_ui_title_menu(menufarmcl[2], 5, main_menu);
        break;
    case 3:
        port_ui_title_menu(menufarmcl[3], 2, new_load);
        break;
    case 5:
        port_ui_title_menu(menufarmcl[5], 2, vs_game);
        break;
    case 6:
        port_ui_title_menu(menufarmcl[6], 2, country);
        break;
    }
}
#endif

#ifdef ZOIDS_PORT64
void menu_sDispStartMsgWin_vs3(void)
{
    if (port_ui_game_ready() && !port_ui_dialogs_off()) {
        port_ui_title_message(menudispwinstr);
        return;
    }
    if (menu1p != NULL) {
        HSD_JObj *child = GetChild(((MenuArchive *)menu1p)->joints[15], 0, -1, -1, -1, -1);
        SetAnimArc2((MenuArchive *)menu1p, 15, 1);
        jobjAnim(((MenuArchive *)menu1p)->joints[15]);
        HSD_JObjDispAll(child, 0, 7, 0);
    }
}
#endif

#ifdef ZOIDS_PORT64
s16 menufncZoidBattleNewGameLoadGame_vs3(void)
{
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
    menufarmmn[menumode] = menufarmmh[menumode];
    menuanmend = 0;
    while (1) {
        sPadAll();
        menuSE_FLAG_L = 0;
        menuSE_FLAG_R = 0;
        if (PORT_IS_VS3 && port_bl_available && GameMode.game_type == 4 &&
            (sPad1->field_5B || sPad1->field_5C || sPad2->field_5B || sPad2->field_5C)) {
            port_campaign = (port_campaign == PORT_CAMPAIGN_BL) ? PORT_CAMPAIGN_DEFAULT : PORT_CAMPAIGN_BL;
            ttl_sync_card_filename();
            SeSelectB();
        }
        menufarmcl[menumode] = TEA_menufnc(&menufarmsl[menumode], &menufarmst[menumode], menufarmmn[menumode], menufarmmh[menumode]);
        if (PORT_IS_BL_CAMPAIGN && GameMode.game_type == 4) {
            strcpy(menudispwinstr, menufarmcl[menumode] == 0
                ? "BATTLE LEGENDS STORY - NEW GAME (L/R: SWITCH)"
                : "BATTLE LEGENDS STORY - LOAD GAME (L/R: SWITCH)");
        } else {
            strcpy(menudispwinstr, GetMenuMsgAdr(menufarmcl[menumode] + 6));
        }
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
            if (menufarmcl[menumode] == 0) {
                spd = 0.0f;
                texScroll(obj, 0.0f, spd, 0.0f);
            }
        }
        if (sPad1->field_50 || sPad1->field_54 || sPad2->field_50 || sPad2->field_54) {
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
#endif

#ifdef ZOIDS_PORT64
s16 menufncZoidMissionEmpireCountry_vs3(void)
{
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
        menuSE_FLAG_L = menuSE_FLAG_R = 0;
        menufarmcl[menumode] = TEA_menufnc(&menufarmsl[menumode], &menufarmst[menumode], menufarmmn[menumode], menufarmmh[menumode]);
        if (PORT_IS_BL_CAMPAIGN && GameMode.game_type == 4) {
            strcpy(menudispwinstr, menufarmcl[menumode] == 0
                ? "REPUBLIC ROUTE (BATTLE LEGENDS)"
                : "EMPIRE ROUTE (BATTLE LEGENDS)");
        } else {
            strcpy(menudispwinstr, GetMenuMsgAdr(menufarmcl[menumode] + 8));
        }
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
            if (menufarmcl[menumode] == 0) {
                spd = 0.0f;
                texScroll(obj, 0.0f, spd, 0.0f);
            }
        }
        if (sPad1->field_50 || sPad1->field_54 || sPad2->field_50 || sPad2->field_54) {
            if (menufarmcl[menumode] == 1) {
                spd = kf;
                texScroll(obj, 0.0f, spd, 0.0f);
            }
        }
        menu_sDispStart();
    }
    SeRet();
    sel = menufarmcl[menumode];
    if (PORT_IS_BL_CAMPAIGN && GameMode.game_type == 4) {
        GameMode.field_2C = (s8)(IveSave[0].country = (s8)(sel == 0 ? 1 : 2));
        GameMode.map = (s8)(IveSave[0].stage = (s8)(sel == 0 ? 0 : 19));
    } else {
        GameMode.field_2C = (s8)(IveSave[0].country = 1);
        GameMode.map = (s8)(IveSave[0].stage = 0);
    }
    return sel;
}

#endif

#ifdef ZOIDS_PORT64
s16 menufncZoidBattleSingleTeamGame_vs3(void)
{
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
        menuSE_FLAG_L = 0;
        menuSE_FLAG_R = 0;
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
            if (menufarmcl[menumode] == 0) {
                spd = 0.0f;
                texScroll(obj, 0.0f, spd, 0.0f);
            }
        }
        if (sPad1->field_50 || sPad1->field_54 || sPad2->field_50 || sPad2->field_54) {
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

#endif

#ifdef ZOIDS_PORT64
s16 menufncZoidVSGame_vs3(void)
{
    s32 index = 0;
    void *obj = searchTObjN(GetChild(((MenuArchive *)menu1p)->joints[5], 0, -1, -1, -1, -1), &index);
    menumode = 5;
    texScroll(obj, 0.0f, 0.0f, 0.0f);
    menutitleanm[menumode].mode = 1;
    menutitleanm[menumode].state = 0;
    menutitleanm[menumode].prev = 2;
    menufarmcl[menumode] = menufarmsl[menumode] = menufarmst[menumode] = 0;
    menufarmmh[menumode] = menufarmmn[menumode] = 2;
    menuanmend = 0;
    menu_sDispStart();
    while (1) {
        sPadAll();
        menuSE_FLAG_L = menuSE_FLAG_R = 0;
        menufarmcl[menumode] = TEA_menufnc(&menufarmsl[menumode], &menufarmst[menumode], menufarmmn[menumode], menufarmmh[menumode]);
        strcpy(menudispwinstr, GetMenuMsgAdr(menufarmcl[menumode] + 0x72));
        if (menuanmend == 1) {
            if (menutitleanm[menumode].state == 0)
                menutitleanm[menumode].state = 1;
            menuanmend = 0;
        }
        if (sPad1->field_5E || sPad2->field_5E) {
            SeCancel();
            texScroll(obj, 0.0f, 0.0f, 0.0f);
            return -1;
        }
        if (sPad1->pressed_a || sPad2->pressed_a) {
            SeRet();
            s16 sel = menufarmcl[menumode];
            GameMode.win = 0;
            GameMode.game_type = sel ? 3 : 2;
            sCamNN = sel ? 1 : 2;
            sCamNN2 = 2;
            menuZoidBattleModeSingleTeam = sel == 0;
            ttlMenuSystemCardLoad();
            return sel;
        }
        if ((sPad1->field_4F || sPad1->field_53 || sPad2->field_4F || sPad2->field_53) && menufarmcl[menumode] == 0)
            texScroll(obj, 0.0f, 0.0f, 0.0f);
        if ((sPad1->field_50 || sPad1->field_54 || sPad2->field_50 || sPad2->field_54) && menufarmcl[menumode] == 1)
            texScroll(obj, 0.0f, 0.0625f, 0.0f);
        menu_sDispStart();
    }
}
#endif

#ifdef ZOIDS_PORT64
static s16 menufncPushStartMain_vs3(void)
{
    s16 k = 2;
    s16 i = 0;
    s16 n = 2;
    s32 ret = 0;
    void *obj = 0;
    f32 f31 = 0.0f;
    f32 f28 = 0.0625f;
    f32 f30 = 0.003f;
    f32 f29 = 0.0f;
    s32 y = 1;
    s16 msg[8] = {0, 1, 2, 0x74, 0x75, 3, 0x10, 0};

    obj = searchTObjN(GetChild(((MenuArchive *)menu1p)->joints[k], 0, -1, -1, -1, -1), &y);
    menumode = 2;
    menutitleanm[n].mode = 0;
    menutitleanm[n].state = 0;
    menutitleanm[n].prev = 2;
    menufarmcl[n] = 0;
    menufarmsl[n] = 0;
    menufarmst[n] = 0;
    menufarmmh[n] = 7;
    menufarmmn[n] = 7;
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
        for (;;) {
            sPadAll();
            menuSE_FLAG_L = 0;
            menuSE_FLAG_R = 0;
            menufarmcl[menumode] = (u16)TEA_menufnc12p(&menufarmsl[menumode], &menufarmst[menumode], menufarmmn[menumode], menufarmmh[menumode]);
            strcpy(menudispwinstr, GetMenuMsgAdr(msg[port_main_menu_mode(menufarmcl[menumode])]));
            if (sPad1->field_5E == 0 && sPad2->field_5E == 0)
                break;
            SeCancel();
            f31 = f28 * (f32)menufarmcl[menumode];
            texScroll(obj, 0.0f, f31, 0.0f);
            menu_sDispStart();
        }
        if (sPad1->pressed_a || sPad2->pressed_a || sPad1->field_63 || sPad2->field_63) {
            if ((sPad2->pressed_a == 0 && sPad2->field_63 == 0) || menufarmcl[menumode] == 2 ||
                menufarmcl[menumode] == 3 || port_main_menu_mode(menufarmcl[menumode]) == 4) {
                if (menufarmcl[menumode] == 0 || menufarmcl[menumode] == 1 || menufarmcl[menumode] == 2 ||
                    menufarmcl[menumode] == 3 || menufarmcl[menumode] == 4 || menufarmcl[menumode] == 5 ||
                    menufarmcl[menumode] == 6) {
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
                    ret = port_main_menu_mode(menufarmcl[menumode]);
                    OSReport("menumain end\n");
                    return ret;
                }
                menu_sDispStart();
                continue;
            }
            f31 = f28 * (f32)menufarmcl[menumode];
            texScroll(obj, 0.0f, f31, 0.0f);
            menu_sDispStart();
            continue;
        }
        if (sPad1->field_4F == 0 && sPad1->field_53 == 0 && sPad2->field_4F == 0 && sPad2->field_53 == 0) {
            if (sPad1->field_50 || sPad1->field_54 || sPad2->field_50 || sPad2->field_54) {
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
        } else {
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
        menu_sDispStart();
    }
}

s16 menufncPushStart_vs3(int scene_row)
{
    s32 ret = 0;
    s32 i;
    u32 start;
    s16 r;
    const int sceneOrigin = scene_row >= 0;
    int scene_selector = sceneOrigin ? scene_choice.selector : -1;
    static s32 demoNowChecked = 0;
    static s32 demoNow = 0;

    if (ttlLight != NULL)
        HSD_LObjRemoveAll(ttlLight);
    ttlLight = 0;
    menuCursor = 0;
    menuParticles = 0;
    TEA_SoundMasterVol(127, 0);
    configGet();
    TeaMenuBGM(0);
    ttlMenuLoadBack(8);
    ttlMenuLoadParts(6);
    if (menu1p != NULL) {
        SetAnimArc2((MenuArchive *)menu1p, 11, 1);
        SetAnimArc2((MenuArchive *)menu1p, 12, 1);
        SetAnimArc2((MenuArchive *)menu1p, 13, 1);
        SetAnimArc2((MenuArchive *)menu1p, 14, 1);
    }
    TEA_SetTimerInit();
    menumodeShop = 0;
    menudispyesnoanm.state = 1;
    menudispyesnoanm.anim = 1;
    menutitleanm[0].mode = 0;
    menutitleanm[0].prev = 2;
    menutitleanm[9].state = 0;
    menutitleanm[9].prev = 0;
    menutitleanm[1].prev = 2;
    menudispwinstr[0] = 0;
    menutitleanm[1].mode = 1;
    menutitleanm[1].state = 3;
    menuanmend = 0;
    menumode = 0;
    menutitleanm[0].state = 0;
    menutitleanm[9].mode = 1;
    if (scene_row >= 0) {
        // Title archives are live. Skip only the intro and interactive selector.
        menutitleanm[1].state = 3;
        menutitleanm[9].state = 2;
        goto main_choices;
    }
#ifdef ZOIDS_PORT64
    {
        const char *sceneEnv = getenv("ZOIDS_MENU_SCENE");
        if (PORT_IS_VS3 &&
            (sceneEnv != NULL ? sceneEnv[0] == '1' : port_config_menu_scene())) {
            TeaBgm(-1);
            if (menu1p != NULL)
                PurgeArc2(menu1p);
            menu1p = 0;
            return 2;
        }
    }
#endif
    menu_BlackInWhiteSet();
    while (menutitleanm[1].state != 2)
        menu_sDispStart();
    menumode = 1;
    menu_WhiteOutBlack();
    /* VS III's title attract voice table: the 21 character IDs of the wide string
       "_`abcdefughijklmnHJLM" (ann-vs3), indexed by the retrace count. */
    {
        u8 voice[0x15] = {
            '_', '`', 'a', 'b', 'c', 'd', 'e', 'f', 'u', 'g', 'h', 'i', 'j', 'k',
            'l', 'm', 'n', 'H', 'J', 'L', 'M'
        };
        TEA_VoiceOn(voice[(u8)VIGetRetraceCount() % 0x15], 17);
    }
    start = OSGetTime() / (ZC_BUS_CLOCK / 4);
    if (!demoNowChecked) {
        const char *env = getenv("ZOIDS_DEMO_NOW");
        const char *sceneEnv = getenv("ZOIDS_MENU_SCENE");
        demoNow = (PORT_IS_VS3 &&
                   (sceneEnv != NULL ? sceneEnv[0] == '1' : port_config_menu_scene())) ||
                  (env != NULL && env[0] == '1');
        demoNowChecked = 1;
    }
    while (1) {
        sPadAll();
        HSD_Rand();
        if (sPad1->field_63 != 0 || sPad2->field_63 != 0)
            break;
        menu_sDispStart();
        if (demoNow || OSGetTime() / (ZC_BUS_CLOCK / 4) - start > 30) {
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
    while (menutitleanm[0].mode != 0)
        menu_sDispStart();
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
main_choices:
    menumode = 2;
    while (1) {
        if (sceneOrigin && menumode == 2 && scene_row < 0) {
            GameMode.game_type = 9;
            ret = 9999;
            goto done;
        }
        if (menumode == 2) {
            if (scene_row >= 0) {
                r = scene_row;
                // Non-story choices belong to stock VS III even when returning
                // from BL story; do not let its card/assets leak into Battle/VS.
                port_campaign = scene_choice.campaign;
                ttl_sync_card_filename();
                if (r == 1) {
                    OSReport("scene story campaign=%s card=%s\n", PORT_IS_BL_CAMPAIGN ? "bl" : "vs3", MC_FILENAME_MSG);
                }
                OSReport("scene title dispatch: %s\n", main_menu_vs3[port_main_menu_mode(r)]);
                scene_row = -1;
            } else {
                r = menufncPushStartMain_vs3();
            }
            if (r == 1) {
                if (!sceneOrigin && !net_story_role()) {
                    port_main_menu_open_mode(1);
                    __atomic_store_n(&scene_battle_override, 1, __ATOMIC_RELAXED);
                    GameMode.game_type = 9;
                    ret = 9999;
                    goto done;
                }
                /* mission: new game / load game */
                while (1) {
                    GameMode.game_type = 4;
                    ttl_sync_card_filename();
                    r = sceneOrigin ? scene_selector : menufncZoidBattleNewGameLoadGame();
                    scene_selector = -1;
                    GameMode.game_type = 4;
                    ttl_sync_card_filename();
                    if (r == -1) {
                        menumode = 2;
                        break;
                    } else if (r == 0) {
                        GameMode.game_type = 4;
                        gametimestart = OSGetTime() / (ZC_BUS_CLOCK / 4);
                        IveSave[0].play_time = 0;
                        menumode = 6;
                        GameMode.map = 0;
                        IveSave[0].stage = 0;
                        IveSave[0].field_1C8C = 4;
                        r = sceneOrigin ? port_scene_country_choice() : menufncZoidMissionEmpireCountry();
                        if (r == -1)
                            continue;
                        ttlMenuSystemCardLoad();
                        menuZoidMission_NonSaveData_InitData();
                        if (PORT_IS_BL_CAMPAIGN) {
                            IveSave[0].system_flags[21] = 0;
                            GameMode.field_2C = (s8)IveSave[0].country;
                            GameMode.map = IveSave[0].stage;
                        } else {
                            IveSave[0].system_flags[21] = (s8)(r != 0);
                            GameMode.field_2C = 1;
                        }
                        GameMode.game_type = 4;
                        GameMode.field_28 = 0;
                        GameMode.win = 0;
                        menumode = 9999;
                        ret = 101;
                        IveSaveFlag.system_flags[21] = IveSave[0].system_flags[21];
                        OSReport("GameStart 101\n");
                        break;
                    } else if (r == 1) {
                        GameMode.game_type = 4;
                        GameMode.win = 0;
                        GameMode.map = 0;
                        GameMode.field_28 = 12;
                        memcpy(&IveSaveFlagBak, &IveSaveFlag, sizeof(GameSaveRecord));
                        if (!sceneOrigin && ttlMemCardChkStartNew() == 0) {
                            GameMode.game_type = 4;
                            menumode = 2;
                            memcpy(&IveSaveFlag, &IveSaveFlagBak, sizeof(GameSaveRecord));
                            continue;
                        }
                        if ((sceneOrigin ? port_scene_load_game() : ttlMenuBatSaveLoad(0)) != 1) {
                            memcpy(&IveSaveFlag, &IveSaveFlagBak, sizeof(GameSaveRecord));
                            GameMode.game_type = 4;
                            menudispyesnoflag = 0;
                            continue;
                        }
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
                        IveSave[0].field_1C8C = 4;
                        GameMode.game_type = 4;
                        IveSave[0].field_1C8D = 1;
                        GameMode.win = 1;
                        GameMode.field_2C = IveSave[0].country;
                        IveSave[0].single_team = 0;
                        menuZoidBattleModeSingleTeam = 0;
                        IveSave[0].field_15FA = -1;
                        IveSave[0].field_1602 = 57;
                        if (IveSave[0].field_1C87 == 0) {
                            r = sceneOrigin ? port_scene_country_choice() : menufncZoidMissionEmpireCountry();
                            if (r == -1)
                                continue;
                            if (PORT_IS_BL_CAMPAIGN) {
                                IveSave[0].system_flags[21] = 0;
                                GameMode.field_2C = (s8)IveSave[0].country;
                                GameMode.map = IveSave[0].stage;
                            } else {
                                IveSave[0].system_flags[21] = (s8)(r != 0);
                                IveSave[0].country = 1;
                                GameMode.field_2C = 1;
                                IveSave[0].stage = 0;
                                GameMode.map = 0;
                            }
                            IveSaveFlag.system_flags[21] = IveSave[0].system_flags[21];
                            rdMapInfo(1, GameMode.map);
                            menuZoidMission_EndSaveData_start();
                            GameMode.win = 0;
                        }
                        GameMode.game_type = 4;
                        OSReport("GameStart Mission stage=%d type=%d win=%d single=%d zoid=%d man=%d \n",
                                 IveSave[0].stage, IveSave[0].field_1C8C, IveSave[0].field_1C8D,
                                 IveSave[0].single_team, IveSave[0].field_15F4, IveSave[0].field_1600);
                        if (menu1p != NULL)
                            PurgeArc2(menu1p);
                        menu1p = 0;
                        ttlMenuPurgeBack();
                        GameMode.game_type = 4;
                        return 107;
                    } else {
                        continue;
                    }
                }
            } else if (r == 0) {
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
                ttlMenuSystemCardLoad();
                GameMode.game_type = 5;
                sCamNN2 = 2;
                sCamNN = 2;
                GameMode.field_08 = 0;
                GameMode.win = 0;
                ret = 700;
                menuZoidBattleModeSingleTeam = 1;
                goto done;
            } else if (r == 5) {
                ttlMenuSystemCardLoad();
                ret = 800;
                goto done;
            } else if (r == 6) {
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
            if (!sceneOrigin) {
                port_main_menu_open_mode(0);
                __atomic_store_n(&scene_battle_override, 1, __ATOMIC_RELAXED);
                GameMode.game_type = 9;
                ret = 9999;
                goto done;
            }
            GameMode.game_type = 1;
            r = scene_selector;
            scene_selector = -1;
            if (r == -1)
                menumode = 2;
            menuZoidBattleModeSingleTeam = 1;
            menuZoidBattleStage = -1;
            ret = 200;
            if (r == 0) {
                gametimestart = OSGetTime() / (ZC_BUS_CLOCK / 4);
                ttlMenuSystemCardLoad();
                GameMode.game_type = 1;
                GameMode.win = 0;
                IveSave[0].next_stage = 0;
                r = sceneOrigin ? scene_choice.new_option : menufncZoidMissionEmpireCountry();
                if (r != -1) {
                    IveSave[0].system_flags[ZOIDS_BATTLE_DIFFICULTY_FLAG] =
                        IveSave[4].system_flags[ZOIDS_BATTLE_DIFFICULTY_FLAG] =
                        IveSave[5].system_flags[ZOIDS_BATTLE_DIFFICULTY_FLAG] = r;
                    IveSave[0].next_stage = 0;
                    IveSave[0].field_15F4 = IveSave[0].owned_zoids[0];
                    IveSave[0].zoid_slot = 0;
                    IveSave[0].field_15FA = IveSave[0].owned_zoids[1];
                    IveSave[0].partner_slot = 1;
                    IveSave[0].field_1600 = 0;
                    IveSave[0].field_1602 = 1;
                    IveSave[0].country = 0;
                    GameMode.field_2C = 0;
                    GameMode.game_type = 1;
                    GameMode.win = 0;
                    GameMode.field_28 = 12;
                    GameMode.map = 0;
                    IveSave[0].stage = 0;
                    IveSave[0].map_no = 12;
                    IveSave[0].field_1C8C = 1;
                    IveSave[0].field_1C8D = 0;
                    IveSave[0].single_team = menuZoidBattleModeSingleTeam;
                    IveSave[0].play_time = 0;
                    goto done;
                }
                menumode = 3;
                ret = 200;
                continue;
            }
            ret = 200;
            if (r == 1) {
                memcpy(&IveSaveFlagBak, &IveSaveFlag, sizeof(GameSaveRecord));
                if (sceneOrigin || ttlMemCardChkStartNew() != 0) {
                    GameMode.game_type = 1;
                    GameMode.win = 0;
                    GameMode.map = 0;
                    GameMode.field_28 = 12;
                    if ((sceneOrigin ? port_scene_load_game() : ttlMenuBatSaveLoad(0)) == 1) {
                        memcpy(&IveSave[0], &IveSave[2], sizeof(GameSaveRecord));
                        GameMode.map = IveSave[0].stage;
                        menuZoidBattleStage = IveSave[0].stage;
                        GameMode.field_28 = IveSave[0].map_no;
                        IveSave[0].field_1C8C = 1;
                        GameMode.game_type = 1;
                        IveSave[0].field_1C8D = 1;
                        menuZoidBattleModeSingleTeam = IveSave[0].single_team;
                        GameMode.win = 1;
                        GameMode.field_24 = IveSave[0].field_1C89 % 4;
                        rdMapInfo(0, GameMode.field_24 + GameMode.map * 4);
                        if (IveSave[0].field_1C87 == 1)
                            ret = 222;
                        GameMode.field_2C = 0;
                        menuZoidBattle_SaveData_AddData();
                        goto done;
                    }
                    memcpy(&IveSaveFlag, &IveSaveFlagBak, sizeof(GameSaveRecord));
                } else {
                    memcpy(&IveSaveFlag, &IveSaveFlagBak, sizeof(GameSaveRecord));
                }
                continue;
            }
        }
        if (menumode == 4) {
            r = menufncZoidBattleSingleTeamGame();
            if (r == -1)
                menumode = 3;
            ret = 200;
            if (r == 0 || r == 1)
                goto done;
        }
        if (menumode == 5) {
            menuZoidBattleModeSingleTeam = 1;
            r = sceneOrigin ? scene_selector : menufncZoidVSGame();
            scene_selector = -1;
            if (r == -1)
                menumode = 2;
            if (r == 0) {
                GameMode.game_type = 2;
                sCamNN2 = 2;
                sCamNN = 2;
                menuZoidBattleModeSingleTeam = 1;
                goto done;
            } else if (r == 1) {
                GameMode.game_type = 2;
                sCamNN2 = 2;
                sCamNN = 2;
                menuZoidBattleModeSingleTeam = 0;
                goto done;
            }
        }
        if (menumode == 9999)
            break;
    }
done:
    /* Scene-origin dispatch: the title archives were never shown; do not fade them in. */
    if (!sceneOrigin)
        menu_BlackInWhite();
    menumode = 0;
    if (!sceneOrigin)
        menu_WhiteOutBlack();
    menuanmend = 0;
    if (GameMode.game_type == 1 && GameMode.win == 0) {
        memcpy(&IveSaveFlagBak, &IveSaveFlag, sizeof(GameSaveRecord));
        memcpy(&IveSave[3], &IveSaveFlag, sizeof(GameSaveRecord));
        if (ttlMenuSystemCardLoad() == 1) {
            memcpy(IveSaveFlag.system_flags, IveSaveFlagBak.system_flags, 0x32);
            menuZoidBattle_NonSaveData_InitData();
            if (menu_yesnop) TEA_mcMsgDisp(menusaveloadslot, 0x478);
            ttlMenuSystemMemCardSaveNoMSg();
            menudispyesnoflag = 0;
            clrYesNoMsg();
        } else {
            memcpy(IveSaveFlag.system_flags, IveSaveFlagBak.system_flags, 0x32);
            menuZoidBattle_NonSaveData_InitData();
        }
        IveSave[0].next_stage = 0;
        IveSave[0].field_15F4 = IveSave[0].owned_zoids[0];
        IveSave[0].zoid_slot = 0;
        IveSave[0].field_15FA = IveSave[0].owned_zoids[1];
        IveSave[0].partner_slot = 1;
        IveSave[0].field_1600 = 0;
        IveSave[0].field_1602 = 1;
        IveSave[0].country = 0;
        GameMode.field_2C = 0;
        GameMode.game_type = 1;
        GameMode.field_28 = 12;
        GameMode.map = 0;
        IveSave[0].stage = 0;
        IveSave[0].map_no = 12;
        IveSave[0].field_1C8C = 1;
        IveSave[0].field_1C8D = GameMode.field_3C[4];
        IveSave[0].single_team = menuZoidBattleModeSingleTeam;
        IveSave[0].play_time = 0;
        IveSave[0].system_flags[ZOIDS_BATTLE_DIFFICULTY_FLAG] = IveSave[4].system_flags[ZOIDS_BATTLE_DIFFICULTY_FLAG];
    }
    {
        GXColor black = { 0, 0, 0, 0 };
        HSD_VIData.bg_color = black;
    }
    TeaBgm(-1);
    if (menu1p != NULL)
        PurgeArc2(menu1p);
    ttlMenuPurgeBack();
    dspLoadF = 1;
    menu1p = 0;
    return ret;
}

#endif
}
#endif
