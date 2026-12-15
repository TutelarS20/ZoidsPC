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
#ifdef ZOIDS_PORT64
#include "../../port/src/net_zoids_campaign.h"
#define IveSave (zoids_campaign_native_records())
#endif

#define lit_3646 " %s"
#define lit_4091 "%s                                                                      "

void menu_sDispBattleShopHaveListDsip(void)
{
    s32 button = 8;
    s32 k = 0x15;
    s32 anim = 0;
    s32 dead = 0;

    if (menusetbtanm[button].cur != menusetbtanm[button].old) {
        menusetbtanm[button].state = 1;
        menusetbtanm[button].old = menusetbtanm[button].cur;
    }
    if (menusetbtanm[button].state == 1) {
        menusetbtanm[button].state = 2;
        SetAnimArc2((MenuArchive *)menu1p, k, menusetbtanm[button].cur);
    }
    if (menusetbtanm[button].state == 2) {
        anim = jobjAnim(((MenuArchive *)menu1p)->joints[k]);
        sMakeMatrix(((MenuArchive *)menu1p)->joints[k]);
        if (anim != 0) {
            menusetbtanm[button].state = 3;
            menuanmend = 1;
            switch (menusetbtanm[button].cur) {
            case 0:
                menusetbtanm[button].cur = 0;
                menusetbtanm[button].state = 2;
                break;
            case 1:
                menusetbtanm[button].cur = 2;
                menusetbtanm[button].state = 2;
                break;
            case 2:
                menusetbtanm[button].cur = 2;
                menusetbtanm[button].state = 2;
                break;
            case 3:
                menusetbtanm[button].cur = 0;
                menusetbtanm[button].state = 2;
                break;
            case 4:
                menusetbtanm[button].cur = 5;
                menusetbtanm[button].state = 2;
                break;
            case 5:
                menusetbtanm[button].cur = 5;
                menusetbtanm[button].state = 2;
                break;
            case 6:
                menusetbtanm[button].cur = 0;
                menusetbtanm[button].state = 2;
                break;
            case 7:
                menusetbtanm[button].cur = 8;
                menusetbtanm[button].state = 2;
                break;
            case 8:
                menusetbtanm[button].cur = 8;
                menusetbtanm[button].state = 2;
                break;
            case 9:
                menusetbtanm[button].cur = 0;
                menusetbtanm[button].state = 2;
                break;
            default:
                menusetbtanm[button].state = 2;
                break;
            }
            SetAnimArc2((MenuArchive *)menu1p, k, menusetbtanm[button].cur);
            jobjAnim(((MenuArchive *)menu1p)->joints[k]);
            sMakeMatrix(((MenuArchive *)menu1p)->joints[k]);
        }
    }
    HSD_JObjDispAll(GetChild(((MenuArchive *)menu1p)->joints[k], 0, -1, -1, -1, -1), 0, 7, 0);
    dead = 0;
}
void menu_sDispBattleShopHavePartsList(void)
{
#ifdef ZOIDS_PORT64
    if (port_shop_publish_parts())
        return;
    int previous_anchor = port_ui_exchange_anchor(0);
#endif
    s32 unused0 = 4;
    s32 unused1 = 1;
    s32 unused2 = 0;
    s32 unused3 = 0;
    s32 dB = 10;
    s32 dA = 7;
    HSD_JObj *src = 0;
    HSD_JObj *dst = 0;
    HSD_JObj *j24 = 0;
    s16 i = 0;
    s16 part = 0;
    s16 have = 0;
    s16 dlg = 0;
    s16 allz = 0;
    char text[0x3C];

    (void)dB;
    (void)dA;

    if (menuzoidhavepartslist != 0) {
        src = GetChild(((MenuArchive *)menu1p)->joints[21], 0, 2, -1, -1, -1);
        dst = GetChild(((MenuArchive *)menu1p)->joints[10], 0, -1, -1, -1, -1);
        jobjCopyPos(src, dst);
        HSD_JObjDispAll(dst, 0, 7, 0);
        if (menumodeShop != 0) {
            src = GetChild(((MenuArchive *)menu1p)->joints[10], 0, 4, -1, -1, -1);
            dst = GetChild(((MenuArchive *)menu1p)->joints[18], 0, 1, -1, -1, -1);
            jobjCopyPos(src, dst);
            HSD_JObjDispAll(dst, 0, 7, 0);
            if ((s32)menumodeShop == 1) {
                dlg = dlgzoidno;
                src = GetChild(((MenuArchive *)menu1p)->joints[21], 0, 1, -1, -1, -1);
                j24 = GetChild(((MenuArchive *)menu_zoidp[dlg])->joints[0], 0, 1, -1, -1, -1);
                jobjCopyPos(src, j24);
                HSD_JObjDispAll(j24, 0, 7, 0);
                sprintf(text, lit_3646, Tea_zoiddat[dlg].name);
                putAscJobj(src, 0, text);
            }
        }
        for (i = 0; i < menusetmh[3]; i++) {
            src = GetChild(((MenuArchive *)menu1p)->joints[10], 0, 3, i, -1, -1);
            part = IveSave[0].list_parts[menusetst[3] + i];
            if ((s32)menumodeShop == 1) {
                part = IveSave[0].list_parts[menusetst[3] + i];
            }
            if ((s32)menumodeShop == 2) {
                part = IveSave[0].list_parts[menusetst[3] + i];
            }
            PutParts(0, part, src);
            if ((s32)menumodeShop == 1) {
                dst = GetChild(((MenuArchive *)menu1p)->joints[11], 0, 2, 0, -1, -1);
                have = menuSeartchPartsHave(part);
                allz = menuSeartchPartsAllZoid(part);
                sprintf(text, "F%03d/E%02d", have, allz);
                putAscJobj(dst, 2, text);
            }
            if (i == menusetsl[3]) {
                if (menumodeShop != 0) {
                    dst = GetChild(((MenuArchive *)menu1p)->joints[18], 0, 1, 1, -1, -1);
                    if ((s32)menumodeShop == 1) {
                        sprintf(text, "%7d", Tea_partsdat[part].price);
                    }
                    if ((s32)menumodeShop == 2) {
                        sprintf(text, "%7d", Tea_partsdat[part].field_54);
                    }
                    putAscJobjLR(dst, 4, text, 1);
                }
                if ((s32)menucuranm[0] == 1) {
                    SetAnimArc2((MenuArchive *)menu1p, 7, 0);
                    menucuranm[0] = 2;
                }
                if ((s32)menucuranm[0] == 2) {
                    if (jobjAnim(((MenuArchive *)menu1p)->joints[7]) != 0) {
                        menucuranm[0] = 3;
                    }
                } else if ((s32)menucuranm[0] == 3) {
                    SetAnimArc2((MenuArchive *)menu1p, 7, 0);
                    jobjAnim(((MenuArchive *)menu1p)->joints[7]);
                    menucuranm[0] = 2;
                }
                dst = GetChild(((MenuArchive *)menu1p)->joints[7], 0, 2, -1, -1, -1);
                jobjCopyPos(src, dst);
                HSD_JObjDispAll(dst, 0, 7, 0);
                sprintf(menudispwinstr, lit_4091, Tea_partsdat[part].name, GetMenuMsgAdr(0x25));
                menudispwinstr[36] = 0;
            }
        }
    }
#ifdef ZOIDS_PORT64
    port_ui_exchange_anchor(previous_anchor);
#endif
}
#undef lit_5755
#define lit_5755 "F%03d/E%02d"
#undef lit_5756
#define lit_5756 "%7d"

void menu_sDispBattleMsgArea(void)
{
    s32 x = 0;
    s16 y = 0;
    s16 z = 18;
    register s32 dead = 0;
    s8 country = 0;

    if (jobjAnim(((MenuArchive *)menu1p)->joints[4]) != 0) {
        SetAnimArc2((MenuArchive *)menu1p, 4, 1);
        jobjAnim(((MenuArchive *)menu1p)->joints[4]);
    }
    country = IveSave[0].country;
    HSD_JObjDispAll(GetChild(((MenuArchive *)menu1p)->joints[4], 0, country, -1, -1, -1), 0, 7, 0);
    dead = 1;
}

void menu_sDispBattleShopHaveBp(void)
{
    char text[8];
    s16 unused = 0;
    register s32 dead1 = 0;
    register s32 dead2 = 0;
    s16 kind = 18;

    HSD_JObj *balance = GetChild(((MenuArchive *)menu1p)->joints[kind], 0, 0, -1, -1, -1);
    if (PORT_IS_VS3 && port_title_ui && port_text_collecting() && port_text_enabled())
        port_ui_publish_subtree(balance, "shop.balance", 0, PIC_OVERLAY);
    else
        HSD_JObjDispAll(balance, 0, 7, 0);
    if (IveSave[0].money > 9999999) {
        sprintf(text, "9999999");
    } else {
        sprintf(text, lit_5756, IveSave[0].money);
    }
#ifdef ZOIDS_PORT64
    {
        int previous_anchor = port_ui_exchange_anchor(0);
        putAscJobjLR(GetChild(((MenuArchive *)menu1p)->joints[kind], 0, 0, 1, -1, -1), 4, text, 1);
        port_ui_exchange_anchor(previous_anchor);
    }
#else
    putAscJobjLR(GetChild(((MenuArchive *)menu1p)->joints[kind], 0, 0, 1, -1, -1), 4, text, 1);
#endif
}
#undef lit_5764
#define lit_5764 "9999999"

void menu_sDispBattleShopZoidHaveZoidList(void)
{
#ifdef ZOIDS_PORT64
    int previous_anchor = port_ui_exchange_anchor(0);
    const bool show_terminal = port_shop_terminal_active() && menuzoidhavepartslist == 0 &&
        (menudispshophavezoidlist != 0 || menumode == 3);
    if (show_terminal && menumode != 0) {
        const bool owned_list = menudispshophavezoidlist == 2 || menumodeShop == 2;
        const bool choose_zoid = owned_list && menumodeShop == 1;
        const int category = choose_zoid && menusetcl[2] >= 1 && menusetcl[2] <= 3
            ? menusetcl[2] : PORT_SHOP_ZOIDS;
        PortShopBuy shop = port_shop_terminal_page(
            owned_list ? IveSave[0].owned_zoid_count : (u8)IveSave[0].zoid_list_count,
            category);
        shop.choose_zoid = choose_zoid;
        if (shop.count <= 0) {
            port_ui_exchange_anchor(previous_anchor);
            return;
        }
        for (int row = 0; row < shop.count; ++row) {
            const int index = shop.start + row;
            if (index < 0 || index >= shop.total)
                continue;
            const int type = owned_list ? IveSave[0].owned_zoids[index] : IveSave[0].zoid_list[index];
            if (type < 0 || type >= 300)
                continue;
            port_zoid_name(shop.rows[row].name, sizeof shop.rows[row].name, type);
            shop.rows[row].portrait_hash = owned_list ? port_owned_portrait(&IveSave[0], index, nullptr)
                                                      : port_catalog_portrait_hash(type);
            if (!owned_list && row == shop.selected)
                shop.owned = zoids_campaign_owned(type);
            if (row == shop.selected)
                shop.price = shop.selling ? *(s32 *)Tea_zoiddat[type].field_54
                                          : Tea_zoiddat[type].field_50;
        }
        port_shop_buy_publish(&shop);
        port_ui_exchange_anchor(previous_anchor);
        return;
    }
#endif
    HSD_JObj *a = 0;
    HSD_JObj *b = 0;
    HSD_JObj *c = 0;
    s16 i = 0;
    s16 zi = 0;
    char text[0x38];

    if (menumode != 0 && menudispshophavezoidlist != 0) {
        a = GetChild(((MenuArchive *)menu1p)->joints[21], 0, 0, -1, -1, -1);
        b = GetChild(((MenuArchive *)menu1p)->joints[12], 0, -1, -1, -1, -1);
        jobjCopyPos(a, b);
        HSD_JObjDispAll(b, 0, 7, 0);
        for (i = 0; i < menusetmh[3]; i++) {
            a = GetChild(((MenuArchive *)menu1p)->joints[12], 0, 3, i, -1, -1);
            if (menudispshophavezoidlist == 1)
                zi = IveSave[0].zoid_list[menusetst[3] + i];
            if (menudispshophavezoidlist == 2)
                zi = IveSave[0].owned_zoids[menusetst[3] + i];
            if (zi == -1 || menu_zoidp[zi] == NULL || ((MenuArchive *)menu_zoidp[zi])->joints[0] == NULL) {
                OSReport("who=err\n", menusetst[3] + i);
            } else {
                c = GetChild(((MenuArchive *)menu_zoidp[zi])->joints[0], 0, 1, -1, -1, -1);
                jobjCopyPos(a, c);
#ifdef ZOIDS_PORT64
                unsigned long long portrait_hash = port_catalog_portrait_hash(zi);
                int cached_portrait = PORT_IS_VS3 && portrait_hash &&
                    port_ui_game_ready() &&
                    !port_ui_bm_off() && port_shop_portrait_exists(portrait_hash);
                if (cached_portrait) {
                    char owner[64];
                    sprintf(owner, "shop.zoid_icon/%d", i);
                    port_picture_parent(PIC_SUBTREE, i);
                    port_picture_portrait_hash(portrait_hash);
                    port_ui_publish_subtree(c, owner, 0, PIC_UNDERLAY);
                    port_picture_portrait_hash(0);
                    port_picture_parent(PIC_SUBTREE, 0);
                } else
#endif
                HSD_JObjDispAll(c, 0, 7, 0);
                sprintf(text, " %s", Tea_zoiddat[zi].name);
                putAscJobj(a, 0, text);
                if (i == menusetsl[3]) {
                    if ((s32)menumodeShop == 1 && menudispshophavezoidlist == 1) {
                        a = GetChild(((MenuArchive *)menu1p)->joints[12], 0, 4, -1, -1, -1);
                        c = GetChild(((MenuArchive *)menu1p)->joints[18], 0, 1, -1, -1, -1);
                        jobjCopyPos(a, c);
                        HSD_JObjDispAll(c, 0, 7, 0);
                        a = GetChild(((MenuArchive *)menu1p)->joints[18], 0, 1, 1, -1, -1);
                        sprintf(text, "%7d", Tea_zoiddat[IveSave[0].zoid_list[menusetst[3] + i]].field_50);
                        putAscJobjLR(a, 4, text, 1);
                    }
                    if ((s32)menumodeShop == 2 && menudispshophavezoidlist == 2) {
                        a = GetChild(((MenuArchive *)menu1p)->joints[12], 0, 4, -1, -1, -1);
                        c = GetChild(((MenuArchive *)menu1p)->joints[18], 0, 1, -1, -1, -1);
                        jobjCopyPos(a, c);
                        HSD_JObjDispAll(c, 0, 7, 0);
                        a = GetChild(((MenuArchive *)menu1p)->joints[18], 0, 1, 1, -1, -1);
                        sprintf(text, "%7d", *(s32 *)Tea_zoiddat[IveSave[0].owned_zoids[menusetst[3] + i]].field_54);
                        putAscJobjLR(a, 4, text, 1);
                    }
                    menuyesnoshopmsg[32] = 0;
                    if ((s32)menucuranm[0] == 1) {
                        SetAnimArc2((MenuArchive *)menu1p, 7, 0);
                        menucuranm[0] = 2;
                    }
                    if ((s32)menucuranm[0] == 2) {
                        if (jobjAnim(((MenuArchive *)menu1p)->joints[7]) != 0)
                            menucuranm[0] = 3;
                    } else if ((s32)menucuranm[0] == 3) {
                        SetAnimArc2((MenuArchive *)menu1p, 7, 0);
                        jobjAnim(((MenuArchive *)menu1p)->joints[7]);
                        menucuranm[0] = 2;
                    }
                    a = GetChild(((MenuArchive *)menu1p)->joints[12], 0, 3, i, -1, -1);
                    b = GetChild(((MenuArchive *)menu1p)->joints[7], 0, 1, -1, -1, -1);
                    jobjCopyPos(a, b);
                    HSD_JObjDispAll(b, 0, 7, 0);
                }
            }
        }
    }
#ifdef ZOIDS_PORT64
    port_ui_exchange_anchor(previous_anchor);
#endif
}
#undef lit_5800
#define lit_5800 "who=err\n"

void menu_sDispBattleShopLButtonAnimZoidWepOptSub(void)
{
    s32 idx = 7;
    s32 anim;
    s32 done;
    s32 dead;

    anim = 17;
    done = 0;
    dead = 0;
    (void)dead;
    if (menusetbtanm[idx].cur != menusetbtanm[idx].old) {
        menusetbtanm[idx].state = 1;
        menusetbtanm[idx].old = menusetbtanm[idx].cur;
    }
    if (menusetbtanm[idx].state == 1) {
        menusetbtanm[idx].state = 2;
        SetAnimArc2((MenuArchive *)menu1p, anim, menusetbtanm[idx].cur);
    }
    if (menusetbtanm[idx].state == 2) {
        done = jobjAnim(((MenuArchive *)menu1p)->joints[anim]);
        sMakeMatrix(((MenuArchive *)menu1p)->joints[anim]);
        if (done != 0) {
            menusetbtanm[idx].state = 3;
            menuanmend = 1;
            switch (menusetbtanm[idx].cur) {
            case 0:
                menusetbtanm[idx].cur = 1;
                menusetbtanm[idx].state = 2;
                break;
            case 1:
                menusetbtanm[idx].cur = 1;
                menusetbtanm[idx].old = 2;
                break;
            case 2:
                menusetbtanm[idx].cur = 3;
                menusetbtanm[idx].old = 2;
                break;
            case 3:
                menusetbtanm[idx].cur = 3;
                menusetbtanm[idx].old = 2;
                break;
            case 4:
                menusetbtanm[idx].cur = 1;
                menusetbtanm[idx].old = 2;
                break;
            case 5:
                menusetbtanm[idx].cur = 6;
                menusetbtanm[idx].old = 2;
                break;
            case 6:
                menusetbtanm[idx].cur = 6;
                menusetbtanm[idx].old = 2;
                break;
            case 7:
                menusetbtanm[idx].cur = 1;
                menusetbtanm[idx].old = 2;
                break;
            case 8:
                menusetbtanm[idx].cur = 9;
                menusetbtanm[idx].old = 2;
                break;
            case 9:
                menusetbtanm[idx].cur = 9;
                menusetbtanm[idx].old = 2;
                break;
            case 10:
                menusetbtanm[idx].cur = 1;
                menusetbtanm[idx].old = 2;
                break;
            case 11:
                menusetbtanm[idx].cur = 12;
                menusetbtanm[idx].old = 2;
                break;
            case 12:
                menusetbtanm[idx].cur = 12;
                menusetbtanm[idx].old = 2;
                break;
            case 13:
                menusetbtanm[idx].cur = 1;
                menusetbtanm[idx].old = 2;
                break;
            case 14:
                menusetbtanm[idx].cur = 14;
                menusetbtanm[idx].old = 14;
                menusetbtanm[idx].state = 3;
                return;
            default:
                menusetbtanm[idx].state = 2;
                break;
            }
            SetAnimArc2((MenuArchive *)menu1p, anim, menusetbtanm[idx].cur);
            jobjAnim(((MenuArchive *)menu1p)->joints[anim]);
            sMakeMatrix(((MenuArchive *)menu1p)->joints[anim]);
        }
    }
    HSD_JObjDispAll(GetChild(((MenuArchive *)menu1p)->joints[anim], 0, -1, -1, -1, -1), 0, 7, 0);
}

void menu_sDispBattleShopLButtonZoid(void)
{
    s32 k = 9;
    HSD_JObj *child = 0;
    HSD_JObj *joint = 0;

    joint = GetChild(((MenuArchive *)menu1p)->joints[17], 0, 0, -1, -1, -1);
    child = GetChild(((MenuArchive *)menu1p)->joints[k], 0, 0, -1, -1, -1);
    jobjCopyPos(joint, child);
    if ((u8)menusetbtanm[0].cur != menusetbtanm[0].old) {
        menusetbtanm[0].state = 1;
        menusetbtanm[0].old = menusetbtanm[0].cur;
    }
    if (menusetbtanm[0].state == 1) {
        menusetbtanm[0].state = 2;
        sSetAnim1(menu1p, k, GetChild(((MenuArchive *)menu1p)->joints[k], 0, 0, -1, -1, -1), menusetbtanm[0].cur);
    }
    if (menusetbtanm[0].state == 2) {
        if (jobjAnim1(GetChild(((MenuArchive *)menu1p)->joints[k], 0, 0, -1, -1, -1)) != 0) {
            menusetbtanm[0].state = 3;
            menuanmend = 1;
            if (menusetbtanm[0].cur == 5)
                return;
            if (menusetbtanm[0].cur == 0) {
                if (menusetbtanm[0].cur == 0)
                    menusetbtanm[0].cur = 1;
                sSetAnim1(menu1p, k, GetChild(((MenuArchive *)menu1p)->joints[k], 0, 0, -1, -1, -1), menusetbtanm[0].cur);
                jobjAnim1(GetChild(((MenuArchive *)menu1p)->joints[k], 0, 0, -1, -1, -1));
            } else {
                menusetbtanm[0].state = 1;
            }
        }
    }
    HSD_JObjDispAll(child, 0, 7, 0);
}

void menu_sDispBattleShopunfold(void)
{
    s32 k = 10;
    s32 b = 16;
    HSD_JObj *j = 0;
    s32 dead = 0;

    if (menusetbtanm[k].cur != menusetbtanm[k].old) {
        menusetbtanm[k].state = 1;
        menusetbtanm[k].old = menusetbtanm[k].cur;
    }
    if (menusetbtanm[k].state == 1) {
        menusetbtanm[k].state = 2;
        SetAnimArc2((MenuArchive *)menu1p, b, menusetbtanm[k].cur);
    }
    if (menusetbtanm[k].state == 2) {
        j = (HSD_JObj *)(sptr)jobjAnim(((MenuArchive *)menu1p)->joints[b]);
        if (j != 0) {
            sMakeMatrix(((MenuArchive *)menu1p)->joints[b]);
            menusetbtanm[k].state = 3;
            menuanmend = 1;
            switch (menusetbtanm[k].cur) {
            case 1:
                menusetbtanm[k].cur = 2;
                menusetbtanm[k].state = 2;
                break;
            case 3:
                menusetbtanm[k].cur = 0;
                menusetbtanm[k].state = 2;
                break;
            case 4:
                menusetbtanm[k].cur = 5;
                menusetbtanm[k].state = 2;
                break;
            case 6:
                menusetbtanm[k].cur = 0;
                menusetbtanm[k].state = 2;
                break;
            default:
                menusetbtanm[k].state = 2;
                break;
            }
            SetAnimArc2((MenuArchive *)menu1p, b, menusetbtanm[k].cur);
            jobjAnim(((MenuArchive *)menu1p)->joints[b]);
        }
    }
    HSD_JObjDispAll(GetChild(((MenuArchive *)menu1p)->joints[b], 0, -1, -1, -1, -1), 0, 7, 0);
    dead = 0;
}

void menuZoidBattleShopmenubuttonset(void)
{
    s32 dead = 0;
    s32 i = 0;

    for (i = 0; i < 7; i++)
        menusetbtanm[i].cur = 1;
    if (menumode == 1)
        menusetbtanm[menusetcl[menumode] + 4].cur = 2;
    else if (menumode == 10)
        menusetbtanm[menusetcl[menumode] + 5].cur = 2;
    else if (menumode == 2) {
        if (menumodeShop == 1) {
            menusetbtanm[5].cur = 3;
            menusetbtanm[5].state = 1;
        }
        if (menumodeShop == 2) {
            menusetbtanm[6].cur = 3;
            menusetbtanm[6].state = 1;
        }
        menusetbtanm[menusetcl[menumode]].cur = 2;
    } else if (menumode == 3) {
        if (menumodeShop == 1) {
            menusetbtanm[5].cur = 3;
            menusetbtanm[5].state = 1;
        }
        if (menumodeShop == 2) {
            menusetbtanm[6].cur = 3;
            menusetbtanm[6].state = 1;
        }
        menusetbtanm[0].cur = 3;
        menusetbtanm[0].state = 1;
    } else if (menumode == 4) {
        return;
    }
}

void menu_sDispBattleShopLButton(void)
{
    if (menumode != 0) {
        menu_sDispBattleShopLButtonAnm(0);
        menu_sDispBattleShopLButtonAnm(1);
        menu_sDispBattleShopLButtonAnm(2);
    }
}

void menu_sDispBattleShopLButtonZoidWepOptSub(void)
{
    if (menumode != 0 && (menumode == 2 || menumode == 3)) {
        menu_sDispBattleShopLButtonZoid();
        menu_sDispBattleShopLButtonWeapon();
        menu_sDispBattleShopLButtonOption();
        menu_sDispBattleShopLButtonSubParts();
    }
}

void menu_sDispBattleShopLButtonWeapon(void)
{
    menu_sDispBattleShopLButtonMainAnm(1);
}

void menu_sDispBattleShopLButtonOption(void)
{
    menu_sDispBattleShopLButtonMainAnm(2);
}

void menu_sDispBattleShopLButtonSubParts(void)
{
    menu_sDispBattleShopLButtonMainAnm(3);
}

void menu_sDispBattleShopLButtonAnm(s32 k)
{
    s32 b = 15;
    s32 m = 0;
    HSD_JObj *a = 0;
    HSD_JObj *j = 0;

    a = GetChild(((MenuArchive *)menu1p)->joints[16], 0, k, -1, -1, -1);
    j = GetChild(((MenuArchive *)menu1p)->joints[b], 0, k, -1, -1, -1);
    m = k + 5;
    if (m == 7) {
        m = 4;
    }
    if (menusetbtanm[m].cur != menusetbtanm[m].old) {
        menusetbtanm[m].state = 1;
        menusetbtanm[m].old = menusetbtanm[m].cur;
    }
    if (menusetbtanm[m].state == 1) {
        menusetbtanm[m].state = 2;
        sSetAnim1((MenuArchive *)menu1p, b, GetChild(((MenuArchive *)menu1p)->joints[b], 0, k, -1, -1, -1), menusetbtanm[m].cur);
    }
    if (menusetbtanm[m].state == 2) {
        if (jobjAnim1(GetChild(((MenuArchive *)menu1p)->joints[b], 0, k, -1, -1, -1)) != 0) {
            menusetbtanm[m].state = 3;
            menuanmend = 1;
            if (menusetbtanm[m].cur == 5) {
                return;
            }
            if (menusetbtanm[m].cur == 0) {
                if (menusetbtanm[m].cur == 0) {
                    menusetbtanm[m].cur = 1;
                }
                sSetAnim1((MenuArchive *)menu1p, b, GetChild(((MenuArchive *)menu1p)->joints[b], 0, k, -1, -1, -1), menusetbtanm[m].cur);
                jobjAnim1(GetChild(((MenuArchive *)menu1p)->joints[b], 0, k, -1, -1, -1));
            } else {
                menusetbtanm[m].state = 1;
            }
        }
    }
    jobjCopyPos(a, j);
    HSD_JObjDispAll(j, 0, 7, 0);
}

void menu_sDispBattleShopLButtonMainAnm(s32 button)
{
    s32 b = 9;
    HSD_JObj *a = 0;
    HSD_JObj *j = 0;

    a = GetChild(((MenuArchive *)menu1p)->joints[17], 0, button, -1, -1, -1);
    j = GetChild(((MenuArchive *)menu1p)->joints[b], 0, button, -1, -1, -1);
    if (menusetbtanm[button].cur != menusetbtanm[button].old) {
        menusetbtanm[button].state = 1;
        menusetbtanm[button].old = menusetbtanm[button].cur;
    }
    if (menusetbtanm[button].state == 1) {
        menusetbtanm[button].state = 2;
        sSetAnim1((MenuArchive *)menu1p, b, GetChild(((MenuArchive *)menu1p)->joints[b], 0, button, -1, -1, -1), menusetbtanm[button].cur);
    }
    if (menusetbtanm[button].state == 2) {
        if (jobjAnim1(GetChild(((MenuArchive *)menu1p)->joints[b], 0, button, -1, -1, -1)) != 0) {
            menusetbtanm[button].state = 3;
            menuanmend = 1;
            menuanmend = 1;
            switch (menusetbtanm[button].cur) {
            case 0:
                menusetbtanm[button].cur = 1;
                menusetbtanm[button].state = 2;
                break;
            case 1:
                menusetbtanm[button].cur = 1;
                menusetbtanm[button].state = 2;
                break;
            case 2:
                menusetbtanm[button].cur = 2;
                menusetbtanm[button].state = 2;
                break;
            case 3:
                menusetbtanm[button].cur = 3;
                menusetbtanm[button].state = 2;
                break;
            case 4:
                menusetbtanm[button].cur = 4;
                menusetbtanm[button].state = 2;
                break;
            case 5:
                menusetbtanm[button].state = 0;
                return;
            default:
                menusetbtanm[button].state = 1;
                break;
            }
            sSetAnim1((MenuArchive *)menu1p, b, GetChild(((MenuArchive *)menu1p)->joints[b], 0, button, -1, -1, -1), menusetbtanm[button].cur);
            jobjAnim1(GetChild(((MenuArchive *)menu1p)->joints[b], 0, button, -1, -1, -1));
        }
    }
    jobjCopyPos(a, j);
    HSD_JObjDispAll(j, 0, 7, 0);
}

void menufncShopyesno(s32 buy)
{
#ifdef ZOIDS_PORT64
    menufncShopyesno_vs3(buy); return;
#endif
    char text[204];

    menudispyesnoflag = 1;
    do {
        sPadAll();
        if (buy != 0)
            sprintf(text, "%s\n%s", menuyesnoshopmsg, GetMenuMsgAdr(0x4B));
        else
            sprintf(text, "%s\n%s", menuyesnoshopmsg, GetMenuMsgAdr(0x4C));
        menudispyesnopoint = menuYesNo(menudispyesnopoint, text, "");
        menu_sDispBattleShop();
    } while (sPad1->pressed_a == 0);
    SeRet();
    menudispyesnoflag = 0;
}
#undef lit_5940
#define lit_5940 "%s\n%s"

void shopDispParts(s32 slot)
{
    GameSaveRecord *save = &IveSave[slot];
    s32 i;
    s32 count;

    OSReport("parts --- ");
    for (i = 0; i < 450; i++) {
        if ((count = save->owned_parts[i]) > 0) {
            if (i == save->owned_part_count)
                OSReport(" : ");
            OSReport("%3d ", save->owned_parts[i]);
        }
    }
    OSReport(" --- \n");
}
#undef lit_5973
#define lit_5973 "parts --- "
#undef lit_5974
#define lit_5974 " : "
#undef lit_5975
#define lit_5975 "%3d "
#undef lit_5976
#define lit_5976 " --- \n"

void MessageBoxBatShopNoParts(void)
{
    MessageBoxBatShop(GetMenuMsgAdr(0x68));
}

void MessageBoxBatShopNoBp(void)
{
    MessageBoxBatShop(GetMenuMsgAdr(0x67));
}

void MessageBoxBatShop(char *msg)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { MessageBoxBatShop_vs3(msg); return; }
#endif
    MessageBox(msg);
    SeConfirm();
    do {
        sPadAll();
        menu_sDispBattleShop();
    } while (sPad1->pressed_a == 0 && sPad1->field_5E == 0);
    SeOn(0x6F);
    menudispyesnoflag = 0;
}

void ttl_batshop_detailsetparam(void)
{
    if (menumode == 1)
        detCustm(IveSave[0].zoid_slot);
    if (menumode == 2)
        detCustm(IveSave[0].zoid_slot);
    if (menumode == 10)
        detCustm(IveSave[0].zoid_slot);
}

}
