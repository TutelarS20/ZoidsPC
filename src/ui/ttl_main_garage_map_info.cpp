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
#include "../../port/src/net_zoids_campaign.h"
#include "../zoid/zoid_vs3.h"
#endif
#include "ttl_main_internal.h"

extern void menu_sDispBattleFarmWeapon(void);
extern void sGlobal2Local(HSD_JObj *joint);
extern StgS Stg[100];
extern void jobjCopyPosS(HSD_JObj *dst, HSD_JObj *src);
extern f32 shininess;
#ifdef ZOIDS_PORT64
float port_ui_map_offset_dp(int group);
void port_ui_joint_group(int group);
#endif
#include "ttl_main_garage_models_internal.h"
#include "../../port/game/ttl_main_garage_map_internal.h"
#include "../../port/game/ttl_main_garage_hud_internal.h"
#include "../../port/game/ttl_main_garage_world_internal.h"
#pragma push
#pragma dont_inline off
extern s32 radarLen[];

static inline void HSD_JObjAddTranslationX(HSD_JObj *jobj, f32 x)
{
    jobj ? (void)0 : __assert(lit_3732, 0x455, lit_3733);
    TTL_JOBJ_TRANS_X(jobj) += x;
    if (!(TTL_JOBJ_FLAGS(jobj) & 0x2000000)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}

static inline void HSD_JObjAddTranslationY(HSD_JObj *jobj, f32 y)
{
    jobj ? (void)0 : __assert(lit_3732, 0x460, lit_3733);
    TTL_JOBJ_TRANS_Y(jobj) += y;
    if (!(TTL_JOBJ_FLAGS(jobj) & 0x2000000)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}

void menu_sDispBattleMapInfo_impl(u8 *info, u8 *flags, s32 sel, s32 anim, MenuArchive *obj, MenuArchive **arr, s32 vs3)
{
    s32 dead = 0;
    GXColor white = { 255, 255, 255, 255 };
    GXColor black = { 0, 0, 0, 0 };
    GXColor green = { 0, 255, 0, 255 };
    GXColor blue = { 0, 0, 0, 255 };
    HSD_JObj *k;
    s32 i;
    HSD_JObj *x;
    s32 kind;
    s32 scale;
    s32 n;
    HSD_JObj *j22;
    HSD_JObj *y;
    HSD_JObj *j19;
    HSD_JObj *base;
    s32 type;
    f32 fx;
    f32 fy;
#ifdef ZOIDS_PORT64
    bool draw_native_description = true;
    PortMapInfo map_panel = {};
    /* the EXIT button (joint 5 child 2), the victory / defeat / information labels (joint 19's
       children 3 / 4, bare) and the 16 map tabs (joint 20's children 0..15): the interface
       draws them instead (text.rml .b), following the joints' slides and selected colour */
    static const struct PortBtnDef mapinfo_buttons[] = {
        {5, 2, "EXIT", 394, 52, 2, 32},
        {19, 3, "VICTORY CONDITIONS", 0, 40, 0, 24, 1, 1},
        {19, 3, "DEFEAT CONDITIONS", 0, 40, 0, 24, 1, 2},
        {19, 4, "INFORMATION", 0, 40, 0, 24, 1, 1},
        {20, 0, "A", 60, 34, 1, 24, 2, 0},  {20, 1, "B", 60, 34, 1, 24, 2, 0},
        {20, 2, "C", 60, 34, 1, 24, 2, 0},  {20, 3, "D", 60, 34, 1, 24, 2, 0},
        {20, 4, "E", 60, 34, 1, 24, 2, 0},  {20, 5, "F", 60, 34, 1, 24, 2, 0},
        {20, 6, "G", 60, 34, 1, 24, 2, 0},  {20, 7, "H", 60, 34, 1, 24, 2, 0},
        {20, 8, "I", 60, 34, 1, 24, 2, 0},  {20, 9, "J", 60, 34, 1, 24, 2, 0},
        {20, 10, "K", 60, 34, 1, 24, 2, 0}, {20, 11, "L", 60, 34, 1, 24, 2, 0},
        {20, 12, "M", 60, 34, 1, 24, 2, 0}, {20, 13, "N", 60, 34, 1, 24, 2, 0},
        {20, 14, "O", 60, 34, 1, 24, 2, 0}, {20, 15, "P", 60, 34, 1, 24, 2, 0},
    };
#define MAPINFO_BUTTONS_N (s32)(sizeof(mapinfo_buttons) / sizeof(mapinfo_buttons[0]))
#endif

    if (vs3 && (!menu1p || !menu_back1p))
        return;
    j22 = ((MenuArchive *)menu1p)->joints[19];
    j19 = ((MenuArchive *)menu1p)->joints[20];
    x = x;
    y = y;
    HSD_StartRender(0);
#ifdef ZOIDS_PORT64
    port_text_frame_begin();
#endif
    if (HSD_CObjSetCurrent(((MenuArchive *)menu_back1p)->cobj) != 0) {
        HSD_LObjSetCurrentAll(((MenuArchive *)menu_back1p)->lobj);
        HSD_LObjSetupInit(((MenuArchive *)menu_back1p)->cobj);
        GXSetCullMode(0);
#ifdef ZOIDS_PORT64
        garage_draw_menu_world(true, true);
#else
        menu_sDispBattleFarmBack();
        menu_sDispBattleFarmWeapon();
        menu_sDispBattleFarmZoid();
        HSD_CObjEndCurrent();
#endif
        GXSetCullMode(2);
    }
#ifdef ZOIDS_PORT64
    port_title_ui = port_garage_hud_ready();
    if (port_title_ui) port_gfx_ui_mark();
#endif
    if (HSD_CObjSetCurrent(((MenuArchive *)menu1p)->cobj) != 0) {
        BL_MENU_CAMERA("mapinfo");
        HSD_LObjSetCurrentAll(((MenuArchive *)menu1p)->lobj);
        HSD_LObjSetupInit(((MenuArchive *)menu1p)->cobj);
        GXSetCullMode(0);
#ifdef ZOIDS_PORT64
        port_buttons_hide(mapinfo_buttons, MAPINFO_BUTTONS_N); /* before the screen's draw calls */
#endif
        menu_sDispBattleFarmTitle();
        menu_sDispBattleFarmTitleSubButton();
        if (anim == -1) {
            SetAnimArc2((MenuArchive *)menu1p, 0x13, 0);
        }
        if (jobjAnim(j22) != 0) {
            SetAnimArc2((MenuArchive *)menu1p, 0x13, 1);
            jobjAnim(j22);
        }
        sMakeMatrix(j22);
#ifdef ZOIDS_PORT64
        if (port_title_ui) {
            PortMapInfo &pm = map_panel;
            pm.on = 1; pm.alpha = 1.0f;
            port_joint_screen(GetChild(j22, 0, 1, -1, -1, -1), ((MenuArchive *)menu1p)->cobj, &pm.o1[0], &pm.o1[1]);
            port_joint_screen(GetChild(j22, 0, 3, -1, -1, -1), ((MenuArchive *)menu1p)->cobj, &pm.o3[0], &pm.o3[1]);
            port_joint_screen(GetChild(j22, 0, 4, -1, -1, -1), ((MenuArchive *)menu1p)->cobj, &pm.o4[0], &pm.o4[1]);
            /* The three panel roots carry the material fades used by the game. */
            pm.panel_alpha[0]=pm.panel_alpha[1]=pm.panel_alpha[2]=1.0f;
            {
                typedef struct PortMapDObj {
                    u8 pad_class[8];
                    struct PortMapDObj *next;
                    struct PortMapMObj *mobj;
                } PortMapDObj;
                typedef struct PortMapMat {
                    u8 ambient[4];
                    u8 diffuse[4];
                    u8 specular[4];
                    f32 alpha;
                    f32 shininess;
                } PortMapMat;
                typedef struct PortMapMObj {
                    u8 pad_class[8];
                    u32 rendermode;
                    u8 pad_tobj[4];
                    void *tobj;
                    PortMapMat *mat;
                } PortMapMObj;
                HSD_JObj *roots[3]={GetChild(j22,0,1,-1,-1,-1),GetChild(j22,0,3,-1,-1,-1),GetChild(j22,0,4,-1,-1,-1)};
                int q;
                for(q=0;q<3;q++) {
                    PortMapDObj *dobj=roots[q]?(PortMapDObj *)roots[q]->display_object:0;
                    PortMapMObj *mobj;
                    PortMapMat *mat;
                    f32 a;
                    if(dobj==0 && roots[q]!=0 && roots[q]->child!=0)
                        dobj=(PortMapDObj *)roots[q]->child->display_object;
                    mobj=dobj!=0?dobj->mobj:0;
                    mat=mobj!=0?mobj->mat:0;
                    if(mat!=0) {
                        a=mat->diffuse[3]*mat->alpha;
                        a/=255.0f;
                        if(a<0.0f) a=0.0f;
                        if(a>1.0f) a=1.0f;
                        pm.panel_alpha[q]=a;
                    }
                }
            }
            if (vs3) {
                const int kind = *(s32 *)(info + 0x14c + sel * 0x24c);
                // A player slot may carry a mission hint alongside its preview.
                draw_native_description = !port_map_description(pm, (const char *)info + 0x272 + sel * 0x24c);
                if (kind == 3 || kind == 4) {
                    const auto &save = zoids_campaign_native_records()[0];
                    const int slot = kind == 3 ? save.zoid_slot : save.partner_slot;
                    if (slot >= 0 && slot < save.owned_zoid_count && slot < 30)
                        port_zoid_list_row(&pm.member, &save, slot);
                    draw_native_description = false;
                }
            }
        }
#endif
#ifdef ZOIDS_PORT64
        f32 left = port_title_ui ? port_ui_map_offset_dp(-1) : 0;
        f32 right = port_title_ui ? port_ui_map_offset_dp(1) : 0;
        if (port_title_ui) {
            port_ui_joint_group(-1);
            port_map_draw(GetChild(j22,0,1,-1,-1,-1), left, true, true);
        }
        else
#endif
        jobjDispAll(GetChild(j22, 0, 1, -1, -1, -1));
        putAscJobj(GetChild(j22, 0, 1, 0, -1, -1), 4, (char *)info + 0x2a84);
        x = GetChild(j22, 0, 1, 1, -1, -1);
        y = GetChild(j22, 0, 1, 1, 0, -1);
        sPutFontRect((char *)info + 0x28, x, y, white, black, 0, 2);
#ifdef ZOIDS_PORT64
        if (port_title_ui) port_map_draw(GetChild(j22,0,3,-1,-1,-1), left, true, true);
        else
#endif
        jobjDispAll(GetChild(j22, 0, 3, -1, -1, -1));
        x = GetChild(j22, 0, 3, 0, -1, -1);
        y = GetChild(j22, 0, 3, 0, 0, -1);
#ifdef ZOIDS_PORT64
        if (vs3 && !port_title_ui)
            sPutFontRect((char *)"\x8f\x9f\x97\x98\x8f\xf0\x8c\x8f", x, y, green, blue, 0, 2);
#endif
        x = x;
        x = GetChild(j22, 0, 3, 2, -1, -1);
        y = GetChild(j22, 0, 3, 2, 0, -1);
        sPutFontRect((char *)info + 0x8c, x, y, white, black, 0, 2);
        x = GetChild(j22, 0, 3, 1, -1, -1);
        y = GetChild(j22, 0, 3, 1, 0, -1);
#ifdef ZOIDS_PORT64
        if (vs3 && !port_title_ui)
            sPutFontRect((char *)"\x94\x73\x96\x6b\x8f\xf0\x8c\x8f", x, y, green, blue, 0, 2);
#endif
        x = GetChild(j22, 0, 3, 3, -1, -1);
        y = GetChild(j22, 0, 3, 3, 0, -1);
        sPutFontRect((char *)info + 0xdc, x, y, white, black, 0, 2);
        base = 0;
        if (obj != 0) {
            BL_MENU_CAMERA(0); /* tactical map and markers */
            base = GetChild(j22, 0, 2, -1, -1, -1);
            jobjCopyPosS(base, obj->joints[0]);
#ifdef ZOIDS_PORT64
            if (port_title_ui) port_map_draw(obj->joints[0], left);
            else
#endif
            jobjDispAll(obj->joints[0]);
        }
        if (jobjAnim(((MenuArchive *)menu1p)->joints[5]) != 0) {
            SetAnimArc2((MenuArchive *)menu1p, 5, sel == 0 ? 2 : 1);
            jobjAnim(((MenuArchive *)menu1p)->joints[5]);
        }
        sMakeMatrix(((MenuArchive *)menu1p)->joints[5]);
#ifdef ZOIDS_PORT64
        if (port_title_ui) port_map_draw(GetChild(((MenuArchive *)menu1p)->joints[5],0,2,-1,-1,-1), right);
        else
#endif
        jobjDispAll(GetChild(((MenuArchive *)menu1p)->joints[5], 0, 2, -1, -1, -1));
        jobjAnim(j19);
        sMakeMatrix(j19);
        for (i = 1; i < 17; i++) {
            k = GetChild(j19, 0, i - 1, -1, -1, -1);
            HiddenParts(k, (s8)0 == (s8)(info + 0x240)[i * 0x24c]);
            switch ((s8)flags[i]) {
            case 0:
                sSetAnim1(menu1p, 0x14, k, 1);
                flags[i] = 1;
                break;
            case 1:
                if (sel == i) {
                    sSetAnim1(menu1p, 0x14, k, 2);
                    flags[i] = 2;
                }
                break;
            case 2:
                if (sel != i) {
                    sSetAnim1(menu1p, 0x14, k, 1);
                    flags[i] = 1;
                }
                break;
            }
        }
#ifdef ZOIDS_PORT64
        if (port_title_ui) port_map_draw(j19, left);
        else
#endif
        jobjDispAll(j19);
        if (obj != 0) {
            BL_MENU_CAMERA(0); /* tactical map and markers */
            jobjAnim(obj->joints[1]);
            jobjCopyPosS(base, obj->joints[1]);
            sMakeMatrix(obj->joints[1]);
            for (n = 1; n < 18; n++) {
                char buf[2] = "A";
                i = n;
                if (n == 17)
                    i = sel;
                if (i <= 0)
                    break;
                if ((s8)(info + 0x240)[i * 0x24c] != 0) {
                    kind = *(s32 *)((info + 0x14c) + i * 0x24c);
                    if (kind > 0) {
                        fx = *(s32 *)((info + 0x1dc) + i * 0x24c);
                        fy = *(s32 *)((info + 0x1e4) + i * 0x24c);
#ifdef ZOIDS_PORT64
                        if (vs3) {
                            /* Extract the original big-endian word's low signed half on the host. */
                            fx = (s16)*(s32 *)((info + 0x1dc) + i * 0x24c);
                            fy = (s16)*(s32 *)((info + 0x1e4) + i * 0x24c);
                        }
#endif
                        if (kind == 1 && (s8)(info + 0x23d)[i * 0x24c] != 0)
                            kind = 4;
                        k = GetChild(obj->joints[1], 0, kind - 1, -1, -1, -1);
                        if (k != 0) {
                            jobjCopyPosS(base, k);
#ifdef ZOIDS_PORT64
                            if (vs3)
                                scale = (u16)Stg[0].scale;
                            else
#endif
                                scale = radarLen[*(s32 *)(info + 0x2ad4)];
                            if (scale != 0) {
                                HSD_JObjAddTranslationX(k, 2.0 * (12.8 * (fx / (f32)scale)));
                                HSD_JObjAddTranslationY(k, 2.0 * (12.8 * (-fy / (f32)scale)));
                            }
                            HiddenParts(GetChild(k, 0, 0, -1, -1, -1), sel != i);
#ifdef ZOIDS_PORT64
                            if (port_title_ui) port_map_draw(k, left);
                            else
#endif
                            jobjDispAll(k);
                            sMakeMatrix(k);
                            buf[0] = i + 0x40;
                            x = GetChild(k, 0, 0, 0, -1, -1);
                            sMakeMatrix(x);
#ifdef ZOIDS_PORT64
                            if (!vs3 && port_title_ui && n != 17 && i == sel) continue;
#endif
                            putAscJobj(x, 4, buf);
                        }
                    }
                }
            }
        }
#ifdef ZOIDS_PORT64
        if (!vs3 && port_title_ui) port_ui_text_owner("mapinfo.info_panel");
        if (port_title_ui) port_ui_joint_group(1);
#endif
        {
            BL_MENU_CAMERA("mapinfo.info_panel");
#ifdef ZOIDS_PORT64
            if (port_title_ui) {
                port_map_draw(GetChild(j22,0,4,-1,-1,-1), right, false, true);
                port_map_draw(GetChild(j22,0,4,0,-1,-1), right, false);
            } else
#endif
            {
                jobjDisp(GetChild(j22, 0, 4, -1, -1, -1));
                jobjDisp(GetChild(j22, 0, 4, 0, -1, -1));
            }
        }
        x = GetChild(j22, 0, 4, 2, -1, -1);
        y = GetChild(j22, 0, 4, 2, 0, -1);
        sPutFontRect((char *)&(info + 0x240)[sel * 0x24c], x, y, white, black, 0, 2);
        if (sel != 0) {
            f32 tmp[3];
            k = GetChild(j19, 0, sel - 1, -1, -1, -1);
            for (i = 0; i < 3; i++) {
#ifdef ZOIDS_PORT64
                tmp[i] = k->matrix[i][3];
#else
                tmp[i] = *(f32 *)((u8 *)k + i * 16 + 0x50);
#endif
            }
            x = GetChild(j22, 0, 4, 1, -1, -1);
            jobjCopyPos(x, k);
            sGlobal2Local(k);
            sMakeMatrix(k);
            {
                BL_MENU_CAMERA("mapinfo.info_panel");
#ifdef ZOIDS_PORT64
                /* This second copy is drawn inside the information panel. */
                if (port_title_ui) port_map_draw(k, right);
                else
#endif
                jobjDispAll(k);
            }
#ifdef ZOIDS_PORT64
            if (port_title_ui && sel >= 1 && sel <= 16)
                port_buttons_publish(&mapinfo_buttons[4 + sel - 1], 1);
#endif
            for (i = 0; i < 3; i++) {
#ifdef ZOIDS_PORT64
                k->matrix[i][3] = tmp[i];
#else
                *(f32 *)((u8 *)k + i * 16 + 0x50) = tmp[i];
#endif
            }
            sGlobal2Local(k);
            sMakeMatrix(k);
        }
        switch (*(s32 *)((info + 0x14c) + sel * 0x24c)) {
        case 0:
            type = 3;
            break;
        case 1:
        case 3:
        case 4:
            type = 5;
            break;
        case 2:
            type = 3;
            break;
        default:
            type = -1;
            break;
        }
        k = 0;
        if (type != -1) {
            k = GetChild(j22, 0, 4, type, -1, -1);
        }
        if (arr[sel] != 0 && k != 0) {
            // Type 5 draws a framed picture even for the player/partner assets
            // loaded by zoid number rather than by a name in the map data.
            BL_MENU_CAMERA(info[0x150 + sel * 0x24c] || type == 5
                           ? (sel == 0 ? "mapinfo.stage" : "mapinfo.info_panel") : 0);
            jobjCopyPosS(k, arr[sel]->joints[0]);
#ifdef ZOIDS_PORT64
            map_panel.has_preview = sel != 0;
            if (port_title_ui && (info[0x150 + sel * 0x24c] || type == 5)) {
                HSD_JObj *picture = arr[sel]->joints[0];
                if (vs3 && sel == 0) {
                    map_panel.stage_preview = 1;
                    port_publish_subtree(picture, "mapinfo.stage_preview", 0, PIC_UNDERLAY, true);
                }
                else if (type == 5) {
                    if (!map_panel.member.face)
                        port_map_draw(GetChild(picture,0,0,-1,-1,-1), right, false);
                }
                else
                    port_map_draw(picture, right);
            } else
#endif
            if (type == 5) {
                jobjDisp(GetChild(arr[sel]->joints[0], 0, 0, -1, -1, -1));
            } else {
                jobjDispAll(arr[sel]->joints[0]);
            }
        }
        x = GetChild(j22, 0, 4, 4, -1, -1);
        y = GetChild(j22, 0, 4, 4, 0, -1);
#ifdef ZOIDS_PORT64
        if (draw_native_description)
#endif
        sPutFontRect((char *)&(info + 0x272)[sel * 0x24c], x, y, white, black, 0, 2);
#ifdef ZOIDS_PORT64
        if (port_title_ui)
            port_ui_mapinfo(&map_panel);
        if (!vs3 && port_title_ui) port_ui_text_owner(0);
        for (i=0; i<MAPINFO_BUTTONS_N; ++i) {
            const PortBtnDef &b = mapinfo_buttons[i];
            if (port_title_ui)
                port_ui_joint_group(b.joint == 5 || (b.joint == 19 && b.child == 4) ? 1 : -1);
            const bool info_label = !vs3 && port_title_ui && b.joint == 19 && b.child == 4;
            if (info_label) port_ui_text_owner("mapinfo.info_panel");
            port_buttons_publish(&b, 1);
            if (info_label) port_ui_text_owner(0);
        }
        port_ui_joint_group(2);
        if (port_title_ui)
            port_farm_publish_screen(4); /* MAP INFO: the title plate and the guides */
        port_title_ui = 0;
        port_jdump(menu1p);
#undef MAPINFO_BUTTONS_N
#endif
        HSD_CObjEndCurrent();
        GXSetCullMode(2);
    }
#ifdef ZOIDS_PORT64
    port_text_frame_end();
#endif
    HSD_EndRender();
    debugmenudraw();
    vsyncN++;
}

void menu_sDispBattleMapInfo(u8 *info, u8 *flags, s32 sel, s32 anim, MenuArchive *obj, MenuArchive **arr)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { menu_sDispBattleMapInfo_vs3(info, flags, sel, anim, obj, arr); return; }
#endif
    menu_sDispBattleMapInfo_impl(info, flags, sel, anim, obj, arr, 0);
}
#pragma pop
#undef lit_7144
#define lit_7144 "A"


}
