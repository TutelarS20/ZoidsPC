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

#include "ttl_main_vs3_internal.h"

#include "game_save.h"
#include "ttl_internal.h"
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
#include "../zoid/zoid_vs3.h"
#endif
#include "ttl_main_internal.h"

extern s32 menufncZoidBattle02Hokyu(void);
extern s32 menufncZoidBattle02(void);
extern s32 menufncZoidBattle01Human(void);
extern s32 menufncZoidBattleEnd(void);
void ttlMenuPurgeParts(void);
void ttlMenuPurgeBack(void);
void ttlMenuPurgeDetail(void);

s32 menufncZoidBattle01Human(void)
{
#ifdef ZOIDS_PORT64
    return menufncZoidBattle01Human_vs3();
#endif
    ttlMenuPurgeDetail();
    ttlMenuPurgeBack();
    ttlMenuPurgeParts();
    HSD_VIWaitXFBFlush();
    HSD_VIWaitXFBFlush();
    HSD_VIWaitXFBFlush();
    dspLoadF = 1;
    TeaMenuBGM(6);
    IveSave[0].field_1600 = 0;
    IveSave[0].field_1602 = 1;
    ttlMenuLoadParts(5);
    ttlMenuLoadBack(4);
    ttlMenuLoadDetail();
    ttlMenuLoadZoidBanner();
    ttlMenuLoadPersonBanner();
    ttlMenuLoadYesNo();
    return 220;
}

s32 menufncZoidBattle02(void)
{
    ttlMenuPurgeDetail();
    ttlMenuPurgeBack();
    ttlMenuPurgeParts();
    HSD_VIWaitXFBFlush();
    HSD_VIWaitXFBFlush();
    HSD_VIWaitXFBFlush();
    dspLoadF = 1;
    if (GameMode.field_2C == 0)
        TeaMenuBGM(3);
    else if (GameMode.field_2C == 1)
        TeaMenuBGM(1);
    else
        TeaMenuBGM(2);
    ttlMenuLoadParts(4);
    ttlMenuLoadBack(6);
    ttlMenuLoadDetail();
    ttlMenuLoadZoidBanner();
    ttlMenuLoadPersonBanner();
    ttlMenuLoadYesNo();
    ttlMenuLoadZoid();
    return 204;
}

s32 menufncZoidBattle02Hokyu(void)
{
    ttlMenuPurgeDetail();
    ttlMenuPurgeBack();
    ttlMenuPurgeParts();
    HSD_VIWaitXFBFlush();
    HSD_VIWaitXFBFlush();
    HSD_VIWaitXFBFlush();
    dspLoadF = 1;
    GameMode.field_2C = (s8)IveSave[0].country;
    GameMode.game_type = IveSave[0].field_1C8C;
    if (GameMode.field_2C == 1)
        TeaMenuBGM(1);
    else
        TeaMenuBGM(2);
    ttlMenuLoadParts(4);
    ttlMenuLoadBack(6);
    ttlMenuLoadDetail();
    ttlMenuLoadZoidBanner();
    ttlMenuLoadPersonBanner();
    ttlMenuLoadYesNo();
    return 204;
}

s32 menufncZoidBattleEnd(void)
{
    ttlMenuPurgeDetail();
    if (menu1p != NULL)
        PurgeArc2(menu1p);
    menu1p = NULL;
    if (menu_back1p != NULL)
        PurgeArc2(menu_back1p);
    menu_back1p = NULL;
    ttlMenuPurgeParts();
    HSD_VIWaitXFBFlush();
    HSD_VIWaitXFBFlush();
    HSD_VIWaitXFBFlush();
    return menuretno;
}

#pragma force_active on
static const char lit_1232[16] = "ZOIDS1_%01d.TEA";
static const char lit_1233[16] = "MemCardLoad:%s\n";
static const char lit_1239[16] = "MemCardSave:%s\n";
static const u32 lit_1240[16] = {
    0x00030000, 0x00010005, 0x00020004, 0x0017000F, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x00000000, 
};
static const u16 lit_1241[15] = {
    0x0000, 0x0017, 0x0011, 0x0004, 0x0002, 0x0022, 0x0001, 0x0002, 
    0x000D, 0x0016, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 
};
const char lit_1341[16] = "MemCardTest:%s\n";
const char lit_1342[12] = "zoid/%s.dat";
#pragma force_active off
void ttl_IveSaveSetZoidDefParts(s16 save, s16 slot, s16 zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ttl_IveSaveSetZoidDefParts_vs3(save, slot, zoid); return; }
#endif
    s16 i = 0;
    s16 part = 0;
    s16 mount = 0;

    if (save >= 0 && slot >= 0 && zoid >= 0) {
        IveSave[save].mount_8 = -1;
        IveSave[save].mount_9 = -1;
        for (i = 0; i < 28; i++)
            IveSave[save].zoid_parts[slot][i] = -1;
        for (i = 0; i < 28; i++)
            IveSave[save].part_colors[slot][i] = 0;
        for (i = 0; i < 28; i++)
            menuwepdispmount[i] = -1;
        IveSave[save].zoid_field_119E[slot] = 0;
        for (i = 0; i < 3; i++)
            IveSave[save].zoid_field_11DA[slot][i] = 0;
        menuwepdispnum = 0;
        IveSave[save].owned_zoids[slot] = zoid;
        IveSave[save].zoid_color[slot] = Tea_zoiddat[zoid].default_color;
        OSReport("MountSetIveSave zd=%s ", Tea_zoiddat[zoid].name);
        for (i = 0; i < 10; i++) {
            part = Tea_zoiddat[zoid].default_parts[i];
            if (part > 0) {
                mount = Tea_zoiddat[zoid].default_parts[i + 10];
                if (mount >= 0) {
                    if (i == 8 || i == 9) {
                        if (Tea_zoiddat[zoid].point_flags[i] == 1)
                            IveSave[save].zoid_field_119E[slot] = part;
                    } else {
                        IveSave[save].zoid_parts[slot][i] = part;
                    }
                    if (i == 8)
                        IveSave[save].mount_8 = mount;
                    if (i == 9)
                        IveSave[save].mount_9 = mount;
                    menuwepdispmount[menuwepdispnum] = mount;
                    menuwepdispnum++;
                    OSReport("WP=%02d MP=%02d %s \n ", i, mount, Tea_partsdat[part].name);
                }
            }
        }
    }
}
#undef lit_1987
#define lit_1987 "MountSetIveSave zd=%s "
#undef lit_1988
#define lit_1988 "WP=%02d MP=%02d %s \n "

void ttl_GameZoidSetZoidDefParts(s16 gz, s16 zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ttl_GameZoidSetZoidDefParts_vs3(gz, zoid); return; }
#endif
    s16 unused = 0;
    s16 i = 0;
    s16 part = 0;
    s16 mount = 0;

    if (gz >= 0 && zoid >= 0) {
        GameZoid[gz].mount_8 = -1;
        mount = GameZoid[gz].mount_8;
        for (i = 0; i < 28; i++)
            GameZoid[gz].mounts[i] = -1;
        for (i = 0; i < 28; i++)
            GameZoid[gz].mount_colors[i] = 0;
        GameZoid[gz].field_5E = 0;
        for (i = 0; i < 3; i++)
            GameZoid[gz].field_60[i] = 0;
        GameZoid[gz].type = zoid;
        OSReport("MountSetGameZoid zd=%s ", Tea_zoiddat[zoid].name);
        for (i = 0; i < 10; i++) {
            part = Tea_zoiddat[zoid].default_parts[i];
            if (part > 0) {
                mount = Tea_zoiddat[zoid].default_parts[i + 10];
                if (mount >= 0) {
                    if (i == 8 || i == 9) {
                        if (Tea_zoiddat[zoid].point_flags[i] == 1)
                            GameZoid[gz].field_5E = part;
                    } else {
                        GameZoid[gz].mounts[mount] = part;
                    }
                    if (i == 8)
                        GameZoid[gz].mount_8 = mount;
                    if (i == 9)
                        GameZoid[gz].mount_9 = mount;
                    OSReport("i=%02d %s-%02d : ", i, Tea_partsdat[part].name, mount);
                }
            }
        }
        GameZoid[gz].color = Tea_zoiddat[zoid].default_color;
        OSReport("\n");
    }
}
#undef lit_2028
#define lit_2028 "MountSetGameZoid zd=%s "
#undef lit_2029
#define lit_2029 "i=%02d %s-%02d : "
#undef lit_2030
#define lit_2030 "\n"

}
