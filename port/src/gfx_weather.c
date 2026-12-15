#include "gfx_render_internal.h"
#include "gfx_device_internal.h"
#include "gfx_post_internal.h"
#include "gfx_options_internal.h"
#include "gfx_replay_internal.h"
#include <string.h>

#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
struct RainUniform {
    float clip[4][4], wide[4], eye[4], forward[4], right[4], up[4];
    float params[4], tint[4], ground[4], view[3][4], layer[4], sun[4], radiance[4];
    PortRainLight lights[PORT_RAIN_LIGHTS];
};

static void bind_particle_depth(GfxCmd *cmd, GfxPass *pass)
{
    GfxTextureSamplerBinding depth = {efb_depth, rain_sampler};
    const float scale[4] = {1.0f / DISP_W, (float)EFB_SHOWN_H / (DISP_SHOWN_H * EFB_H)};
    gfx_gpu_bind_fragment_samplers(pass, 0, &depth, 1);
    gfx_gpu_push_fragment_uniform(cmd, 0, scale, sizeof scale);
}

/* One lighting sample per contact, shared by every grain and puff in it. */
static void light_dust(DriftBurst *b, const struct RainUniform *camera)
{
    float daylight = SDL_clamp(camera->sun[3], 0.0f, 1.3f);
    for (int c = 0; c < 3; ++c)
        b->dust[c] = camera->radiance[3] * (0.48f + 0.52f * daylight *
                     SDL_clamp(camera->radiance[c], 0.3f, 1.3f));
    for (int i = 0; i < (int)camera->layer[2]; ++i) {
        const PortRainLight *l = &camera->lights[i];
        float x = b->origin[0]-l->source[0], y = b->origin[1]+1-l->source[1];
        float z = b->origin[2]-l->source[2];
        float d2 = x*x+y*y+z*z;
        float falloff = 1.0f / (1.0f + d2*l->source[3]);
        if (l->cone[3] > -1.0f) {
            float dot = x*l->cone[0] + y*l->cone[1] + z*l->cone[2];
            falloff *= SDL_clamp((dot / SDL_sqrtf(d2+0.001f) - l->cone[3])*8, 0.0f, 1.0f);
        }
        for (int c = 0; c < 3; ++c)
            b->dust[c] += l->rgb[c] * falloff;
    }
}

static void draw_drift(GfxCmd *cmd, GfxPass *pass, const DriftFrame *drift,
                       const struct RainUniform *camera, float alpha)
{
    struct {
        float clip[4][4], wide[4], view[3][4], params[4];
        DriftBurst bursts[DRIFT_BURSTS];
    } u;
    memcpy(u.clip, camera->clip, sizeof u.clip);
    memcpy(u.wide, camera->wide, sizeof u.wide);
    memcpy(u.view, camera->view, sizeof u.view);
    u.params[0] = camera->params[0];
    u.params[1] = camera->params[1];
    u.params[2] = (1.0f - alpha) / 60.0f;
    u.params[3] = 0;
    memcpy(u.bursts, drift->bursts, drift->count * sizeof(DriftBurst));
    for (int i = 0; i < drift->count; ++i) light_dust(&u.bursts[i], camera);
    gfx_gpu_bind_pipeline(pass, drift_pipe);
    bind_particle_depth(cmd, pass);
    GfxTextureSamplerBinding effects[] = {{efb_coverage, rain_sampler}, {efb_effects, rain_sampler}};
    gfx_gpu_bind_fragment_samplers(pass, 1, effects, SDL_arraysize(effects));
    gfx_gpu_push_vertex_uniform(cmd, 0, &u, sizeof u - (DRIFT_BURSTS-drift->count)*sizeof(DriftBurst));
    gfx_gpu_draw(pass, 6, 32 * drift->count, 0, 0);
}

void gfx_draw_weather(const Frame *f, GfxCmd *cmd, GfxPass *rain_pass,
                      const PortGfxXform *rain_xform, float alpha)
{
    const PortDbgRainFrame *rain = &f->rain;
    /* Use the same interpolated presentation time that selects world positions. */
    double render_ticks = (double)f->t_prev + (double)(f->t - f->t_prev) * alpha;
    float params[4] = {(float)DISP_W, (float)DISP_H,
        (float)(render_ticks / 40500000.0), rain->intensity};
    /* Rain vertex block. Each local light occupies three vec4s. */
    struct RainUniform u = {0};
    memcpy(u.clip, rain_xform->clip, sizeof rain_xform->clip);
    memcpy(u.wide, rain_xform->wide, sizeof rain_xform->wide);
    memcpy(u.eye, rain->eye, sizeof rain->eye);
    memcpy(u.forward, rain->forward, sizeof rain->forward);
    memcpy(u.right, rain->right, sizeof rain->right);
    memcpy(u.up, rain->up, sizeof rain->up);
    memcpy(u.params, params, sizeof params);
    memcpy(u.tint, rain->tint, sizeof rain->tint);
    u.tint[3] = 0.0f;
    u.ground[0] = rain->ground_y;
    u.ground[1] = rain->travel[0];
    u.ground[2] = rain->travel[1];
    u.ground[3] = rain->rush;
    u.layer[1] = rain->fall_offset;
    u.layer[2] = (float)rain->light_count;
    memcpy(u.sun, f->fog_sun_dir, sizeof f->fog_sun_dir);
    u.sun[3] = f->sky.active ? f->sky.ubo.sun_dir[3] : 0.65f;
    memcpy(u.radiance, f->fog_sun_color, sizeof f->fog_sun_color);
    u.radiance[3] = f->sky.active && f->sky.ubo.zi[3] == 2.0f ? 0.25f : 1.0f;
    memcpy(u.lights, rain->lights, sizeof rain->lights);
    memcpy(u.view, rain->view, sizeof rain->view);
    if (f->drift.count && f->drift.lights[0][3] > 0.0f) {
        int i = SDL_min(rain->light_count, PORT_RAIN_LIGHTS - 1);
        const float *p = f->drift.lights[0];
        u.lights[i] = (PortRainLight){{p[0],p[1],p[2],0.06f},
                                      {p[3],0.36f*p[3],0.05f*p[3],0}, {0,0,0,-1}};
        u.layer[2] = (float)i + 1;
    }
    if (f->fog_camera_valid && f->has_fog_prev && alpha < 0.999f) {
        u.layer[1] -= (1.0f - alpha) * rain->rush / 60.0f;
        float inv_view[3][4];
        post_inv_view(&inv_view[0][0], f->fog_inv_view, f->fog_inv_view_prev,
                      f->has_fog_prev, alpha);
        for (int i = 0; i < 3; ++i)
            u.eye[i] = inv_view[i][3];
        /* world-to-view is [R^T | -R^T eye]. */
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c)
                u.view[r][c] = inv_view[c][r];
            u.view[r][3] =
                -(inv_view[0][r] * inv_view[0][3] +
                  inv_view[1][r] * inv_view[1][3] +
                  inv_view[2][r] * inv_view[2][3]);
        }
    }
    gfx_gpu_bind_pipeline(rain_pass, rain_pipe);
    bind_particle_depth(cmd, rain_pass);
    GfxViewport rain_vp = {0, 0, (float)DISP_W, (float)DISP_H, 0, 1};
    gfx_gpu_viewport(rain_pass, &rain_vp);
    if (rain->intensity >= 0.01f) {
        for (int layer = 0; layer < 3; ++layer) {
            u.layer[0] = (float)layer;
            gfx_gpu_push_vertex_uniform(cmd, 0, &u, sizeof u);
            const float max_count[3] = {6000.0f, 6000.0f, 4000.0f};
            gfx_gpu_draw(rain_pass, 6,
                (unsigned)(max_count[layer] * SDL_clamp(rain->intensity, 0.0f, 1.0f)), 0, 0);
        }
        u.tint[3] = 1.0f;
        u.layer[0] = 0.0f;
        gfx_gpu_push_vertex_uniform(cmd, 0, &u, sizeof u);
        gfx_gpu_draw(rain_pass, 6, (unsigned)SDL_min(1500.0f, rain->intensity * 1500.0f), 0, 0);
    }
    if (rain->snow >= 0.01f) {
        /* Snowflakes: same pass, mode 2 in rain.vert (tint.w), white tint, params.w = snow. */
        u.params[3] = rain->snow;
        u.tint[0] = 0.92f; u.tint[1] = 0.94f; u.tint[2] = 0.98f;
        u.tint[3] = 2.0f;
        const float snow_count[3] = {3000.0f, 4000.0f, 3000.0f};
        for (int layer = 0; layer < 3; ++layer) {
            u.layer[0] = (float)layer;
            gfx_gpu_push_vertex_uniform(cmd, 0, &u, sizeof u);
            gfx_gpu_draw(rain_pass, 6,
                (unsigned)(snow_count[layer] * SDL_clamp(rain->snow, 0.0f, 1.0f)), 0, 0);
        }
    }
    if (drift_pipe && f->drift.count) draw_drift(cmd, rain_pass, &f->drift, &u, alpha);
}
#endif
