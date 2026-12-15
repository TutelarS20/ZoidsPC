#include "types.h"
#include "lobj.h"
#include "../include/port_drift.h"
#include "game_api_internal.h"

extern float sqrtf(float x);
extern float cosf(float x);

/* GX installs the effect lights after the camera publishes its weather.
   Copy their world-space values while they are still active. */
void port_rain_capture_lights(void)
{
    PortDbgRainFrame rain;
    if (!port_dbg_menu_read_rain_frame(&rain) || (rain.intensity < 0.01f && !drift_pending()))
        return;
    const int count = HSD_LObjGetNbActive();
    for (int i = 0; i < count && rain.light_count < PORT_RAIN_LIGHTS; ++i) {
        HSD_LObj *light = HSD_LObjGetActiveByIndex(i);
        Vec3 p;
        if (!light) continue;
        int type = light->flags & LOBJ_TYPE_MASK;
        if ((type != LOBJ_POINT && type != LOBJ_SPOT) || !HSD_LObjGetPosition(light, &p))
            continue;
        PortRainLight *out = &rain.lights[rain.light_count++];
        out->source[0] = p.x;
        out->source[1] = p.y;
        out->source[2] = p.z;
        float k = 1.0f / (25.0f * 25.0f);
        if (light->flags & LOBJ_RAW_PARAM) {
            if (light->u.attn.k2 > 0.0f) k = light->u.attn.k2;
        } else {
            float radius = type == LOBJ_SPOT ? light->u.spot.ref_dist : light->u.point.ref_dist;
            if (radius > 0.0f) k = 1.0f / (radius * radius);
        }
        out->source[3] = k;
        out->rgb[0] = light->color.r / 255.0f;
        out->rgb[1] = light->color.g / 255.0f;
        out->rgb[2] = light->color.b / 255.0f;
        out->cone[3] = -1.0f;
        Vec3 aim;
        if (type == LOBJ_SPOT && HSD_LObjGetInterest(light, &aim)) {
            float x = aim.x-p.x, y = aim.y-p.y, z = aim.z-p.z;
            float len = sqrtf(x*x + y*y + z*z);
            if (len > 0.001f) {
                out->cone[0] = x/len;
                out->cone[1] = y/len;
                out->cone[2] = z/len;
                float angle = light->flags & LOBJ_RAW_PARAM ? 45.0f : light->u.spot.cutoff;
                out->cone[3] = cosf(angle * 0.017453293f);
            }
        }
    }
    if (rain.light_count) port_dbg_menu_publish_rain_frame(&rain);
}

/* Sample the camera's player once per simulation tick. Camera shake and
   lock-on rotation must not produce a burst of rain. */
void update_rain_motion(PortDbgRainFrame *rain, const void *cam)
{
    static const void *followed;
    static int stage;
    static float last[2], velocity[2], rush, phase;
    float pos[2];
    const void *target = cam ? camera_rt_follow_position(cam, pos) : 0;
    if (!target || target != followed || stage != rain->stage_id || !g_rain_frame_time) {
        followed = target;
        stage = rain->stage_id;
        velocity[0] = velocity[1] = rush = phase = 0.0f;
        if (!target) return;
        last[0] = pos[0];
        last[1] = pos[1];
    }
    if (!g_debug_paused) {
        float vx = (pos[0] - last[0]) * 60.0f;
        float vz = (pos[1] - last[1]) * 60.0f;
        last[0] = pos[0];
        last[1] = pos[1];
        /* Exclude teleports and damp network corrections. */
        if (vx*vx + vz*vz > 300.0f * 300.0f) {
            velocity[0] = velocity[1] = rush = 0.0f;
        } else {
            float prior = sqrtf(velocity[0]*velocity[0] + velocity[1]*velocity[1]);
            velocity[0] += (vx - velocity[0]) * 0.15f;
            velocity[1] += (vz - velocity[1]) * 0.15f;
            float speed = sqrtf(velocity[0]*velocity[0] + velocity[1]*velocity[1]);
            float drive = speed / 80.0f;
            if (speed > prior) drive += (speed - prior) * 0.10f;
            if (drive > 1.0f) drive = 1.0f;
            rush += (drive - rush) * (drive > rush ? 0.30f : 0.10f);
        }
        /* Integrate instead of scaling absolute time when speed changes. */
        phase += rush / 60.0f;
    }
    rain->travel[0] = velocity[0];
    rain->travel[1] = velocity[1];
    rain->rush = rush;
    rain->fall_offset = phase;
}
