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
#define IveSave (zoids_campaign_native_records())
#endif

extern char *getenv(const char *name);
extern void menu_sDispBattleFarmWeapon(void);
extern void HSD_CObjSetInterest(HSD_CObj *cobj, f32 *interest);
f32 rPadX(void);
extern f32 lookCam[3];
#ifdef ZOIDS_PORT64
u32 PSMTXInverse(f32 src[3][4], f32 dst[3][4]);
#endif
#define ZOIDS_TTL_MAIN_GARAGE_WORLD_IMPLEMENTATION
#include "ttl_main_garage_world_internal.h"
#ifdef ZOIDS_PORT64
int g_garage_scene;
const void *g_garage_archive;
unsigned g_garage_asset_epoch;
extern "C" int port_garage_scene_active(void) { return g_garage_scene; }
extern "C" int port_config_garage_fx(void);
static bool garage_effects_enabled(void) { return port_config_garage_fx() != 0; }

PortGarageView garage_read_view(HSD_CObj *cobj)
{
    PortGarageView v = {};
    int i, j, finite = 1;
    v.active = 1;
    GXGetProjectionv(v.projection);
    GXGetViewportv(v.viewport);
    v.widen = port_gx_garage_widen();
    port_garage_read_cached_view(cobj, v.view);
    for (i = 0; i < 7; i++)
        finite &= __builtin_isfinite(v.projection[i]);
    for (i = 0; i < 6; i++)
        finite &= __builtin_isfinite(v.viewport[i]);
    finite &= __builtin_isfinite(v.widen);
    for (i = 0; i < 3; i++)
        for (j = 0; j < 4; j++)
            finite &= __builtin_isfinite(v.view[i][j]);
    if (finite && v.projection[0] == 0.0f && v.projection[1] != 0.0f &&
        v.projection[3] != 0.0f && v.viewport[2] > 0.0f &&
        v.viewport[3] > 0.0f && v.viewport[5] > v.viewport[4] &&
        v.widen >= 1.0f && PSMTXInverse(v.view, v.inv_view))
        v.valid = 1;
    return v;
}

int garage_same_view(const PortGarageView *a, const PortGarageView *b)
{
    int i, j;
    if (!a->valid || !b->valid)
        return 0;
    for (i = 0; i < 7; i++)
        if (!__builtin_isfinite(a->projection[i]) ||
            !__builtin_isfinite(b->projection[i]) ||
            __builtin_fabsf(a->projection[i] - b->projection[i]) > 1e-5f)
            return 0;
    for (i = 0; i < 6; i++)
        if (!__builtin_isfinite(a->viewport[i]) ||
            !__builtin_isfinite(b->viewport[i]) ||
            __builtin_fabsf(a->viewport[i] - b->viewport[i]) > 1e-5f)
            return 0;
    if (__builtin_fabsf(a->widen - b->widen) > 1e-5f)
        return 0;
    for (i = 0; i < 3; i++)
        for (j = 0; j < 4; j++)
            if (__builtin_fabsf(a->view[i][j] - b->view[i][j]) > 1e-5f)
                return 0;
    return 1;
}

void garage_log_view_diff(int stage, const PortGarageView *a,
                                 const PortGarageView *b)
{
    static const char *const stage_name[] = {
        "farm.back", "farm.zoid", "farm.weapon", "farm.flush",
        "farm.portrait", "farm.restore", "setting.back", "setting.zoid",
        "setting.weapon", "setting.flush", "setting.portrait",
        "setting.restore"
    };
    static unsigned mismatch_count[12];
    if (stage < 0 || stage >= 12)
        return;
    unsigned count = ++mismatch_count[stage];
    const char *log = getenv("ZOIDS_GARAGE_FX_LOG");
    if (!log || log[0] != '1' || log[1] || count % 60u != 1u)
        return;
    printf("garage-view-diff: occurrence=%u stage=%s active=%d/%d valid=%d/%d depth_valid=%d/%d\n",
           count, stage_name[stage], a->active, b->active,
           a->valid, b->valid, a->depth_valid, b->depth_valid);
    for (int i = 0; i < 7; ++i)
        if (!__builtin_isfinite(a->projection[i]) || !__builtin_isfinite(b->projection[i]) ||
            __builtin_fabsf(a->projection[i] - b->projection[i]) > 1e-5f)
            printf("garage-view-diff: stage=%s projection[%d]=%.9g/%.9g\n",
                   stage_name[stage], i, a->projection[i], b->projection[i]);
    for (int i = 0; i < 6; ++i)
        if (!__builtin_isfinite(a->viewport[i]) || !__builtin_isfinite(b->viewport[i]) ||
            __builtin_fabsf(a->viewport[i] - b->viewport[i]) > 1e-5f)
            printf("garage-view-diff: stage=%s viewport[%d]=%.9g/%.9g\n",
                   stage_name[stage], i, a->viewport[i], b->viewport[i]);
    if (!__builtin_isfinite(a->widen) || !__builtin_isfinite(b->widen) ||
        __builtin_fabsf(a->widen - b->widen) > 1e-5f)
        printf("garage-view-diff: stage=%s widen=%.9g/%.9g\n", stage_name[stage], a->widen, b->widen);
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 4; ++j)
            if (!__builtin_isfinite(a->view[i][j]) || !__builtin_isfinite(b->view[i][j]) ||
                __builtin_fabsf(a->view[i][j] - b->view[i][j]) > 1e-5f)
                printf("garage-view-diff: stage=%s view[%d][%d]=%.9g/%.9g\n",
                       stage_name[stage], i, j, a->view[i][j], b->view[i][j]);
}

int garage_view_matches(HSD_CObj *cobj, const PortGarageView *view)
{
    PortGarageView current = garage_read_view(cobj);
    return garage_same_view(view, &current);
}

int garage_view_matches_logged(HSD_CObj *cobj, const PortGarageView *view,
                                     int stage)
{
    PortGarageView current = garage_read_view(cobj);
    if (garage_same_view(view, &current))
        return 1;
    garage_log_view_diff(stage, view, &current);
    return 0;
}

#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
extern "C" void port_garage_csm_draw(void *camera, void *lights, void *zoid_root,
                                      const PortGarageView *view, const float floor_xyz[3],
                                      float yaw);
void garage_shadow_after_world(MenuArchive *back, const PortGarageView &v)
{
    if (!garage_effects_enabled()) return;
    enum { GATE_VIEW, GATE_BACK_JOINTS, GATE_SAVE, GATE_ZOID, GATE_ANCHOR,
           GATE_STATE, GATE_COUNT };
    static const char *const gate_names[GATE_COUNT] = {
        "view", "back/joints[1]", "save_field", "zoid_joint", "anchor", "state"
    };
    static unsigned calls, rejected[GATE_COUNT];
    static int log_initialized, log_enabled;
    if (!log_initialized) {
        const char *value = getenv("ZOIDS_GARAGE_FX_LOG");
        log_enabled = value && value[0] == '1' && value[1] == '\0';
        log_initialized = 1;
    }
    if (log_enabled)
        ++calls;
#define GARAGE_SHADOW_GATE_REJECT(reason_) do { \
        if (log_enabled) { \
            ++rejected[(reason_)]; \
            if ((calls % 60u) == 0u) { \
                printf("garage-shadow-gate: calls=%u reject=%s:%u\n", \
                       calls, gate_names[(reason_)], rejected[(reason_)]); \
                for (unsigned gi = 0; gi < GATE_COUNT; ++gi) rejected[gi] = 0; \
            } \
        } \
    } while (0)
    HSD_JObj *anchor;
    f32 floor[3];
    f32 yaw;

    if (!v.valid) { GARAGE_SHADOW_GATE_REJECT(GATE_VIEW); return; }
    if (!back || !back->joints[1]) { GARAGE_SHADOW_GATE_REJECT(GATE_BACK_JOINTS); return; }
    if (IveSave[0].field_15F4 == -1) { GARAGE_SHADOW_GATE_REJECT(GATE_SAVE); return; }
    if (!Zoid[0].joint) { GARAGE_SHADOW_GATE_REJECT(GATE_ZOID); return; }
    anchor = GetChild(back->joints[1], 0, 2, -1, -1, -1);
    if (!anchor) { GARAGE_SHADOW_GATE_REJECT(GATE_ANCHOR); return; }
    /* menu_sDispBattleFarmBack applies rPadX() as Y rotation to this node.
       JObj rotations are radians; this is the live scene value, not menuzoidry. */
    HSD_JObj *garage_rot = GetChild(back->joints[1], 0, -1, -1, -1, -1);
    if (!garage_rot || GameMode.game_type == 8) return;
    yaw = TTL_JOBJ_ROT_Y(garage_rot);
    /* The background anchor is at the world origin in this archive. Use the
       live Zoid root so both the CSM frustum and receiver follow the caster. */
    floor[0] = Zoid[0].joint->matrix[0][3];
    floor[1] = Zoid[0].joint->matrix[1][3];
    floor[2] = Zoid[0].joint->matrix[2][3];
    if (menubackanm[0].state == 2) { GARAGE_SHADOW_GATE_REJECT(GATE_STATE); return; }
    port_garage_csm_draw(back->cobj, back->lobj, Zoid[0].joint, &v, floor, yaw);
    if (log_enabled && calls % 60u == 0u) {
        printf("garage-shadow-gate: calls=%u reject=none:0\n", calls);
        for (unsigned gi = 0; gi < GATE_COUNT; ++gi) rejected[gi] = 0;
    }
#undef GARAGE_SHADOW_GATE_REJECT
}
#endif
#ifdef ZOIDS_PORT64
extern "C" void port_gfx_env_publish(unsigned generation);
extern "C" void port_env_draw_garage(void *camera, void *lights, void *root0,
                                     void *root1, const float probe_xyz[3],
                                     unsigned asset_epoch, int moving, int pose_key);
void garage_probe_after_world(MenuArchive *back)
{
    if (!garage_effects_enabled()) return;
    static float previous_key[3];
    static unsigned previous_epoch;
    static unsigned static_frames;
    static unsigned last_log_frame;
    static int previous_pose;
    static int have_previous;
    HSD_JObj *anchor;
    float probe[3], key[3];
    unsigned frame;
    int changed = 0, moving, i;

    if (!back || !back->joints[0] || !back->joints[1] || !back->lobj) {
        port_gfx_env_publish(0);
        return;
    }
    anchor = GetChild(back->joints[1], 0, 2, -1, -1, -1);
    if (!anchor) {
        port_gfx_env_publish(0);
        return;
    }
    probe[0] = anchor->matrix[0][3];
    probe[1] = anchor->matrix[1][3] + 3.0f;
    probe[2] = anchor->matrix[2][3];
    for (i = 0; i < 3; ++i) {
        if (!__builtin_isfinite(probe[i])) {
            port_gfx_env_publish(0);
            return;
        }
        key[i] = __builtin_floorf(probe[i] * 4.0f + 0.5f) * 0.25f;
    }
    moving = menubackanm[0].state == 2;
    changed = !have_previous || previous_epoch != g_garage_asset_epoch ||
              previous_pose != menubackanm[0].cur;
    for (i = 0; i < 3; ++i)
        changed |= !have_previous || key[i] != previous_key[i];
    if (changed) {
        static_frames = 0;
        moving = 1;
    } else if (!moving && static_frames < 60u) {
        ++static_frames;
    }
    for (i = 0; i < 3; ++i)
        previous_key[i] = key[i];
    previous_epoch = g_garage_asset_epoch;
    previous_pose = menubackanm[0].cur;
    have_previous = 1;
    if (static_frames < 60u)
        moving = 1;

    frame = VIGetRetraceCount();
    if (getenv("ZOIDS_GARAGE_FX_LOG") &&
        (unsigned)(frame - last_log_frame) >= 60u) {
        printf("garage probe=(%.2f,%.2f,%.2f) pose_key=%d moving=%d asset_epoch=%u\n",
               probe[0], probe[1], probe[2], menubackanm[0].cur, moving,
               g_garage_asset_epoch);
        last_log_frame = frame;
    }
    port_env_draw_garage(back->cobj, back->lobj, back->joints[0],
                         back->joints[1], probe, g_garage_asset_epoch,
                         moving, menubackanm[0].cur);
}
#endif
#ifdef ZOIDS_PORT64
f32 farm_back_pad_cached;
int farm_back_pad_cached_valid;
#endif
bool garage_should_begin(void)
{
    // Tag the base 3D pass even without optional shadows and reflections.
    return PORT_IS_VS3 && menu_back1p && menu_back1p == g_garage_archive;
}
void menu_sDispBattleFarmCameraPrepare_vs3(void)
{
    MenuArchive *back = (MenuArchive *)menu_back1p;
    if (!back || !back->cobj)
        return;
    /* Consume stick input once before taking the FX camera reference. The
       backdrop uses this cached yaw later, without advancing lookCamY again. */
    farm_back_pad_cached = rPadX();
    farm_back_pad_cached_valid = 1;
    eyeCamPos();
    lookCam[0] = menubackintpos[0];
    lookCam[1] = menubackintpos[1] + lookCamY;
    lookCam[2] = menubackintpos[2];
    HSD_CObjSetInterest(back->cobj, lookCam);
    if (HSD_CObjSetCurrent(back->cobj)) {
        HSD_LObjSetCurrentAll(back->lobj);
        HSD_LObjSetupInit(back->cobj);
    }
}

// The menu camera starts after this boundary and may use another projection.
void garage_draw_menu_world(bool draw_weapon, bool weapon_before_zoid = false,
                                   void (*preview)(ZoidState *) = 0, ZoidState *temp = 0)
{
    auto *back = static_cast<MenuArchive *>(menu_back1p);
    GarageSceneScope garage(garage_should_begin());
    PortGarageView view = {};
    if (PORT_IS_VS3 && GameMode.game_type != 8 && back == g_garage_archive)
        menu_sDispBattleFarmCameraPrepare_vs3();
    if (g_garage_scene) {
        port_gx_set_garage_world(1);
        view = garage_read_view(back->cobj);
    } else if (preview) {
        port_gx_set_garage_world(1);
    }
    menu_sDispBattleFarmBack();
    if (preview) {
        preview(temp);
    } else {
        if (draw_weapon && weapon_before_zoid)
            menu_sDispBattleFarmWeapon();
        menu_sDispBattleFarmZoid();
        if (draw_weapon && !weapon_before_zoid)
            menu_sDispBattleFarmWeapon();
    }
    HSD_CObjEndCurrent();
    if (!view.active) {
        if (preview) port_gx_set_garage_world(0);
        return;
    }
    port_gx_flush();
    if (!garage_view_matches(back->cobj, &view))
        view.valid = 0;
    port_gfx_publish_garage(&view);
    port_gx_set_garage_world(0);
    garage.end();
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    garage_shadow_after_world(back, view);
#endif
    garage_probe_after_world(back);
}
#endif
}
