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
#include "../src/mod/mod_api.h"
#include "../src/mod/variant_mesh.h"
int port_vs_capture_id = -1;
#include "../../port/src/port_main_menu.h"
#include "../../port/src/port_debug.h"
#include "../../src/zoid/zoid_vs3.h"
#endif
#include "../../src/ui/ttl_main_internal.h"

extern char *getenv(const char *name);
extern void sWeaponAnimAll(void);
extern void sWeaponMoveAll(void);
extern void zdLoadOption(ZoidState *zoid, s32 part);
#include "ttl_main_garage_portraits_internal.h"
#include "ttl_main_paint_workshop_internal.h"
#include "../src/paint_style.h"
#include "../src/net_squad_garage.h"
#include "../include/portrait_frame.h"

const char *zoid_rt_name(s32 index);
s32 zoid_rt_type(s32 index);

int port_paint_battle_owner(int pilot)
{
    const auto &save = IveSave[0];
    return port_paint_hangar_owner(&save, pilot ? save.partner_slot : save.zoid_slot);
}

const char *port_paint_model_for_type(int type)
{
    return type >= 0 && type < 300 ? Tea_zoiddat[type].file : 0;
}
#ifdef ZOIDS_PORT64
void port_garage_face_draw(void *camera, void *lights, void *root, void *zoid, unsigned long long precache_hash);

unsigned long long port_face_portrait_hash(const GameSaveRecord *save, int slot)
{
    // Separate camera version, retaining the equipment and paint identity.
    constexpr unsigned long long face_key = 0x666163652d763030ULL + PORTRAIT_FACE_VERSION;
    const auto appearance = port_portrait_hash_slot(save, slot);
    return appearance ? (appearance ^ face_key) * 1099511628211ULL : 0;
}

void port_garage_portrait_finish(void *camera, void *lights, void *root,
                                 unsigned long long hash, int owner, bool face)
{
    port_garage_portrait_bounds_end();
    if (!root)
        return;
    port_portrait_cache_set_hash(hash);
    /* The FARM target keeps its last rendered image. Once the disk cache has
       this appearance, the ImGui overlay can use the PNG instead of replaying it. */
    if (hash && port_portrait_cache_exists(hash))
        return;
    port_paint_set_instance_ex(0, zoid_rt_name(0), owner, 1.f);
    port_vs_capture_id = zoid_rt_type(0);
    if (face)
        port_garage_face_draw(camera, lights, root, &Zoid[0], 0);
    else
        port_garage_portrait_draw(camera, lights, root, &Zoid[0]);
    port_vs_capture_id = -1;
    port_paint_clear_instance();
}
#endif
#ifdef ZOIDS_PORT64
unsigned long long port_portrait_hash_default(int zi)
{
    short parts[28], sub[3] = {0, 0, 0}, option = 0;
    signed char colors[28] = {0};
    const ZoidDataEntry *z;
    int i;
    if (zi < 0 || zi >= 300 || !Tea_zoiddat[zi].file[0])
        return 0;
    z = &Tea_zoiddat[zi];
    for (i = 0; i < 28; ++i)
        parts[i] = -1;
    for (i = 0; i < 10; ++i) {
        int part = z->default_parts[i];
        int mount = z->default_parts[i + 10];
        if (part <= 0 || part >= 451 || mount < 0 || mount >= 28)
            continue;
        if (i == 8 || i == 9) {
            if (z->point_flags[i] == 1)
                option = (short)part;
            continue;
        }
        parts[i] = (short)part;
        int color = Tea_partsdat[part].color;
        colors[mount] = (signed char)(color ? color : z->part_colors[i]);
    }
    if (z->point_flags[10] == 1)
        option = 0x115;
    if (z->point_flags[11] == 1)
        option = 0x18e;
    return port_portrait_hash_values(zi, z->default_color, parts, colors, option, sub);
}

unsigned long long port_catalog_portrait_hash(int type)
{
    if (auto visual = port_variant_visual_key(type)) return visual;
    const unsigned long long hash = port_portrait_hash_default(type);
    // Version the catalog render without replacing existing portraits.
    return hash ? (hash ^ 0x9750b37b6f1ace28ULL) * 1099511628211ULL : 0;
}

extern void sWeaponPosePortrait(ZoidState *zoid);

static void mount_catalog_portrait(ZoidState *zoid, int type)
{
    const ZoidDataEntry &data = Tea_zoiddat[type];
    for (int point = 0; point < 8; ++point) {
        const int part = data.default_parts[point];
        const int slot = data.default_parts[point + 10];
        if (part <= 0 || part >= 450 || slot < 0 || slot >= 28)
            continue;
        sWeaponMount(part, zoid, slot, point);
        const int color = Tea_partsdat[part].color;
        zdWeaponColor(zoid, slot, color ? color : data.part_colors[point]);
    }
    int option = 0;
    for (int point = 8; point < 10; ++point) {
        const int part = data.default_parts[point];
        const int slot = data.default_parts[point + 10];
        if (data.point_flags[point] == 1 && part > 0 && part < 450 && slot >= 0 && slot < 28)
            option = part;
    }
    if (data.point_flags[10] == 1)
        option = 0x115;
    if (data.point_flags[11] == 1)
        option = 0x18e;
    if (option)
        zdLoadOption(zoid, option);
    sMakeMatrix(zoid->joint);
    sWeaponPosePortrait(zoid);
}

#endif
#ifdef ZOIDS_PORT64
static MenuArchive *portrait_precache_lighting;
static unsigned long long portrait_precache_hash;
static int portrait_precache_owner;
static bool portrait_precache_face;

void garage_capture_portrait(MenuArchive *back, int slot, int owner, bool face, unsigned long long hash)
{
    ZoidState *temp = zoid_rt_at(slot);
    HSD_SetZSortMode(1, 1);
    if (!HSD_CObjSetCurrent(back->cobj)) {
        HSD_SetZSortMode(0, 0);
        return;
    }
    HSD_LObjSetCurrentAll(back->lobj);
    HSD_LObjSetupInit(back->cobj);
    port_garage_portrait_bounds_begin(temp->joint, owner >= 0);
    port_gx_portrait_precache_begin();
    jobjDispAll(temp->joint);
    sWeaponDispZoid(temp);
    HSD_CObjEndCurrent();
    port_gx_portrait_precache_end();
    port_garage_portrait_bounds_end();
    if (owner >= 0) port_paint_set_instance_ex(slot, zoid_rt_name(slot), owner, 1.f);
    const int previous_id = port_vs_capture_id;
    if (previous_id < 0) port_vs_capture_id = zoid_rt_type(slot);
    if (face)
        port_garage_face_draw(back->cobj, back->lobj, temp->joint, temp, hash);
    else
        port_garage_portrait_precache_draw(back->cobj, back->lobj, temp->joint, temp, hash);
    port_vs_capture_id = previous_id;
    if (owner >= 0) port_paint_clear_instance();
    HSD_SetZSortMode(0, 0);
}

static void port_draw_precache_portrait(void)
{
    garage_capture_portrait(portrait_precache_lighting, 15, portrait_precache_owner,
                            portrait_precache_face, portrait_precache_hash);
}

extern void port_vs3_loading_frame(void (*capture)(void));
extern void sWeaponAnimAll(void);
extern void sWeaponMoveAll(void);

void mount_owned_portrait(ZoidState *zoid, const GameSaveRecord &save, int slot)
{
    const int type = save.owned_zoids[slot];
    for (int point = 0; point < 10; ++point) {
        const int part = save.zoid_parts[slot][point];
        const int mount = ttl_GetMountNo(type, point);
        if (part <= 0 || part >= 450 || mount < 0 || mount >= 28)
            continue;
        sWeaponMount(part, zoid, mount, point);
        zdWeaponColor(zoid, mount, save.part_colors[slot][mount]);
    }
    const int option = save.zoid_field_119E[slot];
    if (option > 0 && option < 450)
        zdLoadOption(zoid, option);
    sMakeMatrix(zoid->joint);
    sWeaponPosePortrait(zoid);
}

// Share Farm's lighting and render one missing view per frame. Never present
// a loading frame while the workshop changes a paint rule.
static int pending_view = -1;
static unsigned retries;
void port_queue_painted_portraits(void)
{
    pending_view = 0;
    retries = 0;
}

void port_refresh_painted_portraits(MenuArchive *back, const GameSaveRecord *save)
{
    if (pending_view < 0 || !back) return;
    auto *temp = zoid_rt_at(15);
    if (temp->joint) return;
    while (pending_view < save->owned_zoid_count * 2 && pending_view < 60) {
        const int slot = pending_view / 2;
        const bool face = pending_view % 2 == 0;
        const auto hash = face ? port_face_portrait_hash(save, slot) : port_portrait_hash_slot(save, slot);
        if (!hash || port_portrait_cache_exists(hash) || retries >= 5) {
            ++pending_view;
            retries = 0;
            continue;
        }
        const auto saved = GameZoid[15];
        const int loading = dspLoadF;
        dspLoadF = 0;
        ZoidInitC(temp, save->owned_zoids[slot], save->zoid_color[slot]);
        if (temp->joint) {
            mount_owned_portrait(temp, *save, slot);
            HSD_StartRender(0);
            garage_capture_portrait(back, 15, port_paint_hangar_owner(save, slot), face, hash);
            HSD_EndRender();
            ZoidWeaponPurge(temp);
            ZoidPurge(temp);
        }
        GameZoid[15] = saved;
        dspLoadF = loading;
        ++retries;
        return;
    }
    pending_view = -1;
}

static void precache_portraits(const GameSaveRecord *save, bool faces_only,
                               int boot_offset = 0, int boot_total = 0, bool variants = false)
{
    const char *log = getenv("ZOIDS_GARAGE_FX_LOG");
    const bool verbose = log && log[0] == '1' && !log[1];
    int cached = 0, written = 0, failed = 0;
    ZoidState *temp = zoid_rt_at(15);
    const GameZoidEntry saved = GameZoid[15];
    if (temp->joint)
        return;

    const s32 previous_loading = dspLoadF;
    const int count = save ? (save->owned_zoid_count < 30 ? save->owned_zoid_count : 30) : 300;
    for (int slot = 0; slot < count; ++slot) {
        const int zi = save ? save->owned_zoids[slot] : slot;
        if (zi < 0 || zi >= 300 || !Tea_zoiddat[zi].file[0])
            continue;
        if (variants && !port_vs_mesh(zi)) continue;
        if (boot_total) port_boot_progress(PORT_BOOT_PORTRAITS, boot_offset++, boot_total);
        // Assigned models use the network build and paint captured by squad_capture_faces.
        if (faces_only && squad_model_owner(zi) >= 0) continue;
        const unsigned long long views[] = {
            variants ? port_vs_appearance(zi) : save ? port_portrait_hash_slot(save, slot) : port_catalog_portrait_hash(zi),
            save ? port_face_portrait_hash(save, slot) : 0
        };
        const int first_view = faces_only ? 1 : 0;
        if (!views[first_view]) continue;
        if (port_portrait_cache_exists(views[first_view]) &&
            (faces_only || !views[1] || port_portrait_cache_exists(views[1]))) {
            ++cached;
            continue;
        }
        if (!portrait_precache_lighting) {
            if (save && dspLoadF == 0)
                dspLoadF = 1;
            portrait_precache_lighting = (MenuArchive *)LoadArc2("menu/garage/ngarage.dat");
            if (!portrait_precache_lighting || !portrait_precache_lighting->cobj ||
                !portrait_precache_lighting->lobj) {
                ++failed;
                break;
            }
        }
        // Load outside the render pass: DVD reads can animate the loading screen.
        ZoidInitC(temp, variants ? port_vs_base_id(zi) : zi, save ? save->zoid_color[slot] : Tea_zoiddat[zi].default_color);
        if (temp->joint) {
            if (save)
                mount_owned_portrait(temp, *save, slot);
            else
                mount_catalog_portrait(temp, zi);
        }
        // Both views share one load, pose and equipment setup.
        for (int view = first_view; view < 2; ++view) {
            const auto hash = views[view];
            if (!hash || port_portrait_cache_exists(hash)) continue;
            portrait_precache_owner = save ? port_paint_hangar_owner(save, slot) : -1;
            portrait_precache_face = view == 1;
            portrait_precache_hash = hash;
            port_vs_capture_id = port_vs_mesh(zi) ? zi : -1;
            for (int attempt = 0; temp->joint && attempt < 24 && !port_portrait_cache_exists(hash); ++attempt)
                port_vs3_loading_frame(port_draw_precache_portrait);
            port_vs_capture_id = -1;
            const bool ok = port_portrait_cache_exists(hash);
            if (variants) printf("mods: portrait %d %016llx ok=%d\n", zi, hash, ok);
            if (ok) ++written;
            else ++failed;
            if (verbose)
                printf("portrait-precache: %s id=%d slot=%d hash=%016llx name=%.52s ok=%d\n",
                       view ? "face" : save ? "owned" : "catalog", zi, slot, hash, Tea_zoiddat[zi].name, ok);
        }
        ZoidPurge(temp);
    }
    GameZoid[15] = saved;
    if (portrait_precache_lighting)
        PurgeArc2(portrait_precache_lighting);
    portrait_precache_lighting = 0;
    dspLoadF = previous_loading;
    printf("portrait-precache: %s finished cached=%d written=%d failed=%d\n",
           save ? "load" : "boot", cached, written, failed);
}

void port_vs_precache(void)
{
    if (port_vs_variant_id(0) >= 0) precache_portraits(nullptr, false, 0, 0, true);
}

void port_precache_portraits(const GameSaveRecord *save)
{
    precache_portraits(save, false);
}

void port_precache_farm_faces(const GameSaveRecord *save)
{
    precache_portraits(save, true);
}

extern int port_read_scene_save(int campaign, int battle, int slot, GameSaveRecord *result);

void port_boot_portrait_precache(void)
{
    // Snapshot valid local inventories without mounting the card or changing the active save.
    GameSaveRecord records[12]; // four slots each for VS III story, BL story and Battle
    int catalog = 0;
    for (int zi = 0; zi < 300; ++zi)
        if (Tea_zoiddat[zi].file[0]) ++catalog;
    int count = 0, total = catalog;
    for (int group = 0; group < 3; ++group) {
        for (int slot = 0; slot < 4; ++slot) {
            GameSaveRecord &save = records[count];
            if (port_read_scene_save(group == 1, group == 2, slot, &save) &&
                save.owned_zoid_count > 0 && save.owned_zoid_count <= 30) {
                total += save.owned_zoid_count;
                ++count;
            }
        }
    }
    port_boot_progress(PORT_BOOT_PORTRAITS, 0, total);
    port_vs3_loading_frame(0);
    precache_portraits(0, false, 0, total);
    int offset = catalog;
    for (int i = 0; i < count; ++i) {
        precache_portraits(&records[i], false, offset, total);
        offset += records[i].owned_zoid_count;
    }
    port_boot_progress(PORT_BOOT_PORTRAITS, total, total);
    port_vs3_loading_frame(0);
}

#endif

}
