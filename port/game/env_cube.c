/* Re-submit the live stage from a local reflection probe, not the main camera. */
#include "cobj.h"
#include "joint.h"
#include "jobj.h"
#include "lobj.h"
#include "fog.h"
#include "ground_collision.h"
#include "state.h"
#include "../include/port_host.h"
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
#include "../include/port_debug_menu_bridge.h"
#endif

extern s32 nowStage;
extern void grd_rt_disp_csm_casters(void);

/* Vulkan cube coordinates: right = up x forward. GX LookAt uses the opposite
   X axis, so the env GX tag flips clip X and replay reverses front winding. */
const PortEnvBasis port_env_basis[PORT_ENV_FACES] = {
    {{ 1, 0, 0}, {0, 1, 0}, { 0, 0,-1}},
    {{-1, 0, 0}, {0, 1, 0}, { 0, 0, 1}},
    {{ 0, 1, 0}, {0, 0,-1}, { 1, 0, 0}},
    {{ 0,-1, 0}, {0, 0, 1}, { 1, 0, 0}},
    {{ 0, 0, 1}, {0, 1, 0}, { 1, 0, 0}},
    {{ 0, 0,-1}, {0, 1, 0}, {-1, 0, 0}},
};

static HSD_CObj *probe_camera;
static Vec3 last_eye;
static int valid, stage, sky_preset, next_face;
static unsigned generation;

static void draw_environment(void *camera, void *sky_model, void *lights, void *fog, int single,
                             HSD_JObj *scenery, HSD_JObj *terrain)
{
    if (!single || !port_gfx_env_enabled()) {
        valid = 0;
        return;
    }
    HSD_CObj *main_camera = camera;
    HSD_JObj *sky = sky_model;
    float far_z = HSD_CObjGetFar(main_camera);
    if (!(far_z > 1.0f)) {
        valid = 0;
        return;
    }
    if (!probe_camera) {
        probe_camera = HSD_CObjAlloc();
        if (!probe_camera) return;
        HSD_CObjSetFlags(probe_camera, COBJ_USE_UP_VECTOR);
        HSD_CObjSetProjectionType(probe_camera, PROJ_PERSPECTIVE);
        HSD_CObjSetFov(probe_camera, 90.0f);
        HSD_CObjSetAspect(probe_camera, 1.0f);
        HSD_CObjSetNear(probe_camera, 1.0f);
        HSD_CObjSetViewportfx4(probe_camera, 0, 256, 0, 256);
        HSD_CObjSetScissorx4(probe_camera, 0, 256, 0, 256);
    }
    HSD_CObjSetFar(probe_camera, far_z < 14000.0f ? far_z : 14000.0f);
    Vec3 eye, interest;
    HSD_CObjGetEyePosition(main_camera, &eye);
    HSD_CObjGetInterest(main_camera, &interest);
    /* Use the collision floor nearest the camera interest. The interest Y
       itself is the same approximation used by rain if there is no floor. */
    u16 floor_poly = GROUND_POLYGON_NONE;
    /* Ending archives have no collision world. Capture just above the road. */
    const int scene_id = scenery ? PORT_STAGE_CREDITS : nowStage;
    const float floor_y = scenery ? eye.y : sColPosY(&interest, &floor_poly);
    const Vec3 probe = {interest.x, scenery ? floor_y + 1.0f :
                        (floor_poly == GROUND_POLYGON_NONE ? interest.y : floor_y) + 10.0f,
                        interest.z};
    const float dx = eye.x - last_eye.x, dy = eye.y - last_eye.y, dz = eye.z - last_eye.z;
    int preset = -1;
    static int last_zi_mode;
    int zi_mode = 0;
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    PortDbgSkyFrame frame = {0};
    if (port_dbg_menu_read_sky_frame(&frame) && frame.active) {
        sky = 0;
        preset = frame.resolved_preset;
        zi_mode = (int)frame.ubo.zi[3];
    }
#endif
    const int requested = port_gfx_env_take_refresh_request();
    const int refresh = !valid || stage != scene_id || sky_preset != preset ||
                        zi_mode != last_zi_mode ||
                        dx * dx + dy * dy + dz * dz > 10000.0f || requested;
    last_zi_mode = zi_mode;
    if (refresh) {
        if (!++generation) ++generation; /* zero means no capture */
        next_face = 0;
    }
    valid = 0;
    HSD_CObj *saved = HSD_CObjGetCurrent();
    const int end = refresh ? PORT_ENV_FACES : next_face + 1;
    for (int face = next_face; face < end; ++face) {
        const PortEnvBasis *basis = &port_env_basis[face];
        const Vec3 target = {probe.x + basis->fwd[0], probe.y + basis->fwd[1], probe.z + basis->fwd[2]};
        const Vec3 up = {basis->up[0], basis->up[1], basis->up[2]};
        HSD_CObjSetInterest(probe_camera, &target);
        HSD_CObjSetEyePosition(probe_camera, &probe);
        HSD_CObjSetUpVector(probe_camera, &up);
        if (!HSD_CObjSetCurrent(probe_camera))
            goto restore;
        port_gx_env_set(face);
        HSD_LObjSetCurrentAll(lights);
        HSD_LObjSetupInit(probe_camera);
        if (sky) {
            const Vec3 translation = sky->translation;
            sky->translation = probe;
            HSD_JObjSetMtxDirtySub(sky);
            HSD_JObjDispAll(sky, 0, HSD_TRSP_ALL, 0);
            HSD_CObjEndCurrent(); /* flush sky, including blended meshes, before stage */
            sky->translation = translation;
            HSD_JObjSetMtxDirtySub(sky);
        }
        HSD_FogSet(fog);
        if (scenery) {
            unsigned previous = port_gx_exchange_kind(PORT_GFX_KIND_STAGE);
            HSD_JObjDispAll(scenery, 0, HSD_TRSP_OPA, 0);
            HSD_FogSet(0);
            if (terrain) HSD_JObjDispAll(terrain, 0, HSD_TRSP_OPA, 0);
            port_gx_set_kind(previous);
        } else {
            grd_rt_disp_csm_casters();
        }
        HSD_CObjEndCurrent();
        HSD_FogSet(0);
        port_gx_env_set(-1);
    }
    port_gfx_env_publish(generation);
    valid = 1;
    next_face = end % PORT_ENV_FACES;
    last_eye = eye;
    stage = scene_id;
    sky_preset = preset;
restore:
    HSD_CObjSetCurrent(saved ? saved : main_camera);
    HSD_LObjSetupInit(main_camera);
    HSD_StateInvalidate(-1);
}

void port_env_draw(void *camera, void *sky_model, void *lights, void *fog, int single)
{
    draw_environment(camera, sky_model, lights, fog, single, 0, 0);
}

void port_env_draw_credits(void *camera, void *lights, void *fog, void *scenery, void *terrain)
{
    if (camera && scenery)
        draw_environment(camera, 0, lights, fog, 1, scenery, terrain);
}

extern unsigned port_gx_exchange_kind(unsigned kind);

void port_env_draw_garage(void *camera, void *lights, void *root0, void *root1,
                          const float probe_xyz[3], unsigned asset_epoch,
                          int moving, int pose_key)
{
    static HSD_CObj *garage_camera;
    static int garage_valid;
    static unsigned last_asset, garage_seq;
    static int last_pose;
    static float last_probe[3];
    HSD_CObj *saved = HSD_CObjGetCurrent();
    int refresh_requested;
    int refresh;
    int restore_ok;
    int previous_kind = PORT_GFX_KIND_STAGE;
    int kind_changed = 0;

    if (!port_gfx_env_enabled() || !camera || saved != camera || !lights ||
        !root0 || !root1 || !probe_xyz || !asset_epoch || moving) {
        garage_valid = 0;
        port_gfx_env_publish(0);
        return;
    }
    refresh_requested = port_gfx_env_take_refresh_request();
    refresh = !garage_valid || last_asset != asset_epoch || last_pose != pose_key ||
              last_probe[0] != probe_xyz[0] || last_probe[1] != probe_xyz[1] ||
              last_probe[2] != probe_xyz[2] || refresh_requested;
    if (!refresh) {
        port_gfx_env_publish(0x80000000u | garage_seq);
        return;
    }

    garage_valid = 0;
    if (!garage_camera) {
        garage_camera = HSD_CObjAlloc();
        if (!garage_camera)
            goto garage_restore;
        HSD_CObjSetFlags(garage_camera, COBJ_USE_UP_VECTOR);
        HSD_CObjSetProjectionType(garage_camera, PROJ_PERSPECTIVE);
        HSD_CObjSetFov(garage_camera, 90.0f);
        HSD_CObjSetAspect(garage_camera, 1.0f);
        HSD_CObjSetViewportfx4(garage_camera, 0, 256, 0, 256);
        HSD_CObjSetScissorx4(garage_camera, 0, 256, 0, 256);
    }
    HSD_CObjSetNear(garage_camera, 0.2f);
    HSD_CObjSetFar(garage_camera, 128.0f);
    for (int face = 0; face < PORT_ENV_FACES; ++face) {
        const PortEnvBasis *basis = &port_env_basis[face];
        const Vec3 probe = {probe_xyz[0], probe_xyz[1], probe_xyz[2]};
        const Vec3 target = {probe.x + basis->fwd[0], probe.y + basis->fwd[1],
                             probe.z + basis->fwd[2]};
        const Vec3 up = {basis->up[0], basis->up[1], basis->up[2]};
        HSD_CObjSetInterest(garage_camera, &target);
        HSD_CObjSetEyePosition(garage_camera, &probe);
        HSD_CObjSetUpVector(garage_camera, &up);
        if (!HSD_CObjSetCurrent(garage_camera))
            goto garage_restore;
        port_gx_env_set(face);
        HSD_LObjSetCurrentAll(lights);
        HSD_LObjSetupInit(garage_camera);
        if (!kind_changed) {
            previous_kind = (int)port_gx_exchange_kind(PORT_GFX_KIND_STAGE);
            kind_changed = 1;
        }
        HSD_JObjDispAll(root0, 0, HSD_TRSP_OPA, 0);
        HSD_JObjDispAll(root1, 0, HSD_TRSP_OPA, 0);
        HSD_CObjEndCurrent();
        port_gx_env_set(-1);
        (void)port_gx_exchange_kind((unsigned)previous_kind);
        kind_changed = 0;
    }
    garage_valid = 1;
    last_asset = asset_epoch;
    last_pose = pose_key;
    last_probe[0] = probe_xyz[0];
    last_probe[1] = probe_xyz[1];
    last_probe[2] = probe_xyz[2];
    garage_seq = (garage_seq + 1u) & 0x7fffffffu;
    if (!garage_seq)
        garage_seq = 1;

garage_restore:
    if (kind_changed)
        (void)port_gx_exchange_kind((unsigned)previous_kind);
    port_gx_env_set(-1);
    restore_ok = HSD_CObjSetCurrent(saved);
    HSD_LObjSetCurrentAll(lights);
    if (saved)
        HSD_LObjSetupInit(saved);
    HSD_StateInvalidate(-1);
    if (!restore_ok)
        garage_valid = 0;
    port_gfx_env_publish(garage_valid ? (0x80000000u | garage_seq) : 0);
}

void port_env_battle_end(void)
{
    valid = 0;
    if (probe_camera) {
        HSD_Class *obj = (HSD_Class *)probe_camera;
        obj->class_info->release(obj);
        obj->class_info->destroy(obj);
        probe_camera = 0;
    }
    port_gfx_env_publish(0);
}
