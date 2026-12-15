#include "gfx_particles_internal.h"
#include "gfx_device_internal.h"
#include "gfx_draw_internal.h"
#include "gfx_options_internal.h"
#include "gfx_pipeline_internal.h"
#include "gfx_post_internal.h"
#include "gfx_publish_internal.h"
#include "gfx_record_internal.h"
#include "gfx_replay_internal.h"
#include "gfx_upscale_internal.h"

#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "config_file.h"
#include "port_ui_game.h"

/* Default half-resolution particle pass for large alpha smoke runs
   (ZOIDS_NATIVE_PARTICLES=0 turns it off). Measured on a death explosion at
   1080p: world pass mean 2.00 -> 0.98 ms, max 5.27 -> 2.38 ms, same look in
   aligned frames. */
GfxTexture *particle_half_color, *particle_half_depth, *particle_half_cov;
GfxPipeline *particle_depth_pipe, *particle_composite_pipe;
unsigned particle_half_w, particle_half_h;
unsigned particle_half_frame, particle_half_runs, particle_half_batches;
static unsigned particle_half_ghosts;
int particle_half_failed, particle_half_pipeline;
void port_gfx_copy_tex(const PortGfxCopy *c)
{
    if (recording_shadow >= 0 || recording_env >= 0)
        return;
    if (!gpu && (!port_renderer_vulkan() || !gfx_lock))
        return;
    if (ncopies == sizeof copies / sizeof copies[0]) {
        static int warned;
        if (!warned++)
            port_log("gfx: more than %u EFB copies in a frame\n", ncopies);
        return;
    }
    Copy *k = &copies[ncopies++];
    memset(k, 0, sizeof *k);
    k->w = px(EFB_SCALE, c->src[2]), k->h = px(EFB_SCALE, c->src[3]);
    if (c->box)
        k->w /= 2, k->h /= 2;
    k->at = nbatches;
    k->text_at = ntext;
    k->fmt = c->fmt;
    k->box = c->box;
    k->clear = c->clear;
    /* in the 4:3 area, centered in a wide EFB */
    float off = (float)((EFB_W - px(EFB_SCALE, 640)) / 2);
    k->rect[0] = (c->src[0] * EFB_SCALE + off) / (float)EFB_W;
    k->rect[1] = c->src[1] / (float)EFB_LINES;
    k->rect[2] = ((c->src[0] + c->src[2]) * EFB_SCALE + off) / (float)EFB_W;
    k->rect[3] = (c->src[1] + c->src[3]) / (float)EFB_LINES;
    unsigned w = px(EFB_SCALE, c->src[2]), h = px(EFB_SCALE, c->src[3]);
    if (c->box)
        w /= 2, h /= 2;
    if (gpu && c->dest && c->size && w && h && copy_pipe)
        k->dst = gfx_tex_copy_target(c->dest, c->size, w, h);
}

/* the EFB region of a copy, converted to its format, into the copy's target */
void run_copy(GfxCmd *cmd, const Copy *k)
{
    if (!k->dst)
        return;
    GfxColorTarget color = {0};
    color.texture = gfx_gpu_sdl_texture(k->dst);
    color.load_op = SDL_GPU_LOADOP_DONT_CARE;
    color.store_op = SDL_GPU_STOREOP_STORE;
    GfxPass *pass = gfx_gpu_begin_render(cmd, &color, 1, NULL);
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    int hd_shadow = (k->fmt == 0x20u && port_dbg_menu_get_shadow_mode() == PORT_DBG_SHADOW_HD_SUN);
    GfxTextureSamplerBinding tb = {efb, (k->box || hd_shadow) ? copy_linear : copy_near};
    struct {
        unsigned mode[4];
        float rect[4];
    } copy_u = {{k->fmt, 0, 0, 0}, {k->rect[0], k->rect[1], k->rect[2], k->rect[3]}};
    if (hd_shadow) {
        float soft = port_dbg_menu_get_shadow_softness();
        if (soft < 0.0f) soft = 0.0f;
        if (soft > 6.0f) soft = 6.0f;
        unsigned sq = (unsigned)(soft * 100.0f + 0.5f);
        copy_u.mode[1] = sq > 0u ? sq : 1u;
    }
    gfx_gpu_push_vertex_uniform(cmd, 0, k->rect, sizeof k->rect);
    gfx_gpu_push_fragment_uniform(cmd, 0, &copy_u, sizeof copy_u);
    gfx_gpu_bind_pipeline(pass, copy_pipe);
    gfx_gpu_bind_fragment_samplers(pass, 0, &tb, 1);
#else
    GfxTextureSamplerBinding tb = {efb, k->box ? copy_linear : copy_near};
    unsigned mode[4] = {k->fmt, 0, 0, 0};
    gfx_gpu_push_vertex_uniform(cmd, 0, k->rect, sizeof k->rect);
    gfx_gpu_push_fragment_uniform(cmd, 0, mode, sizeof mode);
    gfx_gpu_bind_pipeline(pass, copy_pipe);
    gfx_gpu_bind_fragment_samplers(pass, 0, &tb, 1);
#endif
    gfx_gpu_draw(pass, 3, 1, 0, 0);
    gfx_gpu_end_render(pass);
}

/* Interleave the non-menu ImGui strings at their original draw position.
   LOAD on resumption also preserves the depth buffer for the next GX batch. */
void draw_text_batches(GfxCmd *cmd, GfxPass **pass,
                              GfxColorTarget *colors, unsigned color_count,
                              GfxColorTarget *color, GfxDepthTarget *depth,
                              const Frame *f, float alpha, unsigned from, unsigned to,
                              unsigned *text, unsigned text_end,
                              unsigned w, unsigned h, unsigned visible, float scale, int mrt)
{
    while (*text < text_end) {
        unsigned first = *text, at = SDL_clamp(f->text_at[first],from,to);
        draw_batches(cmd,*pass,f,alpha,from,at,w,h,scale,mrt);
        gfx_gpu_end_render(*pass);
        do { ++*text; } while (*text<text_end && f->text_at[*text]==f->text_at[first]);
        port_ui_ordered_text(cmd,(GfxTexture *)color->texture,w,h,visible,f->ordered_text+first,*text-first);
        for (unsigned i = 0; i < color_count; ++i)
            colors[i].load_op = SDL_GPU_LOADOP_LOAD;
        depth->load_op=SDL_GPU_LOADOP_LOAD;
        *pass=gfx_gpu_begin_render(cmd,colors,color_count,depth);
        from=at;
    }
    draw_batches(cmd,*pass,f,alpha,from,to,w,h,scale,mrt);
}

/* ---- half-resolution particle pass ----------------------------------------------------- */
int particle_half_enabled(void)
{
    static int enabled = -1;
    if (enabled < 0) {
        const char *value = SDL_getenv("ZOIDS_NATIVE_PARTICLES");
        enabled = !(value && !strcmp(value, "0"));
    }
    return enabled;
}

/* O4/O10 of the particle audit, game-side side culling (psDispParticles):
   dropping a particle removes a whole batch. The half-resolution particle runs
   regroup the batch list (>= 8 consecutive eligible batches), so the cull
   records every dropped particle as a ghost (port_gfx_particle_ghost) whose
   eligibility the run detection counts, keeping the grouping of the unculled
   list. The interpolated path mixes the previous camera's clip position into
   every vertex, and the FSR/upscaler path consumes the velocity target, whose
   cross-frame pairing is keyed on the shifted immediate stream; those two are
   still not provably pixel-identical with the cull, so it stays off. */
int port_particle_cull_safe(void)
{
    return !port_config_interpolate() && !port_upscale_temporal(port_config_upscaler()) &&
           !port_vk_fsr_active();
}

/* Called by psDispParticles for every particle its cull drops, in draw order.
   The renderer attaches the ghost to the next batch (or the frame's tail) so
   draw_world_range can count it as one batch of run length when its batch
   would have been eligible. */
void port_gfx_particle_ghost(int eligible)
{
    if (!particle_half_enabled())
        return;
    if (eligible) {
        if (ghost_break)
            ++ghost_run;
        else
            ++ghost_head;
    } else {
        ghost_break = 1;
        ghost_run = 0;
    }
}

/* ---- CPU profiler (ZOIDS_CPU_PROF=1) ---------------------------------------------------- */
/* Game logic (psDispParticles) runs on the game thread; the frame recording done by
   port_gfx_present_fsr_frame, draw_world_range and draw_batches runs on the window thread.
   The game thread adds its particle time and its game-frame count, and the window thread
   takes both when it logs one line every 120 presented frames, so those two sums live under
   a spinlock. Everything else here is touched only by the window thread. */
static SDL_SpinLock cpu_prof_lock;
static double cpu_prof_ptcl_ms;       /* game thread: psDispParticles() time in the window */
static unsigned cpu_prof_game_frames; /* game thread: game frames in the window */

/* From psDispParticles, per call: several calls make one game frame. */
void port_cpu_prof_add_ptcl(double ms)
{
    if (!port_cpu_prof_on())
        return;
    SDL_LockSpinlock(&cpu_prof_lock);
    cpu_prof_ptcl_ms += ms;
    SDL_UnlockSpinlock(&cpu_prof_lock);
}

/* From GXCopyDisp (port_gfx_copy_disp): one game frame became the displayed frame. */
void port_cpu_prof_game_frame(void)
{
    if (!port_cpu_prof_on())
        return;
    SDL_LockSpinlock(&cpu_prof_lock);
    ++cpu_prof_game_frames;
    SDL_UnlockSpinlock(&cpu_prof_lock);
}

static double cpu_prof_world_frame_ms;    /* draw_world_range() sum of the frame being recorded */
static double cpu_prof_window_world_ms;   /* the same, accumulated over the 120-frame window */
static double cpu_prof_window_total_ms;   /* port_gfx_present_fsr_frame() entry to exit */
static double cpu_prof_window_interval_ms;/* entry to previous entry */
static unsigned cpu_prof_window_batches;  /* f->nbatches of each drawn frame */
static unsigned cpu_prof_window_frames;
static double cpu_prof_last_entry_ns;

/* Window thread, at the exit of one presented frame. */
void cpu_prof_presented(double entry_ns, unsigned batches)
{
    cpu_prof_window_world_ms += cpu_prof_world_frame_ms;
    cpu_prof_world_frame_ms = 0.0;
    cpu_prof_window_total_ms += (port_cpu_prof_ns() - entry_ns) * 1e-6;
    if (cpu_prof_last_entry_ns > 0.0)
        cpu_prof_window_interval_ms += (entry_ns - cpu_prof_last_entry_ns) * 1e-6;
    cpu_prof_last_entry_ns = entry_ns;
    cpu_prof_window_batches += batches;
    if (++cpu_prof_window_frames < 120)
        return;
    double ptcl, game_frames;
    SDL_LockSpinlock(&cpu_prof_lock);
    ptcl = cpu_prof_ptcl_ms;
    game_frames = (double)cpu_prof_game_frames;
    cpu_prof_ptcl_ms = 0.0;
    cpu_prof_game_frames = 0;
    SDL_UnlockSpinlock(&cpu_prof_lock);
    const double frames = (double)cpu_prof_window_frames;
    SDL_Log("cpu-prof: ptcl=%.3fms rec_world=%.3fms rec_total=%.3fms batches=%.1f frame=%.3fms",
            game_frames > 0.0 ? ptcl / game_frames : 0.0,
            cpu_prof_window_world_ms / frames, cpu_prof_window_total_ms / frames,
            (double)cpu_prof_window_batches / frames, cpu_prof_window_interval_ms / frames);
    cpu_prof_window_frames = 0;
    cpu_prof_window_world_ms = cpu_prof_window_total_ms = cpu_prof_window_interval_ms = 0.0;
    cpu_prof_window_batches = 0;
}

void particle_half_release(void)
{
    if (gpu && particle_half_color)
        gfx_gpu_release_texture(gpu, particle_half_color);
    if (gpu && particle_half_depth)
        gfx_gpu_release_texture(gpu, particle_half_depth);
    if (gpu && particle_half_cov)
        gfx_gpu_release_texture(gpu, particle_half_cov);
    particle_half_color = particle_half_depth = particle_half_cov = NULL;
    particle_half_w = particle_half_h = 0;
}

void particle_half_fail(const char *what)
{
    if (particle_half_failed)
        return;
    particle_half_failed = 1;
    port_log("particles-half: disabled (%s): %s\n", what, SDL_GetError());
}

static int particle_half_eligible(const Batch *b, int mrt)
{
    unsigned blend = (b->key >> 9) & 3u;
    unsigned src = (b->key >> 11) & 7u;
    unsigned dst = (b->key >> 14) & 7u;
    return particle_half_enabled() && !particle_half_failed && mrt && efb_depth_sampleable &&
           !batch_is_capture(b) && b->kind == PORT_GFX_KIND_PARTICLE &&
           b->layer == PORT_GFX_LAYER_WORLD && blend == 1u && src == 4u &&
           (dst == 5u || dst == 1u) && ((b->key >> 8) & 1u) == 0u &&
           ((b->key >> 4) & 1u) != 0u;
}

static int particle_half_pipelines_ready(const Frame *f, unsigned first, unsigned end)
{
    for (unsigned i = first; i < end; ++i) {
        const Batch *b = &f->batches[i];
        unsigned key = b->key | (1u << 29);
        if (b->paint.control[2] > 0.0f && paint_fs)
            key |= 1u << 26;
        if (!pipeline(key)) {
            particle_half_fail("pipelines");
            return 0;
        }
    }
    return 1;
}

static void draw_particle_half_run(GfxCmd *cmd, GfxPass **pass,
                                   GfxColorTarget *colors, unsigned color_count,
                                   GfxDepthTarget *depth, const Frame *f, float alpha,
                                   unsigned first, unsigned end,
                                   int w, int h, float scale, int mrt)
{
    if (color_count != 4 || !particle_half_prepare() ||
        !particle_half_pipelines_ready(f, first, end)) {
        draw_batches(cmd, *pass, f, alpha, first, end, w, h, scale, mrt);
        return;
    }

    int ok = 0;
    gfx_gpu_end_render(*pass);

    GfxDepthTarget half_depth = {0};
    half_depth.texture = gfx_gpu_sdl_texture(particle_half_depth);
    half_depth.load_op = SDL_GPU_LOADOP_DONT_CARE;
    half_depth.store_op = SDL_GPU_STOREOP_STORE;
    half_depth.stencil_load_op = SDL_GPU_LOADOP_DONT_CARE;
    half_depth.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;

    float rect[4] = {0, 0, 1, 1};
    GfxPass *p = gfx_gpu_begin_render(cmd, NULL, 0, &half_depth);
    if (p) {
        GfxTextureSamplerBinding src = {efb_depth, copy_near};
        GfxViewport vp = {0, 0, (float)particle_half_w, (float)particle_half_h, 0, 1};
        GfxRect sc = {0, 0, (int)particle_half_w, (int)particle_half_h};
        gfx_gpu_bind_pipeline(p, particle_depth_pipe);
        gfx_gpu_bind_fragment_samplers(p, 0, &src, 1);
        gfx_gpu_push_vertex_uniform(cmd, 0, rect, sizeof rect);
        gfx_gpu_viewport(p, &vp);
        gfx_gpu_scissor(p, &sc);
        gfx_gpu_draw(p, 3, 1, 0, 0);
        gfx_gpu_end_render(p);
        ok = 1;
    }

    if (ok) {
        GfxColorTarget color[2] = {{0}};
        color[0].texture = gfx_gpu_sdl_texture(particle_half_color);
        color[0].clear_color = (SDL_FColor){0, 0, 0, 0};
        color[0].load_op = SDL_GPU_LOADOP_CLEAR;
        color[0].store_op = SDL_GPU_STOREOP_STORE;
        color[1].texture = gfx_gpu_sdl_texture(particle_half_cov);
        color[1].clear_color = (SDL_FColor){0, 0, 0, 0};
        color[1].load_op = SDL_GPU_LOADOP_CLEAR;
        color[1].store_op = SDL_GPU_STOREOP_STORE;
        half_depth.load_op = SDL_GPU_LOADOP_LOAD;
        p = gfx_gpu_begin_render(cmd, color, 2, &half_depth);
        if (p) {
            float jitter_x = world_jitter_x, jitter_y = world_jitter_y;
            world_jitter_x = jitter_x * 0.5f;
            world_jitter_y = jitter_y * 0.5f;
            particle_half_pipeline = 1;
            draw_batches(cmd, p, f, alpha, first, end,
                         (int)particle_half_w, (int)particle_half_h, scale * 0.5f, 0);
            particle_half_pipeline = 0;
            world_jitter_x = jitter_x;
            world_jitter_y = jitter_y;
            gfx_gpu_end_render(p);
        } else {
            ok = 0;
        }
    }

    if (ok) {
        GfxColorTarget targets[4];
        for (unsigned i = 0; i < color_count; ++i) {
            targets[i] = colors[i];
            targets[i].load_op = SDL_GPU_LOADOP_LOAD;
            targets[i].store_op = SDL_GPU_STOREOP_STORE;
        }
        p = gfx_gpu_begin_render(cmd, targets, color_count, NULL);
        if (p) {
            GfxTextureSamplerBinding src[4] = {
                {particle_half_color, copy_near},
                {efb_depth, copy_near},
                {particle_half_depth, copy_near},
                {particle_half_cov, copy_near}
            };
            GfxViewport vp = {0, 0, (float)EFB_W, (float)EFB_H, 0, 1};
            GfxRect sc = {0, 0, (int)EFB_W, (int)EFB_H};
            gfx_gpu_bind_pipeline(p, particle_composite_pipe);
            gfx_gpu_bind_fragment_samplers(p, 0, src, 4);
            gfx_gpu_push_vertex_uniform(cmd, 0, rect, sizeof rect);
            gfx_gpu_viewport(p, &vp);
            gfx_gpu_scissor(p, &sc);
            gfx_gpu_draw(p, 3, 1, 0, 0);
            gfx_gpu_end_render(p);
        } else {
            ok = 0;
        }
    }

    for (unsigned i = 0; i < color_count; ++i)
        colors[i].load_op = SDL_GPU_LOADOP_LOAD;
    depth->load_op = SDL_GPU_LOADOP_LOAD;
    *pass = gfx_gpu_begin_render(cmd, colors, color_count, depth);
    if (!ok) {
        if (*pass)
            draw_batches(cmd, *pass, f, alpha, first, end, w, h, scale, mrt);
    } else {
        ++particle_half_runs;
        particle_half_batches += end - first;
    }
}

static void draw_world_range_body(GfxCmd *cmd, GfxPass **pass,
                                  GfxColorTarget *colors, unsigned color_count,
                                  GfxDepthTarget *depth, const Frame *f, float alpha,
                                  unsigned from, unsigned to,
                                  int w, int h, float scale, int mrt)
{
    if (!particle_half_enabled()) {
        draw_batches(cmd, *pass, f, alpha, from, to, w, h, scale, mrt);
        return;
    }
    /* A ghost of the game's cull counts as one batch of run length when its
       batch would have been eligible; it draws nothing, so only the run
       boundaries and the >= 8 decision use it. */
    const int ghosts = particle_half_enabled() && !particle_half_failed && mrt &&
                       efb_depth_sampleable;
    unsigned segment = from;
    unsigned run_first = 0, run_last = 0, run_len = 0, run_ghosts = 0;
    int run_active = 0, run_real = 0;

#define HALF_RUN_FLUSH()                                                        \
    do {                                                                        \
        if (run_active && run_len >= 8 && run_real) {                           \
            draw_batches(cmd, *pass, f, alpha, segment, run_first, w, h, scale, \
                         mrt);                                                  \
            draw_particle_half_run(cmd, pass, colors, color_count, depth, f,    \
                                   alpha, run_first, run_last + 1, w, h, scale, \
                                   mrt);                                        \
            particle_half_ghosts += run_ghosts;                                 \
            segment = run_last + 1;                                             \
        }                                                                       \
        run_active = run_len = run_ghosts = run_real = 0;                       \
    } while (0)
#define HALF_GHOST_UNITS(n)                                                     \
    do {                                                                        \
        unsigned units = (n);                                                   \
        if (units) {                                                            \
            if (!run_active) {                                                  \
                run_active = 1;                                                 \
                run_len = run_ghosts = run_real = 0;                            \
            }                                                                   \
            run_len += units;                                                   \
            run_ghosts += units;                                                \
        }                                                                       \
    } while (0)

    for (unsigned i = from; i < to; ++i) {
        const Batch *b = &f->batches[i];
        if (ghosts) {
            HALF_GHOST_UNITS(b->ghost_head);
            if (b->ghost_break && run_active)
                HALF_RUN_FLUSH();
            HALF_GHOST_UNITS(b->ghost_run);
        }
        if (particle_half_eligible(b, mrt)) {
            if (!run_active) {
                run_active = 1;
                run_len = run_ghosts = run_real = 0;
            }
            if (!run_real) {
                run_first = i;
                run_real = 1;
            }
            run_last = i;
            ++run_len;
        } else if (run_active) {
            HALF_RUN_FLUSH();
        }
    }
    /* Ghosts after the last batch extend the run that ends there. */
    if (to == f->nbatches && ghosts)
        HALF_GHOST_UNITS(f->ghost_tail_head);
    HALF_RUN_FLUSH();
    if (segment < to)
        draw_batches(cmd, *pass, f, alpha, segment, to, w, h, scale, mrt);
#undef HALF_GHOST_UNITS
#undef HALF_RUN_FLUSH
}

/* The world batches of one range, timed for the CPU profiler (draw_batches and the
   half-resolution particle runs included). */
static void draw_world_range(GfxCmd *cmd, GfxPass **pass,
                             GfxColorTarget *colors, unsigned color_count,
                             GfxDepthTarget *depth, const Frame *f, float alpha,
                             unsigned from, unsigned to,
                             int w, int h, float scale, int mrt)
{
    if (!port_cpu_prof_on()) {
        draw_world_range_body(cmd, pass, colors, color_count, depth, f, alpha, from, to,
                              w, h, scale, mrt);
        return;
    }
    const double t0 = port_cpu_prof_ns();
    draw_world_range_body(cmd, pass, colors, color_count, depth, f, alpha, from, to,
                          w, h, scale, mrt);
    cpu_prof_world_frame_ms += (port_cpu_prof_ns() - t0) * 1e-6;
}

void draw_world_text_batches(GfxCmd *cmd, GfxPass **pass,
                                    GfxColorTarget *colors, unsigned color_count,
                                    GfxColorTarget *color, GfxDepthTarget *depth,
                                    const Frame *f, float alpha, unsigned from, unsigned to,
                                    unsigned *text, unsigned text_end,
                                    unsigned w, unsigned h, unsigned visible, float scale, int mrt)
{
    if (!particle_half_enabled()) {
        draw_text_batches(cmd, pass, colors, color_count, color, depth, f, alpha,
                          from, to, text, text_end, w, h, visible, scale, mrt);
        return;
    }
    while (*text < text_end) {
        unsigned first = *text, at = SDL_clamp(f->text_at[first], from, to);
        draw_world_range(cmd, pass, colors, color_count, depth, f, alpha, from, at,
                         (int)w, (int)h, scale, mrt);
        gfx_gpu_end_render(*pass);
        do { ++*text; } while (*text < text_end && f->text_at[*text] == f->text_at[first]);
        port_ui_ordered_text(cmd, (GfxTexture *)color->texture, w, h, visible,
                             f->ordered_text + first, *text - first);
        for (unsigned i = 0; i < color_count; ++i)
            colors[i].load_op = SDL_GPU_LOADOP_LOAD;
        depth->load_op = SDL_GPU_LOADOP_LOAD;
        *pass = gfx_gpu_begin_render(cmd, colors, color_count, depth);
        from = at;
    }
    draw_world_range(cmd, pass, colors, color_count, depth, f, alpha, from, to,
                     (int)w, (int)h, scale, mrt);
}

void particle_half_frame_tick(void)
{
    if (!particle_half_enabled())
        return;
    if (++particle_half_frame < 600)
        return;
    particle_half_frame = 0;
    port_log("particles-half: runs=%u batches=%u ghosts=%u\n", particle_half_runs,
             particle_half_batches, particle_half_ghosts);
    particle_half_runs = particle_half_batches = particle_half_ghosts = 0;
}

void draw_merge_frame_tick(void)
{
    if (!draw_merge_enabled)
        return;
    if (++draw_merge_frame_count < 600)
        return;
    draw_merge_frame_count = 0;
    port_log("draw-merge: batches=%llu draws=%llu\n", draw_merge_batches, draw_merge_draws);
    draw_merge_batches = draw_merge_draws = 0;
}

