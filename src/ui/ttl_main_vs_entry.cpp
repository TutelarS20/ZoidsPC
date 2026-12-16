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
#include "../../port/src/mod/mod_api.h"
#include "../../port/src/port_main_menu.h"
#include "../../port/src/port_debug.h"
#include "../zoid/zoid_vs3.h"
#else
#define port_vs_base_id(id) (id)
#define port_vs_picture(id) ((void)0)
#endif

#include "ttl_main_internal.h"

#define ZF(z, T, off) (*(T *)((u8 *)(z) + (off)))
#define lit_3586 "%04d"
#define lit_3646 " %s"

static void vs_zoid_label(HSD_JObj *joint, int id, char *text, int columns)
{
#ifdef ZOIDS_PORT64
    extern void port_vs_label(HSD_JObj *, char *, int);
    if (port_vs_variant(id)) {
        port_vs_label(joint, text, columns);
        return;
    }
#endif
    putAscJobj(joint, 0, text);
}

s32 menufncZoidVs01(void)
{
    ttlMenuLoadPersonBanner();
    ttlMenuLoadZoidBanner();
    ttlMenuLoadBack(3);
    ttlMenuLoadParts(7);
    ttlMenuLoadDetail();
    return 0x130;
}

void menu_sDispVsEntry(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { menu_sDispVsEntry_vs3(); return; }
    port_vs_ui = port_ui_game_ready() &&
                 !port_ui_panels_off() && !port_dbg_int("native_text");
#endif
    s32 a = 0;
    s32 b = 0;
    s32 c = 0;
    s32 d = 0;
    s32 e = 0;

#ifdef ZOIDS_PORT64
    if (!PORT_IS_VS3) port_gfx_set_menu_ui("vs_entry");
#endif
    HSD_StartRender(0);
    HSD_SetZSortMode(1, 1);
    if (menu_back1p != 0 && HSD_CObjSetCurrent(((MenuArchive *)menu_back1p)->cobj) != 0) {
        HSD_LObjSetCurrentAll(((MenuArchive *)menu_back1p)->lobj);
        HSD_LObjSetupInit(((MenuArchive *)menu_back1p)->cobj);
        GXSetCullMode(2);
        jobjDispAll(((MenuArchive *)menu_back1p)->joints[0]);
        HSD_CObjEndCurrent();
        GXSetCullMode(2);
    }
    HSD_SetZSortMode(0, 0);
    if (menu1p != 0 && HSD_CObjSetCurrent(((MenuArchive *)menu1p)->cobj) != 0) {
        HSD_LObjSetCurrentAll(((MenuArchive *)menu1p)->lobj);
        HSD_LObjSetupInit(((MenuArchive *)menu1p)->cobj);
        GXSetCullMode(0);
        selectcursolanm(7);
        menu_sDispBattleFarmTitle();
        menu_sDispBattleFarmTitleSubButton();
        menu_sDispVsEntryPersonPartnerZoidPic();
        menu_sDispVsEntryPersonZoidStatus();
        menu_sDispVsFarmExitButton();
        vsman = 0;
        menu_sDispVsEntryLoadButton();
        vsman = 1;
        menu_sDispVsEntryLoadButton();
        jobjAnim(((MenuArchive *)menu1p)->joints[5]);
        menu_sDispVsFarmPlayer1IconEnt();
        menu_sDispVsFarmPlayer2IconEnt();
        SetAnimArc2((MenuArchive *)menu1p, 9, 1);
        jobjAnim(((MenuArchive *)menu1p)->joints[9]);
        vsman = 0;
        menu_sDispVsEntryPilotZoidList();
        vsman = 1;
        menu_sDispVsEntryPilotZoidList();
        vsman = 0;
        menu_sDispVsEntryPersonPartnerZoidSelectFrame();
        vsman = 1;
        menu_sDispVsEntryPersonPartnerZoidSelectFrame();
        vsman = 0;
        menu_sDispDetailAll();
        menu_sDispYesNoMenu();
        HSD_CObjEndCurrent();
        GXSetCullMode(2);
    }
    HSD_EndRender();
#ifdef ZOIDS_PORT64
    if (!PORT_IS_VS3) {
        PortVsMenu snapshot = {};
        snapshot.screen = PORT_VS_MENU_ENTRY;
        for (s32 i = 0; i < PORT_VS_MENU_GUIDES; ++i) snapshot.guides[i] = -1;
        snapshot.header = menutitleguide[0];
        for (s32 i = 0; i < PORT_VS_MENU_GUIDES; ++i) snapshot.guides[i] = menutitleguide[i + 1];
        for (s32 side = 0; side < 2; ++side) {
            PortVsMenuSide *out = &snapshot.side[side];
            GameSaveRecord *save = &IveSave[side];
            out->pilot_id = save->field_1600;
            out->zoid_id = save->field_15F4;
            out->variant = side == 1 && (u8)menuZoidBattleModeSingleTeam == 0;
            if (out->pilot_id >= 0) {
                const char *src = Tea_persondat[out->pilot_id].name;
                s32 n = 0; while (n < (s32)sizeof(out->pilot_name)-1 && src[n]) { out->pilot_name[n] = src[n]; ++n; }
            }
            if (out->zoid_id >= 0) {
                const char *src = Tea_zoiddat[out->zoid_id].name;
                s32 n = 0; while (n < (s32)sizeof(out->zoid_name)-1 && src[n]) { out->zoid_name[n] = src[n]; ++n; }
            }
            out->cursor = menufarmcl[side];
            out->ready = menufarmcl[side] == 3;
            for (int i = 0; i < 3; ++i) out->stat[i] = port_vs_stat[side][i];
            out->total_bp = port_vs_bp[side];
            out->load_a = flag_VsEntryLoadButton[side].a;
            out->load_b = flag_VsEntryLoadButton[side].b;
            out->list.open = (menuvsmode[side] == side + 4 && flag_menuvsenthuman[side]) ||
                             (menuvsmode[side] == side + 6 && flag_menuvsentzoid[side]);
            out->list.kind = menuvsmode[side] == side + 4 ? 0 : 1;
            out->list.cursor = menufarmsl[side + (out->list.kind ? 6 : 4)];
            out->list.first = menufarmst[side + (out->list.kind ? 6 : 4)];
            out->list.total = out->list.kind ? save->owned_zoid_count : save->person_count;
            for (s32 r = 0; r < PORT_VS_MENU_ROWS && out->list.first + r < out->list.total; ++r) {
                s32 at = out->list.first + r;
                s32 id = out->list.kind ? save->owned_zoids[at] : save->persons[at];
                out->list.row[r].id = id;
                out->list.row_count++;
                if (id >= 0) {
                    const char *src = out->list.kind ? Tea_zoiddat[id].name : Tea_persondat[id].name;
                    s32 n = 0; while (n < (s32)sizeof(out->list.row[r].name)-1 && src[n]) { out->list.row[r].name[n] = src[n]; ++n; }
                }
            }
        }
        port_ui_vs_menu(&snapshot);
    }
    port_vs_ui = 0;
    port_gfx_set_menu_ui((const char *)0);
#endif
    debugmenudraw();
    vsyncN++;
}

void menu_sDispVsEntryLoadButton(void)
{
    s32 v = vsman;
    s16 a = 0;
    s16 b = 0;
    s16 c = 0;
    s32 d = 0;
    HSD_JObj *joint = 0;
    s32 model = 4;
    s32 ret = 0;

    joint = GetChild(((MenuArchive *)menu1p)->joints[model], 0, v, -1, -1, -1);
    if (flag_VsEntryLoadButton[vsman].a != 0) {
        if (flag_VsEntryLoadButton[vsman].a == 1) {
            flag_VsEntryLoadButton[vsman].a = 2;
            sSetAnim1(menu1p, model, joint, flag_VsEntryLoadButton[vsman].b);
        }
        if (flag_VsEntryLoadButton[vsman].a == 2) {
            ret = jobjAnim1(joint);
            if (ret != 0) {
                flag_VsEntryLoadButton[vsman].a = 3;
                switch (flag_VsEntryLoadButton[vsman].b) {
                case 0:
                    flag_VsEntryLoadButton[vsman].b = 0;
                    flag_VsEntryLoadButton[vsman].a = 2;
                    break;
                case 1:
                    flag_VsEntryLoadButton[vsman].b = 2;
                    flag_VsEntryLoadButton[vsman].a = 2;
                    break;
                case 2:
                    flag_VsEntryLoadButton[vsman].b = 2;
                    flag_VsEntryLoadButton[vsman].a = 2;
                    break;
                case 3:
                    flag_VsEntryLoadButton[vsman].b = 3;
                    flag_VsEntryLoadButton[vsman].a = 2;
                    break;
                case 5:
                    flag_VsEntryLoadButton[vsman].a = 0;
                    break;
                default:
                    flag_VsEntryLoadButton[vsman].a = 2;
                    break;
                }
                sSetAnim1(menu1p, model, joint, flag_VsEntryLoadButton[vsman].b);
                jobjAnim1(joint);
            }
        }
        HSD_JObjDispAll(joint, 0, 7, 0);
    }
}
void menu_sDispVsFarmPlayer1IconEnt(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) {
        menu_sDispVsFarmPlayer1IconEnt_vs3();
        return;
    }
#endif
    s16 a = 0;
    s16 b = 0;
    s16 c = 0;
    s32 d = 0;
    register HSD_JObj *dst = 0;
    HSD_JObj *src = 0;
    s32 e = 0;
    s32 f = 0;

    e = 0;
    f = 0;
    flag_VsFarmPlayer1Icon = menufarmcl[0];
    if (flag_VsFarmPlayer1Icon != -1) {
        if ((u8)menuZoidBattleModeSingleTeam != 0 || ttl_vs_modeLR == 0) {
            if (flag_VsFarmPlayer1Icon == 3) {
                src = GetChild(((MenuArchive *)menu1p)->joints[3], 0, 3, 1, -1, -1);
            } else {
                return;
            }
            dst = GetChild(((MenuArchive *)menu1p)->joints[5], 0, 1, -1, -1, -1);
            jobjCopyPos(src, dst);
            HSD_JObjDispAll(dst, 0, 7, 0);
        }
    }
}
void menu_sDispVsFarmPlayer2IconEnt(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) {
        menu_sDispVsFarmPlayer2IconEnt_vs3();
        return;
    }
#endif
    s16 a = 0;
    s16 b = 0;
    s16 c = 0;
    s32 d = 0;
    HSD_JObj *target = 0;
    HSD_JObj *source = 0;
    s32 x = 0;
    s32 y = 0;

    x = 0;
    y = 0;
    flag_VsFarmPlayer2Icon = menufarmcl[1];
    if (flag_VsFarmPlayer2Icon != -1) {
        if ((u8)menuZoidBattleModeSingleTeam != 0 || ttl_vs_modeLR == 1) {
            if (flag_VsFarmPlayer2Icon == 3) {
                source = GetChild(((MenuArchive *)menu1p)->joints[3], 0, 3, 2, -1, -1);
            } else {
                return;
            }
            target = GetChild(((MenuArchive *)menu1p)->joints[5], 0, 0, -1, -1, -1);
            jobjCopyPos(source, target);
            HSD_JObjDispAll(target, 0, 7, 0);
        }
    }
}

void menu_sDispVsEntryPersonPartnerZoidPic(void)
{
#ifdef ZOIDS_PORT64
    // Insert the columns after the backdrop but before native cursors and lists.
    if (port_vs_ui) { port_gx_flush(); port_gfx_ui_mark(); }
#endif
    s32 a = 0;
    s32 b = 0;
    s16 c = 0;
    s32 d = 5;
    s32 e = 2;
    HSD_JObj *p = 0;
    HSD_JObj *q = 0;

    q = GetChild(((MenuArchive *)menu1p)->joints[6], 0, 0, 1, -1, -1);
    p = 0;
    if (menu_personp[IveSave[0].field_1600]) {
        p = GetChild(((MenuArchive *)menu_personp[IveSave[0].field_1600])->joints[0], 0, 0, -1, -1, -1);
    }
    jobjCopyPos(q, p);
#ifdef ZOIDS_PORT64
    if (port_vs_ui) port_publish_subtree(p,"vs_menu.pilot.0",-1,PIC_UNDERLAY,true);
    else
#endif
    jobjDispAll(p);
    q = GetChild(((MenuArchive *)menu1p)->joints[6], 0, 0, 2, -1, -1);
    p = GetChild(((MenuArchive *)menu_zoidp[port_vs_base_id(IveSave[0].field_15F4)])->joints[0], 0, 0, -1, -1, -1);
    if (p != NULL) {
        jobjCopyPos(q, p);
#ifdef ZOIDS_PORT64
        if (port_vs_ui) port_publish_subtree(p,"vs_menu.zoid.0",-1,PIC_UNDERLAY,true);
        else
#endif
        {
            port_vs_picture(IveSave[0].field_15F4);
            jobjDispAll(p);
            port_vs_picture(-1);
        }
    }
    q = GetChild(((MenuArchive *)menu1p)->joints[6], 0, 1, 1, -1, -1);
    p = 0;
    if (menu_personp[IveSave[1].field_1600]) {
        p = GetChild(((MenuArchive *)menu_personp[IveSave[1].field_1600])->joints[0], 0, 0, -1, -1, -1);
    }
    jobjCopyPos(q, p);
#ifdef ZOIDS_PORT64
    if (port_vs_ui) port_publish_subtree(p,"vs_menu.pilot.1",1,PIC_UNDERLAY,true);
    else
#endif
    jobjDispAll(p);
    q = GetChild(((MenuArchive *)menu1p)->joints[6], 0, 1, 2, -1, -1);
    p = GetChild(((MenuArchive *)menu_zoidp[port_vs_base_id(IveSave[1].field_15F4)])->joints[0], 0, 0, -1, -1, -1);
    if (p != NULL) {
        jobjCopyPos(q, p);
#ifdef ZOIDS_PORT64
        if (port_vs_ui) port_publish_subtree(p,"vs_menu.zoid.1",1,PIC_UNDERLAY,true);
        else
#endif
        {
            port_vs_picture(IveSave[1].field_15F4);
            jobjDispAll(p);
            port_vs_picture(-1);
        }
    }
}

void menu_sDispVsEntryPersonZoidStatus(void)
{
    s32 u0 = 0;
    s32 u1 = 2;
    s32 u2 = 0;
    s32 idx = 6;
    s32 p = 0;
    ZoidState *z = (ZoidState *)&((ZoidStateV2 *)Zoid)[6];
    s32 dead = 0;
    char text[40];

    p = 0;
    (void)dead;
    (void)dead;
    (void)dead;
    (void)dead;
    (void)dead;
    (void)dead;
    (void)dead;
#ifdef ZOIDS_PORT64
    if (!port_vs_ui)
#endif
    {
        jobjDispAll(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, p, -1, -1, -1));
        jobjDispAll(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, p, 7, -1, -1));
        putAscJobj(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, p, 0, 0, -1), 0, Tea_persondat[IveSave[0].field_1600].name);
        vs_zoid_label(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, p, 0, 1, -1), IveSave[0].field_15F4, Tea_zoiddat[IveSave[0].field_15F4].name, 16);
    }
    zdCalcFarm((ZoidState *)&((ZoidStateV2 *)Zoid)[0], 0, IveSave[0].zoid_slot, -1);
    menu_sDispVsEntryZoidStatusKind(0, 0, Tea_zoiddat[IveSave[0].field_15F4].field_66);
    // VS III places the defense joint (1) to the right of speed (2).
    menu_sDispVsEntryZoidStatusKind(0, 1, ZF(&((ZoidStateV2 *)Zoid)[0], s32, ZS_1DE4));
    menu_sDispVsEntryZoidStatusKind(0, 2, ZF(&((ZoidStateV2 *)Zoid)[0], s32, ZS_1DE8));
    zdCalcFarm((ZoidState *)&((ZoidStateV2 *)Zoid)[p], 0, IveSave[p].zoid_slot, IveSave[p].field_1600);
    z = (ZoidState *)&((ZoidStateV2 *)Zoid)[p];
#ifdef ZOIDS_PORT64
    port_vs_bp[p] = *(s32 *)((u8 *)z + ZS_1F94);
    if (!port_vs_ui)
#endif
    {
        sprintf(text, "%7d", *(s32 *)((u8 *)z + ZS_1F94));
        putAscJobjLR(GetChild(((MenuArchive *)menu1p)->joints[6], 0, p, 6, 0, -1), 2, text, 1);
    }
    p = 1;
#ifdef ZOIDS_PORT64
    if (!port_vs_ui)
#endif
    {
        jobjDisp(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, p, 7, -1, -1));
        if ((u8)menuZoidBattleModeSingleTeam == 0)
            jobjDispAll(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, p, 7, 1, -1));
        else
            jobjDispAll(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, p, 7, 0, -1));
        jobjDispAll(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, p, 0, -1, -1));
        jobjDispAll(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, p, 6, -1, -1));
        putAscJobj(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, p, 0, 0, -1), 0, Tea_persondat[IveSave[1].field_1600].name);
        vs_zoid_label(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, p, 0, 1, -1), IveSave[1].field_15F4, Tea_zoiddat[IveSave[1].field_15F4].name, 16);
    }
    zdCalcFarm((ZoidState *)&((ZoidStateV2 *)Zoid)[1], 1, IveSave[p].zoid_slot, -1);
    menu_sDispVsEntryZoidStatusKind(1, 0, Tea_zoiddat[IveSave[1].field_15F4].field_66);
    menu_sDispVsEntryZoidStatusKind(1, 1, ZF(&((ZoidStateV2 *)Zoid)[1], s32, ZS_1DE4));
    menu_sDispVsEntryZoidStatusKind(1, 2, ZF(&((ZoidStateV2 *)Zoid)[1], s32, ZS_1DE8));
    zdCalcFarm((ZoidState *)&((ZoidStateV2 *)Zoid)[p], 1, IveSave[p].zoid_slot, IveSave[p].field_1600);
    z = (ZoidState *)&((ZoidStateV2 *)Zoid)[p];
#ifdef ZOIDS_PORT64
    port_vs_bp[p] = *(s32 *)((u8 *)z + ZS_1F94);
    if (port_vs_ui) return;
#endif
    sprintf(text, "%7d", *(s32 *)((u8 *)z + ZS_1F94));
    putAscJobjLR(GetChild(((MenuArchive *)menu1p)->joints[6], 0, p, 6, 0, -1), 2, text, 1);
}

void menu_sDispVsEntryZoidStatusKind(s32 kind, s32 row, s32 value)
{
    s32 a = 0;
    f32 f = 0.0f;
    char text[8];
    s32 b = 0;
    s32 idx = 6;
    register s32 dead = 0;

#ifdef ZOIDS_PORT64
    port_vs_stat[kind][row] = value;
    if (port_vs_ui) return;
#endif
    jobjDispAll(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, kind, row + 3, -1, -1));
    sprintf(text, lit_3586, value);
    putAscJobj(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, kind, row + 3, 0, -1), 2, text);
}

void menu_sDispVsEntryPilotZoidList(void)
{
    s32 dead1 = 6;
    s32 dead2 = 0;
    s16 i = 0;
    HSD_JObj *dst = 0;
    HSD_JObj *src = 0;

    if (flag_menuvsentzoid[vsman] == 1 || flag_menuvsenthuman[vsman] == 1) {
        jobjDispAll(GetChild(((MenuArchive *)menu1p)->joints[9], 0, vsman, -1, -1, -1));
    }
    if (menuvsmode[vsman] == vsman + 4 && flag_menuvsenthuman[vsman] != 0) {
        i = 0;
        for (i = 0; i < IveSave[vsman].person_count; i++) {
            if (menufarmst[vsman + 4] <= i && i - menufarmst[vsman + 4] <= menufarmmh[vsman + 4] - 1) {
                menu_sDispVsEntryPersonListDisp(IveSave[vsman].persons[i], i - menufarmst[vsman + 4]);
            }
        }
        src = GetChild(((MenuArchive *)menu1p)->joints[9], 0, vsman, 3, menufarmsl[vsman + 4], -1);
        dst = GetChild(((MenuArchive *)menu1p)->joints[7], 0, 1, -1, -1, -1);
        jobjCopyPos(src, dst);
        jobjDisp(dst);
    }
    if (menuvsmode[vsman] == vsman + 6 && flag_menuvsentzoid[vsman] != 0) {
        i = 0;
        for (i = 0; i < IveSave[vsman].owned_zoid_count; i++) {
            if (menufarmst[vsman + 6] <= i && i - menufarmst[vsman + 6] <= menufarmmh[vsman + 6] - 1) {
                menu_sDispVsEntryZoidListDisp(IveSave[vsman].owned_zoids[i], i - menufarmst[vsman + 6]);
            }
        }
        src = GetChild(((MenuArchive *)menu1p)->joints[9], 0, vsman, 3, menufarmsl[vsman + 6], -1);
        dst = GetChild(((MenuArchive *)menu1p)->joints[7], 0, 1, -1, -1, -1);
        jobjCopyPos(src, dst);
        jobjDisp(dst);
    }
}

void menu_sDispVsEntryPersonListDisp(s16 idx, s16 y)
{
    s16 a = 0;
    s16 b = 0;
    s16 c = 0;
    char text[0x50];
    s32 d = 0;
    HSD_JObj *src = 0;
    HSD_JObj *dst = 0;
    s32 dead1 = 0;
    s32 dead2 = 0;

    dead1 = 0;
    dead2 = 0;
    if (flag_menuvsenthuman[vsman] != 0) {
        if (idx == -1) {
            return;
        }
        src = GetChild(((MenuArchive *)menu1p)->joints[9], 0, vsman, 3, y, -1);
        dst = GetChild(((MenuArchive *)menu1p)->joints[8], 0, 0, -1, -1, -1);
        jobjCopyPos(src, dst);
        HSD_JObjDispAll(dst, 0, 7, 0);
        src = GetChild(((MenuArchive *)menu1p)->joints[8], 0, 0, -1, -1, -1);
        dst = 0;
        if (menu_personp[idx] != 0) {
            dst = GetChild(((MenuArchive *)menu_personp[idx])->joints[0], 0, 1, -1, -1, -1);
        }
        jobjCopyPos(src, dst);
        jobjDispAll(dst);
        sprintf(text, lit_3646, Tea_persondat[idx].name);
        putAscJobj(src, 0, text);
    }
}

void menu_sDispVsEntryZoidListDisp(s16 idx, s16 row)
{
    s16 a = 0;
    s16 b = 0;
    s16 c = 0;
    s32 d = 0;
    char text[0x50];
    HSD_JObj *src = 0;
    HSD_JObj *dst = 0;
    s32 dead1 = 0;
    s32 dead2 = 0;

    dead1 = 0;
    dead2 = 0;
    if (flag_menuvsentzoid[vsman] != 0) {
        src = GetChild(((MenuArchive *)menu1p)->joints[9], 0, vsman, 3, row, -1);
        dst = GetChild(((MenuArchive *)menu1p)->joints[8], 0, 0, -1, -1, -1);
        jobjCopyPos(src, dst);
        HSD_JObjDispAll(dst, 0, 7, 0);
        src = GetChild(((MenuArchive *)menu1p)->joints[8], 0, 0, -1, -1, -1);
        dst = GetChild(((MenuArchive *)menu_zoidp[port_vs_base_id(idx)])->joints[0], 0, 1, -1, -1, -1);
        jobjCopyPos(src, dst);
        port_vs_picture(idx);
        HSD_JObjDispAll(dst, 0, 7, 0);
        port_vs_picture(-1);
        sprintf(text, lit_3646, Tea_zoiddat[idx].name);
        vs_zoid_label(src, idx, text, 13);
    }
}

void menu_sDispVsEntryPersonPartnerZoidSelectFrame(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { menu_sDispVsEntryPersonPartnerZoidSelectFrame_vs3(); return; }
#endif
    s32 z1 = 0;
    s32 z2 = 0;
    s16 z3 = 0;
    s16 z4 = 1;
    HSD_JObj *joint2 = (HSD_JObj *)NULL;
    s16 idx = 0;
    HSD_JObj *joint1 = (HSD_JObj *)NULL;

    if (menuvsmode[vsman] == vsman) {
        if ((u8)menuZoidBattleModeSingleTeam == 0) {
            if (ttl_vs_modeLR != vsman)
                goto end;
        }
        if (menufarmcl[menuvsmode[vsman]] == 0) {
            idx = 1;
        } else {
            if (menufarmcl[menuvsmode[vsman]] == 2) {
                idx = 2;
            } else {
                return;
            }
        }
        joint1 = GetChild(((MenuArchive *)menu1p)->joints[6], 0, vsman, idx, -1, -1);
        joint2 = GetChild(((MenuArchive *)menu1p)->joints[7], 0, 0, -1, -1, -1);
        jobjCopyPos(joint1, joint2);
        HSD_JObjDisp(joint2, 0, 7, 0);
    }
end:
    ;
}

void menu_TITLE_dispVsEntry(s32 mode)
{
    s16 i = 0;

    i = 1;
    menuanmend = 0;
    menutitleanm[0].mode = 1;
    for (; i < 7; i++) {
        menutitleanm[i].mode = 1;
    }
    if (mode == 1) {
        menutitleanm[0].state = 0;
        i = 1;
        for (; i < 7; i++) {
            menutitleanm[i].state = 0;
        }
    } else {
        menutitleanm[0].state = 2;
        i = 1;
        for (; i < 7; i++) {
            menutitleanm[i].state = 2;
        }
    }
    while (menuanmend == 0) {
        menu_sDispVsEntry();
    }
    menuanmend = 0;
}
s32 menufncZoidVsMenuEntry(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return menufncZoidVsMenuEntry_vs3();
#endif
    s32 u0 = 0;
    s32 u1 = 0;
    s32 u2 = -240;
    s32 u3 = 0;
    s32 u4 = 0;
    u8 u5 = 0;
    s32 i = 0;
    s32 j = 0;
    s32 a = 1;
    s32 b = 1;
    u8 map = 0;
    u8 f28 = 0;
    s16 d0 = 0;
    s32 d1 = 0;
    s16 gt = 0;
    s32 d2 = 0;
    s32 d3 = 0;
    s16 pl = 0;
    s16 side = 0;
    s16 single = 0;

    menuCursor = 0;
    menuParticles = 0;
    menuvsmode[0] = 0;
    menuvsmode[1] = 1;
    ttl_HaveSortHuman(0);
    ttl_HaveSortHuman(1);
    for (i = 0; i < 20; i++) {
        menumodeanm[i] = 0;
    }
    for (i = 0; i < 20; i++) {
        j = vsman;
        menufarmanm[i] = 0;
    }
    OSReport("VS ENTRY\n");
    vsyncN = 0;
    menuSetTitle(1);
    menuSetTitleButton(0x65);
    TEA_setvsync();
    menufarmmode = 1;
    menufarmcl[0] = 0;
    menufarmsl[0] = 0;
    menufarmst[0] = 0;
    menufarmmh[0] = 4;
    menufarmmn[0] = 4;
    menufarmcl[1] = 0;
    menufarmsl[1] = 0;
    menufarmst[1] = 0;
    menufarmmh[1] = 4;
    menufarmmn[1] = 4;
    menufarmcl[2] = 0;
    menufarmsl[2] = 0;
    menufarmst[2] = 0;
    menufarmmh[2] = 4;
    menufarmmn[2] = 4;
    menufarmcl[3] = 0;
    menufarmsl[3] = 0;
    menufarmst[3] = 0;
    menufarmmh[3] = 4;
    menufarmmn[3] = 4;
    menufarmsl[4] = 0;
    menufarmmn[4] = IveSave[0].person_count;
    menufarmst[4] = -1;
    menufarmmh[4] = 4;
    menufarmsl[5] = 0;
    menufarmmn[5] = IveSave[1].person_count;
    menufarmst[5] = -1;
    menufarmmh[5] = 4;
    menufarmsl[6] = IveSave[0].zoid_slot;
    menufarmmn[6] = IveSave[0].owned_zoid_count;
    menufarmst[6] = -1;
    menufarmmh[6] = 4;
    menufarmsl[7] = IveSave[1].zoid_slot;
    menufarmmn[7] = IveSave[1].owned_zoid_count;
    menufarmst[7] = -1;
    menufarmmh[7] = 4;
    menufarmmh[4] = IveSave[0].person_count;
    if (menufarmmh[4] >= 4)
        menufarmmh[4] = 4;
    menufarmmn[4] = IveSave[0].person_count;
    menufarmmh[5] = IveSave[0].person_count;
    if (menufarmmh[5] >= 4)
        menufarmmh[5] = 4;
    menufarmmn[5] = IveSave[1].person_count;
    pl = 0;
    if (IveSave[pl].owned_zoid_count > menufarmmn[pl + 6])
        menufarmmn[pl + 6] = IveSave[pl].owned_zoid_count;
    if (menufarmmn[pl + 6] < menufarmmh[pl + 6])
        menufarmmh[pl + 6] = menufarmmn[pl + 6];
    pl = 1;
    if (IveSave[pl].owned_zoid_count < menufarmmh[pl + 6])
        menufarmmh[pl + 6] = IveSave[pl].owned_zoid_count;
    if (menufarmmn[pl + 6] < menufarmmh[pl + 6])
        menufarmmh[pl + 6] = menufarmmn[pl + 6];
    flag_menuvsenthuman[0] = 0;
    flag_menuvsenthuman[1] = 0;
    flag_menuvsentzoid[0] = 0;
    flag_menuvsentzoid[1] = 0;
    vsman = 0;
    flag_VsEntryLoadButton[vsman].b = 2;
    flag_VsEntryLoadButton[vsman].a = 1;
    vsman = 1;
    flag_VsEntryLoadButton[vsman].b = 2;
    flag_VsEntryLoadButton[vsman].a = 1;
    menucuranm[0] = 1;
    menuSetTitle(1);
    menuSetTitleButton(0x65);
    OSReport("VS ENTRY ST\n");
    for (;;) {
        sPadAll();
        if ((u8)menuZoidBattleModeSingleTeam == 0)
            sPad2->field_47 = 0;
        for (vsman = 0; vsman < 2; vsman++) {
            if ((u8)menuZoidBattleModeSingleTeam == 0) {
                if (vsman >= 1)
                    continue;
                if (menuvsmode[vsman] <= 1) {
                    if (sPad1->field_5A)
                        ttl_vs_modeLR = 1;
                    if (sPad1->field_59 && menuvsmode[1] != 5 && menuvsmode[1] != 7)
                        ttl_vs_modeLR = 0;
                }
            } else {
                ttl_vs_modeLR = vsman;
            }
            if (vsman == 0) {
                menufarmcl[menuvsmode[ttl_vs_modeLR]] = TEA_menufnc(&menufarmsl[menuvsmode[ttl_vs_modeLR]], &menufarmst[menuvsmode[ttl_vs_modeLR]], menufarmmn[menuvsmode[ttl_vs_modeLR]], menufarmmh[menuvsmode[ttl_vs_modeLR]]);
                if (menuvsmode[ttl_vs_modeLR] == ttl_vs_modeLR) {
                    if (ttl_vs_modeLR == 0) {
                        if (menufarmcl[menuvsmode[ttl_vs_modeLR]] == 1)
                            flag_VsFarmPlayer1Icon = 5;
                        else if (menufarmcl[menuvsmode[ttl_vs_modeLR]] == 3)
                            flag_VsFarmPlayer1Icon = 4;
                        else
                            flag_VsFarmPlayer1Icon = -1;
                    } else {
                        if (menufarmcl[menuvsmode[ttl_vs_modeLR]] == 1)
                            flag_VsFarmPlayer2Icon = 5;
                        else if (menufarmcl[menuvsmode[ttl_vs_modeLR]] == 3)
                            flag_VsFarmPlayer2Icon = 4;
                        else
                            flag_VsFarmPlayer2Icon = -1;
                    }
                } else if (ttl_vs_modeLR == 0) {
                    flag_VsFarmPlayer1Icon = -1;
                } else {
                    flag_VsFarmPlayer2Icon = -1;
                }
                if (sPad1->field_47) {
                    if ((u8)menuZoidBattleModeSingleTeam == 0) {
                        detSaveNoSet(ttl_vs_modeLR);
                        ttl_vsent_detailsetparam(ttl_vs_modeLR);
                    } else if (ttl_vs_modeLR == 0) {
                        detSaveNoSet(0);
                        ttl_vsent_detailsetparam(0);
                    }
                }
            }
            if (vsman == 1) {
                if ((u8)menuZoidBattleModeSingleTeam == 0)
                    menufarmcl[menuvsmode[vsman]] = TEA_menufnc(&menufarmsl[menuvsmode[vsman]], &menufarmst[menuvsmode[vsman]], menufarmmn[menuvsmode[vsman]], menufarmmh[menuvsmode[vsman]]);
                if ((u8)menuZoidBattleModeSingleTeam == 1)
                    menufarmcl[menuvsmode[vsman]] = TEA_menufnc2p((sptr)&menufarmsl[menuvsmode[vsman]], (sptr)&menufarmst[menuvsmode[vsman]], menufarmmn[menuvsmode[vsman]], menufarmmh[menuvsmode[vsman]]);
                if (menuvsmode[vsman] == 1) {
                    if (menufarmcl[menuvsmode[vsman]] == 1)
                        flag_VsFarmPlayer2Icon = 5;
                    else if (menufarmcl[menuvsmode[vsman]] == 3)
                        flag_VsFarmPlayer2Icon = 4;
                    else
                        flag_VsFarmPlayer2Icon = -1;
                } else {
                    flag_VsFarmPlayer2Icon = -1;
                }
                if (sPad2->field_47) {
                    if ((u8)menuZoidBattleModeSingleTeam == 0) {
                        sPad2->field_47 = 0;
                    } else {
                        detSaveNoSet(1);
                        ttl_vsent_detailsetparam(1);
                    }
                }
            }
            if ((sPad1->field_57 && vsman == 0) || (sPad1->field_58 && vsman == 0))
                ttl_vsent_setparamdispobjct();
            if ((sPad2->field_57 && vsman == 1) || (sPad2->field_58 && vsman == 1))
                ttl_vsent_setparamdispobjct();
            if (sPad1->field_5A && (u8)menuZoidBattleModeSingleTeam == 0)
                ttl_vsent_setparamdispobjct();
            if (sPad1->field_59 && (u8)menuZoidBattleModeSingleTeam == 0)
                ttl_vsent_setparamdispobjct();
            if ((sPad1->field_5E && vsman == 0) || (sPad2->field_5E && vsman == 1)) {
                side = vsman;
                if ((u8)menuZoidBattleModeSingleTeam == 0)
                    side = ttl_vs_modeLR;
                if (menuvsmode[side] == side + 4) {
                    SeCancel();
                    menuvsmode[side] = (s32)side;
                    flag_menuvsenthuman[side] = 0;
                } else if (menuvsmode[side] == side + 6) {
                    SeCancel();
                    menuvsmode[side] = (s32)side;
                    flag_menuvsentzoid[side] = 0;
                } else if (menuvsmode[ttl_vs_modeLR] == ttl_vs_modeLR) {
                    SeCancel();
                    menufarmcl[menuvsmode[ttl_vs_modeLR]] = 3;
                    menufarmsl[menuvsmode[ttl_vs_modeLR]] = 3;
                    menufarmst[menuvsmode[ttl_vs_modeLR]] = 0;
                    ttl_vsent_setparamdispobjct();
                }
            } else if ((sPad1->pressed_a && vsman == 0) || (sPad2->pressed_a && vsman == 1)) {
                switch (menuvsmode[ttl_vs_modeLR]) {
                case 0:
                case 1:
                    SeRet();
                    pl = ttl_vs_modeLR;
                    if (menufarmcl[menuvsmode[ttl_vs_modeLR]] == 0) {
                        if ((u8)menuZoidBattleModeSingleTeam == 0) {
                            menuvsmode[menuvsmode[ttl_vs_modeLR]] = ttl_vs_modeLR + 4;
                            flag_menuvsenthuman[ttl_vs_modeLR] = 1;
                        } else {
                            menuvsmode[menuvsmode[ttl_vs_modeLR]] = ttl_vs_modeLR + 4;
                            flag_menuvsenthuman[ttl_vs_modeLR] = 1;
                        }
                    } else if (menufarmcl[ttl_vs_modeLR] == 2) {
                        menuvsmode[ttl_vs_modeLR] = ttl_vs_modeLR + 6;
                        flag_menuvsentzoid[ttl_vs_modeLR] = 1;
                    } else if (menufarmcl[ttl_vs_modeLR] == 1) {
                        menuvsmode[0] = 0;
                        flag_menuvsentzoid[0] = 0;
                        menuvsmode[1] = 1;
                        flag_menuvsentzoid[1] = 0;
                        flag_menuvsenthuman[0] = 0;
                        flag_menuvsenthuman[1] = 0;
                        menu_sDispVsEntry();
                        GameMode.field_2C = 0;
                        gt = GameMode.game_type = 2;
                        GameMode.game_type = 1;
                        map = GameMode.map;
                        f28 = GameMode.field_28;
                        if ((u8)menuZoidBattleModeSingleTeam == 0) {
                            a = 1;
                            b = 0;
                        } else if (ttl_vs_modeLR == 0) {
                            a = 1;
                            b = 0;
                        } else {
                            a = 0;
                            b = 1;
                        }
                        if (a)
                            menusaveloadslot = 0;
                        else
                            menusaveloadslot = 1;
                        if (!TEA_mcChkSlotZoid(menusaveloadslot)) {
                            OSReport("SaveLoad\x96\xb3\x82\xb5\n");
                            menuvsmode[0] = 0;
                            flag_menuvsentzoid[0] = 0;
                            menuvsmode[1] = 1;
                            flag_menuvsentzoid[1] = 0;
                            flag_menuvsenthuman[0] = 0;
                            flag_menuvsenthuman[1] = 0;
                            vsman = 2;
                            GameMode.game_type = 2;
                            break;
                        }
                        if (MemCardStatus[menusaveloadslot] != 0) {
                            OSReport("SaveLoad\x96\xb3\x82\xb5" "2\n");
                            TEA_mcMsg(menusaveloadslot, menusaveloadslot + 0x47c);
                            menuvsmode[0] = 0;
                            flag_menuvsentzoid[0] = 0;
                            menuvsmode[1] = 1;
                            i = vsman;
                            i = 0;
                            flag_menuvsentzoid[1] = 0;
                            flag_menuvsenthuman[0] = 0;
                            flag_menuvsenthuman[1] = 0;
                            vsman = 2;
                            GameMode.game_type = 2;
                            break;
                        }
                        menu_TITLE_dispVsEntry(0);
                        single = (u8)menuZoidBattleModeSingleTeam;
                        if (ttlMenuBatSaveLoad1P2P(0, a, b)) {
                            GameMode.game_type = 2;
                            OSReport("SaveLoadEnd\n");
                            IveSave[pl].owned_zoid_count = IveSave[2].owned_zoid_count;
                            for (j = 0; j < 30; j++) {
                                IveSave[pl].owned_zoids[j] = IveSave[2].owned_zoids[j];
                            }
                            for (i = 0; i < 30; i++) {
                                for (j = 0; j < 28; j++) {
                                    IveSave[pl].zoid_parts[i][j] = IveSave[2].zoid_parts[i][j];
                                    IveSave[pl].part_colors[i][j] = IveSave[2].part_colors[i][j];
                                }
                                for (j = 0; j < 3; j++) {
                                    IveSave[pl].zoid_field_11DA[i][j] = IveSave[2].zoid_field_11DA[i][j];
                                }
                                IveSave[pl].zoid_field_119E[i] = IveSave[2].zoid_field_119E[i];
                                IveSave[pl].zoid_color[i] = IveSave[2].zoid_color[i];
                            }
                            IveSave[pl].field_15F4 = IveSave[2].field_15F4;
                            IveSave[pl].zoid_slot = IveSave[2].zoid_slot;
                            IveSave[pl].field_15F8 = IveSave[2].field_15F8;
                            IveSave[pl].field_15FA = IveSave[2].field_15FA;
                            IveSave[pl].partner_slot = IveSave[2].partner_slot;
                            IveSave[pl].field_15FE = IveSave[2].field_15FE;
                            IveSave[pl].zoid_list_count = IveSave[2].zoid_list_count;
                            IveSave[pl].zoid_list_count = IveSave[2].zoid_list_count;
                            IveSave[pl].zoid_list_count = IveSave[2].zoid_list_count;
                            for (i = 0; i < 150; i++) {
                                IveSave[pl].zoid_list[i] = IveSave[2].zoid_list[i];
                            }
                            for (i = 0; i < 150; i++) {
                                IveSave[pl].zoid_got[i] = IveSave[2].zoid_got[i];
                            }
                            menufarmmh[pl + 6] = 4;
                            menufarmmn[pl + 6] = IveSave[pl].owned_zoid_count;
                            if (IveSave[pl].owned_zoid_count > menufarmmn[pl + 6])
                                menufarmmn[pl + 6] = IveSave[pl].owned_zoid_count;
                            if (IveSave[pl].owned_zoid_count < menufarmmh[pl + 6])
                                menufarmmh[pl + 6] = IveSave[pl].owned_zoid_count;
                            for (j = 0; j < IveSave[2].person_count; j++) {
                                IveSave[pl].persons[j] = IveSave[2].persons[j];
                            }
                            IveSave[pl].person_count = IveSave[2].person_count;
                            menufarmmh[pl + 4] = IveSave[2].person_count;
                            if (menufarmmh[pl + 4] >= 4)
                                menufarmmh[pl + 4] = 4;
                            menufarmmn[pl + 4] = IveSave[2].person_count;
                            menufarmsl[4] = 0;
                            menufarmcl[4] = 0;
                            menufarmst[4] = 0;
                            IveSave[pl].field_1600 = IveSave[pl].persons[0];
                            menufarmsl[5] = 0;
                            menufarmcl[5] = 0;
                            menufarmst[5] = 0;
                            IveSave[pl].field_1600 = IveSave[pl].persons[0];
                            GameMode.map = map;
                            GameMode.field_28 = f28;
                            GameMode.game_type = gt;
                            GameMode.win = 0;
                            sCamNN2 = 2;
                            sCamNN = 2;
                            menuSetTitle(1);
                            menuSetTitleButton(0x65);
                            GameMode.game_type = 2;
                            menufarmcl[pl + 6] = 0;
                            menufarmst[pl + 6] = 0;
                            menufarmsl[pl + 6] = 0;
                            IveSave[pl].zoid_slot = menufarmcl[pl + 6];
                            IveSave[pl].field_15F4 = IveSave[pl].owned_zoids[IveSave[pl].zoid_slot];
                            flag_menuvsentzoid[0] = 0;
                            flag_menuvsentzoid[1] = 0;
                            menuvsmode[0] = 0;
                            menuvsmode[1] = 1;
                            *(u8 *)&menuZoidBattleModeSingleTeam = single;
                            *(s8 *)&IveSave[pl].single_team = single;
                        } else {
                            GameMode.game_type = 2;
                            menuSetTitle(1);
                            menuSetTitleButton(0x65);
                            menuvsmode[0] = 0;
                            menuvsmode[1] = 1;
                            sPad1->pressed_a = 0;
                            sPad2->pressed_a = 0;
                            GameMode.map = map;
                            GameMode.field_28 = f28;
                            GameMode.game_type = gt;
                            *(u8 *)&menuZoidBattleModeSingleTeam = single;
                            *(s8 *)&IveSave[pl].single_team = single;
                            if (single == 0)
                                GameMode.game_type = 3;
                            if (single == 1)
                                GameMode.game_type = 2;
                            break;
                        }
                        GameMode.game_type = gt;
                        if (single == 0)
                            GameMode.game_type = 3;
                        if (single == 1)
                            GameMode.game_type = 2;
                        menuSetTitle(1);
                        menuSetTitleButton(11);
                    } else if (menufarmcl[pl] == 3) {
                        menu_TITLE_dispVsEntry(0);
                        detSaveNoSet(0);
#ifdef ZOIDS_PORT64
                        if (!PORT_IS_VS3) {
                            PortVsMenu hidden = {};
                            hidden.screen = PORT_VS_MENU_NONE;
                            for (s32 i = 0; i < PORT_VS_MENU_GUIDES; ++i) hidden.guides[i] = -1;
                            port_ui_vs_menu(&hidden);
                        }
#endif
                        return 8;
                    }
                    break;
                case 2:
                    SeRet();
                    break;
                case 4:
                    SeRet();
                    IveSave[ttl_vs_modeLR].field_1600 = IveSave[ttl_vs_modeLR].persons[menufarmcl[4]];
                    flag_menuvsenthuman[ttl_vs_modeLR] = 0;
                    menuvsmode[ttl_vs_modeLR] = 0;
                    TEA_VoiceOn((u8)IveSave[ttl_vs_modeLR].field_1600, 1);
                    break;
                case 5:
                    SeRet();
                    IveSave[ttl_vs_modeLR].field_1600 = IveSave[ttl_vs_modeLR].persons[menufarmcl[5]];
                    flag_menuvsenthuman[ttl_vs_modeLR] = 0;
                    menuvsmode[ttl_vs_modeLR] = 1;
                    TEA_VoiceOn((u8)IveSave[ttl_vs_modeLR].field_1600, 1);
                    break;
                case 6:
                    SeRet();
                    IveSave[ttl_vs_modeLR].zoid_slot = menufarmcl[6];
                    IveSave[ttl_vs_modeLR].field_15F4 = IveSave[ttl_vs_modeLR].owned_zoids[IveSave[ttl_vs_modeLR].zoid_slot];
                    flag_menuvsentzoid[ttl_vs_modeLR] = 0;
                    menuvsmode[ttl_vs_modeLR] = 0;
                    break;
                case 7:
                    SeRet();
                    IveSave[ttl_vs_modeLR].zoid_slot = menufarmcl[7];
                    IveSave[ttl_vs_modeLR].field_15F4 = IveSave[ttl_vs_modeLR].owned_zoids[IveSave[ttl_vs_modeLR].zoid_slot];
                    flag_menuvsentzoid[ttl_vs_modeLR] = 0;
                    menuvsmode[ttl_vs_modeLR] = 1;
                    break;
                }
            }
        }
        menu_sDispVsEntry();
        d0 = 0;
        d1 = 0;
        d2 = 0;
        d3 = 0;
    }
}
#undef lit_9558
#define lit_9558 "VS ENTRY\n"
#undef lit_9559
#define lit_9559 "VS ENTRY ST\n"
#undef lit_9560
#define lit_9560 "SaveLoad\x96\xb3\x82\xb5\n"
#undef lit_9561
#define lit_9561 "SaveLoad\x96\xb3\x82\xb5" "2\n"
#undef lit_9562
#define lit_9562 "SaveLoadEnd\n"

void ttl_vsent_detailsetparam(s16 side)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ttl_vsent_detailsetparam_vs3(side); return; }
#endif
    s16 a = side;

    if (ttl_vs_modeLR == 0 && sPad2->field_47 == 0) {
        if (menuvsmode[ttl_vs_modeLR] == 0) {
            if (menufarmcl[menuvsmode[ttl_vs_modeLR]] == 0) {
                detPerson(IveSave[ttl_vs_modeLR].field_1600);
            }
            if (menufarmcl[menuvsmode[ttl_vs_modeLR]] == 1) {
                menuDetailMode = 0;
            }
            if (menufarmcl[menuvsmode[ttl_vs_modeLR]] == 2) {
                detCustm(IveSave[ttl_vs_modeLR].zoid_slot);
            }
            if (menufarmcl[menuvsmode[ttl_vs_modeLR]] == 3) {
                menuDetailMode = 0;
            }
        }
        if (menuvsmode[ttl_vs_modeLR] == 4) {
            detPerson(IveSave[ttl_vs_modeLR].persons[menufarmcl[4]]);
        }
        if (menuvsmode[ttl_vs_modeLR] == 6) {
            detCustm(menufarmcl[6]);
        }
    }
    if (ttl_vs_modeLR == 1) {
        if (menuvsmode[ttl_vs_modeLR] == 1) {
            if (menufarmcl[menuvsmode[ttl_vs_modeLR]] == 0) {
                detPerson(IveSave[ttl_vs_modeLR].field_1600);
            }
            if (menufarmcl[menuvsmode[ttl_vs_modeLR]] == 1) {
                menuDetailMode = 0;
            }
            if (menufarmcl[menuvsmode[ttl_vs_modeLR]] == 2) {
                detCustm(IveSave[1].zoid_slot);
            }
            if (menufarmcl[menuvsmode[ttl_vs_modeLR]] == 3) {
                menuDetailMode = 0;
            }
        }
        if (menuvsmode[ttl_vs_modeLR] == 5) {
            detPerson(IveSave[ttl_vs_modeLR].persons[menufarmcl[5]]);
        }
        if (menuvsmode[ttl_vs_modeLR] == 7) {
            detCustm(menufarmcl[7]);
        }
    }
}

void ttl_vsent_setparamdispobjct(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ttl_vsent_setparamdispobjct_vs3(); return; }
#endif
    if ((u8)menuZoidBattleModeSingleTeam == 0) {
        if (menuvsmode[ttl_vs_modeLR] == 0) {
            if (menufarmcl[ttl_vs_modeLR] == 1) {
                flag_VsEntryLoadButton[ttl_vs_modeLR].b = 3;
                flag_VsEntryLoadButton[ttl_vs_modeLR].a = 1;
            } else {
                flag_VsEntryLoadButton[ttl_vs_modeLR].b = 2;
                flag_VsEntryLoadButton[ttl_vs_modeLR].a = 1;
            }
            flag_VsEntryLoadButton[1].b = 2;
            flag_VsEntryLoadButton[1].a = 1;
        }
        if (menuvsmode[ttl_vs_modeLR] == 1) {
            if (menufarmcl[ttl_vs_modeLR] == 1) {
                flag_VsEntryLoadButton[ttl_vs_modeLR].b = 3;
                flag_VsEntryLoadButton[ttl_vs_modeLR].a = 1;
            } else {
                flag_VsEntryLoadButton[ttl_vs_modeLR].b = 2;
                flag_VsEntryLoadButton[ttl_vs_modeLR].a = 1;
            }
            flag_VsEntryLoadButton[0].b = 2;
            flag_VsEntryLoadButton[0].a = 1;
        }
        printf("SingleMode=%d LR=%d vsmode=%d cl=%d \n", (u8)menuZoidBattleModeSingleTeam, ttl_vs_modeLR, menuvsmode[ttl_vs_modeLR], menufarmcl[ttl_vs_modeLR]);
    } else {
        if (menuvsmode[ttl_vs_modeLR] == ttl_vs_modeLR) {
            if (menufarmcl[ttl_vs_modeLR] == 1) {
                flag_VsEntryLoadButton[ttl_vs_modeLR].b = 3;
                flag_VsEntryLoadButton[ttl_vs_modeLR].a = 1;
            } else {
                flag_VsEntryLoadButton[ttl_vs_modeLR].b = 2;
                flag_VsEntryLoadButton[ttl_vs_modeLR].a = 1;
            }
        }
    }
}
#undef lit_9623
#define lit_9623 "SingleMode=%d LR=%d vsmode=%d cl=%d \n"

}
