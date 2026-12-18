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
#include "../../port/src/net_zoids_campaign.h"
#include "../../port/src/net_squad_garage.h"
#include "../../port/src/mod/mod_api.h"
#ifdef ZOIDS_PORT64
#define IveSave (zoids_campaign_native_records())
#endif

s32 menufncZoidBattle_BattleMenuShop(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3)
        return menufncZoidBattle_BattleMenuShop_vs3();
#endif
    return menufncZoidBattle_BattleMenuShop_impl(false);
}

// Slot 3 is shared by the catalog, hangar and parts pages.
static void shop_resize_list(int count, int page)
{
    const int visible = count < page ? count : page;
    const int last = count ? count - 1 : 0;
    menusetmn[3] = count;
    menusetmh[3] = visible;
    if (menusetcl[3] > last) menusetcl[3] = last;
    if (menusetst[3] > count - visible) menusetst[3] = count - visible;
    menusetsl[3] = menusetcl[3] - menusetst[3];
}

// Keep drawing the active page while the host serializes orders. Rebuild
// from the acknowledged stock even on rejection (another player may have sold it).
static bool shop_trade(unsigned action, unsigned item)
{
    const bool submitted = zoids_campaign_request(action, item);
    while (submitted && squad_trade_pending() && zoids_lobby_state() == ZOIDS_STATE_LOBBY) {
        sPadAll();
        menu_sDispBattleShop();
    }
    if (zoids_lobby_state() != ZOIDS_STATE_LOBBY) return false;
    if (!submitted || !squad_trade_succeeded()) SeCancel();
    return true;
}

enum class ShopPage { Menu, Catalog, Hangar, BuyParts, SellParts };

// Refresh only between inputs. The preview can temporarily occupy a free slot.
static bool shop_page_active(bool online, ShopPage page, s16 *slots)
{
    if (!online) return true;
    if (zoids_lobby_state() != ZOIDS_STATE_LOBBY) return false;
    if (!zoids_campaign_native_refresh()) return true;
    auto &save = IveSave[0];
    slots[0] = slots[2] = save.zoid_slot;
    slots[1] = save.partner_slot;
    save.field_15F8 = save.zoid_slot;
    menuSortPartsHave();
    const int category = menusetcl[2];
    if (page == ShopPage::Menu) return true;
    if (page == ShopPage::BuyParts || page == ShopPage::SellParts) {
        if (page == ShopPage::SellParts) menuPartsHaveListZoid(category, -1);
        else if (category == 1) menuPartsShopListAttackerCompareZoid(category, dlgzoidno);
        else menuPartsShopListZoid(category, dlgzoidno);
        shop_resize_list(save.list_count, 5);
    } else {
        menudispshophavezoidlist = menumodeShop;
        shop_resize_list(page == ShopPage::Catalog ? (u8)save.zoid_list_count : save.owned_zoid_count, 4);
    }
    return menusetmn[3] > 0;
}

s32 menufncZoidBattle_BattleMenuShop_impl(bool vs3)
{
    const bool online = vs3 && zoids_campaign_native_active();
    s32 unk0 = 0;
    s32 unk1 = 0;
    s32 unk2 = 0;
    s16 zn[3];
    s32 unk3 = 0;
    s32 unk4 = 0;
    f32 unkf = 0.0f;
    s32 i = 0;
    s32 k = 0;
    s32 mn = 0;
    s32 color = 1;
    s32 j = 0;
    s32 change = 0;
    s32 count;
    s32 sel;

    menumode = 0;
    dlgpersonno = 0;
    dlgzoidno = 0;
    menumodeShop = 0;
    TEA_SetTimerInit();
    memcpy(&IveSave[4], &IveSave[0], sizeof(GameSaveRecord));
    // The shop sorts this list in place. Restore stock separately from purchases.
    auto &stock = IveSave[0];
    s16 original_list[300];
    s8 original_got[300];
    const auto original_count = stock.zoid_list_count;
    const auto original_total = stock.field_1A0F;
    const bool custom = vs3 && !online && GameMode.game_type == 1 && port_vs_variant_id(0) >= 0;
    if (custom) {
        memcpy(original_list,stock.zoid_list,sizeof original_list);
        memcpy(original_got,stock.zoid_got,sizeof original_got);
        for (int v = 0; port_vs_variant_id(v) >= 0; ++v) {
            const int id = port_vs_variant_id(v);
            const int n = (u8)stock.zoid_list_count;
            if (n >= 255 || Tea_zoiddat[id].field_50 <= 0) continue;
            int row = 0;
            while (row < n && stock.zoid_list[row] != id) ++row;
            if (row != n) continue;
            stock.zoid_list[n] = (s16)id;
            stock.zoid_got[n] = 1;
            stock.zoid_list_count = (s8)(n+1);
            stock.field_1A0F = (u8)(n+1);
            OSReport("mods: shop variant %d price=%d\n",id,Tea_zoiddat[id].field_50);
        }
    }
    if (vs3)
        ttl_SortZoidKind(0, 5);
    else
        ttl_SortZoid(0);
    menudispyesnoflag = 0;
    menubackcampos[0] = menubackcambak[0] - 2.0;
    for (i = 0; i < 12; i++) {
#ifdef ZOIDS_PORT64
        if (vs3)
            port_shop_reveal_step = i + 1;
#endif
        menubackintpos[0] = menubackintbak[0] - i * 0.5;
        menu_sDispBattleShop();
    }
    menubackintpos[0] = menubackintbak[0] - 6.0;
    menu_sDispBattleShop();
    for (j = 0; j < 7; j++) {
        menusetbtanm[j].old = menusetbtanm[j].cur = 0;
        menusetbtanm[j].state = 1;
    }
    j = 7;
    menusetbtanm[j].old = menusetbtanm[j].cur = 1;
    menusetbtanm[j].state = 0;
    j = 8;
    menusetbtanm[j].old = menusetbtanm[j].cur = 0;
    menusetbtanm[j].state = 0;
    for (j = 9; j < 11; j++) {
        menusetbtanm[j].old = menusetbtanm[j].cur = 0;
        menusetbtanm[j].state = 0;
    }
    for (i = 0; i < 20; i++) {
        menusetcl[i] = 0;
        menusetsl[i] = 0;
        menusetst[i] = 0;
        menusetmh[i] = 0;
        menusetmn[i] = 0;
    }
    menusetcl[1] = 0;
    menusetsl[1] = 0;
    menusetmh[1] = 1;
    menusetmn[1] = 1;
    menusetcl[2] = 0;
    menusetsl[2] = 0;
    menusetmh[2] = 4;
    menusetmn[2] = 4;
    menusetcl[3] = 0;
    menusetsl[3] = 0;
    menusetmh[3] = 4;
    menusetmn[3] = IveSave[0].owned_zoid_count;
    if (menusetmn[3] < 4)
        menusetmh[3] = menusetmn[3];
    i = 4;
    menusetcl[i] = 0;
    menusetsl[i] = 0;
    menusetmh[i] = 8;
    menusetmn[i] = 10;
    i = 6;
    menusetcl[i] = 0;
    menusetsl[i] = 0;
    menusetmh[i] = 3;
    menusetmn[i] = 3;
    i = 5;
    menusetcl[i] = 0;
    menusetsl[i] = 0;
    menusetmh[i] = 5;
    i = 7;
    menusetcl[i] = 0;
    menusetsl[i] = 0;
    menusetmh[i] = 5;
    menusetmn[i] = 10;
    i = 8;
    menusetcl[i] = 0;
    menusetsl[i] = 0;
    menusetmh[i] = 5;
    menusetmn[i] = 10;
    i = 10;
    menusetcl[i] = 0;
    menusetsl[i] = 0;
    menusetmh[i] = 2;
    menusetmn[i] = 2;
    menusetbtanm[7].cur = 0;
    menumode = 1;
#ifdef ZOIDS_PORT64
    if (vs3 && port_shop_terminal_available())
        menumode = 10;
    port_shop_reveal_step = -1;
#endif
    menuZoidBattleShopmenubuttonset();
    dlgzoidno = IveSave[0].owned_zoids[menusetst[3]];
    menudispshophavezoidlist = 0;
    menuzoidhavepartslist = 0;
    menusetbtanm[10].cur = 0;
    menusetbtanm[10].state = 1;
    menu_sDispBattleShop();
    menucuranm[0] = 1;
    SetMenuMsgAdr(0x4f, menudispwinstr);
    zn[0] = IveSave[0].zoid_slot;
    if ((u8)menuZoidBattleModeSingleTeam == 1)
        zn[1] = IveSave[0].partner_slot;
    else
        zn[1] = -1;
    zn[2] = IveSave[0].zoid_slot;
    flag_AllHavePartsList = 0;
    menuSortPartsHave();
    menuDetailMode = 1;
    detCustm(IveSave[0].zoid_slot);
    flPicturePrologue();
    while (shop_page_active(online, ShopPage::Menu, zn)) {
        sPadAll();
#ifdef ZOIDS_PORT64
        if (online) {
            zoids_campaign_tick();
            if (zoids_lobby_state() != ZOIDS_STATE_LOBBY) break;
        }
#endif
        if (vs3) {
            sPad2->field_47 = 0;
            sPad2->field_62 = 0;
            menuSE_FLAG_L = 0;
            menuSE_FLAG_R = 0;
        }
#ifdef ZOIDS_PORT64
        const bool terminal_home = (menumode == 1 || menumode == 10) && port_shop_terminal_available();
        if (terminal_home) {
            s16 row = menumode == 1 ? 2 : menusetsl[10];
            s16 scroll = 0;
            row = TEA_menufnc(&row, &scroll, 3, 3);
            menumode = row == 2 ? 1 : 10;
            if (menumode == 10)
                menusetsl[10] = menusetcl[10] = row;
        } else
#endif
        menusetcl[menumode] = TEA_menufnc(&menusetsl[menumode], &menusetst[menumode], menusetmn[menumode], menusetmh[menumode]);
        if (menumode == 1)
            SetMenuMsgAdr(0x58, menudispwinstr);
        if (menumode == 10)
            SetMenuMsgAdr(menusetcl[menumode] + 0x39, menudispwinstr);
        if (menumode == 2)
{
            i = menusetcl[menumode] + (menumodeShop - 1) * 4;
            SetMenuMsgAdr(i + 0x3b, menudispwinstr);
        }
        if (sPad1->field_4F || sPad1->field_53) {
            if (menumode == 4 || menumode == 7)
                menufnczoidmountpointdispset(menusetcl[4]);
            menuZoidBattleShopmenubuttonset();
        }
        if (sPad1->field_50 || sPad1->field_54) {
            if (menumode == 4 || menumode == 7)
                menufnczoidmountpointdispset(menusetcl[4]);
            menuZoidBattleShopmenubuttonset();
        }
        if (sPad1->field_51 || sPad1->field_55) {
            if (menumode == 1) {
                menumode = 10;
#ifdef ZOIDS_PORT64
                if (terminal_home)
                    menusetsl[10] = menusetcl[10] = 0;
#endif
                if (vs3) SeSelectB();
                menuZoidBattleShopmenubuttonset();
            }
        }
        if (sPad1->field_52 || sPad1->field_56) {
            if (menumode == 10) {
                menumode = 1;
                if (vs3) SeSelectB();
            }
            menuZoidBattleShopmenubuttonset();
        }
        if (sPad1->field_5C)
            flag_AllHavePartsList++;
        ttl_batshop_detailsetparam();
        if (sPad1->pressed_a) {
            if (menumode == 1) {
                SeRet();
                menudispwinstr[0] = 0;
                break;
            }
            if (menumode == 10) {
                SeRet();
                if (menusetcl[menumode] == 0) {
                    menumodeShop = 1;
                    menusetbtanm[10].cur = 1;
                    menusetbtanm[10].state = 1;
                    while (menusetbtanm[10].cur != 2)
                        menu_sDispBattleShop();
                    menusetbtanm[7].cur = 0;
                    menusetbtanm[7].state = 1;
                    while (menusetbtanm[7].cur != 1)
                        menu_sDispBattleShop();
                    menusetcl[3] = 0;
                    menusetsl[3] = 0;
                    menusetst[3] = 0;
                    menusetmh[3] = 4;
                    menusetmn[3] = (u8)IveSave[0].zoid_list_count;
                    if (menusetmn[3] < 4)
                        menusetmh[3] = menusetmn[3];
                    menusetbtanm[5].cur = 3;
                }
                if (menusetcl[menumode] == 1) {
                    menumodeShop = 2;
                    menusetbtanm[10].cur = 4;
                    menusetbtanm[10].state = 1;
                    while (menusetbtanm[10].cur != 5)
                        menu_sDispBattleShop();
                    menusetbtanm[7].cur = 0;
                    menusetbtanm[7].state = 1;
                    while (menusetbtanm[7].cur != 1)
                        menu_sDispBattleShop();
                    menusetcl[3] = 0;
                    menusetsl[3] = 0;
                    menusetst[3] = 0;
                    menusetmh[3] = 4;
                    menusetmn[3] = IveSave[0].owned_zoid_count;
                    if (menusetmn[3] < 4)
                        menusetmh[3] = menusetmn[3];
                    menusetbtanm[6].cur = 3;
                    menuSortPartsHave();
                }
                menumode = 2;
                menuZoidBattleShopmenubuttonset();
                continue;
            }
            if (menumode == 2) {
                if (menusetcl[menumode] == 0) {
                    if ((menumodeShop == 1 && IveSave[0].zoid_list_count == 0) ||
                        (menumodeShop == 2 && IveSave[0].owned_zoid_count == 0)) {
                        change = 0;
                        SeCancel();
                        continue;
                    }
                    SeRet();
                    menusetcl[3] = 0;
                    menusetsl[3] = 0;
                    menusetst[3] = 0;
                    menusetmh[3] = 4;
                    if (menumodeShop == 1)
                        menusetmn[3] = (u8)IveSave[0].zoid_list_count;
                    if (menumodeShop == 2)
                        menusetmn[3] = IveSave[0].owned_zoid_count;
                    if (menusetmn[3] < 4)
                        menusetmh[3] = menusetmn[3];
                    menumode = 3;
                    menuZoidBattleShopmenubuttonset();
                    menu_sDispBattleShop();
                    menusetbtanm[7].cur = 2;
                    menusetbtanm[7].state = 1;
                    while (menusetbtanm[7].cur != 3)
                        menu_sDispBattleShop();
                    menudispshophavezoidlist = menumodeShop;
                    menusetbtanm[8].cur = 1;
                    menu_sDispBattleShop();
                    IveSave[0].field_15F8 = IveSave[0].zoid_slot;
                    if (menumodeShop == 1) {
                        menuDetailMode = 2;
                        detZoid(-1);
                        while (shop_page_active(online, ShopPage::Catalog, zn)) {
                            sPadAll();
                            if (vs3) { sPad2->field_47 = 0; sPad2->field_62 = 0; }
                            menu_sDispBattleShop();
                            menusetcl[3] = (vs3 ? TEA_menufnc0(&menusetsl[3], &menusetst[3], menusetmn[3], menusetmh[3], 1, 1) : TEA_menufnc(&menusetsl[3], &menusetst[3], menusetmn[3], menusetmh[3]));
                            detZoid(IveSave[0].zoid_list[menusetcl[3]]);
                            if (sPad1->field_5C)
                                flag_AllHavePartsList++;
                            if (sPad1->field_5E) {
                                SeCancel();
                                menuDetailMode = 1;
                                detZoid(-1);
                                break;
                            }
                            if (!sPad1->pressed_a)
                                continue;
#ifdef ZOIDS_PORT64
                            if (online && zoids_campaign_owned(IveSave[0].zoid_list[menusetcl[3]])) {
                                SeCancel();
                                continue;
                            }
#endif
                            menudispshophavezoidlist = 0;
                            if (IveSave[0].owned_zoid_count >= 30) {
                                SeCancel();
                                menudispyesnoflag = 1;
                                menudispyesnopoint = 1;
                                do {
                                    sPadAll();
                                    if (vs3) { sPad2->field_47 = 0; sPad2->field_62 = 0; }
                                    menudispyesnopoint = menuYesNo(menudispyesnopoint, GetMenuMsgAdr(0x4f), "BUY");
                                    menu_sDispBattleShop();
                                } while (!sPad1->pressed_a);
                                menudispyesnoflag = 0;
                                menu_sDispBattleShop();
                                menudispshophavezoidlist = menumodeShop;
                                continue;
                            }
                            dlgzoidno = IveSave[0].zoid_list[menusetcl[3]];
                            if (IveSave[0].money >= Tea_zoiddat[dlgzoidno].field_50) {
#ifdef ZOIDS_PORT64
                                port_shop_lift = ShopLift::Personal;
#endif
                                SeRet();
                                SeLiftStart();
                                menu_StageUpDownFlag = 0;
                                menuDetailMode = 0;
                                while (menu_sDispBattleStageDown(1) == 0)
                                    menu_sDispBattleShop();
                                SeLiftStop();
                                ttl_WeaponAllUnMount(IveSave[0].field_15F8);
                                ZoidPurge(&Zoid[0]);
#ifdef ZOIDS_PORT64
                                port_shop_lift = ShopLift::Stock;
#endif
                                ttl_GameZoidSetZoidDefParts(0, dlgzoidno);
                                if (dlgzoidno != -1) {
                                    ZoidInit(&Zoid[0], dlgzoidno);
                                    if (vs3) ZoidSetAnim(&Zoid[0], 0x67);
                                }
                                color = Zoid[0].field_1DDC;
                                color = GameZoid[0].color;
                                if (!ZoidColor(&Zoid[0], color, 0))
                                    ZoidColor(&Zoid[0], 0, 0);
                                ttl_IveSaveSetZoidDefParts(0, IveSave[0].owned_zoid_count, dlgzoidno);
                                ttl_WeaponAllMount(IveSave[0].owned_zoid_count);
                                SeLiftStart();
                                menu_StageUpDownFlag = 0;
                                menuDetailMode = 0;
                                while (menu_sDispBattleStageDown(0) == 0)
                                    menu_sDispBattleShop();
                                SeLiftStop();
                                menudispyesnopoint = 1;
                                menufncShopyesno(1);
                                if (online && menudispyesnopoint != 0) {
                                    if (!shop_trade(ZOIDS_GARAGE_BUY_ZOID, dlgzoidno)) goto shop_done;
                                    // Restore the local model on the lift before accepting another input.
                                    if (!zoids_campaign_native_open()) goto shop_done;
                                    zn[0] = zn[2] = IveSave[0].zoid_slot;
                                } else if (menudispyesnopoint != 0) {
#ifdef ZOIDS_PORT64
                                    port_shop_lift = ShopLift::Idle;
#endif
                                    IveSave[0].money -= Tea_zoiddat[dlgzoidno].field_50;
                                    IveSave[0].zoid_slot = IveSave[0].owned_zoid_count;
                                    IveSave[0].field_15F4 = IveSave[0].owned_zoids[IveSave[0].zoid_slot];
                                    zn[2] = IveSave[0].zoid_slot;
                                    IveSave[0].owned_zoid_count++;
                                    menudispshophavezoidlist = menumodeShop;
                                    menuZoidBattleShopmenubuttonset();
                                    continue;
                                }
                                SeLiftStart();
                                menu_StageUpDownFlag = 0;
                                menuDetailMode = 0;
                                while (menu_sDispBattleStageDown(1) == 0)
                                    menu_sDispBattleShop();
                                SeLiftStop();
                                ZoidWeaponPurge(Zoid);
                                ZoidPurge(&Zoid[0]);
#ifdef ZOIDS_PORT64
                                // Keep the lift framing, but restore paint before the platform rises.
                                port_shop_lift = ShopLift::Personal;
#endif
                                IveSave[0].field_15F4 = IveSave[0].owned_zoids[IveSave[0].zoid_slot];
                                if (IveSave[0].field_15F4 != -1) {
                                    ZoidInit(Zoid, IveSave[0].field_15F4);
                                    ZoidSetAnim(&Zoid[0], 0x67);
                                }
                                ttl_WeaponAllMount(IveSave[0].zoid_slot);
                                color = IveSave[0].zoid_color[IveSave[0].zoid_slot];
                                if (ZoidColor(Zoid, color, 0) == 0)
                                    ZoidColor(Zoid, 0, 0);
                                SeLiftStart();
                                menu_StageUpDownFlag = 0;
                                menuDetailMode = 0;
                                while (menu_sDispBattleStageDown(0) == 0)
                                    menu_sDispBattleShop();
                                SeLiftStop();
                                menudispshophavezoidlist = menumodeShop;
                                if (!online) // Co-op already restored the host's complete hangar.
                                    IveSave[0].owned_zoids[IveSave[0].owned_zoid_count] = -1;
#ifdef ZOIDS_PORT64
                                port_shop_lift = ShopLift::Idle;
#endif
                            } else {
                                MessageBoxBatShopNoBp();
                                menudispshophavezoidlist = menumodeShop;
                            }
                        }
                    } else if (menumodeShop == 2) {
                        menusetmn[3] = IveSave[0].owned_zoid_count;
                        detCustm(-1);
                        while (shop_page_active(online, ShopPage::Hangar, zn)) {
                            sPadAll();
                            if (vs3) { sPad2->field_47 = 0; sPad2->field_62 = 0; }
                            menu_sDispBattleShop();
                            menusetcl[3] = (vs3 ? TEA_menufnc0(&menusetsl[3], &menusetst[3], menusetmn[3], menusetmh[3], 1, 1) : TEA_menufnc(&menusetsl[3], &menusetst[3], menusetmn[3], menusetmh[3]));
                            if (sPad1->field_5C)
                                flag_AllHavePartsList++;
                            if (sPad1->field_5E) {
                                SeCancel();
                                detCustm(-1);
                                break;
                            }
                            detCustm(menusetcl[3]);
                            if (!sPad1->pressed_a)
                                continue;
                            OSReport("menu set cl =%2d \n", menusetcl[3]);
                            if (zn[0] == menusetcl[3]) {
                                SeBuzzerC();
                                continue;
                            }
                            if (zn[1] == menusetcl[3] && (u8)menuZoidBattleModeSingleTeam == 1) {
                                SeBuzzerC();
                                continue;
                            }
                            // VS3: unsure: field_54 uses the port's existing raw sell-price representation.
                            if (vs3 && *(s32 *)Tea_zoiddat[IveSave[0].owned_zoids[menusetcl[3]]].field_54 == 0) {
                                SeBuzzerC();
                                continue;
                            }
                            if (IveSave[0].owned_zoid_count <= 2) {
                                SeBuzzerC();
                                continue;
                            }
                            detCustm(-1);
                            SeRet();
                            menudispyesnopoint = 1;
                            menufncShopyesno(0);
                            if (menudispyesnopoint == 0) {
                                menudispshophavezoidlist = menumodeShop;
                                continue;
                            }
                            if (online) {
                                if (!shop_trade(ZOIDS_GARAGE_SELL_ZOID, menusetcl[3])) goto shop_done;
                                continue;
                            }
                            ttl_WeaponAllUnMount(menusetcl[3]);
                            for (i = 0; i < 8; i++) {
                                if ((k = ttl_ZoidRemoveContractWep(0, menusetcl[3], i)) != -1) {
                                    if (IveSave[0].owned_part_count < 450)
                                        ttl_HaveAddParts(0, k);
                                    else
                                        IveSave[0].money += Tea_partsdat[k].field_54;
                                }
                            }
                            if ((k = ttl_ZoidRemoveContractOpt(0, menusetcl[3])) != -1) {
                                if (IveSave[0].owned_part_count < 450)
                                    ttl_HaveAddParts(0, k);
                                else
                                    IveSave[0].money += Tea_partsdat[k].field_54;
                            }
                            for (i = 0; i < 3; i++) {
                                if ((k = ttl_ZoidRemoveContractSub(0, menusetcl[3], i)) != -1) {
                                    if (IveSave[0].owned_part_count < 450)
                                        ttl_HaveAddParts(0, k);
                                    else
                                        IveSave[0].money += Tea_partsdat[k].field_54;
                                }
                            }
                            menudispshophavezoidlist = 0;
                            change = 0;
                            dlgzoidno = IveSave[0].owned_zoids[menusetcl[3]];
                            IveSave[0].money += *(s32 *)Tea_zoiddat[dlgzoidno].field_54;
                            i = menusetcl[3];
                            zn[2] = i;
                            menuZoidPartsCopy(0, IveSave[0].owned_zoid_count - 1, 0, i);
                            menusetmn[3]--;
                            if ((s16)menusetmn[3] < menusetmh[3])
                                menusetmh[3] = menusetmn[3];
                            if (menusetmn[3] - 1 < menusetcl[3] && menusetst[3] > 0)
                                menusetst[3]--;
                            if (menusetmh[3] - 1 < menusetsl[3])
                                menusetsl[3] = menusetmh[3] - 1;
                            IveSave[0].owned_zoid_count--;
                            IveSave[4].owned_zoid_count--;
                            if (IveSave[0].owned_zoid_count == zn[0]) {
                                zn[0] = i;
                                IveSave[0].field_15F4 = i;
                                OSReport("mine change col=%d \n", i);
                            }
                            if ((u8)menuZoidBattleModeSingleTeam == 1 && IveSave[0].owned_zoid_count == zn[1]) {
                                zn[1] = i;
                                IveSave[0].field_15FA = i;
                                OSReport("partnar change col=%d \n", i);
                            }
                            menusetcl[3] = 0;
                            menusetst[3] = 0;
                            IveSave[0].owned_zoids[i] = IveSave[0].owned_zoids[IveSave[0].owned_zoid_count];
                            IveSave[0].owned_zoids[IveSave[0].owned_zoid_count] = -1;
                            IveSave[0].zoid_slot = zn[0];
                            IveSave[0].partner_slot = zn[1];
                            IveSave[0].field_15F4 = IveSave[0].owned_zoids[zn[0]];
                            IveSave[0].field_15FA = zn[1] < 0 ? -1 : IveSave[0].owned_zoids[zn[1]];
                            OSReport("Err 2:etczn=%d cl[3]=%d znum=%d \n", zn[2], menusetcl[3], IveSave[0].owned_zoid_count);
                            OSReport("Err 2:%d\n", menusetcl[3]);
                            menuDetailMode = 0;
                            ZoidWeaponPurge(&Zoid[0]);
                            ZoidPurge(&Zoid[0]);
                            zn[2] = menusetcl[3];
                            ZoidInit(Zoid, IveSave[0].field_15F4);
                            ZoidSetAnim(&Zoid[0], 0x67);
                            ttl_WeaponAllMount(IveSave[0].zoid_slot);
                            color = IveSave[0].zoid_color[IveSave[0].zoid_slot];
                            if (ZoidColor(&Zoid[0], color, 0) == 0)
                                ZoidColor(&Zoid[0], 0, 0);
                            i = IveSave[0].owned_zoid_count;
                            IveSave[0].zoid_color[i] = 0;
                            IveSave[4].zoid_color[i] = 0;
                            IveSave[0].owned_zoids[i] = -1;
                            IveSave[4].owned_zoids[i] = -1;
                            for (k = 0; k < 28; k++)
                                IveSave[0].zoid_parts[i][k] = -1;
                            for (k = 0; k < 28; k++)
                                IveSave[4].zoid_parts[i][k] = -1;
                            for (k = 0; k < 3; k++)
                                IveSave[0].zoid_field_11DA[i][k] = -1;
                            for (k = 0; k < 3; k++)
                                IveSave[4].zoid_field_11DA[i][k] = -1;
                            IveSave[0].zoid_field_119E[i] = -1;
                            menudispshophavezoidlist = menumodeShop;
                        }
                    }
                    menusetbtanm[8].cur = 3;
                    while (menusetbtanm[8].cur != 0)
                        menu_sDispBattleShop();
                    menusetbtanm[8].cur = 0;
                    menu_sDispBattleShop();
                    menudispshophavezoidlist = 0;
                    menuanmend = 0;
                    menusetbtanm[7].cur = 4;
                    menusetbtanm[7].state = 1;
                    menu_sDispBattleShop();
                    menumode = 2;
                    menudispshophavezoidlist = 0;
                    menumode = 2;
                    menusetcl[2] = 0;
                    menusetsl[2] = 0;
                    menusetst[2] = 0;
                    menuZoidBattleShopmenubuttonset();
                    menusetbtanm[menusetcl[menumode]].cur = 2;
                    continue;
                } else if (menusetcl[menumode] == 1) {
                    if (menumodeShop == 1) {
                        if (IveSave[0].owned_zoid_count == 0) {
                            SeCancel();
                            continue;
                        }
                        SeRet();
                        SetMenuMsgAdr(0x44, menudispwinstr);
                        menusetbtanm[7].cur = 5;
                        menusetbtanm[7].state = 1;
                        while (menusetbtanm[7].cur != 6)
                            menu_sDispBattleShop();
                        menusetbtanm[5].cur = 3;
                        menusetbtanm[1].cur = 3;
                        menusetcl[3] = 0;
                        menusetsl[3] = 0;
                        menusetst[3] = 0;
                        menusetmh[3] = 4;
                        menusetmn[3] = IveSave[0].owned_zoid_count;
                        if (menusetmn[3] < 4)
                            menusetmh[3] = menusetmn[3];
                        menudispshophavezoidlist = 2;
                        menusetbtanm[8].cur = 1;
                        menu_sDispBattleShop();
                        while (shop_page_active(online, ShopPage::Hangar, zn)) {
                            sPadAll();
                            if (vs3) { sPad2->field_47 = 0; sPad2->field_62 = 0; }
                            menu_sDispBattleShop();
                            menusetcl[3] = (vs3 ? TEA_menufnc0(&menusetsl[3], &menusetst[3], menusetmn[3], menusetmh[3], 1, 1) : TEA_menufnc(&menusetsl[3], &menusetst[3], menusetmn[3], menusetmh[3]));
                            if (sPad1->field_5C)
                                flag_AllHavePartsList++;
                            if (sPad1->field_5E) {
                                SeCancel();
                                break;
                            }
                            detCustm(menusetcl[3]);
                            if (!sPad1->pressed_a)
                                continue;
                            dlgzoidno = IveSave[0].owned_zoids[menusetcl[3]];
                            i = menusetsl[3];
                            k = menusetst[3];
                            mn = menusetmn[3];
                            menuPartsShopListAttackerCompareZoid(1, dlgzoidno);
                            if (IveSave[0].list_count == 0) {
                                SeCancel();
                                if (vs3) MessageBoxBatShop(GetMenuMsgAdr(0x59));
                                break;
                            }
                            SeRet();
                            menusetbtanm[8].cur = 3;
                            while (menusetbtanm[8].cur != 0)
                                menu_sDispBattleShop();
                            menudispshophavezoidlist = 0;
                            menusetcl[3] = menusetsl[3] = 0;
                            menusetst[3] = 0;
                            menusetmh[3] = 5;
                            menusetmn[3] = IveSave[0].list_count;
                            if (menusetmn[3] < 5)
                                menusetmh[3] = menusetmn[3];
                            menuzoidhavepartslist = 1;
                            menusetbtanm[8].cur = 4;
                            while (menusetbtanm[8].cur != 5)
                                menu_sDispBattleShop();
                            while (shop_page_active(online, ShopPage::BuyParts, zn)) {
                                sPadAll();
                                if (vs3) { sPad2->field_47 = 0; sPad2->field_62 = 0; }
                                menu_sDispBattleShop();
                                menusetcl[3] = (vs3 ? TEA_menufnc0(&menusetsl[3], &menusetst[3], menusetmn[3], menusetmh[3], 1, 1) : TEA_menufnc(&menusetsl[3], &menusetst[3], menusetmn[3], menusetmh[3]));
                                if (sPad1->field_5C)
                                    flag_AllHavePartsList++;
                                if (sPad1->field_5E) {
                                    SeCancel();
                                    SetMenuMsgAdr(0x44, menudispwinstr);
                                    break;
                                }
                                detWeapon(IveSave[0].list_parts[menusetcl[3]]);
                                if (!sPad1->pressed_a)
                                    continue;
                                if (IveSave[0].owned_part_count >= 450) {
                                    SeCancel();
                                    menudispyesnoflag = 1;
                                    menudispyesnopoint = 1;
                                    do {
                                        sPadAll();
                                        if (vs3) { sPad2->field_47 = 0; sPad2->field_62 = 0; }
                                        menudispyesnopoint = menuYesNo(menudispyesnopoint, GetMenuMsgAdr(0x50), "BUY");
                                        menu_sDispBattleShop();
                                    } while (!sPad1->pressed_a);
                                    menudispyesnoflag = 0;
                                    menu_sDispBattleShop();
                                    continue;
                                }
                                dlgpartsno = IveSave[0].list_parts[menusetcl[3]];
                                if (IveSave[0].money >= Tea_partsdat[dlgpartsno].price) {
                                    SeRet();
                                    menudispyesnopoint = 1;
                                    menufncShopyesno(1);
                                    if (menudispyesnopoint != 1)
                                        continue;
                                    if (online) {
                                        if (!shop_trade(ZOIDS_GARAGE_BUY_PART, dlgpartsno)) goto shop_done;
                                        continue;
                                    }
                                    IveSave[0].owned_parts[IveSave[0].owned_part_count] = dlgpartsno;
                                    IveSave[0].owned_part_count++;
                                    IveSave[0].money -= Tea_partsdat[dlgpartsno].price;
                                } else {
                                    MessageBoxBatShopNoBp();
                                }
                            }
                            menusetsl[3] = i;
                            menusetst[3] = k;
                            menusetcl[3] = i + k;
                            shop_resize_list(online ? IveSave[0].owned_zoid_count : mn, 4);
                            menusetbtanm[8].cur = 6;
                            while (menusetbtanm[8].cur != 0)
                                menu_sDispBattleShop();
                            menuzoidhavepartslist = 0;
                            menudispshophavezoidlist = 2;
                            menusetbtanm[8].cur = 1;
                            SetMenuMsgAdr(0x44, menudispwinstr);
                            detCustm(-2);
                        }
                        menusetbtanm[8].cur = 3;
                        while (menusetbtanm[8].cur != 0)
                            menu_sDispBattleShop();
                        menudispshophavezoidlist = 0;
                        menusetbtanm[7].cur = 7;
                        menusetbtanm[7].state = 1;
                        menu_sDispBattleShop();
                        menumode = 2;
                        menuZoidBattleShopmenubuttonset();
                        detCustm(-1);
                    } else if (menumodeShop == 2) {
                        menuPartsHaveListZoid(1, -1);
                        if (IveSave[0].list_count == 0) {
                            MessageBoxBatShopNoParts();
                            continue;
                        }
                        SeRet();
                        menusetbtanm[7].cur = 5;
                        menusetbtanm[7].state = 1;
                        while (menusetbtanm[7].cur != 6)
                            menu_sDispBattleShop();
                        menusetbtanm[6].cur = 3;
                        menusetbtanm[1].cur = 3;
                        menusetcl[3] = menusetsl[3] = 0;
                        menusetst[3] = 0;
                        menusetmh[3] = 5;
                        menusetmn[3] = IveSave[0].list_count;
                        if (menusetmn[3] < 5)
                            menusetmh[3] = menusetmn[3];
                        menuzoidhavepartslist = 1;
                        menusetbtanm[8].cur = 7;
                        while (menusetbtanm[8].cur != 8)
                            menu_sDispBattleShop();
                        shopDispParts(0);
                        while (shop_page_active(online, ShopPage::SellParts, zn)) {
                            sPadAll();
                            if (vs3) { sPad2->field_47 = 0; sPad2->field_62 = 0; }
                            menu_sDispBattleShop();
                            menusetcl[3] = (vs3 ? TEA_menufnc0(&menusetsl[3], &menusetst[3], menusetmn[3], menusetmh[3], 1, 1) : TEA_menufnc(&menusetsl[3], &menusetst[3], menusetmn[3], menusetmh[3]));
                            if (sPad1->field_5C)
                                flag_AllHavePartsList++;
                            if (sPad1->field_5E) {
                                SeCancel();
                                break;
                            }
                            detWeapon(IveSave[0].list_parts[menusetcl[3]]);
                            if (!sPad1->pressed_a)
                                continue;
                            count = IveSave[0].list_count;
                            sel = menusetcl[3];
                            if (IveSave[0].list_parts[sel] <= 0 || count <= 0) {
                                SeCancel();
                                continue;
                            }
                            SeRet();
                            menudispyesnopoint = 1;
                            menufncShopyesno(0);
                            if (menudispyesnopoint == 0)
                                continue;
                            if (online) {
                                if (!shop_trade(ZOIDS_GARAGE_SELL_PART, IveSave[0].list_parts[sel])) goto shop_done;
                                continue;
                            }
                            OSReport("po=%d parts=%d col=%d max=%d \n", IveSave[0].list_flag[sel], (dlgpartsno = IveSave[0].list_parts[sel], dlgpartsno), menusetcl[3], count);
                            IveSave[0].money += Tea_partsdat[dlgpartsno].field_54;
                            menuDelPartsHave(dlgpartsno);
                            menuSortPartsHave();
                            menuPartsHaveListZoid(1, -1);
                            menusetmn[3] = IveSave[0].list_count;
                            if (menusetmn[3] < menusetmh[3])
                                menusetmh[3] = menusetmn[3];
                            if (menusetmn[3] - 1 < menusetcl[3])
                                menusetsl[3] = menusetmn[3] - 1;
                            if (menusetmn[3] - 1 < menusetcl[3] && menusetst[3] > 0)
                                menusetst[3]--;
                            if (menusetmh[3] - 1 < menusetsl[3])
                                menusetsl[3] = menusetmh[3] - 1;
                            if (IveSave[0].list_count == 0)
                                break;
                        }
                        menusetbtanm[8].cur = 9;
                        while (menusetbtanm[8].cur != 0)
                            menu_sDispBattleShop();
                        menuzoidhavepartslist = 0;
                        menusetbtanm[7].cur = 7;
                        menusetbtanm[7].state = 1;
                        menu_sDispBattleShop();
                        shopDispParts(0);
                        shopDispParts(0);
                        menumode = 2;
                        menuZoidBattleShopmenubuttonset();
                        shopDispParts(0);
                        detCustm(-1);
                    }
                    continue;
                } else if (menusetcl[menumode] == 2) {
                    if (menumodeShop == 1) {
                        if (IveSave[0].owned_zoid_count == 0) {
                            SeCancel();
                            continue;
                        }
                        SeRet();
                        SetMenuMsgAdr(0x45, menudispwinstr);
                        menusetbtanm[7].cur = 8;
                        menusetbtanm[7].state = 1;
                        while (menusetbtanm[7].cur != 9)
                            menu_sDispBattleShop();
                        menusetbtanm[5].cur = 3;
                        menusetbtanm[2].cur = 3;
                        menusetcl[3] = 0;
                        menusetsl[3] = 0;
                        menusetst[3] = 0;
                        menusetmh[3] = 4;
                        menusetmn[3] = IveSave[0].owned_zoid_count;
                        if (menusetmn[3] < 4)
                            menusetmh[3] = menusetmn[3];
                        menudispshophavezoidlist = 2;
                        menusetbtanm[8].cur = 1;
                        menu_sDispBattleShop();
                        while (shop_page_active(online, ShopPage::Hangar, zn)) {
                            sPadAll();
                            if (vs3) { sPad2->field_47 = 0; sPad2->field_62 = 0; }
                            menu_sDispBattleShop();
                            menusetcl[3] = (vs3 ? TEA_menufnc0(&menusetsl[3], &menusetst[3], menusetmn[3], menusetmh[3], 1, 1) : TEA_menufnc(&menusetsl[3], &menusetst[3], menusetmn[3], menusetmh[3]));
                            if (sPad1->field_5C)
                                flag_AllHavePartsList++;
                            if (sPad1->field_5E) {
                                SeCancel();
                                break;
                            }
                            detCustm(menusetcl[3]);
                            if (!sPad1->pressed_a)
                                continue;
                            SeRet();
                            dlgzoidno = IveSave[0].owned_zoids[menusetcl[3]];
                            i = menusetsl[3];
                            k = menusetst[3];
                            mn = menusetmn[3];
                            menuPartsShopListZoid(2, IveSave[0].owned_zoids[menusetcl[3]]);
                            menusetbtanm[8].cur = 3;
                            while (menusetbtanm[8].cur != 0)
                                menu_sDispBattleShop();
                            menudispshophavezoidlist = 0;
                            menusetcl[3] = menusetsl[3] = 0;
                            menusetst[3] = 0;
                            menusetmh[3] = 5;
                            menusetmn[3] = IveSave[0].list_count;
                            if (menusetmn[3] < 5)
                                menusetmh[3] = menusetmn[3];
                            menuzoidhavepartslist = 2;
                            menusetbtanm[8].cur = 4;
                            while (menusetbtanm[8].cur != 5)
                                menu_sDispBattleShop();
                            while (shop_page_active(online, ShopPage::BuyParts, zn)) {
                                sPadAll();
                                if (vs3) { sPad2->field_47 = 0; sPad2->field_62 = 0; }
                                menu_sDispBattleShop();
                                menusetcl[3] = (vs3 ? TEA_menufnc0(&menusetsl[3], &menusetst[3], menusetmn[3], menusetmh[3], 1, 1) : TEA_menufnc(&menusetsl[3], &menusetst[3], menusetmn[3], menusetmh[3]));
                                if (sPad1->field_5C)
                                    flag_AllHavePartsList++;
                                if (sPad1->field_5E) {
                                    SeCancel();
                                    break;
                                }
                                detOption(IveSave[0].list_parts[menusetcl[3]]);
                                if (!sPad1->pressed_a)
                                    continue;
                                if (IveSave[0].owned_part_count >= 450) {
                                    SeCancel();
                                    menudispyesnoflag = 1;
                                    menudispyesnopoint = 1;
                                    do {
                                        sPadAll();
                                        if (vs3) { sPad2->field_47 = 0; sPad2->field_62 = 0; }
                                        menudispyesnopoint = menuYesNo(menudispyesnopoint, GetMenuMsgAdr(0x50), "BUY");
                                        menu_sDispBattleShop();
                                    } while (!sPad1->pressed_a);
                                    menudispyesnoflag = 0;
                                    menu_sDispBattleShop();
                                    continue;
                                }
                                dlgpartsno = IveSave[0].list_parts[menusetcl[3]];
                                if (IveSave[0].money >= Tea_partsdat[dlgpartsno].price) {
                                    SeRet();
                                    menudispyesnopoint = 1;
                                    menufncShopyesno(1);
                                    if (menudispyesnopoint == 0)
                                        continue;
                                    if (online) {
                                        if (!shop_trade(ZOIDS_GARAGE_BUY_PART, dlgpartsno)) goto shop_done;
                                        continue;
                                    }
                                    IveSave[0].owned_parts[IveSave[0].owned_part_count] = dlgpartsno;
                                    IveSave[0].owned_part_count++;
                                    IveSave[0].money -= Tea_partsdat[dlgpartsno].price;
                                } else {
                                    MessageBoxBatShopNoBp();
                                }
                            }
                            menusetsl[3] = i;
                            menusetst[3] = k;
                            menusetcl[3] = i + k;
                            shop_resize_list(online ? IveSave[0].owned_zoid_count : mn, 4);
                            menusetbtanm[8].cur = 6;
                            while (menusetbtanm[8].cur != 0)
                                menu_sDispBattleShop();
                            menuzoidhavepartslist = 0;
                            menudispshophavezoidlist = 2;
                            menusetbtanm[8].cur = 1;
                            SetMenuMsgAdr(0x45, menudispwinstr);
                            detCustm(-2);
                        }
                        menusetbtanm[8].cur = 3;
                        while (menusetbtanm[8].cur != 0)
                            menu_sDispBattleShop();
                        menudispshophavezoidlist = 0;
                        menusetbtanm[7].cur = 10;
                        menusetbtanm[7].state = 1;
                        menu_sDispBattleShop();
                        menumode = 2;
                        menuZoidBattleShopmenubuttonset();
                        detCustm(-1);
                    } else if (menumodeShop == 2) {
                        menuPartsHaveListZoid(2, -1);
                        if (IveSave[0].list_count == 0) {
                            MessageBoxBatShopNoParts();
                            continue;
                        }
                        SeRet();
                        menusetbtanm[7].cur = 8;
                        menusetbtanm[7].state = 1;
                        while (menusetbtanm[7].cur != 9)
                            menu_sDispBattleShop();
                        menusetbtanm[6].cur = 3;
                        menusetbtanm[2].cur = 3;
                        menusetcl[3] = menusetsl[3] = 0;
                        menusetst[3] = 0;
                        menusetmh[3] = 5;
                        menusetmn[3] = IveSave[0].list_count;
                        if (menusetmn[3] < 5)
                            menusetmh[3] = menusetmn[3];
                        menuzoidhavepartslist = 2;
                        menusetbtanm[8].cur = 7;
                        while (menusetbtanm[8].cur != 8)
                            menu_sDispBattleShop();
                        while (shop_page_active(online, ShopPage::SellParts, zn)) {
                            s32 count2;
                            s16 slot2;
                            sPadAll();
                            if (vs3) { sPad2->field_47 = 0; sPad2->field_62 = 0; }
                            menu_sDispBattleShop();
                            menusetcl[3] = (vs3 ? TEA_menufnc0(&menusetsl[3], &menusetst[3], menusetmn[3], menusetmh[3], 1, 1) : TEA_menufnc(&menusetsl[3], &menusetst[3], menusetmn[3], menusetmh[3]));
                            if (sPad1->field_5C)
                                flag_AllHavePartsList++;
                            if (sPad1->field_5E) {
                                SeCancel();
                                break;
                            }
                            detOption(IveSave[0].list_parts[menusetcl[3]]);
                            if (!sPad1->pressed_a)
                                continue;
                            if (IveSave[0].list_parts[menusetcl[3]] <= 0 || IveSave[0].list_count <= 0) {
                                SeCancel();
                                continue;
                            }
                            SeRet();
                            menudispyesnopoint = 1;
                            menufncShopyesno(0);
                            if (menudispyesnopoint == 0)
                                continue;
                            count2 = menusetcl[3];
                            sel = menumode;
                            slot2 = IveSave[0].list_flag[menusetcl[3]];
                            dlgpartsno = IveSave[0].list_parts[menusetcl[3]];
                            if (online) {
                                if (!shop_trade(ZOIDS_GARAGE_SELL_PART, dlgpartsno)) goto shop_done;
                                continue;
                            }
                            IveSave[0].money += Tea_partsdat[dlgpartsno].field_54;
                            menuDelPartsHave(dlgpartsno);
                            menuSortPartsHave();
                            menuPartsHaveListZoid(2, -1);
                            menusetmn[3] = IveSave[0].list_count;
                            if (menusetmn[3] < menusetmh[3])
                                menusetmh[3] = menusetmn[3];
                            if (menusetmn[3] - 1 < menusetcl[3])
                                menusetsl[3] = menusetmn[3] - 1;
                            if (menusetmn[3] - 1 < menusetcl[3] && menusetst[3] > 0)
                                menusetst[3]--;
                            if (menusetmh[3] - 1 < menusetsl[3])
                                menusetsl[3] = menusetmh[3] - 1;
                            if (IveSave[0].list_count == 0)
                                break;
                        }
                        menusetbtanm[8].cur = 9;
                        while (menusetbtanm[8].cur != 0)
                            menu_sDispBattleShop();
                        menuzoidhavepartslist = 0;
                        shopDispParts(0);
                        menusetbtanm[7].cur = 10;
                        menusetbtanm[7].state = 1;
                        menu_sDispBattleShop();
                        menumode = 2;
                        menuZoidBattleShopmenubuttonset();
                        detCustm(-1);
                    }
                    continue;
                } else if (menusetcl[menumode] == 3) {
                    if (menumodeShop == 1) {
                        if (IveSave[0].owned_zoid_count == 0) {
                            SeCancel();
                            continue;
                        }
                        SeRet();
                        SetMenuMsgAdr(0x46, menudispwinstr);
                        menusetbtanm[7].cur = 11;
                        menusetbtanm[7].state = 1;
                        while (menusetbtanm[7].cur != 12)
                            menu_sDispBattleShop();
                        menusetbtanm[5].cur = 3;
                        menusetbtanm[3].cur = 3;
                        menusetcl[3] = 0;
                        menusetsl[3] = 0;
                        menusetst[3] = 0;
                        menusetmh[3] = 4;
                        menusetmn[3] = IveSave[0].owned_zoid_count;
                        if (menusetmn[3] < 4)
                            menusetmh[3] = menusetmn[3];
                        menudispshophavezoidlist = 2;
                        menusetbtanm[8].cur = 1;
                        menu_sDispBattleShop();
                        while (shop_page_active(online, ShopPage::Hangar, zn)) {
                            sPadAll();
                            if (vs3) { sPad2->field_47 = 0; sPad2->field_62 = 0; }
                            menu_sDispBattleShop();
                            menusetcl[3] = (vs3 ? TEA_menufnc0(&menusetsl[3], &menusetst[3], menusetmn[3], menusetmh[3], 1, 1) : TEA_menufnc(&menusetsl[3], &menusetst[3], menusetmn[3], menusetmh[3]));
                            if (sPad1->field_5C)
                                flag_AllHavePartsList++;
                            if (sPad1->field_5E) {
                                SeCancel();
                                break;
                            }
                            detCustm(menusetcl[3]);
                            if (!sPad1->pressed_a)
                                continue;
                            SeRet();
                            dlgzoidno = IveSave[0].owned_zoids[menusetcl[3]];
                            i = menusetsl[3];
                            k = menusetst[3];
                            mn = menusetmn[3];
                            menuPartsShopListZoid(3, IveSave[0].owned_zoids[menusetcl[3]]);
                            menusetbtanm[8].cur = 3;
                            while (menusetbtanm[8].cur != 0)
                                menu_sDispBattleShop();
                            menudispshophavezoidlist = 0;
                            menusetcl[3] = menusetsl[3] = 0;
                            menusetst[3] = 0;
                            menusetmh[3] = 5;
                            menusetmn[3] = IveSave[0].list_count;
                            if (menusetmn[3] < 5)
                                menusetmh[3] = menusetmn[3];
                            menuzoidhavepartslist = 3;
                            menusetbtanm[8].cur = 4;
                            while (menusetbtanm[8].cur != 5)
                                menu_sDispBattleShop();
                            while (shop_page_active(online, ShopPage::BuyParts, zn)) {
                                sPadAll();
                                if (vs3) { sPad2->field_47 = 0; sPad2->field_62 = 0; }
                                menu_sDispBattleShop();
                                menusetcl[3] = (vs3 ? TEA_menufnc0(&menusetsl[3], &menusetst[3], menusetmn[3], menusetmh[3], 1, 1) : TEA_menufnc(&menusetsl[3], &menusetst[3], menusetmn[3], menusetmh[3]));
                                if (sPad1->field_5C)
                                    flag_AllHavePartsList++;
                                if (sPad1->field_5E) {
                                    SeCancel();
                                    break;
                                }
                                detSubparts(IveSave[0].list_parts[menusetcl[3]]);
                                if (!sPad1->pressed_a)
                                    continue;
                                if (IveSave[0].owned_part_count >= 450) {
                                    SeCancel();
                                    menudispyesnoflag = 1;
                                    menudispyesnopoint = 1;
                                    do {
                                        sPadAll();
                                        if (vs3) { sPad2->field_47 = 0; sPad2->field_62 = 0; }
                                        menudispyesnopoint = menuYesNo(menudispyesnopoint, GetMenuMsgAdr(0x50), "BUY");
                                        menu_sDispBattleShop();
                                    } while (!sPad1->pressed_a);
                                    menudispyesnoflag = 0;
                                    menu_sDispBattleShop();
                                    continue;
                                }
                                dlgpartsno = IveSave[0].list_parts[menusetcl[3]];
                                if (IveSave[0].money >= Tea_partsdat[dlgpartsno].price) {
                                    SeRet();
                                    menudispyesnopoint = 1;
                                    menufncShopyesno(1);
                                    if (menudispyesnopoint == 0)
                                        continue;
                                    if (online) {
                                        if (!shop_trade(ZOIDS_GARAGE_BUY_PART, dlgpartsno)) goto shop_done;
                                        continue;
                                    }
                                    IveSave[0].owned_parts[IveSave[0].owned_part_count] = dlgpartsno;
                                    IveSave[0].owned_part_count++;
                                    IveSave[0].money -= Tea_partsdat[dlgpartsno].price;
                                } else {
                                    MessageBoxBatShopNoBp();
                                }
                            }
                            menusetsl[3] = i;
                            menusetst[3] = k;
                            menusetcl[3] = i + k;
                            shop_resize_list(online ? IveSave[0].owned_zoid_count : mn, 4);
                            SetMenuMsgAdr(0x46, menudispwinstr);
                            menusetbtanm[8].cur = 6;
                            while (menusetbtanm[8].cur != 0)
                                menu_sDispBattleShop();
                            menuzoidhavepartslist = 0;
                            menudispshophavezoidlist = 2;
                            menusetbtanm[8].cur = 1;
                            SetMenuMsgAdr(0x46, menudispwinstr);
                            detCustm(-2);
                        }
                        menusetbtanm[8].cur = 3;
                        while (menusetbtanm[8].cur != 0)
                            menu_sDispBattleShop();
                        menudispshophavezoidlist = 0;
                        menusetbtanm[7].cur = 10;
                        menusetbtanm[7].state = 1;
                        menu_sDispBattleShop();
                        menumode = 2;
                        menuZoidBattleShopmenubuttonset();
                        detCustm(-1);
                    } else if (menumodeShop == 2) {
                        menuPartsHaveListZoid(3, -1);
                        if (IveSave[0].list_count == 0) {
                            MessageBoxBatShopNoParts();
                            continue;
                        }
                        SeRet();
                        menusetbtanm[7].cur = 11;
                        menusetbtanm[7].state = 1;
                        while (menusetbtanm[7].cur != 12)
                            menu_sDispBattleShop();
                        menusetbtanm[6].cur = 3;
                        menusetbtanm[3].cur = 3;
                        menusetcl[3] = menusetsl[3] = 0;
                        menusetst[3] = 0;
                        menusetmh[3] = 5;
                        menusetmn[3] = IveSave[0].list_count;
                        if (menusetmn[3] < 5)
                            menusetmh[3] = menusetmn[3];
                        menuzoidhavepartslist = 3;
                        menusetbtanm[8].cur = 7;
                        while (menusetbtanm[8].cur != 8)
                            menu_sDispBattleShop();
                        while (shop_page_active(online, ShopPage::SellParts, zn)) {
                            s32 count2;
                            s16 slot2;
                            sPadAll();
                            if (vs3) { sPad2->field_47 = 0; sPad2->field_62 = 0; }
                            menu_sDispBattleShop();
                            menusetcl[3] = (vs3 ? TEA_menufnc0(&menusetsl[3], &menusetst[3], menusetmn[3], menusetmh[3], 1, 1) : TEA_menufnc(&menusetsl[3], &menusetst[3], menusetmn[3], menusetmh[3]));
                            if (sPad1->field_5C)
                                flag_AllHavePartsList++;
                            if (sPad1->field_5E) {
                                SeCancel();
                                break;
                            }
                            detSubparts(IveSave[0].list_parts[menusetcl[3]]);
                            if (!sPad1->pressed_a)
                                continue;
                            if (IveSave[0].list_parts[menusetcl[3]] <= 0 || IveSave[0].list_count <= 0) {
                                SeCancel();
                                continue;
                            }
                            SeRet();
                            menudispyesnopoint = 1;
                            menufncShopyesno(0);
                            if (menudispyesnopoint == 0)
                                continue;
                            count2 = menusetcl[3];
                            sel = menumode;
                            slot2 = IveSave[0].list_flag[menusetcl[3]];

                            dlgpartsno = IveSave[0].list_parts[menusetcl[3]];
                            if (online) {
                                if (!shop_trade(ZOIDS_GARAGE_SELL_PART, dlgpartsno)) goto shop_done;
                                continue;
                            }
                            IveSave[0].money += Tea_partsdat[dlgpartsno].field_54;
                            menuDelPartsHave(dlgpartsno);
                            menuSortPartsHave();
                            menuPartsHaveListZoid(3, -1);
                            menusetmn[3] = IveSave[0].list_count;
                            if (menusetmn[3] < menusetmh[3])
                                menusetmh[3] = menusetmn[3];
                            if (menusetmn[3] - 1 < menusetcl[3])
                                menusetsl[3] = menusetmn[3] - 1;
                            if (menusetmn[3] - 1 < menusetcl[3] && menusetst[3] > 0)
                                menusetst[3]--;
                            if (menusetmh[3] - 1 < menusetsl[3])
                                menusetsl[3] = menusetmh[3] - 1;
                            if (IveSave[0].list_count == 0)
                                break;
                        }
                        menusetbtanm[8].cur = 9;
                        while (menusetbtanm[8].cur != 0)
                            menu_sDispBattleShop();
                        menuzoidhavepartslist = 0;
                        menusetbtanm[7].cur = 10;
                        menusetbtanm[7].state = 1;
                        menu_sDispBattleShop();
                        menumode = 2;
                        menuZoidBattleShopmenubuttonset();
                        detCustm(-1);
                    }
                    continue;
                }
            }
            if (menumode == 3) {
                menusetbtanm[8].cur = 3;
                while (menusetbtanm[8].cur != 0)
                    menu_sDispBattleShop();
                menusetbtanm[8].cur = 0;
                menu_sDispBattleShop();
                menudispshophavezoidlist = 0;
                if (menumodeShop == 1) {
                    dlgzoidno = IveSave[0].zoid_list[menusetcl[3]];
                    if (IveSave[0].money >= Tea_zoiddat[dlgzoidno].field_50) {
                        SeRet();
                        ttl_IveSaveSetZoidDefParts(0, IveSave[0].owned_zoid_count, dlgzoidno);
                        IveSave[0].owned_zoid_count++;
                        change = 1;
                        IveSave[0].money -= Tea_zoiddat[dlgzoidno].field_50;
                        menuanmend = 0;
                        menusetbtanm[7].cur = 4;
                        menusetbtanm[7].state = 1;
                        menu_sDispBattleShop();
                        menumode = 2;
                        SeLiftStart();
                        menu_StageUpDownFlag = 0;
                        menuDetailMode = 0;
                        while (menu_sDispBattleStageDown(1) == 0)
                            menu_sDispBattleShop();
                        SeLiftStop();
                        ttl_WeaponAllUnMount(IveSave[0].field_15F8);
                        ZoidPurge(&Zoid[0]);
                        IveSave[0].zoid_color[IveSave[0].zoid_slot] = 0;
                    } else {
                        MessageBoxBatShopNoBp();
                    }
                }
                if (menumodeShop == 2) {
                    menuanmend = 0;
                    menusetbtanm[7].cur = 4;
                    menusetbtanm[7].state = 1;
                    menu_sDispBattleShop();
                    menumode = 2;
                    if (IveSave[0].owned_zoid_count <= 1) {
                        change = 0;
                        SeCancel();
                    } else {
                        SeRet();
                        i = menusetcl[3];
                        dlgzoidno = IveSave[0].owned_zoids[menusetcl[3]];
                        if (dlgzoidno == IveSave[0].field_15F4)
                            change = 1;
                        else
                            change = 0;
                        IveSave[0].money += *(s32 *)Tea_zoiddat[dlgzoidno].field_54;
                        if (IveSave[0].owned_zoid_count != 0) {
                            if (change == 1) {
                                menuDetailMode = 0;
                                ZoidWeaponPurge(Zoid);
                                ttl_WeaponAllUnMount(menusetcl[3]);
                                ZoidPurge(&Zoid[0]);
                            }
                            IveSave[0].zoid_color[IveSave[0].zoid_slot] = 0;
                            IveSave[0].owned_zoid_count--;
                            IveSave[0].owned_zoids[i] = IveSave[0].owned_zoids[IveSave[0].owned_zoid_count];
                            for (k = 0; k < 28; k++)
                                IveSave[0].zoid_parts[i][k] = IveSave[0].zoid_parts[IveSave[0].owned_zoid_count][k];
                            IveSave[0].owned_zoids[IveSave[0].owned_zoid_count] = -1;
                            for (k = 0; k < 10; k++)
                                IveSave[0].zoid_parts[IveSave[0].owned_zoid_count][k] = -1;
                            IveSave[0].field_15F4 = IveSave[0].owned_zoids[0];
                        } else {
                            IveSave[0].owned_zoid_count = 0;
                            IveSave[0].owned_zoids[0] = -1;
                            IveSave[0].field_15F4 = -1;
                        }
                        IveSave[0].zoid_slot = 0;
                    }
                }
                if (change == 1) {
                    if (IveSave[0].field_15F4 != -1) {
                        ZoidInit(Zoid, IveSave[0].field_15F4);
                        ZoidSetAnim(&Zoid[0], 0x67);
                    }
                    ttl_WeaponAllMount(IveSave[0].zoid_slot);
                    if (menumodeShop == 1) {
                        SeLiftStart();
                        menu_StageUpDownFlag = 0;
                        menuDetailMode = 0;
                        while (menu_sDispBattleStageDown(0) == 0)
                            menu_sDispBattleShop();
                        SeLiftStop();
                    }
                    menuZoidBattleShopmenubuttonset();
                }
            }
            if (menumode == 4) {
                menumode = 2;
                continue;
            }
            if (menumode == 7) {
                menumode = 2;
                continue;
            }
            if (menumode == 6) {
                menumode = 2;
                continue;
            }
            if (menumode == 8) {
                menumode = 2;
                continue;
            }
            if (menumode == 5) {
                menumode = 2;
                continue;
            }
        }
        if (sPad1->field_5E) {
            SeCancel();
#ifdef ZOIDS_PORT64
            if (terminal_home)
                break;
#endif
            if (menumode == 3) {
                menuanmend = 0;
                menusetbtanm[7].cur = 4;
                menusetbtanm[7].state = 1;
                menu_sDispBattleShop();
                menudispshophavezoidlist = 0;
                menumode = 2;
                menusetcl[2] = 0;
                menusetsl[2] = 0;
                menusetst[2] = 0;
                menuZoidBattleShopmenubuttonset();
                menudispshophavezoidlist = 0;
                menuZoidBattleShopmenubuttonset();
            } else if (menumode == 2) {
                menusetbtanm[10].cur = 0;
                menusetbtanm[10].state = 1;
                menu_sDispBattleShop();
                menuanmend = 0;
                menusetbtanm[7].cur = 14;
                menusetbtanm[7].state = 1;
                menu_sDispBattleShop();
                menumode = 10;
                menuZoidBattleShopmenubuttonset();
            } else if (menumode == 10) {
                menusetbtanm[10].cur = 0;
                menusetbtanm[10].state = 1;
                menu_sDispBattleShop();
                menumode = 1;
                menuZoidBattleShopmenubuttonset();
                puts("EXIT MENU1");
            } else {
                printf("MenuMode=%d \n", menumode);
                menumode = 1;
            }
            continue;
        }
        if (sPad1->field_60) {
            (void)(IveSave[0].owned_zoids[menusetcl[menumode]] + 1);
        }
        menu_sDispBattleShop();
    }
shop_done:
    flPictureEpilogue();
    menusetbtanm[4].cur = 4;
    menusetbtanm[4].state = 1;
    menuHiddenTitle();
    menubackcampos[0] = menubackcambak[0];
    for (i = 0; i < 12; i++) {
#ifdef ZOIDS_PORT64
        if (vs3)
            port_shop_reveal_step = PORT_SHOP_REVEAL_STEPS - 1 - i;
#endif
        menubackintpos[0] = -6.0 - (menubackintbak[0] - i * 0.5);
        menu_sDispBattleShop();
    }
#ifdef ZOIDS_PORT64
    port_shop_reveal_step = -1;
#endif
    menumode = 0;
    menu_sDispBattleShop();
    menubackcampos[0] = menubackcambak[0];
    menubackintpos[0] = menubackintbak[0];
    menu_sDispBattleShop();
    if (custom) {
        memcpy(stock.zoid_list,original_list,sizeof original_list);
        memcpy(stock.zoid_got,original_got,sizeof original_got);
        stock.zoid_list_count = original_count;
        stock.field_1A0F = original_total;
    }
    return 205;
}
#undef lit_6735
#define lit_6735 "BUY"
#undef lit_6736
#define lit_6736 "menu set cl =%2d \n"
#undef lit_6737
#define lit_6737 "mine change col=%d \n"
#undef lit_6738
#define lit_6738 "partnar change col=%d \n"
#undef lit_6739
#define lit_6739 "Err 2:etczn=%d cl[3]=%d znum=%d \n"
#undef lit_6740
#define lit_6740 "Err 2:%d\n"
#undef lit_6741
#define lit_6741 "po=%d parts=%d col=%d max=%d \n"
#undef lit_6742
#define lit_6742 "EXIT MENU1"
#undef lit_6743
#define lit_6743 "MenuMode=%d \n"

}
