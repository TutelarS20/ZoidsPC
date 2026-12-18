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
#include "../../port/src/localization.h"
#include "../../port/src/port_main_menu.h"
#include "../../port/src/port_debug.h"
#include "../zoid/zoid_vs3.h"
#include "ttl_main_vs3_internal.h"

extern HSD_JObj *GetChild(HSD_JObj *joint, s32 a, s32 b, s32 c, s32 d, s32 e);
extern void GXSetCullMode(s32 mode);
extern void SetAnimArc2(MenuArchive *archive, s32 anim, s32 loop);
extern s32 jobjAnim(HSD_JObj *joint);
extern void sMakeMatrix(HSD_JObj *joint);
extern void jobjDisp(HSD_JObj *joint);
extern void jobjDispAll(HSD_JObj *joint);
extern void jobjCopyPos(HSD_JObj *src, HSD_JObj *dst);
extern f32 putAscJobj(HSD_JObj *joint, s32 font, char *text);
extern s32 getEndFALL(HSD_JObj *joint);
extern void GXGetCullMode(s32 *mode);
extern u32 demoPicMan[395];
extern void * menudemo[4];
extern s16 menudemoC;
extern s16 menudemocha[6];
extern u8 Tea_demomsg[4400];
extern PersonDataEntry Tea_persondat[121];
extern s32 menudemoanmend[2];

#ifdef ZOIDS_PORT64
static const s32 demoPicMan_vs3[395] = {
    72, 72, 72, 72, 72, 72, 72, 72, 83, 83, 74, 74,
    74, 74, 74, 74, 74, 74, 84, 73, 73, 73, 73, 73,
    73, 105, 76, 76, 76, 76, 76, 76, 76, 76, 98, 77,
    77, 77, 77, 77, 77, 77, 77, 95, 95, 95, 95, 98,
    99, 99, 101, 101, 102, 102, 103, 104, 104, 105, 105, 106,
    106, 106, 107, 107, 107, 108, 108, 109, 109, 112, 112, 81,
    81, 82, 89, 89, 90, 90, 90, 91, 74, 72, 72, 72,
    72, 72, 76, 76, 76, 76, 76, 77, 77, 77, 77, 77,
    48, 49, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
};
void menu_sDispMissionDemoPerson_vs3(s16 no)
{
    s32 unused = 0;
    s32 cull;
    s16 dead = 0;
    HSD_JObj *name = 0;
    HSD_JObj *obj = 0;
    HSD_JObj *root = 0;
    HSD_JObj *jobj = 0;
    s32 idx = 0;
    s32 done = 0;
    s32 anim;
    s32 y;
    s32 x;
    s32 pic;

    if (no == 0) {
        idx = *(s16 *)(Tea_demomsg + menudemoC * 0x16 + 2);
    } else {
        idx = *(s16 *)(Tea_demomsg + menudemoC * 0x16 + 6);
    }
    if (idx == -1) {
        menudemoanmend[no] = 1;
        return;
    }
    root = GetChild(((MenuArchive *)menudemo[2])->joints[no], 0, -1, -1, -1, -1);
    jobj = ((MenuArchive *)menudemo[1])->joints[idx];
    obj = jobj;
    if (((s16 (*)[3])menudemocha)[no][1] == ((s16 (*)[3])menudemocha)[no][2]) {
        (void)0;
    }
    if (((s16 (*)[3])menudemocha)[no][0] == 1) {
        s32 tbl[6] = {3, 2, 0, 1, 1, 2};

        y = ((s16 (*)[3])menudemocha)[no][1];
        x = ((s16 (*)[3])menudemocha)[no][1];
        switch (((s16 (*)[3])menudemocha)[no][1]) {
        case 0:
            break;
        case 1:
            x = 2;
            break;
        case 2:
            break;
        case 3:
            x = 2;
            break;
        case 4:
            y = 2;
            break;
        case 5:
            y = 2;
            break;
        }
        SetAnimArc2((MenuArchive *)menudemo[2], no, y);
        SetAnimArc2((MenuArchive *)menudemo[1], idx, tbl[x]);
        ((s16 (*)[3])menudemocha)[no][0] = 2;
    }
    if (((s16 (*)[3])menudemocha)[no][0] == 2) {
        anim = jobjAnim(((MenuArchive *)menudemo[2])->joints[no]);
        jobjAnim(jobj);
        switch (((s16 (*)[3])menudemocha)[no][1]) {
        case 0:
            done = anim;
            break;
        case 1:
            done = anim;
            break;
        case 2:
            done = anim;
            break;
        case 3:
            done = anim;
            break;
        case 4:
        case 5:
            done = getEndFALL(jobj);
            break;
        }
        if (done != 0) {
            menudemoanmend[no] = 1;
            ((s16 (*)[3])menudemocha)[no][0] = 3;
            switch (((s16 (*)[3])menudemocha)[no][1]) {
            case 0:
                return;
            case 1:
                ((s16 (*)[3])menudemocha)[no][1] = 2;
                ((s16 (*)[3])menudemocha)[no][0] = 2;
                break;
            case 3:
                ((s16 (*)[3])menudemocha)[no][1] = 0;
                ((s16 (*)[3])menudemocha)[no][0] = 2;
                break;
            case 4:
                ((s16 (*)[3])menudemocha)[no][1] = 0;
                ((s16 (*)[3])menudemocha)[no][0] = 2;
                break;
            case 5:
                ((s16 (*)[3])menudemocha)[no][1] = 2;
                ((s16 (*)[3])menudemocha)[no][0] = 2;
                break;
            default:
                ((s16 (*)[3])menudemocha)[no][0] = 2;
                break;
            }
            if (((s16 (*)[3])menudemocha)[no][1] == 0) {
                SetAnimArc2((MenuArchive *)menudemo[2], no, 0);
                SetAnimArc2((MenuArchive *)menudemo[1], idx, 3);
            } else {
                SetAnimArc2((MenuArchive *)menudemo[2], no, 2);
                SetAnimArc2((MenuArchive *)menudemo[1], idx, 0);
            }
            jobjAnim(jobj);
            jobjAnim(((MenuArchive *)menudemo[2])->joints[no]);
        }
    }
    sMakeMatrix(root);
    jobjDisp(root);
    jobjCopyPos(root, jobj);
    sMakeMatrix(jobj);
    if (obj != 0 && !PORT_IS_BL_CAMPAIGN) {
        HSD_JObjSetScaleX(obj, no == 0 ? -1.0f : 1.0f);
        sMakeMatrix(obj);
        GXGetCullMode(&cull);
        GXSetCullMode(0);
        jobjDispAll(obj);
        if (no == 0) HSD_JObjSetScaleX(obj, 1.0f);
        sMakeMatrix(obj);
        // VS3: unsure: restore culling for the port renderer after drawing the portrait.
        GXSetCullMode(cull);
    }
    if (PORT_IS_BL_CAMPAIGN)
        menudemoanmend[no] = 1;
#ifdef ZOIDS_PORT64
    // A finished exit pose puts the nameplate outside the original canvas.
    if (menudemocha[3 * no] == 3 && menudemocha[3 * no + 1] == 0)
        return;
#endif
    jobjDisp(GetChild(root, 0, 0, -1, -1, -1));
    pic = PORT_IS_BL_CAMPAIGN
        ? (idx >= 0 && idx < 395 ? (s32)demoPicMan[idx] : -1)
        : demoPicMan_vs3[idx];
    name = GetChild(root, 0, 0, 0, -1, -1);
    if (pic >= 0) {
        putAscJobj(name, 0, (char *)&Tea_persondat[pic]);
        if (name) port_story_nameplate(no, (char *)&Tea_persondat[pic]);
    }
    (void)name;
    (void)name;
}
#endif
}
#endif
