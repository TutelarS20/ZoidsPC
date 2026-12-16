/* Game-side caster submission. Receiver shading is handled separately. */
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
#include "cobj.h"
#include "../src/mod/variant_mesh.h"
extern int port_vs_capture_id;
#include "lobj.h"
#include "state.h"
#include "dobj.h"
#include "../include/port_debug_menu_bridge.h"
#include "../include/port_host.h"
#include "../include/portrait_frame.h"

/* Game sources build freestanding, without the host C library headers. */
extern float sqrtf(float);
extern float tanf(float);
extern float powf(float, float);
extern float roundf(float);
extern float cosf(float);
extern float sinf(float);

extern s32 PSMTXInverse(Mtx src, Mtx dst);
extern void C_MTXOrtho(Mtx44 dst, f32 top, f32 bottom, f32 left, f32 right,
                       f32 near_z, f32 far_z);
extern void grd_rt_disp_csm_casters(void);
extern int port_battle_stage_indoor(void);
extern void zoid_rt_disp_csm_casters(const float clip[4][4]);

static HSD_CObj *light_camera;
static unsigned generation, tick, mode_epoch;
extern char *getenv(const char *);
extern void OSReport(const char *, ...);
extern int printf(const char *, ...);
extern void port_gx_flush(void);
static HSD_DObj *caster_seen[4096], *caster_dobj;
static HSD_JObj *caster_joint;
static int caster_seen_count, caster_logging;
static int caster_verbose;
static unsigned caster_vertices;
static float caster_bounds[2][3], caster_inv_view[3][4];

static int garage_light_dir(HSD_LObj *lights, float direction[3])
{
    static unsigned calls;
    const int logging = getenv("ZOIDS_GARAGE_FX_LOG") != 0;
    const int log_this_call = logging && (++calls % 120u) == 0;
    float fallback_y = -2.0f, fallback_dir[3] = {0};
    int have_fallback = 0;
    int have_original = 0;
    float original_dir[3] = {0};
    for (HSD_LObj *l = lights; l; l = l->next) {
        Vec3 position = {0}, interest = {0};
        float normalized_y = 0.0f;
        const char *reason = "accepted";
        const int type_ok = (l->flags & LOBJ_TYPE_MASK) == LOBJ_INFINITE;
        const int diffuse = !!(l->flags & LOBJ_DIFFUSE);
        const int hidden = !!(l->flags & LOBJ_HIDDEN);
        int have_position = 0, have_interest = 0, valid_direction = 0;
        if (!diffuse)
            reason = "diffuse";
        else if (hidden)
            reason = "hidden";
        else if (!(have_position = HSD_LObjGetPosition(l, &position)))
            reason = "position";
        else if (!(have_interest = HSD_LObjGetInterest(l, &interest)))
            reason = "interest";
        else {
            float x = position.x - interest.x;
            float y = position.y - interest.y;
            float z = position.z - interest.z;
            float length_sq = x*x + y*y + z*z;
            float normalized_y = -1.0f;
            if (!__builtin_isfinite(length_sq) || !(length_sq > 1.0e-10f))
                reason = "degenerada";
            else {
                float length = sqrtf(length_sq);
                if (!__builtin_isfinite(length) || !(length > 1.0e-5f))
                    reason = "degenerada";
                else {
                    x /= length;
                    y /= length;
                    z /= length;
                    normalized_y = y;
                    valid_direction = 1;
                    if (diffuse && !hidden && y >= 0.15f &&
                        (!have_fallback || y > fallback_y)) {
                        have_fallback = 1;
                        fallback_y = y;
                        fallback_dir[0] = x;
                        fallback_dir[1] = y;
                        fallback_dir[2] = z;
                    }
                    if (y < 0.30f)
                        reason = "y<0.30";
                    else if (!type_ok)
                        reason = "type";
                    else if (!diffuse)
                        reason = "diffuse";
                    else if (hidden)
                        reason = "hidden";
                    else {
                        direction[0] = x;
                        direction[1] = y;
                        direction[2] = z;
                    }
                }
            }
            have_position = have_interest = 1;
            if (valid_direction && y >= 0.30f && type_ok && diffuse && !hidden) {
                if (!have_original) {
                    have_original = 1;
                    original_dir[0] = x;
                    original_dir[1] = y;
                    original_dir[2] = z;
                }
                if (log_this_call)
                    printf("garage-light: type=%u flags=0x%x pos=(%.6g,%.6g,%.6g) interest=(%.6g,%.6g,%.6g) dirY=%.6g motivo=aceptada\n",
                           l->flags & LOBJ_TYPE_MASK, l->flags,
                           (double)position.x, (double)position.y, (double)position.z,
                           (double)interest.x, (double)interest.y, (double)interest.z,
                           (double)normalized_y);
                continue;
            }
        }
        if (log_this_call)
            printf("garage-light: type=%u flags=0x%x pos=(%.6g,%.6g,%.6g) interest=(%.6g,%.6g,%.6g) dirY=%.6g motivo=%s\n",
                   l->flags & LOBJ_TYPE_MASK, l->flags,
                   have_position ? (double)position.x : 0.0,
                   have_position ? (double)position.y : 0.0,
                   have_position ? (double)position.z : 0.0,
                   have_interest ? (double)interest.x : 0.0,
                   have_interest ? (double)interest.y : 0.0,
                   have_interest ? (double)interest.z : 0.0,
                   (double)normalized_y, reason);
    }
    if (have_original) {
        direction[0] = original_dir[0];
        direction[1] = original_dir[1];
        direction[2] = original_dir[2];
        return 1;
    }
    if (have_fallback) {
        direction[0] = fallback_dir[0];
        direction[1] = fallback_dir[1];
        direction[2] = fallback_dir[2];
        return 1;
    }
    const float inverse_length = 1.0f / sqrtf(0.35f*0.35f + 0.80f*0.80f + 0.48f*0.48f);
    direction[0] = 0.35f * inverse_length;
    direction[1] = 0.80f * inverse_length;
    direction[2] = 0.48f * inverse_length;
    return 1;
}

/* Opt-in, first-seen diagnostics: decode the actual GX vertices, including
   rigid/shared/envelope palettes, rather than interpreting joint pivots as bounds. */
int port_csm_caster_log_active(void) { return caster_dobj != 0; }

static int caster_joint_index(HSD_JObj *j, HSD_JObj *target, int *index)
{
    for (; j; j = j->next) {
        if (j == target) return *index;
        ++*index;
        int found = caster_joint_index(j->child, target, index);
        if (found >= 0) return found;
    }
    return -1;
}

void port_csm_caster_begin(HSD_JObj *j, HSD_DObj *d)
{
    if (!caster_logging) return;
    for (int i = 0; i < caster_seen_count; ++i)
        if (caster_seen[i] == d) return;
    if (caster_seen_count == 4096) return;
    port_gx_flush();
    caster_seen[caster_seen_count++] = d;
    caster_joint = j;
    const char *log = getenv("ZOIDS_CSM_CASTER_LOG");
    caster_verbose = log && log[0] == '2';
    caster_vertices = 0;
    memset(caster_bounds, 0, sizeof caster_bounds);
    caster_dobj = d;
}

void port_csm_caster_vertex(const float p[3])
{
    if (!caster_dobj) return;
    float world[3];
    for (int a = 0; a < 3; ++a) {
        const float *m = caster_inv_view[a];
        float v = m[0]*p[0] + m[1]*p[1] + m[2]*p[2] + m[3];
        world[a] = v;
        if (!caster_vertices || v < caster_bounds[0][a]) caster_bounds[0][a] = v;
        if (!caster_vertices || v > caster_bounds[1][a]) caster_bounds[1][a] = v;
    }
    if (caster_verbose)
        OSReport("CSM vertex %u %.9g %.9g %.9g\n", caster_vertices,
                 (double)world[0], (double)world[1], (double)world[2]);
    ++caster_vertices;
}

void port_csm_caster_end(void)
{
    if (!caster_dobj) return;
    port_gx_flush();
    HSD_JObj *root = caster_joint;
    while (root->parent) root = root->parent;
    int n = 0, index = caster_joint_index(root, caster_joint, &n), di = 0;
    for (HSD_DObj *d = caster_joint->display_object; d && d != caster_dobj; d = d->next) ++di;
    HSD_MObj *m = caster_dobj->mobj;
    OSReport("CSM caster root=%p joint=%d jobj=%p flags=%08x HIDDEN=%d dobj=%d flags=%04x hidden=%d render=%08x XLU=%d alpha=%.6g vertices=%u bounds=(%.6g %.6g %.6g)..(%.6g %.6g %.6g)\n",
        root, index, caster_joint, caster_joint->flags, !!(caster_joint->flags & 16),
        di, caster_dobj->flags, !!(caster_dobj->flags & 1), m ? m->rendermode : 0,
        m ? !!(m->rendermode & (1u<<30)) : 0, m && m->mat ? (double)m->mat->alpha : -1.0,
        caster_vertices, (double)caster_bounds[0][0], (double)caster_bounds[0][1],
        (double)caster_bounds[0][2], (double)caster_bounds[1][0],
        (double)caster_bounds[1][1], (double)caster_bounds[1][2]);
    caster_dobj = 0;
}
static struct {
    unsigned valid_mask;
    float sun[3], tile_size, far_z, lambda;
    float clip[PORT_CSM_CASCADES][4][4];
    unsigned tile_tick[PORT_CSM_CASCADES];
} cache;

static void reset_cache(void)
{
    cache.valid_mask = 0;
    tick = 0;
    ++generation;
}

void port_csm_begin_frame(int battle_started)
{
    unsigned epoch = port_csm_mode_epoch();
    if (battle_started || mode_epoch != epoch)
        reset_cache();
    mode_epoch = epoch;
    port_csm_publish_frame(0);
}

static void slice_sphere(PortCsmFrame *frame, int cascade, float corner_slope_sq)
{
    float a = frame->split[cascade];
    const float b = frame->split[cascade + 1];
    /* Cover the previous slice's 10% blend band, too. */
    if (cascade > 0)
        a -= (a - frame->split[cascade - 1]) * 0.1f;
    /* The enclosing sphere is centered on the view axis. Equalize the two
       corner distances unless the far plane's circle already encloses both. */
    const float center_z = __builtin_fminf(b, (a + b) * (0.5f + 0.5f * corner_slope_sq));
    const float dz = b - center_z;
    float *sphere = frame->slice_sphere[cascade];
    for (int j = 0; j < 3; ++j)
        sphere[j] = frame->inv_view[j][3] - frame->inv_view[j][2] * center_z;
    sphere[3] = sqrtf(dz * dz + b * b * corner_slope_sq);
}

static void setup_cascade(PortCsmFrame *frame, int cascade, const Mtx view, float tile_size,
                          int stagger)
{
    /* A one-texel margin keeps those corners inside after center rounding. */
    const float *center = frame->slice_sphere[cascade];
    const float radius = center[3] * tile_size / (tile_size - 2) *
                         (stagger && cascade >= 2 ? 1.15f : 1.0f);
    const float texel = 2 * radius / tile_size;
    const float caster_reach = 300.0f;
    const float z = view[2][0] * center[0] + view[2][1] * center[1] + view[2][2] * center[2] + view[2][3];
    /* Orthographic near/far are signed distances along view -Z. They can
       straddle the fixed light origin without changing the projection. */
    const float near_z = -z - radius - caster_reach;
    const float far_z = -z + radius;
    HSD_CObjSetNear(light_camera, near_z);
    HSD_CObjSetFar(light_camera, far_z);

    /* The directional-light view is anchored to the world origin and does
       not rotate with the main camera. Snap the ortho rect in that basis. */
    const float x = view[0][0] * center[0] + view[0][1] * center[1] + view[0][2] * center[2];
    const float y = view[1][0] * center[0] + view[1][1] * center[1] + view[1][2] * center[2];
    const float sx = roundf(x / texel) * texel + view[0][3];
    const float sy = roundf(y / texel) * texel + view[1][3];
    HSD_CObjSetOrtho(light_camera, sy + radius, sy - radius, sx - radius, sx + radius);

    Mtx44 proj;
    C_MTXOrtho(proj, sy + radius, sy - radius, sx - radius, sx + radius, near_z, far_z);
    /* GX depth is [-1,0]; the recorder adds w to map it to GPU depth. */
    proj[2][3] += 1.0f;
    float (*clip)[4] = frame->world_to_light_clip[cascade];
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 4; ++c)
            clip[r][c] = proj[r][r] * view[r][c];
        clip[r][3] += proj[r][3];
    }
    clip[3][3] = 1.0f;
}

void port_csm_draw(const void *cam, const void *cobj, int main_single_camera)
{
    const unsigned epoch = port_csm_mode_epoch();
    if (epoch != mode_epoch) {
        reset_cache();
        mode_epoch = epoch;
    }
    HSD_CObj *saved = HSD_CObjGetCurrent();
    if (!main_single_camera || port_dbg_menu_get_shadow_mode() != PORT_DBG_SHADOW_CSM ||
        !saved || saved != cobj || HSD_CObjGetProjectionType(saved) != PROJ_PERSPECTIVE) {
        if (cache.valid_mask)
            reset_cache();
        return;
    }

    PortCsmFrame frame = {0};
    float fov;
    Mtx view;
    if (!camera_rt_read_basis(cam, 0, 0, 0, &fov) || !camera_rt_read_view(cam, view) ||
        !PSMTXInverse(view, frame.inv_view)) {
        if (cache.valid_mask)
            reset_cache();
        return;
    }
    camera_rt_read_gx_projection(cam, frame.gx_projection, frame.gx_viewport);
    const float widen = port_gfx_widen();
    frame.widen = widen > 1.001f ? widen : 1.0f;
    const float tan_y = tanf(fov * (3.14159265f / 360.0f));
    const float aspect = saved->projection_param.perspective.aspect * frame.widen;
    float slope_sq = tan_y * tan_y * (1.0f + aspect * aspect);
    /* Include off-center perspective terms from the actual GX frustum. */
    const float *p = frame.gx_projection;
    if (p[0] == 0 && p[1] != 0 && p[3] != 0) {
        const float x = (frame.widen + __builtin_fabsf(p[2])) / p[1];
        const float y = (1.0f + __builtin_fabsf(p[4])) / p[3];
        slope_sq = __builtin_fmaxf(slope_sq, x*x + y*y);
    }
    const float camera_far = HSD_CObjGetFar(saved);
    const float far_z = __builtin_fminf(camera_far, port_config_csm_distance());
    if (!__builtin_isfinite(slope_sq) || aspect <= 0.0f || !__builtin_isfinite(camera_far) ||
        !(far_z > 1.0f)) {
        if (cache.valid_mask)
            reset_cache();
        return;
    }

    const float lambda = port_config_csm_lambda();
    frame.split[0] = 1.0f;
    frame.split[PORT_CSM_CASCADES] = far_z;
    for (int i = 1; i < PORT_CSM_CASCADES; ++i) {
        const float t = (float)i / PORT_CSM_CASCADES;
        frame.split[i] = (1.0f - lambda) * (1.0f + (far_z - 1.0f) * t) +
                         lambda * powf(far_z, t);
    }
    float sun[3];
    int shadow_intensity = 255;
    port_dbg_menu_get_hd_shadow_params(sun, 0, &shadow_intensity, 0);
    const int indoor = port_battle_stage_indoor();
    static const float indoor_key[3] = {0.16f, 0.98f, 0.12f};
    if (indoor) memcpy(sun, indoor_key, sizeof sun);
    frame.darkness = __builtin_fmaxf(0.0f, (255.0f - shadow_intensity) / 225.0f);
    if (!light_camera) {
        light_camera = HSD_CObjAlloc();
        if (!light_camera) return;
        HSD_CObjSetFlags(light_camera, COBJ_USE_UP_VECTOR);
        HSD_CObjSetViewportfx4(light_camera, 0, 480, 0, 480);
        HSD_CObjSetScissorx4(light_camera, 0, 480, 0, 480);
    }

    const Vec3 origin = {0, 0, 0};
    /* sun points TO the visible sun, not along the incoming light rays.
       Looking from +sun toward the world makes increasing shadow depth run
       AWAY from the sun; receivers sunward of a caster must remain lit. */
    const Vec3 light_eye = {sun[0], sun[1], sun[2]};
    const Vec3 up = sun[1] > 0.99f ? (Vec3){0, 0, 1} : (Vec3){0, 1, 0};
    HSD_CObjSetInterest(light_camera, &origin);
    HSD_CObjSetEyePosition(light_camera, &light_eye);
    HSD_CObjSetUpVector(light_camera, &up);
    Mtx light_view;
    HSD_CObjGetViewingMtx(light_camera, light_view);
    PSMTXInverse(light_view, caster_inv_view);

    /* The caller has flushed the world's Z-list. SetCurrent clears that list
       and loads projection/viewport/scissor together with the new view. */
    extern int port_gfx_shadow_map_size(void);
    const float tile_size = port_gfx_shadow_map_size() * 0.5f;
    const int stagger = port_config_csm_stagger() && port_gfx_csm_partial_supported();
    if (cache.valid_mask && (cache.tile_size != tile_size || cache.far_z != far_z ||
        cache.lambda != lambda || cache.sun[0] != sun[0] || cache.sun[1] != sun[1] ||
        cache.sun[2] != sun[2]))
        reset_cache();
    cache.tile_size = tile_size;
    cache.far_z = far_z;
    cache.lambda = lambda;
    for (int j = 0; j < 3; ++j) cache.sun[j] = sun[j];
    frame.generation = generation;

    const int force_refresh = port_csm_take_refresh_request();
    const unsigned phase = tick & 3u;
    /* 0,1 every time; 2 on even ticks; 3 on phase 1 only. Invalidations
       may override the schedule, including refreshing both far tiles. */
    const unsigned scheduled = 3u | ((phase & 1u) == 0 ? 4u : phase == 1 ? 8u : 0u);
    int i;
    for (i = 0; i < PORT_CSM_CASCADES; ++i) {
        const unsigned bit = 1u << i;
        slice_sphere(&frame, i, slope_sq);
        if (stagger && !force_refresh && !(scheduled & bit) && (cache.valid_mask & bit) &&
            port_csm_slice_fits(frame.slice_sphere[i], cache.clip[i])) {
            memcpy(frame.world_to_light_clip[i], cache.clip[i], sizeof cache.clip[i]);
            frame.tile_tick[i] = cache.tile_tick[i];
            continue;
        }
        setup_cascade(&frame, i, light_view, tile_size, stagger);
        if (!HSD_CObjSetCurrent(light_camera))
            break;
        port_gx_shadow_begin(i, i >= 2 ? 1.5f * (2.0f / tile_size) : 0.0f);
        const char *log = getenv("ZOIDS_CSM_CASTER_LOG");
        caster_logging = i == 0 && log && (log[0] == '1' || log[0] == '2');
        /* A directional sun map would shadow the whole arena through its roof.
           Keep dynamic Zoid shadows; the indoor stage remains a receiver. */
        if (!indoor) grd_rt_disp_csm_casters();
        zoid_rt_disp_csm_casters(frame.world_to_light_clip[i]);
        HSD_CObjEndCurrent(); /* flush alpha-cutout joints before ending the tag */
        caster_logging = 0;
        port_gx_shadow_end();
        frame.update_mask |= bit;
        frame.tile_tick[i] = cache.tile_tick[i] = tick;
        memcpy(cache.clip[i], frame.world_to_light_clip[i], sizeof cache.clip[i]);
        cache.valid_mask |= bit;
    }
    HSD_CObjSetCurrent(saved);
    HSD_StateInvalidate(-1);
    frame.active = i == PORT_CSM_CASCADES;
    if (frame.active)
        ++tick;
    else
        reset_cache();
    port_csm_publish_frame(&frame);
}

extern int port_config_post_fx(void);

static int garage_csm_log_enabled(void)
{
    static int initialized, enabled;
    if (!initialized) {
        const char *value = getenv("ZOIDS_GARAGE_FX_LOG");
        enabled = value && value[0] == '1' && value[1] == '\0';
        initialized = 1;
    }
    return enabled;
}

static HSD_JObj *portrait_root;
static HSD_CObj *portrait_camera;
static HSD_CObj *portrait_bounds_camera;
static HSD_JObj *portrait_weapon_roots[100];
static unsigned portrait_weapon_root_count;
static float portrait_view_to_model[3][4], portrait_bounds[2][3];
static float portrait_axis_x, portrait_axis_z;
static unsigned portrait_vertex_count;
static int portrait_bounds_active;
static int portrait_bounds_leak_logged;

static void portrait_bounds_close(int leaked)
{
    if (!portrait_bounds_active)
        return;
    portrait_bounds_active = 0;
    portrait_bounds_camera = 0;
    if (leaked && !portrait_bounds_leak_logged) {
        portrait_bounds_leak_logged = 1;
        port_log("portrait bounds: safety net closed a leaked window\n");
    }
}

void port_garage_portrait_bounds_begin(void *root, int owned)
{
    HSD_CObj *camera = HSD_CObjGetCurrent();
    Mtx view;
    if (portrait_bounds_active)
        portrait_bounds_close(1);
    portrait_root = (HSD_JObj *)root;
    portrait_bounds_camera = 0;
    portrait_weapon_root_count = 0;
    portrait_vertex_count = 0;
    portrait_bounds_active = 0;
    if (!portrait_root || !camera) {
        portrait_root = 0;
        return;
    }
    /* `camera` here is the active HSD_CObj, not CameraState2. The bridge
       camera_rt_read_view helper expects the latter and dereferences a
       different layout. Read the HSD view matrix directly. */
    HSD_CObjGetViewingMtx(camera, view);
    Mtx view_to_world;
    if (!PSMTXInverse(view, view_to_world)) {
        portrait_root = 0;
        return;
    }
    portrait_axis_x = 1.0f;
    portrait_axis_z = 0.0f;
    if (owned) {
        /* The turntable rotates the Zoid around world Y. Fit and aim the
           portrait in the Zoid's heading, using the store's camera basis. */
        float x = portrait_root->matrix[0][0];
        float z = portrait_root->matrix[2][0];
        float length = sqrtf(x*x + z*z);
        if (!(length > 1.0e-5f) || !__builtin_isfinite(length)) {
            portrait_root = 0;
            return;
        }
        portrait_axis_x = x / length;
        portrait_axis_z = z / length;
    }
    for (int i = 0; i < 4; ++i) {
        portrait_view_to_model[0][i] = portrait_axis_x * view_to_world[0][i] +
                                      portrait_axis_z * view_to_world[2][i];
        portrait_view_to_model[1][i] = view_to_world[1][i];
        portrait_view_to_model[2][i] = portrait_axis_x * view_to_world[2][i] -
                                      portrait_axis_z * view_to_world[0][i];
    }
    portrait_bounds_active = 1;
    portrait_bounds_camera = camera;
}

void port_garage_portrait_bounds_end(void)
{
    portrait_bounds_active = 0;
    portrait_bounds_camera = 0;
}

void port_garage_portrait_bounds_camera_end(void *camera)
{
    if (portrait_bounds_active && camera &&
        (HSD_CObj *)camera == portrait_bounds_camera)
        portrait_bounds_close(0);
}

void port_garage_portrait_bounds_frame_end(void)
{
    if (portrait_bounds_active)
        portrait_bounds_close(1);
}

int port_garage_portrait_bounds_active(void)
{
    if (!portrait_bounds_active)
        return 0;
    if (portrait_bounds_camera && HSD_CObjGetCurrent() != portrait_bounds_camera) {
        portrait_bounds_close(1);
        return 0;
    }
    return 1;
}

void port_garage_portrait_bounds_add_weapon(void *root)
{
    if (!portrait_bounds_active || !root ||
        portrait_weapon_root_count >= sizeof portrait_weapon_roots / sizeof portrait_weapon_roots[0])
        return;
    portrait_weapon_roots[portrait_weapon_root_count++] = (HSD_JObj *)root;
}

void port_garage_portrait_bounds_vertex(void *joint, const float view_pos[3])
{
    if (!portrait_bounds_active || !portrait_root || !joint || !view_pos) return;
    HSD_JObj *j = (HSD_JObj *)joint;
    int included = 0;
    while (j) {
        if (j == portrait_root) {
            included = 1;
            break;
        }
        for (unsigned i = 0; i < portrait_weapon_root_count; ++i) {
            if (j == portrait_weapon_roots[i]) {
                included = 1;
                break;
            }
        }
        if (included) break;
        j = j->parent;
    }
    if (!included) return;
    for (int a = 0; a < 3; ++a) {
        const float *m = portrait_view_to_model[a];
        const float v = m[0]*view_pos[0] + m[1]*view_pos[1] +
                        m[2]*view_pos[2] + m[3];
        if (!__builtin_isfinite(v)) return;
        if (!portrait_vertex_count || v < portrait_bounds[0][a]) portrait_bounds[0][a] = v;
        if (!portrait_vertex_count || v > portrait_bounds[1][a]) portrait_bounds[1][a] = v;
    }
    ++portrait_vertex_count;
}

/* c_head_joint is the model's head volume, with its origin at the centre.
   Use its longest axis for framing so equipment and tail length cannot zoom
   the face out of the banner. */
extern HSD_JObj *searchJoint(void *zoid, const char *part);
static int portrait_head_frame(void *zoid, float center[3], float *width)
{
    HSD_JObj *head = searchJoint(zoid, "c_head_joint");
    if (!head) head = searchJoint(zoid, "c_bust_joint"); /* a50 has no separate head */
    if (!head) return 0;
    float span = 0;
    for (int axis = 0; axis < 3; ++axis) {
        float size = 0;
        for (int row = 0; row < 3; ++row)
            size += head->matrix[row][axis] * head->matrix[row][axis];
        span = __builtin_fmaxf(span, sqrtf(size));
    }
    if (!__builtin_isfinite(span) || span < 0.01f) return 0;
    const float x = head->matrix[0][3], z = head->matrix[2][3];
    center[0] = portrait_axis_x*x + portrait_axis_z*z;
    center[1] = head->matrix[1][3];
    center[2] = portrait_axis_x*z - portrait_axis_z*x;
    *width = span;
    return 1;
}

static void garage_portrait_draw(void *camera, void *lights, void *root,
                                 void *zoid_state, int precache, int face)
{
    HSD_CObj *saved = HSD_CObjGetCurrent();
    if (garage_csm_log_enabled()) {
        static unsigned last_portrait_log_frame;
        const unsigned frame = VIGetRetraceCount();
        if (!last_portrait_log_frame ||
            (unsigned)(frame - last_portrait_log_frame) >= 60u) {
            printf("portrait: bounds vertices=%u active=%d root_match=%d camera_match=%d camera=%p current=%p lights=%p root=%p collected_root=%p\n",
                   portrait_vertex_count, portrait_bounds_active,
                   portrait_root == (HSD_JObj *)root,
                   saved == (HSD_CObj *)camera, camera, saved, lights, root,
                   portrait_root);
            last_portrait_log_frame = frame;
        }
    }
    if (!camera || !lights || !root || saved != (HSD_CObj *)camera ||
        portrait_root != (HSD_JObj *)root || portrait_vertex_count < 3)
        return;
    float center[3], extent[3], radius_sq = 0.0f;
    for (int a = 0; a < 3; ++a) {
        center[a] = (portrait_bounds[0][a] + portrait_bounds[1][a]) * 0.5f;
        extent[a] = (portrait_bounds[1][a] - portrait_bounds[0][a]) * 0.5f;
        radius_sq += extent[a] * extent[a];
        if (!__builtin_isfinite(center[a]) || !__builtin_isfinite(extent[a])) return;
    }
    const float radius = sqrtf(radius_sq);
    const float fov = 34.0f;
    const float half_tan = tanf(fov * (3.14159265f / 360.0f));
    const float dx = face ? 5.5f : 1.5f, dy = face ? .35f : 1.f;
    const float inv_dir = 1.0f / sqrtf(dx*dx + dy*dy + 2.0f*2.0f);
    const float dir[3] = {dx*inv_dir, dy*inv_dir, 2.0f*inv_dir};
    const float forward[3] = {-dir[0], -dir[1], -dir[2]};
    float right[3] = {-forward[2], 0.0f, forward[0]};
    const float right_len = sqrtf(right[0]*right[0] + right[2]*right[2]);
    if (!(right_len > 1.0e-5f) || !__builtin_isfinite(right_len)) return;
    right[0] /= right_len; right[2] /= right_len;
    const float up[3] = {right[1]*forward[2] - right[2]*forward[1],
                         right[2]*forward[0] - right[0]*forward[2],
                         right[0]*forward[1] - right[1]*forward[0]};
    float distance = 0.0f;
    for (unsigned corner = 0; corner < 8; ++corner) {
        const float rel[3] = {((corner & 1) ? 1.0f : -1.0f)*extent[0],
                              ((corner & 2) ? 1.0f : -1.0f)*extent[1],
                              ((corner & 4) ? 1.0f : -1.0f)*extent[2]};
        const float x = rel[0]*right[0] + rel[1]*right[1] + rel[2]*right[2];
        const float y = rel[0]*up[0] + rel[1]*up[1] + rel[2]*up[2];
        const float z = rel[0]*forward[0] + rel[1]*forward[1] + rel[2]*forward[2];
        const float need = __builtin_fmaxf(__builtin_fabsf(x), __builtin_fabsf(y)) /
                           half_tan + z;
        if (need > distance) distance = need;
    }
    distance = __builtin_fmaxf(distance * 1.08f, radius * 1.08f);
    if (!__builtin_isfinite(radius) || !(radius > 0.01f) ||
        !__builtin_isfinite(distance) || !(distance > radius)) return;
    if (face) {
        float width;
        if (portrait_head_frame(zoid_state, center, &width)) {
            distance = width * PORTRAIT_FACE_HALF_SPAN / half_tan;
            if (garage_csm_log_enabled())
                printf("portrait-face: centre=%.2f %.2f %.2f width=%.2f radius=%.2f\n",
                       center[0], center[1], center[2], width, radius);
        }
    }
    if (!portrait_camera) {
        portrait_camera = HSD_CObjAlloc();
        if (!portrait_camera) return;
    }
    Vec3 target = {portrait_axis_x*center[0] - portrait_axis_z*center[2], center[1],
                   portrait_axis_z*center[0] + portrait_axis_x*center[2]};
    Vec3 eye = {target.x + distance*(portrait_axis_x*dir[0] - portrait_axis_z*dir[2]),
                target.y + distance*dir[1],
                target.z + distance*(portrait_axis_z*dir[0] + portrait_axis_x*dir[2])};
    Vec3 up_vector = {0, 1, 0};
    HSD_CObjSetFlags(portrait_camera, COBJ_USE_UP_VECTOR);
    HSD_CObjSetProjectionType(portrait_camera, PROJ_PERSPECTIVE);
    HSD_CObjSetFov(portrait_camera, fov);
    HSD_CObjSetAspect(portrait_camera, 1.0f);
    HSD_CObjSetNear(portrait_camera, distance - radius * 1.5f > 0.1f ? distance - radius * 1.5f : 0.1f);
    HSD_CObjSetFar(portrait_camera, distance + radius * 2.0f);
    /* The portrait target/replay is 512x512; keep GX viewport and scissor in
       that same coordinate space or the GPU replay crops the fitted camera. */
    HSD_CObjSetViewportfx4(portrait_camera, 0, 512, 0, 512);
    HSD_CObjSetScissorx4(portrait_camera, 0, 512, 0, 512);
    HSD_CObjSetEyePosition(portrait_camera, &eye);
    HSD_CObjSetInterest(portrait_camera, &target);
    HSD_CObjSetUpVector(portrait_camera, &up_vector);
    if (!HSD_CObjSetCurrent(portrait_camera)) return;
    portrait_bounds_active = 0;
    HSD_LObjSetCurrentAll((HSD_LObj *)lights);
    HSD_LObjSetupInit(portrait_camera);
    if (precache)
        port_gx_portrait_precache_begin();
    else
        port_gx_portrait_begin();
    if (port_vs_capture_id >= 0)
        port_vs_display(port_vs_capture_id, root, HSD_CObjGetViewingMtxPtr(portrait_camera));
    else
        HSD_JObjDispAll((HSD_JObj *)root, 0, HSD_TRSP_OPA | HSD_TRSP_TEXEDGE | HSD_TRSP_XLU, 0);
    /* Mounted weapons are submitted separately from the Zoid joint tree. */
    extern void sWeaponDispZoid(void *);
    sWeaponDispZoid(zoid_state);
    HSD_CObjEndCurrent();
    if (precache)
        port_gx_portrait_precache_end();
    else
        port_gx_portrait_end();
    HSD_CObjSetCurrent(saved);
    HSD_LObjSetCurrentAll((HSD_LObj *)lights);
    HSD_LObjSetupInit(saved);
    HSD_StateInvalidate(-1);
    portrait_root = 0;
    portrait_vertex_count = 0;
    portrait_weapon_root_count = 0;
}

void port_garage_portrait_draw(void *camera, void *lights, void *root,
                               void *zoid_state)
{
    garage_portrait_draw(camera, lights, root, zoid_state, 0, 0);
}

void port_garage_portrait_precache_draw(void *camera, void *lights, void *root,
                                        void *zoid_state, unsigned long long hash)
{
    if (!hash)
        return;
    port_gfx_portrait_precache_hash(hash);
    garage_portrait_draw(camera, lights, root, zoid_state, 1, 0);
}

void port_garage_face_draw(void *camera, void *lights, void *root, void *zoid_state,
                           unsigned long long precache_hash)
{
    if (precache_hash) port_gfx_portrait_precache_hash(precache_hash);
    garage_portrait_draw(camera, lights, root, zoid_state, precache_hash != 0, 1);
}

void port_garage_csm_draw(void *camera, void *lights, void *zoid_root,
                          const PortGarageView *view, const float floor_xyz[3],
                          float yaw)
{
    enum { REJ_VIEW, REJ_NULL, REJ_POST_FX, REJ_SHADOW, REJ_CAMERA,
           REJ_FLOOR, REJ_LIGHT, REJ_ALLOC, REJ_PUBLISH, REJ_COUNT };
    static const char *const reasons[REJ_COUNT] = {
        "view", "null", "post_fx", "shadow_mode", "saved_camera",
        "floor_nonfinite", "garage_light_dir", "light_alloc", "not_published"
    };
    static unsigned calls, publishes, rejects[REJ_COUNT];
    const int logging = garage_csm_log_enabled();
    if (logging)
        ++calls;
#define GARAGE_CSM_REJECT(reason_) do { \
        if (logging) { \
            ++rejects[(reason_)]; \
            if ((calls % 60u) == 0u) { \
                printf("garage-csm: calls=%u publish=%u reject=%s:%u shadow_mode=%d saved=%p camera=%p floor=(%.3f,%.3f,%.3f)\n", \
                       calls, publishes, reasons[(reason_)], rejects[(reason_)], \
                       shadow_mode, (void *)saved, camera, \
                       floor_xyz ? floor_xyz[0] : 0.0f, floor_xyz ? floor_xyz[1] : 0.0f, \
                       floor_xyz ? floor_xyz[2] : 0.0f); \
                for (unsigned ri = 0; ri < REJ_COUNT; ++ri) rejects[ri] = 0; \
                publishes = 0; \
            } \
        } \
    } while (0)
    HSD_CObj *saved = HSD_CObjGetCurrent();
    int shadow_mode = port_dbg_menu_get_shadow_mode();
    if (!view || !view->valid) { GARAGE_CSM_REJECT(REJ_VIEW); return; }
    if (!camera || !lights || !zoid_root || !floor_xyz) { GARAGE_CSM_REJECT(REJ_NULL); return; }
    if (!port_config_post_fx()) { GARAGE_CSM_REJECT(REJ_POST_FX); return; }
    if (shadow_mode != PORT_DBG_SHADOW_CSM) { GARAGE_CSM_REJECT(REJ_SHADOW); return; }
    if (saved != (HSD_CObj *)camera) { GARAGE_CSM_REJECT(REJ_CAMERA); return; }
    for (int i = 0; i < 3; ++i)
        if (!__builtin_isfinite(floor_xyz[i])) {
            GARAGE_CSM_REJECT(REJ_FLOOR);
            return;
        }

    PortCsmFrame frame = {0};
    frame.garage = 1;
    memcpy(frame.inv_view, view->inv_view, sizeof frame.inv_view);
    memcpy(frame.gx_projection, view->projection, sizeof frame.gx_projection);
    memcpy(frame.gx_viewport, view->viewport, sizeof frame.gx_viewport);
    frame.widen = view->widen;
    memcpy(frame.garage_floor, floor_xyz, sizeof frame.garage_floor);
    if (!garage_light_dir((HSD_LObj *)lights, frame.garage_light)) {
        GARAGE_CSM_REJECT(REJ_LIGHT);
        return;
    }
    /* Scene and Zoid rotate together around Y. Keep the reference light fixed
       in that rotating basis; invert this sign here if the asset uses the
       opposite handedness. */
#define GARAGE_SHADOW_YAW_SIGN (1.0f)
    {
        const float c = cosf(GARAGE_SHADOW_YAW_SIGN * yaw);
        const float s = sinf(GARAGE_SHADOW_YAW_SIGN * yaw);
        const float x = frame.garage_light[0], z = frame.garage_light[2];
        frame.garage_light[0] = c * x + s * z;
        frame.garage_light[2] = -s * x + c * z;
    }
    if (logging && calls % 120u == 0u) {
        HSD_JObj *root = (HSD_JObj *)zoid_root;
        Vec3 eye = {0};
        HSD_CObjGetEyePosition((HSD_CObj *)camera, &eye);
        printf("garage-space: yaw=%.6g light_source_world=(%.6g,%.6g,%.6g) light_world=(%.6g,%.6g,%.6g) camera_eye=(%.6g,%.6g,%.6g) zoid_world=(%.6g,%.6g,%.6g)\n",
               (double)yaw,
               (double)frame.garage_light[0], (double)frame.garage_light[1],
               (double)frame.garage_light[2], (double)frame.garage_light[0],
               (double)frame.garage_light[1], (double)frame.garage_light[2],
               (double)eye.x, (double)eye.y, (double)eye.z,
               (double)root->matrix[0][3], (double)root->matrix[1][3],
               (double)root->matrix[2][3]);
    }
    frame.split[0] = 0.1f;
    for (int i = 1; i <= PORT_CSM_CASCADES; ++i)
        frame.split[i] = 60.0f;
    frame.darkness = 0.35f;
    frame.generation = 0x80000001u;
    frame.tile_tick[0] = 0;

    /* The menu anchor can be the origin; the caster root is the authoritative
       world-space point and follows the Zoid when the garage camera orbits. */
    HSD_JObj *zoid = (HSD_JObj *)zoid_root;
    const float center[3] = {zoid->matrix[0][3], zoid->matrix[1][3] + 2.0f,
                             zoid->matrix[2][3]};
    const float eye[3] = {center[0] + 32.0f * frame.garage_light[0],
                          center[1] + 32.0f * frame.garage_light[1],
                          center[2] + 32.0f * frame.garage_light[2]};
    const float up_values[3] = {
        0.0f, __builtin_fabsf(frame.garage_light[1]) > 0.99f ? 0.0f : 1.0f,
        __builtin_fabsf(frame.garage_light[1]) > 0.99f ? 1.0f : 0.0f
    };
    Vec3 target = {center[0], center[1], center[2]};
    Vec3 light_eye = {eye[0], eye[1], eye[2]};
    Vec3 up = {up_values[0], up_values[1], up_values[2]};
    HSD_CObj *light = HSD_CObjAlloc();
    if (!light) {
        GARAGE_CSM_REJECT(REJ_ALLOC);
        return;
    }

    int tagged = 0;
    int restore_ok = 0;
    HSD_CObjSetFlags(light, COBJ_USE_UP_VECTOR);
    HSD_CObjSetProjectionType(light, PROJ_ORTHO);
    HSD_CObjSetViewportfx4(light, 0, 480, 0, 480);
    HSD_CObjSetScissorx4(light, 0, 480, 0, 480);
    HSD_CObjSetEyePosition(light, &light_eye);
    HSD_CObjSetInterest(light, &target);
    HSD_CObjSetUpVector(light, &up);
    HSD_CObjSetNear(light, 8.0f);
    HSD_CObjSetFar(light, 64.0f);
    HSD_CObjSetOrtho(light, 16.0f, -16.0f, -16.0f, 16.0f);
    Mtx light_view;
    HSD_CObjGetViewingMtx(light, light_view);
    Mtx44 proj;
    C_MTXOrtho(proj, 16.0f, -16.0f, -16.0f, 16.0f, 8.0f, 64.0f);
    proj[2][3] += 1.0f;
    float (*clip)[4] = frame.world_to_light_clip[0];
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 4; ++c)
            clip[r][c] = proj[r][r] * light_view[r][c];
        clip[r][3] += proj[r][3];
    }
    clip[3][0] = clip[3][1] = clip[3][2] = 0.0f;
    clip[3][3] = 1.0f;

    if (HSD_CObjSetCurrent(light)) {
        port_gx_shadow_begin(0, 0);
        tagged = 1;
        HSD_JObjDispAll((HSD_JObj *)zoid_root, 0, HSD_TRSP_OPA | HSD_TRSP_TEXEDGE, 0);
        HSD_CObjEndCurrent();
        port_gx_shadow_end();
        frame.update_mask = 1;
        frame.active = 1;
    }
    restore_ok = HSD_CObjSetCurrent(saved);
    HSD_LObjSetCurrentAll((HSD_LObj *)lights);
    HSD_LObjSetupInit(saved);
    HSD_StateInvalidate(-1);
    HSD_Class *obj = (HSD_Class *)light;
    obj->class_info->release(obj);
    obj->class_info->destroy(obj);
    if (frame.active && restore_ok)
    {
        port_csm_publish_frame(&frame);
        if (logging) {
            ++publishes;
            if ((calls % 60u) == 0u) {
                printf("garage-csm: calls=%u publish=%u reject=none:0 shadow_mode=%d saved=%p camera=%p floor=(%.3f,%.3f,%.3f)\n",
                       calls, publishes, shadow_mode, (void *)saved, camera,
                       floor_xyz[0], floor_xyz[1], floor_xyz[2]);
                for (unsigned ri = 0; ri < REJ_COUNT; ++ri) rejects[ri] = 0;
                publishes = 0;
            }
        }
    }
    else if (tagged)
        port_csm_publish_frame(0);
    if (!(frame.active && restore_ok))
        GARAGE_CSM_REJECT(REJ_PUBLISH);
#undef GARAGE_CSM_REJECT
}

void port_csm_battle_end(void)
{
    reset_cache();
    caster_seen_count = 0;
    caster_logging = 0;
    caster_dobj = 0;
    if (light_camera) {
        /* We own the only reference, as with a freshly allocated shadow CObj. */
        HSD_Class *obj = (HSD_Class *)light_camera;
        obj->class_info->release(obj);
        obj->class_info->destroy(obj);
        light_camera = 0;
    }
    port_csm_publish_frame(0);
}
#else
#include "../include/port_host.h"

/* The garage still calls these hooks when portrait rendering is compiled out. */
void port_garage_portrait_bounds_begin(void *root, int owned) { (void)root; (void)owned; }
void port_garage_portrait_bounds_end(void) {}
void port_garage_portrait_bounds_add_weapon(void *root) { (void)root; }
void port_garage_portrait_draw(void *camera, void *lights, void *root, void *zoid_state)
{
    (void)camera;
    (void)lights;
    (void)root;
    (void)zoid_state;
}
void port_garage_portrait_precache_draw(void *camera, void *lights, void *root,
                                        void *zoid_state, unsigned long long hash)
{
    (void)hash;
    port_garage_portrait_draw(camera, lights, root, zoid_state);
}
void port_garage_face_draw(void *camera, void *lights, void *root, void *zoid_state,
                           unsigned long long hash)
{
    port_garage_portrait_precache_draw(camera, lights, root, zoid_state, hash);
}
#endif
