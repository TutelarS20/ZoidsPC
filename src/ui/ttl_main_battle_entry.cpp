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

#define ZF(z, T, off) (*(T *)((u8 *)(z) + (off)))

void menu_sDispBattleEntryPersonPartnerZoidPic(void)
{
    s32 x0 = 0;
    s32 x1 = 0;
    s32 x2 = 0;
    s32 x3 = 0;
    s16 x4 = 0;
    s32 x5 = 5;
    s32 x6 = 2;
    s16 p = 0;
    s16 b = 0;

    b = 0;
    jobjDispAll(GetChild(((MenuArchive *)menu1p)->joints[6], 0, b, 9, -1, -1));
    jobjDisp(GetChild(((MenuArchive *)menu1p)->joints[6], 0, b, -1, -1, -1));
    p = IveSave[0].field_1600;
    if (p != -1) {
        ttljobjcopyposdispall(GetChild(((MenuArchive *)menu1p)->joints[6], 0, b, -1, -1, -1), GetChild(menu_personp[p] != 0 ? ((MenuArchive *)menu_personp[p])->joints[0] : 0, 0, 0, -1, -1, -1));
    }
    ttljobjcopyposdispall(GetChild(((MenuArchive *)menu1p)->joints[6], 0, 0, 2, -1, -1), GetChild(((MenuArchive *)menu_zoidp[IveSave[0].field_15F4])->joints[0], 0, 0, -1, -1, -1));
    if ((u8)menuZoidBattleModeSingleTeam == 1) {
        b = 1;
        jobjDispAll(GetChild(((MenuArchive *)menu1p)->joints[6], 0, b, 9, -1, -1));
        jobjDispAll(GetChild(((MenuArchive *)menu1p)->joints[6], 0, b, -1, -1, -1));
        p = IveSave[0].field_1602;
        if (p != -1) {
            ttljobjcopyposdispall(GetChild(((MenuArchive *)menu1p)->joints[6], 0, b, -1, -1, -1), GetChild(menu_personp[p] != 0 ? ((MenuArchive *)menu_personp[p])->joints[0] : 0, 0, 0, -1, -1, -1));
        }
        ttljobjcopyposdispall(GetChild(((MenuArchive *)menu1p)->joints[6], 0, 1, 2, -1, -1), GetChild(((MenuArchive *)menu_zoidp[IveSave[0].field_15FA])->joints[0], 0, 0, -1, -1, -1));
    }
}

void menu_sDispBattleEntryPersonPartner(void)
{
    s32 dead1 = 0;
    s32 dead2 = 0;
    s16 i = 0;
    s32 anm = 0;
    s32 flag = 0;
    s32 joint = 5;
    s32 idx = 2;
    u8 tbl[12] = {0, 1, 4, 1, 2, 3, 3, 0, 0, 0, 0, 0};

    for (i = 0; i < 7; i++) {
        idx = i;
        if (menufarmanm[idx] == 7) {
            menumodeanm[idx] = 0;
            menufarmanmold[idx] = menufarmanm[idx];
        }
        if (menufarmanm[idx] != menufarmanmold[idx]) {
            menumodeanm[idx] = 1;
            menufarmanmold[idx] = menufarmanm[idx];
        }
        if (menumodeanm[idx] == 3 && menufarmanm[idx] == 0) {
            menufarmanm[idx] = 1;
        }
        if (menumodeanm[idx] == 3 && menufarmanm[idx] == 1) {
            menumodeanm[idx] = 1;
        }
        if (menumodeanm[idx] == 3 && menufarmanm[idx] == 3) {
            menumodeanm[idx] = 3;
        }
        if (menumodeanm[idx] == 3 && menufarmanm[idx] == 4) {
            menumodeanm[idx] = 4;
        }
        if (menumodeanm[idx] == 3 && menufarmanm[idx] == 5) {
            menumodeanm[idx] = 5;
        }
        if (menumodeanm[idx] == 1) {
            menumodeanm[idx] = 2;
            sSetAnim1(menu1p, joint, GetChild(((MenuArchive *)menu1p)->joints[joint], 0, idx, -1, -1, -1), tbl[menufarmanm[idx]]);
        }
    }
    anm = 0;
    flag = 0;
    for (i = 0; i < 7; i++) {
        idx = i;
        if (menumodeanm[idx] == 2) {
            if (flag == 0) {
                anm = jobjAnim(((MenuArchive *)menu1p)->joints[joint]);
                flag = 1;
            }
            if (anm != 0) {
                menumodeanm[idx] = 3;
                menuanmend = 1;
            }
        }
    }
    if (menumodeanm[idx] == 3) {
        i = i;
    } else {
    }
    for (i = 0; i < 3; i++) {
        idx = i;
#ifdef ZOIDS_PORT64
        if (port_title_ui)
            continue;
#endif
        if (menufarmanm[idx] != 7) {
            jobjDispAll(GetChild(((MenuArchive *)menu1p)->joints[joint], 0, idx, -1, -1, -1));
        }
    }
}
#pragma force_active on
static const char lit_3718[25] = "person=%d pos=%d BOOL%d\n";
#pragma force_active off

void menu_sDispBattleEntryPersonZoidStatus(void)
{
    s32 u1 = 0;
    s32 u2 = 0;
    s32 u3 = 2;
    s32 u4 = 0;
    char text[20];
    s32 kind = 6;
    s32 side = 0;

    jobjDispAll(GetChild(((MenuArchive *)menu1p)->joints[kind], 0, 0, 0, -1, -1));
    if (menuZoidBattleStage == -1 || (u8)menuZoidBattleModeSingleTeam == 1) {
        side = 1;
        jobjDispAll(GetChild(((MenuArchive *)menu1p)->joints[kind], 0, side, 0, -1, -1));
    }
    side = 0;
    putAscJobj(GetChild(((MenuArchive *)menu1p)->joints[kind], 0, side, 0, 0, -1), 0, Tea_persondat[IveSave[0].field_1600].name);
    jobjDispAll(GetChild(((MenuArchive *)menu1p)->joints[kind], 0, side, 6, -1, -1));
    sprintf(text, "%04d", *(s16 *)((u8 *)&Tea_persondat[IveSave[0].field_1600] + 0x22));
    putAscJobj(GetChild(((MenuArchive *)menu1p)->joints[kind], 0, side, 6, 0, -1), 2, text);
    jobjDispAll(GetChild(((MenuArchive *)menu1p)->joints[kind], 0, side, 7, -1, -1));
    sprintf(text, "%04d", *(s16 *)((u8 *)&Tea_persondat[IveSave[0].field_1600] + 0x20));
    putAscJobj(GetChild(((MenuArchive *)menu1p)->joints[kind], 0, side, 7, 0, -1), 2, text);
    jobjDispAll(GetChild(((MenuArchive *)menu1p)->joints[kind], 0, side, 8, -1, -1));
    sprintf(text, "%04d", *(s16 *)((u8 *)&Tea_persondat[IveSave[0].field_1600] + 0x24));
    putAscJobj(GetChild(((MenuArchive *)menu1p)->joints[kind], 0, side, 8, 0, -1), 2, text);
    if ((u8)menuZoidBattleModeSingleTeam == 1) {
        side = 1;
        putAscJobj(GetChild(((MenuArchive *)menu1p)->joints[kind], 0, side, 0, 0, -1), 0, Tea_persondat[IveSave[0].field_1602].name);
        jobjDispAll(GetChild(((MenuArchive *)menu1p)->joints[kind], 0, side, 6, -1, -1));
        sprintf(text, "%04d", *(s16 *)((u8 *)&Tea_persondat[IveSave[0].field_1602] + 0x22));
        putAscJobj(GetChild(((MenuArchive *)menu1p)->joints[kind], 0, side, 6, 0, -1), 2, text);
        jobjDispAll(GetChild(((MenuArchive *)menu1p)->joints[kind], 0, side, 7, -1, -1));
        sprintf(text, "%04d", *(s16 *)((u8 *)&Tea_persondat[IveSave[0].field_1602] + 0x20));
        putAscJobj(GetChild(((MenuArchive *)menu1p)->joints[kind], 0, side, 7, 0, -1), 2, text);
        jobjDispAll(GetChild(((MenuArchive *)menu1p)->joints[kind], 0, side, 8, -1, -1));
        sprintf(text, "%04d", *(s16 *)((u8 *)&Tea_persondat[IveSave[0].field_1602] + 0x24));
        putAscJobj(GetChild(((MenuArchive *)menu1p)->joints[kind], 0, side, 8, 0, -1), 2, text);
    }
    side = 0;
    if (IveSave[0].field_15F4 != -1) {
        putAscJobj(GetChild(((MenuArchive *)menu1p)->joints[kind], 0, side, 0, 1, -1), 0, Tea_zoiddat[IveSave[0].field_15F4].name);
    }
    if ((u8)menuZoidBattleModeSingleTeam == 1) {
        side = 1;
        if (IveSave[0].field_15FA != -1) {
            putAscJobj(GetChild(((MenuArchive *)menu1p)->joints[kind], 0, side, 0, 1, -1), 0, Tea_zoiddat[IveSave[0].field_15FA].name);
        }
    }
    if (IveSave[0].field_15F4 >= 0) {
        zdCalcFarm(Zoid, 0, IveSave[0].zoid_slot, -1);
        menu_sDispBattleEntryZoidStatusKind(0, 0, *(s16 *)((u8 *)&Tea_zoiddat[IveSave[0].field_15F4] + 0x66));
        menu_sDispBattleEntryZoidStatusKind(0, 1, ZF(&((ZoidStateV2 *)Zoid)[0], s32, ZS_1DE4));
        menu_sDispBattleEntryZoidStatusKind(0, 2, ZF(&((ZoidStateV2 *)Zoid)[0], s32, ZS_1DE8));
    }
    if ((u8)menuZoidBattleModeSingleTeam == 1 && IveSave[0].field_15FA != -1) {
        zdCalcFarm((ZoidState *)&((ZoidStateV2 *)Zoid)[1], 0, IveSave[0].partner_slot, -1);
        menu_sDispBattleEntryZoidStatusKind(1, 0, *(s16 *)((u8 *)&Tea_zoiddat[IveSave[0].field_15FA] + 0x66));
        menu_sDispBattleEntryZoidStatusKind(1, 1, ZF(&((ZoidStateV2 *)Zoid)[1], s32, ZS_1DE4));
        menu_sDispBattleEntryZoidStatusKind(1, 2, ZF(&((ZoidStateV2 *)Zoid)[1], s32, ZS_1DE8));
    }
}
#undef lit_3586
#define lit_3586 "%04d"

void menu_sDispBattleEntryZoidStatusKind(s32 group, s32 kind_index, s32 value)
{
    HSD_JObj *joint;

    f32 spacing = 0.0f;
    char text[52];
    s32 pad;
    s32 unused1 = 0;
    s32 kind = 6;

    {
        joint = GetChild(((MenuArchive *)menu1p)->joints[kind], 0, group, kind_index + 3, -1, -1);
        jobjDispAll(joint);
    }
    sprintf(text, "%04d", value);
    putAscJobjLR(GetChild(((MenuArchive *)menu1p)->joints[kind], 0, group, kind_index + 3, 0, -1), 2, text, 0);
}
void menu_sDispBattleEntryPilotZoidList(void)
{
    HSD_JObj *src = 0;
    HSD_JObj *dst = 0;
    s32 idx = 6;
    s16 i = 0;
    s32 dead = 0;
    f32 fl = 0.0f;

    if (menumode >= 5) {
        HSD_JObjDisp(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, 2, -1, -1, -1), 0, 7, 0);
        HSD_JObjDisp(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, 2, 0, -1, -1), 0, 7, 0);
        fl = (f32)menufarmmh[menumode] + (f32)menufarmmn[menumode];
        HSD_JObjDisp(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, 2, 1, -1, -1), 0, 7, 0);
        HSD_JObjDisp(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, 2, 2, -1, -1), 0, 7, 0);
        if (menumode == 5 || menumode == 6) {
            menu_sDispBattleEntryPersonListDisp(IveSave[0].field_1600, 0);
            if ((u8)menuZoidBattleModeSingleTeam == 1)
                menu_sDispBattleEntryPersonListDisp(IveSave[0].field_1602, 1);
        }
        if (menumode == 7 || menumode == 8) {
            for (i = 0; i < menufarmmh[menumode]; i++) {
                menu_sDispBattleEntryZoidListDisp(IveSave[0].owned_zoids[i + menufarmst[menumode]], i);
            }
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
        src = GetChild(((MenuArchive *)menu1p)->joints[6], 0, 2, 4, menufarmsl[menumode], -1);
        dst = GetChild(((MenuArchive *)menu1p)->joints[7], 0, 1, -1, -1, -1);
        jobjCopyPos(src, dst);
        HSD_JObjDisp(dst, 0, 7, 0);
        dst = dst;
    }
}

void menu_sDispBattleEntryPersonListDisp(s16 idx, s16 y)
{
    s16 a = 0;
    s16 b = 0;
    s16 c = 0;
    s32 d = 0;
    char text[0x3C];
    HSD_JObj *src = 0;
    HSD_JObj *dst = 0;
    s32 dead1 = 0;
    s32 dead2 = 0;

    dead1 = 0;
    dead2 = 0;
    if (menumode == 5 || menumode == 6) {
        if (idx == -1) {
            return;
        }
        src = GetChild(((MenuArchive *)menu1p)->joints[6], 0, 2, 4, y, -1);
        dst = GetChild(((MenuArchive *)menu1p)->joints[6], 0, 2, 3, -1, -1);
        jobjCopyPos(src, dst);
        HSD_JObjDispAll(dst, 0, 7, 0);
        src = GetChild(((MenuArchive *)menu1p)->joints[6], 0, 2, 4, y, -1);
        dst = GetChild(menu_personp[idx] ? ((MenuArchive *)menu_personp[idx])->joints[0] : 0, 0, 1, -1, -1, -1);
        jobjCopyPos(src, dst);
        jobjDispAll(dst);
        sprintf(text, " %s", Tea_persondat[idx].name);
        putAscJobj(src, 0, text);
    }
}
#undef lit_3646
#define lit_3646 " %s"

void menu_sDispBattleEntryZoidListDisp(s16 idx, s16 y)
{
    s16 a = 0;
    s16 b = 0;
    s16 c = 0;
    s32 d = 0;
    char text[0x3C];
    HSD_JObj *src = 0;
    HSD_JObj *dst = 0;
    s32 dead1 = 0;
    s32 dead2 = 0;

    dead1 = 0;
    dead2 = 0;
    if (menumode == 7 || menumode == 8) {
        if (idx == -1) {
            return;
        }
        src = GetChild(((MenuArchive *)menu1p)->joints[6], 0, 2, 4, y, -1);
        dst = GetChild(((MenuArchive *)menu1p)->joints[6], 0, 2, 3, -1, -1);
        jobjCopyPos(src, dst);
        HSD_JObjDispAll(dst, 0, 7, 0);
        src = GetChild(((MenuArchive *)menu1p)->joints[6], 0, 2, 4, y, -1);
        if (menu_zoidp[idx] == NULL) {
            return;
        }
        dst = GetChild(((MenuArchive *)menu_zoidp[idx])->joints[0], 0, 1, -1, -1, -1);
        jobjCopyPos(src, dst);
        HSD_JObjDispAll(dst, 0, 7, 0);
        sprintf(text, " %s", Tea_zoiddat[idx].name);
        putAscJobj(src, 0, text);
    }
}

void menu_sDispBattleEntryPersonPartnerZoidSelectFrame(void)
{
    s32 s18 = 0;
    s32 s14 = 0;
    u8 tbl[6] = {0, 1, 4, 1, 2, 3};
    s16 s8 = 0;
    HSD_JObj *j2 = 0;
    s16 flag30 = 0;
    s16 flag29 = 1;
    HSD_JObj *j1 = 0;

    if (menumode != 2 && menumode < 5) {
        if (menumode == 3) {
            flag30 = 0;
        }
        if (menumode == 4) {
            flag30 = 1;
        }
        if (menufarmcl[menumode] == 0) {
            flag29 = 1;
        }
        if (menufarmcl[menumode] == 1) {
            flag29 = 2;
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
        j1 = GetChild(((MenuArchive *)menu1p)->joints[6], 0, flag30, flag29, -1, -1);
        j2 = GetChild(((MenuArchive *)menu1p)->joints[7], 0, 0, -1, -1, -1);
        jobjCopyPos(j1, j2);
        HSD_JObjDisp(j2, NULL, 7, 0);
    }
}

void menu_BattleSet_EntryPersonPartnerExit(void)
{
    s16 i = 0;

    if (menumode == 2) {
        i = 0;
        for (i = 0; i < 3; i++) {
            if (i == menufarmcl[2]) {
                menufarmanm[i] = 4;
            } else {
                menufarmanm[i] = 1;
            }
        }
        if (menuZoidBattleStage != -1 && (u8)menuZoidBattleModeSingleTeam == 0) {
            menufarmanm[1] = 7;
        }
    } else if (menumode == 3) {
        menufarmanm[0] = 5;
        menufarmanm[1] = 3;
        if (menuZoidBattleStage != -1 && (u8)menuZoidBattleModeSingleTeam == 0) {
            menufarmanm[1] = 7;
        }
    } else if (menumode == 4) {
        menufarmanm[1] = 5;
        menufarmanm[0] = 3;
    } else if (menumode == 0) {
        menufarmanm[1] = 7;
        menufarmanm[0] = 7;
        menufarmanm[2] = 7;
    } else {
        menufarmanm[2] = 7;
    }
}

void ttlbatentzoidchange_stagedownup(s16 unmount_slot, s16 zoid_slot)
{
    SeLiftStart();
    menu_StageUpDownFlag = 0;
    menuDetailMode = 0;
    while (menu_sDispBattleStageDown(1) == 0) {
        menu_sDispBattleEntry();
    }
    SeLiftStop();
    ttl_WeaponAllUnMount(unmount_slot);
    ZoidWeaponPurge(&Zoid[0]);
    ZoidPurge(&Zoid[0]);
    IveSave[0].zoid_slot = zoid_slot;
    IveSave[0].field_15F4 = IveSave[0].owned_zoids[IveSave[0].zoid_slot];
    ZoidInit(&Zoid[0], IveSave[0].field_15F4);
    ZoidSetAnim((ZoidState *)&Zoid, 0x67);
    ZoidColor(&Zoid[0], IveSave[0].zoid_color[IveSave[0].zoid_slot], 0);
    ttl_WeaponAllMount(IveSave[0].zoid_slot);
    SeLiftStart();
    menu_StageUpDownFlag = 0;
    while (menu_sDispBattleStageDown(0) == 0) {
        menu_sDispBattleEntry();
    }
    SeLiftStop();
}
s32 menufncZoidBattle_BattleMenuEntry(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3)
        return menufncZoidBattle_BattleMenuEntry_vs3();
#endif
    return menufncZoidBattle_BattleMenuEntry_impl(false);
}

void entry_move_focus(bool has_partner, s32 &mode_before_exit, bool online)
{
    const bool up = sPad1->field_4F || sPad1->field_53;
    const bool down = sPad1->field_50 || sPad1->field_54;
    const bool left = sPad1->field_51 || sPad1->field_55;
    const bool right = sPad1->field_52 || sPad1->field_56;
    const bool previous = up || (!has_partner && left);
    const bool next = down || (!has_partner && right);
    const int mode = menumode;
    const int row = menufarmcl[mode];

    if (mode == 2) {
        if (previous)
            menumode = mode_before_exit;
        else
            return;
    } else if (next && row == 1) {
        mode_before_exit = mode;
        menumode = 2;
        menufarmcl[2] = menufarmsl[2] = 2;
    } else if (online) {
        return; // Online ENTRY only offers the local Zoid and EXIT.
    } else if (has_partner && (left || right)) {
        menumode = left ? 3 : 4;
        if (menumode == mode)
            return;
        menufarmcl[menumode] = menufarmsl[menumode] = row;
    } else if (previous && row == 1) {
        menufarmcl[mode] = menufarmsl[mode] = 0;
    } else if (next && row == 0) {
        menufarmcl[mode] = menufarmsl[mode] = 1;
    } else {
        return;
    }
    SeSelectB();
}

static void team_entry_focus_list(s32 mode, s32 selected)
{
    const int total = menufarmmn[mode];
    const int visible = menufarmmh[mode];
    if (selected < 0 || selected >= total)
        selected = 0;
    const int first = selected < visible ? 0 : selected - visible + 1;
    menufarmcl[mode] = selected;
    menufarmst[mode] = first;
    menufarmsl[mode] = selected - first;
}

s32 menufncZoidBattle_BattleMenuEntry_impl(bool vs3)
{
#ifdef ZOIDS_PORT64
    const bool online = vs3 && zoids_campaign_native_active();
#else
    const bool online = false;
#endif
    s32 u28;
    s32 u24;
    s32 u20;
    s32 u1c;
    s32 u18;
    s32 u14;
    s8 u10;
    s16 zd1;
    s16 zd2;
    s32 u08;
    s32 i = 0;
    s32 d2 = 0;
    s16 t = 0;
    s32 d3 = 0;
    s16 x = 0;
    s16 y = 0;

    u28 = 0;
    u24 = 0;
    u20 = -0xf0;
    u1c = 0;
    u18 = 0;
    u14 = 0;
    u10 = 0;

    menuCursor = 0;
    menuParticles = 0;
    menumode = 3;
    for (i = 0; i < 20; i++) {
        menumodeanm[i] = 0;
    }
    for (i = 0; i < 20; i++) {
        menufarmanm[i] = 0;
    }
    vsyncN = 0;
    menucuranm[0] = 1;
    menuSetTitle(1);
    TEA_setvsync();
    menufarmmode = 1;
    menufarmcl[2] = 0;
    menufarmsl[2] = 0;
    menufarmst[2] = 0;
    if (menuZoidBattleModeSingleTeam == 1) {
        menufarmmh[2] = 2;
        menufarmmn[2] = 2;
    } else if (menuZoidBattleStage != -1) {
        menufarmmh[2] = 1;
        menufarmmn[2] = 1;
    } else {
        menufarmmh[2] = 2;
        menufarmmn[2] = 2;
    }
    menufarmcl[3] = 0;
    menufarmsl[3] = 0;
    menufarmst[3] = 0;
    menufarmmh[3] = 2;
    menufarmmn[3] = 2;
    menufarmcl[4] = 0;
    menufarmsl[4] = 0;
    menufarmst[4] = 0;
    menufarmmh[4] = 2;
    menufarmmn[4] = 2;
    for (i = 5; i <= 8; i++) {
        menufarmcl[i] = 0;
        menufarmsl[i] = 0;
        menufarmst[i] = 0;
        menufarmmh[i] = 8;
        menufarmmn[i] = 2;
    }
    menufarmsl[5] = 0;
    menufarmmn[5] = IveSave[0].person_count;
    if (menufarmmn[5] < menufarmmh[5])
        menufarmmh[5] = menufarmmn[5];
    menufarmst[5] = -1;
    menufarmsl[6] = 0;
    menufarmmn[6] = IveSave[0].person_count;
    if (menufarmmn[6] < menufarmmh[6])
        menufarmmh[6] = menufarmmn[6];
    menufarmst[6] = -1;
    menufarmsl[7] = IveSave[0].zoid_slot;
    menufarmmn[7] = IveSave[0].owned_zoid_count;
    if (menufarmmn[7] < menufarmmh[7])
        menufarmmh[7] = menufarmmn[7];
    menufarmst[7] = -1;
    menufarmsl[8] = IveSave[0].partner_slot;
    menufarmmn[8] = IveSave[0].owned_zoid_count;
    if (menufarmmn[8] < menufarmmh[8])
        menufarmmh[8] = menufarmmn[8];
    menufarmst[8] = -1;
    OSReport("ZoidNum=%d\n", IveSave[0].owned_zoid_count);
    menufarmmh[5] = 8;
    menufarmmh[6] = 8;
    menufarmmn[5] = IveSave[0].person_count;
    menufarmmn[6] = IveSave[0].person_count;
    IveSave[4].field_15F4 = IveSave[0].field_15F4;
    IveSave[4].field_15FA = IveSave[0].field_15FA;
    x = IveSave[0].field_1600;
    y = IveSave[0].field_1602;
    OSReport("Entry:person=%d partner=%d zoid=%d z2=%d \n", IveSave[0].field_1600, IveSave[0].field_1602, IveSave[0].field_15F4, IveSave[0].field_15FA);
#ifdef ZOIDS_PORT64
    if (vs3 && !online)
        ttl_HaveSortHuman_vs3(0);
#endif
    for (i = 0; i < IveSave[0].person_count; i++) {
        if (IveSave[0].field_1600 == IveSave[0].persons[i]) {
            menufarmcl[5] = (s16)i;
            menufarmsl[5] = (s16)i;
            menufarmst[5] = -1;
            IveSave[0].field_1604 = (s16)i;
            break;
        }
    }
    for (i = 0; i < IveSave[0].person_count; i++) {
        if (IveSave[0].field_1602 == IveSave[0].persons[i]) {
            menufarmcl[6] = (s16)i;
            menufarmsl[6] = (s16)i;
            menufarmst[6] = -1;
            IveSave[0].field_1606 = (s16)i;
            break;
        }
    }
    i = 5;
    menufarmcl[i] = 0;
    menufarmsl[i] = 0;
    menufarmst[i] = 0;
    menufarmmh[i] = menuZoidBattleModeSingleTeam + 1;
    menufarmmn[i] = menuZoidBattleModeSingleTeam + 1;
    i = 6;
    menufarmcl[i] = 0;
    menufarmsl[i] = 0;
    menufarmst[i] = 0;
    menufarmmh[i] = menuZoidBattleModeSingleTeam + 1;
    menufarmmn[i] = menuZoidBattleModeSingleTeam + 1;
    if (online)
        menufarmcl[3] = menufarmsl[3] = 1;
    menu_BattleSet_EntryPersonPartnerExit();
    ttl_WeaponAllMount(IveSave[0].zoid_slot);
    OSReport("Zoid bat ent main start\n", IveSave[0].owned_zoid_count);
    s32 mode_before_exit = 3;
    bool entry_hud = false;
#ifdef ZOIDS_PORT64
    entry_hud = vs3 && port_terminal_ready();
#endif
    for (;;) {
        sPadAll();
#ifdef ZOIDS_PORT64
        if (online) {
            zoids_campaign_tick();
            if (zoids_lobby_state() != ZOIDS_STATE_LOBBY) return 204;
        }
#endif
        if (vs3) {
            sPad2->field_47 = 0;
            sPad2->field_62 = 0;
        }
        if (entry_hud && menumode >= 2 && menumode <= 4)
            entry_move_focus(menuZoidBattleModeSingleTeam == 1, mode_before_exit, online);
        if (!entry_hud)
            ttl_batent_detailsetparam();
        menu_sDispSetButton();
        if (menumode <= 2 && !entry_hud) {
            menufarmcl[menumode] = TEA_menufnc(&menufarmsl[menumode], &menufarmst[menumode], menufarmmn[menumode], menufarmmh[menumode]);
        }
        if (menumode >= 5) {
            if (vs3)
                menufarmcl[menumode] = TEA_menufnc0(&menufarmsl[menumode], &menufarmst[menumode], menufarmmn[menumode], menufarmmh[menumode], 1, 1);
            else
                menufarmcl[menumode] = TEA_menufnc(&menufarmsl[menumode], &menufarmst[menumode], menufarmmn[menumode], menufarmmh[menumode]);
        }
        if (entry_hud)
            ttl_batent_detailsetparam();
        menu_BattleSet_EntryPersonPartnerExit();
        menu_sDispBattleEntry();
        const bool leave_entry = (online || (entry_hud && menuZoidBattleModeSingleTeam == 1)) &&
                                 sPad1->field_5E && menumode <= 4;
        if (leave_entry) {
            menumode = 2;
            menufarmcl[2] = menufarmsl[2] = 2;
        } else if (sPad1->field_5E) {
            SeCancel();
            if (menumode == 2)
                continue;
            if (menumode <= 4) {
                menumode = 2;
                menufarmcl[2] = menufarmsl[2] = 2;
            } else if (menumode == 5) {
                if (IveSave[0].field_1600 == IveSave[0].field_1602) {
                    if (IveSave[0].field_1600 == x)
                        IveSave[0].field_1600 = x;
                    else
                        IveSave[0].field_1600 = y;
                }
                menumode = 3;
            } else if (menumode == 6) {
                if (IveSave[0].field_1602 == IveSave[0].field_1600) {
                    if (IveSave[0].field_1602 == y)
                        IveSave[0].field_1602 = x;
                    else
                        IveSave[0].field_1602 = y;
                }
                menumode = 4;
            } else if (menumode == 7) {
                IveSave[0].field_15F4 = IveSave[0].owned_zoids[IveSave[0].zoid_slot];
                menumode = 3;
            } else if (menumode == 8) {
                IveSave[0].field_15FA = IveSave[0].owned_zoids[IveSave[0].partner_slot];
                menumode = 4;
            }
        }
        if (sPad1->pressed_a || leave_entry) {
            switch (menumode) {
            case 2:
                if (menufarmcl[menumode] == 2) {
                    SeRet();
                    menumode = -1;
                    menufncZoidBattle_BattleMenuReturn(entry_hud);
                    if (menuZoidBattleStage == -1) {
                        menuZoidBattleStage = 0;
                        GameMode.win = 1;
                    }
                    IveSave[0].field_15F4 = IveSave[0].owned_zoids[IveSave[0].zoid_slot];
                    OSReport("zd1=%d zd2=%d\n", IveSave[0].field_15F4, IveSave[0].field_15FA);
                    return 0xcc;
                } else if (menufarmcl[2] == 1) {
                    SeRet();
                    menumode = 4;
                } else if (menufarmcl[2] == 0) {
                    SeRet();
                    menumode = 3;
                }
                break;
            case 3:
                SeRet();
                if (!online && menufarmcl[3] == 0) {
                    menumode = 5;
                    if (entry_hud)
                        team_entry_focus_list(5, 0);
                }
                if (menufarmcl[3] == 1) {
                    menumode = 7;
                    IveSave[0].field_15F8 = IveSave[0].zoid_slot;
                    IveSave[0].field_15FE = IveSave[0].partner_slot;
                    menufarmcl[menumode] = 0;
                    menufarmsl[menumode] = 0;
                    menufarmst[menumode] = 0;
                    if (entry_hud)
                        team_entry_focus_list(7, IveSave[0].zoid_slot);
                    OSReport("dummy\n");
                }
                break;
            case 4:
                if (online) { SeCancel(); break; }
                SeRet();
                if (menufarmcl[4] == 0) {
                    menumode = 6;
                    if (entry_hud)
                        team_entry_focus_list(6, 1);
                }
                if (menufarmcl[4] == 1) {
                    IveSave[0].field_15F8 = IveSave[0].zoid_slot;
                    IveSave[0].field_15FE = IveSave[0].partner_slot;
                    menumode = 8;
                    menufarmcl[menumode] = 0;
                    menufarmsl[menumode] = 0;
                    menufarmst[menumode] = 0;
                    if (entry_hud)
                        team_entry_focus_list(8, IveSave[0].partner_slot);
                }
                break;
            case 5:
                if (menufarmcl[menumode] == 1) {
                    SeRet();
                    t = IveSave[0].field_1600;
                    IveSave[0].field_1600 = IveSave[0].field_1602;
                    IveSave[0].field_1602 = t;
                    TEA_VoiceOn((u8)IveSave[0].field_1600, 1);
                } else {
                    SeCancel();
                }
                menumode = 3;
                break;
            case 6:
                if (menufarmcl[menumode] == 0) {
                    SeRet();
                    t = IveSave[0].field_1600;
                    IveSave[0].field_1600 = IveSave[0].field_1602;
                    IveSave[0].field_1602 = t;
                    TEA_VoiceOn((u8)IveSave[0].field_1602, 1);
                } else {
                    SeCancel();
                }
                menumode = 4;
                break;
            case 7:
#ifdef ZOIDS_PORT64
                if (online) {
                    const int slot = menufarmcl[7];
                    if (slot < 0 || slot >= IveSave[0].owned_zoid_count ||
                        zoids_campaign_other_player(IveSave[0].owned_zoids[slot])) {
                        SeCancel();
                        break;
                    }
                    if (zoids_campaign_request(ZOIDS_GARAGE_ZOID, slot)) {
                        menumode = -1;
                        menufncZoidBattle_BattleMenuReturn(entry_hud);
                        return 204;
                    }
                    SeCancel();
                    menumode = 3;
                    break;
                }
#endif
                menumode = 3;
                if (menuZoidBattleModeSingleTeam == 1) {
                    if (IveSave[0].partner_slot == menufarmcl[7]) {
                        IveSave[0].partner_slot = IveSave[0].zoid_slot;
                        IveSave[0].field_15FA = IveSave[0].owned_zoids[IveSave[0].partner_slot];
                    }
                }
                SeRet();
                menumode = 3;
                if (IveSave[0].field_15F8 != menufarmcl[7]) {
                    ttlbatentzoidchange_stagedownup(IveSave[0].field_15F8, menufarmcl[7]);
                }
                dlgzoidno = IveSave[0].field_15F4;
                menumode = 3;
                break;
            case 8:
                if (online) { SeCancel(); break; }
                menumode = 4;
                if (IveSave[0].zoid_slot == menufarmcl[8]) {
                    IveSave[0].field_15F4 = IveSave[0].owned_zoids[IveSave[0].partner_slot];
                    IveSave[0].field_15FA = IveSave[0].owned_zoids[IveSave[0].zoid_slot];
                    ttlbatentzoidchange_stagedownup(IveSave[0].zoid_slot, IveSave[0].partner_slot);
                    IveSave[0].zoid_slot = IveSave[0].partner_slot;
                    IveSave[0].field_15F4 = IveSave[0].owned_zoids[IveSave[0].zoid_slot];
                }
                SeRet();
                IveSave[0].partner_slot = menufarmcl[8];
                IveSave[0].field_15FA = IveSave[0].owned_zoids[IveSave[0].partner_slot];
                menumode = 4;
                break;
            }
        }
        if (entry_hud)
            continue;
        if (sPad1->field_4F || sPad1->field_53) {
            if (menuZoidBattleModeSingleTeam == 1) {
                if (menumode == 4) {
                    menumode = 3;
                    menufarmcl[2] = menufarmsl[2] = 0;
                }
            } else if (menumode == 2) {
                if (menufarmcl[2] == 1) {
                    menufarmcl[2] = menufarmsl[2] = 0;
                }
            }
            if (menumode == 3 || menumode == 4)
                SeSelectB();
        } else if (sPad1->field_50 || sPad1->field_54) {
            if (menumode == 2 && menufarmcl[2] >= 2) {
                menufarmcl[2] = menufarmsl[2] = 2;
            }
            if (menuZoidBattleModeSingleTeam == 1 && menumode == 3) {
                menumode = 4;
                menufarmcl[2] = menufarmsl[2] = 1;
            }
            if (menumode == 3 || menumode == 4) {
                if (!vs3) {
                    d2 = IveSave[0].owned_zoids[IveSave[0].owned_zoids[2]];
                    (void)(IveSave[0].owned_zoids[IveSave[0].partner_slot] + 1);
                    d3 = IveSave[0].owned_zoids[2] + (IveSave[0].owned_zoids[IveSave[0].partner_slot] ^ 3);
                }
                SeSelectB();
                (void)(menumode + 1);
            }
        } else if (sPad1->field_51 || sPad1->field_55) {
            if (menumode == 2 && menufarmcl[2] == 2) {
                menumode = 3;
            }
            if (menumode == 3 || menumode == 4) {
                SeSelectB();
                if (menufarmcl[menumode] != 0) {
                    menufarmcl[menumode] = menufarmsl[menumode] = 0;
                }
            }
        } else if (sPad1->field_52 || sPad1->field_56) {
            if (menumode == 2 && menufarmcl[2] != 2) {
                menufarmcl[2] = menufarmsl[2] = 2;
            }
            if (menumode == 3 || menumode == 4) {
                SeSelectB();
                if (menufarmcl[menumode] == 0) {
                    menufarmcl[menumode] = menufarmsl[menumode] = 1;
                } else if (menufarmcl[menumode] == 1) {
                    menumode = 2;
                    menufarmcl[2] = menufarmsl[2] = 2;
                }
            }
        } else {
            menumode;
        }
    }
}
#undef lit_3942
#define lit_3942 "ZoidNum=%d\n"
#undef lit_3943
#define lit_3943 "Entry:person=%d partner=%d zoid=%d z2=%d \n"
#undef lit_3944
#define lit_3944 "Zoid bat ent main start\n"
#undef lit_3945
#define lit_3945 "zd1=%d zd2=%d\n"
#undef lit_3946
#define lit_3946 "dummy\n"
#pragma force_active on
f32 eyeCam[3] = {
    0.0f, 0.0f, 100.0f, 
};
#pragma force_active off

void menufncZoidBattle_BattleMenuReturn(bool keep_garage_hud)
{
    menu_TITLE_dispEntry(0);
    if (!keep_garage_hud) {
        GXColor color = { 0, 0, 0, 0 };
        HSD_VIData.bg_color = color;
        VIWaitForRetrace();
        HSD_VICopyXFB(0);
        HSD_VISetXFBDrawDone();
    }
    GameZoid[0].type = IveSave[0].field_15F4;
    GameZoid[1].type = IveSave[0].field_15FA;
}

void menu_TITLE_dispEntry(s32 state)
{
    s16 i = 0;

    menuanmend = 0;
    menutitleanm[0].mode = 1;
    for (i = 1; i < 7; i++)
        menutitleanm[i].mode = 1;
    if (state == 1) {
        menutitleanm[0].state = 0;
        for (i = 1; i < 7; i++)
            menutitleanm[i].state = 0;
    } else {
        menutitleanm[0].state = 2;
        for (i = 1; i < 7; i++)
            menutitleanm[i].state = 2;
    }
    while (menuanmend == 0) {
        menu_sDispSetButton();
        menu_sDispBattleEntry();
    }
    menuanmend = 0;
}

void ttl_batent_detailsetparam(void)
{
    if (menumode == 2) {
        if (menufarmcl[2] == 0)
            menumode = 3;
        if (menufarmcl[2] == 1)
            menumode = 4;
        menuDetailMode = 0;
        detCustm(-1);
        if (menufarmcl[2] == 2)
            detCustm(IveSave[0].zoid_slot);
    }
    if (menumode == 3) {
        if (menufarmcl[menumode] == 0)
            detPerson(IveSave[0].field_1600);
        if (menufarmcl[menumode] == 1)
            detCustm(IveSave[0].zoid_slot);
    }
    if (menumode == 4) {
        if (menufarmcl[menumode] == 0)
            detPerson(IveSave[0].field_1602);
        if (menufarmcl[menumode] == 1)
            detCustm(IveSave[0].partner_slot);
    }
    if (menumode == 5 || menumode == 6) {
        if (menufarmcl[menumode] == 0)
            detPerson(IveSave[0].field_1600);
        else
            detPerson(IveSave[0].field_1602);
    }
    if (menumode == 7)
        detCustm(menufarmcl[7]);
    if (menumode == 8)
        detCustm(menufarmcl[8]);
    printf("menumode=%d [5]=%d hmn=%d \n", menumode, menufarmcl[5], IveSave[0].persons[menufarmcl[5]]);
}
#undef lit_4014
#define lit_4014 "menumode=%d [5]=%d hmn=%d \n"
}
