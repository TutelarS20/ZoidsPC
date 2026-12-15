extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "types.h"
#define ZoidState ZoidStateV3
#define ZoidStateSizeCheck ZoidStateSizeCheckV3
#define FootJoint FootJointV3
#define FootJointSizeCheck FootJointSizeCheckV3
#define Zoid ZoidV3
#define CoObj CoObjV3
#define CoObjSizeCheck CoObjSizeCheckV3
#include "zoid3.h"
#undef ZoidState
#undef ZoidStateSizeCheck
#undef FootJoint
#undef FootJointSizeCheck
#undef Zoid
#undef CoObj
#undef CoObjSizeCheck
#include "math_support.h"
#include "angle.h"
#include "lobj.h"

#ifdef ZOIDS_PORT64
/* port64: which game the engine runs picks the voice-file naming scheme (VS3 vs Battle Legends) */
#include "../../port/src/port_game.h"
#include "../../port/src/port_debug.h"
#include "../zoid/zoid_vs3.h"
#include "../../port/include/port_debug_menu_bridge.h"
#endif

#include "camera_internal.h"

extern u64 sCamera[];
#define sCam ((CameraState2 *)sCamera)
extern s32 sCamNN;
extern u32 vsyncN;
extern ZoidState Zoid[16];
extern f32 sinf(f32 x);
extern f32 cosf(f32 x);
extern f32 atan2f(f32 y, f32 x);
extern f32 HSD_CObjGetFov(void *cobj);
extern void HSD_CObjSetFov(void *cobj, f32 fov);
extern void HSD_CObjSetInterest(void *cobj, Vec3 *interest);
extern void HSD_CObjSetEyePosition(void *cobj, Vec3 *position);
extern void HSD_CObjGetViewingMtx(void *cobj, f32 (*mtx)[4]);
extern void GXProject(f32 x, f32 y, f32 z, f32 mtx[3][4], f32 *pm, f32 *vp, f32 *sx, f32 *sy, f32 *sz);
extern void sCameraCalc(CameraState2 *camera);

#ifdef ZOIDS_PORT64
extern f32 port_gfx_widen(void);

s32 camera_rt_ai_visibility(const f32 position[3], s32 *direction, f32 *sample)
{
    CameraState2 &cam = sCam[0];
    const f32 *vp = cam.viewport;
    if (sCamNN != 1 || !cam.cobj || vp[2] < 600.0f || vp[3] < 400.0f ||
        cam.projection[0] != 0.0f || !(cam.projection[1] > 0.0f) || !(cam.projection[3] > 0.0f))
        return -1;

    const f32 x = position[0], y = position[1] + 8.0f, z = position[2];
    const f32 eye_x = cam.view[0][0] * x + cam.view[0][1] * y + cam.view[0][2] * z + cam.view[0][3];
    const f32 eye_z = cam.view[2][0] * x + cam.view[2][1] * y + cam.view[2][2] * z + cam.view[2][3];
    *direction = eye_x < -12.0f ? -1 : eye_x > 12.0f ? 1 : 2;
    if (sample) {
        sample[2] = vp[2];
        sample[3] = vp[3];
        sample[4] = cam.view[2][0];
        sample[5] = cam.view[2][2];
    }
    if (!(eye_z < -0.01f))
        return 0;

    f32 sx, sy, depth;
    GXProject(x, y, z, cam.view, cam.projection, cam.viewport, &sx, &sy, &depth);
    const f32 nx = (2.0f * (sx - vp[0]) / vp[2] - 1.0f) / port_gfx_widen();
    const f32 ny = 2.0f * (sy - vp[1]) / vp[3] - 1.0f;
    if (sample) {
        sample[0] = nx;
        sample[1] = ny;
    }
    return __builtin_fabsf(nx) <= 1.07f && __builtin_fabsf(ny) <= 1.07f && depth < 1.0f;
}
#endif

#pragma force_active on
float camera_rt_menu_scene_sun_azimuth(void)
{
    return Zoid[0].heading * (180.0f / 3.14159265f);
}

int camera_rt_is_primary(const void *cam)
{
    return cam == (const void *)&sCam[0] ? 1 : 0;
}

/* The title/3D menu uses its own camera composition in every build. */
void camera_rt_menu_scene_camera(void *cam_ptr)
{
    const f32 orbit_degrees = 10.0f;
    const f32 orbit_period = 40.0f;
    const f32 camera_height = 9.5f;
    const f32 follow_distance = 38.0f;
    const f32 target_ahead = 42.0f;
    const f32 lateral_offset = 13.0f;
    const f32 target_height = 17.5f;
    const f32 fov_degrees = 45.0f;
    CameraState2 *camera = (CameraState2 *)cam_ptr;
    ZoidState *zoid;
    f32 t, yaw, orbit, bob, fx, fz;
    if (!camera || !camera->cobj || !camera_rt_is_primary(camera))
        return;
    zoid = &Zoid[0];
    if (!zoid->joint)
        return;
    t = (f32)vsyncN / 60.0f;
    yaw = zoid->heading;
    orbit = sinf(t * (6.283185307f / orbit_period)) *
        (orbit_degrees * (3.14159265f / 180.0f));
    yaw += orbit;
    bob = sinf(t * 0.45f) * 0.18f;
    fx = sinf(yaw);
    fz = cosf(yaw);
    camera->eye[0] = zoid->position[0] - fx * follow_distance + cosf(yaw) * lateral_offset;
    camera->eye[1] = zoid->position[1] + camera_height + bob;
    camera->eye[2] = zoid->position[2] - fz * follow_distance - sinf(yaw) * lateral_offset;
    camera->interest[0] = zoid->position[0] + sinf(zoid->heading) * target_ahead;
    camera->interest[1] = zoid->position[1] + target_height;
    camera->interest[2] = zoid->position[2] + cosf(zoid->heading) * target_ahead;
    camera->relative_origin.x = camera->eye[0];
    camera->relative_origin.y = camera->eye[1];
    camera->relative_origin.z = camera->eye[2];
    for (s32 i = 0; i < 3; ++i) {
        camera->saved_eye[i] = camera->eye[i];
        camera->saved_interest[i] = camera->interest[i];
    }
    HSD_CObjSetFov(camera->cobj, fov_degrees);
    HSD_CObjSetInterest(camera->cobj, (Vec3 *)camera->interest);
    HSD_CObjSetEyePosition(camera->cobj, (Vec3 *)camera->eye);
    sCameraCalc(camera);
}

#ifdef ENABLE_DEBUG_MENU
typedef struct DbgFreecamState {
    int active;
    int has_saved;
    f32 orig_eye[3];
    f32 orig_interest[3];
    f32 orig_rel_origin[3];
    f32 orig_saved_eye[3];
    f32 orig_saved_interest[3];
    f32 orig_fov;
    f32 eye[3];
    f32 yaw;
    f32 pitch;
    f32 fov;
} DbgFreecamState;

static DbgFreecamState g_dbg_fc;

static f32 dbg_fc_sqrtf(f32 x)
{
    f32 g;
    s32 k;
    if (x <= 0.0f)
        return 0.0f;
    g = x > 1.0f ? x * 0.5f : 1.0f;
    for (k = 0; k < 10; k++)
        g = 0.5f * (g + x / g);
    return g;
}

static void dbg_fc_apply_to(CameraState2 *camera)
{
    f32 cp;
    f32 fx, fy, fz;
    if (!camera || !camera->cobj)
        return;
    cp = cosf(g_dbg_fc.pitch);
    fx = sinf(g_dbg_fc.yaw) * cp;
    fy = sinf(g_dbg_fc.pitch);
    fz = cosf(g_dbg_fc.yaw) * cp;

    camera->eye[0] = g_dbg_fc.eye[0];
    camera->eye[1] = g_dbg_fc.eye[1];
    camera->eye[2] = g_dbg_fc.eye[2];
    camera->interest[0] = g_dbg_fc.eye[0] + fx * 100.0f;
    camera->interest[1] = g_dbg_fc.eye[1] + fy * 100.0f;
    camera->interest[2] = g_dbg_fc.eye[2] + fz * 100.0f;
    camera->relative_origin.x = g_dbg_fc.eye[0];
    camera->relative_origin.y = g_dbg_fc.eye[1];
    camera->relative_origin.z = g_dbg_fc.eye[2];
    camera->saved_eye[0] = camera->eye[0];
    camera->saved_eye[1] = camera->eye[1];
    camera->saved_eye[2] = camera->eye[2];
    camera->saved_interest[0] = camera->interest[0];
    camera->saved_interest[1] = camera->interest[1];
    camera->saved_interest[2] = camera->interest[2];

    if (g_dbg_fc.fov >= 20.0f && g_dbg_fc.fov <= 120.0f)
        HSD_CObjSetFov(camera->cobj, g_dbg_fc.fov);
    HSD_CObjSetInterest(camera->cobj, (Vec3 *)camera->interest);
    HSD_CObjSetEyePosition(camera->cobj, (Vec3 *)camera->eye);
    sCameraCalc(camera);
}

int camera_rt_freecam_set(int enable)
{
    CameraState2 *cam = &sCam[0];
    s32 i;
    if (enable) {
        if (!cam->cobj) {
            g_dbg_fc.active = 0;
            return 0;
        }
        if (!g_dbg_fc.active) {
            f32 dx, dy, dz, horiz;
            for (i = 0; i < 3; i++) {
                g_dbg_fc.orig_eye[i] = cam->eye[i];
                g_dbg_fc.orig_interest[i] = cam->interest[i];
                g_dbg_fc.orig_saved_eye[i] = cam->saved_eye[i];
                g_dbg_fc.orig_saved_interest[i] = cam->saved_interest[i];
                g_dbg_fc.eye[i] = cam->eye[i];
            }
            g_dbg_fc.orig_rel_origin[0] = cam->relative_origin.x;
            g_dbg_fc.orig_rel_origin[1] = cam->relative_origin.y;
            g_dbg_fc.orig_rel_origin[2] = cam->relative_origin.z;
            g_dbg_fc.orig_fov = HSD_CObjGetFov(cam->cobj);
            if (g_dbg_fc.orig_fov < 20.0f || g_dbg_fc.orig_fov > 120.0f)
                g_dbg_fc.orig_fov = 60.0f;
            g_dbg_fc.fov = g_dbg_fc.orig_fov;

            dx = cam->interest[0] - cam->eye[0];
            dy = cam->interest[1] - cam->eye[1];
            dz = cam->interest[2] - cam->eye[2];
            horiz = dbg_fc_sqrtf(dx * dx + dz * dz);
            g_dbg_fc.yaw = (horiz > 0.0001f) ? atan2f(dx, dz) : 0.0f;
            g_dbg_fc.pitch = (horiz > 0.0001f || dy != 0.0f) ? atan2f(dy, horiz) : 0.0f;
            if (g_dbg_fc.pitch > 1.50f) g_dbg_fc.pitch = 1.50f;
            if (g_dbg_fc.pitch < -1.50f) g_dbg_fc.pitch = -1.50f;
            g_dbg_fc.has_saved = 1;
            g_dbg_fc.active = 1;
            dbg_fc_apply_to(cam);
        }
        return 1;
    }

    if (g_dbg_fc.active && g_dbg_fc.has_saved && cam->cobj) {
        for (i = 0; i < 3; i++) {
            cam->eye[i] = g_dbg_fc.orig_eye[i];
            cam->interest[i] = g_dbg_fc.orig_interest[i];
            cam->saved_eye[i] = g_dbg_fc.orig_saved_eye[i];
            cam->saved_interest[i] = g_dbg_fc.orig_saved_interest[i];
        }
        cam->relative_origin.x = g_dbg_fc.orig_rel_origin[0];
        cam->relative_origin.y = g_dbg_fc.orig_rel_origin[1];
        cam->relative_origin.z = g_dbg_fc.orig_rel_origin[2];
        if (g_dbg_fc.orig_fov >= 20.0f && g_dbg_fc.orig_fov <= 120.0f)
            HSD_CObjSetFov(cam->cobj, g_dbg_fc.orig_fov);
        HSD_CObjSetInterest(cam->cobj, (Vec3 *)cam->interest);
        HSD_CObjSetEyePosition(cam->cobj, (Vec3 *)cam->eye);
        sCameraCalc(cam);
    }
    g_dbg_fc.active = 0;
    g_dbg_fc.has_saved = 0;
    return 0;
}

void camera_rt_freecam_input(float fwd, float right, float up, float dyaw, float dpitch)
{
    f32 cp, fx, fy, fz, rx, rz;
    if (!g_dbg_fc.active)
        return;
    if (!(fwd == fwd) || !(right == right) || !(up == up) || !(dyaw == dyaw) || !(dpitch == dpitch))
        return;
    g_dbg_fc.yaw += dyaw;
    g_dbg_fc.pitch += dpitch;
    if (g_dbg_fc.pitch > 1.50f) g_dbg_fc.pitch = 1.50f;
    if (g_dbg_fc.pitch < -1.50f) g_dbg_fc.pitch = -1.50f;

    cp = cosf(g_dbg_fc.pitch);
    fx = sinf(g_dbg_fc.yaw) * cp;
    fy = sinf(g_dbg_fc.pitch);
    fz = cosf(g_dbg_fc.yaw) * cp;
    /* Right vector in right-handed Y-up space: normalize(cross(forward, up)) = (-cos(yaw), 0, sin(yaw)) */
    rx = -cosf(g_dbg_fc.yaw);
    rz = sinf(g_dbg_fc.yaw);

    g_dbg_fc.eye[0] += fx * fwd + rx * right;
    g_dbg_fc.eye[1] += fy * fwd + up;
    g_dbg_fc.eye[2] += fz * fwd + rz * right;
}

void camera_rt_freecam_set_fov(float fov)
{
    if (!(fov == fov))
        return;
    if (fov < 20.0f) fov = 20.0f;
    if (fov > 120.0f) fov = 120.0f;
    g_dbg_fc.fov = fov;
}

void camera_rt_freecam_apply(void *cam)
{
    if (!g_dbg_fc.active || !cam)
        return;
    dbg_fc_apply_to((CameraState2 *)cam);
}

void camera_rt_freecam_read(int *active, float eye[3], float *yaw, float *pitch, float *fov)
{
    if (active) *active = g_dbg_fc.active;
    if (eye) {
        if (g_dbg_fc.active) {
            eye[0] = g_dbg_fc.eye[0];
            eye[1] = g_dbg_fc.eye[1];
            eye[2] = g_dbg_fc.eye[2];
        } else {
            eye[0] = sCam[0].eye[0];
            eye[1] = sCam[0].eye[1];
            eye[2] = sCam[0].eye[2];
        }
    }
    if (yaw) *yaw = g_dbg_fc.yaw;
    if (pitch) *pitch = g_dbg_fc.pitch;
    if (fov) *fov = g_dbg_fc.active ? g_dbg_fc.fov : 60.0f;
}
#endif

int camera_rt_read_basis(const void *cam_ptr, float fwd[3], float right[3], float up[3], float *fov_deg)
{
    const CameraState2 *cam = (const CameraState2 *)cam_ptr;
    f32 v[3][4];
    f32 f;
    if (!cam || !cam->cobj)
        return 0;
    HSD_CObjGetViewingMtx(cam->cobj, v);
    if (right) {
        right[0] = v[0][0];
        right[1] = v[0][1];
        right[2] = v[0][2];
    }
    if (up) {
        up[0] = v[1][0];
        up[1] = v[1][1];
        up[2] = v[1][2];
    }
    if (fwd) {
        fwd[0] = -v[2][0];
        fwd[1] = -v[2][1];
        fwd[2] = -v[2][2];
    }
    if (fov_deg) {
        f = HSD_CObjGetFov(cam->cobj);
        if (!(f == f) || f < 10.0f || f > 135.0f)
            f = 60.0f;
        *fov_deg = f;
    }
    return 1;
}

int camera_rt_read_eye(const void *cam_ptr, float eye[3])
{
    const CameraState2 *cam = (const CameraState2 *)cam_ptr;
    if (!cam || !eye) return 0;
    eye[0] = cam->eye[0]; eye[1] = cam->eye[1]; eye[2] = cam->eye[2];
    return 1;
}

int camera_rt_read_target_y(const void *cam_ptr, float *target_y)
{
    const CameraState2 *cam = (const CameraState2 *)cam_ptr;
    if (!cam || !target_y) return 0;
    *target_y = cam->interest[1];
    return 1;
}
#ifdef ZOIDS_PORT64
const void *camera_rt_follow_position(const void *cam_ptr, float xz[2])
{
    const CameraState2 *cam = (const CameraState2 *)cam_ptr;
    if (!cam || !cam->zoid || !cam->zoid->joint || cam->zoid->death_started)
        return 0;
    xz[0] = cam->zoid->position[0];
    xz[1] = cam->zoid->position[2];
    return cam->zoid;
}

int camera_rt_read_view(const void *cam_ptr, float view[3][4])
{
    const CameraState2 *cam = (const CameraState2 *)cam_ptr;
    if (!cam || !cam->cobj || !view) return 0;
    HSD_CObjGetViewingMtx(cam->cobj, view);
    return 1;
}

void camera_rt_read_gx_projection(const void *cam_ptr, float projection[7], float viewport[6])
{
    const CameraState2 *cam = (const CameraState2 *)cam_ptr;
    for (int i = 0; i < 7; ++i) projection[i] = cam->projection[i];
    for (int i = 0; i < 6; ++i) viewport[i] = cam->viewport[i];
}
#endif
#pragma force_active off
}
