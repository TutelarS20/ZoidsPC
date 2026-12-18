#ifdef ZOIDS_PORT64
#include "../../port/src/port_menu_scope.h"
#include "../../port/game/battle_preview_labels.h"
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
#include "../../port/src/net_zoids_round.h"

extern void HSD_VIWaitXFBFlush(void);
extern void OSReport(const char *, ...);
extern GameModeState GameMode;
extern s32 menudispyesnoflag;
extern s32 menudispyesnopoint;
extern u8 menuZoidBattleModeSingleTeam;
extern PadState * sPad1;
extern s32 dspLoadF;
extern void menuSetTitle(s16 title);
extern void sPadAll(void);
extern void SeRet(void);
extern s32 vsyncN;
extern s32 menuCursor;
extern s32 menuParticles;
extern PadState * sPad2;
extern void SeSelectB(void);
extern s32 menuSE_FLAG_D;
extern s32 menuSE_FLAG_L;
extern s32 menuSE_FLAG_R;
extern void menuZoidBattleSetStage_PersonSelect(s32 mode);
extern s16 menumode;
extern void TEA_VoiceOn(u8 character, s32 voice);
extern void SeCancel(void);
extern void menu_sDispSetButton(void);
extern GameSaveRecord IveSave[9];
extern s8 menuZoidBattleStage;
extern u8 menumodeanm[20];
extern u8 menufarmanm[20];
extern s16 menufarmcl[20];
extern s16 menufarmsl[20];
extern s16 menufarmst[20];
extern s16 menufarmmh[20];
extern s16 menufarmmn[20];
extern s8 menufarmmode;
extern u8 menucuranm[2];
extern s32 menuYesNo(s32 point, char *msg1, char *msg2);
extern void TEA_setvsync(void);
void TeaMenuBGM(s16 setno);
void ttlMenuPurgeParts(void);
void ttlMenuLoadParts(s32 kind);
void ttlMenuPurgeBack(void);
void ttlMenuLoadBack(s32 kind);
void ttlMenuLoadDetail(void);
void ttlMenuPurgeDetail(void);
void ttlMenuLoadZoid(void);
void ttlMenuLoadPersonBanner(void);
void ttlMenuLoadZoidBanner(void);
char *GetMenuMsgAdr(s16 msg);
void menufncZoidBattle_BattleMenuReturn(bool keep_garage_hud = false);
s16 TEA_menufnc0(s16 *a, s16 *b, s16 n, s16 m, s32 f1, s32 f2);
s16 TEA_menufnc(s16 *a, s16 *b, s16 c, s16 d);
void menu_sDispBattleHumanEntry(void);
void menu_BattleSet_HumanEntryPersonPartnerExit(void);
void ttl_batenthuman_detailsetparam(void);
void detSaveNoSet(s16 no);
extern s16 menutitleguide[8];
extern f32 menuzoidry;
extern PersonDataEntry Tea_persondat[121];
extern void ttlMenuLoadYesNo(void);
#define lit_574 ""
#define IveSave (zoids_campaign_native_records())

#ifdef ZOIDS_PORT64
s32 menufncZoidBattle01Human_vs3(void)
{
    ttlMenuPurgeDetail();
    ttlMenuPurgeBack();
    ttlMenuPurgeParts();
    HSD_VIWaitXFBFlush();
    HSD_VIWaitXFBFlush();
    HSD_VIWaitXFBFlush();
    dspLoadF = 1;
    TeaMenuBGM(6);
    if (!zoids_campaign_native_active()) {
        IveSave[0].field_1600 = 0;
        IveSave[0].field_1602 = 1;
    }
    ttlMenuLoadParts(5);
    ttlMenuLoadBack(4);
    ttlMenuLoadDetail();
    ttlMenuLoadZoidBanner();
    ttlMenuLoadPersonBanner();
    ttlMenuLoadYesNo();
    dspLoadF = 0;
    return 220;
}
#endif

#ifdef ZOIDS_PORT64
s32 port_be_ui;
static int entry_route;

#include "../../port/src/localization.h"
void port_pilot_name(char *dst, int capacity, int id)
{
    port_disc_name(dst, capacity, "pilot", id, Tea_persondat[id].name,
                   battle_pilot_fallback({PilotBank::VS3, id}));
}

void port_zoid_name(char *dst, int capacity, int id)
{
    port_disc_name(dst, capacity, "zoid", id, Tea_zoiddat[id].name, nullptr);
}

void port_be_publish(void)
{
    struct PortBattleEntry b;
    s32 i;
    s16 who[2];
    b = PortBattleEntry();
    b.taken_row = -1;
    constexpr int pilot_limit = sizeof(GameSaveRecord::person_got) / sizeof(GameSaveRecord::person_got[0]);
    b.online = zoids_campaign_native_active();
    b.ready[0] = b.online && !squad_entry_available();
    if (b.online) {
        b.routes = squad_entry_routes();
        b.route = entry_route;
    }
    b.mode = menumode;
    b.cursor = menufarmcl[2];
    b.has_partner = (u8)menuZoidBattleModeSingleTeam == 1;
    for (i = 0; i < 6; i++)
        b.guide[i] = menutitleguide[i + 1];
    who[0] = IveSave[0].field_1600;
    who[1] = IveSave[0].field_1602;
    for (i = 0; i < 2; i++) {
        if (who[i] < 0 || who[i] >= pilot_limit)
            continue;
        port_pilot_name(b.name[i], sizeof b.name[i], who[i]);
        b.stat[i][0] = *(s16 *)&Tea_persondat[who[i]].name[0x20];
        b.stat[i][1] = *(s16 *)&Tea_persondat[who[i]].name[0x22];
        b.stat[i][2] = *(s16 *)&Tea_persondat[who[i]].name[0x24];
    }
    if (menumode == 5 || menumode == 6) {
        b.list_count = menufarmmh[menumode] > 8 ? 8 : menufarmmh[menumode];
        b.list_sel = menufarmsl[menumode];
        for (i = 0; i < b.list_count; i++) {
            s16 p = IveSave[0].persons[i + menufarmst[menumode]];
            if (p >= 0 && p < pilot_limit)
                port_pilot_name(b.list[i], sizeof b.list[i], p);
        }
    }
    port_ui_battle_entry(&b);
}

#endif

#ifdef ZOIDS_PORT64
s32 menufncZoidBattle_BattleMenuEntry_vs3(void)
{
    return menufncZoidBattle_BattleMenuEntry_impl(true);
}
#endif

#ifdef ZOIDS_PORT64
static int squad_pilot_entry()
{
    GameSaveRecord &draft = IveSave[0];
    menuZoidBattleModeSingleTeam = draft.single_team = 0;
    menumode = 5;
    int selected = 0;
    for (int i = 0; i < draft.person_count; ++i)
        if (draft.persons[i] == draft.field_1600) selected = i;
    menufarmst[5] = selected >= 8 ? selected - 7 : 0;
    menufarmsl[5] = selected - menufarmst[5];
    entry_route = 0;
    const int routes = squad_entry_routes();
    bool confirmed = false;
    OSReport("SQUAD: battle entry pilots=%d\n", draft.person_count);
    while (draft.person_count > 0) {
        zoids_campaign_tick();
        if (zoids_lobby_state() != ZOIDS_STATE_LOBBY) break;
        if (confirmed && squad_farm_ready()) {
            menumode = -1;
            menufncZoidBattle_BattleMenuReturn();
            if (!zoids_campaign_native_open()) break;
            return zoids_round_open_farm();
        }
        sPadAll();
        menu_sDispSetButton();
        if (!confirmed) {
            if (routes && (sPad1->field_51 || sPad1->field_52)) {
                entry_route = (entry_route + (sPad1->field_51 ? routes : 1)) % (routes + 1);
                SeSelectB();
            }
            selected = TEA_menufnc0(&menufarmsl[5], &menufarmst[5], menufarmmn[5], menufarmmh[5], 1, 1);
            menufarmcl[5] = draft.field_1604 = selected;
            draft.field_1600 = draft.persons[selected];
        }
        menu_BattleSet_HumanEntryPersonPartnerExit();
        menu_sDispBattleHumanEntry();
        if (sPad1->field_5E) break;
        if (!confirmed && sPad1->pressed_a && squad_entry_confirm(draft.field_1600, entry_route)) {
            confirmed = true;
            SeRet();
            TEA_VoiceOn((u8)draft.field_1600, 1);
        }
    }
    SeCancel();
    zoids_campaign_stop();
    const PortOnlineLobbySnapshot closed = {};
    port_main_menu_publish_online(&closed);
    GameMode.game_type = 9;
    return 9999;
}

s32 menufncZoidBattle_HumanBattleMenuEntry_vs3(void)
{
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
    if (zoids_campaign_native_active()) return squad_pilot_entry();
    ttl_HaveSortHuman_vs3(0);
    if (IveSave[0].person_count < 2) {
        OSReport("Battle entry requires two valid pilots\n");
        menufncZoidBattle_BattleMenuReturn();
        return 8;
    }
    menufarmmn[5] = menufarmmn[6] = IveSave[0].person_count;
    menufarmmh[5] = menufarmmh[6] = IveSave[0].person_count < 8 ? IveSave[0].person_count : 8;
    menufarmst[5] = menufarmst[6] = -1;
    IveSave[0].field_1604 = menufarmcl[5] = menufarmsl[5] = 0;
    IveSave[0].field_1606 = menufarmcl[6] = menufarmsl[6] = 1;
    IveSave[0].field_15F4 = IveSave[0].owned_zoids[0];
    IveSave[0].zoid_slot = 0;
    x = IveSave[0].field_1600 = (u8)IveSave[0].persons[0];
    y = IveSave[0].field_1602 = (u8)IveSave[0].persons[1];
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
        sPad2->field_47 = 0;
        sPad2->field_62 = 0;
        menu_sDispSetButton();
        menuSE_FLAG_L = menuSE_FLAG_R = menuSE_FLAG_D = 1;
        if (menumode == 2) {
            menuSE_FLAG_R = menuSE_FLAG_D = menufarmcl[2] != 2;
            menuSE_FLAG_L = menufarmcl[2] == 2;
        }
        if (menumode <= 2) {
            menufarmcl[menumode] = TEA_menufnc(&menufarmsl[menumode], &menufarmst[menumode], menufarmmn[menumode], menufarmmh[menumode]);
        }
        if (menumode >= 5) {
            menufarmcl[menumode] = TEA_menufnc0(&menufarmsl[menumode], &menufarmst[menumode], menufarmmn[menumode], menufarmmh[menumode], 1, 1);
        }
        if (menumode == 2 && menufarmcl[2] >= 2) {
            menufarmcl[2] = menufarmsl[2] = 2;
        }
        menu_BattleSet_HumanEntryPersonPartnerExit();
        ttl_batenthuman_detailsetparam();
        menu_sDispBattleHumanEntry();
        if (sPad1->field_5E) {
            if (menumode == 2) {
                if (menufarmcl[2] == 0) {
                    SeCancel();
                    menufarmsl[2] = 2;
                } else if (menufarmcl[2] == 1) {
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
                if ((u8)IveSave[0].persons[menufarmcl[5]] != IveSave[0].field_1602) {
                    IveSave[0].field_1600 = (u8)IveSave[0].persons[menufarmcl[5]];
                    x = IveSave[0].field_1600;
                    TEA_VoiceOn((u8)IveSave[0].field_1600, 1);
                }
                menumode = 2;
                break;
            case 6:
                SeRet();
                if ((u8)IveSave[0].persons[menufarmcl[6]] != IveSave[0].field_1600) {
                    IveSave[0].field_1602 = (u8)IveSave[0].persons[menufarmcl[6]];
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
        if (sPad1->field_5B && menumode == 2 && menufarmcl[2] == 1) {
            SeRet();
            y = IveSave[0].field_1602;
            menuZoidBattleModeSingleTeam = 0;
            IveSave[0].field_1602 = 0x39;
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

#endif
}
#endif
