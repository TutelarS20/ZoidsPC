#include "../../port/src/port_menu_scope.h"
#include "../src/localization.h"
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
#include "../src/net_zoids_campaign.h"
#define IveSave (zoids_campaign_native_records())

#include "ttl_main_garage_terminal_internal.h"
#include "ttl_main_garage_hud_internal.h"
#include "ttl_main_garage_portraits_internal.h"
#ifdef ZOIDS_PORT64
bool port_terminal_ready();
#endif
#ifdef ZOIDS_PORT64
bool port_save_terminal_ready()
{
    return port_terminal_ready() && menusaveloadDataSelect;
}

void port_publish_save_terminal()
{
    PortSaveTerminal screen = {};
    screen.on = 1;
    screen.loading = menusaveloadmode == 1 || menusaveloadmode == 3;
    screen.card = menusaveloadslot;
    screen.selected = menuSLPos[0];
    screen.mission = GameMode.game_type == 4;
    screen.bl_campaign = screen.mission && PORT_IS_BL_CAMPAIGN;
    screen.prompt = port_terminal_prompt();
    for (int i = 0; i < 4; ++i) {
        const int slot = i + menuSLPos[2];
        auto &row = screen.rows[i];
        row.number = slot + 1;
        if (slot < 0 || slot >= 4 || menu_SlotDataOn[slot] != 1)
            continue;
        const auto &save = IveSave[slot + 5];
        row.occupied = 1;
        row.year = save.save_year;
        row.month = save.save_month + 1;
        row.day = save.save_day;
        row.seconds = save.play_time > 0 ? save.play_time : 0;
        row.zoids = save.owned_zoid_count;
        row.balance = save.money;
        row.stage = save.stage + 1;
        row.farm = save.field_1C87 == 1;
        if (save.field_1600 >= 0 && save.field_1600 < 121)
            port_pilot_name(row.pilot, sizeof row.pilot, save.field_1600);
        if (save.single_team == 1 && save.field_1602 >= 0 && save.field_1602 < 121)
            port_pilot_name(row.partner, sizeof row.partner, save.field_1602);
    }
    port_save_terminal_publish(&screen);
}
#endif

#ifdef ZOIDS_PORT64
int port_shop_reveal_step = -1;
#endif

#ifdef ZOIDS_PORT64
bool port_shop_terminal_available()
{
    return port_terminal_ready();
}

bool port_shop_terminal_active()
{
    return (menumodeShop == 1 || menumodeShop == 2) && port_shop_terminal_available();
}

void port_shop_publish_menu()
{
    if (menumode == 0 && port_shop_reveal_step < 0)
        return;

    PortShopBuy shop = {};
    shop.home = port_shop_reveal_step >= 0 || menumode == 1 || menumode == 10;
    shop.categories = !shop.home;
    shop.count = shop.home ? 3 : 4;
    shop.selling = menumodeShop == 2;
    shop.balance = IveSave[0].money;
    shop.selected = shop.home ? (menumode == 1 ? 2 : menumode == 10 && menusetsl[10] == 1 ? 1 : 0)
                              : menusetcl[2];
    shop.reveal = port_shop_reveal_step < 0 ? 1.0f :
        (float)port_shop_reveal_step / PORT_SHOP_REVEAL_STEPS;
    static const char *const home[] = {"BUY", "SELL", "EXIT"};
    static const char *const categories[] = {"ZOIDS", "WEAPON", "OPTION", "SUB PARTS"};
    for (int i = 0; i < shop.count; ++i)
        strcpy(shop.rows[i].name, shop.home ? home[i] : categories[i]);
    const int slot = IveSave[0].zoid_slot;
    if (slot >= 0 && slot < 30 && slot < IveSave[0].owned_zoid_count) {
        const int type = IveSave[0].owned_zoids[slot];
        if (type >= 0 && type < 300) {
            port_zoid_name(shop.featured_zoid, sizeof shop.featured_zoid, type);
            const unsigned long long hash = port_portrait_hash_slot(&IveSave[0], slot);
            shop.featured_hash = port_shop_portrait_exists(hash) ? hash : port_catalog_portrait_hash(type);
        }
    }
    shop.prompt = port_terminal_prompt();
    if (flag_AllHavePartsList)
        shop.inventory = port_shop_inventory;
    port_shop_buy_fallback(&shop);
}

PortShopBuy port_shop_terminal_page(int total, int category)
{
    PortShopBuy shop = {};
    shop.count = menusetmh[3] < PORT_SHOP_BUY_ROWS ? menusetmh[3] : PORT_SHOP_BUY_ROWS;
    shop.start = menusetst[3] > 0 && menusetst[3] < total ? menusetst[3] : 0;
    shop.total = total;
    shop.selected = menusetsl[3];
    if (shop.count > total - shop.start)
        shop.count = total - shop.start;
    if (shop.count < 0)
        shop.count = 0;
    if (shop.selected < 0 || shop.selected >= shop.count)
        shop.selected = 0;
    shop.balance = IveSave[0].money;
    shop.category = category;
    shop.selling = menumodeShop == 2;
    return shop;
}

bool port_shop_publish_parts()
{
    if (!port_shop_terminal_active() || menuzoidhavepartslist < 1 || menuzoidhavepartslist > 3)
        return false;
    PortShopBuy shop = port_shop_terminal_page(IveSave[0].list_count, menuzoidhavepartslist);
    if (shop.count <= 0) {
        shop.count = 1;
        shop.empty = 1;
        strcpy(shop.rows[0].name, "NO DATA");
        port_shop_buy_publish(&shop);
        return true;
    }
    if (!shop.selling && dlgzoidno >= 0 && dlgzoidno < 300)
        port_zoid_name(shop.compatible_zoid, sizeof shop.compatible_zoid, dlgzoidno);
    for (int row = 0; row < shop.count; ++row) {
        const int index = shop.start + row;
        if (index < 0 || index >= shop.total)
            continue;
        const int part = IveSave[0].list_parts[index];
        if (part < 0 || part >= 450)
            continue;
        const auto &data = Tea_partsdat[part];
        // Both strings on disc are Shift-JIS, including spaces in the short labels.
        const char *name = port_name_translation("part", part, data.name, data.short_name);
        if (name == data.short_name && *name)
            port_disc_text(shop.rows[row].name, sizeof shop.rows[row].name, name, sizeof data.short_name);
        else
            port_disc_name(shop.rows[row].name, sizeof shop.rows[row].name, "part", part, data.name, nullptr);
        if (row != shop.selected)
            continue;
        shop.price = shop.selling ? Tea_partsdat[part].field_54 : Tea_partsdat[part].price;
        shop.owned = menuSeartchPartsHave(part);
        shop.equipped = menuSeartchPartsAllZoid(part);
        char path[48];
        sprintf(path, "weapon/picture/%03d.tpl", part);
        if (HSD_JObj *picture = flPictureSelect(path)) {
            port_picture_parent(PIC_SUBTREE, 0);
            port_publish_subtree(picture, "shop.terminal_part", 0, PIC_OVERLAY, true);
        }
    }
    port_shop_buy_publish(&shop);
    return true;
}
#endif

}
