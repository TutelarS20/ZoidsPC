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
#include "../../port/src/net_zoids_rewards.h"
#include "../zoid/zoid_vs3.h"
#include "ttl_main_vs3_internal.h"

extern void OSReport(const char *format, ...);
extern void TeaBgm(s16 track);
extern ZoidState Zoid[16];
extern void PurgeArc2(void *archive);
extern GameModeState GameMode;
extern int sprintf(char *buffer, const char *format, ...);
extern HSD_JObj *GetChild(HSD_JObj *joint, s32 a, s32 b, s32 c, s32 d, s32 e);
extern s32 menudispyesnoflag;
extern s32 menudispyesnopoint;
extern u8 menuZoidBattleModeSingleTeam;
extern PadState * sPad1;
extern s32 dspLoadF;
extern void HSD_VISetBlack(s32 black);
extern void *memcpy(void *dst, const void *src, u32 size);
extern void menuSetTitle(s16 title);
extern void menuSetTitleButton(s16 button);
extern void sPadAll(void);
extern void SeRet(void);
extern s32 menufncZoidVsMenuEntry(void);
extern MenuArchive * menu_yesnop;
extern s32 vsyncN;
extern void HSD_StartRender(s32 pass);
extern void HSD_EndRender(void);
extern void HSD_SetZSortMode(s32 a, s32 b);
extern s32 HSD_CObjSetCurrent(HSD_CObj *cobj);
extern void HSD_CObjEndCurrent(void);
extern void HSD_LObjSetCurrentAll(HSD_LObj *lobj);
extern void HSD_LObjSetupInit(HSD_CObj *cobj);
extern void GXSetCullMode(s32 mode);
extern PadState * sPad3;
extern s32 menuCursor;
extern s32 menuParticles;
extern s32 menuretno;
extern void SetAnimArc2(MenuArchive *archive, s32 anim, s32 loop);
extern s32 jobjAnim(HSD_JObj *joint);
extern void sMakeMatrix(HSD_JObj *joint);
extern void jobjDisp(HSD_JObj *joint);
extern void sPutFontRect(char *text, HSD_JObj *a, HSD_JObj *b, GXColor color, GXColor shadow, s32 c, s32 d);
extern void infoStrMsg(char *msg);
extern void infoAddMan(s32 person);
extern int strcmp(const char *a, const char *b);
extern s32 fexist(char *path);
extern void clearFlagThinkVS(s32 save);
extern PadState * sPad2;
extern PadState * sPad4;
extern void SeSelectB(void);
extern s32 menuSE_FLAG_ON;
extern s32 menuSE_FLAG_U;
extern s32 menuSE_FLAG_D;
extern s32 menuSE_FLAG_L;
extern s32 menuSE_FLAG_R;
extern s32 VsBpLimit;
extern s32 menuanmend;
extern s16 menumode;
extern s32 vsZoidStage(void);
extern void menu_sDispVsEntry(void);
extern PadState sPad[4];
extern void SeCancel(void);
extern void menu_sDispVsFarm(void);
extern GameSaveRecord IveSave[9];
extern GameSaveRecord IveSaveFlag;
extern s16 flag_VsFarmEntryButton[2];
extern s32 zdCalcFarm(ZoidState *zoid, s32 a, s32 b, s32 c);
extern void menu_VsFarmMapLoad(s16 map);
extern s32 menuYesNoMask(s32 point, char *msg1, char *msg2, s32 pad1, s32 pad2, s32 pad3, s32 pad4);
extern s32 nextStage(void);
extern s32 backStage(void);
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
extern s32 flag_VsFarmEntryStageBattleExit;
extern u8 menucuranm[2];
extern s16 flag_VsFarmStageButton[2];
extern s16 flag_VsFarmBattleButton[2];
extern s16 flag_VsFarmExitButton[2];
extern s16 flag_VsFarmPlayer1Icon;
extern s16 flag_VsFarmPlayer2Icon;
extern void * menu1p_map;
extern s32 chkMapBP(s32 player);
extern s32 menuYesNo(s32 point, char *msg1, char *msg2);
extern void TEA_setvsync(void);
extern void ttl_SortZoidKind(s16 save, s16 kind);
void TeaMenuBGM(s16 setno);
void ttlMenuAllPurge(void);
void debugmenudraw(void);
void menuZoidBattleGoPartsOptSet_GameZoid(s16 gz, s16 save, s16 slot, s32 flag);
void addZoidsCustm(s32 save, s32 zoid);
void ttl_IveSaveSetZoidDefParts(s16 save, s16 slot, s16 zoid);
char *GetMenuMsgAdr(s16 msg);
s16 TEA_menufnc(s16 *a, s16 *b, s16 c, s16 d);
s16 TEA_menufnc2p(sptr a, sptr b, s16 c, s16 d);
void menu_TITLE_dispVs(s32 state);
s32 GetVsBpLimitTBL(void);
s32 GetVsBpLimit(void);
void configBak(void);
void configBakRet(void);
extern GameZoidEntry GameZoid[16];
extern s32 stage00;
extern PersonDataEntry Tea_persondat[121];
extern ZoidDataEntry Tea_zoiddat[300];
extern s32 vsMapMax;
extern const s32 vs3_vsBpLimitTBL[3];
extern s32 chkMapBP(s32 player);
extern void infoStrMsg(char *msg);
#define litJP_5845 "MenuZoidBattle Entry On\n"
#define ZF(z, T, off) (*(T *)((u8 *)(z) + (off)))

#ifdef ZOIDS_PORT64
void menuZoidVS_NonSaveData_InitData_vs3(s16 side)
{
    // VS III's default rosters, from custmVs and humanVs in its data section.
    static const s16 vs3CustmVs[30] = {
        231, 216, 214, 237, 212, 219, 223, 217, 226, 244,
        221, 227, 211, 234, 238, 224, 225,
        -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
    };
    static const s16 vs3HumanVs[12] = {
        95, 101, 0, 1, 2, 3, 61, 16, 47, 17, 59, 60
    };
    char text[84];
    s16 unused = 0;
    s32 size = sizeof(GameSaveRecord);
    s16 slot = 0;
    s16 i = 0;
    s16 j = 0;

    sprintf(text, "ZOIDS1V%01d.TEA", slot);
    OSReport(lit_1341, text);
    IveSave[side].money = 30000;
    IveSave[side].zoid_list_count = 0;
    IveSave[side].field_1A0F = 0;
    IveSave[side].has_data = 0;
    for (i = 0; i < 300; i++) {
        IveSave[side].zoid_list[i] = i;
        IveSave[side].zoid_got[i] = 1;
        IveSave[side].zoid_list_count++;
        IveSave[side].field_1A0F++;
    }
    for (i = 0; i < 30; i++)
        IveSave[side].owned_zoids[i] = -1;
    for (i = 0; i < 30; i++) {
        if (vs3CustmVs[i] != -1) {
            IveSave[side].zoid_field_0AD2[i] = 0;
            IveSave[side].owned_zoids[i] = vs3CustmVs[i];
        }
    }
    IveSave[side].person_count = 0;
    IveSave[side].field_1689 = 0;
    IveSave[side].field_1688 = 0;
    for (i = 0; i < 119; i++) {
        IveSave[side].person_got[i] = 0;
        IveSave[side].persons[i] = -1;
        for (j = 0; j < 12; j++) {
            if (i == vs3HumanVs[j]) {
                IveSave[side].person_got[i] = 1;
                IveSave[side].field_1688++;
                IveSave[side].field_1689++;
                IveSave[side].persons[IveSave[side].person_count] = i;
                IveSave[side].person_count++;
            }
        }
    }
    clearFlagThinkVS(side);
    addZoidsCustm(side, 197);
    addZoidsCustm(side, 198);
    if (IveSaveFlag.system_flags[6]) {
        addZoidsCustm(side, 0xB8);
        addZoidsCustm(side, 0xB9);
        addZoidsCustm(side, 0xBA);
    }
    if (IveSaveFlag.system_flags[48] > 4)
        addZoidsCustm(side, 0x89);
    if (IveSaveFlag.system_flags[48] > 3)
        addZoidsCustm(side, 0xC2);
    if (IveSaveFlag.system_flags[48] > 2)
        addZoidsCustm(side, 0xC4);
    // VS presets can use different IDs and stats from their catalog originals.
    // Offer each missing base once, reserving space for every variant first.
    int variants = 0;
    while (port_vs_variant_id(variants) >= 0) ++variants;
    for (i = 0; i < variants; ++i) {
        const int base = port_vs_base_id(port_vs_variant_id(i));
        for (j = 0; j < 30 && IveSave[side].owned_zoids[j] != -1; ++j)
            if (IveSave[side].owned_zoids[j] == base) break;
        if (j < 30 - variants && IveSave[side].owned_zoids[j] == -1)
            addZoidsCustm(side, base);
    }
    for (i = 0; i < variants; ++i) {
        const int id = port_vs_variant_id(i);
        if (IveSave[side].owned_zoids[29] != -1) {
            OSReport("mods: VS roster full, skipped %d\n", id);
            continue;
        }
        addZoidsCustm(side, id);
    }
    for (i = 0; i < 30; i++) {
        IveSave[side].zoid_color[i] = 0;
        for (j = 0; j < 28; j++)
            IveSave[side].zoid_parts[i][j] = -1;
    }
    IveSave[side].owned_zoid_count = 0;
    for (i = 0; i < 30; i++) {
        j = IveSave[side].owned_zoids[i];
        if (j != -1) {
            sprintf(text, lit_1342, Tea_zoiddat[j].file);
            if (fexist(text) == 1)
                IveSave[side].owned_zoid_count++;
            else
                IveSave[side].owned_zoids[i] = -1;
        }
    }
    for (i = 0; i < IveSave[side].owned_zoid_count; i++)
        ttl_IveSaveSetZoidDefParts(side, i, IveSave[side].owned_zoids[i]);
    if (IveSaveFlag.system_flags[1]) {
        ttl_HaveAddHuman_vs3(side, 0x48, 3);
        ttl_HaveAddHuman_vs3(side, 0x4A, 3);
        ttl_HaveAddHuman_vs3(side, 0x4C, 3);
        ttl_HaveAddHuman_vs3(side, 0x4D, 3);
        ttl_HaveAddHuman_vs3(side, 0x60, 3);
        ttl_HaveAddHuman_vs3(side, 0x61, 3);
        ttl_HaveAddHuman_vs3(side, 0x62, 3);
        ttl_HaveAddHuman_vs3(side, 99, 3);
        ttl_HaveAddHuman_vs3(side, 100, 3);
        OSReport("add-c VS-flag-1\n");
    }
    if (IveSaveFlag.system_flags[2]) {
        ttl_HaveAddHuman_vs3(side, 0x48, 3);
        ttl_HaveAddHuman_vs3(side, 0x4A, 3);
        ttl_HaveAddHuman_vs3(side, 0x4C, 3);
        ttl_HaveAddHuman_vs3(side, 0x4D, 3);
        ttl_HaveAddHuman_vs3(side, 0x60, 3);
        ttl_HaveAddHuman_vs3(side, 0x61, 3);
        ttl_HaveAddHuman_vs3(side, 0x62, 3);
        ttl_HaveAddHuman_vs3(side, 99, 3);
        ttl_HaveAddHuman_vs3(side, 100, 3);
        OSReport("add-c VS-flag-1\n");
    }
    if (IveSaveFlag.system_flags[4]) {
        ttl_HaveAddHuman_vs3(side, 0x6F, 3);
        ttl_HaveAddHuman_vs3(side, 0x70, 3);
        ttl_HaveAddHuman_vs3(side, 0x74, 3);
    }
    if (IveSaveFlag.system_flags[5]) {
        ttl_HaveAddHuman_vs3(side, 0x71, 3);
        ttl_HaveAddHuman_vs3(side, 0x72, 3);
        ttl_HaveAddHuman_vs3(side, 0x73, 3);
    }
    if (IveSaveFlag.system_flags[6]) {
        ttl_HaveAddHuman_vs3(side, 0x76, 3);
    }
    ttl_HaveSortHuman_vs3(side);
    IveSave[side].field_1600 = IveSave[side].persons[0];
    IveSave[side].field_1602 = IveSave[side].persons[1];
    IveSave[side].field_15F4 = IveSave[side].owned_zoids[0];
    IveSave[side].zoid_slot = 0;
    IveSave[side].field_15FA = IveSave[side].owned_zoids[1];
    IveSave[side].partner_slot = 1;
    IveSave[side].owned_part_count = 0;
    for (i = 0; i < 450; i++)
        IveSave[side].owned_parts[i] = -1;
    IveSave[side].shop_count = 0;
    for (i = 0; i < 450; i++) {
        IveSave[side].shop_flag[i] = 1;
        IveSave[side].shop_count++;
    }
    OSReport("MemCard_NonSaveDataInit_VS\n");
}

/* VS III string data (ann-vs3): "_579" is an empty string (the menuYesNo "yes" label) and
   "_5843" is the single-character "A" (the "no" label of the insufficient-BP dialog). */
#define lit_579 ""
#define lit_5843 "A"

s32 menufncZoidVsMenu_vs3(void)
{
    s32 i = 0;
    s16 j = 0;
    s32 player = 0;
    s32 mapbp = 0;
    s32 bVar1 = 0;
    s8 cVar2 = 0;
    char *msg = 0;

    configBak();
    menuCursor = 0;
    menuParticles = 0;
    vsMapMax = 99;
    menumode = 0;
    for (i = 0; i < 20; i++) {
        menumodeanm[i] = 0;
    }
    for (i = 0; i < 20; i++) {
        menufarmanm[i] = 2;
        menufarmanmold[i] = 2;
    }
    OSReport("MenuZoidVs\n");
    vsyncN = 0;
    flag_VsFarmPlayer1Icon = 0;
    flag_VsFarmPlayer2Icon = 2;
    TeaMenuBGM(4);
    menuSetTitle(0);
    OSReport("title aaaaa");
    menuSetTitleButton(11);
    TEA_setvsync();
    menufarmmode = 0;
    menumodeanm[0] = 0;
    menufarmanm[0] = 0;
    menufarmcl[0] = 0;
    menufarmsl[0] = 0;
    menufarmst[0] = 0;
    menufarmmh[0] = 3;
    menufarmmn[0] = 3;
    menufarmcl[1] = 0;
    menufarmsl[1] = 0;
    menufarmst[1] = 0;
    menufarmmh[1] = 3;
    menufarmmn[1] = 3;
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
    stage00 = -1;
    nextStage();
    menu_VsFarmMapLoad(stage00);
    flag_VsFarmEntryButton[1] = 0;
    flag_VsFarmEntryButton[0] = 1;
    flag_VsFarmStageButton[1] = 0;
    flag_VsFarmStageButton[0] = 1;
    flag_VsFarmBattleButton[1] = 0;
    flag_VsFarmBattleButton[0] = 1;
    flag_VsFarmExitButton[1] = 0;
    flag_VsFarmExitButton[0] = 1;
    flag_VsFarmEntryStageBattleExit = 1;
    for (i = 1; i < 10; i++) {
        menufarmanm[i] = 0;
    }
    memcpy(&IveSave[4], &IveSave[0], sizeof(GameSaveRecord));
    ttl_SortZoidKind(0, 5);
    ttl_SortZoidKind(1, 5);
    menumodeanm[0] = 1;
    menufarmanm[0] = 0;
    for (i = 1; i < 8; i++) {
        menumodeanm[i] = 1;
        menufarmanm[i] = 0;
    }
    menucuranm[0] = 1;
    OSReport("VsFarm 01 \n");
    dspLoadF = 0;
    do {
        do {
            if (vsZoidStage()) {
                nextStage();
                menu_VsFarmMapLoad(stage00);
            }
            sPadAll();
            for (j = 0; j < 2; j++) {
                menuSE_FLAG_R = (menufarmcl[j] == 1);
                menuSE_FLAG_L = (menufarmcl[j] == 1);
                if (j == 0 && menufarmcl[0] != 3) {
                    menufarmcl[0] = TEA_menufnc(&menufarmsl[0], &menufarmst[0], menufarmmn[0], menufarmmh[0]);
                }
                if (j == 1 && menufarmcl[1] != 3) {
                    if ((u8)menuZoidBattleModeSingleTeam == 0) {
                        menuSE_FLAG_ON = 0;
                    }
                    menufarmcl[1] = TEA_menufnc2p((sptr)&menufarmsl[1], (sptr)&menufarmst[1], menufarmmn[1], menufarmmh[1]);
                }
            }
            menu_sDispVsFarm();
        } while ((u8)menuZoidBattleModeSingleTeam == 0 &&
                 (sPad2->field_5E || sPad2->pressed_a || sPad2->field_5A || sPad2->field_59));
        if (sPad1->field_5E == 0 && sPad2->field_5E == 0)
            goto vs3_menu_buttons;
        if (menufarmcl[0] == 3 && sPad1->field_5E) {
            menufarmcl[0] = 2;
            goto vs3_menu_buttons;
        }
        if (menufarmcl[1] == 3 && sPad2->field_5E) {
            menufarmcl[1] = 2;
            goto vs3_menu_buttons;
        }
        SeCancel();
        cVar2 = sPad1->field_5E;
        bVar1 = (sPad2->field_5E == 0);
        menudispyesnoflag = 1;
        menudispyesnopoint = 1;
        do {
            sPadAll();
            if (bVar1) {
                sPad2->pressed_a = 0;
                sPad3->pressed_a = 0;
                sPad4->pressed_a = 0;
            }
            if (!bVar1 || cVar2 == 0) {
                sPad1->pressed_a = 0;
                sPad3->pressed_a = 0;
                sPad4->pressed_a = 0;
            }
            msg = GetMenuMsgAdr(100);
            menudispyesnopoint = menuYesNoMask(menudispyesnopoint, lit_579, msg, bVar1, !bVar1 || cVar2 == 0, 0, 0);
            menu_sDispVsFarm();
        } while (sPad1->pressed_a == 0 && sPad2->pressed_a == 0);
        menudispyesnoflag = 0;
        SeRet();
        if (menudispyesnopoint != 0) {
            if (menu1p_map != (void *)0) {
                PurgeArc2(menu1p_map);
                menu1p_map = 0;
            }
            TeaBgm(-1);
            ttlMenuAllPurge();
            menuretno = 8;
            GameMode.field_38 = 1;
            return 8;
 vs3_menu_buttons:
            if (menufarmcl[0] == 2 && sPad1->pressed_a)
                menufarmcl[0] = 3;
            if (menufarmcl[1] == 2 && sPad2->pressed_a)
                menufarmcl[1] = 3;
            for (i = 0; i < 2; i++) {
                player = i;
                if ((u8)menuZoidBattleModeSingleTeam == 0)
                    player = 0;
                mapbp = chkMapBP(i);
                if (menufarmcl[player] == 3 && mapbp != 0)
                    break;
            }
            if (i == 2) {
                if ((u8)menuZoidBattleModeSingleTeam == 0 && menufarmcl[0] == 3)
                    menufarmcl[1] = 3;
                if (menufarmcl[0] == 3 && menufarmcl[1] == 3) {
                    SeRet();
                    IveSave[0].single_team = menuZoidBattleModeSingleTeam;
                    if ((u8)menuZoidBattleModeSingleTeam == 0)
                        GameMode.game_type = 3;
                    if ((u8)menuZoidBattleModeSingleTeam == 1)
                        GameMode.game_type = 2;
                    for (i = 0; i < 10; i++) {
                        GameZoid[i].type = -1;
                    }
                    menuZoidBattleGoPartsOptSet_GameZoid(0, 0, IveSave[0].zoid_slot, 0);
                    menuZoidBattleGoPartsOptSet_GameZoid(5, 1, IveSave[1].zoid_slot, 0);
                    menu_TITLE_dispVs(0);
                    HSD_VISetBlack(1);
                    menu_sDispVsFarm();
                    if (menu1p_map != (void *)0) {
                        PurgeArc2(menu1p_map);
                        menu1p_map = 0;
                    }
                    GameMode.field_28 = stage00;
                    GameMode.map = stage00;
                    memcpy(&IveSave[4], &IveSave[0], sizeof(GameSaveRecord));
                    memcpy(&IveSave[5], &IveSave[1], sizeof(GameSaveRecord));
                    GameMode.win = 1;
                    TeaBgm(-1);
                    ttlMenuAllPurge();
                    configBakRet();
                    menuretno = 0x270f;
                    return 210;
                }
                if ((menufarmcl[0] == 0 && sPad1->pressed_a) || (menufarmcl[1] == 0 && sPad2->pressed_a)) {
                    SeRet();
                    menuanmend = 0;
                    OSReport((char *)litJP_5845);
                    menu_TITLE_dispVs(0);
                    menufncZoidVsMenuEntry();
                    menuSetTitle(0);
                    menuSetTitleButton(11);
                    menu_sDispVsFarm();
                    menufarmcl[0] = 0;
                    menufarmsl[0] = 0;
                    menufarmst[0] = 0;
                    menufarmmh[0] = 3;
                    menufarmmn[0] = 3;
                    menufarmcl[1] = 0;
                    menufarmsl[1] = 0;
                    menufarmst[1] = 0;
                    menufarmmh[1] = 3;
                    menufarmmn[1] = 3;
                } else if ((menufarmcl[0] == 1 && sPad1->field_5A) || (menufarmcl[1] == 1 && sPad2->field_5A)) {
                    nextStage();
                    GameMode.field_28 = stage00;
                    menu_VsFarmMapLoad(GameMode.map);
                } else if ((menufarmcl[0] == 1 && sPad1->field_59) || (menufarmcl[1] == 1 && sPad2->field_59)) {
                    backStage();
                    GameMode.field_28 = stage00;
                    menu_VsFarmMapLoad(GameMode.map);
                }
            } else {
                menufarmcl[player] = 2;
                SeRet();
                menudispyesnopoint = 1;
                menudispyesnoflag = 1;
                do {
                    sPadAll();
                    menuSE_FLAG_L = 0;
                    menuSE_FLAG_R = 0;
                    msg = GetMenuMsgAdr(0xe);
                    menudispyesnopoint = menuYesNo(menudispyesnopoint, msg, lit_5843);
                    menu_sDispVsFarm();
                } while (sPad[player].pressed_a == 0);
                menudispyesnoflag = 0;
                sPadAll();
            }
        }
    } while (1);
}

// Unmapped VS3 globals defined for linkage
s32 menuSE_FLAG_ON = 0; /* VS3 menu sound-effect enable flag */
s32 menuSE_FLAG_U = 0;  /* VS3 menu sound-effect up flag */
s32 menuSE_FLAG_D = 0;  /* VS3 menu sound-effect down flag */
/* menuSE_FLAG_L and menuSE_FLAG_R are already defined in (D) */
static const char _1424[] = "New pilot\r\n%s\r\nhas joined.\r\n "; /* VS3 infoAddMan format string */
static const char _5843[] = "A";   /* VS3 bpError secondary yes/no string */

s32 Tea_compare(char *a, char *b, s32 length)
{
    (void)length;
    return strcmp(a, b);
}

void menuseon_up(void)
{
    if (menuSE_FLAG_ON != 0) {
        if (menuSE_FLAG_U != 0) {
            SeSelectB();
        }
        menuSE_FLAG_U = 1;
    }
}

void menuseon_down(void)
{
    if (menuSE_FLAG_ON != 0) {
        if (menuSE_FLAG_D != 0) {
            SeSelectB();
        }
        menuSE_FLAG_D = 1;
    }
}

void menuseon_left(void)
{
    if (menuSE_FLAG_ON != 0) {
        if (menuSE_FLAG_L != 0) {
            SeSelectB();
        }
        menuSE_FLAG_L = 1;
    }
}

void menuseon_right(void)
{
    if (menuSE_FLAG_ON != 0) {
        if (menuSE_FLAG_R != 0) {
            SeSelectB();
        }
        menuSE_FLAG_R = 1;
    }
}

void infoAddMan(s32 person)
{
    char buf[516];

    sprintf(buf, _1424, Tea_persondat[person].name);
    infoStrMsg(buf);
}

s32 GetVsBpLimitTBL(void)
{
    if (2 < VsBpLimit)
        VsBpLimit = 0;
    return VsBpLimit;
}

void infoStrMsg(char *msg)
{
    GXColor white = { 255, 255, 255, 255 };
    GXColor clear = { 0, 0, 0, 0 };
    HSD_JObj *j;
    HSD_JObj *rect;
#ifdef ZOIDS_PORT64
    s32 port_ui = port_ui_game_ready() && !port_ui_dialogs_off();
#endif

    if (menu_yesnop == NULL)
        OSReport("[menu_yesnop] not loaded\n");
    if (menu_yesnop != NULL)
        SetAnimArc2(menu_yesnop, 2, 0);
    sPadAll();
    do {
        sPadAll();
        if (menu_yesnop != NULL) {
            j = menu_yesnop->joints[2];
            if (j != NULL) {
                if (jobjAnim(j) != 0) {
                    SetAnimArc2(menu_yesnop, 2, 1);
                    jobjAnim(j);
                }
                sMakeMatrix(j);
                HSD_StartRender(0);
                HSD_SetZSortMode(1, 1);
                if (HSD_CObjSetCurrent(menu_yesnop->cobj) != 0) {
                    BL_MENU_CAMERA("message");
                    HSD_LObjSetCurrentAll(menu_yesnop->lobj);
                    HSD_LObjSetupInit(menu_yesnop->cobj);
                    GXSetCullMode(2);
#ifdef ZOIDS_PORT64
                    if (port_ui) {
                        struct PortMessage m;
                        m.kind = 1;
                        m.buttons = 0;
                        m.yes = 0;
                        port_dialog_text(m.text, msg, sizeof(m.text));
                        port_ui_message(&m);
                    }
                    if (!port_ui || port_dbg_int("native_text")) {
#endif
                    jobjDisp(GetChild(menu_yesnop->joints[2], 0, -1, -1, -1, -1));
                    rect = GetChild(menu_yesnop->joints[2], 0, 2, 0, -1, -1);
                    sPutFontRect(msg, GetChild(menu_yesnop->joints[2], 0, 2, -1, -1, -1), rect, white, clear, 0, 2);
#ifdef ZOIDS_PORT64
                    }
#endif
                    HSD_CObjEndCurrent();
                    GXSetCullMode(2);
                }
                HSD_EndRender();
                debugmenudraw();
            }
        }
    } while (sPad1->pressed_a == 0);
}

s32 GetVsBpLimit(void)
{
    s32 idx;

    idx = GetVsBpLimitTBL();
    return vs3_vsBpLimitTBL[idx];
}

void bpError(s32 pad)
{
    char *msg;

    menudispyesnoflag = 1;
    do {
        sPadAll();
        msg = GetMenuMsgAdr(0xe);
        menudispyesnopoint = menuYesNoMask(menudispyesnopoint, msg, (char *)_5843, 0, 0, 0, 0);
        menu_sDispVsEntry();
    } while (sPad[pad].pressed_a == 0);
    menudispyesnoflag = 0;
    sPadAll();
    SeRet();
}

s32 chkCstmBP(s32 player, s32 slot)
{
    s32 limit;
    ZoidState *zoid;

    limit = GetVsBpLimit();
    if (limit == 0) {
        return 0;
    }
    zoid = (ZoidState *)&((ZoidStateV2 *)Zoid)[player];
    if (ZF(zoid, s32, 0x40) == 0) {
        ZF(zoid, s32, 0x40) = 1;
    }
    zdCalcFarm(zoid, player, slot, 0);
    if (ZF(zoid, s32, 0x40) == 1) {
        ZF(zoid, s32, 0x40) = 0;
    }
    if (limit < ZF(zoid, s32, 0x20F8)) {
        return 1;
    }
    return 0;
}

s32 chkMapBP(s32 player)
{
    s32 limit;
    ZoidState *zoid;

    limit = GetVsBpLimit();
    if (limit == 0) {
        return 0;
    }
    zoid = (ZoidState *)&((ZoidStateV2 *)Zoid)[player];
    if (ZF(zoid, s32, 0x40) == 0) {
        ZF(zoid, s32, 0x40) = 1;
    }
    zdCalcFarm(zoid, player, -1, -2);
    if (ZF(zoid, s32, 0x40) == 1) {
        ZF(zoid, s32, 0x40) = 0;
    }
    if (limit < ZF(zoid, s32, 0x20F8)) {
        return 1;
    }
    return 0;
}

void ttl_HaveAddHuman_vs3(s16 save, s16 id, s32 flag)
{
    s16 i = 0;

    if (flag != 0 && id >= 0 && id < 120 && IveSave[save].person_count < 120
        && IveSave[save].person_got[id] == 0) {
        IveSave[save].person_got[id] = 1;
        for (i = 0; i < IveSave[save].person_count; i++) {
            if (id == IveSave[save].persons[i])
                return;
        }
        if (flag == 1 && !zoids_native_rewards_silent()) {
            infoAddMan(id);
        }
        IveSave[save].field_1688++;
        IveSave[save].field_1689++;
        IveSave[save].persons[IveSave[save].person_count] = (s8)id;
        IveSave[save].person_count++;
        OSReport("add man %d ---------------------------------\n", id);
    }
}

void ttl_HaveSortHuman_vs3(s16 save)
{
    s16 i = 0;
    s16 j = 0;
    s8 tmp = 0;

    for (i = 0; i < IveSave[save].person_count; i++) {
        if (IveSave[save].persons[i] < 0 || IveSave[save].persons[i] >= 120) {
            IveSave[save].persons[i] = IveSave[save].persons[IveSave[save].person_count - 1];
            IveSave[save].persons[IveSave[save].person_count - 1] = -1;
            IveSave[save].person_count--;
        }
    }
    for (j = 0; j < IveSave[save].person_count; j++) {
        for (i = 0; i < IveSave[save].person_count - 1; i++) {
            if (IveSave[save].persons[i + 1] < IveSave[save].persons[i]) {
                tmp = IveSave[save].persons[i];
                IveSave[save].persons[i] = IveSave[save].persons[i + 1];
                IveSave[save].persons[i + 1] = tmp;
            }
        }
    }
    for (j = 0; j < IveSave[save].person_count; j++) {
        for (i = 0; i < IveSave[save].person_count - 1; i++) {
            if (Tea_persondat[(u8)IveSave[save].persons[i + 1]].order <
                Tea_persondat[(u8)IveSave[save].persons[i]].order) {
                tmp = IveSave[save].persons[i];
                IveSave[save].persons[i] = IveSave[save].persons[i + 1];
                IveSave[save].persons[i + 1] = tmp;
            }
        }
    }
}

#endif
}
#endif
