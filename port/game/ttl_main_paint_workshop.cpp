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

extern s32 dispDetailFlag;
extern void sGlobal2Local(HSD_JObj *joint);
extern void sMakeDirty(HSD_JObj *joint);
#include "ttl_main_paint_workshop_internal.h"
#include "../src/net_zoids_campaign.h"
#include "../src/net_squad_garage.h"
#include "ttl_main_garage_world_internal.h"
#ifdef ZOIDS_PORT64
#include "ttl_main_garage_hud_internal.h"
#include "ttl_main_garage_portraits_internal.h"
#endif
#ifdef ZOIDS_PORT64

static bool workshop_available()
{
    return PORT_IS_VS3 && port_paint_gpu() && zoids_campaign_native_records()[0].owned_zoid_count > 0 &&
        (!zoids_campaign_native_active() ||
         (zoids_lobby_state() == ZOIDS_STATE_LOBBY && !zoids_lobby_local_ready()));
}

bool port_setting_can_paint()
{
    return workshop_available() && (menumode == 1 || menumode == 2) &&
        !menudispyesnoflag && !flag_AllHavePartsList && !dispDetailFlag &&
        port_garage_hud_ready();
}

bool port_setting_paint_selected()
{
    return menumode == 2 && menusetcl[2] == port_setting_paint_row;
}

extern "C" {
int port_paint_preview_owned(const char *, int, const char *, float [8][3], int);
int port_paint_preview_palettes(char [26][32], int *, int *);
int port_paint_preview_palette(int, int, float [8][3]);
const char *port_tr(const char *);
void port_paint_preview_gear(unsigned [30], int);
void sWeaponPosePortrait(ZoidState *);
int port_paint_mount_part(const ZoidState *, int);
void part_rt_copy_name(int, char *, int);
void port_paint_preview_colors(const float [8][3]);
int port_paint_preview_get_visor(float [4]);
void port_paint_preview_set_visor(const float [4]);
void port_paint_preview_scope(int);
int port_paint_preview_save(const char *);
int port_paint_preview_set_lens(int, const float [3]);
int port_paint_preset_name(unsigned, char [32]);
void zoid_rt_copy_name(int, const char *, char *, int);
}

static void garage_draw_preview_model(ZoidState *temp)
{
    if (!temp->joint) return;
    MenuArchive *back = (MenuArchive *)menu_back1p;
    HSD_JObj *anchor = GetChild(back->joints[1], 0, 2, -1, -1, -1);
    if (anchor) {
        jobjCopyPos(anchor, temp->joint);
        sMakeMatrix(temp->joint);
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 4; ++j)
                temp->joint->matrix[i][j] = anchor->matrix[i][j];
        sGlobal2Local(temp->joint);
        sMakeDirty(temp->joint);
        sMakeMatrix(temp->joint);
    }
    jobjDispAll(temp->joint);
    sWeaponPosePortrait(temp);
    sWeaponDispZoid(temp);
}

static void port_paint_shop_draw_model(ZoidState *temp)
{
    port_paint_preview_scope(1);
    garage_draw_preview_model(temp);
}

static void port_paint_shop_frame(ZoidState *temp)
{
    MenuArchive *back = (MenuArchive *)menu_back1p;
    HSD_StartRender(0);
    port_text_frame_begin();
    HSD_SetZSortMode(1, 1);
    if (HSD_CObjSetCurrent(back->cobj)) {
        HSD_LObjSetCurrentAll(back->lobj);
        HSD_LObjSetupInit(back->cobj);
        GXSetCullMode(2);
        garage_draw_menu_world(false, false, port_paint_shop_draw_model, temp);
        port_gx_flush();
        port_paint_preview_scope(0);
    }
    HSD_SetZSortMode(0, 0);
    port_gfx_ui_mark();
    port_text_occlude();
    port_text_frame_end();
    HSD_EndRender();
    debugmenudraw();
    ++vsyncN;
}

static void paint_shop_presets(PortPaintShopView &view)
{
    view.preset_count = 0;
    while (view.preset_count < 48 &&
           port_paint_preset_name(view.preset_count, view.presets[view.preset_count]))
        ++view.preset_count;
}

static bool paint_shop_command(PortPaintShopView &view, const PortPaintShopCommand &cmd, int type, int color, int owner)
{
    bool saved_paint = false;
    if (cmd.action == PAINT_SHOP_SELECT && cmd.selected >= 0 && cmd.selected < view.count) {
        view.selected = cmd.selected;
    } else if (view.ready && (cmd.action == PAINT_SHOP_PALETTE || cmd.action == PAINT_SHOP_MODE)) {
        int index = cmd.action == PAINT_SHOP_PALETTE ? cmd.selected : -1;
        int mode = cmd.action == PAINT_SHOP_MODE ? cmd.selected : (view.palette_mode ? view.palette_mode : 1);
        OSReport("Workshop: %s palette=%d mode=%d count=%d\n",
                 Tea_zoiddat[type].file, index, mode, view.palette_count);
        if (port_paint_preview_palette(index, mode, view.rgb)) {
            view.message[0] = 0;
            ++view.revision;
        }
    } else if (cmd.action == PAINT_SHOP_PRESET && view.ready) {
        view.ready = port_paint_preview_owned(Tea_zoiddat[type].file,
                                               color, cmd.name, view.rgb, owner);
        if (!view.ready) {
            view.ready = port_paint_preview_owned(Tea_zoiddat[type].file,
                                                   color, 0, view.rgb, owner);
            strcpy(view.message, "This preset cannot be used on the selected Zoid.");
        } else view.message[0] = 0;
        view.has_visor = view.ready && port_paint_preview_get_visor(view.visor);
        ++view.revision;
    } else if ((cmd.action == PAINT_SHOP_COLORS || cmd.action == PAINT_SHOP_SAVE) && view.ready) {
        memcpy(view.rgb, cmd.rgb, sizeof view.rgb);
        port_paint_preview_colors(view.rgb);
        memcpy(view.gear, cmd.gear, sizeof view.gear);
        port_paint_preview_gear(view.gear, 1);
        if (view.has_visor) {
            memcpy(view.visor, cmd.visor, sizeof view.visor);
            port_paint_preview_set_visor(view.visor);
        }
        if (cmd.action == PAINT_SHOP_SAVE) {
            const bool refresh_presets = port_paint_preview_save(cmd.name);
            if (refresh_presets) saved_paint = true;
            strcpy(view.message, refresh_presets ? (cmd.name[0] ? "Preset saved and applied to your Zoid." : "Applied to this Zoid.")
                : "Could not save. Use letters, numbers, - or _, and check paint.ini.");
        }
        else view.message[0] = 0;
    } else if (cmd.action == PAINT_SHOP_LENS && view.ready) {
        port_paint_preview_set_lens(cmd.lens_on, cmd.lens_rgb);
        view.has_visor = port_paint_preview_get_visor(view.visor);
        ++view.revision;
    }
    return saved_paint;
}

void port_paint_shop_run(bool pad_confirm)
{
    const bool requested = port_ui_paint_shop_requested();
    const bool online = zoids_campaign_native_active();
    if ((!requested && !pad_confirm) || !menu_back1p || !port_setting_can_paint())
        return;
    ZoidState *temp = zoid_rt_at(15);
    if (temp->joint) return;
    const GameSaveRecord &save = zoids_campaign_native_records()[0];
    PortPaintShopView view = {};
    int slots[30];
    for (int slot = 0; slot < save.owned_zoid_count && slot < 30; ++slot) {
        if (online && slot != save.zoid_slot) continue;
        const int type = save.owned_zoids[slot];
        if (type < 0 || type >= 300 || !Tea_zoiddat[type].file[0]) continue;
        if (slot == save.zoid_slot) view.selected = view.count;
        slots[view.count] = slot;
        zoid_rt_copy_name(type, Tea_zoiddat[type].file, view.zoids[view.count], sizeof view.zoids[0]);
        ++view.count;
    }
    if (!view.count) return;
    if (squad_campaign_active()) OSReport("SQUAD: workshop model=%d\n", save.owned_zoids[save.zoid_slot]);
    view.active = 1;
    const float old_eye_x = menubackcampos[0], old_interest_x = menubackintpos[0];
    const float old_look_y = lookCamY, old_yaw = menuzoidry;
    menubackcampos[0] = menubackcambak[0];
    menubackintpos[0] = menubackintbak[0];
    const GameZoidEntry old_zoid = GameZoid[15];
    const s32 old_loading = dspLoadF;
    int selected = -1;
    bool refresh_presets = true, saved_paint = false;
    PortPaintShopCommand cmd = {};
    for (;;) {
        if (online) {
            zoids_campaign_tick();
            if (zoids_lobby_state() != ZOIDS_STATE_LOBBY) break;
        }
        if (selected != view.selected) {
            if (temp->joint) {
                ZoidWeaponPurge(temp);
                ZoidPurge(temp);
            }
            selected = view.selected;
            const int slot = slots[selected];
            dspLoadF = 0;
            ZoidInitC(temp, save.owned_zoids[slot], save.zoid_color[slot]);
            if (temp->joint) mount_owned_portrait(temp, save, slot);
            dspLoadF = old_loading;
            for (auto &label : view.mounts) label[0] = 0;
            for (int m = 0; temp->joint && m < 30; ++m) {
                const int part = port_paint_mount_part(temp, m);
                if (part < 0) continue;
                char *label = view.mounts[m];
                label[0] = '0' + (m+1)/10;
                label[1] = '0' + (m+1)%10;
                label[2] = ' ';
                part_rt_copy_name(part, label+3, sizeof view.mounts[m]-3);
            }
            view.ready = temp->joint && port_paint_preview_owned(
                Tea_zoiddat[save.owned_zoids[slot]].file, save.zoid_color[slot], 0, view.rgb, port_paint_hangar_owner(&save, slot));
            view.has_visor = view.ready && port_paint_preview_get_visor(view.visor);
#ifdef __ANDROID__
            strcpy(view.message, view.ready ? "" : "Faltan las capas de pintura de este Zoid.");
#else
            strcpy(view.message, view.ready ? "" : "Close the game and run PrepararPintura.exe.");
#endif
            ++view.revision;
        }
        if (refresh_presets) {
            paint_shop_presets(view);
            refresh_presets = false;
        }
        view.palette_count = view.ready ? port_paint_preview_palettes(
            view.palettes, &view.palette_index, &view.palette_mode) : 0;
        if (view.palette_mode) view.has_visor = 0;
        if (view.ready) port_paint_preview_gear(view.gear, 0);
        port_ui_paint_shop_publish(&view);
        port_paint_shop_frame(temp);
        sPadAll();
        if (sPad1->field_5E) break;
        if (!port_ui_paint_shop_take(&cmd)) {
            if (!sPad1->field_60 || view.palette_count <= 0) continue;
            cmd.action = PAINT_SHOP_PALETTE;
            cmd.selected = (view.palette_index + 1) % view.palette_count;
        }
        if (cmd.action == PAINT_SHOP_CLOSE) break;
        const int slot = slots[selected];
        if (paint_shop_command(view, cmd, save.owned_zoids[slot], save.zoid_color[slot],
                               port_paint_hangar_owner(&save, slot)))
            refresh_presets = saved_paint = true;
    }
    if (temp->joint) {
        ZoidWeaponPurge(temp);
        ZoidPurge(temp);
    }
    GameZoid[15] = old_zoid;
    menubackcampos[0] = old_eye_x;
    menubackintpos[0] = old_interest_x;
    lookCamY = old_look_y;
    menuzoidry = old_yaw;
    port_ui_paint_shop_publish(0);
    if (saved_paint && squad_campaign_active()) squad_farm_painted();
    if (saved_paint && !online) port_queue_painted_portraits();
    /* Resume the current menu's input iteration without replaying the close. */
    sPad1->pressed_a = 0;
    sPad1->field_5E = sPad1->field_60 = 0;
    sPad1->field_5C = sPad1->field_61 = sPad1->field_62 = 0;
}

#endif
}
