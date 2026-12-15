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

#define lit_2470 "SLOT \x82\xa0\x82\xe8 \n"
#define lit_2480 "SLOT \x83Z\x83N\x83^\x83T\x83" "C\x83Y ok\n"

void menu_sDispSaveLoadMenuSet(s16 mode)
{
    s16 i = 0;
    s16 other = 0;
    s16 current = 0;

    switch (mode) {
    case -1:
        other = 0;
        break;
    case -2:
        other = 6;
        menudispslwindow[0].anim = other;
        menudispslwindow[0].active = 1;
        menudispslwindow[1].anim = other;
        menudispslwindow[1].active = 1;
        menudispslwindow[2].anim = other;
        menudispslwindow[2].active = 1;
        return;
    case -3:
        other = 1;
        menudispslwindow[0].anim = other;
        menudispslwindow[0].active = 1;
        menudispslwindow[1].anim = other;
        menudispslwindow[1].active = 1;
        menudispslwindow[2].anim = other;
        menudispslwindow[2].active = 1;
        return;
    default:
        other = 2;
        current = 3;
        break;
    }
    for (i = 0; i < 3; i++) {
        if (mode % 3 == i && mode >= 0) {
            menudispslwindow[i].anim = current;
            menudispslwindow[i].active = 1;
        } else {
            menudispslwindow[i].anim = other;
            menudispslwindow[i].active = 1;
        }
    }
}

void menu_sDispSaveLoadMenu(void)
{
    s16 i = 0;
    s16 idx = 24;
    s32 done = 0;

    for (i = 0; i < 3; i++) {
        if (menudispslwindow[i].active == 1) {
            done = sSetAnim1(menu1p, idx, GetChild(((MenuArchive *)menu1p)->joints[idx], 0, i, -1, -1, -1), menudispslwindow[i].anim);
            menudispslwindow[i].active = 2;
        }
        if (menudispslwindow[i].active == 2) {
            if ((done = jobjAnim1(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, i, -1, -1, -1))) != 0) {
                menudispslwindow[i].active = 3;
                if (menudispslwindow[i].anim == 1 || menudispslwindow[i].anim == 6) {
                    if (menudispslwindow[i].anim == 1) {
                        menudispslwindow[i].anim = 2;
                        menudispslwindow[i].active = 2;
                    }
                    if (menudispslwindow[i].anim == 6) {
                        menudispslwindow[i].anim = 0;
                        menudispslwindow[i].active = 2;
                    }
                    done = sSetAnim1(menu1p, idx, GetChild(((MenuArchive *)menu1p)->joints[idx], 0, i, -1, -1, -1), menudispslwindow[i].anim);
                    jobjAnim1(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, i, -1, -1, -1));
                } else if (menudispslwindow[i].anim == 0) {
                    menudispslwindow[i].active = 2;
                } else if (menudispslwindow[i].anim == 2) {
                    menudispslwindow[i].anim = 2;
                    menudispslwindow[i].active = 2;
                } else if (menudispslwindow[i].anim == 3) {
                    menudispslwindow[i].anim = 3;
                    menudispslwindow[i].active = 2;
                } else if (menudispslwindow[i].anim == 4) {
                    menudispslwindow[i].anim = 4;
                    menudispslwindow[i].active = 2;
                } else if (menudispslwindow[i].anim == 5) {
                    menudispslwindow[i].anim = 5;
                    menudispslwindow[i].active = 2;
                }
            }
        }
        if (menudispslwindow[i].active != 0) {
#ifdef ZOIDS_PORT64
            if (!port_farm_ui) /* the interface draws the windows (farm.rml) */
#endif
                jobjDispAll(GetChild(((MenuArchive *)menu1p)->joints[24], 0, i, -1, -1, -1));
        }
    }
}

void menu_sDispSaveLoadTitle(void)
{
    s16 unused0 = 0;
    s16 unused1 = 0;
    s16 unused2 = 0;
    s32 unused3 = 0;
    s32 unused4 = 0;
    s32 kind = 0;
    s32 x;
    s32 y;

    kind = 0;
    x = 0;
    kind = 0;
    y = 0;
    x = 0;
    SetAnimArc2((MenuArchive *)menu_saveloadp, kind, 1);
    jobjAnim(((MenuArchive *)menu_saveloadp)->joints[kind]);
#ifdef ZOIDS_PORT64
    if (!port_title_ui) /* the interface draws the title plate (farm.rml) */
#endif
    {
        ttlMenuDispParts(((MenuArchive *)menu_saveloadp)->joints[kind], 0, -1, -1, -1);
        ttlMenuDispParts(((MenuArchive *)menu_saveloadp)->joints[kind], 0, menusaveloadmode, -1, -1);
    }
    x = 1;
    y = 1;
}

void menu_sDispSaveLoadTitleSubButton(void)
{
    s32 dead = 0;
    s32 kind = 0;
    s16 i = 0;
    s16 count = 0;
    s16 guide = 0;
    HSD_JObj *from = 0;
    HSD_JObj *to = 0;
    s32 all = 0;

    dead = 0;
    kind = 0;
    count = 0;
    for (i = 1; i < 7; i++) {
        if (menutitleguide[i] != -1)
            count++;
    }
    for (i = 1; i < 7; i++) {
        if (menutitleguide[i] != -1) {
            kind = 1;
            count = menutitleanm[i].state;
            if (menutitleanm[i].state != menutitleanm[i].prev) {
                menutitleanm[i].mode = 1;
                menutitleanm[i].prev = menutitleanm[i].state;
            }
            if (menutitleanm[i].mode == 3 && menutitleanm[i].state == 0)
                menutitleanm[i].state = 1;
            if (menutitleanm[i].mode == 3 && menutitleanm[i].state == 1)
                menutitleanm[i].mode = 1;
            if (menutitleanm[i].mode == 1) {
                menutitleanm[i].mode = 2;
                if (i == 4) {
                    SetAnimArc2((MenuArchive *)menu_saveloadp, kind, 0);
                    OSReport("menu_saveloadp 1-0 %d\n", i);
                }
                if (i == 1)
                    (void)0;
                if (i == 4)
                    count = 1;
            }
        }
    }
    for (i = 1; i < 7; i++) {
        guide = menutitleguide[i];
        if (guide != -1) {
            kind = 1;
            if (menutitleanm[i].mode == 2) {
                jobjAnim1(GetChild(((MenuArchive *)menu_saveloadp)->joints[kind], 0, 4, guide, -1, -1));
                if (all != 0) {
                    for (i = 1; i < 7; i++)
                        menutitleanm[i].mode = 3;
                }
                break;
            }
        }
    }
    for (i = 1; i < 7; i++) {
        if (menutitleguide[i] != -1)
            count = 1;
    }
    if (menutitleguide[1] != -1) {
        kind = 1;
        from = GetChild(((MenuArchive *)menu_saveloadp)->joints[kind], (count = menutitleguide[1], 0), 3, -1, -1, -1);
        if (menutitleguide[3] == -1)
            to = GetChild(((MenuArchive *)menu_saveloadp)->joints[kind], 0, 0, 0, -1, -1);
        else
            to = GetChild(((MenuArchive *)menu_saveloadp)->joints[kind], 0, 0, 1, -1, -1);
        jobjCopyPos(from, to);
#ifdef ZOIDS_PORT64
        if (!port_title_ui) /* the interface draws the guides (farm.rml) */
#endif
            jobjDispAll(to);
    }
    if (menutitleguide[4] != -1) {
        kind = 1;
        from = GetChild(((MenuArchive *)menu_saveloadp)->joints[kind], (count = menutitleguide[4], 0), 2, -1, -1, -1);
        if (menutitleguide[5] != -1) {
            if (menutitleguide[6] == -1)
                to = GetChild(((MenuArchive *)menu_saveloadp)->joints[kind], 0, 1, 0, -1, -1);
            else
                to = GetChild(((MenuArchive *)menu_saveloadp)->joints[kind], 0, 1, 1, -1, -1);
            if (to != NULL && from != NULL) {
                jobjCopyPos(from, to);
#ifdef ZOIDS_PORT64
                if (!port_title_ui) /* the interface draws the guides (farm.rml) */
#endif
                    jobjDispAll(to);
            }
        }
    }
    for (i = 1; i < 7; i++) {
        guide = menutitleguide[i];
        if (guide != -1) {
            kind = 1;
            if (i <= 3)
                from = GetChild(((MenuArchive *)menu_saveloadp)->joints[kind], 0, 0, i + 1, -1, -1);
            else
                from = GetChild(((MenuArchive *)menu_saveloadp)->joints[kind], 0, 1, i - 2, -1, -1);
            to = GetChild(((MenuArchive *)menu_saveloadp)->joints[kind], 0, 4, guide, -1, -1);
            if (from != NULL && to != NULL) {
                jobjCopyPos(from, to);
#ifdef ZOIDS_PORT64
                if (!port_title_ui) /* the interface draws the guides (farm.rml) */
#endif
                    HSD_JObjDispAll(to, 0, 7, 0);
            }
        }
    }
}
#undef lit_2841
#define lit_2841 "menu_saveloadp 1-0 %d\n"

void menu_sDispSaveLoadDataWindow(void)
{
    s16 unused0 = 5;
    s32 unused1 = 0;
    s32 unused2 = 0;
    s32 unused3 = 0;
    s32 i = 0;
    s16 model = 5;
    s32 done = 0;

    if (menusaveloadDataSelect == 0)
        return;
    if (menusaveloadDatamainanm.state == 0)
        return;
    if (menusaveloadDatamainanm.state == 1) {
        SetAnimArc2((MenuArchive *)menu_saveloadp, model, menusaveloadDatamainanm.anim);
        menusaveloadDatamainanm.state = 2;
    }
    if (menusaveloadDatamainanm.state == 2 && (done = jobjAnim(((MenuArchive *)menu_saveloadp)->joints[model])) != 0) {
        menusaveloadDatamainanm.state = 3;
        switch (menusaveloadDatamainanm.anim) {
        case 0:
            menusaveloadDatamainanm.anim = 1;
            menusaveloadDatamainanm.state = 2;
            break;
        case 2:
            menusaveloadDatamainanm.state = 0;
            return;
        case 1:
        default:
            menusaveloadDatamainanm.state = 2;
            break;
        }
        SetAnimArc2((MenuArchive *)menu_saveloadp, model, menusaveloadDatamainanm.anim);
        jobjAnim(((MenuArchive *)menu_saveloadp)->joints[model]);
    }
#ifdef ZOIDS_PORT64
    const bool native_slot_bar = !PORT_IS_VS3 && port_dbg_int("native_text");
    if (port_title_ui) { /* the interface draws the SLOT bar (saveload.rml); collect it */
        port_sl.on = 1; /* the window is up this frame */
        port_sl.battle_badges = !PORT_IS_VS3 && GameMode.game_type == 1;
        port_sl.mission_slots = !PORT_IS_VS3 && GameMode.game_type == 4;
        port_sl.slot_letter = menusaveloadslot; /* 0 = SLOT A, 1 = SLOT B */
        port_sl.bar_ok = !native_slot_bar && port_joint_screen(((MenuArchive *)menu_saveloadp)->joints[5],
                                           ((MenuArchive *)menu_saveloadp)->cobj,
                                           &port_sl.bar_x, &port_sl.bar_y);
    }
    if (!port_title_ui || native_slot_bar)
#endif
    {
        jobjDisp(GetChild(((MenuArchive *)menu_saveloadp)->joints[model], 0, -1, -1, -1, -1));
        jobjDisp(GetChild(((MenuArchive *)menu_saveloadp)->joints[model], 0, 0, -1, -1, -1));
        jobjDisp(GetChild(((MenuArchive *)menu_saveloadp)->joints[model], 0, 0, menusaveloadslot, -1, -1));
        jobjDispAll(GetChild(((MenuArchive *)menu_saveloadp)->joints[model], 0, 1, -1, -1, -1));
    }
    if (GameMode.game_type == 1)
        model = 7;
    else if (GameMode.game_type == 4)
        model = 6;
    if (menusaveloadDatamainanm.anim != 1)
        return;
    if (menusaveloadDataNoanm.state == 0)
        return;
    if (menusaveloadDataNoanm.state == 1) {
        SetAnimArc2((MenuArchive *)menu_saveloadp, model, menusaveloadDataNoanm.anim);
        menusaveloadDataNoanm.state = 2;
    }
    if (menusaveloadDataNoanm.state == 2 && (done = jobjAnim(((MenuArchive *)menu_saveloadp)->joints[model])) != 0) {
        menusaveloadDataNoanm.state = 3;
        switch (menusaveloadDataNoanm.anim) {
        case 0:
            menusaveloadDataNoanm.anim = 1;
            menusaveloadDataNoanm.state = 2;
            break;
        case 2:
            menusaveloadDataNoanm.state = 0;
            return;
        case 1:
        default:
            menusaveloadDataNoanm.state = 2;
            break;
        }
        SetAnimArc2((MenuArchive *)menu_saveloadp, model, menusaveloadDataNoanm.anim);
        jobjAnim(((MenuArchive *)menu_saveloadp)->joints[model]);
    }
    // Mission's archive model includes its own labels, art and glyph positions.
    BL_MENU_CAMERA(GameMode.game_type == 4 ? "saveload.mission_slots" : "saveload.slot");
    for (i = 0; i < 4; i++)
        menu_sDispSaveLoadDataNo(i + menuSLPos[2], i);
}

void menu_sDispSaveLoadDataNo(s16 no, s16 slot)
{
    s16 five = 5;
    s16 hour = 0;
    s16 model = GameMode.game_type + 6;
    s16 minute = 0;
    s16 second = 0;
    s32 money = 0;
    s32 year = 0;
    HSD_JObj *j1 = 0;
    HSD_JObj *j2 = 0;
    s32 u0 = 0;
    s32 u1 = 0;
    char buf[80];

    (void)j2;
    (void)j2;
    (void)j2;
    (void)j2;
    (void)j2;
    (void)j2;

    if (GameMode.game_type == 4)
        model = 6;
    else if (GameMode.game_type == 1)
        model = 7;
    j1 = GetChild(((MenuArchive *)menu_saveloadp)->joints[five], 0, 1, slot, -1, -1);
    j2 = GetChild(((MenuArchive *)menu_saveloadp)->joints[model], 0, -1, -1, -1, -1);
    jobjCopyPos(j1, j2);
#ifdef ZOIDS_PORT64
    const bool draw_slot_art = !port_title_ui || port_sl.mission_slots;
    if (port_title_ui) { /* the interface draws the slot frame (saveload.rml); collect it */
        struct PortSaveSlot *s = &port_sl.s[slot];
        port_joint_screen(j2, ((MenuArchive *)menu_saveloadp)->cobj, &s->x, &s->y);
        s->no = no + 1; /* the data number, 1-based */
        s->has_data = menu_SlotDataOn[no] == 1;
        s->selected = menuSLPos[0] == slot;
        if (slot + 1 > port_sl.n)
            port_sl.n = slot + 1;
    }
    if (draw_slot_art)
#endif
    {
        jobjDisp(GetChild(((MenuArchive *)menu_saveloadp)->joints[model], 0, -1, -1, -1, -1));
        jobjDisp(GetChild(((MenuArchive *)menu_saveloadp)->joints[model], 0, 0, -1, -1, -1));
        jobjDisp(GetChild(((MenuArchive *)menu_saveloadp)->joints[model], 0, 0, no, -1, -1));
    }
    if (menu_SlotDataOn[no] == 1) {
#ifdef ZOIDS_PORT64
        if (draw_slot_art)
#endif
        {
            jobjDispAll(GetChild(((MenuArchive *)menu_saveloadp)->joints[model], 0, 1, -1, -1, -1));
            jobjDispAll(GetChild(((MenuArchive *)menu_saveloadp)->joints[model], 0, 2, -1, -1, -1));
            jobjDispAll(GetChild(((MenuArchive *)menu_saveloadp)->joints[model], 0, 3, -1, -1, -1));
        }
        if (GameMode.game_type == 4) {
            year = IveSave[no + 5].save_year % 100;
            sprintf(buf, "%02d/%02d/%02d", year, IveSave[no + 5].save_month + 1, IveSave[no + 5].save_day);
            putAscJobjLR(GetChild(((MenuArchive *)menu_saveloadp)->joints[model], 0, 2, 0, -1, -1), 4, buf, 0);
            hour = IveSave[no + 5].play_time / 3600;
            if (hour > 99)
                hour = 99;
            minute = IveSave[no + 5].play_time / 60 % 60;
            if (minute > 60)
                minute = 60;
            second = (u32)IveSave[no + 5].play_time % 60;
            if (second > 60)
                second = 60;
            sprintf(buf, "%02d", hour);
            putAscJobjLR(GetChild(((MenuArchive *)menu_saveloadp)->joints[model], 0, 3, 0, -1, -1), 4, buf, 0);
            sprintf(buf, "%02d", minute);
            putAscJobjLR(GetChild(((MenuArchive *)menu_saveloadp)->joints[model], 0, 3, 1, -1, -1), 4, buf, 0);
            sprintf(buf, "%02d", second);
            putAscJobjLR(GetChild(((MenuArchive *)menu_saveloadp)->joints[model], 0, 3, 2, -1, -1), 4, buf, 0);
            j1 = GetChild(((MenuArchive *)menu_saveloadp)->joints[6], 0, 4,
#ifdef ZOIDS_PORT64
                          PORT_IS_VS3 ? 0 : -1,
#else
                          -1,
#endif
                          -1, -1);
            j2 = GetChild(((MenuArchive *)menu_saveloadp)->joints[8], 0,
#ifdef ZOIDS_PORT64
                          PORT_IS_VS3 ? (s8)IveSave[no + 5].system_flags[0x15] :
#endif
                          (s8)IveSave[no + 5].country - 1, -1, -1, -1);
            jobjCopyPos(j1, j2);
            jobjDispAll(j2);
            j1 = GetChild(((MenuArchive *)menu_saveloadp)->joints[6], 0, 5, -1, -1, -1);
            j2 = GetChild(((MenuArchive *)menu_saveloadp)->joints[9], 0, -1, -1, -1, -1);
            jobjCopyPos(j1, j2);
            sMakeMatrix(j2);
            sprintf(buf, "%s", (char *)stagename_mis[IveSave[no + 5].stage]);
            putAscJobjLR(GetChild(((MenuArchive *)menu_saveloadp)->joints[9], 0, 0, 0, -1, -1), 4, buf, 0);
            jobjDisp(GetChild(((MenuArchive *)menu_saveloadp)->joints[9], 0, 0, 1, 0, -1));
            jobjDisp(GetChild(((MenuArchive *)menu_saveloadp)->joints[9], 0, 0, -1, -1, -1));
        } else {
            year = IveSave[no + 5].save_year % 100;
            sprintf(buf, "%02d/%02d/%02d", year, IveSave[no + 5].save_month + 1, IveSave[no + 5].save_day);
            putAscJobjLR(GetChild(((MenuArchive *)menu_saveloadp)->joints[model], 0, 2, 0, -1, -1), 4, buf, 0);
            hour = IveSave[no + 5].play_time / 3600;
            if (hour > 99)
                hour = 99;
            minute = IveSave[no + 5].play_time / 60 % 60;
            if (minute > 60)
                minute = 60;
            second = (u32)IveSave[no + 5].play_time % 60;
            if (second > 60)
                second = 60;
            sprintf(buf, "%02d", hour);
            putAscJobjLR(GetChild(((MenuArchive *)menu_saveloadp)->joints[model], 0, 3, 0, -1, -1), 4, buf, 0);
            sprintf(buf, "%02d", minute);
            putAscJobjLR(GetChild(((MenuArchive *)menu_saveloadp)->joints[model], 0, 3, 1, -1, -1), 4, buf, 0);
            sprintf(buf, "%02d", second);
            putAscJobjLR(GetChild(((MenuArchive *)menu_saveloadp)->joints[model], 0, 3, 2, -1, -1), 4, buf, 0);
            money = IveSave[no + 5].money;
            if (money > 9999999)
                money = 9999999;
            sprintf(buf, "%-7d ", money);
            putAscJobjLR(GetChild(((MenuArchive *)menu_saveloadp)->joints[model], 0, 6, -1, -1, -1), 4, buf, 0);
            sprintf(buf, "%02d", IveSave[no + 5].owned_zoid_count);
            putAscJobjLR(GetChild(((MenuArchive *)menu_saveloadp)->joints[model], 0, 5, -1, -1, -1), 4, buf, 0);
            sprintf(buf, "%s", Tea_persondat[IveSave[no + 5].field_1600].name);
            putAscJobjLR(GetChild(((MenuArchive *)menu_saveloadp)->joints[model], 0, 8, 0, -1, -1), 1, buf, 0);
            if ((s32)IveSave[no + 5].single_team == 1) {
                (void)menuSLPos[0];
                sprintf(buf, "%s", Tea_persondat[IveSave[no + 5].field_1602].name);
                putAscJobjLR(GetChild(((MenuArchive *)menu_saveloadp)->joints[model], 0, 8, 1, -1, -1), 1, buf, 0);
            }
#ifdef ZOIDS_PORT64
            if (PORT_IS_VS3) {
                j1 = GetChild(((MenuArchive *)menu_saveloadp)->joints[7], 0, 4, 0, -1, -1);
                j2 = GetChild(((MenuArchive *)menu_saveloadp)->joints[8], 0,
                              (s8)IveSave[no + 5].system_flags[0x15], -1, -1, -1);
                jobjCopyPos(j1, j2);
                jobjDispAll(j2);
            }
#endif
            j1 = GetChild(((MenuArchive *)menu_saveloadp)->joints[7], 0, 4, -1, -1, -1);
            j2 = GetChild(((MenuArchive *)menu_saveloadp)->joints[13], 0, -1, -1, -1, -1);
            jobjCopyPos(j1, j2);
            sMakeMatrix(j2);
            jobjDisp(GetChild(((MenuArchive *)menu_saveloadp)->joints[13], 0, 0, -1, -1, -1));
            if (IveSave[no + 5].field_1C87 == 1)
                j2 = GetChild(((MenuArchive *)menu_saveloadp)->joints[13], 0, 0, 1, 0, -1);
            else
                j2 = GetChild(((MenuArchive *)menu_saveloadp)->joints[13], 0, 0, 1, 1, -1);
            jobjDisp(j2);
            sprintf(buf, "%02d", IveSave[no + 5].stage + 1);
            putAscJobjLR(GetChild(((MenuArchive *)menu_saveloadp)->joints[13], 0, 0, 0, -1, -1), 4, buf, 0);
        }
    } else {
        if (GameMode.game_type == 4)
            putAscJobj(GetChild(((MenuArchive *)menu_saveloadp)->joints[model], 0, 6, -1, -1, -1), 1, " NO DATA");
        else
            putAscJobj(GetChild(((MenuArchive *)menu_saveloadp)->joints[model], 0, 7, -1, -1, -1), 1, " NO DATA");
    }
    if (menuSLPos[0] != slot) {
        j1 = GetChild(((MenuArchive *)menu_saveloadp)->joints[model], 0, -1, -1, -1, -1);
        j2 = GetChild(((MenuArchive *)menu_saveloadp)->joints[12], 0, -1, -1, -1, -1);
        jobjCopyPos(j1, j2);
#ifdef ZOIDS_PORT64
        if (draw_slot_art)
#endif
            jobjDispAll(j2);
    }
}
#undef lit_2917
#define lit_2917 "%02d/%02d/%02d"
#undef lit_2918
#define lit_2918 "%02d"
#undef lit_2919
#define lit_2919 "%s"
#undef lit_2920
#define lit_2920 "%-7d "
#undef lit_2921
#define lit_2921 " NO DATA"

void ttlMenuPurgeSaveLoad(void)
{
    if (menu_saveloadbgp != NULL) {
        PurgeArc2(menu_saveloadbgp);
        menu_saveloadbgp = NULL;
    }
    if (menu_saveloadp != NULL) {
        PurgeArc2(menu_saveloadp);
        menu_saveloadp = NULL;
    }
    HSD_VIWaitEFBFlush();
}

void ttlMenuLoadSaveLoad(void)
{
    ttlMenuPurgeSaveLoad();
    menu_saveloadp = LoadArc2("menu/saveload/saveload.dat");
    menu_saveloadbgp = LoadArc2("menu/saveload/bgtitle.dat");
}
#undef lit_2948
#define lit_2948 "menu/saveload/saveload.dat"
#undef lit_2949
#define lit_2949 "menu/saveload/bgtitle.dat"

void ttlMenuSaveDataSetFileName(s16 a, s16 b)
{
    s16 a_copy = a;
    s16 b_copy = b;
    s16 unused = 0;
    s16 slot = menusaveloadslot;

    strcpy(menusaveloadfilename, MC_FILENAME_MSG);
    strcpy(menusaveloadcommentname, "\x83v\x83\x8c\x83" "C\x83" "f\x81[\x83^\x81@\x81@                                 ");
}
#undef lit_3204
#define lit_3204 "\x83v\x83\x8c\x83" "C\x83" "f\x81[\x83^\x81@\x81@                                 "
#pragma force_active on
static const char lit_3224[37] = "MemSecurableSystemAreaCreate Ok %d \n";
static const char lit_3225[31] = "MemSecurableDataCreate Ok %d \n";
static const u32 lit_3226[5] = {
    0xFFFFFFFE, 0x00000000, 0x00000000, 0x00010001, 0x00010001, 
};
static const u32 lit_3227[5] = {
    0x00000000, 0x00000001, 0x00020003, 0x00000001, 0x00020003, 
};
static const u32 lit_3228[5] = {
    0xFFFFFFFE, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 
};
static const char lit_3261[54] = "MemExistData USE:%d KeepBlk:%d %d\x83Z\x83N\x83^ \x8b\xf3\x82\xab[%d]DIR \n";
#pragma force_active off

s32 ttlMenuSaveLoadexistenceData0(s32 mode)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return ttlMenuSaveLoadexistenceData0_vs3(mode);
#endif
    s16 unused0 = 0;
    s16 unused1 = 0;
    s16 file_a[10] = { -1, -2, 0, 0, 0, 0, 1, 1, 1, 1 };
    s16 file_b[10] = { 0, 0, 0, 1, 2, 3, 0, 1, 2, 3 };
    s16 file_c[10] = { -1, -2, 0, 0, 0, 0, 0, 0, 0, 0 };
    s32 mode_copy = mode;
    s16 index = 0;
    s16 used = 0;
    s32 ok = 0;
    s16 slot = menusaveloadslot;

    MemCardKeepBlock = 10;
    ZoidFileBroken = 0;
    ttlMenuSaveDataSetFileName(file_a[index], file_b[index]);
    strcpy(menusaveloadfilename, MC_FILENAME_MSG);
    if (TEA_mcFileMountExist(menusaveloadslot, menusaveloadfilename) == 1 && TEA_mcLoadFile0(menusaveloadslot, 1, -1) != 0) {
        ok = 1;
        configGet();
    }
    if (ok == 1)
        return 1;
    MemCardKeepBlock = 10;
    OSReport(lit_3261, used, MemCardKeepBlock, MemCardFreeSize, MemCardFreeDir);
    if (MemCardFreeSize < MemCardKeepBlock * 0x2000) {
        TEA_mcMsg(slot, 0x46D);
        TEA_mcMsg(slot, 0x46E);
        return 0;
    }
    CARDFreeBlocks(slot, 0, &MemCardFreeDir);
    if (MemCardFreeDir < 1) {
        TEA_mcMsg(slot, 0x46D);
        TEA_mcMsg(slot, 0x46E);
        return 0;
    }
    ttlMenuSaveDataSetFileName(file_a[index], file_b[index]);
    strcpy(menusaveloadfilename, MC_FILENAME_MSG);
    if (TEA_mcSaveFile0(slot, 1, -1) == 0) {
        ZoidFileBroken = 1;
        return 0;
    }
    return 1;
}
#pragma force_active on
static const u32 lit_3278[5] = {
    0xFFFFFFFE, 0x00000000, 0x00000000, 0x00010001, 0x00010001, 
};
static const u32 lit_3279[5] = {
    0x00000000, 0x00000001, 0x00020003, 0x00000001, 0x00020003, 
};
static const u32 lit_3280[5] = {
    0xFFFFFFFE, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 
};
static const char lit_3301[34] = "MemExistData USE:%d \x8b\xf3\x82\xab[%d]DIR \n";
static const u32 lit_3302[5] = {
    0xFFFFFFFE, 0x00000000, 0x00000000, 0x00010001, 0x00010001, 
};
static const u32 lit_3303[5] = {
    0x00000000, 0x00000001, 0x00020003, 0x00000001, 0x00020003, 
};
static const u32 lit_3304[5] = {
    0xFFFFFFFE, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 
};
static const u32 lit_3332[5] = {
    0xFFFFFFFE, 0x00000000, 0x00000000, 0x00010001, 0x00010001, 
};
static const u32 lit_3333[5] = {
    0x00000000, 0x00000001, 0x00020003, 0x00000001, 0x00020003, 
};
static const u32 lit_3334[5] = {
    0xFFFFFFFE, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 
};
#pragma force_active off

s32 ttlMenuSaveLoadexistenceDataStartNew0(void)
{
    s16 unused0 = 0;
    s16 unused1 = 0;
    s16 file_a[10] = { -1, -2, 0, 0, 0, 0, 1, 1, 1, 1 };
    s16 file_b[10] = { 0, 0, 0, 1, 2, 3, 0, 1, 2, 3 };
    s16 file_c[10] = { -1, -2, 0, 0, 0, 0, 0, 0, 0, 0 };
    s16 index = 0;
    s16 a = 0;
    s16 b = 0;
    s16 c = 0;
    s32 ok = 0;
    s16 slot;

    a = 0;
    b = 0;
    slot = menusaveloadslot;
    c = 0;
    MemCardKeepBlock = 10;
    ttlMenuSaveDataSetFileName(file_a[index], file_b[index]);
    strcpy(menusaveloadfilename, MC_FILENAME_MSG);
    if (TEA_mcFileMountExist(slot, menusaveloadfilename) == 1) {
        if (TEA_mcLoadFile0(slot, 1, -1) != 0) {
            configGet();
            ok = 1;
        } else {
            ZoidFileBroken = 1;
            ok = 0;
        }
    } else {
        ZoidFileBroken = 0;
    }
    if (ok == 0)
        return 0;
    return 1;
}
#pragma force_active on
static const u32 lit_3374[5] = {
    0xFFFFFFFE, 0x00000000, 0x00000000, 0x00010001, 0x00010001, 
};
static const u32 lit_3375[5] = {
    0x00000000, 0x00000001, 0x00020003, 0x00000001, 0x00020003, 
};
static const u32 lit_3376[5] = {
    0xFFFFFFFE, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 
};
#pragma force_active off
s32 ttlMenuSystemMemCardSave(void)
{
#ifdef PORT_GAME_API
    if (port_mod_save_protected()) {
        port_mod_notify_save_skipped();
        flag_saveok = 1;
        return 1;
    }
#endif
    s16 unused0 = 0;
    s16 unused1 = 0;
    s16 file_a[10] = { -1, -2, 0, 0, 0, 0, 1, 1, 1, 1 };
    s16 file_b[10] = { 0, 0, 0, 1, 2, 3, 0, 1, 2, 3 };
    s16 file_c[10] = { -1, -2, 0, 0, 0, 0, 0, 0, 0, 0 };
    s16 index = 0;
    s16 dead = 0;
    s16 slot = menusaveloadslot;

    dead = 0;
    MemCardKeepBlock = 10;
    flag_saveok = 0;
    ttlMenuSaveDataSetFileName(file_a[index], file_b[index]);
    puts("1144 Save\x92\x86");
    TEA_mcMsgDisp(slot, 0x478);
    strcpy(menusaveloadfilename, MC_FILENAME_MSG);
    if (TEA_mcSaveFile0(slot, 1, -1) != 0) {
        puts(" 85 Save\x82\xaa\x8fI\x97\xb9\x82\xb5\x82\xdc\x82\xb5\x82\xbd");
        TEA_mcMsg(slot, 0x55);
        flag_saveok = 1;
        return 1;
    }
    puts("1079 Save\x82\xc9\x8e\xb8\x94s\x82\xb5\x82\xdc\x82\xb5\x82\xbd");
    TEA_mcMsg(slot, 0x437);
    flag_saveok = 0;
    return 0;
}
#ifdef ZOIDS_PORT64
// VS III: save without the result message.
s32 ttlMenuSystemMemCardSaveNoMSg(void)
{
#ifdef PORT_GAME_API
    if (port_mod_save_protected()) {
        port_mod_notify_save_skipped();
        flag_saveok = 1;
        return 1;
    }
#endif
    s16 unused0 = 0;
    s16 unused1 = 0;
    s16 file_a[10] = { -1, -2, 0, 0, 0, 0, 1, 1, 1, 1 };
    s16 file_b[10] = { 0, 0, 0, 1, 2, 3, 0, 1, 2, 3 };
    s16 file_c[10] = { -1, -2, 0, 0, 0, 0, 0, 0, 0, 0 };
    s16 index = 0;
    s16 dead = 0;
    s16 slot = menusaveloadslot;

    dead = 0;
    MemCardKeepBlock = 10;
    flag_saveok = 0;
    ttlMenuSaveDataSetFileName(file_a[index], file_b[index]);
    // Config has no result dialog to dismiss a persistent memory-card overlay.
    strcpy(menusaveloadfilename, MC_FILENAME_MSG);
    if (TEA_mcSaveFile0(slot, 1, -1) != 0) {
        flag_saveok = 1;
        return 1;
    }
    TEA_mcMsgNoChkSlot(slot, 0x437);
    flag_saveok = 0;
    return 0;
}
#endif
#undef lit_3458
#define lit_3458 "1144 Save\x92\x86"
#undef lit_3459
#define lit_3459 " 85 Save\x82\xaa\x8fI\x97\xb9\x82\xb5\x82\xdc\x82\xb5\x82\xbd"
#undef lit_3460
#define lit_3460 "1079 Save\x82\xc9\x8e\xb8\x94s\x82\xb5\x82\xdc\x82\xb5\x82\xbd"
#pragma force_active on
static const u32 lit_3461[5] = {
    0xFFFFFFFE, 0x00000000, 0x00000000, 0x00010001, 0x00010001, 
};
static const u32 lit_3462[5] = {
    0x00000000, 0x00000001, 0x00020003, 0x00000001, 0x00020003, 
};
static const u32 lit_3463[5] = {
    0xFFFFFFFE, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 
};
#pragma force_active off

s32 TeaMemCardChk(void)
{
    s32 result = 0;
    s32 slot = menusaveloadslot;

    ttlMenuLoadYesNo();
    ttlMenuSaveDataSetFileName(-1, 0);
retry:
    menu_SlotOn[slot] = TEA_mcChkSlot(slot);
    if (menu_SlotOn[slot] == 0) {
        TEA_mcMsgNoChkSlot(slot, 0x47C);
        return 0;
    }
    if (MemCardStatus[slot] == -2) {
        TEA_mcMsgNoChkSlot(slot, 0x472);
        return 0;
    }
    OSReport(lit_2470);
    if (TEA_mcChkSector(slot) == 0) {
        TEA_mcMsgNoChkSlot(slot, 0x47F);
        return 0;
    }
    OSReport(lit_2480);
    if (TEA_mcChkRest(slot) == 0) {
        clrYesNoMsg();
        if (TEA_mcMsgYesNo(slot, 0x476) != 0) {
            clrYesNoMsg();
            if (TEA_mcChkSlot(slot) == 0)
                goto retry;
            clrYesNoMsg();
            TEA_mcMsgDisp(slot, 0x478);
            result = TEA_mcFormat(slot);
            if (MemCardError == 1) {
                clrYesNoMsg();
                TEA_mcMsgNoChkSlot(slot, 0x474);
                clrYesNoMsg();
                return 0;
            }
        } else {
            clrYesNoMsg();
            return 0;
        }
    }
    clrYesNoMsg();
    if (TEA_mcChkSlot(slot) == 0)
        goto retry;
    if (TEA_mcChkEncoding(slot) == 0) {
        clrYesNoMsg();
        if (TEA_mcMsgYesNo(slot, 0x476) != 0) {
            clrYesNoMsg();
            if (TEA_mcChkSlot(slot) == 0)
                goto retry;
            clrYesNoMsg();
            TEA_mcMsgDisp(slot, 0x478);
            TEA_mcFormat(slot);
            clrYesNoMsg();
            if (MemCardError == 1) {
                TEA_mcMsgNoChkSlot(slot, 0x474);
                clrYesNoMsg();
                return 0;
            }
        } else {
            clrYesNoMsg();
            return 0;
        }
    }
    clrYesNoMsg();
    if (TEA_mcChkSlot(slot) == 0)
        goto retry;
    clrYesNoMsg();
    return 1;
}

}
