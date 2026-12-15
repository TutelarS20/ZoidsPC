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

#include "../../src/ui/ttl_main_vs3_internal.h"

#include "game_save.h"
#include "../../src/ui/ttl_internal.h"
#include "../../port/src/port_vanilla_config.h"

typedef struct HSD_JObj HSD_JObj;
/* the inline JObj accessors below used GameCube word offsets (flags at word 5, rotation at
   7, scale at 11, translation at 14); the 64-bit HSD_JObj is laid out differently */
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
#include "../../src/zoid/zoid_vs3.h"
#endif
#include "../../src/ui/ttl_main_internal.h"

extern void sReadPre(void);
#include "ttl_main_port_boot_internal.h"
#ifdef ZOIDS_PORT64
/* port64: the table files differ per game (VS III's are longer, BL's shorter) while the
   arrays are sized for the larger game: copy only what the file has, up to the array's size */
s32 sReadTable(char *name, void *dest, s32 size)
{
    s32 length = 0;
    void *data;
    sReadPre();
    data = sReadFileLenU(name, 0, &length);
    if (length > size)
        length = size;
    if (data && length > 0)
        memcpy(dest, data, length);
    free(data);
    return length;
}
#endif

#ifdef ZOIDS_PORT64
// The English VS III table still contains Shift-JIS names and a few damaged
// labels. Match the original bytes so custom names and other editions survive.
static void vs3_repair_zoid_names(void)
{
    // The second string (variant description) starts at byte 0x1f.
    static const struct {
        int id;
        char source[0x1f];
        char label[0x1f];
    } fixes[] = {
        {14, "COMMAND WOLD AC", "COMMAND WOLF AC"},
        {67, "IGHTNING SAIX TS", "LIGHTNING SAIX TS"},
        {87, "GOJULAS MK II     \x19", "GOJULAS MK II"},
        {112, "\x83\x56\x83\x85\x83\x67\x83\x44\x83\x8b\x83\x80\x83\x65\x83\x85\x83\x89\x83\x93", "STURM TYRANN"},
        {119, "DIABLO TIGER \x83\xbf", "DIABLO TIGER ALPHA"},
        {121, "DIABLO TIGER \x83\xc0", "DIABLO TIGER BETA"},
        {175, "BOLDGAURD", "BOLDGUARD"},
        {178, "LZ PHOENIX RD      D", "LZ PHOENIX RD"},
    };
    for (const auto &fix : fixes) {
        char *name = Tea_zoiddat[fix.id].name;
        unsigned i = 0;
        while (fix.source[i] && name[i] == fix.source[i]) ++i;
        if (fix.source[i]) continue;
        while (i < sizeof fix.label && name[i] == ' ') ++i;
        if (i < sizeof fix.label && !name[i])
            memcpy(name, fix.label, sizeof fix.label);
    }
}

/* Populate unused VS III placeholder slots 197/198 with the two VS II / Battle Legends
   Zoids that VS III replaced at slots 48 (Shield Liger Mk II) and 69 (Blade Liger BI):
   - 197: Shield Liger LM B (Leo Masters' B, a03, original BL skin via a03_F.tpl alias)
   - 198: Blade Liger KS (a07, original BL skin already present in VS III at a07_C.tpl) */
void vs3_prepare_zoid_catalog(void)
{
    if (!PORT_IS_VS3)
        return;

    vs3_repair_zoid_names();

    /* 197: Shield Liger LM B (cloned from slot 48 base record + BL name/skin) */
    memcpy(&Tea_zoiddat[197], &Tea_zoiddat[48], sizeof(ZoidDataEntry));
    for (s32 k = 0; k < 0x48; ++k)
        ((u8 *)&Tea_zoiddat[197])[k] = 0;
    strcpy(Tea_zoiddat[197].name, "SHIELD LIGER LM B");
    strcpy((char *)&Tea_zoiddat[197] + 0x1F, "LEO MASTERS' B");
    Tea_zoiddat[197].default_color = (fexist((char *)"zoid/all_tex/a03_F.tpl") == 1) ? 5 : 3;

    /* 198: Blade Liger KS (cloned from slot 69 base record + BL name/skin) */
    memcpy(&Tea_zoiddat[198], &Tea_zoiddat[69], sizeof(ZoidDataEntry));
    for (s32 k = 0; k < 0x48; ++k)
        ((u8 *)&Tea_zoiddat[198])[k] = 0;
    strcpy(Tea_zoiddat[198].name, "BLADE LIGER KS");
    strcpy((char *)&Tea_zoiddat[198] + 0x1F, "KS");
    Tea_zoiddat[198].default_color = 2; /* a07_C.tpl in VS III == BL a07_F.tpl */
}
#endif

#ifdef ZOIDS_PORT64
/* port64: with the window's own thread, the title screen's menus (the label strips of the
   main menu, NEW / LOAD GAME, the VS games and Republic / Empire), their message line and
   PRESS START are drawn by the port's interface (port/ui) from what these draw functions
   publish every frame. The strips' animations still run here (the menus wait for their
   end); only the drawing is left out. */
extern "C" {
void port_ui_title_menu(int cursor, int count, const char *const *labels);
void port_ui_title_message(const char *message);
void port_ui_title_press_start(void);
}

extern "C" int port_bl_opening_mission(void)
{
    return PORT_IS_BL_CAMPAIGN && GameMode.game_type == 4 &&
           (GameMode.map == 0 || GameMode.map == 19);
}

int port_scene_load_game(void)
{
    const int base = GameMode.game_type == 1 ? 6 : 2;
    const int sector = scene_choice.slot >= 0 ? base + scene_choice.slot :
        port_scene_save_sector(PORT_IS_BL_CAMPAIGN, GameMode.game_type == 1);
    if (sector < 0 || !TEA_mcLoadFile0(0, 1, -1) || !TEA_mcLoadFile0(0, sector, 2))
        return 0;
    // Same post-load fixups as ttlMenuBatSaveLoad1P2P; no slot/YES/NO screens.
    GameMode.map = IveSave[2].stage;
    menuZoidBattleStage = IveSave[2].stage;
    GameMode.field_28 = IveSave[2].map_no;
    menuZoidBattleModeSingleTeam = IveSave[2].single_team;
    if (!menuZoidBattleModeSingleTeam) {
        IveSave[2].partner_slot = IveSave[2].zoid_slot == 0 ? 1 : 0;
        IveSave[2].field_15FA = IveSave[2].owned_zoids[IveSave[2].partner_slot];
    }
    GameMode.win = 1;
    gametimestart = OSGetTime() / (s64)(__OSBusClock / 4) - (s64)(u32)IveSave[2].play_time;
    gametimenow = OSGetTime() / (s64)(__OSBusClock / 4) - gametimestart;
    IveSave[2].play_time = (s32)gametimenow;
    clearFlagThink(2, GameMode.game_type);
    port_precache_portraits(&IveSave[2]);
    OSReport("scene direct load: card=%s sector=%d stage=%d\n", MC_FILENAME_MSG, sector, GameMode.map);
    return 1;
}

#endif

#pragma force_active on
#ifdef ZOIDS_PORT64
SampleVoice samplevoiceno_vs3[100] = {
    0x5F, 0, 1, 0x5F, 0, 2, 0x5F, 0, 6, 0x5F, 0, 12,
    0x60, 0, 1, 0x60, 0, 2, 0x60, 0, 6, 0x60, 0, 12,
    0x61, 0, 1, 0x61, 0, 2, 0x61, 0, 6, 0x61, 0, 12,
    0x62, 0, 1, 0x62, 0, 2, 0x62, 0, 6, 0x62, 0, 12,
    0x63, 0, 1, 0x63, 0, 2, 0x63, 0, 6, 0x63, 0, 12,
    0x64, 0, 1, 0x64, 0, 2, 0x64, 0, 6, 0x64, 0, 12,
    0x65, 0, 1, 0x65, 0, 2, 0x65, 0, 6, 0x65, 0, 12,
    0x66, 0, 1, 0x66, 0, 2, 0x66, 0, 6, 0x66, 0, 12,
    0x75, 0, 1, 0x75, 0, 2, 0x75, 0, 6, 0x75, 0, 7,
    0x67, 0, 1, 0x67, 0, 2, 0x67, 0, 6, 0x67, 0, 12,
    0x68, 0, 1, 0x68, 0, 2, 0x68, 0, 6, 0x68, 0, 12,
    0x69, 0, 1, 0x69, 0, 2, 0x69, 0, 6, 0x69, 0, 12,
    0x6A, 0, 1, 0x6A, 0, 2, 0x6A, 0, 6, 0x6A, 0, 12,
    0x6B, 0, 1, 0x6B, 0, 2, 0x6B, 0, 6, 0x6B, 0, 7,
    0x6C, 0, 1, 0x6C, 0, 2, 0x6C, 0, 6, 0x6C, 0, 7,
    0x6D, 0, 1, 0x6D, 0, 2, 0x6D, 0, 6, 0x6D, 0, 7,
    0x6E, 0, 1, 0x6E, 0, 2, 0x6E, 0, 6, 0x6E, 0, 7,
    0x48, 0, 1, 0x48, 0, 2, 0x48, 0, 6, 0x48, 0, 12,
    0x4A, 0, 1, 0x4A, 0, 2, 0x4A, 0, 6, 0x4A, 0, 12,
    0x4C, 0, 1, 0x4C, 0, 2, 0x4C, 0, 6, 0x4C, 0, 12,
    0x4D, 0, 1, 0x4D, 0, 2, 0x4D, 0, 6, 0x4D, 0, 12,
    0x0, 0, 2, 0x0, 0, 6, 0x0, 0, 7, 0x0, 0, 14,
    0x1, 0, 2, 0x1, 0, 6, 0x1, 0, 7, 0x1, 0, 14,
    0x10, 0, 1, 0x10, 0, 6, 0x10, 0, 7, 0x10, 0, 10,
    0x13, 0, 1, 0x13, 0, 6, 0x13, 0, 7, 0x13, 0, 11,
};
#endif
#pragma force_active off
}
