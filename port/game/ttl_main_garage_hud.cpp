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

#include "../../src/ui/ttl_main_vs3_internal.h"

#include "game_save.h"
#include "../../src/ui/ttl_internal.h"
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
#include "../../src/zoid/zoid_vs3.h"
#endif
#include "../../src/ui/ttl_main_internal.h"
#ifdef ZOIDS_PORT64
#include "../src/net_zoids_campaign.h"
#include "../src/net_internal.h"
#include "net_story_farm.h"
#include "../src/net_squad_garage.h"
#define IveSave (zoids_campaign_native_records())
#endif

extern s32 dispDetailFlag;
extern void zdDispCursor(void);
extern f32 shininess;
#ifdef ZOIDS_PORT64
void port_jobj_suppress(HSD_JObj *j);  /* hide j and its subtree this frame (joint.c) */
void port_jobj_suppress_clear(void);   /* empty the hidden list (port_text_frame_begin) */
s32 port_jobj_drawn(HSD_JObj *j);      /* 1 when j is listed and its draw was attempted */
#endif
#define ZOIDS_TTL_MAIN_GARAGE_HUD_IMPLEMENTATION
#include "ttl_main_garage_hud_internal.h"
#include "ttl_main_garage_world_internal.h"
#include "ttl_main_paint_workshop_internal.h"
#include "ttl_main_garage_portraits_internal.h"
#ifdef ZOIDS_PORT64
void port_gfx_ui_mark(void);
int port_dbg_int(const char *name);
void port_dbg_set_int(const char *name, int value);
void port_jobj_suppress(HSD_JObj *j);  /* hide j and its subtree this frame (joint.c) */
void port_jobj_suppress_clear(void);   /* empty the hidden list (port_text_frame_begin) */
s32 port_jobj_drawn(HSD_JObj *j);      /* 1 when j is listed and its draw was attempted */
#endif
#ifdef ZOIDS_PORT64
s32 port_farm_ui; /* set while menu_sDispBattleFarm draws its menu */
s32 port_vs_ui; /* BL VS header/status ownership; VS III remains native */
s32 port_vs_stat[2][3], port_vs_bp[2];
#endif

s32 port_title_ui; /* set while menu_sDispBattleSet / menu_sDispBattleShop /
                             menu_sDispSaveLoad draw theirs: the interface draws only the
                             title plate and the guides there (plus the data window on the
                             save / load screen, saveload.rml) */
#ifdef ZOIDS_PORT64
/* the ZOIDS SAVE / LOAD data window (menu_sDispSaveLoadDataWindow / DataNo collect into it
   while the screen draws; menu_sDispSaveLoad zeroes and publishes it) */
struct PortSaveLoad port_sl;
bool port_shop_terminal_overlay;
ShopLift port_shop_lift = ShopLift::Idle;
PortShopInventory port_shop_inventory;
#endif

#ifdef ZOIDS_PORT64
/* the garage screens wrap their frame with these (right after HSD_StartRender, right before
   HSD_EndRender): the texts putAscLR_sp prints are published for the interface (text.rml) */
static s32 port_garage_text; /* the frame is wrapped: end publishes */

void port_text_frame_begin(void)
{
    port_jobj_suppress_clear(); /* each garage frame starts clean: nothing hidden yet */
    port_garage_text = port_ui_game_ready() && !port_dbg_int("ui_off");
    if (port_garage_text)
        port_text_begin();
}

void port_text_frame_end(void)
{
    if (port_garage_text)
        port_text_end();
    port_garage_text = 0;
}
#endif
#ifdef ZOIDS_PORT64
#include "../src/localization.h"
void port_dialog_text(char *dst, const char *src, s32 size)
{
    port_menu_text(dst, size, src);
}

PortTerminalPrompt port_terminal_prompt()
{
    PortTerminalPrompt prompt = {};
    if (menudispyesnoflag) {
        prompt.on = 1;
        prompt.buttons = !menudispyesnostr1[0] || !menudispyesnostr2[0];
        prompt.yes = menudispyesnopoint == 1;
        port_dialog_text(prompt.text, menudispyesnostr1[0] ? menudispyesnostr1 : menudispyesnostr2,
                         sizeof prompt.text);
    }
    return prompt;
}

// Zoids Battle, VS III Story and Battle Legends share the garage HUD.
bool port_garage_hud_ready()
{
    return port_ui_game_ready() && !port_ui_bm_off();
}

bool port_terminal_ready()
{
    return PORT_IS_VS3 && port_garage_hud_ready() && !port_dbg_int("native_text");
}
#endif

#ifdef ZOIDS_PORT64
/* Probe the current surface only: the GX path resolves the animated image,
   palette, sampler and UVs and projects its actual vertices. Leave children
   and all animation callbacks in the game's ordinary display traversal. */
extern "C" void port_gx_flush(void);
extern "C" s32 port_jobj_suppressed(HSD_JObj *);
extern "C" int port_ui_exchange_anchor(int);
bool port_setting;
bool port_setting_slot_on;
float port_setting_slot[2];

/* Use HSD's own display method for each surface: it resolves the current
   material animation, hidden DObjs and transparency passes. GX consumes
   representable draws in place, so fallback never replays an animation. */
static void port_publish_joint(HSD_JObj *j,const char *group,int anchor,int layer,
                               char path[64],int len,bool descend,bool art_only=false)
{
    if (!j || port_jobj_suppressed(j)) return;
    bool instance=(j->flags & 0x1000) && descend;
    if(instance || (j->flags & (0x20|0x4000))) {
        port_gx_flush();
        port_picture_scope(group,path,anchor,layer);
        if(instance) jobjDispAll(j); // HSD computes the instance view matrix
        else HSD_JObjDisp(j,0,7,0);
        port_gx_flush();
        port_picture_scope(0,0,0,0);
    } else if(!(j->flags&0x10) && (j->flags & (7u<<18))) {
        struct Material { void *klass; u32 rendermode; void *tobj; };
        struct Surface { void *klass; Surface *next; Material *mobj; void *pobj,*aobj; u32 flags; };
        Surface *head=(Surface *)j->display_object;
        // HSD_JObjDispDObj visits opaque, texture-edge, then translucent.
        const int passes[]={1,4,2};
        for(int pass:passes) {
            if(!(j->flags & (pass<<18))) continue;
            int index=0;
            for(Surface *d=head;d;d=d->next,++index) {
                if((d->flags&1) || !(d->flags&(pass<<1))) continue;
                // BL's large VS banners include two solid frame/backing surfaces.
                if(art_only && (!d->mobj || !d->mobj->tobj)) continue;
                char surface[88]; sprintf(surface,"%s/d%d.%d",path,index,pass);
                Surface *next=d->next;
                port_gx_flush();
                port_picture_scope(group,surface,anchor,layer);
                j->display_object=d; d->next=0;
                HSD_JObjDisp(j,0,pass,0);
                port_gx_flush();
                d->next=next; j->display_object=head;
                port_picture_scope(0,0,0,0);
            }
        }
    }
    if(descend && !instance && (j->flags & (7u<<28))) {
        int i=0;
        for(HSD_JObj *c=j->child;c;c=c->next,++i) {
            if(len>50) { jobjDispAll(c); continue; }
            int n=sprintf(path+len,"/%d",i);
            port_publish_joint(c,group,anchor,layer,path,len+n,true,art_only);
        }
        path[len]=0;
    }
}
void port_publish_subtree(HSD_JObj *root,const char *group,int anchor,int layer,bool art_only)
{
    const char *previous=port_ui_text_owner(group);
    int side=port_ui_exchange_anchor(anchor==1 || anchor==-1?anchor*3:anchor);
    char path[64]="0";
    port_publish_joint(root,group,anchor,layer,path,1,true,art_only);
    port_ui_exchange_anchor(side);
    port_ui_text_owner(previous);
}
void port_ui_publish_subtree(HSD_JObj *root,const char *group,int anchor,int layer)
{
    port_publish_subtree(root,group,anchor,layer,false);
}
void port_farm_cursor()
{
    if (!port_setting)
        zdDispCursor();
}
extern "C" int port_garage_joint_is_cursor(const HSD_JObj *j)
{
    if (!g_garage_scene || !csrFile || !csrFile->joints[0])
        return 0;
    const HSD_JObj *root = csrFile->joints[0];
    for (const HSD_JObj *node = j; node; node = node->parent)
        if (node == root)
            return 1;
    return 0;
}
void port_setting_draw(HSD_JObj *j,const char *group,int index,int side,bool tree)
{
    if(!port_setting) {
        if(tree) jobjDispAll(j); else HSD_JObjDisp(j,0,7,0);
        return;
    }
    char name[64]; sprintf(name,"setting.%s/%d",group,index);
    if(tree) port_ui_publish_subtree(j,name,side,PIC_UNDERLAY);
    else {
        char path[64]="0";
        port_publish_joint(j,name,side,PIC_UNDERLAY,path,1,false);
    }
}
bool port_detail_pictures;
void port_picture_frame(HSD_JObj *j)
{
    port_gx_flush();
    port_picture_frame_begin();
    HSD_JObjDisp(j,0,7,0);
    port_gx_flush();
    port_picture_frame_end();
}
void port_picture_draw(HSD_JObj *root, const char *name, int group, int row = -1)
{
    if(port_setting && (group==PIC_EQUIPMENT || group==PIC_INVENTORY)) {
        port_setting_draw(root,name,row,-1,true);
        return;
    }
    bool enabled = group <= PIC_HELP ? port_farm_ui :
                   (group != PIC_DETAIL || port_detail_pictures) &&
                   port_ui_game_ready() && !port_ui_bm_off();
    if (enabled && group == PIC_ENTRY && port_farm_parts.box_on[row]) {
        const float *box = port_farm_parts.box[row];
        port_picture_frame_rect(box[0]+9,box[1]-32,378,64);
    } else if (enabled && group == PIC_HELP && port_farm_parts.help_on) {
        port_picture_frame_rect(port_farm_parts.help[0]-135,port_farm_parts.help[1]-108,270,216);
    }
    if(!enabled) { jobjDispAll(root); return; }
    char id[64]; sprintf(id,"%s/%d",name,row);
    port_picture_parent(group,row);
    int side=group==PIC_HELP?-1:0;
    if(group==PIC_ENTRY && port_farm_parts.box_on[row]) {
        float center=port_farm_parts.box[row][0]+198;
        side=center<560?-1:center>880?1:0;
    }
    port_ui_publish_subtree(root,id,side,group<=PIC_HELP?PIC_UNDERLAY:PIC_OVERLAY);
    port_picture_parent(PIC_SUBTREE,0);
}
#endif

#ifdef ZOIDS_PORT64
/* port64: with the window's own thread, ZOIDS BATTLE's pilot entry (menu_sDispBattleHumanEntry)
   is drawn by the port's interface (port/ui battle_entry.rml) from what it publishes every
   frame; the game still draws the pilots' portraits, the list's pictures and their frames, and
   runs every animation. port_be_ui is set while its draw functions run. */
#include "../../port/src/port_ui_game.h"
extern "C" {
int port_window_threaded(void);
int port_dbg_int(const char *name);
}
static void entry_art(void *archive, int side, const char *owner, bool zoid = false)
{
    if (!archive) return;
    auto *menu = static_cast<MenuArchive *>(menu1p);
    HSD_JObj *picture = GetChild(static_cast<MenuArchive *>(archive)->joints[0], 0, 0, -1, -1, -1);
    HSD_JObj *target = GetChild(menu->joints[6], 0, side, zoid ? 2 : -1, -1, -1);
    if (picture && target) {
        jobjCopyPos(target, picture);
        sMakeMatrix(picture);
        port_picture_parent(PIC_SUBTREE, 0);
        port_publish_subtree(picture, owner, 0, PIC_OVERLAY, true);
    }
}

static unsigned long long owned_face(const GameSaveRecord &save, int slot)
{
    const auto remote = zoids_campaign_native_active() ? squad_model_face(save.owned_zoids[slot]) : 0;
    const auto hash = remote ? remote : port_face_portrait_hash(&save, slot);
    return hash && port_portrait_cache_exists(hash) ? hash : 0;
}

unsigned long long port_owned_portrait(const GameSaveRecord *save, int slot, int *face)
{
    const auto hash = owned_face(*save, slot);
    if (face) *face = hash != 0;
    if (hash) return hash;
    const auto full = port_portrait_hash_slot(save, slot);
    return port_shop_portrait_exists(full) ? full : port_catalog_portrait_hash(save->owned_zoids[slot]);
}

void port_zoid_list_row(PortZoidListRow *row, const GameSaveRecord *save, int slot)
{
    const int type = save->owned_zoids[slot];
    if (type < 0 || type >= 300) return;
    port_zoid_name(row->name, sizeof row->name, type);
    row->owner = zoids_campaign_other_player(type);
    row->portrait_hash = port_owned_portrait(save, slot, &row->face);
}

static void entry_card(PortEntryCard &card, const GameSaveRecord &save, int pilot,
                       int slot, bool partner, const char *art)
{
    if (pilot >= 0 && pilot < 120) {
        const auto &person = Tea_persondat[pilot];
        port_pilot_name(card.pilot, sizeof card.pilot, pilot);
        for (int k = 0; k < 3; ++k)
            card.stat[k] = *(const s16 *)((const u8 *)&person + 0x20 + 2*k);
        entry_art(menu_personp[pilot], partner, art);
    }
    if (slot < 0 || slot >= 30 || slot >= save.owned_zoid_count) return;
    const int type = save.owned_zoids[slot];
    if (type < 0 || type >= 300) return;
    port_zoid_name(card.zoid, sizeof card.zoid, type);
    // Match menu_sDispBattleEntryPersonZoidStatus, including the preview slot.
    auto *state = &((ZoidStateV2 *)Zoid)[partner ? 1 : 0];
    zdCalcFarm((ZoidState *)state, 0, slot, -1);
    // Native joint order is HP, DP, SP. The visible column reads HP, SP, DP.
    card.zoid_stat[0] = Tea_zoiddat[type].field_66;
    card.zoid_stat[1] = *(const s32 *)((const u8 *)state + ZS_1DE8);
    card.zoid_stat[2] = *(const s32 *)((const u8 *)state + ZS_1DE4);
    card.portrait_hash = owned_face(save, slot);
    if (!card.portrait_hash)
        entry_art(menu_zoidp[type], partner, partner ? "entry.partner_face" : "entry.player_face", true);
}

void port_publish_entry_hud()
{
    PortEntryHud entry = {};
    const auto &save = IveSave[0];
    entry.mode = menumode;
    entry.partner = menumode == 4 || menumode == 6 || menumode == 8;
    entry.has_partner = menuZoidBattleModeSingleTeam == 1;
    entry.action = menumode == 2 ? 2 : menumode >= 7 ? 1 :
                   menumode >= 5 ? 0 : menufarmcl[menumode];
    entry.online = zoids_campaign_native_active();
    for (int i = 0; i < 6; ++i) entry.guide[i] = menutitleguide[i + 1];
    if (entry.has_partner && menumode <= 4) {
        entry_card(entry.team[0], save, save.field_1600, save.zoid_slot, false, "entry.player_preview");
        entry_card(entry.team[1], save, save.field_1602, save.partner_slot, true, "entry.partner_preview");
        port_entry_hud_publish(&entry);
        return;
    }
    int pilot = entry.partner ? save.field_1602 : save.field_1600;
    int slot = entry.partner ? save.partner_slot : save.zoid_slot;
    if (menumode == 5 || menumode == 6) {
        entry.count = entry.total = entry.has_partner ? 2 : 1;
        entry.selected = menufarmsl[menumode];
        const int pilots[] = {save.field_1600, save.field_1602};
        for (int i = 0; i < entry.count; ++i)
            if (pilots[i] >= 0 && pilots[i] < 121)
                port_pilot_name(entry.rows[i].name, sizeof entry.rows[i].name, pilots[i]);
        if (entry.selected >= 0 && entry.selected < entry.count)
            pilot = pilots[entry.selected];
    } else if (menumode == 7 || menumode == 8) {
        entry.total = save.owned_zoid_count < 30 ? save.owned_zoid_count : 30;
        entry.first = menufarmst[menumode] > 0 ? menufarmst[menumode] : 0;
        entry.selected = menufarmsl[menumode];
        const int visible = menufarmmh[menumode] < 8 ? menufarmmh[menumode] : 8;
        for (int i = 0; i < visible && entry.first + i < entry.total; ++i) {
            port_zoid_list_row(&entry.rows[i], &save, entry.first + i);
            ++entry.count;
        }
        if (entry.selected >= 0 && entry.selected < entry.count && !entry.rows[entry.selected].owner)
            slot = entry.first + entry.selected;
    }
    entry_card(entry.team[entry.partner], save, pilot, slot, entry.partner, "entry.pilot_preview");
    port_entry_hud_publish(&entry);
}
#endif

#ifdef ZOIDS_PORT64
/* port64: the FARM hub's menu buttons, the title plate, the guides and the pilots' / zoids'
   names are drawn by the port's interface (port/ui farm.rml) from what the screen publishes
   every frame. The interface follows each button's 3D joint, so the game's slide animations
   (jobjAnim / sSetAnim1 / SetAnimArc2) show as slides instead of pops. */
extern void HSD_JObjSetupMatrix(HSD_JObj *joint); /* include/robj.h */
extern void HSD_CObjGetViewingMtx(HSD_CObj *cobj, f32 view[3][4]); /* the view_mtx copy */
extern f32 HSD_CObjGetTop(HSD_CObj *cobj);
extern f32 HSD_CObjGetBottom(HSD_CObj *cobj);
extern f32 HSD_CObjGetLeft(HSD_CObj *cobj);
extern f32 HSD_CObjGetRight(HSD_CObj *cobj);
extern f32 tanf(f32 x);
extern f32 sqrtf(f32 x);
#define PORT_PROJ_FRUSTUM 2

/* the joint's origin on screen in the 4:3 interface area (x 0..1440, y 0..1080 dp), with the
   menu camera's projection (PROJ_PERSPECTIVE uses fov and aspect, else top/bottom/left/right) */
s32 port_joint_screen(HSD_JObj *j, HSD_CObj *cobj, f32 *x, f32 *y)
{
    f32 view[3][4], wx, wy, wz, ex, ey, ez, ndc_x, ndc_y;
    s32 type;

    *x = 0.0f;
    *y = 0.0f;
    if (j == 0 || cobj == 0)
        return 0;
    HSD_JObjSetupMatrix(j);
    wx = j->matrix[0][3];
    wy = j->matrix[1][3];
    wz = j->matrix[2][3];
    HSD_CObjGetViewingMtx(cobj, view);
    ex = view[0][0] * wx + view[0][1] * wy + view[0][2] * wz + view[0][3];
    ey = view[1][0] * wx + view[1][1] * wy + view[1][2] * wz + view[1][3];
    ez = view[2][0] * wx + view[2][1] * wy + view[2][2] * wz + view[2][3];
    if (ez >= 0.0f) /* behind the eye */
        return 0;
    type = HSD_CObjGetProjectionType(cobj);
    if (type == PORT_PROJ_PERSPECTIVE) {
        f32 t = tanf(HSD_CObjGetFov(cobj) * 0.00872664626f); /* tan(fov / 2), fov in degrees */
        f32 aspect = (HSD_CObjGetRight(cobj) - HSD_CObjGetLeft(cobj)) /
                     (2.0f * HSD_CObjGetTop(cobj));
        ndc_x = ex / (-ez * t * aspect);
        ndc_y = ey / (-ez * t);
    } else /* PORT_PROJ_FRUSTUM and PROJ_ORTHO use the stored top/bottom/left/right */
    {
        ndc_x = (2.0f * ex - (HSD_CObjGetRight(cobj) + HSD_CObjGetLeft(cobj))) /
                (HSD_CObjGetRight(cobj) - HSD_CObjGetLeft(cobj));
        ndc_y = (2.0f * ey - (HSD_CObjGetTop(cobj) + HSD_CObjGetBottom(cobj))) /
                (HSD_CObjGetTop(cobj) - HSD_CObjGetBottom(cobj));
    }
    *x = (ndc_x + 1.0f) * 720.0f;
    *y = (1.0f - ndc_y) * 540.0f;
    return 1;
}

/* port64: a garage screen's menu buttons: the screen passes its table of PortBtnDef here
   twice per frame. port_buttons_hide registers the buttons' joints before the screen's draw
   calls (they and their subtrees are not drawn at all), port_buttons_publish projects each
   one after the screen's own animation calls have moved the joints, and publishes centre,
   material colour and alpha for the interface's .b divs (port/ui text.rml) ? but only for
   the buttons the game tried to draw (port_jobj_drawn: the game skips the draw for what is
   not on screen, like the SHOP submenu before BUY / SELL). */
/* the joint a def names: sub 0 is the child itself, sub N the child's child N-1 */
static HSD_JObj *port_btn_joint(const struct PortBtnDef *d)
{
    return GetChild(((MenuArchive *)menu1p)->joints[d->joint], 0, d->child,
                    d->sub > 0 ? d->sub - 1 : -1, -1, -1);
}

void port_buttons_hide(const struct PortBtnDef *defs, s32 n)
{
    s32 i;

    if (port_ui_bm_off() || !port_text_collecting())
        return;
    for (i = 0; i < n; i++) {
        HSD_JObj *j = port_btn_joint(&defs[i]);
        if (j != NULL)
            port_jobj_suppress(j);
    }
}

void port_buttons_publish(const struct PortBtnDef *defs, s32 n)
{
    /* local views of include/dobj.h and include/mobj.h (HSD_DObj -> HSD_MObj ->
       HSD_Material): like port_jdump_walk's, including the headers here clashes */
    typedef struct PortBDObj {
        u8 pad_class[8]; /* HSD_Class parent */
        struct PortBDObj *next;
        struct PortBMObj *mobj;
    } PortBDObj;
    typedef struct PortBMat {
        u8 ambient[4];
        u8 diffuse[4];
        u8 specular[4];
        f32 alpha;
        f32 shininess;
    } PortBMat;
    typedef struct PortBMObj {
        u8 pad_class[8]; /* HSD_Class parent */
        u32 rendermode;
        u8 pad_tobj[4];
        void *tobj;
        PortBMat *mat;
    } PortBMObj;
    HSD_CObj *cobj;
    s32 i;

    if (port_ui_bm_off() || !port_text_collecting())
        return;
    cobj = ((MenuArchive *)menu1p)->cobj;
    for (i = 0; i < n; i++) {
        PortBDObj *dobj;
        PortBMObj *mobj;
        PortBMat *mat;
        struct PortButton b;
        HSD_JObj *j;
        f32 x, y, a;
        s32 k;

        j = port_btn_joint(&defs[i]);
        if (j == NULL || (j->flags & 0x10)) /* hidden */
            continue;
        if (!port_jobj_drawn(j)) /* the game never tried to draw it: not on screen */
            continue;
        if (port_joint_screen(j, cobj, &x, &y) == 0)
            continue;
        dobj = (PortBDObj *)j->display_object;
        if (dobj == 0 && j->child != NULL) /* no DObj: the first child's */
            dobj = (PortBDObj *)j->child->display_object;
        mobj = (dobj != 0) ? dobj->mobj : 0;
        mat = (mobj != 0) ? mobj->mat : 0;
        for (k = 0; k < 23 && defs[i].label[k] != 0; k++)
            b.label[k] = defs[i].label[k];
        b.label[k] = 0;
        b.x = x;
        b.y = y;
        b.w = defs[i].w;
        b.h = defs[i].h;
        b.align = defs[i].align;
        b.fs = defs[i].fs;
        b.style = defs[i].style;
        b.rgba = 0xFFFFFFFF;
        if (mat != 0) {
            a = mat->diffuse[3] * mat->alpha; /* diffuse.a * mat->alpha */
            k = (s32)(a + 0.5f);
            if (k < 0)
                k = 0;
            if (k > 255)
                k = 255;
            b.rgba = ((u32)mat->diffuse[0] << 24) | ((u32)mat->diffuse[1] << 16) |
                     ((u32)mat->diffuse[2] << 8) | (u32)k;
        }
        port_button_add(&b);
    }
}

/* port_jdump: debug dump of a menu archive's joint tree, for mapping a garage screen to the
   port's interface. Set the debug int "jdump" to N (1-based) and the next frame the screen
   passes its menu archive here: the whole subtree of ((MenuArchive *)archive)->joints[N-1]
   is printed with OSReport, one line per joint, depth first (child-index paths from the
   root: "0", "0.2", "0.2.1", ...), then "jdump" resets to 0 so it prints once. The joint
   count is ModelArchive.model_count (include/model_archive.h), the same guard SetAnimArc2
   (src/animation/SetAnimArc2.c) and sSetAnim1 (src/animation/sSetAnim1.c) use; it sits
   right before models[], which the MenuArchive view above exposes as joints[]. */
static void port_jdump_walk(HSD_JObj *j, HSD_CObj *cobj, const char *path, s32 depth)
{
    /* local views of include/dobj.h and include/mobj.h (HSD_DObj -> HSD_MObj ->
       HSD_Material): including the headers here clashes with this file's own GXColor,
       __assert and HSD_StateInvalidate declarations */
    typedef struct PortJDObj {
        u8 pad_class[8]; /* HSD_Class parent */
        struct PortJDObj *next;
        struct PortJMObj *mobj;
    } PortJDObj;
    typedef struct PortJMat {
        u8 ambient[4];
        u8 diffuse[4];
        u8 specular[4];
        f32 alpha;
        f32 shininess;
    } PortJMat;
    typedef struct PortJMObj {
        u8 pad_class[8]; /* HSD_Class parent */
        u32 rendermode;
        u8 pad_tobj[4];
        void *tobj;
        PortJMat *mat;
    } PortJMObj;
    PortJDObj *dobj, *d;
    PortJMObj *mobj;
    PortJMat *mat;
    HSD_JObj *c;
    f32 x, y, sc;
    char sub[96];
    s32 k, n;

#if __SIZEOF_POINTER__ == 8 /* the port64 layout; the i686 trial compile has 4-byte pointers */
    _Static_assert(__builtin_offsetof(PortJDObj, next) == 0x08, "PortJDObj");
    _Static_assert(__builtin_offsetof(PortJDObj, mobj) == 0x10, "PortJDObj");
    _Static_assert(__builtin_offsetof(PortJMObj, tobj) == 0x10, "PortJMObj");
    _Static_assert(__builtin_offsetof(PortJMObj, mat) == 0x18, "PortJMObj");
    _Static_assert(__builtin_offsetof(PortJMat, alpha) == 0x0C, "PortJMat");
#endif

    if (j == 0 || depth >= 16)
        return;
    dobj = (PortJDObj *)j->display_object;
    mobj = (dobj != 0) ? dobj->mobj : 0;
    mat = (mobj != 0) ? mobj->mat : 0;
    /* x scale in world space: length of the matrix's first column */
    sc = sqrtf(j->matrix[0][0] * j->matrix[0][0] + j->matrix[1][0] * j->matrix[1][0] +
               j->matrix[2][0] * j->matrix[2][0]);
    if (port_joint_screen(j, cobj, &x, &y) != 0)
        OSReport("jdump %s flags=%08X hid=%d pos=%.1f,%.1f sc=%.3f ", path, j->flags,
                 (j->flags & 0x10) != 0, x, y, sc);
    else
        OSReport("jdump %s flags=%08X hid=%d pos=- sc=%.3f ", path, j->flags,
                 (j->flags & 0x10) != 0, sc);
    if (mat != 0)
        OSReport("mat=%02X%02X%02X%02X a=%.2f tex=%d", mat->diffuse[0], mat->diffuse[1],
                 mat->diffuse[2], mat->diffuse[3], mat->alpha, mobj->tobj != 0);
    else
        OSReport("mat=- a=- tex=-");
    n = 0;
    for (d = (dobj != 0) ? dobj->next : 0; d != 0; d = d->next)
        n++;
    if (n > 0)
        OSReport(" +%d dobj", n);
    OSReport("\n");
    for (c = j->child, k = 0; c != 0; c = c->next, k++) {
        sprintf(sub, "%s.%d", path, k);
        port_jdump_walk(c, cobj, sub, depth + 1);
    }
}

void port_jdump(void *archivep)
{
    MenuArchive *arc = (MenuArchive *)archivep;
    s32 n, count;

    n = port_dbg_int("jdump");
    if (n <= 0 || arc == 0)
        return;
    count = *(s32 *)((u8 *)arc + MODELARCHIVE_MODELS_OFS - 8); /* ModelArchive.model_count */
    if (n - 1 >= count)
        return;
    port_jdump_walk(arc->joints[n - 1], arc->cobj, "0", 0);
    port_dbg_set_int("jdump", 0);
}

static void port_jhide(void *archivep)
{
    MenuArchive *arc = (MenuArchive *)archivep;
    HSD_JObj *joint;
    s32 n, child, count;

    n = port_dbg_int("jhide");
    if (n <= 0 || arc == 0)
        return;
    count = *(s32 *)((u8 *)arc + MODELARCHIVE_MODELS_OFS - 8); /* ModelArchive.model_count */
    if (n - 1 >= count)
        return;
    joint = arc->joints[n - 1];
    child = port_dbg_int("jhide_child");
    if (child > 0)
        joint = GetChild(joint, 0, child - 1, -1, -1, -1);
    if (joint != 0)
        port_jobj_suppress(joint);
}

// Use the same horizontal portrait as the native PLAYER and PARTNER rows.
static void publish_team_pilots(PortOnlineFarmState &team)
{
    auto *menu = static_cast<MenuArchive *>(menu1p);
    auto *anchor = GetChild(menu->joints[8], 0, 0, 0, -1, -1);
    for (int i = 0; i < team.player_count; ++i) {
        const int id = team.members[i].pilot_id;
        if (id < 0 || id >= 120) continue;
        auto &pilot = team.pilots[i];
        port_pilot_name(pilot.name, sizeof pilot.name, id);
        auto *archive = static_cast<MenuArchive *>(menu_personp[id]);
        if (!anchor || !archive) continue;
        auto *face = GetChild(archive->joints[0], 0, 1, -1, -1, -1);
        if (!face) continue;
        sprintf(pilot.art, "farm.pilot.%d", i);
        jobjCopyPos(anchor, face);
        sMakeMatrix(face);
        port_picture_parent(PIC_SUBTREE, 0);
        port_publish_subtree(face, pilot.art, 0, PIC_OVERLAY, true);
    }
}

void port_farm_publish_screen(s32 screen)
{
    struct PortFarm f;
    /* the save / load screen passes its own archive (there is no menu1p camera block there) */
    void *arc = screen == 3 ? menu_saveloadp : menu1p;
    HSD_CObj *cobj = ((MenuArchive *)arc)->cobj;
    HSD_JObj *j;
    s32 i;
    s16 who[2], zoid[2];
    f = PortFarm();
    f.screen = screen;
    f.mission = screen == 0 && GameMode.game_type == 4;
    if (screen == 0) {
        for (i = 0; i < 10; i++)
            f.item[i] = menufarmanm[i];
        if (f.mission) {
            f.item[2] = f.item[3]; /* Campaign SETTING uses the second native index. */
            f.item[3] = 7;
        }
        for (i = 0; i < 3; i++)
            f.sl[i] = menudispslwindow[i].active ? menudispslwindow[i].anim : -1;
        f.system_open = menumode == 5;
        f.system_action = f.system_open ? menufarmcl[5] : 0;
        f.native_room = squad_native_host() && zoids_campaign_native_active();
        if (port_farm_room_message) sprintf(f.room_message, "%.63s", port_farm_room_message);
        f.has_partner = (u8)menuZoidBattleModeSingleTeam == 1;
        for (i = 0; i < 4; i++) {
            f.box[i][0] = port_farm_parts.box[i][0];
            f.box[i][1] = port_farm_parts.box[i][1];
            f.box_on[i] = port_farm_parts.box_on[i];
        }
        f.help[0] = port_farm_parts.help[0];
        f.help[1] = port_farm_parts.help[1];
        f.help_on = port_farm_parts.help_on;
        f.help_alpha = port_farm_parts.help_alpha;
        /* the game's R parts list / Z detail windows cover the hub: the interface hides its
           buttons, bars, names and tabs while they are up (farm.rcss .overlay) */
        f.overlay = flag_AllHavePartsList != 0 || dispDetailFlag != 0;
        who[0] = IveSave[0].field_1600;
        zoid[0] = IveSave[0].field_15F4;
        who[1] = IveSave[0].field_1602;
        zoid[1] = IveSave[0].field_15FA;
        for (i = 0; i < 2; i++) {
            if (who[i] >= 0 && who[i] < (int)(sizeof Tea_persondat / sizeof Tea_persondat[0]))
                port_pilot_name(f.name[i * 2], sizeof f.name[i * 2], who[i]);
            if (zoid[i] >= 0 && zoid[i] < (int)(sizeof Tea_zoiddat / sizeof Tea_zoiddat[0]))
                port_zoid_name(f.name[i * 2 + 1], sizeof f.name[i * 2 + 1], zoid[i]);
        }
        f.online = port_farm_room_message ? 0 :
                   f.mission ? port_story_system(net_story_role()) : zoids_campaign_native_active();
        if (f.mission || f.online)
            f.item[7] = 7; // Only offline Zoid Battle allows swapping the team.
        if (f.online) {
            f.entry_focus = menumode == 1;
            if (f.mission) story_farm_view(&f.online_state);
            else port_online_farm_publish(&f.online_state);
            f.item[1] = f.item[8] = f.item[9] = 7;
            publish_team_pilots(f.online_state);
            const char *status = f.mission ? nullptr : squad_farm_status();
            if (status)
                sprintf(f.online_state.message, "%.63s", status);
        }
    } else {
        /* the other screens only use the title plate and the guides: everything else stays
           hidden (7 = hidden, sl -1, farm.rcss .farm.sub) */
        for (i = 0; i < 10; i++)
            f.item[i] = 7;
        for (i = 0; i < 3; i++)
            f.sl[i] = -1;
    }
    f.title = menutitleguide[0];
    f.title_on = menutitleanm[0].mode != 0;
    for (i = 0; i < 6; i++)
        f.guide[i] = menutitleguide[i + 1];
    f.paint_shop_entry = screen == 1 && port_setting_can_paint();
    if (f.paint_shop_entry && (!zoids_campaign_native_active() || squad_campaign_active())) {
        const auto &save = IveSave[0];
        const int slot = save.zoid_slot;
        if (slot >= 0 && slot < save.owned_zoid_count && slot < 30)
            port_paint_cycle_label(port_paint_model_for_type(save.owned_zoids[slot]),
                squad_campaign_active() ? PAINT_OWNER_REMOTE + zoids_lobby_player() :
                    port_paint_hangar_owner(&save, slot), f.palette_label, f.palette_rgb);
    }
    if (screen == 1 && port_setting_slot_on) {
        f.slot_on = 1;
        strcpy(f.socket_label, port_garage_socket_label());
        f.slot[0] = port_setting_slot[0];
        f.slot[1] = port_setting_slot[1];
    }
    if (screen == 6) {
        f.title_on = 1;
        f.guide[0] = 0;  /* SELECT */
        f.guide[1] = 1;  /* EXIT */
        f.guide[2] = -1;
        f.guide[3] = 2;  /* DETAIL */
        f.guide[4] = -1;
        f.guide[5] = -1;
    }
    if (screen == 3) /* ZOIDS SAVE / LOAD: menutitleguide[0] is its own 0..3 there, so the
                        interface's titles table gets 6 + menusaveloadmode (6 ZOIDS SAVE,
                        7 ZOIDS LOAD, 8 / 9 battle save / load); the plate is always up */
    {
        f.title = 6 + menusaveloadmode;
        f.title_on = 1;
    }
    /* the joints (hub only): 1..9 the items (child menufarmano[i] of joint menufarmjno[i]),
       10..12 the SAVE / LOAD / TITLE tabs (children 0..2 of joint 24), 13 the title plate
       (every screen) */
    if (screen == 0) {
        for (i = 1; i <= 9; i++) {
            j = 0;
            if (menufarmjno[i] != 0xFF)
                j = GetChild(((MenuArchive *)menu1p)->joints[menufarmjno[i]], 0, menufarmano[i], -1, -1, -1);
            f.pos_ok[i] = port_joint_screen(j, cobj, &f.pos[i][0], &f.pos[i][1]);
        }
        for (i = 10; i <= 12; i++) {
            j = GetChild(((MenuArchive *)menu1p)->joints[24], 0, i - 10, -1, -1, -1);
            f.pos_ok[i] = port_joint_screen(j, cobj, &f.pos[i][0], &f.pos[i][1]);
        }
    }
    if (screen == 3) /* the plate does not move on this screen, and menu1p may be NULL */
        f.pos_ok[13] = 0;
    else
        f.pos_ok[13] = port_joint_screen(((MenuArchive *)menu1p)->joints[0], cobj, &f.pos[13][0], &f.pos[13][1]);
    port_ui_farm(&f);
}
#endif

}
