#include "../../port/src/port_menu_scope.h"
#ifdef ZOIDS_PORT64
#include "../../port/src/localization.h"
#endif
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
#include "../../port/src/net_squad_garage.h"
#include "../../port/src/mod/mod_api.h"
#define IveSave (zoids_campaign_native_records())
#endif

extern char *getenv(const char *name);
extern "C++" s32 chkMapFly_vs3(s32 slot);
extern void menu_sDispBattleFarmWeapon(void);
extern void menu_sDispMsgWin(s16 model, s16 part);
extern void menu_sDispBattleFarmModeButton(s16 a, s16 b);
extern void menu_sDispBattleFarmPersonZoidPartner(void);
void menu_sDispBattleFarmMsgWindowHelp(void);
#ifdef ZOIDS_PORT64
void port_ui_joint_group(int group);
#endif
#include "../../port/game/ttl_main_garage_hud_internal.h"
#include "../../port/game/ttl_main_garage_world_internal.h"
#include "../../port/game/ttl_main_garage_portraits_internal.h"
#define lit_3646 " %s"

#ifdef __ANDROID__
// Publish the actual game state even when no buttons are rendered. This
// covers both mission and battle FARM, including a physical Y press.
static void publish_hidden_farm()
{
    PortFarm hidden = {};
    hidden.screen = PORT_FARM_HIDDEN;
    for (int &guide : hidden.guide) guide = -1;
    port_ui_farm(&hidden);
}
#endif

static void menu_sDispBattleFarm_impl(s32 vs3)
{
    s32 a = 0;
    s32 b = 0;
    s32 c = 0;
    s32 d = 0;
    register s32 dead = 0;
#ifdef ZOIDS_PORT64
    PortGarageView camera = {};
    PortGarageView camera_reference = {};
    if (squad_campaign_active()) squad_capture_faces();
    else if (vs3) port_refresh_painted_portraits((MenuArchive *)menu_back1p, &IveSave[0]);
#endif

    HSD_StartRender(0);
#ifdef ZOIDS_PORT64
    port_text_frame_begin();
#endif
    HSD_SetZSortMode(1, 1);
    HSD_CObj *world_camera = ((MenuArchive *)menu_back1p)->cobj;
    if (HSD_CObjSetCurrent(world_camera) != 0) {
#ifdef ZOIDS_PORT64
        GarageSceneScope garage(vs3 && garage_should_begin());
#endif
        HSD_LObjSetCurrentAll(((MenuArchive *)menu_back1p)->lobj);
        HSD_LObjSetupInit(((MenuArchive *)menu_back1p)->cobj);
        GXSetCullMode(2);
#ifdef ZOIDS_PORT64
        if (vs3 && GameMode.game_type != 8)
            menu_sDispBattleFarmCameraPrepare_vs3();
        if (g_garage_scene) {
            port_gx_set_garage_world(1);
            camera = garage_read_view(((MenuArchive *)menu_back1p)->cobj);
            camera_reference = camera;
        }
#endif
        menu_sDispBattleFarmBack();
#ifdef ZOIDS_PORT64
        if (g_garage_scene)
            garage_view_matches_logged(((MenuArchive *)menu_back1p)->cobj,
                                       &camera_reference, 0);
#endif
#ifdef ZOIDS_PORT64
        /* Portrait capture is a standalone FARM feature; don't gate it on
           garage_fx, which controls only the experimental world effects. */
#endif
        menu_sDispBattleFarmZoid();
#ifdef ZOIDS_PORT64
        if (g_garage_scene)
            garage_view_matches_logged(((MenuArchive *)menu_back1p)->cobj,
                                       &camera_reference, 1);
#endif
        menu_sDispBattleFarmWeapon();
#ifdef ZOIDS_PORT64
        if (g_garage_scene)
            garage_view_matches_logged(((MenuArchive *)menu_back1p)->cobj,
                                       &camera_reference, 2);
#endif
        HSD_CObjEndCurrent();
#ifdef ZOIDS_PORT64
        /* HSD emits the queued JObj primitives in EndCurrent, so keep the
           mesh-bounds collector active until that flush has completed. */
#endif
#ifdef ZOIDS_PORT64
        if (g_garage_scene) {
            PortGarageView after_flush;
            port_gx_flush();
            after_flush = garage_read_view(((MenuArchive *)menu_back1p)->cobj);
            if (!garage_same_view(&camera_reference, &after_flush))
                garage_log_view_diff(3, &camera_reference, &after_flush);
            port_gfx_publish_garage(&camera);
            port_gx_set_garage_world(0);
        }
        garage.end();
        if (vs3 && !squad_campaign_active() && GameMode.game_type != 8 && Zoid[0].joint) {
            static unsigned last_portrait_hash_log_frame;
            static int portrait_hash_logged;
            unsigned log_frame = VIGetRetraceCount();
            const char *log = getenv("ZOIDS_GARAGE_FX_LOG");
            int slot = IveSave[0].zoid_slot;
            /* ttlMenuLoadZoid initializes Zoid[0] from owned_zoids[zoid_slot]
               in this same save record. If the selected slot is invalid or
               does not match the live FARM Zoid, locate its actual save slot. */
            if (slot < 0 || slot >= 30 ||
                IveSave[0].owned_zoids[slot] != GameZoid[0].type) {
                slot = -1;
                for (int i = 0; i < 30; ++i) {
                    if (IveSave[0].owned_zoids[i] == GameZoid[0].type &&
                        IveSave[0].zoid_color[i] == GameZoid[0].color) {
                        slot = i;
                        break;
                    }
                }
            }
            unsigned long long hash = slot >= 0 && slot < 30
                                          ? port_face_portrait_hash(&IveSave[0], slot)
                                          : 0;
            port_garage_portrait_finish(((MenuArchive *)menu_back1p)->cobj,
                                        ((MenuArchive *)menu_back1p)->lobj,
                                        Zoid[0].joint, hash, port_paint_hangar_owner(&IveSave[0], slot), true);
            if (log && log[0] == '1' && !log[1] &&
                (!portrait_hash_logged ||
                 (unsigned)(log_frame - last_portrait_hash_log_frame) >= 60u)) {
                printf("portrait-hash: slot=%d live_zoid=%d live_color=%d hash=%016llx view=face\n",
                       slot, GameZoid[0].type, GameZoid[0].color, hash);
                last_portrait_hash_log_frame = log_frame;
                portrait_hash_logged = 1;
            }
        }
        if (!vs3 || GameMode.game_type == 8 || !Zoid[0].joint)
            port_portrait_cache_set_hash(0);
        if (camera.active) {
            PortGarageView after_portrait = garage_read_view(world_camera);
            if (!garage_same_view(&camera_reference, &after_portrait))
                garage_log_view_diff(4, &camera_reference, &after_portrait);
            if (!HSD_CObjSetCurrent(world_camera)) {
                camera.valid = 0;
            } else {
                HSD_LObjSetCurrentAll(((MenuArchive *)menu_back1p)->lobj);
                HSD_LObjSetupInit(world_camera);
                port_gx_flush();
                PortGarageView after_restore = garage_read_view(world_camera);
                if (!garage_same_view(&camera_reference, &after_restore)) {
                    garage_log_view_diff(5, &camera_reference, &after_restore);
                    camera.valid = 0;
                }
            }
            port_gfx_publish_garage(&camera);
        }
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
        if (camera.active)
            garage_shadow_after_world((MenuArchive *)menu_back1p, camera);
#endif
        if (camera.active)
            garage_probe_after_world((MenuArchive *)menu_back1p);
#endif
        GXSetCullMode(2);
    }
    HSD_SetZSortMode(0, 0);
    if (HSD_CObjSetCurrent(((MenuArchive *)menu1p)->cobj) != 0) {
        BL_MENU_CAMERA("farm");
        HSD_LObjSetCurrentAll(((MenuArchive *)menu1p)->lobj);
        HSD_LObjSetupInit(((MenuArchive *)menu1p)->cobj);
        GXSetCullMode(0);
        if (menumodeanm[0] != 0) {
#ifdef ZOIDS_PORT64
            /* the debug switch ui_off (tests) lets the game draw the whole screen again */
            port_farm_ui = port_ui_game_ready() && !port_ui_bm_off();
            for (a = 0; a < 4; a++)
                port_farm_parts.box_on[a] = 0;
            port_farm_parts.help_on = 0;
#endif
            menu_sDispBattleFarmTitle();
            menu_sDispBattleFarmTitleSubButton();
            menu_sDispBattleFarmModeButton(0, 0);
#ifdef ZOIDS_PORT64
            if (port_farm_ui)
                port_gfx_ui_mark();
#endif
#ifdef ZOIDS_PORT64
            if (!squad_campaign_active())
#endif
                menu_sDispBattleFarmPersonZoidPartner();
            menu_sDispSaveLoadMenu();
            menu_sDispMsgWin(3, 1);
            menu_sDispBattleFarmMsgWindowHelp();
#ifdef ZOIDS_PORT64
            if (vs3 && chkMapFly_vs3(0) && ((MenuArchive *)menu1p)->joints[25]) {
                jobjAnim(((MenuArchive *)menu1p)->joints[25]);
                jobjDispAll(((MenuArchive *)menu1p)->joints[25]);
            }
#endif
            menu_sDispDetailAll();
            menu_sDispYesNoMenu();
#ifdef ZOIDS_PORT64
            if (port_farm_ui)
                port_farm_publish_screen(0);
            port_farm_ui = 0;
#endif
        } else {
#ifdef __ANDROID__
            publish_hidden_farm();
#endif
            ttljobjcopyposdispall(GetChild(((MenuArchive *)menu1p)->joints[1], 0, 2, -1, -1, -1), GetChild(((MenuArchive *)menu1p)->joints[1], 0, 1, 5, -1, -1));
            ttljobjcopyposdispall(GetChild(((MenuArchive *)menu1p)->joints[1], 0, 1, 2, -1, -1), GetChild(((MenuArchive *)menu1p)->joints[1], 0, 4, 7, -1, -1));
        }
#ifdef ZOIDS_PORT64
        port_jdump(menu1p);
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

#ifdef ZOIDS_PORT64
static void menu_sDispBattleFarm_vs3(void)
{
    menu_sDispBattleFarm_impl(1);
}
#endif

void menu_sDispBattleFarm(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { menu_sDispBattleFarm_vs3(); return; }
#endif
    menu_sDispBattleFarm_impl(0);
}

void menu_sDispMsgWin(s16 index, s16 value)
{
    s32 unused0 = 0;
    s32 unused1 = 0;
    s32 unused2 = 0;
#ifndef ZOIDS_PORT64
    char text[200];
#endif
    HSD_JObj *joint1 = 0;
    HSD_JObj *joint0 = 0;

    if (menu1p != NULL) {
#ifdef ZOIDS_PORT64
        /* Model 3's plate is separate from its two text-position joints. */
        if (!(port_farm_ui && index == 3 && value == 1))
#endif
        SET_FACE(GetChild(((MenuArchive *)menu1p)->joints[index], 0, value, -1, -1, -1),"help",0,PIC_STRETCH);
        if (menudispwinstr != NULL) {
#ifdef ZOIDS_PORT64
            char *text = port_garage_help();
#else
            sprintf(text, "%s ", menudispwinstr);
#endif
            joint0 = GetChild(((MenuArchive *)menu1p)->joints[index], 0, value, 0, -1, -1);
            joint1 = GetChild(((MenuArchive *)menu1p)->joints[index], 0, value, 1, -1, -1);
#ifdef ZOIDS_PORT64
            bool farm_help = port_farm_ui && index == 3 && value == 1;
            if (farm_help) port_ui_joint_group(-3); /* FARM help: left with the thumbnail */
#endif
            sPutFontRect(text, joint0, joint1, (GXColor){ 255, 255, 255, 255 }, (GXColor){ 0, 0, 0, 0 }, 0, 2);
#ifdef ZOIDS_PORT64
            if (farm_help) port_ui_joint_group(2);
#endif
        }
    }
}

void menu_sDispBattleFarmMsgWindowHelp(void)
{
    s16 x = 0;
    s16 y = 0;
    s16 z = 0;
    s32 u = 0;
    s32 v = 0;
    register s32 country;
    register s32 b;
    s32 c;

    country = 0;
    country = 0;
    b = 0;
    c = 0;
    c = 0;
    if (jobjAnim(((MenuArchive *)menu1p)->joints[4]) != 0) {
        SetAnimArc2((MenuArchive *)menu1p, 4, 1);
        jobjAnim(((MenuArchive *)menu1p)->joints[4]);
    }
    country = (s8)IveSave[0].country;
#ifdef ZOIDS_PORT64
    if (port_farm_ui) {
        /* Model 4: the selected country quad sits inside the help frame. */
        HSD_JObj *help = GetChild(((MenuArchive *)menu1p)->joints[4], 0, country, -1, -1, -1);
        port_farm_parts.help_on = port_joint_screen(help, ((MenuArchive *)menu1p)->cobj,
            &port_farm_parts.help[0], &port_farm_parts.help[1]);
        port_farm_parts.help_alpha = 1.0f;
    }
#endif
    PICTURE_DRAW(GetChild(((MenuArchive *)menu1p)->joints[4], 0, country, -1, -1, -1), "help", PIC_HELP, -1);
}

void menu_sDispBattleFarmPersonZoidPartner(void)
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
    src = GetChild(((MenuArchive *)menu1p)->joints[8], 0, 0, 0, -1, -1);
    dst = GetChild(((MenuArchive *)menu1p)->joints[6], 0, 2, 3, -1, -1);
    jobjCopyPos(src, dst);
#ifdef ZOIDS_PORT64
    if (port_farm_ui) {
        port_farm_parts.box_on[0] = port_joint_screen(src, ((MenuArchive *)menu1p)->cobj,
            &port_farm_parts.box[0][0], &port_farm_parts.box[0][1]);
    } else
#endif
    jobjDispAll(dst);
    src = GetChild(((MenuArchive *)menu1p)->joints[8], 0, 0, 0, -1, -1);
    dst = 0;
    if (menu_personp[IveSave[0].field_1600] != 0) {
        dst = GetChild(((MenuArchive *)menu_personp[IveSave[0].field_1600])->joints[0], 0, 1, -1, -1, -1);
    }
    jobjCopyPos(src, dst);
    PICTURE_DRAW(dst, "player", PIC_ENTRY, 0);
    sprintf(text, lit_3646, Tea_persondat[IveSave[0].field_1600].name);
#ifdef ZOIDS_PORT64
    if (!port_farm_ui)
#endif
    putAscJobj(src, 0, text);
    src = GetChild(((MenuArchive *)menu1p)->joints[8], 0, 0, 1, -1, -1);
    dst = GetChild(((MenuArchive *)menu1p)->joints[6], 0, 2, 3, -1, -1);
    jobjCopyPos(src, dst);
#ifdef ZOIDS_PORT64
    if (port_farm_ui) {
        port_farm_parts.box_on[1] = port_joint_screen(src, ((MenuArchive *)menu1p)->cobj,
            &port_farm_parts.box[1][0], &port_farm_parts.box[1][1]);
    } else
#endif
    jobjDispAll(dst);
    src = GetChild(((MenuArchive *)menu1p)->joints[8], 0, 0, 1, -1, -1);
    dst = GetChild(((MenuArchive *)menu_zoidp[IveSave[0].field_15F4])->joints[0], 0, 1, -1, -1, -1);
    jobjCopyPos(src, dst);
#ifdef ZOIDS_PORT64
    if (port_farm_ui)
        port_picture_portrait_hash(port_face_portrait_hash(&IveSave[0], IveSave[0].zoid_slot));
#endif
    PICTURE_DRAW(dst, "player_zoid", PIC_ENTRY, 1);
#ifdef ZOIDS_PORT64
    if (port_farm_ui) port_picture_portrait_hash(0);
#endif
    sprintf(text, lit_3646, Tea_zoiddat[IveSave[0].field_15F4].name);
#ifdef ZOIDS_PORT64
    if (!port_farm_ui)
#endif
    putAscJobj(src, 0, text);
    if ((u8)menuZoidBattleModeSingleTeam == 1) {
        src = GetChild(((MenuArchive *)menu1p)->joints[8], 0, 1, 0, -1, -1);
        dst = GetChild(((MenuArchive *)menu1p)->joints[6], 0, 2, 3, -1, -1);
        jobjCopyPos(src, dst);
#ifdef ZOIDS_PORT64
        if (port_farm_ui) {
            port_farm_parts.box_on[2] = port_joint_screen(src, ((MenuArchive *)menu1p)->cobj,
                &port_farm_parts.box[2][0], &port_farm_parts.box[2][1]);
        } else
#endif
        jobjDispAll(dst);
        src = GetChild(((MenuArchive *)menu1p)->joints[8], 0, 1, 0, -1, -1);
        dst = 0;
        if (menu_personp[IveSave[0].field_1602] != 0) {
            dst = GetChild(((MenuArchive *)menu_personp[IveSave[0].field_1602])->joints[0], 0, 1, -1, -1, -1);
        }
        jobjCopyPos(src, dst);
        PICTURE_DRAW(dst, "partner", PIC_ENTRY, 2);
        sprintf(text, lit_3646, Tea_persondat[IveSave[0].field_1602].name);
#ifdef ZOIDS_PORT64
        if (!port_farm_ui)
#endif
        putAscJobj(src, 0, text);
        src = GetChild(((MenuArchive *)menu1p)->joints[8], 0, 1, 1, -1, -1);
        dst = GetChild(((MenuArchive *)menu1p)->joints[6], 0, 2, 3, -1, -1);
        jobjCopyPos(src, dst);
#ifdef ZOIDS_PORT64
        if (port_farm_ui) {
            port_farm_parts.box_on[3] = port_joint_screen(src, ((MenuArchive *)menu1p)->cobj,
                &port_farm_parts.box[3][0], &port_farm_parts.box[3][1]);
        } else
#endif
        jobjDispAll(dst);
        src = GetChild(((MenuArchive *)menu1p)->joints[8], 0, 1, 1, -1, -1);
        dst = GetChild(((MenuArchive *)menu_zoidp[IveSave[0].field_15FA])->joints[0], 0, 1, -1, -1, -1);
        jobjCopyPos(src, dst);
#ifdef ZOIDS_PORT64
        if (port_farm_ui)
            port_picture_portrait_hash(port_face_portrait_hash(&IveSave[0], IveSave[0].partner_slot));
#endif
        PICTURE_DRAW(dst, "partner_zoid", PIC_ENTRY, 3);
#ifdef ZOIDS_PORT64
        if (port_farm_ui) port_picture_portrait_hash(0);
#endif
        sprintf(text, lit_3646, Tea_zoiddat[IveSave[0].field_15FA].name);
#ifdef ZOIDS_PORT64
        if (zoids_campaign_native_active())
            sprintf(text, " %.32s [%s]", Tea_zoiddat[IveSave[0].field_15FA].name,
                    zoids_lobby_peer_ready() ? "READY" : "EDITING");
#endif
#ifdef ZOIDS_PORT64
        if (!port_farm_ui)
#endif
        putAscJobj(src, 0, text);
    }
}

void menu_sDispSetButton(void)
{
    s16 i = 0;
    s16 j = 0;

    if (menumode != 0) {
        for (i = 2; i <= 6; i++)
            menufarmanm[i] = 3;
    }
    switch (menumode) {
    case -1:
        for (i = 0; i <= 9; i++) {
            menufarmanm[i] = 2;
            menumodeanm[i] = 1;
        }
        break;
    case 0:
        menufarmanm[1] = 3;
        menufarmanm[7] = 3;
        menufarmanm[8] = 3;
        menufarmanm[9] = 3;
        for (i = 2; i <= 6; i++)
            menufarmanm[i] = 3;
        i = menufarmcl[0] + 2;
        menufarmanm[i] = 4;
        break;
    case 1:
        if (menufarmcl[1] == 0) {
            i = 1;
            j = 7;
        } else {
            i = 7;
            j = 1;
        }
        menufarmanm[i] = 4;
        menufarmanm[j] = 3;
        break;
    case 2:
        i = 1;
        menufarmanm[i] = 5;
        if (menufarmcl[2] == 0) {
            i = 8;
            j = 9;
        } else {
            i = 9;
            j = 8;
        }
        menufarmanm[i] = 4;
        menufarmanm[j] = 3;
        break;
    }
}

#ifdef ZOIDS_PORT64
// Native screens keep their animation and body. Only replace the title
// and the six guide slots when the UI renderer owns the header.
void port_menu_header(int title)
{
    const int previous = port_title_ui;
    port_title_ui = !port_vs_ui && port_garage_hud_ready() && !port_dbg_int("native_text");
    menu_sDispBattleFarmTitle();
    menu_sDispBattleFarmTitleSubButton();
    if (port_title_ui) {
        PortFarm header = {};
        header.screen = PORT_FARM_HEADER_ONLY;
        header.title = title;
        header.title_on = menutitleanm[0].mode != 0;
        for (int i = 0; i < 6; ++i) header.guide[i] = menutitleguide[i + 1];
        if (title == PORT_TITLE_ENTRY && GameMode.game_type == 4 && menumode == 7) {
            const int slot = menufarmcl[7];
            if (slot >= 0 && slot < IveSave[0].owned_zoid_count && slot < 30) {
                const int id = IveSave[0].owned_zoids[slot];
                if (port_campaign_cycle(id) != id) {
                    for (int i = 0; i < 6; ++i) {
                        if (header.guide[i] >= 0) continue;
                        header.guide[i] = PORT_GUIDE_VARIANT;
                        break;
                    }
                }
            }
        }
        port_ui_farm(&header);
    }
    port_title_ui = previous;
}
#endif

void menu_sDispBattleFarmTitle(void)
{
    s16 a = 0;
    s16 b = 0;
    s16 c = 0;
    s32 d = 0;
    s32 e = 0;
    s32 idx = 0;
    s32 joint = 0;
    s32 dead = 0;

    idx = 0;
    dead = 0;
    idx = 0;
    if ((u8)menutitleanm[0].state != menutitleanm[0].prev) {
        menutitleanm[0].mode = 1;
        menutitleanm[0].prev = menutitleanm[0].state;
    }
    if (menutitleanm[0].mode == 1) {
        menutitleanm[0].mode = 2;
        SetAnimArc2((MenuArchive *)menu1p, idx, menutitleanm[0].state);
    }
    if (menutitleanm[0].mode == 2 && menutitleanm[0].mode == 2) {
        joint = jobjAnim(((MenuArchive *)menu1p)->joints[idx]);
        if (joint != 0) {
            menutitleanm[0].mode = 3;
            menuanmend = 1;
            if (menutitleanm[0].state == 2) {
                menutitleanm[0].mode = 0;
                return;
            }
            if ((u8)menutitleanm[0].state <= 2) {
                if (menutitleanm[0].state == 0)
                    menutitleanm[0].state = 1;
                if (menutitleanm[0].state == 1)
                    menutitleanm[0].mode = 1;
                SetAnimArc2((MenuArchive *)menu1p, idx, menutitleanm[0].state);
                jobjAnim(((MenuArchive *)menu1p)->joints[idx]);
            }
        }
    }
    if (menutitleanm[0].mode != 0) {
#ifdef ZOIDS_PORT64
        if (!(port_farm_ui || port_title_ui || port_vs_ui || port_be_ui))
#endif
        {
            ttlMenuDispParts(((MenuArchive *)menu1p)->joints[idx], 0, -1, -1, -1);
            ttlMenuDispParts(((MenuArchive *)menu1p)->joints[idx], 0, menutitleguide[0], -1, -1);
        }
    }
}

void menu_sDispBattleFarmTitleSubButton(void)
{
    s32 dead = 0;
    s32 kind = 0;
    s16 i = 0;
    s32 count = 0;
    s16 g = 0;
    HSD_JObj *src = 0;
    HSD_JObj *dst = 0;
    s32 flag = 0;

    dead = 0;
    kind = 0;
    count = 0;
    for (i = 1; i < 7; i++) {
        if (menutitleguide[i] != -1) {
            count++;
        }
    }
    for (i = 1; i < 7; i++) {
        if (menutitleguide[i] != -1) {
            kind = 1;
            count = menutitleanm[i].state;
            if (menutitleanm[i].state != menutitleanm[i].prev) {
                menutitleanm[i].mode = 1;
                menutitleanm[i].prev = menutitleanm[i].state;
            }
            if (menutitleanm[i].mode == 3 && menutitleanm[i].state == 0) {
                menutitleanm[i].state = 1;
            }
            if (menutitleanm[i].mode == 3 && menutitleanm[i].state == 1) {
                menutitleanm[i].mode = 1;
            }
            if (menutitleanm[i].mode == 1) {
                menutitleanm[i].mode = 2;
                if (i == 4) {
                    SetAnimArc2((MenuArchive *)menu1p, kind, 0);
                    OSReport("menu1p 1-0 %d\n", i);
                }
                if (i == 1) {
                    (void)0;
                }
                if (i == 4) {
                    (void)0;
                }
            }
        }
    }
    for (i = 1; i < 7; i++) {
        g = menutitleguide[i];
        if (g != -1) {
            kind = 1;
            if (menutitleanm[i].mode == 2) {
                jobjAnim1(GetChild(((MenuArchive *)menu1p)->joints[kind], 0, 4, g, -1, -1));
                if (flag != 0) {
                    for (i = 1; i < 7; i++) {
                        menutitleanm[i].mode = 3;
                    }
                }
                break;
            }
        }
    }
    for (i = 1; i < 7; i++) {
        if (menutitleguide[i] != -1) {
            (void)0;
        }
    }
    if (menutitleguide[1] != -1) {
        kind = 1;
        src = GetChild(((MenuArchive *)menu1p)->joints[kind], (count = menutitleguide[1], 0), 3, -1, -1, -1);
        if (menutitleguide[2] == -1) {
            dst = GetChild(((MenuArchive *)menu1p)->joints[kind], 0, 0, 5, -1, -1);
        } else if (menutitleguide[3] == -1) {
            dst = GetChild(((MenuArchive *)menu1p)->joints[kind], 0, 0, 0, -1, -1);
        } else {
            dst = GetChild(((MenuArchive *)menu1p)->joints[kind], 0, 0, 1, -1, -1);
        }
        jobjCopyPos(src, dst);
#ifdef ZOIDS_PORT64
        if (!(port_farm_ui || port_title_ui || port_vs_ui || port_be_ui))
#endif
        jobjDispAll(dst);
    }
    if (menutitleguide[4] != -1) {
        kind = 1;
        src = GetChild(((MenuArchive *)menu1p)->joints[kind], (count = menutitleguide[4], 0), 2, -1, -1, -1);
        if (menutitleguide[5] == -1) {
            dst = GetChild(((MenuArchive *)menu1p)->joints[kind], 0, 1, 5, -1, -1);
        } else if (menutitleguide[6] == -1) {
            dst = GetChild(((MenuArchive *)menu1p)->joints[kind], 0, 1, 0, -1, -1);
        } else {
            dst = GetChild(((MenuArchive *)menu1p)->joints[kind], 0, 1, 1, -1, -1);
        }
        jobjCopyPos(src, dst);
#ifdef ZOIDS_PORT64
        if (!(port_farm_ui || port_title_ui || port_vs_ui || port_be_ui))
#endif
        jobjDispAll(dst);
    }
    for (i = 1; i < 7; i++) {
        g = menutitleguide[i];
        if (g != -1) {
            kind = 1;
            if (i <= 3) {
                src = GetChild(((MenuArchive *)menu1p)->joints[kind], 0, 0, i + 1, -1, -1);
            } else {
                src = GetChild(((MenuArchive *)menu1p)->joints[kind], 0, 1, i - 2, -1, -1);
            }
            dst = GetChild(((MenuArchive *)menu1p)->joints[kind], 0, 4, g, -1, -1);
            jobjCopyPos(src, dst);
#ifdef ZOIDS_PORT64
            if (!(port_farm_ui || port_title_ui || port_vs_ui || port_be_ui))
#endif
            HSD_JObjDispAll(dst, 0, 7, 0);
        }
    }
}
#undef lit_4962
#define lit_4962 "menu1p 1-0 %d\n"

void menu_sDispBattleFarmModeButton(s16 a, s16 b)
{
    s32 unused0 = 0;
    s32 unused1 = 0;
    u8 anm[6] = {0, 1, 4, 1, 2, 3};
    s16 lim = 0;
    s32 endf = 0;
    s16 j = 0;
    s32 jno = 2;
    s32 i = 1;
    (void)a;

    lim = 9;
    if ((u8)menuZoidBattleModeSingleTeam == 0) {
        lim = 9;
    }
    {
        j = 0;
        while (j < 20) {
            menufarmjfl[j] = 0;
            j++;
        }
    }
    for (i = 1; i <= lim; i++) {
        jno = menufarmjno[i];
        if (jno != -1) {
            menufarmjfl[jno] = 1;
            if (menufarmanm[i] != menufarmanmold[i]) {
                menumodeanm[i] = 1;
                menufarmanmold[i] = menufarmanm[i];
            }
            if (menumodeanm[i] == 3 && menufarmanm[i] == 0) {
                menufarmanm[i] = 1;
            }
            if (menumodeanm[i] == 3 && menufarmanm[i] == 1) {
                menumodeanm[i] = 1;
            }
            if (menumodeanm[i] == 3 && menufarmanm[i] == 3) {
                menumodeanm[i] = 3;
            }
            if (menumodeanm[i] == 3 && menufarmanm[i] == 4) {
                menumodeanm[i] = 4;
            }
            if (menumodeanm[i] == 3 && menufarmanm[i] == 5) {
                menumodeanm[i] = 5;
            }
            if (menumodeanm[i] == 1) {
                menumodeanm[i] = 2;
                b = menufarmanm[i];
                sSetAnim1((MenuArchive *)menu1p, jno, GetChild(((MenuArchive *)menu1p)->joints[jno], 0, menufarmano[i], -1, -1, -1), anm[menufarmanm[i]]);
            }
        }
    }
    for (j = 0; j < 20; j++) {
        if (menufarmjfl[j] == 1) {
            jobjAnim(((MenuArchive *)menu1p)->joints[j]);
        }
    }
    for (i = 1; i <= 9; i++) {
        jno = menufarmjno[i];
        if (jno != -1) {
            if (menumodeanm[i] == 2) {
                endf = getEndF1(GetChild(((MenuArchive *)menu1p)->joints[jno], 0, menufarmano[i], -1, -1, -1));
                if (endf != 0) {
                    menumodeanm[i] = 3;
                    menuanmend = 1;
                }
            }
            if (menumodeanm[i] == 3) {
                (void)0;
            }
        }
    }
    for (j = 0; j < 20; j++) {
        if (menufarmjfl[j] == 1) {
#ifdef ZOIDS_PORT64
            if (port_farm_ui && (j == 2 || j == 8))
                continue; /* the interface draws the menu buttons (farm.rml) */
#endif
            jobjDispAll(((MenuArchive *)menu1p)->joints[j]);
        }
    }
    (void)a;
}
void menu_sDispBattleFarmStageDown(s32 dir)
{
    menuanmend = 0;
    if (dir == 1)
        menubackanm[0].cur = 2;
    else
        menubackanm[0].cur = 3;
    while (1) {
        menu_sDispBattleFarm();
        if (dir == 1) {
            if (menubackanm[0].cur == 0)
                break;
        } else if (menubackanm[0].cur == 1) {
            break;
        }
    }
    if (dir == 1)
        menubackanm[0].cur = 0;
    else
        menubackanm[0].cur = 1;
    menuanmend = 0;
}

void ttl_batfarm_msgsetparam(void)
{
#ifdef ZOIDS_PORT64
    if (zoids_campaign_native_active()) {
        if (menumode == 0 && menufarmcl[0] == 4) {
            strcpy(menudispwinstr, zoids_lobby_local_ready()
                ? "Cancel READY to change your setup."
                : "Select READY. Battle starts when everyone is ready.");
            return;
        }
        if (menumode == 0 && menufarmcl[0] == 3) {
            strcpy(menudispwinstr, "Save, adjust settings or leave the online session.");
            return;
        }
        if (menumode == 5 && menufarmcl[5] == 1) {
            strcpy(menudispwinstr, "End the online session for everyone.");
            return;
        }
    }
#endif
    if (menumode == 1) {
        if (menufarmcl[1] == 0)
            SetMenuMsgAdr(0x31, menudispwinstr);
        else
            SetMenuMsgAdr(0x36, menudispwinstr);
    }
    if (menumode == 0) {
        if (menufarmcl[0] == 4)
            SetMenuMsgAdr(0x37, menudispwinstr);
        else
            SetMenuMsgAdr(menufarmcl[0] + 0x32, menudispwinstr);
    }
    if (menumode == 5)
        SetMenuMsgAdr(menufarmcl[5] + 0x6E, menudispwinstr);
}

#ifdef ZOIDS_PORT64
extern "C++" s32 chkMapFly_vs3(s32 slot);
static void menu_sDispMisFarm_vs3(void)
{
    s32 a = 0;
    s32 b = 0;
    s32 c = 0;
    s32 d = 0;
    s32 e = 0;

    HSD_StartRender(0);
#ifdef ZOIDS_PORT64
    port_text_frame_begin();
#endif
    HSD_SetZSortMode(1, 1);
    if (menu_back1p != 0 && HSD_CObjSetCurrent(((MenuArchive *)menu_back1p)->cobj) != 0) {
        HSD_LObjSetCurrentAll(((MenuArchive *)menu_back1p)->lobj);
        HSD_LObjSetupInit(((MenuArchive *)menu_back1p)->cobj);
        GXSetCullMode(2);
        garage_draw_menu_world(true);
        GXSetCullMode(2);
    }
    HSD_SetZSortMode(0, 0);
    if (menu1p != 0 && HSD_CObjSetCurrent(((MenuArchive *)menu1p)->cobj) != 0) {
        HSD_LObjSetCurrentAll(((MenuArchive *)menu1p)->lobj);
        HSD_LObjSetupInit(((MenuArchive *)menu1p)->cobj);
        GXSetCullMode(0);
        if (menumodeanm[0] != 0) {
#ifdef ZOIDS_PORT64
            port_farm_ui = port_garage_hud_ready();
            for (int i = 0; i < 4; ++i)
                port_farm_parts.box_on[i] = 0;
            port_farm_parts.help_on = 0;
            if (port_farm_ui)
                port_gfx_ui_mark();
#endif
            menu_sDispBattleFarmTitle();
            menu_sDispBattleFarmTitleSubButton();
            menu_sDispMisFarmModeButton(0, 0);
            menu_sDispBattleFarmPersonZoidPartner();
            menu_sDispSaveLoadMenu();
            menu_sDispMsgWin(3, 1);
            menu_sDispBattleFarmMsgWindowHelp();
#ifdef ZOIDS_PORT64
            if (port_farm_ui)
                port_farm_publish_screen(0);
            port_farm_ui = 0;
#endif
            if (chkMapFly_vs3(0) && ((MenuArchive *)menu1p)->joints[25]) {
                jobjAnim(((MenuArchive *)menu1p)->joints[25]);
                jobjDispAll(((MenuArchive *)menu1p)->joints[25]);
            }
            menu_sDispDetailAll();
            menu_sDispYesNoMenu();
        } else {
#ifdef __ANDROID__
            publish_hidden_farm();
#endif
            ttljobjcopyposdispall(GetChild(((MenuArchive *)menu1p)->joints[1], 0, 2, -1, -1, -1), GetChild(((MenuArchive *)menu1p)->joints[1], 0, 1, 5, -1, -1));
            ttljobjcopyposdispall(GetChild(((MenuArchive *)menu1p)->joints[1], 0, 1, 2, -1, -1), GetChild(((MenuArchive *)menu1p)->joints[1], 0, 4, 7, -1, -1));
        }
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

#endif
void menu_sDispMisFarm(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { menu_sDispMisFarm_vs3(); return; }
#endif
    s32 a = 0;
    s32 b = 0;
    s32 c = 0;
    s32 d = 0;
    s32 e = 0;

    HSD_StartRender(0);
#ifdef ZOIDS_PORT64
    port_text_frame_begin();
#endif
    HSD_SetZSortMode(1, 1);
    if (menu_back1p != 0 && HSD_CObjSetCurrent(((MenuArchive *)menu_back1p)->cobj) != 0) {
        HSD_LObjSetCurrentAll(((MenuArchive *)menu_back1p)->lobj);
        HSD_LObjSetupInit(((MenuArchive *)menu_back1p)->cobj);
        GXSetCullMode(2);
        menu_sDispBattleFarmBack();
        menu_sDispBattleFarmZoid();
        menu_sDispBattleFarmWeapon();
        HSD_CObjEndCurrent();
        GXSetCullMode(2);
    }
    HSD_SetZSortMode(0, 0);
    if (menu1p != 0 && HSD_CObjSetCurrent(((MenuArchive *)menu1p)->cobj) != 0) {
        BL_MENU_CAMERA("mission_farm");
        HSD_LObjSetCurrentAll(((MenuArchive *)menu1p)->lobj);
        HSD_LObjSetupInit(((MenuArchive *)menu1p)->cobj);
        GXSetCullMode(0);
        if (menumodeanm[0] != 0) {
#ifdef ZOIDS_PORT64
            port_farm_ui = port_garage_hud_ready();
            for (int i = 0; i < 4; ++i)
                port_farm_parts.box_on[i] = 0;
            port_farm_parts.help_on = 0;
            if (port_farm_ui)
                port_gfx_ui_mark();
#endif
            menu_sDispBattleFarmTitle();
            menu_sDispBattleFarmTitleSubButton();
            menu_sDispMisFarmModeButton(0, 0);
            menu_sDispBattleFarmPersonZoidPartner();
            menu_sDispSaveLoadMenu();
            menu_sDispMsgWin(3, 1);
            menu_sDispBattleFarmMsgWindowHelp();
#ifdef ZOIDS_PORT64
            if (port_farm_ui)
                port_farm_publish_screen(0);
            port_farm_ui = 0;
#endif
            menu_sDispDetailAll();
            menu_sDispYesNoMenu();
        } else {
#ifdef __ANDROID__
            publish_hidden_farm();
#endif
            ttljobjcopyposdispall(GetChild(((MenuArchive *)menu1p)->joints[1], 0, 2, -1, -1, -1), GetChild(((MenuArchive *)menu1p)->joints[1], 0, 1, 5, -1, -1));
            ttljobjcopyposdispall(GetChild(((MenuArchive *)menu1p)->joints[1], 0, 1, 2, -1, -1), GetChild(((MenuArchive *)menu1p)->joints[1], 0, 4, 7, -1, -1));
        }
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

}
