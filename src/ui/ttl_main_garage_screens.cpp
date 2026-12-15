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
#include "../zoid/zoid_vs3.h"
#endif
#include "ttl_main_internal.h"
#ifdef ZOIDS_PORT64
#include "../../port/src/net_zoids_campaign.h"
#define IveSave (zoids_campaign_native_records())
#endif

extern int strcmp(const char *a, const char *b);
extern void HSD_FogSet(void *fog);
extern s32 dispDetailFlag;
extern s32 jobjColor(HSD_JObj *joint, char *name, s32 a);
extern void menu_sDispBattleFarmWeapon(void);
extern void menu_sDispMsgWin(s16 model, s16 part);
extern void flPictureDispParts(s32 part);
extern void SeWinon(void);
s32 flPictureDisp(char *name);
extern s32 dtMain[16];
extern s16 flag_AllHavePartsListold;
extern void *flPicture;
extern char flPictureF[200];
extern s32 flPictureT;
#include "../../port/game/ttl_main_garage_hud_internal.h"
#include "../../port/game/ttl_main_garage_world_internal.h"
#include "../../port/game/ttl_main_garage_portraits_internal.h"
#include "../../port/game/ttl_main_garage_terminal_internal.h"
#ifdef ZOIDS_PORT64
extern void HSD_CObjSetFov(HSD_CObj *camera, f32 fov);
extern f32 tanf(f32 angle);
extern f32 atanf(f32 value);
bool port_terminal_ready();
void port_dialog_text(char *dst, const char *src, s32 size);
#endif
void menu_sDispYesNoMenu(void)
{
    s32 unused0 = 0;
    s16 unused1 = 0;
    s16 unused2 = 0;
    s16 unused3 = 0;
    s32 unused4 = 0;
    GXColor white = { 255, 255, 255, 255 };
    GXColor clear = { 0, 0, 0, 0 };
    char text[180];
#ifdef ZOIDS_PORT64
    text[0] = 0;
#endif
    s32 kind = 1;
    s32 child = 0;
    s32 done = 0;
    HSD_JObj *rect;
#ifdef ZOIDS_PORT64
    s32 port_ui = port_ui_game_ready() && !port_ui_dialogs_off();
#endif

    if (menudispyesnoflag != 0) {
        if (menu_yesnop != NULL) {
            kind = 2;
            if (menudispyesnostr1[0] && !menudispyesnostr2[0])
                kind = 1;
            if (menudispyesnoanm.state == 1) {
                SetAnimArc2(menu_yesnop, kind, menudispyesnoanm.anim);
                menudispyesnoanm.state = 2;
            }
            if (menudispyesnoanm.state == 2 && (done = jobjAnim(menu_yesnop->joints[kind])) != 0) {
                menudispyesnoanm.state = 2;
                menudispyesnoanm.anim = 1;
                SetAnimArc2(menu_yesnop, kind, menudispyesnoanm.anim);
                jobjAnim(menu_yesnop->joints[kind]);
                sMakeMatrix(menu_yesnop->joints[kind]);
            }
            child = 0;
#ifdef ZOIDS_PORT64
            if (port_ui) {
                /* the port's interface draws the dialog; publish it (the game draws nothing here) */
                struct PortMessage m;
                m.kind = kind;
                m.buttons = !menudispyesnostr1[0] || !menudispyesnostr2[0];
                m.yes = menudispyesnopoint == 1;
                if (menudispyesnostr1[0])
                    port_dialog_text(m.text, menudispyesnostr1, sizeof(m.text));
                else if (menudispyesnostr2[0])
                    port_dialog_text(m.text, menudispyesnostr2, sizeof(m.text));
                else
                    m.text[0] = 0;
                port_ui_message(&m);
            }
            if (!port_ui || port_dbg_int("native_text")) {
#endif
            jobjDisp(GetChild(menu_yesnop->joints[kind], child, -1, -1, -1, -1));
            if (!menudispyesnostr1[0] || !menudispyesnostr2[0]) {
                if (menudispyesnopoint == 1)
                    jobjDispAll(GetChild(menu_yesnop->joints[kind], 0, 0, -1, -1, -1));
                else
                    jobjDisp(GetChild(menu_yesnop->joints[kind], 0, 0, -1, -1, -1));
                if (menudispyesnopoint == 0)
                    jobjDispAll(GetChild(menu_yesnop->joints[kind], 0, 1, -1, -1, -1));
                else
                    jobjDisp(GetChild(menu_yesnop->joints[kind], 0, 1, -1, -1, -1));
            }
            if (menudispyesnostr1[0] && !menudispyesnostr2[0])
                sprintf(text, "%s ", menudispyesnostr1);
            if (!menudispyesnostr1[0] && menudispyesnostr2[0])
                sprintf(text, "%s ", menudispyesnostr2);
            if (menudispyesnostr1[0] && menudispyesnostr2[0])
                sprintf(text, "%s ", menudispyesnostr1);
            rect = GetChild(menu_yesnop->joints[kind], 0, 2, 0, -1, -1);
            sPutFontRect(text, GetChild(menu_yesnop->joints[kind], 0, 2, -1, -1, -1), rect, white, clear, 0, 2);
#ifdef ZOIDS_PORT64
            }
#endif
        } else {
            OSReport("YesNoMenu Not Loading\n");
        }
    }
}
#undef lit_2132
#define lit_2132 "%s "
#undef lit_2133
#define lit_2133 "YesNoMenu Not Loading\n"

void PutParts(s16 x, s16 part, HSD_JObj *pos)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { PutParts_vs3(x, part, pos); return; }
#endif
    (void)dtMain;
    s16 row = 0;
    s32 kind = 11;
    s16 x_copy = x;
    s16 part_copy = part;
    s16 dead = 0;
    HSD_JObj *target = pos;
    s16 col = 0;
    HSD_JObj *child = 0;
    HSD_JObj *root = ((MenuArchive *)menu1p)->joints[kind];
    char *name;

    if (root != 0) {
        child = GetChild(root, 0, -1, -1, -1, -1);
        jobjCopyPos(target, child);
        sMakeMatrix(child);
#ifdef ZOIDS_PORT64
        // A rigid panel captures the row frame, badge and label together.
        const bool capture_row = port_menu_rigid_pass();
        if (capture_row) HSD_JObjDisp(child,0,7,0);
        else
#endif
        PICTURE_FRAME(child);
        if (part <= 0) {
            col = 15;
            row = 1;
        } else {
            col = Tea_partsdat[part].rank;
            if (Tea_partsdat[part].category == 1) {
                row = 1;
                if (col > 15)
                    col = 16;
            }
            if (Tea_partsdat[part].category == 2) {
                row = 3;
                if (col > 4)
                    col = 4;
            }
            if (Tea_partsdat[part].category == 3) {
                row = 4;
                if (col > 8)
                    col = 8;
            }
        }
        if (part <= 0)
            name = "NONE";
        else
            name = Tea_partsdat[part].short_name;
#ifdef ZOIDS_PORT64
        if (capture_row) jobjDispAll(GetChild(root, 0, row, col, -1, -1));
        else
#endif
        PICTURE_DRAW(GetChild(root, 0, row, col, -1, -1), "detail_part", PIC_DETAIL, part);
        putAscJobj(GetChild(root, 0, 2, -1, -1, -1), 2, name);
        dead = 1;
    }
}
#undef lit_2268
#define lit_2268 "NONE"

void ttljobjcopyposdispall(HSD_JObj *src, HSD_JObj *dst)
{
    if (src != NULL && dst != NULL) {
        jobjCopyPos(src, dst);
        jobjDispAll(dst);
    }
}

static const char lit_2698[3] = "01";
static const char lit_2699[3] = "02";
static const char lit_2700[3] = "03";
static const char lit_2701[4] = "000";
static const char lit_2702[4] = "04A";
static const char lit_2703[3] = "05";
static const char lit_2704[3] = "06";
static const char lit_2705[3] = "07";
static const char lit_2706[3] = "08";
static const char lit_2707[3] = "09";
static const char lit_2708[3] = "10";
static const char lit_2709[3] = "11";
static const char lit_2710[4] = "04B";
static const char lit_2711[4] = "16B";
static const char lit_2712[4] = "12A";
static const char lit_2713[4] = "13A";
static const char lit_2714[4] = "14A";
static const char lit_2715[4] = "15A";
static const char lit_2716[4] = "16A";
static const char lit_2717[4] = "12B";
static const char lit_2718[4] = "13B";
static const char lit_2719[4] = "14B";
static const char lit_2720[4] = "15B";
#pragma force_active off

void menu_sDispSaveLoad(void)
{
    s32 unused0 = 0;
    s32 unused1 = 0;
    s32 unused2 = 0;
    s32 unused3 = 0;
    s32 dead = 0;
    GXColor color;

    if (menu_saveloadp == NULL) {
        OSReport("non menu_saveloadp\n");
    } else {
        HSD_FogSet(0);
        HSD_SetZSortMode(0, 0);
        color = (GXColor){ 0, 0, 0, 0 };
        HSD_VIData.bg_color = color;
        HSD_StartRender(0);
#ifdef ZOIDS_PORT64
        port_text_frame_begin();
        if (port_save_terminal_ready()) {
            port_publish_save_terminal();
        } else
#endif
        if (HSD_CObjSetCurrent(((MenuArchive *)menu_saveloadp)->cobj) != 0) {
            BL_MENU_CAMERA("saveload");
            HSD_LObjSetCurrentAll(((MenuArchive *)menu_saveloadp)->lobj);
            HSD_LObjSetupInit(((MenuArchive *)menu_saveloadp)->cobj);
            GXSetCullMode(0);
#ifdef ZOIDS_PORT64
            /* the port's interface draws the title plate and the guides (farm.rml) and the
               data window (saveload.rml) on this screen */
            port_title_ui = port_garage_hud_ready();
            port_sl = (struct PortSaveLoad){ 0 }; /* the window is collected anew each frame */
#endif
            if (menu_saveloadbgp != NULL)
                jobjDispAll(GetChild(((MenuArchive *)menu_saveloadbgp)->joints[0], -1, -1, -1, -1, -1));
            menu_sDispSaveLoadTitle();
            menu_sDispSaveLoadTitleSubButton();
            menu_sDispSaveLoadDataWindow();
            menu_sDispYesNoMenu();
#ifdef ZOIDS_PORT64
            if (port_title_ui) {
                port_farm_publish_screen(3); /* the title plate and the guides */
                port_ui_saveload(&port_sl);  /* the data window */
            }
#endif
#ifdef ZOIDS_PORT64
            port_title_ui = 0;
            /* this screen's menu archive (there is no menu1p camera block here) */
            port_jdump(menu_saveloadp);
#endif
            HSD_CObjEndCurrent();
        }
#ifdef ZOIDS_PORT64
        port_text_frame_end();
#endif
        HSD_EndRender();
        GXSetCullMode(2);
        debugmenudraw();
        vsyncN++;
        dead = 1;
    }
}
#undef lit_2734
#define lit_2734 "non menu_saveloadp\n"

#ifdef ZOIDS_PORT64
void menu_sDispSaveLoadNotice(void)
{
    if (port_save_terminal_ready()) {
        menu_sDispSaveLoad();
        return;
    }
    menu_sDispStartYesNo();
}
#else
#define menu_sDispSaveLoadNotice menu_sDispStartYesNo
#endif

void menu_sDispBattleEntry(void)
{
    s32 a = 0;
    s32 b = 0;
    s32 c = 0;
    s32 d = 0;
    s32 e = 0;

    HSD_StartRender(0);
    HSD_SetZSortMode(1, 1);
    if (HSD_CObjSetCurrent(((MenuArchive *)menu_back1p)->cobj) != 0) {
        HSD_LObjSetCurrentAll(((MenuArchive *)menu_back1p)->lobj);
        HSD_LObjSetupInit(((MenuArchive *)menu_back1p)->cobj);
        GXSetCullMode(2);
#ifdef ZOIDS_PORT64
        garage_draw_menu_world(true);
#else
        menu_sDispBattleFarmBack();
        menu_sDispBattleFarmZoid();
        menu_sDispBattleFarmWeapon();
        HSD_CObjEndCurrent();
#endif
        GXSetCullMode(2);
    }
    HSD_SetZSortMode(0, 0);
    if (HSD_CObjSetCurrent(((MenuArchive *)menu1p)->cobj) != 0) {
        BL_MENU_CAMERA("garage_entry");
        HSD_LObjSetCurrentAll(((MenuArchive *)menu1p)->lobj);
        HSD_LObjSetupInit(((MenuArchive *)menu1p)->cobj);
        GXSetCullMode(0);
#ifdef ZOIDS_PORT64
        port_title_ui = port_terminal_ready();
        if (port_title_ui)
            port_farm_publish_screen(6);
#endif
        menu_sDispBattleFarmTitle();
        if (menumode != -1) {
            menu_sDispBattleFarmTitleSubButton();
            menu_sDispBattleEntryPersonPartner();
#ifdef ZOIDS_PORT64
            if (port_title_ui) {
                if (menumode >= 2 && menumode <= 8)
                    port_publish_entry_hud();
            } else
#endif
            {
                BL_MENU_CAMERA("entry.roster");
                menu_sDispBattleEntryPersonPartnerZoidPic();
                menu_sDispBattleEntryPersonZoidStatus();
                menu_sDispBattleEntryPilotZoidList();
                menu_sDispBattleEntryPersonPartnerZoidSelectFrame();
            }
        }
#ifdef ZOIDS_PORT64
        port_title_ui = 0;
#endif
        menu_sDispDetailAll();
        HSD_CObjEndCurrent();
        GXSetCullMode(2);
    }
    HSD_EndRender();
    debugmenudraw();
    vsyncN++;
}

void flPicturePrologue(void)
{
    if (flPicture != 0)
        PurgeArc2(flPicture);
    flPicture = LoadArc2("weapon/picture/w_pic.dat");
}
#undef lit_5652
#define lit_5652 "weapon/picture/w_pic.dat"

void flPictureEpilogue(void)
{
    if (flPicture != 0)
        PurgeArc2(flPicture);
    flPicture = 0;
    flPictureT = 0;
    flPictureF[0] = 0;
}

HSD_JObj *flPictureSelect(char *name)
{
    if (flPicture == 0)
        return 0;
    HSD_JObj *joint = ((MenuArchive *)flPicture)->joints[0];
    if (!joint || !name[0])
        return 0;
    if (strcmp(name, flPictureF) != 0) {
        strcpy(flPictureF, name);
        flPictureT = jobjColor(joint, name, 0);
    }
    return flPictureT ? joint : 0;
}

s32 flPictureDisp(char *name)
{
    HSD_JObj *joint = flPictureSelect(name);
    if (!joint)
        return 0;
    jobjDispAll(joint);
    return 1;
}

void flPictureDispParts(s32 part)
{
    char text[260];

    if ((sPad1->field_47 == 0 || menudispyesnoflag != 0) && part >= 0 && menuDetailMode >= 3 && menuDetailMode <= 5) {
        sprintf(text, "weapon/picture/%03d.tpl", part);
        flPictureDisp(text);
    }
}
#undef lit_5684
#define lit_5684 "weapon/picture/%03d.tpl"

void menu_sDispBattleShop(void)
{
#ifdef ZOIDS_PORT64
    if (zoids_campaign_native_active()) zoids_campaign_tick();
#endif
    s32 a = 0;
    s32 b = 0;
    s32 c = 0;
    s32 d = 0;
    s32 e = 0;
#ifdef ZOIDS_PORT64
    PortGarageView camera = {};
    /* the menu buttons (menu_sDispBattleShopLButton draws these joints): the interface draws
       them instead (text.rml .b), following the joints' slides and selected colour */
    static const struct PortBtnDef shop_buttons[7] = {
        {15, 0, "BUY", 394, 52, 2, 32},   {15, 1, "SELL", 394, 52, 2, 32},
        {15, 2, "EXIT", 394, 52, 2, 32},
        {9, 0, "ZOIDS", 394, 52, 0, 32},  {9, 1, "WEAPON", 394, 52, 0, 32},
        {9, 2, "OPTION", 394, 52, 0, 32}, {9, 3, "SUB PARTS", 394, 52, 0, 32},
    };
#endif

    HSD_StartRender(0);
#ifdef ZOIDS_PORT64
    port_text_frame_begin();
#endif
    HSD_SetZSortMode(1, 1);
    if (menu_back1p == 0)
        putErr("out of memory. menu back shop");
    if (menu1p == 0)
        putErr("out of memory. menu 1 shop");
    if (menu_back1p != 0 && HSD_CObjSetCurrent(((MenuArchive *)menu_back1p)->cobj) != 0) {
#ifdef ZOIDS_PORT64
        GarageSceneScope garage(garage_should_begin());
        HSD_CObj *world = ((MenuArchive *)menu_back1p)->cobj;
        const bool preview = PORT_IS_VS3 && port_shop_zoid_preview() &&
                             HSD_CObjGetProjectionType(world) == PORT_PROJ_PERSPECTIVE;
        const f32 shop_fov = preview ? HSD_CObjGetFov(world) : 0.f;
        if (preview) {
            // Match the former 27-unit framing at the lift without backing through the wall.
            constexpr f32 half_radians = 0.00872664626f;
            HSD_CObjSetFov(world, atanf(tanf(shop_fov * half_radians) * (27.f / 19.5f)) / half_radians);
        }
#endif
        HSD_LObjSetCurrentAll(((MenuArchive *)menu_back1p)->lobj);
        HSD_LObjSetupInit(((MenuArchive *)menu_back1p)->cobj);
        GXSetCullMode(0);
#ifdef ZOIDS_PORT64
        if (PORT_IS_VS3 && GameMode.game_type != 8)
            menu_sDispBattleFarmCameraPrepare_vs3();
        GXSetCullMode(0);
        if (g_garage_scene) {
            port_gx_set_garage_world(1);
            camera = garage_read_view(((MenuArchive *)menu_back1p)->cobj);
        }
#endif
        menu_sDispBattleFarmBack();
#ifdef ZOIDS_PORT64
        if (g_garage_scene && !garage_view_matches(((MenuArchive *)menu_back1p)->cobj, &camera)) camera.valid = 0;
#endif
        menu_sDispBattleFarmZoid();
#ifdef ZOIDS_PORT64
        if (g_garage_scene && !garage_view_matches(((MenuArchive *)menu_back1p)->cobj, &camera)) camera.valid = 0;
#endif
        menu_sDispBattleFarmWeapon();
#ifdef ZOIDS_PORT64
        if (g_garage_scene && !garage_view_matches(((MenuArchive *)menu_back1p)->cobj, &camera)) camera.valid = 0;
#endif
        HSD_CObjEndCurrent();
#ifdef ZOIDS_PORT64
        if (g_garage_scene) {
            PortGarageView after_flush;
            port_gx_flush();
            after_flush = garage_read_view(((MenuArchive *)menu_back1p)->cobj);
            if (!garage_same_view(&camera, &after_flush)) camera.valid = 0;
            port_gfx_publish_garage(&camera);
            port_gx_set_garage_world(0);
        }
        garage.end();
        if (PORT_IS_VS3 && GameMode.game_type != 8 && Zoid[0].joint &&
            !port_shop_zoid_preview()) {
            const int slot = IveSave[0].zoid_slot;
            const unsigned long long hash = slot >= 0 && slot < 30 &&
                IveSave[0].owned_zoids[slot] == GameZoid[0].type
                ? port_portrait_hash_slot(&IveSave[0], slot) : 0;
            port_garage_portrait_finish(((MenuArchive *)menu_back1p)->cobj,
                                        ((MenuArchive *)menu_back1p)->lobj,
                                        Zoid[0].joint, hash, port_paint_hangar_owner(&IveSave[0], slot));
        }
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
        if (camera.active)
            garage_shadow_after_world((MenuArchive *)menu_back1p, camera);
#endif
        if (camera.active)
            garage_probe_after_world((MenuArchive *)menu_back1p);
        if (preview)
            HSD_CObjSetFov(world, shop_fov);
#endif
        GXSetCullMode(2);
    }
    HSD_SetZSortMode(0, 0);
    if (menu1p != 0 && HSD_CObjSetCurrent(((MenuArchive *)menu1p)->cobj) != 0) {
        BL_MENU_CAMERA("shop");
        HSD_LObjSetCurrentAll(((MenuArchive *)menu1p)->lobj);
        HSD_LObjSetupInit(((MenuArchive *)menu1p)->cobj);
        GXSetCullMode(0);
#ifdef ZOIDS_PORT64
        port_title_ui = port_ui_game_ready() && !port_ui_bm_off();
        port_buttons_hide(shop_buttons, 7); /* before the screen's draw calls */
#endif
        menu_sDispBattleFarmTitle();
        menu_sDispBattleFarmTitleSubButton();
#ifdef ZOIDS_PORT64
        if (port_shop_zoid_preview()) {
            PortShopBuy shop = {};
            shop.preview = 1;
            shop.prompt = port_terminal_prompt();
            port_shop_buy_publish(&shop);
            if (port_title_ui)
                port_farm_publish_screen(2);
            port_title_ui = 0;
        } else
#endif
        {
            {
                BL_MENU_CAMERA("shop.list");
                menu_sDispBattleShopHaveListDsip();
            }
            menu_sDispBattleShopLButtonAnimZoidWepOptSub();
            menu_sDispBattleShopunfold();
            menu_sDispBattleShopLButton();
            menu_sDispBattleShopLButtonZoidWepOptSub();
            {
                BL_MENU_CAMERA("shop.footer");
                menu_sDispBattleShopHaveBp();
            }
            {
                // Both lists use the same price joint. Keep their glyphs, badges
                // and selection cursor in the same left-anchored panel as the art.
                BL_MENU_CAMERA("shop.list");
                menu_sDispBattleShopZoidHaveZoidList();
                menu_sDispBattleShopHavePartsList();
            }
            {
                BL_MENU_CAMERA("shop.footer");
                menu_sDispMsgWin(3, 1);
                menu_sDispBattleMsgArea();
            }
            {
                BL_MENU_CAMERA("shop.preview");
#ifdef ZOIDS_PORT64
                if (!menuzoidhavepartslist || !port_shop_terminal_active())
#endif
                flPictureDispParts(detPartsn);
            }
#ifdef ZOIDS_PORT64
            const bool terminal = port_shop_terminal_available();
            port_shop_terminal_overlay = terminal;
            port_shop_inventory = {};
            menu_sDispDetailAll();
            port_shop_terminal_overlay = false;
            if (terminal)
                port_shop_publish_menu();
            else
                menu_sDispYesNoMenu();
            port_buttons_publish(shop_buttons, 7); /* after the buttons' animations ran */
            if (port_title_ui)
                port_farm_publish_screen(2); /* SHOP: the title plate and the guides */
            port_title_ui = 0;
            port_jdump(menu1p);
#else
            menu_sDispDetailAll();
            menu_sDispYesNoMenu();
#endif
        }
        HSD_CObjEndCurrent();
        GXSetCullMode(2);
    }
#ifdef ZOIDS_PORT64
    port_text_frame_end();
#endif
    HSD_EndRender();
    debugmenudraw();
}
#undef lit_5696
#define lit_5696 "out of memory. menu back shop"
#undef lit_5697
#define lit_5697 "out of memory. menu 1 shop"


void menu_sDispBattleHumanEntry(void)
{
    s32 a = 0;
    s32 b = 0;
    s32 c = 0;
    s32 d = 0;
    s32 e = 0;

    HSD_StartRender(0);
    HSD_SetZSortMode(1, 1);
    if (HSD_CObjSetCurrent(((MenuArchive *)menu_back1p)->cobj)) {
        HSD_LObjSetCurrentAll(((MenuArchive *)menu_back1p)->lobj);
        HSD_LObjSetupInit(((MenuArchive *)menu_back1p)->cobj);
        GXSetCullMode(2);
#ifdef ZOIDS_PORT64
        garage_draw_menu_world(false);
#else
        menu_sDispBattleFarmBack();
        menu_sDispBattleFarmZoid();
        HSD_CObjEndCurrent();
#endif
        GXSetCullMode(2);
    }
    HSD_SetZSortMode(0, 0);
    if (HSD_CObjSetCurrent(((MenuArchive *)menu1p)->cobj)) {
        BL_MENU_CAMERA("battle_entry");
        HSD_LObjSetCurrentAll(((MenuArchive *)menu1p)->lobj);
        HSD_LObjSetupInit(((MenuArchive *)menu1p)->cobj);
        GXSetCullMode(0);
#ifdef ZOIDS_PORT64
        /* the debug switch ui_off (tests) lets the game draw the whole screen again */
        port_be_ui = port_ui_game_ready() &&
                     !port_ui_dialogs_off(); /* retain the same ImGui entry UI in MCP captures */
        /* the game still draws the portraits and the list's small pictures; anchor its draws so
           they follow the interface, whose panels spread to the picture's edges on a wide window */
        if (port_be_ui)
            port_gx_set_anchor(-1); /* left: the BATTLE ENTRY title plate */
#endif
        menu_sDispBattleFarmTitle();
        if (menumode != -1) {
#ifdef ZOIDS_PORT64
            if (port_be_ui)
                port_gx_set_anchor(-1); /* left: the title plate's sub-buttons */
#endif
            menu_sDispBattleFarmTitleSubButton();
#ifdef ZOIDS_PORT64
            if (port_be_ui)
                port_gx_set_anchor(-1); /* left: the PLAYER / PARTNER panels */
#endif
            menu_sDispBattleHumanEntryPersonPartner();
#ifdef ZOIDS_PORT64
            if (port_be_ui)
                port_gx_set_anchor(-1); /* left: the portraits */
#endif
            menu_sDispBattleHumanEntryPersonPartnerZoidPic();
#ifdef ZOIDS_PORT64
            if (port_be_ui)
                port_gx_set_anchor(-1); /* left: the pilots' stats */
#endif
            menu_sDispBattleHumanEntryPersonZoidStatus();
#ifdef ZOIDS_PORT64
            if (port_be_ui)
                port_gx_set_anchor(1); /* right: the pilot list's rows, frames and small pictures */
#endif
            menu_sDispBattleHumanEntryPilotZoidList();
#ifdef ZOIDS_PORT64
            if (port_be_ui)
                port_gx_set_anchor(-1); /* left: the pilots' names and status */
#endif
            menu_sDispHumanEntryPersonStatus();
#ifdef ZOIDS_PORT64
            if (port_be_ui)
                port_gx_set_anchor(-1); /* left: the portrait cursor */
#endif
            menu_sDispBattleHumanEntryPersonPartnerZoidSelectFrame();
        }
#ifdef ZOIDS_PORT64
        if (port_be_ui)
            port_gx_set_anchor(0); /* the MESSAGE dialog stays centred */
#endif
        menu_sDispDetailAll();
        menu_sDispYesNoMenu();
#ifdef ZOIDS_PORT64
        if (port_be_ui && menumode != -1)
            port_be_publish();
        if (port_be_ui)
            port_gx_set_anchor(0); /* back to centre for what follows */
        port_be_ui = 0;
#endif
        HSD_CObjEndCurrent();
        GXSetCullMode(2);
    }
    HSD_EndRender();
    debugmenudraw();
    vsyncN++;
}

void menu_sDispDetailAll(void)
{
#ifdef ZOIDS_PORT64
    PortDetailPictureScope pictures;
    if (PORT_IS_VS3) { menu_sDispDetailAll_vs3(); return; }
#endif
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
            SeWinon();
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
        BL_MENU_CAMERA("detail");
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
}
