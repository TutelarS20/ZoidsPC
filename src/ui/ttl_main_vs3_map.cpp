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

extern void OSReport(const char *format, ...);
extern s32 sReadLenPtr(char *path, void *buffer, s32 offset, s32 length);
extern ZoidState Zoid[16];
extern void PurgeArc2(void *archive);
extern GameModeState GameMode;
extern void *LoadArc2(char *path);
extern void *sReadFileU(char *path, s32 flags);
extern void *sReadFileLenU(char *path, s32 flags, s32 *length);
extern void *memcpy(void *dst, const void *src, u32 size);
extern int sprintf(char *buffer, const char *format, ...);
extern PadState * sPad1;
extern s32 dspLoadF;
extern void sPadAll(void);
extern void SeRet(void);
extern void debug11(void);
extern void gRefresh(void);
extern void SetAnimArc2(MenuArchive *archive, s32 anim, s32 loop);
extern s32 SeOn(s32 se);
extern void menufnc_MapInfo(s32 mode, s32 map);
extern MgState * mgP;
extern void *rdMapInfo(s32 mode, s32 map);
extern void hokyuu(s32 map);
extern void gClear(void);
extern "C++" s32 chkMapFly_vs3(s32 slot);
extern s32 enemyChara[2];
extern GameSaveRecord IveSave[9];
extern GameSaveRecord IveSaveFlag;
#include "../../port/src/net_zoids_campaign.h"
#define IveSave (zoids_campaign_native_records())
extern s32 enemyZoid[2];
extern u8 mgI[13056];
extern s32 menu_sDispMissionHokyu(u8 *info, MenuArchive *arc, s32 done);
void ttl_HaveAddParts(s16 save, s16 part);
void ttl_HaveAddZoid(s16 save, s16 zoid);
s32 vsZoidBig(void);
extern s32 anmN;
extern GameZoidEntry GameZoid[16];
extern BatMapEntry menu_BatMapData[37];
extern PersonDataEntry Tea_persondat[121];
extern void * yokoSeTBL;
extern void free(void *ptr);
#define lit_462 "menu/battle_menu/detail.dat"

#ifdef ZOIDS_PORT64
void menuZoidBattleSetStage_PersonSelect_vs3(s32 mode)
{
    if ((s8)IveSave[0].next_stage > 9) IveSave[0].next_stage = 0;
    s16 group = (s8)IveSave[0].next_stage * 4;
    s16 person = mode ? *(s16 *)((u8 *)&Tea_persondat[IveSave[0].field_1600] + 0x2e)
                      : (s8)IveSave[0].field_1C89 % 4;
    if (person < 0 || person > 3) person = 0;
    s16 map = group + person;
    rdMapInfo(0, map);
    IveSave[0].field_1C89 = map;
    GameZoid[5].field_58 = enemyChara[0];
    GameZoid[6].field_58 = enemyChara[1];
    GameMode.field_28 = menu_BatMapData[map].map;
    IveSave[0].map_no = menu_BatMapData[map].map;
    GameMode.map = (s8)IveSave[0].next_stage;
    GameMode.field_24 = person;
}
#endif

#ifdef ZOIDS_PORT64
void menu_sDispBattleMapInfo_vs3(u8 *info, u8 *flags, s32 sel, s32 anim, MenuArchive *obj, MenuArchive **arr)
{
    menu_sDispBattleMapInfo_impl(info, flags, sel, anim, obj, arr, 1);
}
#endif

#ifdef ZOIDS_PORT64
void StgLoad_vs3(s32 stage)
{
    static s16 stg[0x30];
    char path[0x108];
    for (s32 i = 0; i < sizeof(stg); ++i)
        ((u8 *)stg)[i] = 0;
    // VS3: unsure: the stage metadata has no shared port representation yet.
    stg[1] = 800;
    stg[3] = 3000;
    ((u8 *)stg)[0x10] = 1;
    if (stage >= 110 && stage <= 130)
        sprintf(path, "vs1/stage/st%02d.i", stage - 110);
    else
        sprintf(path, "stage/st%02d.i", stage);
    sReadLenPtr(path, stg, 0, sizeof(stg));
}
#endif

#ifdef ZOIDS_PORT64
void menufncZoidBattle_MapInfo_vs3(void)
{
    OSReport("=================================\n stage=%d , stage2=%d \n=======================================\n", GameMode.map, GameMode.field_24);
    menufnc_MapInfo(0, GameMode.field_24 + GameMode.map * 4);
}
#endif

#ifdef ZOIDS_PORT64
void loadMapInfo_vs3(void)
{
    s32 map;
    if (GameMode.game_type == 1) {
        s32 sub = GameMode.field_24;
        if (sub < 0) sub = 0;
        if (sub > 2) sub = 3;
        GameMode.field_24 = sub;
        map = GameMode.map * 4 + sub;
        if (GameMode.map != 100) rdMapInfo(0, map);
    } else if (GameMode.map != 100) {
        rdMapInfo(1, GameMode.map);
    }
}
#endif

#ifdef ZOIDS_PORT64
void yokoku2_vs3(s32 table, s32 map, s32 battle)
{
    yokoku2_impl(table, 1, map, battle);
}
void ttlMenu_sDispBattleNextYokok_vs3(void)
{
    gRefresh();
    gClear();
    sPadAll();
    sPad1->pressed_a = 0;
    enemyChara[0] = enemyChara[1] = -1;
    enemyZoid[0] = enemyZoid[1] = -1;
    ((ZoidState *)&((ZoidStateV2 *)Zoid)[6])->field_0028 = NULL;
    ((ZoidState *)&((ZoidStateV2 *)Zoid)[7])->field_0028 = NULL;
    yokoSeTBL = sReadFileU("menu/yokoku/se_yokoku.tbl", 0);
    yokoku2_vs3(GameMode.field_24 + GameMode.map * 4, GameMode.map, GameMode.field_24);
    if (yokoSeTBL != 0) free(yokoSeTBL);
    free(((ZoidState *)&((ZoidStateV2 *)Zoid)[6])->field_0028);
    free(((ZoidState *)&((ZoidStateV2 *)Zoid)[7])->field_0028);
    gRefresh();
    gClear();
    dspLoadF = 0;
    OSReport("end . battle yokok \n");
}
#endif

#ifdef ZOIDS_PORT64
void hokyuu_vs3(s32 map)
{
    (void)map;
    void *arc = LoadArc2((char *)lit_462);
    if (arc) { SetAnimArc2((MenuArchive *)arc, 5, 1); anmN = 1; }
    s32 done = 0, ret;
    SeOn(0x1d);
    do {
        ret = menu_sDispMissionHokyu(mgI, (MenuArchive *)arc, done);
        sPadAll();
        if (sPad1->field_5E || sPad1->pressed_a) done = 1;
    } while (!ret);
    SeRet();
    if (arc) PurgeArc2(arc);
    for (s32 i = 0; i < 2; ++i) {
        s32 v = *(s32 *)(mgI + 0x2aac + i * 4);
        if (v != -1) { ttl_HaveAddZoid(0, (s16)v); ttl_HaveAddZoid(4, (s16)v); }
    }
    for (s32 i = 0; i < 8; ++i) {
        s32 v = *(s32 *)(mgI + 0x2ab4 + i * 4);
        if (v > 0) { ttl_HaveAddParts(0, (s16)v); ttl_HaveAddParts(4, (s16)v); }
    }
    s32 v;
    if (*(s16 *)IveSave[0].field_1CA0 == 0) v = (s8)mgI[0x2ad9];
    else {
        v = (s8)mgI[0x2ada];
        if (v > 0) { ttl_HaveAddHuman_vs3(0, (s16)v, 3); ttl_HaveAddHuman_vs3(4, (s16)v, 3); }
        v = (s8)mgI[0x2adb];
    }
    if (v > 0) { ttl_HaveAddHuman_vs3(0, (s16)v, 3); ttl_HaveAddHuman_vs3(4, (s16)v, 3); }
}
#endif

#ifdef ZOIDS_PORT64
static s32 chk22_vs3(s32 map)
{
    u8 *info = (u8 *)rdMapInfo(1, map);
    if (!info) return 0;
    for (s32 i = 0; i < 2; ++i)
        if (*(s32 *)(info + 0x2aac + i * 4) != -1) return 1;
    for (s32 i = 0; i < 8; ++i)
        if (*(s32 *)(info + 0x2ab4 + i * 4) > 0) return 1;
    if (*(s16 *)IveSave[0].field_1CA0 == 0) return (s8)info[0x2ad9] > 0;
    return (s8)info[0x2ada] > 0 || (s8)info[0x2adb] > 0;
}
void ttlMenu_sDispMissionHokyu_vs3(void)
{
    debug11();
    OSReport("hokyu start   --------\n");
    if (chk22_vs3(GameMode.map) == 0) {
        OSReport("hokyu NON!! \n");
        return;
    }
    hokyuu(GameMode.map);
    OSReport("map no= %d\n", GameMode.map);
    gRefresh();
    gClear();
    debug11();
    dspLoadF = 0;
}
#endif

#ifdef ZOIDS_PORT64
s32 vsZoidStage_vs3(void)
{
    if (mgP == 0) return 1;
    if (mgP->field_321B && !IveSaveFlag.system_flags[1] && !IveSaveFlag.system_flags[2]) return 1;
    if (chkMapFly_vs3(0) || chkMapFly_vs3(1)) return 1;
    if (GameMode.game_type == 5 && (chkMapFly_vs3(2) || chkMapFly_vs3(3))) return 1;
    return mgP->field_3219 ? vsZoidBig() : 0;
}
#endif
}
#endif
