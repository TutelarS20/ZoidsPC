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

extern int sprintf(char *buffer, const char *format, ...);
extern HSD_JObj *GetChild(HSD_JObj *joint, s32 a, s32 b, s32 c, s32 d, s32 e);
extern s32 menudispyesnoflag;
extern PadState * sPad1;
extern void sMakeMatrix(HSD_JObj *joint);
extern PadState * sPad2;
extern void jobjCopyPos(HSD_JObj *src, HSD_JObj *dst);
extern f32 putAscJobj(HSD_JObj *joint, s32 font, char *text);
extern s32 SeOn(s32 se);
extern s16 menuDetailMode;
extern s32 dispDetailFlag;
extern s16 menumode;
extern GameSaveRecord IveSave[9];
#include "../../port/src/net_zoids_campaign.h"
#define IveSave (zoids_campaign_native_records())
extern void menu_sDispAllHavePartsList(void);
extern void SeWinon(void);
extern void menu_sDispDetailSetting(f32 a, f32 b);
extern void menu_sDispDetailZoidn(f32 a, f32 b);
extern void menu_sDispDetailWeapon(f32 a, f32 b);
extern void menu_sDispDetailOption(f32 a, f32 b);
extern void menu_sDispDetailPerson(f32 a, f32 b);
extern s32 menuzoidequippartslist;
extern s8 menuzoidhavepartslist;
s32 ttl_ZoidChkWepPoint(s16 zoid, s16 point);
s32 ttl_ZoidWepPointPermission(s16 zoid, s16 point);
void menu_sDispDetailSubparts(f32 a, f32 b);
extern s16 flag_AllHavePartsList;
extern s16 flag_AllHavePartsListold;
extern void * menu_detail1p;
extern void * menu1p;
extern char menudispwinstr[400];
extern s16 menusetmh[20];
extern s16 menusetsl[20];
extern s16 menusetst[20];
extern PartDataEntry Tea_partsdat[451];
extern ZoidDataEntry Tea_zoiddat[300];
#define SET_TREE(j,g,i,a) port_setting_draw(j,g,i,a,true)
#define SET_FACE(j,g,i,a) port_setting_draw(j,g,i,a,false)
#define SET_ROW(j,g,i) (port_setting ? port_setting_draw(j,g,i,-1,false) : port_picture_frame(j))
#define PICTURE_DRAW(j,name,group,row) port_picture_draw(j,name,group,row)
#define PICTURE_FRAME(j) port_picture_frame(j)
#define lit_2268 "NONE"

#ifdef ZOIDS_PORT64
void PutParts_vs3(s16 x, s16 part, HSD_JObj *pos)
{
    HSD_JObj *root = ((MenuArchive *)menu1p)->joints[11];
    (void)x;
    if (!root) return;
    HSD_JObj *child = GetChild(root, 0, -1, -1, -1, -1);
    jobjCopyPos(pos, child);
    sMakeMatrix(child);
    PICTURE_FRAME(child);
    s16 row = 1, col = 15;
    if (part > 0) {
        row = 0;
        col = Tea_partsdat[part].rank;
        if (Tea_partsdat[part].category == 1) {
            row = 1;
            if (col > 19) col = 19;
        }
        if (Tea_partsdat[part].category == 2) {
            row = 3;
            if (col > 6) col = 6;
        }
        if (Tea_partsdat[part].category == 3) {
            row = 4;
            if (col > 8) col = 8;
        }
    }
    port_picture_draw(GetChild(root, 0, row, col, -1, -1), "detail_part", PIC_DETAIL, part);
    putAscJobj(GetChild(root, 0, 2, -1, -1, -1), 2,
               part <= 0 ? (char *)"NONE" : Tea_partsdat[part].short_name);
}
#endif

#ifdef ZOIDS_PORT64
void menu_sDispBattleSetHavePartsList_vs3(void)
{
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
        for (i = 0; i < 5; i++) {
            if (i >= menusetmh[menumode]) {
                dst = GetChild(((MenuArchive *)menu1p)->joints[idx], 0, frame, sprite, -1, -1);
                putAscJobj(dst, 2, " ");
            }
            src = GetChild(((MenuArchive *)menu1p)->joints[10], 0, 3, i, -1, -1);
            dst = GetChild(((MenuArchive *)menu1p)->joints[idx], 0, -1, -1, -1, -1);
            jobjCopyPos(src, dst);
            SET_ROW(dst,"inventory_row",i);
            if (i < menusetmh[menumode]) {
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
                    if (frame == 1 && sprite > 19)
                        sprite = 19;
                    if (frame == 3 && sprite > 6)
                        sprite = 6;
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
                    sprintf(menudispwinstr, "%s                                                                      ", part == -1 ? lit_2268 : Tea_partsdat[part].name);
                    menudispwinstr[56] = 0;
                }
            }
        }
    }
}
#endif

#ifdef ZOIDS_PORT64
void menu_sDispBattleSetequipParts_vs3(void)
{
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
            const int slot = i + menusetst[kind];
            if (kind == 4 && (slot >= 8 ||
                (menumode == 4 && ttl_ZoidChkWepPoint(IveSave[0].field_15F4, slot) == 0)))
                continue;
            src = GetChild(((MenuArchive *)menu1p)->joints[14], 0, i, -1, -1, -1);
            dst = GetChild(((MenuArchive *)menu1p)->joints[idx], 0, -1, -1, -1, -1);
            jobjCopyPos(src, dst);
            SET_ROW(dst,"equipment_row",i);
            if (kind == 4) {
                off = 0;
                if (!ttl_ZoidWepPointPermission(IveSave[0].field_15F4, slot))
                    off = -1;
                SET_FACE(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, 0, slot, off, -1),"tag",i,-1);
            }
            if (kind == 4)
                part = IveSave[0].zoid_parts[IveSave[0].zoid_slot][slot];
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
                if (kind == 4 && sprite > 19)
                    sprite = 19;
                if (kind == 5 && sprite > 6)
                    sprite = 6;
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

#endif

#ifdef ZOIDS_PORT64
s32 menufncZoidBattle_BattleMenuSet_vs3(void)
{
    return menufncZoidBattle_BattleMenuSet_impl(true);
}
#endif

#ifdef ZOIDS_PORT64
void menu_sDispDetailAll_vs3(void)
{
    f32 f31 = 0;
    f32 f30 = 0;

    if (sPad1->field_47 == 0) {
        if (sPad2->field_47 == 0) {
            menu_sDispAllHavePartsList();
#ifdef ZOIDS_PORT64
            if (flag_AllHavePartsList != 0)
                port_text_occlude();
#endif
        }
    }
    if (dispDetailFlag == 0) {
        if (flag_AllHavePartsList != flag_AllHavePartsListold) {
            if (IveSave[0].list_count > 0) SeWinon();
            flag_AllHavePartsListold = flag_AllHavePartsList;
        }
    } else {
        flag_AllHavePartsList = 0;
    }
    if (sPad1->field_5B != 0 || sPad1->field_57 != 0 || sPad1->field_58 != 0 || sPad1->field_59 != 0 || sPad1->field_5A != 0 || sPad1->pressed_a != 0 || sPad1->field_5E != 0 || sPad1->field_5F != 0 || sPad1->field_60 != 0 || sPad1->field_61 != 0 || sPad1->field_63 != 0) {
        if (flag_AllHavePartsList != 0) {
            SeWinon();
        }
        flag_AllHavePartsList = 0;
    }
    if (sPad1->field_47 == 0 && sPad2->field_47 == 0) {
        if (dispDetailFlag == 1 && menuDetailMode != 0) {
            SeOn(0x1d);
        }
        dispDetailFlag = 0;
    } else {
        if (menuDetailMode == 0) {
            return;
        }
        if (menudispyesnoflag != 0) {
            return;
        }
        if (dispDetailFlag == 0) {
            SeOn(0x1d);
        }
        dispDetailFlag = 1;
        if (menu_detail1p == NULL) {
            return;
        }
#ifdef ZOIDS_PORT64
        if (dispDetailFlag == 1 && menuDetailMode != 0)
            port_text_occlude();
#endif
        if (menuDetailMode != 0) {
            flag_AllHavePartsList = 0;
        }
        const bool terminal = port_terminal_ready();
        PortMenuCamera detail("detail", terminal);
        if (terminal)
            port_detail_hud_publish(menuDetailMode);
        if (menuDetailMode == 1) {
            menu_sDispDetailSetting(f31, f30);
        }
        if (menuDetailMode == 2) {
            menu_sDispDetailZoidn(f31, f30);
        }
        if (menuDetailMode == 3) {
            menu_sDispDetailWeapon(f31, f30);
        }
        if (menuDetailMode == 4) {
            menu_sDispDetailOption(f31, f30);
        }
        if (menuDetailMode == 5) {
            menu_sDispDetailSubparts(f31, f30);
        }
        if (menuDetailMode == 6) {
            menu_sDispDetailPerson(f31, f30);
        }
    }
}
#endif
}
#endif
