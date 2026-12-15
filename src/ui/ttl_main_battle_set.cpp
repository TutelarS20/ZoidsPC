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
#include "../../port/game/ttl_main_paint_workshop_internal.h"
#define IveSave (zoids_campaign_native_records())
#endif

#define ZF(z, T, off) (*(T *)((u8 *)(z) + (off)))
#ifdef ZOIDS_PORT64
#define SET_TREE(j,g,i,a) port_setting_draw(j,g,i,a,true)
#endif
#ifdef ZOIDS_PORT64
#define SET_FACE(j,g,i,a) port_setting_draw(j,g,i,a,false)
#endif
#ifdef ZOIDS_PORT64
#define SET_ROW(j,g,i) (port_setting ? port_setting_draw(j,g,i,-1,false) : port_picture_frame(j))
#endif
#ifdef ZOIDS_PORT64
#define PICTURE_DRAW(j,name,group,row) port_picture_draw(j,name,group,row)
#endif
#ifndef ZOIDS_PORT64
#define SET_TREE(j,g,i,a) jobjDispAll(j)
#endif
#ifndef ZOIDS_PORT64
#define SET_FACE(j,g,i,a) HSD_JObjDisp(j,0,7,0)
#endif
#ifndef ZOIDS_PORT64
#define SET_ROW(j,g,i) HSD_JObjDisp(j,0,7,0)
#endif
#ifndef ZOIDS_PORT64
#define PICTURE_DRAW(j,name,group,row) jobjDispAll(j)
#endif
#define lit_2268 "NONE"
#define lit_3586 "%04d"
#define lit_3646 " %s"

void selectcursolanm(s16 model)
{
    if ((s32)menucuranm[0] == 1) {
        SetAnimArc2((MenuArchive *)menu1p, model, 0);
        menucuranm[0] = 2;
    }
    if ((s32)menucuranm[0] == 2) {
        if (jobjAnim(((MenuArchive *)menu1p)->joints[model]) != 0)
            menucuranm[0] = 3;
    } else if ((s32)menucuranm[0] == 3) {
        SetAnimArc2((MenuArchive *)menu1p, model, 0);
        jobjAnim(((MenuArchive *)menu1p)->joints[model]);
        menucuranm[0] = 2;
    }
}

void menu_sDispBattleSetHavePartsList(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { menu_sDispBattleSetHavePartsList_vs3(); return; }
#endif
    s32 u0 = 7;
    s32 u1 = 0;
    s32 idx = 10;
    s32 u2 = 0;
    s32 dead = 0;
    s32 frame = 1;
    s32 flag = 0;
    HSD_JObj *src = 0;
    HSD_JObj *dst = 0;
    s16 i = 0;
    s16 part = 0;
    register s16 sprite = 0;

    (void)dst;
    (void)dst;
    (void)dst;
    (void)dst;
    (void)dst;
    (void)dst;
    (void)dst;
    (void)dst;
    (void)dst;
    (void)dst;
    (void)sprite;
    (void)sprite;
    (void)sprite;
    (void)sprite;
    (void)sprite;
    (void)sprite;
    (void)sprite;
    (void)sprite;
    (void)sprite;
    (void)sprite;
    (void)sprite;
    (void)sprite;
    (void)sprite;
    (void)sprite;
    (void)sprite;
    (void)sprite;
    (void)sprite;
    (void)sprite;
    (void)sprite;
    (void)sprite;
    (void)sprite;
    (void)sprite;
    (void)sprite;
    (void)sprite;
    (void)sprite;
    (void)sprite;
    (void)sprite;
    (void)sprite;
    (void)sprite;
    (void)sprite;
    (void)frame;
    (void)frame;
    (void)frame;
    (void)frame;
    (void)frame;
    (void)frame;
    (void)frame;
    (void)frame;
    (void)frame;
    (void)frame;
    (void)frame;
    (void)frame;
    (void)frame;
    (void)frame;
    (void)frame;
    if (menumode == 7) {
        flag = 1;
        frame = 1;
    }
    if (menumode == 5) {
        flag = 1;
        frame = 3;
    }
    if (menumode == 8) {
        flag = 1;
        frame = 4;
    }
    if (flag != 0 && menuzoidhavepartslist != 0) {
        if (menumode == 5)
            src = GetChild(((MenuArchive *)menu1p)->joints[14], 0, 8, -1, -1, -1);
        if (menumode == 7)
            src = GetChild(((MenuArchive *)menu1p)->joints[14], 0, 8, -1, -1, -1);
        if (menumode == 8)
            src = GetChild(((MenuArchive *)menu1p)->joints[14], 0, 8, -1, -1, -1);
        dst = GetChild(((MenuArchive *)menu1p)->joints[idx], 0, -1, -1, -1, -1);
        jobjCopyPos(src, dst);
        SET_TREE(dst,"inventory_panel",0,-1);
        idx = 11;
        dead = 1;
        for (i = 0; i < menusetmh[menumode]; i++) {
            src = GetChild(((MenuArchive *)menu1p)->joints[10], 0, 3, i, -1, -1);
            dst = GetChild(((MenuArchive *)menu1p)->joints[idx], 0, -1, -1, -1, -1);
            jobjCopyPos(src, dst);
            SET_ROW(dst,"inventory_row",i);
            if (1) {
                part = IveSave[0].list_parts[i + menusetst[menumode]];
                if (part <= 0) {
                    if (menumode == 7) { (void)0; }
                    if (menumode == 4) { (void)0; }
                    if (menumode == 8) { (void)0; }
                    sprite = 16;
                    frame = 1;
                    part = -1;
                } else {
                    if (Tea_partsdat[part].category == 1)
                        frame = 1;
                    if (Tea_partsdat[part].category == 2)
                        frame = 3;
                    if (Tea_partsdat[part].category == 3)
                        frame = 4;
                    sprite = Tea_partsdat[part].rank;
                    if (frame == 1 && sprite > 16)
                        sprite = 16;
                    if (frame == 3 && sprite > 4)
                        sprite = 4;
                    if (frame == 4 && sprite > 8)
                        sprite = 8;
                }
                PICTURE_DRAW(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, frame, sprite, -1, -1), "inventory", PIC_INVENTORY, i);
                dst = GetChild(((MenuArchive *)menu1p)->joints[idx], 0, 2, -1, -1, -1);
                if (part == -1)
                    putAscJobj(dst, 2, lit_2268);
                else
                    putAscJobj(dst, 2, Tea_partsdat[part].short_name);
                if (i == menusetsl[menumode]) {
                    dst = GetChild(((MenuArchive *)menu1p)->joints[7], 0, 2, -1, -1, -1);
                    jobjCopyPos(src, dst);
                    SET_TREE(dst,"inventory_highlight",i,-1);
                    sprintf(menudispwinstr, "%s                                                                      ", Tea_partsdat[part].name);
                    menudispwinstr[56] = 0;
                }
            }
        }
    }
}
#undef lit_4091
#define lit_4091 "%s                                                                      "

void menu_sDispBattleSetequipPartsList(void)
{
    s16 u = 0;
    s32 idx = 14;
    s32 btn = 8;
    s32 kind = 0;
    s32 anim = 0;
    s32 flag = 0;
    HSD_JObj *jobj = 0;
    HSD_JObj *j2 = 0;

    if (menumode == 5)
        flag = 1;
    if (menumode == 4)
        flag = 1;
    if (menumode == 7)
        flag = 1;
    if (menumode == 6)
        flag = 1;
    if (menumode == 8)
        flag = 1;
    if (flag != 0 && menuzoidequippartslist != 0) {
        if (menumode < 7)
            kind = menumode;
        else
            kind = menumode - 3;
        if (menumode == 8)
            kind = 6;
        jobj = GetChild(((MenuArchive *)menu1p)->joints[13], 0, kind - 4, -1, -1, -1);
        if ((u8)menusetbtanm[btn].cur != menusetbtanm[btn].old) {
            menusetbtanm[btn].state = 1;
            menusetbtanm[btn].old = menusetbtanm[btn].cur;
        }
        if (menusetbtanm[btn].state == 0)
            return;
        if (menusetbtanm[btn].state == 1) {
            menusetbtanm[btn].state = 2;
            SetAnimArc2((MenuArchive *)menu1p, idx, menusetbtanm[btn].cur);
        }
        if (menusetbtanm[btn].state == 2) {
            anim = jobjAnim(((MenuArchive *)menu1p)->joints[idx]);
            sMakeMatrix(((MenuArchive *)menu1p)->joints[idx]);
            if (anim != 0) {
                menusetbtanm[btn].state = 3;
                menuanmend = 1;
                if (menusetbtanm[btn].cur == 0) {
                    j2 = GetChild(((MenuArchive *)menu1p)->joints[idx], 0, -1, -1, -1, -1);
                    jobjCopyPos(jobj, j2);
                    SET_TREE(j2,"equipment_panel",0,-1);
                    return;
                } else {
                    if (menusetbtanm[btn].cur == 2)
                        return;
                    if (menusetbtanm[btn].cur == 4)
                        menusetbtanm[btn].cur = 27;
                    if (menusetbtanm[btn].cur == 5)
                        return;
                    if (menusetbtanm[btn].cur == 7)
                        menusetbtanm[btn].cur = 27;
                    if (menusetbtanm[btn].cur == 8)
                        return;
                    if (menusetbtanm[btn].cur == 10)
                        menusetbtanm[btn].cur = 27;
                    if (menusetbtanm[btn].cur == 11)
                        return;
                    if (menusetbtanm[btn].cur == 13)
                        menusetbtanm[btn].cur = 27;
                    if (menusetbtanm[btn].cur == 14)
                        return;
                    if (menusetbtanm[btn].cur == 16)
                        menusetbtanm[btn].cur = 27;
                    if (menusetbtanm[btn].cur == 17)
                        return;
                    if (menusetbtanm[btn].cur == 19)
                        menusetbtanm[btn].cur = 27;
                    if (menusetbtanm[btn].cur == 20)
                        return;
                    if (menusetbtanm[btn].cur == 22)
                        menusetbtanm[btn].cur = 27;
                    if (menusetbtanm[btn].cur == 23)
                        return;
                    if (menusetbtanm[btn].cur == 25)
                        menusetbtanm[btn].cur = 27;
                    if (menusetbtanm[btn].cur == 26)
                        return;
                    menusetbtanm[btn].state = 2;
                    SetAnimArc2((MenuArchive *)menu1p, idx, menusetbtanm[btn].cur);
                    jobjAnim(((MenuArchive *)menu1p)->joints[idx]);
                    sMakeMatrix(((MenuArchive *)menu1p)->joints[idx]);
                }
            }
        }
        j2 = GetChild(((MenuArchive *)menu1p)->joints[idx], 0, -1, -1, -1, -1);
        jobjCopyPos(jobj, j2);
        SET_TREE(j2,"equipment_panel",0,-1);
    }
}

void menu_sDispBattleSetequipParts(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { menu_sDispBattleSetequipParts_vs3(); return; }
#endif
    s32 u0 = 7;
    s32 u1 = 0;
    s32 idx = 11;
    s32 u2 = 0;
    s32 kind = 4;
    s32 count = 0;
    s32 frame = 0;
    s32 off = 0;
    s32 flag = 0;
    s32 sel = 0;
    HSD_JObj *src = 0;
    HSD_JObj *dst = 0;
    s16 i = 0;
    s16 part = 0;
    s16 sprite = 0;

    (void)dst;
    (void)dst;
    (void)dst;
    (void)dst;
    (void)dst;
    (void)dst;
    (void)dst;
    (void)dst;
    (void)dst;
    (void)dst;
    (void)dst;
    (void)dst;
    (void)dst;
    (void)dst;
    (void)dst;
    (void)dst;
    if (menumode == 4) {
        flag = 1;
        kind = 4;
        frame = 1;
        count = 8;
        sel = 1;
    }
    if (menumode == 7) {
        flag = 1;
        kind = 4;
        frame = 1;
        count = 5;
    }
    if (menumode == 5) {
        flag = 1;
        kind = 5;
        frame = 3;
        count = 1;
    }
    if (menumode == 6) {
        flag = 1;
        kind = 6;
        frame = 4;
        count = 3;
        sel = 1;
    }
    if (menumode == 8) {
        flag = 1;
        kind = 6;
        frame = 4;
        count = 3;
    }
    if (flag != 0 && menuzoidequippartslist != 0) {
        for (i = 0; i < count; i++) {
            if (menumode == 4 && ttl_ZoidChkWepPoint(IveSave[0].field_15F4, i) == 0)
                continue;
            src = GetChild(((MenuArchive *)menu1p)->joints[14], 0, i, -1, -1, -1);
            dst = GetChild(((MenuArchive *)menu1p)->joints[idx], 0, -1, -1, -1, -1);
            jobjCopyPos(src, dst);
            SET_ROW(dst,"equipment_row",i);
            if (kind == 4) {
                off = 0;
                if (Tea_zoiddat[IveSave[0].field_15F4].point_flags[i] == 0)
                    off = -1;
                SET_FACE(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, 0, i + menusetst[kind], off, -1),"tag",i,-1);
            }
            if (kind == 4)
                part = IveSave[0].zoid_parts[IveSave[0].zoid_slot][i + menusetst[kind]];
            if (kind == 5)
                part = IveSave[0].zoid_field_119E[IveSave[0].zoid_slot];
            if (kind == 6)
                part = IveSave[0].zoid_field_11DA[IveSave[0].zoid_slot][i];
            if (part <= 0) {
                sprite = 15;
                frame = 1;
                part = -1;
            } else {
                if (Tea_partsdat[part].category == 1)
                    frame = 1;
                if (Tea_partsdat[part].category == 2)
                    frame = 3;
                if (Tea_partsdat[part].category == 3)
                    frame = 4;
                sprite = Tea_partsdat[part].rank;
                if (kind == 4 && sprite > 15)
                    sprite = 16;
                if (kind == 5 && sprite > 4)
                    sprite = 4;
                if (kind == 6 && sprite > 8)
                    sprite = 8;
            }
            PICTURE_DRAW(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, frame, sprite, -1, -1), "equipment", PIC_EQUIPMENT, i);
            dst = GetChild(((MenuArchive *)menu1p)->joints[idx], 0, 2, -1, -1, -1);
            if (part == -1)
                putAscJobj(dst, 2, lit_2268);
            else
                putAscJobj(dst, 2, Tea_partsdat[part].short_name);
            if (i == menusetsl[kind] && sel == 1) {
                dst = GetChild(((MenuArchive *)menu1p)->joints[7], 0, 2, -1, -1, -1);
                jobjCopyPos(src, dst);
                SET_TREE(dst,"equipment_highlight",i,-1);
            }
        }
    }
}

void menu_sDispBattleSetZoidHaveZoidList(void)
{
    HSD_JObj *a = 0;
    HSD_JObj *b = 0;
    HSD_JObj *c = 0;
    s16 i = 0;
    char buf[0x40];

    if (menumode == 3) {
#ifdef ZOIDS_PORT64
        if (PORT_IS_VS3 && port_setting) {
            const auto &save = IveSave[0];
            PortSettingZoids list = {};
            list.total = save.owned_zoid_count < 30 ? save.owned_zoid_count : 30;
            list.first = menusetst[3] > 0 ? menusetst[3] : 0;
            list.selected = menusetsl[3];
            while (list.count < 4 && list.count < menusetmh[3] && list.first + list.count < list.total) {
                const int slot = list.first + list.count;
                port_zoid_list_row(&list.rows[list.count++], &save, slot);
            }
            port_setting_zoids_publish(&list);
            return;
        }
        BL_MENU_CAMERA("setting.zoid_list");
        const bool generic_list = port_menu_capture_on() && !PORT_IS_VS3;
#endif
        a = GetChild(((MenuArchive *)menu1p)->joints[13], 0, 3, -1, -1, -1);
        b = GetChild(((MenuArchive *)menu1p)->joints[12], 0, -1, -1, -1, -1);
        jobjCopyPos(a, b);
#ifdef ZOIDS_PORT64
        if (generic_list) jobjDispAll(b);
        else
#endif
        SET_TREE(b,"zoid_list",0,-1);
        i = 0;
        for (i = 0; i < menusetmh[3]; i++) {
            a = GetChild(((MenuArchive *)menu1p)->joints[12], 0, 3, i, -1, -1);
            c = GetChild(((MenuArchive *)menu_zoidp[IveSave[0].owned_zoids[menusetst[3] + i]])->joints[0], 0, 1, -1, -1, -1);
            jobjCopyPos(a, c);
#ifdef ZOIDS_PORT64
            if (generic_list) jobjDispAll(c);
            else
#endif
            SET_TREE(c,"zoid_icon",i,-1);
            sprintf(buf, lit_3646, Tea_zoiddat[IveSave[0].owned_zoids[menusetst[3] + i]].name);
            putAscJobj(a, 0, buf);
            if (i == menusetsl[3]) {
                a = GetChild(((MenuArchive *)menu1p)->joints[12], 0, 3, i, -1, -1);
                b = GetChild(((MenuArchive *)menu1p)->joints[7], 0, 1, -1, -1, -1);
                jobjCopyPos(a, b);
#ifdef ZOIDS_PORT64
                if (generic_list) jobjDispAll(b);
                else
#endif
                SET_TREE(b,"zoid_highlight",i,-1);
            }
        }
    }
}

void menu_sDispBattleSetunfold(void)
{
    s32 j = 13;
    s32 i = 7;
    s32 anim = 0;
    s32 dead = 0;

    if (menumode >= 3 && menumode <= 6) {
        if (menusetbtanm[i].cur != menusetbtanm[i].old) {
            menusetbtanm[i].state = 1;
            menusetbtanm[i].old = menusetbtanm[i].cur;
        }
        if (menusetbtanm[i].state == 1) {
            menusetbtanm[i].state = 2;
            SetAnimArc2((MenuArchive *)menu1p, j, menusetbtanm[i].cur);
        }
        if (menusetbtanm[i].state == 2) {
            anim = jobjAnim(((MenuArchive *)menu1p)->joints[j]);
            sMakeMatrix(((MenuArchive *)menu1p)->joints[j]);
            if (anim != 0) {
                menusetbtanm[i].state = 3;
                menuanmend = 1;
                if (menusetbtanm[i].cur == 0) {
                    menusetbtanm[i].cur = 1;
                }
                if (menusetbtanm[i].cur == 2) {
                    menusetbtanm[i].cur = 9;
                }
                if (menusetbtanm[i].cur == 3) {
                    menusetbtanm[i].cur = 4;
                }
                if (menusetbtanm[i].cur == 5) {
                    menusetbtanm[i].cur = 9;
                }
                if (menusetbtanm[i].cur == 6) {
                    menusetbtanm[i].cur = 7;
                }
                if (menusetbtanm[i].cur == 8) {
                    menusetbtanm[i].cur = 9;
                }
                menusetbtanm[i].state = 2;
                SetAnimArc2((MenuArchive *)menu1p, j, menusetbtanm[i].cur);
                jobjAnim(((MenuArchive *)menu1p)->joints[j]);
                sMakeMatrix(((MenuArchive *)menu1p)->joints[j]);
            }
        }
        SET_TREE(GetChild(((MenuArchive *)menu1p)->joints[j], 0, -1, -1, -1, -1),"unfold",0,-1);
    }
    dead = 0;
}

void menu_sDispBattleSetZoidStatus(void)
{
    s32 unused = 0;
    char text[0x3C];
    HSD_JObj *joint = (HSD_JObj *)NULL;
    s32 kind = 9;

    if (menumode != 0) {
        BL_MENU_CAMERA("setting.summary");
        menu_sDispBattleSetLButtonEtc();
        joint = GetChild(((MenuArchive *)menu1p)->joints[kind], 0, 6, 0, -1, -1);
        sprintf(text, "%s", Tea_zoiddat[IveSave[0].field_15F4].name);
        putAscJobj(joint, 1, text);
        zdCalcFarm(Zoid, 0, IveSave[0].zoid_slot, -1);
        menu_sDispBattleSetZoidStatusKind(0, Tea_zoiddat[IveSave[0].field_15F4].field_66);
        menu_sDispBattleSetZoidStatusKind(1, ZF(&((ZoidStateV2 *)Zoid)[0], s32, ZS_1DE4));
        menu_sDispBattleSetZoidStatusKind(2, ZF(&((ZoidStateV2 *)Zoid)[0], s32, ZS_1DE8));
    }
}

void menu_sDispBattleSetZoidStatusKind(s32 index, s32 value)
{
    s32 unused = 0;
    char text[8];
    s32 dead = 0;
    s32 kind = 9;

    sprintf(text, lit_3586, value);
    putAscJobj(GetChild(((MenuArchive *)menu1p)->joints[kind], 0, 6, index + 1, 0, -1), 2, text);
    dead = 1;
}

void menu_sDispBattleSetLButton(void)
{
    if (menumode != 0) {
        menu_sDispBattleSetLButtonZoid();
        menu_sDispBattleSetLButtonWeapon();
        menu_sDispBattleSetLButtonOption();
        menu_sDispBattleSetLButtonSubParts();
        menu_sDispBattleSetLButtonReset();
        menu_sDispBattleSetLButtonExit();
        menu_sDispBattleSetZoidStatus();
    }
}

void menu_sDispBattleSetLButtonZoid(void)
{
    HSD_JObj *joint1 = 0;
    HSD_JObj *joint2 = 0;
    s32 idx = 9;

    joint1 = GetChild(((MenuArchive *)menu1p)->joints[13], 0, 4, -1, -1, -1);
    joint2 = GetChild(((MenuArchive *)menu1p)->joints[idx], 0, 0, -1, -1, -1);
    jobjCopyPos(joint1, joint2);
    if (menusetbtanm[0].cur != menusetbtanm[0].old) {
        menusetbtanm[0].state = 1;
        menusetbtanm[0].old = menusetbtanm[0].cur;
    }
    if (menusetbtanm[0].state == 1) {
        menusetbtanm[0].state = 2;
        sSetAnim1(menu1p, idx, GetChild(((MenuArchive *)menu1p)->joints[idx], 0, 0, -1, -1, -1), menusetbtanm[0].cur);
    }
    if (menusetbtanm[0].state == 2) {
        if (jobjAnim1(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, 0, -1, -1, -1)) != 0) {
            menusetbtanm[0].state = 3;
            menuanmend = 1;
            if (menusetbtanm[0].cur == 5)
                return;
            if (menusetbtanm[0].cur == 0) {
                if (menusetbtanm[0].cur == 0)
                    menusetbtanm[0].cur = 1;
                sSetAnim1(menu1p, idx, GetChild(((MenuArchive *)menu1p)->joints[idx], 0, 0, -1, -1, -1), menusetbtanm[0].cur);
                jobjAnim1(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, 0, -1, -1, -1));
            } else {
                menusetbtanm[0].state = 1;
            }
        }
    }
    SET_TREE(joint2,"button",0,-1);
}

void menu_sDispBattleSetLButtonWeapon(void)
{
    menu_sDispBattleSetLButtonAnm(1);
}

void menu_sDispBattleSetLButtonOption(void)
{
    menu_sDispBattleSetLButtonAnm(2);
}

void menu_sDispBattleSetLButtonSubParts(void)
{
    menu_sDispBattleSetLButtonAnm(3);
}

void menu_sDispBattleSetLButtonReset(void)
{
    s32 k = 4;
    s32 b = 9;
    HSD_JObj *j = 0;
    s32 dead = 0;

    j = GetChild(((MenuArchive *)menu1p)->joints[b], 0, k, -1, -1, -1);
    if (menusetbtanm[k].cur != menusetbtanm[k].old) {
        menusetbtanm[k].state = 1;
        menusetbtanm[k].old = menusetbtanm[k].cur;
    }
    if (menusetbtanm[k].state == 1) {
        menusetbtanm[k].state = 2;
        sSetAnim1((MenuArchive *)menu1p, b, GetChild(((MenuArchive *)menu1p)->joints[b], 0, k, -1, -1, -1), menusetbtanm[k].cur);
    }
    if (menusetbtanm[k].state == 2) {
        if (jobjAnim1(GetChild(((MenuArchive *)menu1p)->joints[b], 0, k, -1, -1, -1)) != 0) {
            menusetbtanm[k].state = 3;
            menuanmend = 1;
            if (menusetbtanm[k].cur == 5) {
                return;
            }
            if (menusetbtanm[k].cur == 0) {
                if (menusetbtanm[k].cur == 0) {
                    menusetbtanm[k].cur = 1;
                }
                sSetAnim1((MenuArchive *)menu1p, b, GetChild(((MenuArchive *)menu1p)->joints[b], 0, k, -1, -1, -1), menusetbtanm[k].cur);
                jobjAnim1(GetChild(((MenuArchive *)menu1p)->joints[b], 0, k, -1, -1, -1));
            } else {
                menusetbtanm[k].state = 1;
            }
        }
    }
    SET_TREE(j,"button",k,1);
}

void menu_sDispBattleSetLButtonExit(void)
{
    s32 k = 5;
    s32 b = 9;
    HSD_JObj *j = 0;
    s32 dead = 0;

    j = GetChild(((MenuArchive *)menu1p)->joints[b], 0, k, -1, -1, -1);
    if (menusetbtanm[k].cur != menusetbtanm[k].old) {
        menusetbtanm[k].state = 1;
        menusetbtanm[k].old = menusetbtanm[k].cur;
    }
    if (menusetbtanm[k].state == 1) {
        menusetbtanm[k].state = 2;
        sSetAnim1((MenuArchive *)menu1p, b, GetChild(((MenuArchive *)menu1p)->joints[b], 0, k, -1, -1, -1), menusetbtanm[k].cur);
    }
    if (menusetbtanm[k].state == 2) {
        if (jobjAnim1(GetChild(((MenuArchive *)menu1p)->joints[b], 0, k, -1, -1, -1)) != 0) {
            menusetbtanm[k].state = 3;
            menuanmend = 1;
            if (menusetbtanm[k].cur == 5) {
                return;
            }
            if (menusetbtanm[k].cur == 0) {
                if (menusetbtanm[k].cur == 0) {
                    menusetbtanm[k].cur = 1;
                }
                sSetAnim1((MenuArchive *)menu1p, b, GetChild(((MenuArchive *)menu1p)->joints[b], 0, k, -1, -1, -1), menusetbtanm[k].cur);
                jobjAnim1(GetChild(((MenuArchive *)menu1p)->joints[b], 0, k, -1, -1, -1));
            } else {
                menusetbtanm[k].state = 1;
            }
        }
    }
    SET_TREE(j,"button",k,1);
}

void menu_sDispBattleSetLButtonEtc(void)
{
    s32 unused0 = 6;
    s32 unused1 = 0;
    s32 i = 0;
    s32 dead = 0;
    s32 kind = 9;
    s32 row = 6;

    for (i = 0; i < 4; i++) {
#ifdef ZOIDS_PORT64
        if (port_menu_rigid_pass())
            jobjDispAll(GetChild(((MenuArchive *)menu1p)->joints[kind],0,row,i,-1,-1));
        else
#endif
        SET_TREE(GetChild(((MenuArchive *)menu1p)->joints[kind], 0, row, i, -1, -1),"stat",i,-1);
        dead = 1;
    }
}

void menu_sDispBattleSetLButtonAnm(s32 k)
{
    s32 b = 9;
    HSD_JObj *a = 0;
    HSD_JObj *j = 0;

    a = GetChild(((MenuArchive *)menu1p)->joints[13], 0, k - 1, -1, -1, -1);
    j = GetChild(((MenuArchive *)menu1p)->joints[b], 0, k, -1, -1, -1);
    if (menusetbtanm[k].cur != menusetbtanm[k].old) {
        menusetbtanm[k].state = 1;
        menusetbtanm[k].old = menusetbtanm[k].cur;
    }
    if (menusetbtanm[k].state == 1) {
        menusetbtanm[k].state = 2;
        sSetAnim1((MenuArchive *)menu1p, b, GetChild(((MenuArchive *)menu1p)->joints[b], 0, k, -1, -1, -1), menusetbtanm[k].cur);
    }
    if (menusetbtanm[k].state == 2) {
        if (jobjAnim1(GetChild(((MenuArchive *)menu1p)->joints[b], 0, k, -1, -1, -1)) != 0) {
            menusetbtanm[k].state = 3;
            menuanmend = 1;
            if (menusetbtanm[k].cur == 5) {
                return;
            }
            if (menusetbtanm[k].cur == 0) {
                if (menusetbtanm[k].cur == 0) {
                    menusetbtanm[k].cur = 1;
                }
                sSetAnim1((MenuArchive *)menu1p, b, GetChild(((MenuArchive *)menu1p)->joints[b], 0, k, -1, -1, -1), menusetbtanm[k].cur);
                jobjAnim1(GetChild(((MenuArchive *)menu1p)->joints[b], 0, k, -1, -1, -1));
            } else {
                menusetbtanm[k].state = 1;
            }
        }
    }
    jobjCopyPos(a, j);
    SET_TREE(j,"button",k,-1);
}

void menuZoidBattleSettingmenubuttonset(void)
{
    s32 dead = 0;
    s32 i = 0;

    for (i = 0; i < 6; i++)
        menusetbtanm[i].cur = 1;
    if (menumode == 1)
        menusetbtanm[menusetcl[menumode] + 4].cur = 2;
#ifdef ZOIDS_PORT64
    // Let the last left-hand joint drive the extra row's native focus pulse.
    // The HUD routes its material to the selected row at publication time.
    else if (PORT_IS_VS3 && port_setting_paint_selected())
        menusetbtanm[port_setting_paint_row - 1].cur = 2;
#endif
    else if (menumode == 2 && menusetcl[2] < 4)
        menusetbtanm[menusetcl[menumode]].cur = 2;
    else if (menumode == 3)
        menusetbtanm[0].cur = 3;
    else if (menumode == 4)
        menusetbtanm[1].cur = 3;
}
extern void sWeaponUnMount(ZoidState *zoid, s32 slot);
extern void SeColorChg(void);
extern s32 zdWeaponColor(ZoidState *zoid, s32 slot, s32 color);

void MessageBoxBatNoParts(void)
{
    MessageBoxBat(GetMenuMsgAdr(0x66));
}

void MessageBoxBat(char *msg)
{
    MessageBox(msg);
    SeConfirm();
    do {
        sPadAll();
        menu_sDispBattleSet();
    } while (sPad1->pressed_a == 0 && sPad1->field_5E == 0);
    SeOn(0x6F);
    menudispyesnoflag = 0;
}

void ttl_batset_detailsetparam(void)
{
    s32 v = 0;

    if (menumode == 2) {
        detCustm(IveSave[0].zoid_slot);
    }
    if (menumode == 3) {
        detCustm(menusetcl[3]);
    }
    if (menumode == 4) {
        v = IveSave[0].zoid_parts[IveSave[0].zoid_slot][menusetcl[4]];
        if (v > 0) {
            detWeapon(v);
        } else {
            menuDetailMode = 0;
        }
    }
    if (menumode == 7) {
        detWeapon(IveSave[0].list_parts[menusetcl[7]]);
    }
    if (menumode == 5) {
        v = IveSave[0].list_parts[menusetcl[5]];
        if (v > 0 && IveSave[0].list_count > 0) {
            detOption(v);
        } else {
            menuDetailMode = 0;
        }
    }
    if (menumode == 6) {
        v = IveSave[0].zoid_field_11DA[IveSave[0].zoid_slot][menusetcl[6]];
        if (v > 0) {
            detSubparts(v);
        } else {
            menuDetailMode = 0;
        }
    }
    if (menumode == 8) {
        detSubparts(IveSave[0].list_parts[menusetcl[8]]);
    }
}

}
