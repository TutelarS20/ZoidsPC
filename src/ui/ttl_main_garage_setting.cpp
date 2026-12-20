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
#include "../../port/src/net_zoids_campaign.h"
#ifdef ZOIDS_PORT64
#include "../../port/src/net_squad_garage.h"
#define IveSave (zoids_campaign_native_records())
#endif

extern void menu_sDispBattleFarmWeapon(void);
extern void menu_sDispMsgWin(s16 model, s16 part);
extern void flPictureDispParts(s32 part);
#ifdef ZOIDS_PORT64
void port_ui_joint_group(int group);
#endif
#include "../../port/game/ttl_main_garage_hud_internal.h"
#include "../../port/game/ttl_main_garage_world_internal.h"
#include "../../port/game/ttl_main_garage_portraits_internal.h"
#include "../../port/game/ttl_main_paint_workshop_internal.h"
#undef lit_574
#define lit_574 ""

#ifdef ZOIDS_PORT64
// Palette browsing updates the live model. Render and cache only the final
// choice when leaving SETTING, not every intermediate colour.
static bool pending_palette_portrait;
#endif

void menu_sDispBattleSet(void)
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
    /* the menu buttons (menu_sDispBattleSetLButton draws these joints): the interface draws
       them instead (text.rml .b), following the joints' slides and selected colour */
    static const struct PortBtnDef set_buttons[6] = {
        {9, 0, "ZOIDS", 394, 52, 0, 32},  {9, 1, "WEAPON", 394, 52, 0, 32},
        {9, 2, "OPTION", 394, 52, 0, 32}, {9, 3, "SUB PARTS", 394, 52, 0, 32},
        {9, 4, "RESET", 394, 52, 2, 32},  {9, 5, "EXIT", 394, 52, 2, 32},
    };
    port_setting = port_garage_hud_ready();
    port_setting_slot_on = false;
    if (PORT_IS_VS3 && menumode != 4 && menumode != 7) csrDispON = 0;
#endif

    if (menu_back1p == 0) {
        putErr("out of memory. menu back error");
    }
    HSD_StartRender(0);
#ifdef ZOIDS_PORT64
    port_text_frame_begin();
#endif
    HSD_SetZSortMode(1, 1);
    if (menu_back1p != 0 && HSD_CObjSetCurrent(((MenuArchive *)menu_back1p)->cobj) != 0) {
#ifdef ZOIDS_PORT64
        GarageSceneScope garage(garage_should_begin());
        PortGarageView camera_reference = {};
#endif
        HSD_LObjSetCurrentAll(((MenuArchive *)menu_back1p)->lobj);
        HSD_LObjSetupInit(((MenuArchive *)menu_back1p)->cobj);
        GXSetCullMode(2);
#ifdef ZOIDS_PORT64
        if (PORT_IS_VS3 && GameMode.game_type != 8)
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
                                       &camera_reference, 6);
#endif
        menu_sDispBattleFarmZoid();
#ifdef ZOIDS_PORT64
        if (g_garage_scene)
            garage_view_matches_logged(((MenuArchive *)menu_back1p)->cobj,
                                       &camera_reference, 7);
#endif
        menu_sDispBattleFarmWeapon();
#ifdef ZOIDS_PORT64
        if (g_garage_scene)
            garage_view_matches_logged(((MenuArchive *)menu_back1p)->cobj,
                                       &camera_reference, 8);
#endif
        if (menumode == 4 || menumode == 7) {
            menufnczoidmountpointdisp();
#ifdef ZOIDS_PORT64
            if (port_setting && csrFile && csrDispON)
                port_setting_slot_on = port_joint_screen(csrFile->joints[0],
                    ((MenuArchive *)menu_back1p)->cobj, &port_setting_slot[0], &port_setting_slot[1]);
#endif
        }
        HSD_CObjEndCurrent();
#ifdef ZOIDS_PORT64
        if (g_garage_scene) {
            PortGarageView after_flush;
            port_gx_flush();
            after_flush = garage_read_view(((MenuArchive *)menu_back1p)->cobj);
            if (!garage_same_view(&camera_reference, &after_flush))
                garage_log_view_diff(9, &camera_reference, &after_flush);
            /* Freeze the world batch boundary before the portrait replay. A
               later publish may update the restored camera, but must not
               absorb the portrait batches into the garage world. */
            port_gfx_publish_garage(&camera);
            port_gx_set_garage_world(0);
        }
        garage.end();
        if (PORT_IS_VS3 && Zoid[0].joint && pending_palette_portrait) {
            port_garage_portrait_bounds_end();
        } else if (PORT_IS_VS3 && Zoid[0].joint) {
            int slot = IveSave[0].zoid_slot;
            unsigned long long hash = slot >= 0 && slot < 30
                                          ? port_portrait_hash_slot(&IveSave[0], slot)
                                          : 0;
            port_garage_portrait_finish(((MenuArchive *)menu_back1p)->cobj,
                                        ((MenuArchive *)menu_back1p)->lobj,
                                        Zoid[0].joint, hash, port_paint_hangar_owner(&IveSave[0], slot));
        }
        if (camera.active) {
            HSD_CObj *world_camera = ((MenuArchive *)menu_back1p)->cobj;
            PortGarageView after_portrait = garage_read_view(world_camera);
            if (!garage_same_view(&camera_reference, &after_portrait))
                garage_log_view_diff(10, &camera_reference, &after_portrait);
            /* The world view and batch boundary were already published
               before the portrait replay. Restore GX for the following menu
               draw, but don't let portrait-side camera state invalidate the
               captured world FX view. */
            if (HSD_CObjSetCurrent(world_camera)) {
                HSD_LObjSetCurrentAll(((MenuArchive *)menu_back1p)->lobj);
                HSD_LObjSetupInit(world_camera);
                port_gx_flush();
                PortGarageView after_restore = garage_read_view(world_camera);
                if (!garage_same_view(&camera_reference, &after_restore))
                    garage_log_view_diff(11, &camera_reference, &after_restore);
            }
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
    if (menu1p != 0 && HSD_CObjSetCurrent(((MenuArchive *)menu1p)->cobj) != 0) {
        BL_MENU_CAMERA("setting");
        HSD_LObjSetCurrentAll(((MenuArchive *)menu1p)->lobj);
        HSD_LObjSetupInit(((MenuArchive *)menu1p)->cobj);
        GXSetCullMode(0);
#ifdef ZOIDS_PORT64
        port_title_ui = port_setting;
        port_buttons_hide(set_buttons, 6); /* before the screen's draw calls */
        if(port_setting) port_gfx_ui_mark();
#endif
        selectcursolanm(7);
        menu_sDispBattleFarmTitle();
        menu_sDispBattleFarmTitleSubButton();
#ifdef ZOIDS_PORT64
        if(port_setting) port_ui_joint_group(-3);
#endif
        menu_sDispBattleSetunfold();
        menu_sDispBattleSetLButton();
        menu_sDispBattleSetZoidHaveZoidList();
        menu_sDispBattleSetequipPartsList();
        menu_sDispBattleSetequipParts();
        menu_sDispBattleSetHavePartsList();
#ifdef ZOIDS_PORT64
        if(port_setting) { port_ui_joint_group(PIC_STRETCH); port_ui_text_owner("setting.help/0"); }
#endif
        menu_sDispMsgWin(3, 0);
#ifdef ZOIDS_PORT64
        port_ui_joint_group(2);
        port_ui_text_owner(0);
        port_setting=false;
#endif
        if (menumode != 4) {
            flPictureDispParts(detPartsn);
        }
        menu_sDispDetailAll();
        menu_sDispYesNoMenu();
#ifdef ZOIDS_PORT64
        port_ui_joint_group(-3);
        port_buttons_publish(set_buttons, port_setting_paint_row);
        if (port_setting_can_paint())
            port_setting_append_paint(port_setting_paint_row, port_setting_paint_selected());
        port_ui_joint_group(3);
        port_buttons_publish(set_buttons+4, 2);
        port_ui_joint_group(2);
        if (port_title_ui)
            port_farm_publish_screen(1); /* SETTING: the title plate and the guides */
        port_title_ui = 0;
        port_jdump(menu1p);
#endif
        HSD_CObjEndCurrent();
        GXSetCullMode(2);
    }
#ifdef ZOIDS_PORT64
    port_setting=false;
    port_text_frame_end();
#endif
    HSD_EndRender();
    debugmenudraw();
}
#undef lit_4029
#define lit_4029 "out of memory. menu back error"

s32 menufncZoidBattle_BattleMenuSet(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3)
        return menufncZoidBattle_BattleMenuSet_vs3();
#endif
    return menufncZoidBattle_BattleMenuSet_impl(false);
}

s32 menufncZoidBattle_BattleMenuSet_impl(bool vs3)
{
#ifdef ZOIDS_PORT64
    const bool online = vs3 && zoids_campaign_native_active();
    const auto request = [&](unsigned action, unsigned item) {
        if (!online) return false;
        if (!zoids_campaign_request(action, item)) SeCancel();
        return true;
    };
#else
    const auto request = [](unsigned, unsigned) { return false; };
#endif
    s32 dead4 = 0;
    s32 dead3 = 0;
    s32 dead2 = 0;
    s32 dead1 = 0;
    f32 deadf = 0.0f;
    s32 i = 0;
    sptr part = 0; /* port64: also holds &menusetcl[8] below */
    s32 color = 1;
    s32 old = 0;
    s16 slot = 0;
    s16 idx = 0;
    s16 *flag = 0;
    s32 j = 0;
    s32 fail = 0;
    s32 added = 0;
    s32 mount;
    s32 slot2;
    s32 cur;

    menuCursor = 0;
    menuParticles = 0;
    menumode = 0;
    dlgpersonno = 0;
    dlgzoidno = 0;
    menudispwinstr[0] = 0;
    menudispyesnoflag = 0;
    TEA_SetTimerInit();
    IveSave[0].owned_zoid_count = 0;
    for (i = 0; i < 30; i++) {
        if (IveSave[0].owned_zoids[i] < 0)
            break;
    }
    IveSave[0].owned_zoid_count = i;
#ifdef ZOIDS_PORT64
    if (pending_palette_portrait) {
        pending_palette_portrait = false;
        port_queue_painted_portraits();
    }
#endif
    memcpy(&IveSave[4], &IveSave[0], sizeof(GameSaveRecord));
    menubackcampos[0] = menubackcambak[0] - 2.0;
    for (i = 0; i < 12; i++) {
        menubackintpos[0] = menubackintbak[0] - i * 0.5;
        menu_sDispBattleSet();
    }
    menubackintpos[0] = menubackintbak[0] - 6.0;
    menu_sDispBattleSet();
    for (j = 0; j < 7; j++) {
        menusetbtanm[j].old = menusetbtanm[j].cur = 0;
        menusetbtanm[j].state = 1;
    }
    j = 7;
    menusetbtanm[j].old = menusetbtanm[j].cur = 1;
    menusetbtanm[j].state = 0;
    j = 8;
    menusetbtanm[j].old = menusetbtanm[j].cur = 1;
    menusetbtanm[j].state = 0;
    for (j = 9; j < 11; j++) {
        menusetbtanm[j].old = menusetbtanm[j].cur = 0;
        menusetbtanm[j].state = 0;
    }
    for (i = 0; i < 20; i++) {
        menusetcl[i] = 0;
        menusetsl[i] = 0;
        menusetst[i] = 0;
        menusetmh[i] = 0;
        menusetmn[i] = 0;
    }
    menusetcl[1] = 1;
    menusetsl[1] = 1;
    menusetmh[1] = 2;
    menusetmn[1] = 2;
    menusetcl[2] = 0;
    menusetsl[2] = 0;
    menusetmh[2] = 4;
    menusetmn[2] = 4;
    menusetcl[3] = 0;
    menusetsl[3] = 0;
    menusetmh[3] = 4;
    menusetmn[3] = IveSave[0].owned_zoid_count;
    if (menusetmn[3] < 4)
        menusetmh[3] = menusetmn[3];
    i = 4;
    menusetcl[i] = 0;
    menusetsl[i] = 0;
    menusetmh[i] = 8;
    menusetmn[i] = 8;
    i = 6;
    menusetcl[i] = 0;
    menusetsl[i] = 0;
    menusetmh[i] = 3;
    menusetmn[i] = 3;
    i = 5;
    menusetcl[i] = 0;
    menusetsl[i] = 0;
    menusetmh[i] = 5;
    i = 7;
    menusetcl[i] = 0;
    menusetsl[i] = 0;
    menusetmh[i] = 5;
    menusetmn[i] = 8;
    i = 8;
    menusetcl[i] = 0;
    menusetsl[i] = 0;
    menusetmh[i] = 5;
    menusetmn[i] = 10;
    flag_AllHavePartsList = 0;
    menuSortPartsHave();
    menumode = 1;
    menuZoidBattleSettingmenubuttonset();
    dlgzoidno = IveSave[0].field_15F4;
    menucuranm[0] = 1;
    SetMenuMsgAdr(0x1E, menudispwinstr);
    detCustm(IveSave[0].zoid_slot);
    flPicturePrologue();

    while (1) {
        sPadAll();
#ifdef ZOIDS_PORT64
        if (online) {
            zoids_campaign_tick();
            if (zoids_lobby_state() != ZOIDS_STATE_LOBBY) break;
        }
#endif
        bool pointer_confirm = false;
        s16 row_count = menusetmn[menumode], visible_rows = menusetmh[menumode];
#ifdef ZOIDS_PORT64
        if (vs3) {
            int clicked = 0;
            const int row = port_setting_take_pointer(&clicked);
#ifdef __ANDROID__
            // The two right-hand slots follow the five workshop rows.
            if ((row==port_setting_paint_row+1 || row==port_setting_paint_row+2) && port_setting_can_paint()) {
                int choice=row-port_setting_paint_row-1;
                // RESET must be highlighted before it can be confirmed.
                pointer_confirm=clicked && (choice==1 || (menumode==1 && menusetcl[1]==choice));
                menumode=1;
                menusetsl[1]=menusetcl[1]=choice;
                menusetst[1]=0;
                menuZoidBattleSettingmenubuttonset();
            } else
#endif
            if (row >= 0 && row <= port_setting_paint_row && port_setting_can_paint()) {
                menumode = 2;
                menusetsl[2] = menusetcl[2] = row;
                menusetst[2] = 0;
                menuZoidBattleSettingmenubuttonset();
                pointer_confirm = clicked != 0;
            }
#ifdef __ANDROID__
            // Pointer navigation may have switched between columns.
            row_count=menusetmn[menumode];
            visible_rows=menusetmh[menumode];
#endif
            port_paint_shop_run();
            sPad2->field_47 = 0;
            sPad2->field_62 = 0;
            menuSE_FLAG_ON = 1;
            menuSE_FLAG_L = menumode != 2;
            menuSE_FLAG_R = menumode != 1;
            if (menumode == 2) {
                if (port_setting_can_paint()) {
                    row_count = visible_rows = port_setting_paint_row + 1;
                } else if (menusetsl[2] == port_setting_paint_row) {
                    menusetcl[2] = menusetsl[2] = port_setting_paint_row - 1;
                    menuZoidBattleSettingmenubuttonset();
                }
            }
        }
        if (vs3 && menumode >= 3)
            menusetcl[menumode] = TEA_menufnc0(&menusetsl[menumode], &menusetst[menumode], menusetmn[menumode], menusetmh[menumode], 1, 1);
        else
#endif
            menusetcl[menumode] = TEA_menufnc(&menusetsl[menumode], &menusetst[menumode], row_count, visible_rows);
        if (menumode == 1) {
            if (menusetcl[menumode] == 0)
                SetMenuMsgAdr(0x1D, menudispwinstr);
            if (menusetcl[menumode] == 1)
                SetMenuMsgAdr(0x1E, menudispwinstr);
        } else if (menumode == 2) {
#ifdef ZOIDS_PORT64
            if (port_setting_paint_selected())
                strcpy(menudispwinstr, "Open the paint workshop.  [F6]");
            else
#endif
            SetMenuMsgAdr(menusetcl[menumode] + 0x19, menudispwinstr);
        } else if (menumode == 4) {
            SetMenuMsgAdr(0x20, menudispwinstr);
        } else if (menumode == 6) {
            SetMenuMsgAdr(0xA, menudispwinstr);
        }
        ttl_batset_detailsetparam();
        if (sPad1->field_4F || sPad1->field_53) {
            if (menumode == 4 || menumode == 7)
                menufnczoidmountpointdispset(menusetcl[4]);
            menuZoidBattleSettingmenubuttonset();
        }
        if (sPad1->field_50 || sPad1->field_54) {
            if (menumode == 4 || menumode == 7)
                menufnczoidmountpointdispset(menusetcl[4]);
            menuZoidBattleSettingmenubuttonset();
        }
        if (sPad1->field_51 || sPad1->field_55) {
            if (menumode == 1)
                menumode = 2;
            menuZoidBattleSettingmenubuttonset();
        }
        if (sPad1->field_52 || sPad1->field_56) {
            if (menumode == 2)
                menumode = 1;
            menuZoidBattleSettingmenubuttonset();
        }
        if (sPad1->field_5C)
            flag_AllHavePartsList++;
        if (sPad1->pressed_a || pointer_confirm) {
#ifdef ZOIDS_PORT64
            if (vs3 && port_setting_paint_selected()) {
                port_paint_shop_run(true);
                menu_sDispBattleSet();
                continue;
            }
#endif
            if (menumode == 1) {
                if (menusetcl[menumode] == 0) {
                    SeConfirm();
                    if (IveSave[0].owned_part_count >= 450) {
                        menudispyesnopoint = 1;
                        menudispyesnoflag = 1;
                        do {
                            sPadAll();
                            menudispyesnopoint = menuYesNo(menudispyesnopoint, GetMenuMsgAdr(0x29), "NOT");
                            menu_sDispBattleSet();
                        } while (!sPad1->pressed_a);
                        SeRet();
                        menudispyesnoflag = 0;
                        continue;
                    }
                    menudispyesnopoint = 1;
                    menudispyesnoflag = 1;
                    do {
                        sPadAll();
                        menudispyesnopoint = menuYesNo(menudispyesnopoint, GetMenuMsgAdr(0x4A), lit_574);
                        menu_sDispBattleSet();
                    } while (!sPad1->pressed_a);
                    menudispyesnoflag = 0;
                    menu_sDispBattleSet();
                    if (menudispyesnopoint == 0) {
                        SeRet();
                        continue;
                    }
                    if (request(ZOIDS_GARAGE_STRIP, 0)) break;
                    SeOn(0x7D);
                    ttl_WeaponAllUnMount(IveSave[0].zoid_slot);
                    fail = 0;
                    added = 0;
                    for (i = 0; i < 8; i++) {
                        if (IveSave[0].owned_part_count < 450) {
                            part = ttl_ZoidRemoveContractWep(0, IveSave[0].zoid_slot, i);
                            if (part != -1) {
                                ttl_HaveAddParts(0, part);
                                added = 1;
                            }
                        } else {
                            fail = 1;
                        }
                    }
                    if (IveSave[0].owned_part_count < 450) {
                        part = ttl_ZoidRemoveContractOpt(0, IveSave[0].zoid_slot);
                        if (part != -1) {
                            ttl_HaveAddParts(0, part);
                            added = 1;
                        }
                    } else {
                        fail = 1;
                    }
                    for (i = 0; i < 3; i++) {
                        if (IveSave[0].owned_part_count < 450) {
                            part = ttl_ZoidRemoveContractSub(0, IveSave[0].zoid_slot, i);
                            if (part != -1) {
                                ttl_HaveAddParts(0, part);
                                added = 1;
                            }
                        } else {
                            fail = 1;
                        }
                    }
                    if (fail == 1 && added == 1) {
                        menudispyesnopoint = 1;
                        menudispyesnoflag = 1;
                        do {
                            sPadAll();
                            menudispyesnopoint = menuYesNo(menudispyesnopoint, GetMenuMsgAdr(0x29), "NOT");
                            menu_sDispBattleSet();
                        } while (!sPad1->pressed_a);
                        SeRet();
                        menudispyesnoflag = 0;
                        menu_sDispBattleSet();
                    }
                    menudispyesnoflag = 0;
                    ttl_WeaponAllMount(IveSave[0].zoid_slot);
                    continue;
                }
                if (menusetcl[menumode] == 1) {
                    SeRet();
                    menudispwinstr[0] = 0;
                    menusetbtanm[5].cur = 4;
                    menusetbtanm[5].state = 1;
                    if (IveSave[4].zoid_slot == IveSave[0].zoid_slot)
                        break;
                    SeLiftStart();
                    menu_StageUpDownFlag = 0;
                    menuDetailMode = 0;
                    while (!menu_sDispBattleStageDown(1))
                        menu_sDispBattleSet();
                    SeLiftStop();
                    ZoidWeaponPurge(&Zoid[0]);
                    ttl_WeaponAllUnMount(menusetcl[3]);
                    ZoidPurge(&Zoid[0]);
                    i = IveSave[0].zoid_slot;
                    part = IveSave[0].zoid_slot;
                    fail = IveSave[0].zoid_slot;
                    IveSave[0].zoid_slot = IveSave[4].zoid_slot;
                    i = 0;
                    i = 0;
                    i = 0;
                    i = 0;
                    i = 0;
                    IveSave[0].field_15F4 = IveSave[0].owned_zoids[IveSave[0].zoid_slot];
                    ZoidInitC(&Zoid[0], IveSave[0].field_15F4, IveSave[0].zoid_color[IveSave[0].zoid_slot]);
                    ttl_WeaponAllMount(IveSave[0].zoid_slot);
                    SeLiftStart();
                    menu_StageUpDownFlag = 0;
                    menuDetailMode = 0;
                    while (!menu_sDispBattleStageDown(0))
                        menu_sDispBattleSet();
                    SeLiftStop();
                    break;
                }
            }
            if (menumode == 2) {
                if (menusetcl[menumode] == 0) {
                    SeRet();
                    menumode = 3;
                    menuZoidBattleSettingmenubuttonset();
                    menu_sDispBattleSet();
                    menusetbtanm[7].cur = 0;
                    menusetbtanm[7].state = 1;
                    while (menusetbtanm[7].cur != 1)
                        menu_sDispBattleSet();
                    menuanmend = 0;
                    while (menuanmend == 0)
                        menu_sDispBattleSet();
                    continue;
                }
                if (menusetcl[menumode] == 1) {
                    menusetcl[4] = 0;
                    menusetsl[4] = 0;
                    menusetmh[4] = 0;
                    menusetmn[4] = 0;
                    for (i = 0; i < 8; i++) {
                        if (ttl_ZoidChkWepPoint(IveSave[0].field_15F4, i) == 1) {
                            menusetmh[4] = i + 1;
                            menusetmn[4] = i + 1;
                        }
                    }
                    if (menusetmh[4] == 0) {
                        SeCancel();
                        continue;
                    }
                    SeRet();
                    menuzoidequippartslist = 0;
                    menusetbtanm[8].cur = 0x1A;
                    menusetbtanm[8].old = 0x1A;
                    menusetbtanm[8].state = 0;
                    menumode = 4;
                    menuZoidBattleSettingmenubuttonset();
                    menu_sDispBattleSet();
                    menusetbtanm[7].cur = 3;
                    menuanmend = 0;
                    menusetbtanm[7].state = 1;
                    while (menusetbtanm[7].cur != 4)
                        menu_sDispBattleSet();
                    menu_sDispBattleSet();
                    menuzoidequippartslist = 1;
                    menusetbtanm[8].cur = 0;
                    menusetbtanm[8].state = 1;
                    while (menusetbtanm[8].state != 3)
                        menu_sDispBattleSet();
                    menusetbtanm[8].cur = 1;
                    menu_sDispBattleSet();
                    menufnczoidmountpointdispset(menusetcl[4]);
                    continue;
                }
                if (menusetcl[menumode] == 2) {
                    menuSortPartsHave();
                    menuPartsHaveListZoid(2, IveSave[0].field_15F4);
                    if (IveSave[0].list_count == 0) {
                        menusetcl[5] = 0;
                        menusetsl[5] = 0;
                        menusetmh[5] = 0;
                        menusetmn[5] = 0;
                        MessageBoxBatNoParts();
                    } else {
                        SeRet();
                    }
                    i = 5;
                    menusetmn[i] = IveSave[0].list_count;
                    menusetmh[i] = 5;
                    if (menusetmn[i] < 5)
                        menusetmh[i] = menusetmn[i];
                    if (menusetmn[i] < menusetsl[i] - 1) {
                        menusetcl[i] = 0;
                        menusetsl[i] = 0;
                        menusetst[i] = 0;
                    }
                    if (menusetmh[i] < menusetsl[i] - 1) {
                        menusetcl[i] = 0;
                        menusetsl[i] = 0;
                        menusetst[i] = 0;
                    }
                    menusetst[i] = 0;
                    menumode = 5;
                    menuZoidBattleSettingmenubuttonset();
                    menu_sDispBattleSet();
                    fail = IveSave[0].zoid_slot;
                    idx = IveSave[0].zoid_slot;
                    added = IveSave[0].zoid_slot;
                    menusetbtanm[7].cur = 6;
                    menuanmend = 0;
                    menusetbtanm[7].state = 1;
                    fail *= 3;
                    while (menusetbtanm[7].cur != 7)
                        menu_sDispBattleSet();
                    OSReport("menumode01=Start\n");
                    menusetbtanm[7].cur = 7;
                    menu_sDispBattleSet();
                    menuzoidhavepartslist = 1;
                    menusetbtanm[8].cur = 2;
                    menusetbtanm[8].state = 1;
                    menuzoidequippartslist = 1;
                    menu_sDispBattleSet();
                    menuzoidhavepartslist = 1;
                    while (menusetbtanm[8].state != 3)
                        menu_sDispBattleSet();
                    menusetbtanm[8].cur = 3;
                    menusetbtanm[8].state = 1;
                    menuzoidhavepartslist = 1;
                    menu_sDispBattleSet();
                    OSReport("menumode03=Start\n");
                    i = 5;
                    menusetcl[i] = 0;
                    menusetsl[i] = 0;
                    menusetst[i] = 0;
                    menusetcl[menumode] = menusetsl[menumode] = menusetst[menumode] = 0;
                    continue;
                }
                if (menusetcl[menumode] == 3) {
                    SeRet();
#ifdef ZOIDS_PORT64
                    if (vs3)
                        menusetmn[8] = menusetmh[8] = 0;
#endif
                    menuzoidequippartslist = 0;
                    menusetbtanm[8].cur = 0x1A;
                    menusetbtanm[8].old = 0x1A;
                    menusetbtanm[8].state = 0;
                    menumode = 6;
                    menuZoidBattleSettingmenubuttonset();
                    menu_sDispBattleSet();
                    menuzoidequippartslist = 1;
                    menusetbtanm[8].cur = 0;
                    menusetbtanm[8].state = 1;
                    while (menusetbtanm[8].state != 3)
                        menu_sDispBattleSet();
                    menusetbtanm[8].cur = 1;
                    menusetbtanm[8].state = 1;
                    menu_sDispBattleSet();
                    menufnczoidmountpointdispset(menusetcl[4]);
                    continue;
                }
            }
            if (menumode == 3) {
                if (IveSave[0].zoid_slot == menusetcl[3])
                    continue;
#ifdef ZOIDS_PORT64
                if (online && zoids_campaign_other_player(IveSave[0].owned_zoids[menusetcl[3]])) {
                    SeCancel();
                    continue;
                }
#endif
                if (request(ZOIDS_GARAGE_ZOID, menusetcl[3])) break;
                SeRet();
                menuZoidBattleSettingmenubuttonset();
                menuanmend = 0;
                menusetbtanm[7].cur = 2;
                menusetbtanm[7].state = 1;
                while (menusetbtanm[7].cur != 9)
                    menu_sDispBattleSet();
                menu_sDispBattleSet();
                menumode = 2;
                SeLiftStart();
                menu_StageUpDownFlag = 0;
                menuDetailMode = 0;
                while (!menu_sDispBattleStageDown(1))
                    menu_sDispBattleSet();
                SeLiftStop();
                ttl_WeaponAllUnMount(IveSave[0].zoid_slot);
                ZoidPurge(&Zoid[0]);
                IveSave[0].zoid_slot = menusetcl[3];
                IveSave[0].field_15F4 = IveSave[0].owned_zoids[IveSave[0].zoid_slot];
                ZoidInitC(&Zoid[0], IveSave[0].field_15F4, IveSave[0].zoid_color[IveSave[0].zoid_slot]);
                ttl_WeaponAllMount(IveSave[0].zoid_slot);
                SeLiftStart();
                menu_StageUpDownFlag = 0;
                menuDetailMode = 0;
                while (menu_sDispBattleStageDown(0) == 0)
                    menu_sDispBattleSet();
                SeLiftStop();
                dlgzoidno = IveSave[0].field_15F4;
                menuZoidBattleSettingmenubuttonset();
                for (i = 4; i <= 8; i++) {
                    menusetcl[i] = menusetsl[i] = menusetst[i] = 0;
                }
                menuDetailMode = 0;
                detCustm(IveSave[0].zoid_slot);
                menuDetailMode = 0;
            }
            if (menumode == 4) {
                menuPartsWepSetListZoid(1, IveSave[0].field_15F4, menusetsl[4]);
                if (IveSave[0].list_count == 0) {
                    MessageBoxBatNoParts();
                    continue;
                }
                if (ttl_ZoidWepPointPermission(IveSave[0].field_15F4, menusetsl[4]) == 0) {
                    MessageBoxBatNoParts();
                    continue;
                }
                SeRet();
                menuzoidhavepartslist = 1;
                menusetbtanm[8].cur = menusetsl[4] * 3 + 2;
                menusetbtanm[8].state = 1;
                while (menusetbtanm[8].state != 3)
                    menu_sDispBattleSet();
                menusetbtanm[8].cur = menusetsl[4] * 3 + 3;
                menusetbtanm[8].state = 1;
                menu_sDispBattleSet();
                menumode = 7;
                menuZoidBattleSettingmenubuttonset();
                menu_sDispBattleSet();
                i = 7;
                menusetmn[i] = IveSave[0].list_count;
                menusetmh[i] = 5;
                if (menusetmn[i] < 5)
                    menusetmh[i] = menusetmn[i];
                if (menusetmn[i] < menusetsl[i] - 1) {
                    menusetcl[i] = 0;
                    menusetsl[i] = 0;
                    menusetst[i] = 0;
                }
                if (menusetmh[i] < menusetsl[i] - 1) {
                    menusetcl[i] = 0;
                    menusetsl[i] = 0;
                    menusetst[i] = 0;
                }
                menusetcl[i] = menusetst[i] = menusetsl[i] = 0;
                menusetst[i] = 0;
                menusetcl[menumode] = menusetsl[menumode] = menusetst[menumode] = 0;
                continue;
            }
            if (menumode == 7) {
                auto &save = IveSave[0];
                const int selection = menusetcl[7];
                if ((unsigned)selection >= (unsigned)save.list_count) { SeCancel(); continue; }
                const int inventory = save.list_flag[selection];
                const int current = save.zoid_parts[save.zoid_slot][menusetcl[4]];
                if (inventory < 0 && (online || !port_cheat_weapons() ||
                    (current > 0 && current != save.list_parts[selection] && save.owned_part_count >= 450))) {
                    SeCancel();
                    continue;
                }
                if (request(ZOIDS_GARAGE_EQUIP, menusetcl[4] * 512 + IveSave[0].list_parts[menusetcl[7]] + 1)) break;
                SeRet();
                slot = IveSave[0].zoid_slot;
                old = IveSave[0].zoid_parts[slot][menusetcl[4]];
                OSReport("wep %d ", old);
                IveSave[0].zoid_parts[slot][menusetcl[4]] = IveSave[0].list_parts[menusetcl[7]];
                menuzoidequippartslist = 1;
                menusetbtanm[8].cur = 4;
                menusetbtanm[8].state = 1;
                while (menusetbtanm[8].cur != 0x1B)
                    menu_sDispBattleSet();
                menuzoidhavepartslist = 0;
                menusetbtanm[8].cur = 1;
                menusetbtanm[8].state = 1;
                menu_sDispBattleSet();
                menumode = 4;
                menuZoidBattleSettingmenubuttonset();
                menu_sDispBattleSet();
                ttl_WeaponAllUnMount(IveSave[0].zoid_slot);
                ttl_WeaponAllMount(IveSave[0].zoid_slot);
                menuzoidhavepartslist = 0;
                if (inventory < 0) {
                    if (old > 0 && old != save.zoid_parts[slot][menusetcl[4]])
                        ttl_HaveAddParts(0, old);
                    continue;
                }
                idx = inventory;
                if (old != -1) {
                    IveSave[0].owned_parts[idx] = old;
                    continue;
                }
                IveSave[0].owned_part_count--;
                IveSave[0].owned_parts[idx] = *(s16 *)((u8 *)&IveSave[0].owned_parts[IveSave[0].owned_part_count] + (idx = IveSave[0].list_flag[menusetcl[7]], 0));
                IveSave[0].owned_parts[IveSave[0].owned_part_count] = -1;
                continue;
            }
            if (menumode == 6) {
                menuSortPartsHave();
                menuPartsHaveListZoid(3, IveSave[0].field_15F4);
                if (IveSave[0].list_count == 0) {
                    MessageBoxBatNoParts();
                    continue;
                }
                SeRet();
                i = IveSave[0].zoid_slot;
                menuzoidhavepartslist = 1;
                menusetbtanm[8].cur = (menusetsl[6] - 1) * 3 + 5;
                menusetbtanm[8].state = 1;
                while (menusetbtanm[8].state != 3)
                    menu_sDispBattleSet();
                menusetbtanm[8].cur = (menusetsl[6] - 1) * 3 + 6;
                menusetbtanm[8].state = 1;
                menu_sDispBattleSet();
                menumode = 8;
                menuZoidBattleSettingmenubuttonset();
                menu_sDispBattleSet();
                menuSortPartsHave();
                menuPartsHaveListZoid(3, IveSave[0].field_15F4);
                i = 8;
                menusetmn[i] = IveSave[0].list_count;
                menusetmh[i] = 5;
                if (menusetmn[i] < 5)
                    menusetmh[i] = menusetmn[i];
                if (menusetmn[i] < menusetsl[i] - 1) {
                    menusetcl[i] = 0;
                    menusetsl[i] = 0;
                    menusetst[i] = 0;
                }
                if (menusetmh[i] < menusetsl[i] - 1) {
                    menusetcl[i] = 0;
                    menusetsl[i] = 0;
                    menusetst[i] = 0;
                }
                menusetst[i] = 0;
                menusetcl[menumode] = menusetsl[menumode] = menusetst[menumode] = 0;
                continue;
            }
            if (menumode == 8) {
                SeRet();
                menuzoidequippartslist = 1;
                menusetbtanm[8].cur = menusetsl[6] * 3 + 7;
                menusetbtanm[8].state = 1;
                while (menusetbtanm[8].cur != 0x1B)
                    menu_sDispBattleSet();
                menuzoidhavepartslist = 0;
                menusetbtanm[8].cur = 1;
                menusetbtanm[8].state = 1;
                menu_sDispBattleSet();
                slot = IveSave[0].zoid_slot;
                i = menusetcl[6];
                if (request(ZOIDS_GARAGE_EQUIP, (9 + i) * 512 + IveSave[0].list_parts[menusetcl[8]] + 1)) break;
                old = IveSave[0].zoid_field_11DA[slot][i];
                part = IveSave[0].list_parts[menusetcl[8]];
                OSReport("Sub=%d %d %d custm=%d po=%d\n", i, old, part, slot, menusetcl[8]);
                IveSave[0].zoid_field_11DA[slot][i] = part;
                menumode = 6;
                menuZoidBattleSettingmenubuttonset();
                menu_sDispBattleSet();
                menuzoidhavepartslist = 0;
                if (old > 0) {
                    IveSave[0].owned_parts[IveSave[0].list_flag[menusetcl[8]]] = old;
                    OSReport("List1=%d po=%d wep=%d\n", menusetcl[8], IveSave[0].list_flag[menusetcl[8]], IveSave[0].owned_parts[IveSave[0].list_flag[menusetcl[8]]]);
                } else {
                    part = (sptr)&menusetcl[8];
                    (flag = &IveSave[0].list_flag[*(s16 *)part], i = old, IveSave[0].owned_part_count) = IveSave[0].owned_part_count - 1;
                    old = IveSave[0].owned_parts[IveSave[0].owned_part_count];
                    IveSave[0].owned_parts[*flag] = old;
                    IveSave[0].owned_parts[IveSave[0].owned_part_count] = -1;
                    OSReport("List2=%d po=%d wep=%d\n", menusetcl[8], IveSave[0].list_flag[menusetcl[8]], old);
                }
            }
            if (menumode == 5) {
                if (IveSave[0].list_count == 0) {
                    SeCancel();
                    continue;
                }
                if (request(ZOIDS_GARAGE_EQUIP, 8 * 512 + IveSave[0].list_parts[menusetcl[5]] + 1)) break;
                SeRet();
                menusetbtanm[7].cur = 8;
                menusetbtanm[7].state = 1;
                while (menusetbtanm[7].cur != 9)
                    menu_sDispBattleSet();
                OSReport("menumode5=End\n");
                menuzoidhavepartslist = 0;
                menu_sDispBattleSet();
                slot = IveSave[0].zoid_slot;
                old = IveSave[0].zoid_field_119E[slot];
                IveSave[0].zoid_field_119E[slot] = IveSave[0].list_parts[menusetcl[5]];
                idx = IveSave[0].list_flag[menusetcl[5]];
                if (old > 0) {
                    IveSave[0].owned_parts[idx] = old;
                } else {
                    IveSave[0].owned_part_count--;
                    IveSave[0].owned_parts[idx] = IveSave[0].owned_parts[IveSave[0].owned_part_count];
                    IveSave[0].owned_parts[IveSave[0].owned_part_count] = -1;
                }
                menuSortPartsHave();
                menuPartsHaveListZoid(2, IveSave[0].field_15F4);
                menumode = 2;
                menuZoidBattleSettingmenubuttonset();
                continue;
            }
        }
        if (sPad1->field_5E) {
            SeCancel();
            if (menumode == 3) {
                menusetbtanm[7].cur = 2;
                menusetbtanm[7].state = 1;
                menuanmend = 0;
                while (menusetbtanm[7].cur != 9)
                    menu_sDispBattleSet();
                menu_sDispBattleSet();
                menumode = 2;
                menuZoidBattleSettingmenubuttonset();
                menuanmend = 0;
                while (menuanmend == 0)
                    menu_sDispBattleSet();
                continue;
            }
            if (menumode == 4) {
                menufnczoidmountpointdispset(-1);
                menusetbtanm[8].cur = 0x1A;
                menusetbtanm[8].state = 1;
                menuzoidequippartslist = 0;
                menusetbtanm[7].cur = 5;
                menusetbtanm[7].state = 1;
                while (menusetbtanm[7].cur != 9)
                    menu_sDispBattleSet();
                menu_sDispBattleSet();
                menuanmend = 0;
                menumode = 2;
                menuZoidBattleSettingmenubuttonset();
                menuanmend = 0;
                continue;
            }
            if (menumode == 7) {
                menuzoidequippartslist = 1;
                menusetbtanm[8].cur = menusetsl[4] * 3 + 4;
                menusetbtanm[8].state = 1;
                while (menusetbtanm[8].cur != 0x1B)
                    menu_sDispBattleSet();
                menuzoidhavepartslist = 0;
                menusetbtanm[8].cur = 1;
                menusetbtanm[8].state = 1;
                menu_sDispBattleSet();
                menuzoidhavepartslist = 0;
                menumode = 4;
                menuZoidBattleSettingmenubuttonset();
                menuanmend = 0;
                while (menuanmend == 0)
                    menu_sDispBattleSet();
                continue;
            }
            if (menumode == 5) {
                menusetbtanm[7].cur = 8;
                menusetbtanm[7].state = 1;
                while (menusetbtanm[7].cur != 9)
                    menu_sDispBattleSet();
                OSReport("menumode5=End\n");
                menuzoidhavepartslist = 0;
                menu_sDispBattleSet();
                menumode = 2;
                menuZoidBattleSettingmenubuttonset();
                continue;
            }
            if (menumode == 6) {
                menusetbtanm[8].cur = 0x1A;
                menusetbtanm[8].state = 1;
                menuzoidequippartslist = 0;
                menuanmend = 0;
                menumode = 2;
                menuZoidBattleSettingmenubuttonset();
                continue;
            }
            if (menumode == 8) {
                menuzoidequippartslist = 1;
                menusetbtanm[8].cur = menusetsl[6] * 3 + 4;
                menusetbtanm[8].state = 1;
                while (menusetbtanm[8].cur != 0x1B)
                    menu_sDispBattleSet();
                menuzoidhavepartslist = 0;
                menusetbtanm[8].cur = 1;
                menusetbtanm[8].state = 1;
                menu_sDispBattleSet();
                menuzoidhavepartslist = 0;
                menumode = 6;
                menuZoidBattleSettingmenubuttonset();
                menuanmend = 0;
                while (menuanmend == 0)
                    menu_sDispBattleSet();
                continue;
            }
            menumode = 1;
            menusetcl[menumode] = 1;
            menusetst[menumode] = 0;
            menusetsl[menumode] = 1;
            menuZoidBattleSettingmenubuttonset();
            continue;
        }
        if (sPad1->field_5B) {
            if (menumode == 4 && request(ZOIDS_GARAGE_EQUIP, menusetcl[4] * 512)) break;
            if (menumode == 5 && request(ZOIDS_GARAGE_EQUIP, 8 * 512)) break;
            if (menumode == 6 && request(ZOIDS_GARAGE_EQUIP, (9 + menusetcl[6]) * 512)) break;
            if (menumode == 4 && IveSave[0].owned_part_count < 450) {
                part = ttl_ZoidRemoveContractWep(0, IveSave[0].zoid_slot, menusetcl[menumode]);
                if (part != -1) {
                    SeOn(0x7D);
                    sWeaponUnMount(&Zoid[0], ttl_GetMountNo(IveSave[0].owned_zoids[IveSave[0].zoid_slot], menusetcl[menumode]));
                    ttl_HaveAddParts(0, part);
                } else {
                    MessageBoxBat(GetMenuMsgAdr(0x65));
                }
            }
            if (menumode == 5) {
                if (IveSave[0].list_count == 0) {
                    menusetcl[5] = 0;
                    menusetsl[5] = 0;
                    menusetmh[5] = 1;
                    menusetmn[5] = 1;
                }
                if (IveSave[0].owned_part_count < 450) {
                    part = ttl_ZoidRemoveContractOpt(0, IveSave[0].zoid_slot);
                    if (part != -1) {
                        SeOn(0x7D);
                        ttl_HaveAddParts(0, part);
                    }
                    i = 5;
                    menuSortPartsHave();
                    menuPartsHaveListZoid(2, IveSave[0].field_15F4);
                    menusetmn[i] = IveSave[0].list_count;
                    menusetmh[i] = 5;
                    if (menusetmn[i] < 5)
                        menusetmh[i] = menusetmn[i];
                    if (menusetmn[i] < menusetsl[i] - 1) {
                        menusetcl[i] = 0;
                        menusetsl[i] = 0;
                        menusetst[i] = 0;
                    }
                    if (menusetmh[i] < menusetsl[i] - 1) {
                        menusetcl[i] = 0;
                        menusetsl[i] = 0;
                        menusetst[i] = 0;
                    }
                    menusetst[i] = 0;
                }
            }
            if (menumode == 6 && IveSave[0].owned_part_count < 450) {
                part = ttl_ZoidRemoveContractSub(0, IveSave[0].zoid_slot, menusetcl[menumode]);
                if (part != -1) {
                    SeOn(0x7D);
                    ttl_HaveAddParts(0, part);
                }
            }
        }
        if (sPad1->field_60) {
            slot2 = IveSave[0].zoid_slot;
            cur = menusetcl[menumode];
            i = cur;
            if (menumode <= 6) {
                if (menumode != 4) {
#ifdef ZOIDS_PORT64
                    // Catalog rows travel with Workshop paint, separate from native texture indices.
                    const bool squad = online && squad_campaign_active();
                    if (squad && (zoids_lobby_state() != ZOIDS_STATE_LOBBY || zoids_lobby_local_ready())) {
                        SeCancel();
                        continue;
                    }
                    const int cycle = vs3 && (!online || squad) ? port_paint_cycle_owned(
                        port_paint_model_for_type(IveSave[0].owned_zoids[slot2]),
                        IveSave[0].zoid_color[slot2], port_paint_hangar_owner(&IveSave[0], slot2)) : 0;
                    if (cycle) {
                        if (cycle > 0) {
                            if (squad) {
                                squad_farm_painted();
                            } else {
                                if (IveSave[0].zoid_color[slot2] != 0) ZoidColor(&Zoid[0], 0, 0);
                                IveSave[0].zoid_color[slot2] = GameZoid[0].color = 0;
                                pending_palette_portrait = true;
                            }
                            SeColorChg();
                        } else SeCancel();
                        menu_sDispBattleSet();
                        continue;
                    }
#endif
                    (void)(IveSave[0].owned_parts[cur] + 1);
                    color = IveSave[0].zoid_color[IveSave[0].zoid_slot] + 1;
                    i = 0;
                    if (ZoidColor(&Zoid[0], color, 0) == 0) {
                        color = 0;
                        ZoidColor(&Zoid[0], color, 0);
#ifdef ZOIDS_PORT64
                        if (vs3) SeColorChg();
#endif
                    } else {
                        SeColorChg();
                    }
                    OSReport("ZoidColor=%d \n", color);
#ifdef ZOIDS_PORT64
                    if (online && !zoids_campaign_request(ZOIDS_GARAGE_COLOR, 8 * 128 + color)) {
                        ZoidColor(&Zoid[0], IveSave[0].zoid_color[IveSave[0].zoid_slot], 0);
                        SeCancel();
                        continue;
                    }
#endif
                    IveSave[0].zoid_color[IveSave[0].zoid_slot] = (s8)color;
                    GameZoid[0].color = (s8)color;
                } else {
                    mount = ttl_GetMountNo(*(s32 *)((u8 *)&Zoid[0] + ZS_0020), cur);
#ifdef ZOIDS_PORT64
                    if (online && (mount < 0 || mount >= 28)) continue;
#endif
                    if (*(s32 *)((u8 *)&Zoid[0] + ZS_0020) != IveSave[0].owned_zoids[slot2])
                        OSReport("zoid number error zdN=%d,custm-zoid=%d\n", *(s32 *)((u8 *)&Zoid[0] + ZS_0020), IveSave[0].owned_zoids[slot2]);
                    color = IveSave[0].part_colors[slot2][mount];
                    color = color + 1;
                    if (zdWeaponColor(&Zoid[0], mount, color) == 0) {
                        color = 0;
                        zdWeaponColor(&Zoid[0], mount, 0);
#ifdef ZOIDS_PORT64
                        if (vs3) SeColorChg();
#endif
                        OSReport("color=0 \n");
                    } else {
                        SeColorChg();
                    }
#ifdef ZOIDS_PORT64
                    if (online && !zoids_campaign_request(ZOIDS_GARAGE_COLOR, cur * 128 + color)) {
                        zdWeaponColor(&Zoid[0], mount, IveSave[0].part_colors[slot2][mount]);
                        SeCancel();
                        continue;
                    }
#endif
                    IveSave[0].part_colors[slot2][mount] = (s8)color;
                    OSReport("slt=%d mtn=%d color=%d \n", cur, mount, color);
                }
            }
        }
        menu_sDispBattleSet();
        (void)old;
        (void)old;
        (void)old;
        (void)idx;
        (void)idx;
        (void)cur;
        (void)cur;
        (void)slot2;
        (void)slot2;
        (void)mount;
    }
    flPictureEpilogue();
    IveSave[0].owned_zoid_count = 0;
    for (i = 0; i < 30; i++) {
        if (IveSave[0].owned_zoids[i] < 0)
            break;
    }
    IveSave[0].owned_zoid_count = i;
    for (j = 0; j < 11; j++) {
        menusetbtanm[j].cur = 5;
        menusetbtanm[j].state = 1;
    }
    menuanmend = 0;
    menumode = 0;
    menu_sDispBattleSet();
    menubackcampos[0] = menubackcambak[0];
    for (i = 0; i < 12; i++) {
        menubackintpos[0] = -6.0 - (menubackintbak[0] - i * 0.5);
        menu_sDispBattleSet();
    }
    menubackcampos[0] = menubackcambak[0];
    menubackintpos[0] = menubackintbak[0];
    menu_sDispBattleSet();
    return 0xCD;
}
#undef lit_4737
#define lit_4737 "NOT"
#undef lit_4738
#define lit_4738 "menumode01=Start\n"
#undef lit_4739
#define lit_4739 "menumode03=Start\n"
#undef lit_4740
#define lit_4740 "wep %d "
#undef lit_4741
#define lit_4741 "Sub=%d %d %d custm=%d po=%d\n"
#undef lit_4742
#define lit_4742 "List1=%d po=%d wep=%d\n"
#undef lit_4743
#define lit_4743 "List2=%d po=%d wep=%d\n"
#undef lit_4744
#define lit_4744 "menumode5=End\n"
#undef lit_4745
#define lit_4745 "ZoidColor=%d \n"
#undef lit_4746
#define lit_4746 "zoid number error zdN=%d,custm-zoid=%d\n"
#undef lit_4747
#define lit_4747 "color=0 \n"
#undef lit_4748
#define lit_4748 "slt=%d mtn=%d color=%d \n"

}
