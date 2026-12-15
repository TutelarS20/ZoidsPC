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
#include "../../port/src/net_zoids_native.h"

extern int sprintf(char *buffer, const char *format, ...);
extern HSD_JObj *GetChild(HSD_JObj *joint, s32 a, s32 b, s32 c, s32 d, s32 e);
extern void SetAnimArc2(MenuArchive *archive, s32 anim, s32 loop);
extern s32 jobjAnim(HSD_JObj *joint);
extern void sMakeMatrix(HSD_JObj *joint);
extern s16 menuwepdispnum;
extern void jobjDispAll(HSD_JObj *joint);
extern GameSaveRecord IveSave[9];
extern void PutParts(s16 a, s16 b, HSD_JObj *c);
extern s16 flag_AllHavePartsList;
extern s16 flag_AllHavePartsListold;
extern GameZoidEntry GameZoid[16];
extern s16 flag_AllHavePartsListanm[3];
extern void * menu1p;
extern s16 menuwepdispmount[28];
extern PartDataEntry Tea_partsdat[451];
extern ZoidDataEntry Tea_zoiddat[300];
#define IveSave (zoids_campaign_native_records())

#ifdef ZOIDS_PORT64
static void partsListClear_vs3(void)
{
    for (s32 i = 0; i < 450; ++i)
        IveSave[0].list_parts[i] = IveSave[0].list_flag[i] = -1;
    IveSave[0].list_count = 0;
}
s32 partsCompatible_vs3(s16 part, s16 zoid)
{
    // VS3: unsure: -1 means all zoids; avoid indexing the zoid table at -1.
    if (zoid >= 0 && Tea_partsdat[part].no_fly == 1 && Tea_zoiddat[zoid].fly == 1)
        return 0;
    if (zoid == -1 || Tea_partsdat[part].zoids[0] == -1) return 1;
    for (s32 k = 0; k < 12; ++k)
        if (Tea_partsdat[part].zoids[k] == zoid) return 1;
    return 0;
}
void menuPartsShopListZoid_vs3(s16 category, s16 zoid)
{
    partsListClear_vs3();
    for (s32 rank = 0; rank < 30; ++rank)
        for (s32 i = 0; i < 450; ++i)
            if (IveSave[0].shop_flag[i] && Tea_partsdat[i].category == category &&
                Tea_partsdat[i].price && Tea_partsdat[i].rank == rank &&
                partsCompatible_vs3(i, zoid)) {
                s32 n = IveSave[0].list_count++;
                IveSave[0].list_parts[n] = i;
                IveSave[0].list_flag[n] = i;
            }
}
void menuPartsShopListAttackerCompareZoid_vs3(s16 category, s16 zoid)
{
    partsListClear_vs3();
    for (s32 rank = 0; rank < 30; ++rank)
        for (s32 i = 0; i < 450; ++i)
            if (IveSave[0].shop_flag[i] && Tea_partsdat[i].category == category &&
                Tea_partsdat[i].price && Tea_partsdat[i].rank == rank)
                for (s32 k = 0; k < 10; ++k)
                    if (Tea_zoiddat[zoid].mount_parts[k] > 0 && Tea_zoiddat[zoid].mount_parts[k] == i) {
                        s32 n = IveSave[0].list_count++;
                        IveSave[0].list_parts[n] = i;
                        IveSave[0].list_flag[n] = i;
                        break;
                    }
}
void menuPartsHaveListZoid_vs3(s16 category, s16 zoid)
{
    partsListClear_vs3();
    for (s32 rank = 0; rank < 30; ++rank)
        for (s32 i = 0; i < IveSave[0].owned_part_count; ++i) {
            s16 part = IveSave[0].owned_parts[i];
            if (part > 0 && Tea_partsdat[part].category == category &&
                Tea_partsdat[part].rank == rank && partsCompatible_vs3(part, zoid)) {
                s32 n = IveSave[0].list_count++;
                IveSave[0].list_parts[n] = part;
                IveSave[0].list_flag[n] = i;
            }
        }
}
#endif

#ifdef ZOIDS_PORT64
void zoids_native_default_parts(GameSaveRecord *record, s16 slot, s16 zoid)
{
    if (slot < 0 || zoid < 0) return;
    GameSaveRecord &save = *record;
    save.mount_8 = save.mount_9 = -1;
    for (s16 i = 0; i < 28; ++i) {
        save.zoid_parts[slot][i] = -1;
        save.part_colors[slot][i] = 0;
        menuwepdispmount[i] = -1;
    }
    save.zoid_field_119E[slot] = 0;
    for (s16 i = 0; i < 3; ++i) save.zoid_field_11DA[slot][i] = 0;
    menuwepdispnum = 0;
    save.owned_zoids[slot] = zoid;
    save.zoid_color[slot] = Tea_zoiddat[zoid].default_color;
    for (s16 i = 0; i < 10; ++i) {
        s16 part = Tea_zoiddat[zoid].default_parts[i];
        s16 mount = Tea_zoiddat[zoid].default_parts[i + 10];
        if (part <= 0 || mount < 0) continue;
        if (i == 8 || i == 9) {
            if (Tea_zoiddat[zoid].point_flags[i] == 1) save.zoid_field_119E[slot] = part;
        } else {
            save.zoid_parts[slot][i] = part;
            save.part_colors[slot][mount] = Tea_partsdat[part].color ?
                Tea_partsdat[part].color : Tea_zoiddat[zoid].part_colors[i];
        }
        if (i == 8) save.mount_8 = mount;
        if (i == 9) save.mount_9 = mount;
        menuwepdispmount[menuwepdispnum++] = mount;
    }
    if (Tea_zoiddat[zoid].point_flags[10] == 1) save.zoid_field_119E[slot] = 0x115;
    if (Tea_zoiddat[zoid].point_flags[11] == 1) save.zoid_field_119E[slot] = 0x18e;
}

void ttl_IveSaveSetZoidDefParts_vs3(s16 save, s16 slot, s16 zoid)
{
    if (save >= 0) zoids_native_default_parts(&IveSave[save], slot, zoid);
}
#endif

#ifdef ZOIDS_PORT64
void ttl_GameZoidSetZoidDefParts_vs3(s16 gz, s16 zoid)
{
    if (gz < 0 || zoid < 0) return;
    GameZoid[gz].mount_8 = -1;
    for (s16 i = 0; i < 28; ++i) {
        GameZoid[gz].mounts[i] = -1;
        GameZoid[gz].mount_colors[i] = 0;
    }
    GameZoid[gz].field_5E = 0;
    for (s16 i = 0; i < 3; ++i) GameZoid[gz].field_60[i] = 0;
    GameZoid[gz].type = zoid;
    for (s16 i = 0; i < 10; ++i) {
        s16 part = Tea_zoiddat[zoid].default_parts[i];
        s16 mount = Tea_zoiddat[zoid].default_parts[i + 10];
        if (part <= 0 || part >= 451 || mount < 0 || mount >= 28) continue;
        if (i == 8 || i == 9) {
            if (Tea_zoiddat[zoid].point_flags[i] == 1) GameZoid[gz].field_5E = part;
        } else {
            GameZoid[gz].mounts[mount] = part;
            GameZoid[gz].mount_colors[mount] = Tea_partsdat[part].color ?
                Tea_partsdat[part].color : Tea_zoiddat[zoid].part_colors[i];
        }
        if (i == 8) GameZoid[gz].mount_8 = mount;
        if (i == 9) GameZoid[gz].mount_9 = mount;
    }
    GameZoid[gz].color = Tea_zoiddat[zoid].default_color;
    if (Tea_zoiddat[zoid].point_flags[10] == 1) GameZoid[gz].field_5E = 0x115;
    if (Tea_zoiddat[zoid].point_flags[11] == 1) GameZoid[gz].field_5E = 0x18e;
}
#endif

#ifdef ZOIDS_PORT64
void menu_sDispAllHavePartsList_vs3(void)
{
    s16 list[450];
    s16 count = 0;
    if (!flag_AllHavePartsList)
        return;
    if (port_shop_terminal_overlay) {
        int quantities[450] = {};
        for (int i = 0; i < IveSave[0].owned_part_count && i < 450; ++i) {
            const int part = IveSave[0].owned_parts[i];
            if (part > 0 && part < 450 && quantities[part]++ == 0)
                list[count++] = part;
        }
        const int page = flag_AllHavePartsList;
        const int pages = (count + 12) / 13;
        if (page > (pages > 0 ? pages : 1)) {
            flag_AllHavePartsList = 0;
            return;
        }
        port_shop_inventory.page = page;
        port_shop_inventory.pages = pages;
        const int first = (page - 1) * 13;
        for (int i = first; i < count && i < first + 13; ++i) {
            const int part = list[i];
            auto &row = port_shop_inventory.rows[port_shop_inventory.count++];
            row.quantity = quantities[part];
            sprintf(row.name, "%.54s", Tea_partsdat[part].name);
        }
        return;
    }
    for (s16 i = 0; i < IveSave[0].owned_part_count; i++) {
        if (IveSave[0].owned_parts[i] > 0) {
            // VS3: unsure: decomp indexes by source slot even when empty slots occur.
            list[i] = IveSave[0].owned_parts[i];
            count++;
        }
    }
    if (!count) {
        flag_AllHavePartsList = 0;
        flag_AllHavePartsListold = 0;
        return;
    }
    s16 pages = count / 13;
    s16 rem = count % 13;
    if (pages >= 1 && rem == 0 && flag_AllHavePartsList > pages) {
        flag_AllHavePartsList = 0;
        return;
    }
    if (flag_AllHavePartsListanm[1] == 0)
        flag_AllHavePartsListanm[1] = 1;
    if (flag_AllHavePartsList > pages + 1 && flag_AllHavePartsListanm[1] != 3)
        flag_AllHavePartsList = 0;
    if (pages + 1 != flag_AllHavePartsList)
        rem = 13;
    flag_AllHavePartsListanm[0] = 1;
    flag_AllHavePartsListanm[1] = 2;
    SetAnimArc2((MenuArchive *)menu1p, 22, 2);
    HSD_JObj *root = ((MenuArchive *)menu1p)->joints[22];
    jobjAnim(root);
    sMakeMatrix(root);
    if (flag_AllHavePartsList) {
        jobjDispAll(GetChild(root, 0, -1, -1, -1, -1));
        for (s16 i = 0; i < 13; i++) {
            s16 part = i < rem ? list[i + (flag_AllHavePartsList - 1) * 13] : 0;
            PutParts(0, part, GetChild(root, 0, i + 1, -1, -1, -1));
        }
        if (!flag_AllHavePartsListanm[1] && !flag_AllHavePartsListanm[0])
            flag_AllHavePartsList = 0;
    }
}
#endif

#ifdef ZOIDS_PORT64
void menuSortPartsHave_vs3(void)
{
    // Stable passes: part ID, rank, then category.
    for (s32 key = 0; key < 3; ++key) {
        for (s32 i = 0; i < IveSave[0].owned_part_count - 1; ++i) {
            for (s32 j = 0; j < IveSave[0].owned_part_count - 1; ++j) {
                s16 a = IveSave[0].owned_parts[j], b = IveSave[0].owned_parts[j + 1];
                s16 ka = key == 0 ? a : key == 1 ? Tea_partsdat[a].rank : Tea_partsdat[a].category;
                s16 kb = key == 0 ? b : key == 1 ? Tea_partsdat[b].rank : Tea_partsdat[b].category;
                if (ka > kb) { IveSave[0].owned_parts[j] = b; IveSave[0].owned_parts[j + 1] = a; }
            }
        }
    }
}
#endif
}
#endif
