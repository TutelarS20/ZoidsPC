#ifdef ZOIDS_PORT64
#include "../../port/src/port_menu_scope.h"
extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "types.h"
#include "zoids_battle_starters.h"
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
#include "../../port/src/net_zoids_rewards.h"
#include "../zoid/zoid_vs3.h"
#include "ttl_main_vs3_internal.h"

extern GameModeState GameMode;
extern int sprintf(char *buffer, const char *format, ...);
extern void batFlag(void);
extern s16 menusaveloadslot;
extern void infoAddZoid(s32 zoid);
extern s32 bitTBL[];
extern void menuZoidBattle_SaveData_AddData(void);
extern s32 fexist(char *path);
extern char *strcpy(char *dst, const char *src);
extern char * MC_FILENAME_MSG;
extern s32 TEA_mcLoadFile0(s32 slot, s32 file, s32 record);
extern s16 MemCardKeepBlock;
extern s32 TEA_mcSaveFile0(s32 slot, s32 file, s32 record);
extern void TEA_mcMsg(s32 slot, s32 msg);
extern s32 ZoidFileBroken;
extern s32 MemCardFreeSize;
extern s32 MemCardFreeDir;
extern s32 TEA_mcFileMountExist(s32 slot, char *name);
extern s32 CARDFreeBlocks(s32 chan, s32 *bytes, s32 *files);
extern void *rdMapInfo(s32 mode, s32 map);
extern GameSaveRecord IveSave[9];
extern GameSaveRecord IveSaveFlag;
extern BatMapEntry menu_MisMapData[60];
void addZoidsCustm(s32 save, s32 zoid);
void clearFlagThink(s32 save, s32 mode);
void iveClear(s32 save);
void ttl_IveSaveSetZoidDefParts(s16 save, s16 slot, s16 zoid);
void ttlMenuSaveDataSetFileName(s16 a, s16 b);
void configGet(void);
extern char menusaveloadfilename[30];
extern ZoidDataEntry Tea_zoiddat[300];

#ifdef ZOIDS_PORT64
void ttlMain_BattleFlagChkSet_vs3(void)
{
    if (GameMode.win == 2) {
        if (GameMode.map >= 9)
            IveSaveFlag.system_flags[0] = 1;
        if (IveSaveFlag.system_flags[3] == 1 && IveSaveFlag.system_flags[0] == 1)
            IveSaveFlag.system_flags[8] = 1;
        batFlag();
    }
}
#endif

#ifdef ZOIDS_PORT64
void addZoids_vs3_mode(s32 save, s32 zoid, s32 mode)
{
    if (!mode || zoid < 0 || zoid >= 300) return;
    s32 i;
    for (i = 0; i < (u8)IveSave[save].zoid_list_count; ++i)
        if (IveSave[save].zoid_got[i] && IveSave[save].zoid_list[i] == zoid) return;
    if (i < 300) {
        if (mode == 1 && !zoids_native_rewards_silent()) infoAddZoid(zoid);
        IveSave[save].zoid_list[i] = (s16)zoid;
        IveSave[save].zoid_got[i] = 1;
        IveSave[save].zoid_list_count++;
        IveSave[save].field_1A0F++;
    }
}
void addZoids_vs3(s32 save, s32 zoid)
{
    // VS3: unsure: legacy two-argument callers do not supply the VS III notification mode.
    addZoids_vs3_mode(save, zoid, 1);
}
#endif

#ifdef ZOIDS_PORT64
void clearFlagThink_vs3(s32 save, s32 mode)
{
    /* Story unlock rows 36..39, from VS III DOL 0x80145014 / 0x80145ce4.
       Rows 0..35 contain only -1. */
    static const s16 zoids[4][20] = {
        {25,26,39,58,62,67,72,76,85,105,106,107,111,112,164,165,168,-1,-1,-1},
        {17,38,42,82,89,97,161,162,163,177,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1},
        {41,46,49,51,96,108,116,117,118,173,181,187,138,-1,-1,-1,-1,-1,-1,-1},
        {69,119,121,122,123,124,152,153,154,158,159,176,178,189,115,191,-1,-1,-1,-1}
    };
    static const s16 people[4][16] = {
        {4,5,6,7,8,9,10,11,12,13,14,62,27,28,29,30},
        {18,19,20,21,22,23,24,25,26,31,32,35,36,-1,-1,-1},
        {33,34,37,38,39,40,63,64,65,66,67,-1,-1,-1,-1,-1},
        {101,102,103,104,105,106,107,108,109,110,117,-1,-1,-1,-1,-1}
    };
    for (s32 stage = 0; stage < 40; ++stage) {
        s32 index = stage / 8;
        s32 mask = bitTBL[stage % 8];
        const bool bonus = stage >= 36 && port_cheat_all() && !zoids_native_rewards_silent();
        if (!bonus && !(IveSaveFlag.system_flags[index + 10] & mask)) continue;
        s32 seen = IveSaveFlag.system_flags[index + 30] & mask;
        if (mode == 8 || bonus) seen = 1;
        else IveSaveFlag.system_flags[index + 30] |= mask;
        if (stage >= 36 && (mode == 1 || mode == 8))
            for (s32 i = 0; i < 20; ++i)
                if (zoids[stage - 36][i] != -1)
                    addZoids_vs3_mode(save, zoids[stage - 36][i], seen ? 3 : 1);
        if (mode == 8 && stage == 37) {
            addZoids_vs3_mode(save, 131, seen ? 3 : 1);
            addZoids_vs3_mode(save, 136, seen ? 3 : 1);
            addZoids_vs3_mode(save, 134, seen ? 3 : 1);
        } else if (mode == 8 && stage == 38) {
            addZoids_vs3_mode(save, 129, seen ? 3 : 1);
            addZoids_vs3_mode(save, 132, seen ? 3 : 1);
            addZoids_vs3_mode(save, 133, seen ? 3 : 1);
            addZoids_vs3_mode(save, 135, seen ? 3 : 1);
        }
        if (stage >= 36 && (mode == 1 || mode == 2 || mode == 3))
            for (s32 i = 0; i < 16; ++i)
                if (people[stage - 36][i] != -1)
                    ttl_HaveAddHuman_vs3(save, people[stage - 36][i], seen ? 3 : 1);
    }
}
#endif

#ifdef ZOIDS_PORT64
static s32 ttlChkFlagCopy_local_vs3(s32 src, s32 dst)
{
    s8 value = IveSaveFlag.system_flags[src];
    if (!value) return 0;
    if (IveSaveFlag.system_flags[dst] == value) return 3;
    IveSaveFlag.system_flags[dst] = value;
    return 1;
}
static s32 ttlChkFlagRank_local_vs3(s32 rank)
{
    if (IveSaveFlag.system_flags[48] < rank) return 0;
    return IveSaveFlag.system_flags[43] < rank ? 1 : 3;
}
void menuZoidBattle_NonSaveData_InitData_vs3(void)
{
    static const s16 excluded[] = { 17, 25, 26, 38, 39, 41, 42, 46, 49, 51, 58, 62, 67, 69, 72, 76, 82, 85, 89, 93, 96, 97, 105, 106, 107, 108, 111, 112, 115, 116, 117, 118, 119, 121, 122, 123, 124, 127, 129, 131, 132, 133, 134, 135, 136, 137, 138, 139, 142, 145, 146, 152, 153, 154, 155, 156, 157, 158, 159, 161, 162, 163, 164, 165, 166, 167, 168, 169, 171, 172, 173, 174, 176, 177, 178, 179, 181, 182, 183, 184, 185, 186, 187, 188, 189, 191, 192, 193, 194, 195, 196, 199, 211, 212, 213, 214, 215, 216, 217, 218, 219, 221, 222, 223, 224, 225, 226, 227, 228, 229, 230, 231, 232, 233, 234, 235, 236, 237, 238, 239, 241, 242, 243, 244, 251, 252, 253, 254, 261, 262, 263, 264, 265, 266, 267, 268, 269, 270, 271, 272, 273, 274, 275, 276, 277, 278, 279 };
    static const s16 people[] = { VS3_STARTING_PILOTS };
    static const s16 initial[] = { VS3_STARTING_ZOIDS };
    GameSaveRecord *r = &IveSave[0];
    char text[80];
    iveClear(0);
    r->money = VS3_STARTING_BP; r->has_data = 0;
    r->zoid_list_count = 0; r->field_1A0F = 0;
    for (s32 i = 0; i < 300; ++i) { r->zoid_list[i] = -1; r->zoid_got[i] = 0; }
    s32 count = 0;
    for (s32 i = 0; i < 300; ++i) {
        bool blocked = false;
        for (s32 j = 0; j < (s32)(sizeof(excluded)/sizeof(excluded[0])); ++j)
            if (excluded[j] == i) { blocked = true; break; }
        if (!blocked && Tea_zoiddat[i].field_50) {
            r->zoid_list[count] = i; r->zoid_got[count++] = 1;
            r->zoid_list_count++; r->field_1A0F++;
        }
    }
    for (s32 i = 0; i < 50; ++i) r->system_flags[i] = 0;
    for (s32 i = 0; i < 30; ++i) {
        r->owned_zoids[i] = i < 4 ? initial[i] : -1;
        r->zoid_field_0AD2[i] = 0; r->zoid_color[i] = 0;
        for (s32 j = 0; j < 28; ++j) r->zoid_parts[i][j] = -1;
    }
    r->person_count = r->field_1688 = r->field_1689 = 0;
    for (s32 i = 0; i < 120; ++i) {
        r->person_got[i] = 0; r->persons[i] = -1;
        for (s32 j = 0; j < 10; ++j) if (people[j] == i) {
            r->person_got[i] = 1; r->field_1688++; r->field_1689++;
            r->persons[r->person_count++] = i;
        }
    }
    menuZoidBattle_SaveData_AddData();
    if (IveSaveFlag.system_flags[49] && r->money <= 100000) r->money = 100000;
    addZoids_vs3_mode(0, 45, ttlChkFlagCopy_local_vs3(49, 42));
    r->owned_zoid_count = 0;
    for (s32 i = 0; i < 30; ++i) if (r->owned_zoids[i] != -1) {
        sprintf(text, lit_1342, Tea_zoiddat[r->owned_zoids[i]].file);
        if (fexist(text) == 1) r->owned_zoid_count++; else r->owned_zoids[i] = -1;
    }
    for (s32 i = 0; i < r->owned_zoid_count; ++i) ttl_IveSaveSetZoidDefParts(0, i, r->owned_zoids[i]);
    r->field_15F4 = r->owned_zoids[0]; r->zoid_slot = 0;
    r->field_15FA = r->owned_zoids[1]; r->partner_slot = 1;
    r->field_1600 = 0; r->field_1602 = 1; r->owned_part_count = 0; r->shop_count = 0;
    for (s32 i = 0; i < 450; ++i) {
        r->owned_parts[i] = -1;
        r->shop_flag[i] = !((i == 436 || i == 437 || i == 438) && IveSaveFlag.system_flags[48] < 4 && (!port_cheat_all() || zoids_native_rewards_silent()));
        if (r->shop_flag[i]) r->shop_count++;
    }
}
#endif

#ifdef ZOIDS_PORT64
void menuZoidBattle_SaveData_AddData_vs3(void)
{
    static const s16 z4[] = {174,139}, p4[] = {111,112,116};
    static const s16 z5[] = {155,156,157,167,182,183}, p5[] = {113,114,115};
    static const s16 z6[] = {188}, p6[] = {118};
    static const s16 zm[] = {93,171,172,127}, pm[] = {72,74,76,77,95,96,97,98,99,100};
    // Use the normal reward tables, without fabricating rank or campaign clears.
    if (!zoids_native_rewards_silent()) {
        static const s16 shop[] = {119, 121, 122, 123};
        static const s16 bonus[] = {45, 169, 166, 179, 193, 192, 195};
        if (port_cheat_shop())
            for (int id : shop) addZoids_vs3_mode(0, id, 3);
        if (port_cheat_all()) {
            for (int id : zm) addZoids_vs3_mode(0, id, 3);
            for (int id : pm) ttl_HaveAddHuman_vs3(0, id, 3);
            for (int id : bonus) addZoids_vs3_mode(0, id, 3);
            for (int id = 436; id <= 438; ++id)
                if (!IveSave[0].shop_flag[id]) {
                    IveSave[0].shop_flag[id] = 1;
                    ++IveSave[0].shop_count;
                }
        }
    }
    s32 mode = ttlChkFlagCopy_local_vs3(4, 24);
    for (s32 i = 0; i < 2; ++i) addZoids_vs3_mode(0, z4[i], mode);
    for (s32 i = 0; i < 3; ++i) ttl_HaveAddHuman_vs3(0, p4[i], mode);
    mode = ttlChkFlagCopy_local_vs3(5, 25);
    for (s32 i = 0; i < 6; ++i) addZoids_vs3_mode(0, z5[i], mode);
    for (s32 i = 0; i < 3; ++i) ttl_HaveAddHuman_vs3(0, p5[i], mode);
    mode = ttlChkFlagCopy_local_vs3(6, 26);
    addZoids_vs3_mode(0, z6[0], mode); ttl_HaveAddHuman_vs3(0, p6[0], mode);
    for (s32 flag = 1; flag <= 2; ++flag) {
        mode = ttlChkFlagCopy_local_vs3(flag, 41);
        for (s32 i = 0; i < 10; ++i) ttl_HaveAddHuman_vs3(0, pm[i], mode);
        for (s32 i = 0; i < 4; ++i) addZoids_vs3_mode(0, zm[i], mode);
    }
    mode = ttlChkFlagCopy_local_vs3(49, 42); addZoids_vs3_mode(0, 169, mode);
    addZoids_vs3_mode(0, 166, ttlChkFlagRank_local_vs3(5));
    addZoids_vs3_mode(0, 179, ttlChkFlagRank_local_vs3(4));
    addZoids_vs3_mode(0, 193, ttlChkFlagRank_local_vs3(3));
    mode = ttlChkFlagRank_local_vs3(2);
    addZoids_vs3_mode(0, 192, mode); addZoids_vs3_mode(0, 195, mode);
    IveSaveFlag.system_flags[43] = IveSaveFlag.system_flags[48];
    clearFlagThink(0, 1);
}
#endif

#ifdef ZOIDS_PORT64
void ttl_sync_card_filename(void)
{
    MC_FILENAME_MSG = (char *)port_card_filename("ZOIDSVS2.TEA");
}

s32 ttl_mission_stage_map_no(s32 stage)
{
    if (PORT_IS_BL_CAMPAIGN || stage < 0 || stage >= 60) {
        u8 *info = (u8 *)rdMapInfo(1, stage);
        if (info != NULL)
            return *(s32 *)(info + 0x2ad4);
    }
    if (stage >= 0 && stage < 60)
        return menu_MisMapData[stage].map;
    return 0;
}

void menuZoidMission_NonSaveData_InitData_vs3(void)
{
    GameSaveRecord *r = &IveSave[0];
    char text[80];
    s8 bl_country = (GameMode.field_2C == 2) ? 2 : 1;
    iveClear(0);
    r->money = 30000;
    r->has_data = 0;
    if (PORT_IS_BL_CAMPAIGN) {
        r->country = bl_country;
        r->stage = (bl_country == 2) ? 19 : 0;
        GameMode.field_2C = bl_country;
        GameMode.map = r->stage;
    }
    r->zoid_list_count = r->field_1A0F = 0;
    for (s32 i = 0; i < 300; ++i) {
        r->zoid_list[i] = i;
        r->zoid_got[i] = 1;
        r->zoid_list_count++;
        r->field_1A0F++;
    }
    for (s32 i = 0; i < 50; ++i) r->system_flags[i] = 0;
    for (s32 i = 0; i < 30; ++i) {
        if (PORT_IS_BL_CAMPAIGN) {
            if (bl_country == 2)
                r->owned_zoids[i] = (i == 0) ? 11 : ((i == 1) ? 6 : -1);
            else
                r->owned_zoids[i] = (i == 0) ? 12 : ((i == 1) ? 2 : -1);
        } else {
            // VS3: unsure: both decompiled starting lists contain 171, then -1.
            r->owned_zoids[i] = i == 0 ? 171 : -1;
        }
        r->zoid_field_0AD2[i] = 0;
        r->zoid_color[i] = 0;
        for (s32 j = 0; j < 28; ++j) r->zoid_parts[i][j] = -1;
    }
    r->owned_zoid_count = 0;
    for (s32 i = 0; i < 30; ++i) {
        s16 id = r->owned_zoids[i];
        if (id != -1) {
            sprintf(text, lit_1342, Tea_zoiddat[id].file);
            if (fexist(text) == 1) r->owned_zoid_count++;
            else r->owned_zoids[i] = -1;
        }
    }
    for (s32 i = 0; i < r->owned_zoid_count; ++i)
        ttl_IveSaveSetZoidDefParts(0, i, r->owned_zoids[i]);
    r->person_count = r->field_1688 = r->field_1689 = 0;
    s32 start_pilot = PORT_IS_BL_CAMPAIGN ? ((bl_country == 2) ? 64 : 63) : 72;
    for (s32 i = 0; i < 120; ++i) {
        r->person_got[i] = 0;
        r->persons[i] = -1;
        for (s32 j = 0; j < 3; ++j) {
            s32 k = j + (GameMode.field_2C - 1) * 3;
            if ((k == 0 || k == 3) && i == start_pilot) {
                r->person_got[r->field_1688++] = 1;
                r->field_1689++;
                r->persons[r->person_count++] = i;
            }
        }
    }
    r->field_15F4 = r->owned_zoids[0]; r->zoid_slot = 0;
    r->field_15FA = r->owned_zoids[1]; r->partner_slot = 1;
    r->field_1600 = r->persons[0]; r->field_1602 = r->persons[1];
    r->owned_part_count = 0; r->shop_count = 0;
    for (s32 i = 0; i < 450; ++i) {
        r->owned_parts[i] = -1;
        r->shop_flag[i] = 1;
        r->shop_count++;
    }
}
#endif

#ifdef ZOIDS_PORT64
void menuZoidMission_EndSaveData_start_vs3(void)
{
    static const s16 people[15] = { 31, 32, 33, 34, 35, 36, -1, -1, -1, -1, -1, -1, -1, -1, -1 };
    GameSaveRecord *r = &IveSave[0];
    r->has_data = 0;
    r->person_count = r->field_1688 = r->field_1689 = 0;
    for (s32 i = 0; i < 120; ++i) {
        r->person_got[i] = 0;
        r->persons[i] = -1;
        for (s32 j = 0; j < 3; ++j) {
            s32 k = j + (GameMode.field_2C - 1) * 3;
            if (k >= 0 && k < 15 && i == people[k]) {
                r->person_got[r->field_1688++] = 1;
                r->field_1689++;
                r->persons[r->person_count++] = i;
            }
        }
    }
    r->field_1600 = r->persons[0];
    r->field_1602 = r->persons[1];
}
#endif

#ifdef ZOIDS_PORT64
void addZoidsCustm_vs3(s32 save, s32 zoid)
{
    if (zoid < 0) return;
    s32 i;
    for (i = 0; i < 30 && IveSave[save].owned_zoids[i] != -1; ++i) {}
    if (i < 30) {
        IveSave[save].zoid_field_0AD2[i] = 0;
        IveSave[save].owned_zoids[i] = (s16)zoid;
    }
}
#endif

#ifdef ZOIDS_PORT64
void menuZoidFist_NonSaveData_InitData_vs3(s16 side)
{
    static const s16 initial[] = {231,216,214,237,212,219,223,217,226,244,221,227,211,234,238,224,225,197,198};
    static const s16 people[] = {95,101,0,1,2,3,61,16,47,17,59,60};
    static const s16 mission[] = {72,74,76,77,96,97,98,99,100};
    static const s16 unlocks[][3] = { {36, 4, 1}, {36, 5, 1}, {36, 6, 1}, {36, 7, 1}, {36, 8, 1}, {36, 9, 1}, {36, 10, 1}, {36, 11, 1}, {36, 12, 1}, {36, 13, 1}, {36, 14, 1}, {36, 62, 1}, {36, 27, 1}, {36, 28, 1}, {36, 29, 1}, {36, 30, 1}, {37, 18, 1}, {37, 19, 1}, {37, 20, 1}, {37, 21, 1}, {37, 22, 1}, {37, 23, 1}, {37, 24, 1}, {37, 25, 1}, {37, 26, 1}, {37, 31, 1}, {37, 32, 1}, {37, 35, 1}, {37, 36, 1}, {38, 33, 1}, {38, 34, 1}, {38, 37, 1}, {38, 38, 1}, {38, 39, 1}, {38, 40, 1}, {38, 63, 1}, {38, 64, 1}, {38, 65, 1}, {38, 66, 1}, {38, 67, 1}, {39, 102, 1}, {39, 103, 1}, {39, 104, 1}, {39, 105, 1}, {39, 106, 1}, {39, 107, 1}, {39, 108, 1}, {39, 109, 1}, {39, 110, 1}, {39, 117, 1} };
    GameSaveRecord *r = &IveSave[side];
    char text[84];
    r->money = 30000; r->has_data = 0; r->zoid_list_count = 0; r->field_1A0F = 0;
    for (s32 i = 0; i < 300; ++i) {
        r->zoid_list[i] = i; r->zoid_got[i] = 1; r->zoid_list_count++; r->field_1A0F++;
    }
    for (s32 i = 0; i < 30; ++i) {
        r->owned_zoids[i] = i < 19 ? initial[i] : -1;
        r->zoid_field_0AD2[i] = 0; r->zoid_color[i] = 0;
        for (s32 j = 0; j < 28; ++j) r->zoid_parts[i][j] = -1;
    }
    r->owned_zoid_count = 0;
    for (s32 i = 0; i < 30; ++i) if (r->owned_zoids[i] != -1) {
        sprintf(text, lit_1342, Tea_zoiddat[r->owned_zoids[i]].file);
        if (fexist(text) == 1) r->owned_zoid_count++; else r->owned_zoids[i] = -1;
    }
    for (s32 i = 0; i < r->owned_zoid_count; ++i) ttl_IveSaveSetZoidDefParts(side, i, r->owned_zoids[i]);
    r->person_count = r->field_1688 = r->field_1689 = 0;
    for (s32 i = 0; i < 119; ++i) {
        r->person_got[i] = 0; r->persons[i] = -1;
        for (s32 j = 0; j < 12; ++j) if (people[j] == i) {
            r->person_got[i] = 1; r->field_1688++; r->field_1689++; r->persons[r->person_count++] = i;
        }
    }
    if (port_cheat_all() || IveSaveFlag.system_flags[1] || IveSaveFlag.system_flags[2])
        for (s32 i = 0; i < 9; ++i) ttl_HaveAddHuman_vs3(side, mission[i], 3);
    static const s16 extra[][3] = {{111,112,116},{113,114,115},{118,-1,-1}};
    for (s32 k = 0; k < 3; ++k) if (IveSaveFlag.system_flags[4+k])
        for (s32 j = 0; j < 3; ++j) if (extra[k][j] != -1) ttl_HaveAddHuman_vs3(side, extra[k][j], 3);
    for (s32 i = 0; i < (s32)(sizeof(unlocks)/sizeof(unlocks[0])); ++i) {
        s32 stage = unlocks[i][0];
        if (port_cheat_all() || IveSaveFlag.system_flags[10 + stage/8] & bitTBL[stage%8]) {
            if (unlocks[i][2]) ttl_HaveAddHuman_vs3(side, unlocks[i][1], 3);
            else addZoidsCustm(side, unlocks[i][1]);
        }
    }
    ttl_HaveSortHuman_vs3(side);
    r->field_1600 = r->persons[0]; r->field_1602 = r->persons[1];
    r->field_15F4 = r->owned_zoids[0]; r->zoid_slot = 0;
    r->field_15FA = r->owned_zoids[1]; r->partner_slot = 1; r->owned_part_count = 0; r->shop_count = 0;
    for (s32 i = 0; i < 450; ++i) { r->owned_parts[i] = -1; r->shop_flag[i] = 1; r->shop_count++; }
}
#endif

#ifdef ZOIDS_PORT64
s32 ttlMenuSaveLoadexistenceData0_vs3(s32 mode)
{
    s16 slot = menusaveloadslot;
    (void)mode;
    MemCardKeepBlock = 10;
    ZoidFileBroken = 0;
    ttlMenuSaveDataSetFileName(-1, 0);
    strcpy(menusaveloadfilename, MC_FILENAME_MSG);
    if (TEA_mcFileMountExist(slot, menusaveloadfilename) == 1 &&
        TEA_mcLoadFile0(slot, 1, -1) != 0) {
        configGet();
        return 1;
    }
    MemCardKeepBlock = 10;
    if (MemCardFreeSize < MemCardKeepBlock * 0x2000) {
        TEA_mcMsg(slot, 0x46D);
        TEA_mcMsg(slot, 0x46E);
        TEA_mcMsg(slot, 0x46F);
        return 0;
    }
    CARDFreeBlocks(slot, 0, &MemCardFreeDir);
    if (MemCardFreeDir < 1) {
        TEA_mcMsg(slot, 0x46D);
        TEA_mcMsg(slot, 0x46E);
        TEA_mcMsg(slot, 0x46F);
        return 0;
    }
    ttlMenuSaveDataSetFileName(-1, 0);
    strcpy(menusaveloadfilename, MC_FILENAME_MSG);
    if (TEA_mcSaveFile0(slot, 1, -1) == 0) {
        ZoidFileBroken = 1;
        return 0;
    }
    return 1;
}
#endif
}
#endif
