#ifndef ZOIDS_TTL_MAIN_VS3_INTERNAL_H
#define ZOIDS_TTL_MAIN_VS3_INTERNAL_H

/* Private declarations for the VS III split of ttl_main.cpp. */
int vs3_farm_system_input(int online, void (*message)(void), void (*display)(void));
typedef struct HSD_JObj HSD_JObj;
typedef struct HSD_CObj HSD_CObj;

typedef struct ZoidWeaponSlot {
    s32 weapon;
    u8 field_04[8];
} ZoidWeaponSlot;

typedef struct ZoidState {
    u8 field_0000[0x28];
    void *field_0028;
    u8 field_002C[0x28];
    struct HSD_JObj *joint;
    u8 field_0044[0x49C];
    f32 field_047C;
    u8 field_0480[0x1590];
    u8 weapons[0x1B8]; /* port64: was 'ZoidWeaponSlot[28]', does not fit the real layout */
    u8 field_1A18[0x248];
    f32 field_1C18[3];
    u8 field_1C24[8];
    u8 us_pad_1C2C[0xC];
    u8 field_1C24_us[0x1BC];
    s32 field_1DDC;
    u8 field_1DE0[4];
    s32 field_1DE4;
    u8 field_1DE8[0x120];
    s32 field_1F00;
    s32 field_1F04;
    u8 field_1F08[0x1D4];
    u8 anim_data[0x4]; /* port64: was 'void *', does not fit the real layout */
    u8 field_2098[0x2314];
    u8 zp_gap_end[0x4];
} ZoidState;

typedef struct GameModeState {
    s32 field_00;
    s32 game_type;
    s32 field_08;
    s32 win;
    s32 field_14;
    s32 field_18;
    s32 map;
    s32 field_24;
    s32 field_28;
    s32 field_2C;
    s32 gametime;
    s32 bp_earned;
    s32 field_38;
    s32 field_3C[5];
    /* VS3-only fields: VS3 GameMode 0xC / 0x14 have no BL/port equivalent, so they live in
       the port's extra 8 bytes of GameMode storage (0x48 / 0x4C). */
    s32 vs3_mode_c;  /* VS3 0xC */
    s32 vs3_mode_14; /* VS3 0x14 */
    u8 vs3_pad_50[6];
    s32 vs3_field_56;
} GameModeState;

typedef struct PartDataEntry {
    char name[0x33];
    char short_name[0x1D];
    s32 price;
    s32 field_54;
    u8 field_58[0x10];
    s16 category;
    u8 field_6A[0x4A];
    s16 zoids[12];
    u8 field_CC[0x20];
    s16 color;
    u8 field_EE[0xC];
    s16 rank;
    u8 field_FC[2];
    u8 no_fly;
    u8 field_FF[0x25];
} PartDataEntry;

typedef struct YesNoAnim {
    s16 state;
    s16 anim;
} YesNoAnim;

typedef struct PadState {
    u8 field_00[0x40];
    s8 field_40;
    s8 field_41;
    u8 field_42[3];
    s8 field_45;
    u8 field_46;
    s8 field_47;
    u8 field_48[7];
    s8 field_4F;
    s8 field_50;
    s8 field_51;
    s8 field_52;
    s8 field_53;
    s8 field_54;
    s8 field_55;
    s8 field_56;
    s8 field_57;
    s8 field_58;
    s8 field_59;
    s8 field_5A;
    s8 field_5B;
    s8 field_5C;
    s8 pressed_a;
    s8 field_5E;
    s8 field_5F;
    s8 field_60;
    s8 field_61;
    s8 field_62;
    s8 field_63;
    u8 field_64[8];
    f32 field_6C;
    f32 field_70;
    u8 field_74[0x10];
    s8 rumble;
    s8 previous_rumble;
    u8 field_86[2];
} PadState;

typedef struct BatMapEntry {
    s16 field_00[3];
    s16 map;
    s16 field_08[4];
} BatMapEntry;

typedef struct HSD_LObj HSD_LObj;
typedef f32 Mtx[3][4];

/* view of ModelArchive (include/model_archive.h): camera, lights, models[] */
typedef struct MenuArchive {
#ifdef ZOIDS_PORT64
    u8 field_00[0x38];
    HSD_CObj *cobj;
    HSD_LObj *lobj;
    u8 field_34[0x10];
#else
    u8 field_00[0x2C];
    HSD_CObj *cobj;
    HSD_LObj *lobj;
    u8 field_34[8];
#endif
    HSD_JObj *joints[16];
} MenuArchive;
#ifdef ZOIDS_PORT64
_Static_assert(__builtin_offsetof(MenuArchive, joints) == MODELARCHIVE_MODELS_OFS, "MenuArchive");
#endif

typedef struct GXColor {
    u8 r, g, b, a;
} GXColor;

typedef struct PersonDataEntry {
    char name[0x3C];
    s32 order;
    u8 field_40[0x28];
} PersonDataEntry;

typedef struct HSD_VIStatus {
    u8 field_00[0x48];
    GXColor bg_color;
} HSD_VIStatus;

typedef struct SaveLoadWindow {
    s16 active;
    s16 anim;
} SaveLoadWindow;

typedef struct TitleAnim {
    u8 mode;
    u8 state;
    u8 prev;
    u8 reserved;
} TitleAnim;

typedef struct ButtonAnim {
    u8 state;
    u8 cur;
    u8 old;
} ButtonAnim;

typedef struct MgState {
    u8 field_0000[0x2AD4];
    s32 map;
    u8 field_2AD8[0x741];
    s8 field_3219;
    s8 field_321A;
    s8 field_321B;
} MgState;

typedef struct VsEntryLoadFlag { s16 a; s16 b; } VsEntryLoadFlag;

typedef struct ZoidStateV2 {
    u8 data[0x2230];
} ZoidStateV2;

#ifdef ZOIDS_PORT64

/* State and entry points shared across the split. */
typedef struct PortMainMenuChoice PortMainMenuChoice;
extern bool port_shop_terminal_overlay;
extern PortShopInventory port_shop_inventory;
/* Separate storage from s_disp.cpp's matrix of the same name. */
extern "C++" { namespace ttl_vs3 {
extern Mtx dspMtx;
} }
using ttl_vs3::dspMtx;
extern P64LightDesc infinite_light;
void ttlMain_BattleFlagChkSet_vs3(void);
void ttlMain_vs3(void);
s32 menufncZoidVsMenu_vs3(void);
s32 menufncZoidVsMenuEntry_vs3(void);
s16 menufncPushStart_vs3(int scene_row);
s32 menufncZoidGalleryMenu_vs3(void);
s32 menufncZoidVs4pLoadFile_vs3(void);
s32 menufncZoidVs4pMenu_vs3(void);
void clearFlagThinkVS0(s32 save, const s32 (*zoid_tbl)[20], const s32 (*man_tbl)[16], bool four_player);
void menuZoidVS_NonSaveData_InitData_vs3(s16 side);
void ttl_HaveAddHuman_vs3(s16 save, s16 id, s32 flag);
void ttl_HaveSortHuman_vs3(s16 save);
void menu_sDispVsEntry_vs3(void);
void menu_sDispVsEntryPersonPartnerZoidSelectFrame_vs3(void);
void ttl_vsent_setparamdispobjct_vs3(void);
void ttl_vsent_detailsetparam_vs3(s16 side);
void menuPartsShopListZoid_vs3(s16 category, s16 zoid);
void menuPartsShopListAttackerCompareZoid_vs3(s16 category, s16 zoid);
void menuPartsHaveListZoid_vs3(s16 category, s16 zoid);
s32 menufncZoidBattle01Human_vs3(void);
extern const char lit_1341[16];
extern const char lit_1342[12];
void addZoids_vs3_mode(s32 save, s32 zoid, s32 mode);
void addZoids_vs3(s32 save, s32 zoid);
void clearFlagThink_vs3(s32 save, s32 mode);
void StgLoadInfo_vs3(s32 stage);
void menuZoidBattle_NonSaveData_InitData_vs3(void);
void menuZoidBattle_SaveData_AddData_vs3(void);
void ttl_sync_card_filename(void);
s32 ttl_mission_stage_map_no(s32 stage);
void menuZoidMission_NonSaveData_InitData_vs3(void);
void menuZoidMission_EndSaveData_start_vs3(void);
void addZoidsCustm_vs3(s32 save, s32 zoid);
void menuZoidFist_NonSaveData_InitData_vs3(s16 side);
void ttl_IveSaveSetZoidDefParts_vs3(s16 save, s16 slot, s16 zoid);
void ttl_GameZoidSetZoidDefParts_vs3(s16 gz, s16 zoid);
s32 menuYesNo_vs3(s32 point, char *msg1, char *msg2);
void port_dialog_text(char *dst, const char *src, s32 size);
bool port_terminal_ready();
void menu_sDispAllHavePartsList_vs3(void);
extern bool port_setting;
void port_setting_draw(HSD_JObj *j,const char *group,int index,int side,bool tree);
void port_picture_frame(HSD_JObj *j);
void port_picture_draw(HSD_JObj *root, const char *name, int group, int row);
void PutParts_vs3(s16 x, s16 part, HSD_JObj *pos);
void menuSortPartsHave_vs3(void);
s32 ttlMenuSaveLoadexistenceData0_vs3(s32 mode);
extern s32 port_be_ui;
void port_pilot_name(char *dst, int capacity, int id);
void port_zoid_name(char *dst, int capacity, int id);
void port_be_publish(void);
s32 menufncZoidBattle_BattleMenuEntry_impl(bool vs3);
s32 menufncZoidBattle_BattleMenuEntry_vs3(void);
void entry_move_focus(bool has_partner, s32 &mode_before_exit, bool online = false);
void menu_sDispBattleSetHavePartsList_vs3(void);
void menu_sDispBattleSetequipParts_vs3(void);
s32 menufncZoidBattle_BattleMenuSet_impl(bool vs3);
s32 menufncZoidBattle_BattleMenuSet_vs3(void);
s32 menufncZoidBattle_BattleMenu_vs3(void);
void menuZoidBattleSetStage_PersonSelect_vs3(s32 mode);
s16 TEA_menufnc2p_vs3(sptr a, sptr b, s16 c, s16 d);
s32 TEA_menufnc12p_vs3(s16 *a, s16 *b, s16 c, s16 d);
void menuSetTitle_vs3(s16 title);
void menuSetTitleButton_vs3(s16 button);
void menufncShopyesno_vs3(s32 buy);
s32 menufncZoidBattle_BattleMenuShop_impl(bool vs3);
s32 menufncZoidBattle_BattleMenuShop_vs3(void);
void MessageBoxBatShop_vs3(char *msg);
s32 menufncZoidBattle_HumanBattleMenuEntry_vs3(void);
void menu_sDispBattleMapInfo_impl(u8 *info, u8 *flags, s32 sel, s32 anim, MenuArchive *obj, MenuArchive **arr, s32 vs3);
void menu_sDispBattleMapInfo_vs3(u8 *info, u8 *flags, s32 sel, s32 anim, MenuArchive *obj, MenuArchive **arr);
void menufncZoidBattle_MapInfo_vs3(void);
void loadMapInfo_vs3(void);
void yokoku2_vs3(s32 table, s32 map, s32 battle);
void yokoku2_impl(s32 table, s32 vs3, s32 map, s32 battle);
void ttlMenu_sDispBattleNextYokok_vs3(void);
s32 menufncMission_Menu_vs3(void);
s32 menufncZoidMission_MenuEntry_vs3(void);
void ttl_demoflagset_vs3(s16 fl, s16 dat);
void menu_sDispMissionDemoPerson_vs3(s16 no);
void hokyuu_vs3(s32 map);
void ttlMenu_sDispMissionHokyu_vs3(void);
extern int scene_request;
extern PortMainMenuChoice scene_choice;
int port_scene_load_game(void);
void port_title_menu(s32 mode);
void menu_sDispStartMsgWin_vs3(void);
s16 menufncZoidBattleNewGameLoadGame_vs3(void);
s16 menufncZoidMissionEmpireCountry_vs3(void);
s16 menufncZoidBattleSingleTeamGame_vs3(void);
s16 menufncZoidVSGame_vs3(void);
void menu_sDispVsFarmPlayer1IconEnt_vs3(void);
void menu_sDispVsFarmPlayer2IconEnt_vs3(void);
s32 vsZoidStage_vs3(void);
s32 fistMenuCheckBP_vs3(void);
void configGet_vs3(void);
void configPut_vs3(void);
void configClear_vs3(void);
void configBak_vs3(void);
void configBakRet_vs3(void);
void getSubMenuT_vs3(void);
void sub0_vs3(void);
void sub1_vs3(void);
void sub7_vs3(void);
void subMenu_vs3(void);
void dispVsMode_vs3(MenuArchive *archive);
s32 menu_sDispConfig_vs3(MenuArchive *archive, s32 flags);
void port_config_menu(MenuArchive *arc);
void menufncZoid_ConfigMenu_vs3(void);
void menu_sDispDetailAll_vs3(void);

/* JObj helpers shared with the mission portrait renderer. */
#include "joint.h"
#define TTL_JOBJ_FLAGS(j) ((j)->flags)
#define TTL_JOBJ_ROT_Y(j) ((j)->rotation[1])
#define TTL_JOBJ_SCALE_X(j) ((j)->scale.x)
#define TTL_JOBJ_TRANS_X(j) ((j)->translation.x)
#define TTL_JOBJ_TRANS_Y(j) ((j)->translation.y)
extern void __assert(const char *file, s32 line, const char *expr);
extern void HSD_JObjSetMtxDirtySub(void *jobj);
extern "C++" { namespace ttl_vs3 {
extern const char lit_3732[7];
extern const char lit_3733[5];
} }
using ttl_vs3::lit_3732;
using ttl_vs3::lit_3733;

#pragma push
#pragma dont_inline off
static inline s32 HSD_JObjMtxIsDirty(HSD_JObj *jobj)
{
    jobj ? (void)0 : __assert(lit_3732, 0x25d, lit_3733);
    return !(TTL_JOBJ_FLAGS(jobj) & 0x800000) && (TTL_JOBJ_FLAGS(jobj) & 0x40);
}

static inline void HSD_JObjSetMtxDirty(HSD_JObj *jobj)
{
    if (jobj != 0 && !HSD_JObjMtxIsDirty(jobj)) {
        HSD_JObjSetMtxDirtySub(jobj);
    }
}

static inline void HSD_JObjSetScaleX(HSD_JObj *jobj, f32 x)
{
    jobj ? (void)0 : __assert(lit_3732, 0x325, lit_3733);
    TTL_JOBJ_SCALE_X(jobj) = x;
    if (!(TTL_JOBJ_FLAGS(jobj) & 0x2000000)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}
#pragma pop
#endif

#endif
