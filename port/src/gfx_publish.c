#include "gfx_publish_internal.h"
#include "gfx_device_internal.h"
#include "gfx_draw_internal.h"
#include "gfx_frame_debug_internal.h"
#include "gfx_motion_internal.h"
#include "gfx_options_internal.h"
#include "gfx_particles_internal.h"
#include "gfx_pipeline_internal.h"
#include "gfx_post_internal.h"
#include "gfx_present_internal.h"
#include "gfx_record_internal.h"
#include "gfx_replay_internal.h"
#include "gfx_vtx_cache_internal.h"

#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdio.h>
#include "config_file.h"
#include "port_ui_game.h"
#include "port_game.h"
#include "vk/vk_fsr.h"
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
#include "port_debug_menu_bridge.h"
#endif

/* Default material for auto-painted zoids (ZOIDS_PAINT unset/auto). */
#define PAINT_AUTO_METAL 0.35f
#define PAINT_AUTO_ROUGH 0.45f
#define PAINT_AUTO_WEAR  0.20f
#define PAINT_AUTO_GREY_METAL 0.80f
#define PAINT_AUTO_GREY_ROUGH 0.30f
static int efb_clear = 1;
/* The title menu also draws the battle world. Keep its menu effects. */
static int recorded_battle;
#ifdef __ANDROID__
static int native_battle_hud;
void port_android_mark_hud(void) { native_battle_hud = 1; }
#endif
static int recorded_loading;
static PortBootProgress boot_progress;
void port_boot_progress(PortBootPhase phase, int done, int total)
{
    boot_progress = (PortBootProgress){phase, done, total};
}
void port_gfx_mark_loading(void)
{
    recorded_loading = 1;
}
void port_gfx_mark_battle(void)
{
    recorded_battle = !port_menu_scene_active();
}

/* Written by the game thread during the single main battle camera draw. */
static float post_camera_projection[7], post_camera_viewport[6];
static float post_camera_view[3][4];
static float focus_distance;

void port_gfx_set_focus_distance(float distance)
{
    focus_distance = distance;
}
static int post_camera_pending, post_camera_view_pending, post_camera_stage = -1;
void port_gfx_set_post_camera(const float projection[7], const float viewport[6])
{
    memcpy(post_camera_projection, projection, sizeof post_camera_projection);
    memcpy(post_camera_viewport, viewport, sizeof post_camera_viewport);
    post_camera_pending = 1;
    post_camera_view_pending = 0;
}
void port_gfx_set_post_camera_view(const float view[3][4], const float projection[7],
                                   const float viewport[6], int stage_id)
{
    memcpy(post_camera_view, view, sizeof post_camera_view);
    memcpy(post_camera_projection, projection, sizeof post_camera_projection);
    memcpy(post_camera_viewport, viewport, sizeof post_camera_viewport);
    post_camera_stage = stage_id;
    post_camera_pending = post_camera_view_pending = 1;
}
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
/* Keep smoke alive after the original animated effect has been purged. */
static float blast_sources[BLAST_LIMIT][4];
static unsigned blast_count;
static int blast_stage;

static void snapshot_blasts(Frame *f)
{
    memset(f->blasts, 0, sizeof f->blasts);
    if (!f->rain_valid || blast_stage != f->rain.stage_id) {
        blast_count = 0;
        return;
    }
    unsigned live = 0;
    for (unsigned i = 0; i < blast_count; ++i) {
        float age = f->rain.time - blast_sources[i][3];
        if (age < 0.0f || age >= 3.0f) continue;
        if (live != i) memcpy(blast_sources[live], blast_sources[i], sizeof *blast_sources);
        memcpy(f->blasts[live], blast_sources[live], 3*sizeof(float));
        f->blasts[live++][3] = fmaxf(age, 0.001f);
    }
    blast_count = live;
}
#endif

int port_gfx_blast(const float position[3])
{
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    PortDbgRainFrame camera;
    if (!port_config_post_fx() || !post_pipe || !post_linear || !efb_depth_sampleable ||
        !port_dbg_menu_read_rain_frame(&camera) || port_menu_scene_active())
        return 0;
    if (blast_stage != camera.stage_id) blast_count = 0;
    if (blast_count == BLAST_LIMIT) return 0;
    blast_stage = camera.stage_id;
    float *blast = blast_sources[blast_count++];
    memcpy(blast, position, 3*sizeof(float));
    blast[3] = camera.time;
    return 1;
#else
    return 0;
#endif
}

static PortGarageView recorded_garage;
static PortZoidGroundFrame recorded_zoid_ground;
void port_gfx_publish_zoid_ground(const PortZoidGroundFrame *frame)
{
    recorded_zoid_ground = frame ? *frame : (PortZoidGroundFrame){0};
    if (recorded_zoid_ground.count < 0)
        recorded_zoid_ground.count = 0;
    if (recorded_zoid_ground.count > PORT_ZOID_GROUND_MAX)
        recorded_zoid_ground.count = PORT_ZOID_GROUND_MAX;
}
static PortZoidFootstepFrame recorded_zoid_footsteps;
void port_gfx_publish_zoid_footsteps(const PortZoidFootstepFrame *frame)
{
    recorded_zoid_footsteps = frame ? *frame : (PortZoidFootstepFrame){0};
    if (recorded_zoid_footsteps.count < 0)
        recorded_zoid_footsteps.count = 0;
    if (recorded_zoid_footsteps.count > PORT_ZOID_FOOTSTEP_MAX)
        recorded_zoid_footsteps.count = PORT_ZOID_FOOTSTEP_MAX;
}
static unsigned garage_end_batch;
static int garage_boundary_published;
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
static PortDbgSkyFrame prev_sky_frame;
#endif
void port_gfx_publish_garage(const PortGarageView *view)
{
    recorded_garage = view ? *view : (PortGarageView){0};
    if (!garage_boundary_published) {
        garage_end_batch = view ? nbatches : 0;
        garage_boundary_published = 1;
    }
    if (view && view->valid)
        port_gfx_set_post_camera(view->projection, view->viewport);
}
int recording_shadow = -1;
static struct { unsigned first, end; int valid; } recorded_portrait, recorded_portrait_precache;
static int recording_portrait_mode;
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
static unsigned recorded_shadow_mask;
#endif
static unsigned long long requested_portrait_precache_hash;
static EnvCapture recorded_env;

void port_gfx_env_set(int face)
{
    if (recording_env >= 0)
        recorded_env.face[recording_env].end = nbatches;
    recording_env = face;
    if (face >= 0) {
        recorded_env.face[face].first = nbatches;
        recorded_env.mask |= 1u << face;
    }
}

void port_gfx_env_publish(unsigned generation) { recorded_env.generation = generation; }
void port_gfx_shadow_set(int cascade)
{
    recording_shadow = cascade;
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    if (cascade >= 0)
        recorded_shadow_mask |= 1u << cascade;
#endif
}
void port_gfx_portrait_set(int active)
{
    if (active) {
        recording_portrait_mode = active;
        if (active == 1) {
            recorded_portrait.first = nbatches;
            recorded_portrait.end = nbatches;
            recorded_portrait.valid = 1;
        } else if (active == 2) {
            recorded_portrait_precache.first = nbatches;
            recorded_portrait_precache.end = nbatches;
            recorded_portrait_precache.valid = 1;
        }
    } else if (recording_portrait_mode == 1 && recorded_portrait.valid) {
        recorded_portrait.end = nbatches;
        recording_portrait_mode = 0;
    } else if (recording_portrait_mode == 2 && recorded_portrait_precache.valid) {
        recorded_portrait_precache.end = nbatches;
        recording_portrait_mode = 0;
    }
}
void port_gfx_portrait_precache_hash(unsigned long long hash)
{
    requested_portrait_precache_hash = hash;
}
static unsigned long long stat_world, stat_2d; /* batches drawn in each layer */
static unsigned long long stat_particle, stat_effect; /* batches of each marked kind */
extern float port_sky_cloud_seed(void);
extern int port_battle_stage_id(void);
extern int port_battle_stage_indoor(void);
static void reset_lists(void)
{
    recorded_env = (EnvCapture){0};
    recording_env = -1;
    recorded_portrait.first = recorded_portrait.end = 0;
    recorded_portrait.valid = 0;
    recorded_portrait_precache.first = recorded_portrait_precache.end = 0;
    recorded_portrait_precache.valid = 0;
    recording_portrait_mode = 0;
    requested_portrait_precache_hash = 0;
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    recorded_shadow_mask = 0;
#endif
    recorded_garage = (PortGarageView){0};
    recorded_battle = 0;
#ifdef __ANDROID__
    native_battle_hud = 0;
#endif
    recorded_loading = 0;
    garage_end_batch = 0;
    garage_boundary_published = 0;
    post_camera_pending = 0;
    post_camera_view_pending = 0;
    post_camera_stage = -1;
    focus_distance = 0.0f;
    menu_ui_owner = NULL;
    generic_on=generic_group=generic_sequence=0;
    npictures = 0;
    recorded_shop_buy.count = 0;
    recorded_save_terminal.on = 0;
    recorded_entry_hud.mode = 0;
    recorded_setting_zoids.count = 0;
    recorded_detail_hud.kind = 0;
    memset(&picture_debug,0,sizeof picture_debug);
    pictures_occluded = 0;
    have_frame = 0;
    nverts = 0;
    gfx_begin_raw_frame();
    if (++raw_range_epoch == 0)
        ++raw_range_epoch;
    nxforms = 0;
    last_xform_gen = 0;
    nraw_occurrences = 0;
    if (raw_occurrence_table)
        memset(raw_occurrence_table, 0, (size_t)cap_raw_occurrence_table * sizeof *raw_occurrence_table);
    nbatches = 0;
    ghost_head = ghost_run = 0;
    ghost_break = 0;
    ntext = ui_text_mark = 0;
    ui_mark = -1;
    ntevs = 0;
    ncopies = 0;
}

/* frame pacing: frames that came more than 25 ms after the previous one (a 60 Hz frame is 16.7) */
static unsigned stat_hitches;
static double stat_worst_ms;

int fog_camera_inverse(const float view[3][4], const float projection[7],
                       const float viewport[6], float inv[3][4])
{
    const float (*v)[4] = view;
    float a=v[0][0], b=v[0][1], c=v[0][2];
    float d=v[1][0], e=v[1][1], f=v[1][2];
    float g=v[2][0], h=v[2][1], i=v[2][2];
    float det=a*(e*i-f*h)-b*(d*i-f*g)+c*(d*h-e*g);
    if (fabsf(det) <= 1e-8f || projection[0] != 0.0f || projection[3] == 0.0f ||
        viewport[2] <= 0.0f || viewport[3] <= 0.0f || viewport[4] == viewport[5])
        return 0;
    const float cofactors[3][3] = {
        {e*i-f*h,c*h-b*i,b*f-c*e},
        {f*g-d*i,a*i-c*g,c*d-a*f},
        {d*h-e*g,b*g-a*h,a*e-b*d}
    };
    for (int r = 0; r < 3; ++r) {
        for (int j = 0; j < 3; ++j)
            inv[r][j] = cofactors[r][j] / det;
        inv[r][3] = -(inv[r][0]*v[0][3] + inv[r][1]*v[1][3] + inv[r][2]*v[2][3]);
    }
    return 1;
}

#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
static void snapshot_fog_sun(Frame *f)
{
    const float fallback[3] = {0.4f, 0.75f, 0.5f};
    float *dir = f->fog_sun_dir;
    memcpy(dir, fallback, sizeof fallback);
    if (f->sky.active) {
        memcpy(dir, f->sky.ubo.sun_dir, sizeof f->fog_sun_dir);
        memcpy(f->fog_sun_color, f->sky.ubo.sun_col, sizeof f->fog_sun_color);
    } else {
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
        if (!port_dbg_menu_get_hd_shadow_params(dir, NULL, NULL, NULL))
            memcpy(dir, fallback, sizeof fallback);
#endif
        unsigned rgb = f->fog_misc[3];
        float lum = (0.2126f * (rgb & 255u) + 0.7152f * ((rgb >> 8) & 255u) +
                     0.0722f * ((rgb >> 16) & 255u)) / 255.0f;
        float strength = 0.10f + 0.90f * lum;
        f->fog_sun_color[0] = strength;
        f->fog_sun_color[1] = 0.94f * strength;
        f->fog_sun_color[2] = 0.84f * strength;
    }
    float len = sqrtf(dir[0]*dir[0] + dir[1]*dir[1] + dir[2]*dir[2]);
    if (!(len > 1e-4f)) {
        memcpy(dir, fallback, sizeof fallback);
        len = sqrtf(0.4f*0.4f + 0.75f*0.75f + 0.5f*0.5f);
    }
    for (int j = 0; j < 3; ++j)
        dir[j] /= len;
}
#endif

void port_gfx_copy_disp(int clear)
{
    static Uint64 prev_frame_ns;
    Uint64 frame_ns = SDL_GetTicksNS();
    static float post_camera_view_prev[3][4], post_camera_projection_prev[7], post_camera_viewport_prev[6];
    static float fog_inv_view_prev[3][4];
    static int post_camera_stage_prev = -1, post_camera_prev_valid, fog_camera_prev_valid;
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    double last_frame_ms = 0.0;
    static double wind_time;
#endif
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    static PortCsmFrame csm_prev;
#endif
#ifdef ENABLE_DEBUG_MENU
    static PortDbgRainFrame rain_prev;
#endif
    if (prev_frame_ns) {
        double ms = (frame_ns - prev_frame_ns) / 1e6;
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
        last_frame_ms = ms;
#endif
        if (ms > 25.0)
            stat_hitches++;
        if (ms > stat_worst_ms)
            stat_worst_ms = ms;
    }
    prev_frame_ns = frame_ns;
    frames++;
    port_cpu_prof_game_frame();
    if (!gpu && (!port_renderer_vulkan() || !gfx_lock)) {
        reset_lists();
        return;
    }
#ifdef ENABLE_DEBUG_MENU
    if (port_dbg_menu_is_open()) {
        PortDbgRenderStats rs = {0};
        unsigned ntex = 0, decoded = 0, hd = 0;
        unsigned long long tex_bytes = 0;
        gfx_tex_stats(&ntex, &tex_bytes, &decoded, &hd);
        rs.batches = nbatches;
        rs.vertices = nverts + nraw_verts;
        rs.copies = ncopies;
        rs.pipelines = npipes;
        rs.tex_count = ntex;
        rs.tex_kb = (unsigned)(tex_bytes >> 10);
        rs.frame_ms = (float)last_frame_ms;
        for (unsigned i = 0; i < nbatches; i++) {
            const Batch *b = &batches[i];
            if (b->layer == PORT_GFX_LAYER_WORLD) {
                rs.world_batches++;
                rs.world_vertices += b->count;
            } else {
                rs.ui2d_batches++;
                rs.ui2d_vertices += b->count;
            }
            if (b->kind == PORT_GFX_KIND_PARTICLE)
                rs.particle_batches++;
            else if (b->kind == PORT_GFX_KIND_EFFECT)
                rs.effect_batches++;
        }
        port_dbg_menu_publish_render_stats(&rs);
    }
#endif
    if (frames == 1 || frames % 600 == 0) {
        unsigned ntex, decoded, hd;
        unsigned long long tex_bytes;
        static Uint64 last_ticks;
        Uint64 now = SDL_GetTicksNS();
        double fps = last_ticks ? 600.0 * 1e9 / (double)(now - last_ticks) : 0.0;
        last_ticks = now;
        gfx_tex_stats(&ntex, &tex_bytes, &decoded, &hd);
        port_log("gfx: frame %ld (%.1f fps, %u frames over 25 ms, worst %.0f ms): %u batches, %u uploaded vertices, %u copies, %d pipelines, %llu primitives so far; "
                 "batches world %llu, 2D %llu, particles %llu, effects %llu; textures %u (%llu KB), %u decoded, %u replaced\n",
                 frames, fps, stat_hitches, stat_worst_ms, nbatches, nverts + nraw_verts, ncopies, npipes, stat_prims, stat_world, stat_2d, stat_particle, stat_effect, ntex, tex_bytes >> 10,
                 decoded, hd);
        unsigned draws[2][2] = {{0}}, verts[2][2] = {{0}};
        for (unsigned i = 0; i < nbatches; ++i) {
            const Batch *b = &batches[i];
            int shadow = b->shadow_cascade >= 0, raw = b->raw != 0;
            draws[shadow][raw]++;
            verts[shadow][raw] += b->count;
        }
        port_log("gfx: batches/vertices CPU %u/%u, GPU-TL %u/%u; CSM CPU %u/%u, GPU-TL %u/%u\n",
                 draws[0][0], verts[0][0], draws[0][1], verts[0][1],
                 draws[1][0], verts[1][0], draws[1][1], verts[1][1]);
        if (port_config_interpolate() && stat_match_total)
            port_log("gfx: interpolation: %.1f%% of vertices matched, latency %.1f ms\n",
                     100.0 * (double)stat_matched / (double)stat_match_total, latency * 1000.0 / TICKS_PER_SEC);
        stat_matched = stat_match_total = 0;
        stat_hitches = 0;
        stat_worst_ms = 0;
        if (tev_spec_enabled && frames % 600 == 0) {
            port_log("tev-spec: pipelines=%u specialized_batches=%llu general_batches=%llu "
                     "create_ms_total=%.3f create_ms_max=%.3f\n",
                     tev_spec_created, tev_spec_batches, tev_general_batches,
                     tev_spec_create_ms_total, tev_spec_create_ms_max);
            tev_spec_batches = tev_general_batches = 0;
        }
    }
    /* ZOIDS_GFX_DUMP=N: list frame N's batches (state key, scissor, first vertices) */
    static long dump_frame = -1;
    if (dump_frame < 0)
        dump_frame = getenv("ZOIDS_GFX_DUMP") ? atol(getenv("ZOIDS_GFX_DUMP")) : 0;
    int capture = g_port.capture_request; /* F12 */
    if (capture)
        g_port.capture_request = 0;
    if (frames == dump_frame || capture) {
        port_log("gfx: frame %ld, %u batches\n", frames, nbatches);
        for (unsigned i = 0; i < nbatches; i++) {
            const Batch *b = &batches[i];
            const PortGfxTev *t = &tevs[b->tev];
            port_log("batch %u: key 0x%05X scissor %u,%u %ux%u verts %u tex %u %u stages %u acmp %06X fog %X\n", i, b->key,
                     b->scissor[0], b->scissor[1], b->scissor[2], b->scissor[3], b->count, b->tex[0], b->tex[1],
                     t->misc[0], t->misc[1], t->misc[2]);
            port_log("   fog %.3f..%.3f color %08X dst alpha %X\n", t->fog[0], t->fog[1], t->misc[3], t->misc[2] >> 8);
            port_log("   maps %u %u %u %u %u %u %u %u", b->tex[0], b->tex[1], b->tex[2], b->tex[3], b->tex[4], b->tex[5],
                     b->tex[6], b->tex[7]);
            for (unsigned m = 0; m < PORT_GFX_TEX_MAPS; m++)
                if (b->tex[m] && gfx_tex_binding(b->tex[m]).texture && gfx_tex_is_copy(b->tex[m]))
                    port_log(" (map %u: EFB copy)", m);
            port_log("\n");
            if (b->count) {
                const PortGfxVertex *v = &verts[b->first];
                for (unsigned k = 0; k < PORT_GFX_TEX_COORDS; k++)
                    port_log("   tc%u %.3f %.3f %.3f\n", k, v->tc[k][0], v->tc[k][1], v->tc[k][2]);
            }
            port_log("   regs %d,%d,%d,%d %d,%d,%d,%d %d,%d,%d,%d %d,%d,%d,%d konst %02X%02X%02X%02X %02X%02X%02X%02X "
                     "%02X%02X%02X%02X %02X%02X%02X%02X\n",
                     t->reg[0][0], t->reg[0][1], t->reg[0][2], t->reg[0][3], t->reg[1][0], t->reg[1][1], t->reg[1][2],
                     t->reg[1][3], t->reg[2][0], t->reg[2][1], t->reg[2][2], t->reg[2][3], t->reg[3][0], t->reg[3][1],
                     t->reg[3][2], t->reg[3][3], t->konst[0][0], t->konst[0][1], t->konst[0][2], t->konst[0][3],
                     t->konst[1][0], t->konst[1][1], t->konst[1][2], t->konst[1][3], t->konst[2][0], t->konst[2][1],
                     t->konst[2][2], t->konst[2][3], t->konst[3][0], t->konst[3][1], t->konst[3][2], t->konst[3][3]);
            for (unsigned k = 0; k < t->misc[0] && k < 16; k++)
                port_log("   stage %u: in %08X op %08X order %04X\n", k, t->stage[k][0], t->stage[k][1], t->stage[k][2]);
            for (unsigned k = 0; k < b->count && k < 4; k++) {
                const PortGfxVertex *v = &verts[b->first + k];
                port_log("   pos %8.3f %8.3f %8.3f %8.3f  rgba %02X%02X%02X%02X %02X%02X%02X%02X tc0 %.3f %.3f %.3f\n",
                         v->pos[0], v->pos[1], v->pos[2], v->pos[3], v->color[0][0], v->color[0][1], v->color[0][2],
                         v->color[0][3], v->color[1][0], v->color[1][1], v->color[1][2], v->color[1][3], v->tc[0][0],
                         v->tc[0][1], v->tc[0][2]);
            }
        }
    }
    /* The 2D layer is what is drawn after the last world batch (menus, HUD, fades): it goes
       onto a copy of the world at the display's resolution, with its own blending. 2D drawn
       before or between world batches stays in the world, so the drawing order (and what
       covers what) is the game's. */
    unsigned split = 0;
    int world_interp_cut = 0;
    for (unsigned i = 0; i < nbatches; i++) {
        if (!batch_is_capture(&batches[i]) && batches[i].layer == PORT_GFX_LAYER_WORLD) {
            split = i + 1;
            world_interp_cut |= batches[i].interp_cut != 0;
        }
    }
    if (recorded_garage.active && split && garage_end_batch <= nbatches)
        split = SDL_max(split, garage_end_batch);
    stat_world += split;
    for (unsigned i = 0; i < nbatches; i++)
        stat_particle += batches[i].kind == PORT_GFX_KIND_PARTICLE, stat_effect += batches[i].kind == PORT_GFX_KIND_EFFECT;
    stat_2d += nbatches - split;

    match_previous();
    static unsigned bad_shots;
    int bad_shot = getenv("ZOIDS_INTERP_FIND_BAD") && legacy_bad_edges && frames >= 6900 && bad_shots < 3;
    if (bad_shot)
        bad_shots++;
    if (bad_shot || (getenv("ZOIDS_INTERP_TRACE") && frames == atol(getenv("ZOIDS_INTERP_TRACE")))) {
        char path[1024];
        snprintf(path, sizeof path, "%s/frame_%05ld_vertices.bin",
                 g_port.shot_dir ? g_port.shot_dir : ".", frames);
        FILE *dump = fopen(path, "wb");
        if (dump) {
            unsigned header[4] = {nbatches, nverts, sizeof(Batch), sizeof(PortGfxVertex)};
            fwrite(header, sizeof header, 1, dump);
            fwrite(batches, sizeof *batches, nbatches, dump);
            fwrite(verts, sizeof *verts, nverts, dump);
            fwrite(prevpos, sizeof *prevpos, nverts, dump);
            if (legacypos && getenv("ZOIDS_INTERP_COMPARE"))
                fwrite(legacypos, sizeof *legacypos, nverts, dump);
            fclose(dump);
        }
    }

    /* the oldest slot the window is not drawing (it draws one at a time) */
    SDL_LockMutex(gfx_lock);
    Frame *f = NULL;
    for (int i = 0; i < NSLOTS; i++)
        if (!slots[i].busy && (!f || slots[i].serial < f->serial))
            f = &slots[i];
    f->serial = 0;
    memcpy(f->pictures,pictures,npictures*sizeof *pictures);
    f->npictures = npictures;
    f->shop_buy = recorded_shop_buy;
    f->save_terminal = recorded_save_terminal;
    f->entry_hud = recorded_entry_hud;
    f->setting_zoids = recorded_setting_zoids;
    f->detail_hud = recorded_detail_hud;
    f->picture_debug=picture_debug;
    struct PortPictureDebug *d=&f->picture_debug;
    f->generic_background=0;
    for(int i=0;i<npictures;i++) {
        const struct PortPicture *p=&pictures[i];
        if(p->layer==PIC_BACKGROUND) f->generic_background=1;
        if(!p->generic || (i && p->generic==pictures[i-1].generic)) continue;
        int j=0;
        while(j<d->generic_count && strcmp(p->owner,d->generic[j].owner)) j++;
        if(j==12) continue;
        if(j==d->generic_count) {
            SDL_strlcpy(d->generic[j].owner,p->owner,sizeof d->generic[j].owner);
            d->generic_count++;
        }
        d->generic[j].groups++; d->generic[j].anchors[p->side+1]++;
    }
    for(unsigned i=0;i<nbatches;i++) {
        if(!batch_is_2d_ui(&batches[i], i, split)) continue;
        d->game2d++;
        int j=0;
        while(j<d->sources && strcmp(d->source[j].name,batches[i].owner)) j++;
        if(j==12) continue;
        if(j==d->sources) { strcpy(d->source[j].name,batches[i].owner); d->sources++; }
        d->source[j].count++;
    }
    SDL_UnlockMutex(gfx_lock);

    f->batches = grow(f->batches, &f->cap_batches, nbatches + 1, sizeof *f->batches);
    memcpy(f->batches, batches, nbatches * sizeof *batches);
    f->nbatches = nbatches;
    f->ghost_tail_head = ghost_head;
    f->portrait_first = recorded_portrait.first;
    f->portrait_end = recorded_portrait.end;
    f->portrait_valid = recorded_portrait.valid && recorded_portrait.end > recorded_portrait.first;
    f->portrait_hash = requested_portrait_hash;
    f->portrait_precache_first = recorded_portrait_precache.first;
    f->portrait_precache_end = recorded_portrait_precache.end;
    f->portrait_precache_valid = recorded_portrait_precache.valid &&
        recorded_portrait_precache.end > recorded_portrait_precache.first;
    f->portrait_precache_hash = requested_portrait_precache_hash;
    f->garage = recorded_garage;
    f->battle_scene = recorded_battle;
#ifdef __ANDROID__
    f->native_battle_hud = native_battle_hud;
#endif
    f->loading_screen = recorded_loading;
    f->boot = recorded_loading ? boot_progress : (PortBootProgress){0};
    /* FARM keeps the selected lens tint without emitting light or bloom. */
    f->visor_emission = f->garage.active ? 0.0f : port_game_visor_emission();
    if (post_camera_view_pending && post_camera_stage == PORT_STAGE_CREDITS)
        f->visor_emission = 0.85f;
    f->zoid_ground = recorded_zoid_ground;
    f->zoid_footsteps = recorded_zoid_footsteps;
    f->garage.depth_valid = f->garage.valid && post_camera_pending && split != 0;
    unsigned first = 0, last_copy_at = 0;
    for (unsigned k = 0; k < ncopies; ++k) {
        if (copies[k].clear)
            first = copies[k].at;
        last_copy_at = copies[k].at;
    }
    unsigned end = SDL_min(nbatches, SDL_max(split, last_copy_at));
    unsigned world_z_end = SDL_min(end, garage_end_batch);
    int world_z_write = 0, ui_z_write = 0;
    for (unsigned i = first; i < world_z_end; ++i) {
        const Batch *b = &batches[i];
        if (!batch_is_capture(b) && b->layer == PORT_GFX_LAYER_WORLD &&
            (b->key & (1u << 8)))
            world_z_write = 1;
    }
    /* The EFB can also contain batches after the garage boundary when a copy
       or later world geometry extends it. Validate all writes into that EFB. */
    for (unsigned i = first; i < end; ++i) {
        const Batch *b = &batches[i];
        if (!batch_is_capture(b) && b->layer == PORT_GFX_LAYER_2D &&
            (b->key & (1u << 8)))
            ui_z_write = 1;
    }
    if (first >= garage_end_batch || !world_z_write || ui_z_write)
        f->garage.depth_valid = 0;
    if (ui_mark >= 0 && (unsigned)ui_mark < split)
        f->garage.depth_valid = 0;
    for (unsigned i = 0; i < ntext; ++i)
        if (text_at[i] < end)
            f->garage.depth_valid = 0;
    for (unsigned k = 0; k < ncopies; ++k)
        for (unsigned i = 0; i < ntext; ++i)
            if (i < copies[k].text_at)
                f->garage.depth_valid = 0;
    if (port_gfx_widen() > 1.001f && f->garage.widen == 1.0f)
        f->garage.depth_valid = 0;
    if (garage_fx_log_enabled() && recorded_garage.active) {
        static unsigned garage_log_frames;
        if (++garage_log_frames % 60u == 0u)
            SDL_Log("garage-depth: active=%d valid=%d depth_valid=%d garage_end_batch=%u split=%u ui_mark=%d first=%u end=%u world_z_write=%d ui_z_write=%d ntext=%u",
                    f->garage.active, f->garage.valid, f->garage.depth_valid,
                    garage_end_batch, split, ui_mark, first, end,
                    world_z_write, ui_z_write, ntext);
    }
    f->env = recorded_env;
    f->xforms = grow(f->xforms, &f->cap_xforms, nxforms + 1, sizeof *f->xforms);
    memcpy(f->xforms, xforms, nxforms * sizeof *xforms);
    f->nxforms = nxforms;
    f->prev_xforms = grow(f->prev_xforms, &f->cap_prev_xforms, nlast_raw_xforms + 1, sizeof *f->prev_xforms);
        memcpy(f->prev_xforms, last_raw_xforms, nlast_raw_xforms * sizeof *last_raw_xforms);
        f->nprev_xforms = nlast_raw_xforms;
    save_raw_xforms();
    f->tevs = grow(f->tevs, &f->cap_tevs, ntevs + 1, sizeof *f->tevs);
    memcpy(f->tevs, tevs, ntevs * sizeof *tevs);
    f->ntevs = ntevs;
    f->binds = grow(f->binds, &f->cap_binds, (nbatches + 1) * PORT_GFX_TEX_MAPS, sizeof *f->binds);
    for (unsigned i = 0; i < nbatches; i++) {
        Batch *pb = &f->batches[i];
        pb->paint.control[2] = 0;
        pb->paint.control[3] = pb->raw != 0;
        if (batches[i].shadow_cascade >= 0 && shadow_fs && (batches[i].raw ? shadow_raw_vs : shadow_vs) &&
            port_tev_alpha_always_passes(f->tevs[batches[i].tev].misc[1])) {
            memset(&f->binds[i * PORT_GFX_TEX_MAPS], 0, PORT_GFX_TEX_MAPS * sizeof *f->binds);
            continue;
        }
        if (paint_fs && pb->paint_pack == PAINT_PACK_EQUIPMENT &&
            pb->env_face < 0 && pb->shadow_cascade < 0) {
            /* Bit 8 selects the paint shader without sampling body masks on
               any of the eight native texture units. Keep native TEV alpha. */
            pb->paint.control[2] = 256.f;
            for (int k = 0; k < PAINT_LAYERS; ++k)
                pb->paint_layers[k] = sdl_tex_binding(0);
        }
        for (unsigned m = 0; m < PORT_GFX_TEX_MAPS; m++) {
            unsigned tex = batches[i].tex[m];
            f->binds[i * PORT_GFX_TEX_MAPS + m] =
                sdl_tex_binding(batches[i].env_face >= 0 && gfx_tex_is_copy(tex) ? 0 : tex);
            if (paint_fs && pb->paint_pack == PAINT_PACK_AUTO && pb->kind == PORT_GFX_KIND_ZOID &&
                pb->layer == PORT_GFX_LAYER_WORLD && pb->env_face < 0 && pb->shadow_cascade < 0) {
                int ap, av; float cols[8][3];
                if (gfx_tex_paint_auto(tex, &ap, &av) && port_paint_variant_colors(ap, av, cols)) {
                    for (int c = 0; c < 8; c++) {
                        for (int q = 0; q < 3; q++) pb->paint.color[c][q] = cols[c][q] / 255.f;
                        float r = cols[c][0] / 255.f, g = cols[c][1] / 255.f, b = cols[c][2] / 255.f;
                        float mx = r > g ? (r > b ? r : b) : (g > b ? g : b);
                        float mn = r < g ? (r < b ? r : b) : (g < b ? g : b);
                        float sat = mx > 0.f ? (mx - mn) / mx : 0.f;
                        float lum = .299f * r + .587f * g + .114f * b;
                        int grey = sat < .18f && lum > .22f;
                        pb->paint.color[c][3] = grey ? PAINT_AUTO_GREY_METAL : PAINT_AUTO_METAL;
                        pb->paint.rough[c / 4][c % 4] = grey ? PAINT_AUTO_GREY_ROUGH : PAINT_AUTO_ROUGH;
                    }
                    pb->paint.control[1] = 1.f;
                    pb->paint.control[0] = PAINT_AUTO_WEAR;   /* light scratches */
                    pb->paint.control[3] += 2.f;   /* auto: keep original texture colour */
                    pb->paint_pack = ap;
                }
            }
            if (paint_fs && pb->paint_pack != PAINT_PACK_EQUIPMENT && f->visor_emission > 0.f && pb->kind == PORT_GFX_KIND_ZOID &&
                pb->layer == PORT_GFX_LAYER_WORLD && pb->env_face < 0 && pb->shadow_cascade < 0 &&
                pb->paint.visor[3] == 0.f) {
                int pack, variant;
                if (gfx_tex_paint_auto(tex, &pack, &variant) &&
                    (pb->paint_pack == pack || pb->paint_pack < 0) &&
                    port_paint_apply_auto_visor(pack, &pb->paint)) {
                    if (pb->paint_pack < 0)
                        pb->paint.control[3] += 4.f; /* visor alone, keep original material */
                    pb->paint_pack = pack;
                }
            }
            /* Garage portraits are offscreen 3D draws recorded during the menu layer. */
            if (paint_fs && (pb->layer == PORT_GFX_LAYER_WORLD || pb->portrait) &&
                pb->env_face < 0 && pb->shadow_cascade < 0 &&
                gfx_tex_paint(tex, pb->paint_pack, pb->paint.palette_mode > 0, pb->paint_layers,
                              &f->binds[i * PORT_GFX_TEX_MAPS + m]))
                pb->paint.control[2] += (float)(1u << m);
        }
    }
    memcpy(f->copies, copies, ncopies * sizeof *copies);
    f->ncopies = ncopies;
    if (PORT_IS_VS3) {
        /* Resolve copy consumers on the game thread, while texture bindings are live.
           A copy can include earlier segments if intervening copies did not clear the EFB. */
        for (unsigned k = 0; k < ncopies; k++) {
            const Copy *copy = &f->copies[k];
            if (!copy->dst)
                continue;
            unsigned end = nbatches;
            for (unsigned next = k + 1; next < ncopies; next++)
                if (f->copies[next].dst == copy->dst) {
                    end = SDL_min(end, f->copies[next].at);
                    break;
                }
            int sampled = 0;
            for (unsigned i = copy->at; i < end && !sampled; i++) {
                if (batches[i].env_face >= 0)
                    continue;
                for (unsigned m = 0; m < PORT_GFX_TEX_MAPS; m++)
                    if (f->binds[i * PORT_GFX_TEX_MAPS + m].texture == gfx_gpu_sdl_texture(copy->dst) &&
                        gfx_tex_is_copy(batches[i].tex[m])) {
                        sampled = 1;
                        break;
                    }
            }
            if (sampled) {
                unsigned first = k;
                while (first && !f->copies[first - 1].clear)
                    --first;
                for (unsigned j = first; j <= k; j++)
                    f->copies[j].current_positions = 1;
            }
        }
    }
    f->nverts = nverts;
    f->split = split;
    f->ui_mark = ui_mark;
    f->scene_fade_generation = SDL_GetAtomicInt(&scene_fade_recorded);
    {
        static unsigned fog_history_epoch;
        if (world_interp_cut)
            ++fog_history_epoch;
        f->fog_history_epoch = fog_history_epoch;
    }
    f->ui_text_mark = ui_text_mark;
    f->ntext = ntext;
    memcpy(f->ordered_text,ordered_text,ntext*sizeof *ordered_text);
    memcpy(f->text_at,text_at,ntext*sizeof *text_at);
    f->efb_clear = efb_clear;
    memcpy(f->clear_rgba, clear_rgba, sizeof clear_rgba);
    memset(f->fog, 0, sizeof f->fog);
    memset(f->fog_misc, 0, sizeof f->fog_misc);
    memset(f->post_camera_view, 0, sizeof f->post_camera_view);
    memset(f->post_camera_view_prev, 0, sizeof f->post_camera_view_prev);
    memset(f->post_projection, 0, sizeof f->post_projection);
    memset(f->post_viewport, 0, sizeof f->post_viewport);
    f->post_camera_valid = !f->garage.active && post_camera_pending && post_camera_view_pending;
    f->post_camera_stage = post_camera_stage;
    f->focus_distance = f->post_camera_valid ? focus_distance : 0.0f;
    if (post_camera_pending) {
        memcpy(f->post_projection, post_camera_projection, sizeof f->post_projection);
        memcpy(f->post_viewport, post_camera_viewport, sizeof f->post_viewport);
        if (post_camera_view_pending)
            memcpy(f->post_camera_view, post_camera_view, sizeof f->post_camera_view);
    }
    f->has_post_camera_prev = f->post_camera_valid && post_camera_prev_valid && !world_interp_cut &&
        f->post_camera_stage == post_camera_stage_prev &&
        post_camera_continuous(f->post_projection, post_camera_projection_prev,
                               f->post_viewport, post_camera_viewport_prev);
    if (f->post_camera_valid && f->has_post_camera_prev)
        memcpy(f->post_camera_view_prev, post_camera_view_prev, sizeof f->post_camera_view_prev);
    else
        memset(f->post_camera_view_prev, 0, sizeof f->post_camera_view_prev);
    post_camera_prev_valid = f->post_camera_valid;
    if (f->post_camera_valid) {
        memcpy(post_camera_view_prev, f->post_camera_view, sizeof post_camera_view_prev);
        memcpy(post_camera_projection_prev, f->post_projection, sizeof post_camera_projection_prev);
        memcpy(post_camera_viewport_prev, f->post_viewport, sizeof post_camera_viewport_prev);
        post_camera_stage_prev = f->post_camera_stage;
    }
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    f->rain = (PortDbgRainFrame){0};
    f->rain_valid = !f->garage.active && port_dbg_menu_read_rain_frame(&f->rain);
    snapshot_blasts(f);
    f->drift.count = 0;
    if (f->rain_valid) drift_snapshot(&f->drift);
#endif
    {
        enum { FOG_BUCKETS = 1024 };
        unsigned slots[FOG_BUCKETS] = {0}, counts[FOG_BUCKETS] = {0};
        unsigned best = 0, best_count = 0;
        for (unsigned i = 0; i < nbatches; ++i) {
            const Batch *b = &batches[i];
            if (b->layer != PORT_GFX_LAYER_WORLD || batch_is_capture(b) || b->tev >= ntevs)
                continue;
            const PortGfxTev *t = &tevs[b->tev];
            if ((t->misc[2] & 7u) < 2u) continue;
            unsigned hash = 2166136261u;
            const unsigned char *bytes = (const unsigned char *)&t->misc[2];
            for (unsigned j = 0; j < sizeof(t->misc[2]) + sizeof(t->misc[3]) + sizeof(t->fog); ++j)
                hash = (hash ^ bytes[j]) * 16777619u;
            unsigned bucket = hash % FOG_BUCKETS;
            for (unsigned probe = 0; probe < FOG_BUCKETS; ++probe) {
                unsigned slot = (bucket + probe) % FOG_BUCKETS;
                if (!slots[slot]) {
                    slots[slot] = b->tev + 1;
                    counts[slot] = 1;
                    if (best_count < 1) best = b->tev, best_count = 1;
                    break;
                }
                const PortGfxTev *q = &tevs[slots[slot] - 1];
                if (q->misc[2] == t->misc[2] && q->misc[3] == t->misc[3] &&
                    memcmp(q->fog, t->fog, sizeof t->fog) == 0) {
                    if (++counts[slot] > best_count)
                        best = slots[slot] - 1, best_count = counts[slot];
                    break;
                }
            }
        }
        if (best_count) {
            f->fog[0] = tevs[best].fog[0]; f->fog[1] = tevs[best].fog[1];
            f->fog[2] = tevs[best].fog[2]; f->fog[3] = tevs[best].fog[3];
            f->fog_misc[2] = tevs[best].misc[2]; f->fog_misc[3] = tevs[best].misc[3];
            static int logged_stage = -999999;
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
            int stage = f->rain.stage_id;
#else
            int stage = f->post_camera_stage;
#endif
            if (stage != logged_stage) {
                port_log("fog: stage %d type %u start %.3f end %.3f near %.3f far %.3f color #%02X%02X%02X (world batches %u)\n",
                    stage, f->fog_misc[2] & 7u, f->fog[0], f->fog[1], f->fog[2], f->fog[3],
                    f->fog_misc[3] & 255u, (f->fog_misc[3] >> 8) & 255u,
                    (f->fog_misc[3] >> 16) & 255u, best_count);
                logged_stage = stage;
            }
        }
    }
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    if (f->garage.active)
        memset(&f->sky, 0, sizeof f->sky);
    else
        port_dbg_menu_read_sky_frame(&f->sky);
#endif
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    /* Pair CSM data with the recorded batches in both production and debug. */
    f->csm = (PortCsmFrame){0};
    if (recorded_shadow_mask &&
        (!port_csm_read_frame(&f->csm) || f->csm.update_mask != recorded_shadow_mask))
        f->csm.active = 0;
    f->csm_prev = csm_prev;
    f->has_csm_prev = port_config_interpolate() && !world_interp_cut &&
        f->csm.active && csm_prev.active && f->csm.generation == csm_prev.generation &&
        f->csm.widen == csm_prev.widen &&
        post_camera_continuous(f->csm.gx_projection, csm_prev.gx_projection,
                               f->csm.gx_viewport, csm_prev.gx_viewport);
    csm_prev = f->csm;
#endif
#ifdef ENABLE_DEBUG_MENU
    f->fog_camera_valid = f->rain_valid &&
        fog_camera_inverse(f->rain.view, f->rain.projection, f->rain.viewport, f->fog_inv_view);
    memcpy(f->fog_inv_view_prev, fog_inv_view_prev, sizeof fog_inv_view_prev);
    f->has_fog_prev = port_config_interpolate() && !world_interp_cut &&
        f->fog_camera_valid && fog_camera_prev_valid &&
        f->rain.stage_id == rain_prev.stage_id &&
        post_camera_continuous(f->rain.projection, rain_prev.projection, f->rain.viewport, rain_prev.viewport);
    fog_camera_prev_valid = f->fog_camera_valid;
    rain_prev = f->rain;
    if (f->fog_camera_valid)
        memcpy(fog_inv_view_prev, f->fog_inv_view, sizeof fog_inv_view_prev);
#else
    f->fog_camera_valid = f->post_camera_valid &&
        fog_camera_inverse(f->post_camera_view, f->post_projection, f->post_viewport, f->fog_inv_view);
    memcpy(f->fog_inv_view_prev, fog_inv_view_prev, sizeof fog_inv_view_prev);
    f->has_fog_prev = port_config_interpolate() && !world_interp_cut && f->fog_camera_valid &&
        fog_camera_prev_valid && f->has_post_camera_prev;
    fog_camera_prev_valid = f->fog_camera_valid;
    if (f->fog_camera_valid)
        memcpy(fog_inv_view_prev, f->fog_inv_view, sizeof fog_inv_view_prev);
#endif
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
#ifdef ENABLE_DEBUG_MENU
    f->volfog_density = !f->garage.active &&
        efb_depth_sampleable && post_pipe && post_linear && port_config_post_fx() &&
        (f->fog_camera_valid || f->csm.active) && (f->fog_misc[2] & 7u) >= 2u &&
        port_dbg_menu_get_volumetric_fog() ? port_dbg_menu_get_fog_density() : 0.0f;
#else
    /* Release owns this toggle in config.c; 1.0 matches the debug default. */
    f->volfog_density = !f->garage.active &&
        efb_depth_sampleable && post_pipe && post_linear && port_config_post_fx() &&
        f->fog_camera_valid && (f->fog_misc[2] & 7u) >= 2u &&
        port_config_volumetric_fog() ? 1.0f : 0.0f;
#endif
    snapshot_fog_sun(f);
    /* Keep the cloud clock continuous, while rain adds its established speed-up. */
    double rain_speed = 1.0;
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    rain_speed += 3.0 * f->rain.intensity;
#endif
    wind_time += last_frame_ms * 0.001 * rain_speed *
                 (f->sky.active ? f->sky.ubo.horizon_col[3] : 1.0f);
    f->fog_wind_time = (float)wind_time;
    f->sky.ubo.cam_up[3] = f->fog_wind_time + port_sky_cloud_seed();
    f->sky.ubo.horizon_col[3] = 1.0f;
    f->sky_prev = prev_sky_frame;
    f->has_sky_prev = (prev_sky_frame.active && f->sky.active && prev_sky_frame.stage_id == f->sky.stage_id) ? 1 : 0;
    prev_sky_frame = f->sky;
#endif
    {
        static int trace_enabled = -1;
        if (trace_enabled < 0) {
            const char *trace = SDL_getenv("ZOIDS_CAMERA_TRACE");
            trace_enabled = trace && !strcmp(trace, "1");
        }
        if (trace_enabled && (world_interp_cut || frames % 120 == 0))
            port_log("camera-prof: frame=%ld valid=%d stage=%d cut=%d epoch=%u view0=%.5f,%.5f,%.5f,%.5f view1=%.5f,%.5f,%.5f,%.5f view2=%.5f,%.5f,%.5f,%.5f projection=%.5f,%.5f,%.5f,%.5f\n",
                frames, f->fog_camera_valid, f->post_camera_stage, world_interp_cut, f->fog_history_epoch,
                f->post_camera_view[0][0], f->post_camera_view[0][1], f->post_camera_view[0][2], f->post_camera_view[0][3],
                f->post_camera_view[1][0], f->post_camera_view[1][1], f->post_camera_view[1][2], f->post_camera_view[1][3],
                f->post_camera_view[2][0], f->post_camera_view[2][1], f->post_camera_view[2][2], f->post_camera_view[2][3],
                f->post_projection[1], f->post_projection[3], f->post_projection[5], f->post_projection[6]);
    }
    efb_clear = clear != 0;

    if (gpu) {
    if (nverts > f->vcap) {
        if (f->vbuf)
            gfx_gpu_release_buffer(gpu, f->vbuf), gfx_gpu_release_buffer(gpu, f->pbuf);
        if (f->vt)
            gfx_gpu_release_transfer(gpu, f->vt), gfx_gpu_release_transfer(gpu, f->pt);
        f->vcap = 16384;
        while (f->vcap < nverts)
            f->vcap *= 2;
        GfxBufferInfo bci = {SDL_GPU_BUFFERUSAGE_VERTEX, f->vcap * (Uint32)sizeof(PortGfxVertex), 0};
        f->vbuf = gfx_gpu_create_buffer(gpu, &bci);
        bci.size = f->vcap * 16;
        f->pbuf = gfx_gpu_create_buffer(gpu, &bci);
        GfxTransferInfo tci = {SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, f->vcap * (Uint32)sizeof(PortGfxVertex)};
        f->vt = gfx_gpu_create_transfer(gpu, &tci);
        tci.size = f->vcap * 16;
        f->pt = gfx_gpu_create_transfer(gpu, &tci);
        if (!f->vbuf || !f->pbuf || !f->vt || !f->pt)
            port_fatal("gfx: vertex buffers for %u vertices failed: %s", f->vcap, SDL_GetError());
    }
    GfxCmd *cmd = gfx_gpu_acquire_command(gpu);
    if (!cmd) {
        reset_lists();
        return;
    }
#ifdef ENABLE_DEBUG_MENU
    if (profile_gx_audit)
        profile_vertex_residency();
#endif
    if (vtx_cache_enabled)
        vtx_cache_prepare(f);
    unsigned raw_need = nraw_verts;
    if (vtx_cache_pending_bytes > (size_t)raw_need * sizeof *raw_verts)
        raw_need = (unsigned)((vtx_cache_pending_bytes + sizeof *raw_verts - 1) /
                              sizeof *raw_verts);
    if (raw_need > f->raw_vcap) {
        if (f->raw_vbuf) gfx_gpu_release_buffer(gpu, f->raw_vbuf);
        if (f->raw_vt) gfx_gpu_release_transfer(gpu, f->raw_vt);
        f->raw_vcap = 16384;
        while (f->raw_vcap < raw_need)
            f->raw_vcap *= 2;
        GfxBufferInfo bci = {SDL_GPU_BUFFERUSAGE_VERTEX, f->raw_vcap * (Uint32)sizeof(PortGfxGpuVertex), 0};
        f->raw_vbuf = gfx_gpu_create_buffer(gpu, &bci);
        GfxTransferInfo tci = {SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, f->raw_vcap * (Uint32)sizeof(PortGfxGpuVertex)};
        f->raw_vt = gfx_gpu_create_transfer(gpu, &tci);
        if (!f->raw_vbuf || !f->raw_vt)
            port_fatal("gfx: raw vertex buffers for %u vertices failed: %s", f->raw_vcap, SDL_GetError());
    }
    if (nverts || nraw_verts) {
        GfxPass *cp = gfx_gpu_begin_copy(cmd);
        if (nverts) {
            Uint32 bytes = nverts * (Uint32)sizeof(PortGfxVertex), pbytes = nverts * 16;
            void *map = gfx_gpu_map_transfer(gpu, f->vt, true);
            memcpy(map, verts, bytes);
            gfx_gpu_unmap_transfer(gpu, f->vt);
            map = gfx_gpu_map_transfer(gpu, f->pt, true);
            memcpy(map, prevpos, pbytes);
            gfx_gpu_unmap_transfer(gpu, f->pt);
            gfx_gpu_upload_buffer(cp, f->vt, f->vbuf, 0, bytes, true);
            gfx_gpu_upload_buffer(cp, f->pt, f->pbuf, 0, pbytes, true);
        }
        if (nraw_verts)
            vtx_cache_upload_raw(f, cp);
        gfx_gpu_end_copy(cp);
    }
    gfx_tex_upload((GfxCmd *)cmd);
    int submitted = gfx_gpu_submit(cmd);
    if (vtx_cache_enabled) {
        vtx_cache_submit_result(submitted);
        vtx_cache_log_window();
    }
    }

    /* ready: its time, and how far behind the window must stay for the next one */
    SDL_LockMutex(gfx_lock);
    {
        static long long last_t;
        long long now = port_ticks();
        f->t = retrace_ticks;
        f->t_prev = last_t ? last_t : retrace_ticks;
        last_t = f->t;
        long long period = f->t - f->t_prev, logic = now - f->t;
        if (period <= 0 || period > 3 * FRAME_TICKS)
            period = FRAME_TICKS;
        if (logic >= 0 && logic < 2 * FRAME_TICKS) { /* not a loading hitch */
            long long want = period + logic + TICKS_PER_SEC / 1000;
            /* follows slow frames quickly and fast ones slowly, but not every spike: a frame
               that comes later than this only holds the picture a moment */
            if (want > latency)
                latency += latency ? (want - latency) / 4 : want;
            else
                latency -= (latency - want) / 64;
            if (latency > 3 * FRAME_TICKS)
                latency = 3 * FRAME_TICKS;
        }
        f->serial = ++frame_serial;
        if (fsr_frame_ready)
            SDL_SignalCondition(fsr_frame_ready);
    }
    SDL_UnlockMutex(gfx_lock);

    int shot = bad_shot || (g_port.shot_frame > 0 && (frames == g_port.shot_frame ||
                (g_port.shot_period > 0 && frames > g_port.shot_frame && (frames - g_port.shot_frame) % g_port.shot_period == 0))) ||
                capture;
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    if (shot && f->sky.active && SDL_getenv("ZOIDS_SUN_LOG")) {
        const PortDbgSkyUBO *s = &f->sky.ubo;
        port_log("sun-projection: frame=%ld sun=%.8f,%.8f,%.8f fwd=%.8f,%.8f,%.8f right=%.8f,%.8f,%.8f up=%.8f,%.8f,%.8f tan=%.8f aspect=%.8f\n",
                 frames, s->sun_dir[0], s->sun_dir[1], s->sun_dir[2],
                 s->cam_fwd[0], s->cam_fwd[1], s->cam_fwd[2],
                 s->cam_right[0], s->cam_right[1], s->cam_right[2],
                 s->cam_up[0], s->cam_up[1], s->cam_up[2],
                 s->cam_fwd[3], s->cam_right[3] * widen);
        port_log("zi-sky: frame=%ld preset=%d stage=%d mode=%d t=%.6f\n",
                 frames, f->sky.resolved_preset, f->sky.stage_id, (int)s->zi[3], s->cam_up[3]);
    }
#endif
    if (gpu && (!threaded || shot)) {
        CaptureJob job = {f, shot};
        if (threaded)
            SDL_RunOnMainThread(capture_frame, &job, true);
        else
            capture_frame(&job);
    }
    reset_lists();
    gfx_tex_end_frame();
    flush_retired();
}

