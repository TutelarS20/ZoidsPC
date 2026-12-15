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
#include "../../port/src/localization.h"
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
#define lit_5756 "%7d"

void detSaveNoSet(s16 no)
{
    detSaveNo = no;
}

void detCustm(s32 no)
{
    detZoidCstm = no;
    menuDetailMode = 1;
}

static const char *detail_zoid_name(int type)
{
    const char *name = Tea_zoiddat[type].name;
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) {
        const char *translated = port_name_translation("zoid", type, name, nullptr);
        if (translated) return translated;
    }
#endif
    return name;
}

static const char *detail_special_name(int part)
{
    if (part <= 0 || part >= 450) return "Full Burst";
    const auto &data = Tea_partsdat[part];
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) {
        const char *translated = port_name_translation("part", part, data.name,
                                                       data.short_name[0] ? data.short_name : nullptr);
        if (translated) return translated;
    }
#endif
    return data.name;
}

void detZoid(s32 no)
{
    detZoidn = no;
    menuDetailMode = 2;
}
static void menu_sDispDetailArt(HSD_JObj *root, int count, bool default_pass = false)
{
#ifdef ZOIDS_PORT64
    HSD_JObj *rows[9] = {};
    void *art[9] = {};
    if (PORT_IS_VS3 && port_menu_capture_on()) {
        HSD_CObj *camera = ((MenuArchive *)menu1p)->cobj;
        for (int i = 0; i < count; ++i) {
            HSD_JObj *row = GetChild(root, 0, 2, i, -1, -1);
            HSD_JObj *value = GetChild(row, 0, 0, -1, -1, -1);
            PortDetailParameter label = {};
            f32 end_x, end_y;
            if (row && row->display_object &&
                port_joint_screen(row, camera, &label.x, &label.y) &&
                port_joint_screen(value, camera, &end_x, &end_y) && end_x > label.x) {
                label.row = i;
                label.width = end_x - label.x - 66;
                if (label.width > 0 && port_detail_parameter_publish(&label)) {
                    rows[i] = row;
                    art[i] = row->display_object;
                    row->display_object = 0;
                }
            }
        }
    }
#endif
    if (default_pass)
        jobjDispAll(root);
    else
        HSD_JObjDispAll(root, 0, 7, 0);
#ifdef ZOIDS_PORT64
    for (int i = 0; i < count; ++i)
        if (rows[i])
            rows[i]->display_object = art[i];
#endif
}

static void menu_sDispDetailComment(char *text, HSD_JObj *first, HSD_JObj *last,
                                   GXColor ink, GXColor shadow, s32 alpha, s32 flags, int source_id)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3 && menu1p && text && text[0]) {
        PortDetailComment comment = {};
        comment.source_id = source_id;
        HSD_CObj *camera = ((MenuArchive *)menu1p)->cobj;
        if (port_joint_screen(first, camera, &comment.x0, &comment.y0) &&
            port_joint_screen(last, camera, &comment.x1, &comment.y1)) {
            const int limit = menuDetailMode <= 2 ? sizeof(Tea_zoiddat[0].name) - 0x1f :
                                                   sizeof(comment.text) - 1;
            sprintf(comment.text, "%.*s", limit, text);
            if (port_detail_comment_publish(&comment))
                return;
        }
    }
#endif
    sPutFontRect(text, first, last, ink, shadow, alpha, flags);
}

void menu_sDispDetailSetting(f32 a, f32 b)
{
    s32 font = 2;
    s16 idx = 0;
    HSD_JObj *j1 = 0;
    HSD_JObj *j2 = 0;
    HSD_JObj *root;
    s32 partno;
    s16 i;
    s32 dead1 = 0;
    s32 dead2 = 0;
    ZoidState *zoid = (ZoidState *)((u8 *)Zoid + (detSaveNo + 6) * sizeof(ZoidStateV2));
    s32 calc;
    s16 zid;
    s32 dead3 = 0;
    char text[0x3C];
    GXColor white = {255, 255, 255, 255};
    GXColor black = {0, 0, 0, 0};

    if (menu_detail1p != (void *)0) {
        root = ((MenuArchive *)menu_detail1p)->joints[0];
        if (root != 0) {
            calc = zdCalcFarm((ZoidState *)((u8 *)Zoid + (detSaveNo + 6) * sizeof(ZoidStateV2)), detSaveNo, detZoidCstm, detZoidPerson);
            zid = *(s32 *)((u8 *)Zoid + (detSaveNo + 6) * sizeof(ZoidStateV2) + ZS_0020);
            idx = IveSave[detSaveNo].owned_zoids[detZoidCstm];
            SetAnimArc2((MenuArchive *)menu_detail1p, 0, 2);
            jobjAnim(((MenuArchive *)menu_detail1p)->joints[0]);
            menu_sDispDetailArt(root, 9);
            putAscJobj(GetChild(((MenuArchive *)menu_detail1p)->joints[0], 0, 0, -1, -1, -1), 4, "SETTING DETAIL");
            putAscJobj(GetChild(((MenuArchive *)menu_detail1p)->joints[0], 0, 1, -1, -1, -1), font, "NAME");
            putAscJobj(GetChild(((MenuArchive *)menu_detail1p)->joints[0], 0, 2, -1, -1, -1), font, "PARAMETER");
            putAscJobj(GetChild(((MenuArchive *)menu_detail1p)->joints[0], 0, 3, -1, -1, -1), font, "WEAPON");
            putAscJobj(GetChild(((MenuArchive *)menu_detail1p)->joints[0], 0, 4, -1, -1, -1), font, "OPTION");
            putAscJobj(GetChild(((MenuArchive *)menu_detail1p)->joints[0], 0, 5, -1, -1, -1), font, "SUBPARTS");
            putAscJobj(GetChild(((MenuArchive *)menu_detail1p)->joints[0], 0, 6, -1, -1, -1), font, "EX");
            j1 = GetChild(((MenuArchive *)menu_detail1p)->joints[0], 0, 1, 0, -1, -1);
            j2 = GetChild(((MenuArchive *)menu_detail1p)->joints[0], 0, 1, 0, 0, -1);
            sPutFontRect((char *)detail_zoid_name(idx), j1, j2, (GXColor){255, 255, 255, 255}, (GXColor){0, 0, 0, 0}, 0, 2);
            j1 = GetChild(((MenuArchive *)menu_detail1p)->joints[0], 0, 1, 2, -1, -1);
            j2 = GetChild(((MenuArchive *)menu_detail1p)->joints[0], 0, 1, 2, 0, -1);
            menu_sDispDetailComment((char *)&Tea_zoiddat[idx] + 0x1f, j1, j2, (GXColor){255, 255, 255, 255}, (GXColor){0, 0, 0, 0}, 0, 2, idx);
            j2 = GetChild(((MenuArchive *)menu_detail1p)->joints[0], 0, 2, 0, -1, -1);
            j2 = GetChild(((MenuArchive *)menu_detail1p)->joints[0], 0, 2, 0, 3, -1);
            j2 = GetChild(((MenuArchive *)menu_detail1p)->joints[0], 0, 2, 1, -1, -1);
            j2 = GetChild(((MenuArchive *)menu_detail1p)->joints[0], 0, 2, 1, 3, -1);
            j2 = GetChild(((MenuArchive *)menu_detail1p)->joints[0], 0, 2, 2, -1, -1);
            j2 = GetChild(((MenuArchive *)menu_detail1p)->joints[0], 0, 2, 2, 3, -1);
            for (i = 0; i < 8; i++) {
                if (ttl_ZoidChkWepPoint(idx, i)) {
                    PutParts(-1, IveSave[detSaveNo].zoid_parts[detZoidCstm][i], GetChild(root, 0, 3, i, -1, -1));
                }
            }
            PutParts(-1, IveSave[detSaveNo].zoid_field_119E[detZoidCstm], GetChild(root, 0, 4, 0, -1, -1));
            for (i = 0; i < 3; i++) {
                PutParts(-1, IveSave[detSaveNo].zoid_field_11DA[detZoidCstm][i], GetChild(root, 0, 5, i, -1, -1));
            }
            partno = *(s16 *)((u8 *)&Tea_zoiddat[idx] + 0x9e);
            j1 = GetChild(root, 0, 6, 0, -1, -1);
            j2 = GetChild(root, 0, 6, 0, 0, -1);
            sPutFontRect((char *)detail_special_name(partno), j1, j2, white, black, 0, 2);
            sprintf(text, "%4d", Tea_zoiddat[*(s32 *)((u8 *)zoid + ZS_0020)].field_66);
            putAscJobj(GetChild(root, 0, 2, 0, 0, -1), 4, text);
            sprintf(text, "%4d", *(s32 *)((u8 *)zoid + ZS_1DE8));
            putAscJobj(GetChild(root, 0, 2, 1, 0, -1), 4, text);
            sprintf(text, "%4d", *(s32 *)((u8 *)zoid + ZS_1DE4));
            putAscJobj(GetChild(root, 0, 2, 2, 0, -1), 4, text);
            sprintf(text, "%4d", *(s32 *)((u8 *)zoid + ZS_1F80));
            putAscJobj(GetChild(root, 0, 2, 3, 0, -1), 4, text);
            sprintf(text, "%4d", *(s32 *)((u8 *)zoid + ZS_1F7C));
            putAscJobj(GetChild(root, 0, 2, 4, 0, -1), 4, text);
            sprintf(text, "%4d", *(s32 *)((u8 *)zoid + ZS_1F88));
            putAscJobj(GetChild(root, 0, 2, 5, 0, -1), 4, text);
            sprintf(text, "%4d", (s32)*(f32 *)((u8 *)zoid + ZS_1DE0));
            putAscJobj(GetChild(root, 0, 2, 6, 0, -1), 4, text);
            sprintf(text, "%4d", (s32)*(f32 *)((u8 *)zoid + ZS_1DDC));
            putAscJobj(GetChild(root, 0, 2, 7, 0, -1), 4, text);
            putAscJobj(GetChild(root, 0, 1, 1, -1, -1), 2, "TOTAL BP");
            sprintf(text, (char *)lit_5756, *(s32 *)((u8 *)zoid + ZS_1F94));
            putAscJobj(GetChild(root, 0, 1, 1, 0, -1), 4, text);
            sprintf(text, (char *)lit_5756, *(s32 *)((u8 *)zoid + ZS_1F5C));
            putAscJobj(GetChild(root, 0, 2, 8, 0, -1), 4, text);
        }
    }
    (void)j1;
    (void)j1;
    a = a;
    b = b;
}
#undef lit_10503
#define lit_10503 "SETTING DETAIL"
#undef lit_10504
#define lit_10504 "NAME"
#undef lit_10505
#define lit_10505 "PARAMETER"
#undef lit_10506
#define lit_10506 "WEAPON"
#undef lit_10507
#define lit_10507 "OPTION"
#undef lit_10508
#define lit_10508 "SUBPARTS"
#undef lit_10509
#define lit_10509 "EX"
#undef lit_10510
#define lit_10510 "Full Burst"
#undef lit_10511
#define lit_10511 "%4d"
#undef lit_10512
#define lit_10512 "TOTAL BP"

void menu_sDispDetailZoidn(f32 a, f32 b)
{
    s32 dead1 = 0;
    s32 dead2 = 0;
    s32 dead3 = 0;
    char text[0x3C];
    s32 font = 2;
    HSD_JObj *j1 = 0;
    HSD_JObj *j2 = 0;
    ZoidState *zoid = (ZoidState *)&((ZoidStateV2 *)Zoid)[detSaveNo + 6];
    s16 zoidn = detZoidn;
    ZoidDataEntry *zd = &Tea_zoiddat[zoidn];
    HSD_JObj *root;
    s32 partno;
    s32 part;
    HSD_JObj *dummy;
    s16 i;
    GXColor white = {255, 255, 255, 255};
    GXColor black = {0, 0, 0, 0};

    if (sPad1->field_47) {
        if (menu_detail1p != (void *)0) {
            root = ((MenuArchive *)menu_detail1p)->joints[0];
            if (root != 0 && detZoidn >= 0) {
                zdCalcZoid((ZoidState *)&((ZoidStateV2 *)Zoid)[detSaveNo + 6], detZoidn, -1);
                SetAnimArc2((MenuArchive *)menu_detail1p, 0, 2);
                jobjAnim(((MenuArchive *)menu_detail1p)->joints[0]);
                menu_sDispDetailArt(root, 9);
                putAscJobj(GetChild(((MenuArchive *)menu_detail1p)->joints[0], 0, 0, -1, -1, -1), 4, lit_10503);
                putAscJobj(GetChild(((MenuArchive *)menu_detail1p)->joints[0], 0, 1, -1, -1, -1), font, lit_10504);
                putAscJobj(GetChild(((MenuArchive *)menu_detail1p)->joints[0], 0, 2, -1, -1, -1), font, lit_10505);
                putAscJobj(GetChild(((MenuArchive *)menu_detail1p)->joints[0], 0, 3, -1, -1, -1), font, lit_10506);
                putAscJobj(GetChild(((MenuArchive *)menu_detail1p)->joints[0], 0, 4, -1, -1, -1), font, lit_10507);
                putAscJobj(GetChild(((MenuArchive *)menu_detail1p)->joints[0], 0, 5, -1, -1, -1), font, lit_10508);
                putAscJobj(GetChild(((MenuArchive *)menu_detail1p)->joints[0], 0, 6, -1, -1, -1), font, lit_10509);
                j1 = GetChild(((MenuArchive *)menu_detail1p)->joints[0], 0, 1, 0, -1, -1);
                j2 = GetChild(((MenuArchive *)menu_detail1p)->joints[0], 0, 1, 0, 0, -1);
                sPutFontRect((char *)detail_zoid_name(zoidn), j1, j2, (GXColor){255, 255, 255, 255}, (GXColor){0, 0, 0, 0}, 0, 2);
                j1 = GetChild(((MenuArchive *)menu_detail1p)->joints[0], 0, 1, 2, -1, -1);
                j2 = GetChild(((MenuArchive *)menu_detail1p)->joints[0], 0, 1, 2, 0, -1);
                menu_sDispDetailComment((char *)&Tea_zoiddat[zoidn] + 0x1f, j1, j2, (GXColor){255, 255, 255, 255}, (GXColor){0, 0, 0, 0}, 0, 2, zoidn);
                dummy = GetChild(((MenuArchive *)menu_detail1p)->joints[0], 0, 2, 0, -1, -1);
                dummy = GetChild(((MenuArchive *)menu_detail1p)->joints[0], 0, 2, 0, 3, -1);
                dummy = GetChild(((MenuArchive *)menu_detail1p)->joints[0], 0, 2, 1, -1, -1);
                dummy = GetChild(((MenuArchive *)menu_detail1p)->joints[0], 0, 2, 1, 3, -1);
                dummy = GetChild(((MenuArchive *)menu_detail1p)->joints[0], 0, 2, 2, -1, -1);
                dummy = GetChild(((MenuArchive *)menu_detail1p)->joints[0], 0, 2, 2, 3, -1);
                for (i = 0; i < 8; i++) {
                    if (ttl_ZoidChkWepPoint(detZoidn, i)) {
                        PutParts(-1, zd->default_parts[i], GetChild(root, 0, 3, i, -1, -1));
                    }
                }
                part = -1;
                if (zd->point_flags[8] != 0)
                    part = zd->default_parts[8];
                if (zd->point_flags[9] != 0)
                    part = zd->default_parts[9];
                if (zd->point_flags[10] != 0)
                    part = 0x115;
                if (zd->point_flags[11] != 0)
                    part = 0x18e;
                if (part == -1) {
                    (void)0;
                }
                PutParts(-1, part, GetChild(root, 0, 4, 0, -1, -1));
                for (i = 0; i < 3; i++) {
                }
                partno = *(s16 *)((u8 *)zd + 0x9e);
                j1 = GetChild(root, 0, 6, 0, -1, -1);
                j2 = GetChild(root, 0, 6, 0, 0, -1);
                sPutFontRect((char *)detail_special_name(partno), j1, j2, white, black, 0, 2);
                // The preview reads the same fields zdCalcZoid writes, not
                // the original 32-bit offsets in the widened ZoidState.
                sprintf(text, lit_10511, Tea_zoiddat[ZF(zoid, s32, ZS_0020)].field_66);
                putAscJobj(GetChild(root, 0, 2, 0, 0, -1), 4, text);
                sprintf(text, lit_10511, ZF(zoid, s32, ZS_1DE8));
                putAscJobj(GetChild(root, 0, 2, 1, 0, -1), 4, text);
                sprintf(text, lit_10511, ZF(zoid, s32, ZS_1DE4));
                putAscJobj(GetChild(root, 0, 2, 2, 0, -1), 4, text);
                sprintf(text, lit_10511, ZF(zoid, s32, ZS_1F80));
                putAscJobj(GetChild(root, 0, 2, 3, 0, -1), 4, text);
                sprintf(text, lit_10511, ZF(zoid, s32, ZS_1F7C));
                putAscJobj(GetChild(root, 0, 2, 4, 0, -1), 4, text);
                sprintf(text, lit_10511, ZF(zoid, s32, ZS_1F88));
                putAscJobj(GetChild(root, 0, 2, 5, 0, -1), 4, text);
                sprintf(text, lit_10511, (s32)ZF(zoid, f32, ZS_1DE0));
                putAscJobj(GetChild(root, 0, 2, 6, 0, -1), 4, text);
                sprintf(text, lit_10511, (s32)ZF(zoid, f32, ZS_1DDC));
                putAscJobj(GetChild(root, 0, 2, 7, 0, -1), 4, text);
                putAscJobj(GetChild(root, 0, 1, 1, -1, -1), 2, lit_10512);
                sprintf(text, lit_5756, ZF(zoid, s32, ZS_1F94));
                putAscJobj(GetChild(root, 0, 1, 1, 0, -1), 4, text);
                sprintf(text, lit_5756, ZF(zoid, s32, ZS_1F5C));
                putAscJobj(GetChild(root, 0, 2, 8, 0, -1), 4, text);
            }
        }
    }
    (void)j1;
    (void)j1;
    (void)j2;
    (void)j2;
    (void)j2;
    (void)j2;
    a = a;
    b = b;
}

void detWeapon(s32 no)
{
    if (no != -2)
        detPartsn = no;
    menuDetailMode = 3;
}

void menu_sDispDetailWeapon(f32 a, f32 b)
{
    s32 kind = 0;
    s32 font = 2;
    s16 value = 0;
    HSD_JObj *root;
    HSD_JObj *j1 = 0;
    HSD_JObj *j2 = 0;
    char *data;
    s32 dead1 = 0;
    s16 no = detPartsn;
    s32 dead2 = 0;
    char text[0x3C];
    GXColor white = {255, 255, 255, 255};
    GXColor black = {0, 0, 0, 0};
    char path[0x50];

    kind = 2;
    if (menu_detail1p != (void *)0) {
        root = ((MenuArchive *)menu_detail1p)->joints[kind];
        if (root != 0 && detPartsn > 0) {
            sprintf(path, "weapon/ID/wp%03d.txt", no);
            data = (char *)det_Load(path);
            SetAnimArc2((MenuArchive *)menu_detail1p, kind, 2);
            jobjAnim(((MenuArchive *)menu_detail1p)->joints[kind]);
            menu_sDispDetailArt(root, 6);
            putAscJobj(GetChild(((MenuArchive *)menu_detail1p)->joints[kind], 0, 0, -1, -1, -1), 4, "WEAPON DETAIL");
            putAscJobj(GetChild(((MenuArchive *)menu_detail1p)->joints[kind], 0, 1, -1, -1, -1), font, "NAME");
            putAscJobj(GetChild(((MenuArchive *)menu_detail1p)->joints[kind], 0, 2, -1, -1, -1), font, "PARAMETER");
            putAscJobj(GetChild(((MenuArchive *)menu_detail1p)->joints[kind], 0, 3, -1, -1, -1), font, "COMMENT");
            j1 = GetChild(((MenuArchive *)menu_detail1p)->joints[kind], 0, 1, 1, -1, -1);
            PutParts(0, no, j1);
            j1 = GetChild(((MenuArchive *)menu_detail1p)->joints[kind], 0, 1, 0, -1, -1);
            j2 = GetChild(((MenuArchive *)menu_detail1p)->joints[kind], 0, 1, 0, 0, -1);
            sPutFontRect((char *)&Tea_partsdat[no], j1, j2, (GXColor){255, 255, 255, 255}, (GXColor){0, 0, 0, 0}, 0, 2);
            GetChild(((MenuArchive *)menu_detail1p)->joints[kind], 0, 2, 0, -1, -1);
            GetChild(((MenuArchive *)menu_detail1p)->joints[kind], 0, 2, 0, 3, -1);
            j1 = GetChild(root, 0, 3, 0, -1, -1);
            j2 = GetChild(root, 0, 3, 0, 0, -1);
            if (*data != 0) {
                menu_sDispDetailComment(data, j1, j2, white, black, 0, 2, no);
            }
            value = *(s16 *)((u8 *)&Tea_partsdat[no] + 0x6C);
            (void)(*(s16 *)((u8 *)&Tea_partsdat[no] + 0x78));
            value += *(s16 *)((u8 *)&Tea_partsdat[no] + 0x78);
            value += 0x32;
            if (value >= 0) {
                sprintf(text, "%d", value);
            } else {
                sprintf(text, "-");
            }
            putAscJobjLR(GetChild(root, 0, 2, 0, 0, -1), 4, text, 1);
            value = *(s16 *)((u8 *)&Tea_partsdat[no] + 0xE6);
            if (value >= 0) {
                sprintf(text, "+%d", value);
            } else {
                sprintf(text, "%-d", value);
            }
            putAscJobjLR(GetChild(root, 0, 2, 1, 0, -1), 4, text, 1);
            value = *(s16 *)((u8 *)&Tea_partsdat[no] + 0x6E);
            if (value >= 0) {
                sprintf(text, "%d", value);
            } else {
                sprintf(text, "-");
            }
            putAscJobjLR(GetChild(root, 0, 2, 2, 0, -1), 4, text, 1);
            value = *(s16 *)((u8 *)&Tea_partsdat[no] + 0x70);
            if (*(s16 *)((u8 *)&Tea_partsdat[no] + 0xFC) > 1) {
                value = value * *(s16 *)((u8 *)&Tea_partsdat[no] + 0xFC);
            }
            if (value >= 0) {
                sprintf(text, "%d", value);
            } else {
                sprintf(text, "-");
            }
            putAscJobjLR(GetChild(root, 0, 2, 3, 0, -1), 4, text, 1);
            value = *(s16 *)((u8 *)&Tea_partsdat[no] + 0x74);
            if (value >= 0) {
                sprintf(text, "%d", value);
            } else {
                sprintf(text, "-");
            }
            putAscJobjLR(GetChild(root, 0, 2, 4, 0, -1), 4, text, 1);
            value = *(s32 *)((u8 *)&Tea_partsdat[no] + 0x58);
            sprintf(text, "%d", value);
            putAscJobjLR(GetChild(root, 0, 2, 5, 0, -1), 4, text, 1);
        }
    }
    a = a;
    b = b;
}
#undef lit_10623
#define lit_10623 "weapon/ID/wp%03d.txt"
#undef lit_10624
#define lit_10624 "WEAPON DETAIL"
#undef lit_10625
#define lit_10625 "COMMENT"
#undef lit_10626
#define lit_10626 "%d"
#undef lit_10627
#define lit_10627 "-"
#undef lit_10628
#define lit_10628 "+%d"
#undef lit_10629
#define lit_10629 "%-d"

void detOption(s32 no)
{
    if (no != -2)
        detPartsn = no;
    menuDetailMode = 4;
}

void menu_sDispDetailOption(f32 a_, f32 b_)
{
    s32 u0 = 0;
    s16 part = detPartsn;
    s32 u1 = 0;
    char text[0x3C];
    GXColor white = { 255, 255, 255, 255 };
    GXColor black = { 0, 0, 0, 0 };
    char path[100];
    s32 idx = 0;
    s32 font = 4;
    s16 v = 0;
    HSD_JObj *a = 0;
    HSD_JObj *b = 0;
    HSD_JObj *jobj;
    s8 *det;
    (void)b;
    (void)b;
    (void)jobj;

    idx = 3;
    if (menu_detail1p != NULL && (jobj = ((MenuArchive *)menu_detail1p)->joints[idx]) != 0) {
        sprintf(path, "weapon/ID/wp%03d.txt", part);
        det = det_Load(path);
        SetAnimArc2((MenuArchive *)menu_detail1p, idx, 2);
        jobjAnim(((MenuArchive *)menu_detail1p)->joints[idx]);
        menu_sDispDetailArt(jobj, 4);
        putAscJobj(GetChild(((MenuArchive *)menu_detail1p)->joints[idx], 0, 0, -1, -1, -1), 4, "OPTION DETAIL");
        putAscJobj(GetChild(((MenuArchive *)menu_detail1p)->joints[idx], 0, 1, -1, -1, -1), 2, "NAME");
        putAscJobj(GetChild(((MenuArchive *)menu_detail1p)->joints[idx], 0, 2, -1, -1, -1), 2, "PARAMETER");
        putAscJobj(GetChild(((MenuArchive *)menu_detail1p)->joints[idx], 0, 3, -1, -1, -1), 2, "COMMENT");
        a = GetChild(((MenuArchive *)menu_detail1p)->joints[idx], 0, 1, 1, -1, -1);
        PutParts(0, part, a);
        a = GetChild(((MenuArchive *)menu_detail1p)->joints[idx], 0, 1, 0, -1, -1);
        b = GetChild(((MenuArchive *)menu_detail1p)->joints[idx], 0, 1, 0, 0, -1);
        sPutFontRect(Tea_partsdat[part].name, a, b, (GXColor){ 255, 255, 255, 255 }, (GXColor){ 0, 0, 0, 0 }, 0, 2);
        GetChild(((MenuArchive *)menu_detail1p)->joints[idx], 0, 2, 0, -1, -1);
        GetChild(((MenuArchive *)menu_detail1p)->joints[idx], 0, 2, 0, 3, -1);
        a = GetChild(jobj, 0, 3, 0, -1, -1);
        b = GetChild(jobj, 0, 3, 0, 0, -1);
        if (*det != 0)
            menu_sDispDetailComment((char *)det, a, b, white, black, 0, 2, part);
        v = *(s16 *)((u8 *)&Tea_partsdat[part] + 0x6c);
        font = 4;
        if (v >= 0)
            sprintf(text, "+%d", v);
        else
            sprintf(text, "%d", v);
        putAscJobjLR(GetChild(jobj, 0, 2, 0, 0, -1), font, text, 1);
        v = *(s16 *)((u8 *)&Tea_partsdat[part] + 0xe6);
        if (v >= 0)
            sprintf(text, "+%d", v);
        else
            sprintf(text, "%d", v);
        putAscJobjLR(GetChild(jobj, 0, 2, 1, 0, -1), font, text, 1);
        v = *(s16 *)((u8 *)&Tea_partsdat[part] + 0x6a);
        if (v >= 0)
            sprintf(text, "+%d", v);
        else
            sprintf(text, "%d", v);
        putAscJobjLR(GetChild(jobj, 0, 2, 2, 0, -1), font, text, 1);
        v = *(s32 *)((u8 *)&Tea_partsdat[part] + 0x58);
        if (v >= 0)
            sprintf(text, "+%d", v);
        else
            sprintf(text, "%d", v);
        putAscJobjLR(GetChild(jobj, 0, 2, 3, 0, -1), font, text, 1);
    }
    a_ = a_;
    b_ = b_;
}
#undef lit_10668
#define lit_10668 "OPTION DETAIL"

void detSubparts(s32 no)
{
    if (no != -2)
        detPartsn = no;
    menuDetailMode = 5;
}
#define PW(n, off) (*(s16 *)((u8 *)&Tea_partsdat[n] + (off)))

void menu_sDispDetailSubparts(f32 a, f32 b)
{
    s32 kind = 0;
    s32 font = 2;
    s16 value = 0;
    HSD_JObj *root;
    HSD_JObj *j1 = 0;
    HSD_JObj *j2 = 0;
    PartDataEntry *p;
    char *data;
    s32 dead1 = 0;
    s16 no = detPartsn;
    s32 dead2 = 0;
    char text[0x3C];
    GXColor white = {255, 255, 255, 255};
    GXColor black = {0, 0, 0, 0};
    char path[0x64];

    kind = 4;
    if (menu_detail1p != (void *)0) {
        root = ((MenuArchive *)menu_detail1p)->joints[kind];
        if (root != 0 && detPartsn > 0) {
            p = &Tea_partsdat[no];
            sprintf(path, lit_10623, no);
            data = (char *)det_Load(path);
            SetAnimArc2((MenuArchive *)menu_detail1p, kind, 2);
            jobjAnim(((MenuArchive *)menu_detail1p)->joints[kind]);
            menu_sDispDetailArt(root, 8, true);
            putAscJobj(GetChild(((MenuArchive *)menu_detail1p)->joints[kind], 0, 0, -1, -1, -1), 4, "SUBPARTS DETAIL");
            putAscJobj(GetChild(((MenuArchive *)menu_detail1p)->joints[kind], 0, 1, -1, -1, -1), font, "NAME");
            putAscJobj(GetChild(((MenuArchive *)menu_detail1p)->joints[kind], 0, 2, -1, -1, -1), font, "PARAMETER");
            putAscJobj(GetChild(((MenuArchive *)menu_detail1p)->joints[kind], 0, 3, -1, -1, -1), font, lit_10625);
            j1 = GetChild(((MenuArchive *)menu_detail1p)->joints[kind], 0, 1, 1, -1, -1);
            PutParts(0, no, j1);
            j1 = GetChild(((MenuArchive *)menu_detail1p)->joints[kind], 0, 1, 0, -1, -1);
            j2 = GetChild(((MenuArchive *)menu_detail1p)->joints[kind], 0, 1, 0, 0, -1);
            sPutFontRect((char *)&Tea_partsdat[no], j1, j2, (GXColor){255, 255, 255, 255}, (GXColor){0, 0, 0, 0}, 0, 2);
            GetChild(((MenuArchive *)menu_detail1p)->joints[kind], 0, 2, 0, -1, -1);
            GetChild(((MenuArchive *)menu_detail1p)->joints[kind], 0, 2, 0, 3, -1);
            j1 = GetChild(root, 0, 3, 0, -1, -1);
            j2 = GetChild(root, 0, 3, 0, 0, -1);
            if (*data != 0) {
                menu_sDispDetailComment(data, j1, j2, white, black, 0, 2, no);
            }
            value = PW(no, 0x6C);
            if (value >= 0) {
                sprintf(text, lit_10628, value);
            } else {
                sprintf(text, lit_10626, value);
            }
            putAscJobjLR(GetChild(root, 0, 2, 0, 0, -1), 4, text, 1);
            value = PW(no, 0xE6);
            if (value >= 0) {
                sprintf(text, lit_10628, value);
            } else {
                sprintf(text, lit_10626, value);
            }
            putAscJobjLR(GetChild(root, 0, 2, 1, 0, -1), 4, text, 1);
            value = PW(no, 0x6A);
            if (value >= 0) {
                sprintf(text, lit_10628, value);
            } else {
                sprintf(text, lit_10626, value);
            }
            putAscJobjLR(GetChild(root, 0, 2, 2, 0, -1), 4, text, 1);
            value = PW(no, 0x6C);
            if (value >= 0) {
                sprintf(text, lit_10628, value);
            } else {
                sprintf(text, lit_10626, value);
            }
            putAscJobjLR(GetChild(root, 0, 2, 3, 0, -1), 4, text, 1);
            value = *(s16 *)((u8 *)p + 0xEA);
            if (value >= 0) {
                sprintf(text, lit_10628, value);
            } else {
                sprintf(text, lit_10626, value);
            }
            putAscJobjLR(GetChild(root, 0, 2, 4, 0, -1), 4, text, 1);
            value = *(s16 *)((u8 *)p + 0xE8);
            if (value >= 0) {
                sprintf(text, lit_10628, value);
            } else {
                sprintf(text, lit_10626, value);
            }
            putAscJobjLR(GetChild(root, 0, 2, 5, 0, -1), 4, text, 1);
            value = *(s16 *)((u8 *)p + 0x72);
            if (value >= 0) {
                sprintf(text, lit_10628, value);
            } else {
                sprintf(text, lit_10626, value);
            }
            putAscJobjLR(GetChild(root, 0, 2, 6, 0, -1), 4, text, 1);
            value = *(s32 *)((u8 *)p + 0x58);
            if (value < 0) {
                value = 0;
            }
            sprintf(text, lit_10628, value);
            putAscJobjLR(GetChild(root, 0, 2, 7, 0, -1), 4, text, 1);
        }
    }
    (void)j2;
    (void)j2;
    (void)font;
    (void)font;
    a = a;
    b = b;
}
#undef lit_10720
#define lit_10720 "SUBPARTS DETAIL"

void detPerson(s32 no)
{
    detPersonn = no;
    menuDetailMode = 6;
}

void menu_sDispDetailPerson(f32 a_, f32 b_)
{
    s32 u0 = 0;
    s16 person = detPersonn;
    s32 u1 = 0;
    char text[0x3C];
    GXColor white = { 255, 255, 255, 255 };
    GXColor black = { 0, 0, 0, 0 };
    char path[0x100];
    s32 idx = 0;
    s32 font = 2;
    s16 v = 0;
    HSD_JObj *a = 0;
    HSD_JObj *b = 0;
    HSD_JObj *jobj;
    s8 *det;
    (void)b;
    (void)b;
    (void)jobj;

    idx = 6;
    if (menu_detail1p != NULL && (jobj = ((MenuArchive *)menu_detail1p)->joints[idx]) != 0) {
        sprintf(path, "chara/man%03d.txt", person);
        det = det_Load(path);
        SetAnimArc2((MenuArchive *)menu_detail1p, idx, 2);
        jobjAnim(((MenuArchive *)menu_detail1p)->joints[idx]);
        menu_sDispDetailArt(jobj, 3);
        putAscJobj(GetChild(((MenuArchive *)menu_detail1p)->joints[idx], 0, 0, -1, -1, -1), 4, "PILOT DATA");
        putAscJobj(GetChild(((MenuArchive *)menu_detail1p)->joints[idx], 0, 1, -1, -1, -1), font, "NAME");
        putAscJobj(GetChild(((MenuArchive *)menu_detail1p)->joints[idx], 0, 2, -1, -1, -1), font, "PARAMETER");
        putAscJobj(GetChild(((MenuArchive *)menu_detail1p)->joints[idx], 0, 3, -1, -1, -1), font, "COMMENT");
        a = GetChild(((MenuArchive *)menu_detail1p)->joints[idx], 0, 1, 0, -1, -1);
        b = GetChild(((MenuArchive *)menu_detail1p)->joints[idx], 0, 1, 0, 0, -1);
        sPutFontRect(Tea_persondat[person].name, a, b, (GXColor){ 255, 255, 255, 255 }, (GXColor){ 0, 0, 0, 0 }, 0, 2);
        GetChild(((MenuArchive *)menu_detail1p)->joints[idx], 0, 2, 0, -1, -1);
        GetChild(((MenuArchive *)menu_detail1p)->joints[idx], 0, 2, 0, 3, -1);
        a = GetChild(jobj, 0, 3, 0, -1, -1);
        b = GetChild(jobj, 0, 3, 0, 0, -1);
        if (*det != 0)
            menu_sDispDetailComment((char *)det, a, b, white, black, 0, 2, person);
        v = *(s16 *)((u8 *)&Tea_persondat[person] + 0x22);
        font = 4;
        if (v >= 0)
            sprintf(text, "+%d", v);
        else
            sprintf(text, "%d", v);
        putAscJobjLR(GetChild(jobj, 0, 2, 1, 0, -1), font, text, 1);
        v = *(s16 *)((u8 *)&Tea_persondat[person] + 0x20);
        if (v >= 0)
            sprintf(text, "+%d", v);
        else
            sprintf(text, "%d", v);
        putAscJobjLR(GetChild(jobj, 0, 2, 2, 0, -1), font, text, 1);
        v = *(s16 *)((u8 *)&Tea_persondat[person] + 0x24);
        if (v >= 0)
            sprintf(text, "+%d", v);
        else
            sprintf(text, "%d", v);
        putAscJobjLR(GetChild(jobj, 0, 2, 0, 0, -1), font, text, 1);
    }
    a_ = a_;
    b_ = b_;
}
#undef lit_10754
#define lit_10754 "chara/man%03d.txt"
#undef lit_10755
#define lit_10755 "PILOT DATA"

}
