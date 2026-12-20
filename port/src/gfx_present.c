#include "gfx_present_internal.h"
#include "gfx_device_internal.h"
#include "gfx_options_internal.h"
#include "gfx_particles_internal.h"
#include "gfx_post_internal.h"
#include "gfx_record_internal.h"
#include "gfx_render_internal.h"
#include "gfx_replay_internal.h"

#include <stdlib.h>
#include <string.h>
#include "config_file.h"
#include "port_ui_game.h"
#include "vk/vk_fsr.h"

static unsigned long long portrait_cache_hash;
static unsigned portrait_cache_stable_frames;
static long portrait_cache_last_serial = -1;
static int portrait_cache_checked;
static int portrait_cache_attempted;
/* ---- finished frames --------------------------------------------------------------------- */
/* High refresh rates: the game keeps making 59.94 frames a second, and the window (on the
   main thread, port/src/window.c) shows them at the display's rate, each picture between the
   last two frames. GXCopyDisp hands its frame over in a slot: its batches, TEV blocks, copies,
   resolved texture bindings, and its vertices in GPU buffers with, next to each position, the
   position of the same vertex in the frame before (unique source-geometry/state matches;
   unreliable draws and their connected neighbours use current positions). The vertex shader
   blends the two (u_interp), so a picture costs a re-render of the frame and nothing on the
   game's side. Each frame carries the time of the retrace its logic started at; the window
   shows the game's time "now - latency", with the latency just long enough that the frame
   after that time is always finished (one frame plus the game's own frame time). */
Frame slots[NSLOTS];
const Frame *ui_frame; /* only accessed by the presentation thread */
#ifdef __ANDROID__
int port_frame_native_hud(void) { return ui_frame && ui_frame->native_battle_hud; }
#endif
int port_frame_is_battle(void)
{
    return ui_frame && ui_frame->battle_scene;
}
PortBootProgress port_frame_boot_progress(void)
{
    return ui_frame ? ui_frame->boot : (PortBootProgress){0};
}

int port_frame_is_loading(void)
{
    return ui_frame && ui_frame->loading_screen;
}
const struct PortShopBuy *port_frame_shop_buy(void)
{
    return ui_frame && (ui_frame->shop_buy.count || ui_frame->shop_buy.preview)
        ? &ui_frame->shop_buy : NULL;
}
const struct PortSaveTerminal *port_frame_save_terminal(void)
{
    return ui_frame && ui_frame->save_terminal.on ? &ui_frame->save_terminal : NULL;
}
const struct PortEntryHud *port_frame_entry_hud(void)
{
    return ui_frame && ui_frame->entry_hud.mode ? &ui_frame->entry_hud : NULL;
}
const struct PortSettingZoids *port_frame_setting_zoids(void)
{
    return ui_frame && ui_frame->setting_zoids.count ? &ui_frame->setting_zoids : NULL;
}
const struct PortDetailHud *port_frame_detail_hud(void)
{
    return ui_frame && ui_frame->detail_hud.kind ? &ui_frame->detail_hud : NULL;
}
const struct PortPicture *port_frame_pictures(int *count)
{
    *count = ui_frame ? ui_frame->npictures : 0;
    return ui_frame ? ui_frame->pictures : NULL;
}

void port_gfx_trace_pictures(void)
{
    if (!gfx_lock) return;
    SDL_LockMutex(gfx_lock);
    const Frame *f=slots;
    for (int i=1;i<NSLOTS;i++) if (slots[i].serial>f->serial) f=slots+i;
    port_log("PICTURES BEGIN\n");
    for (int i=0;f->serial && i<f->npictures;i++) {
        const struct PortPicture *p=f->pictures+i;
        if (!p->source_hash) continue;
        port_log("PIC %s %016llx %d %d",p->name,p->source_hash,p->primitive,p->side);
        for (int j=0;j<(p->vertices?p->vertices:4);j++) {
            const float *v=p->mesh[j];
            port_log(" %.4f %.4f %.8f %.8f",p->vertices?v[0]:p->xy[j][0],
                     p->vertices?v[1]:p->xy[j][1],p->vertices?v[2]:p->uv[j][0],
                     p->vertices?v[3]:p->uv[j][1]);
        }
        port_log("\n");
    }
    port_log("PICTURES END\n");
    SDL_UnlockMutex(gfx_lock);
}

int port_debug_pictures(struct PortPicture *out, int cap, struct PortPictureDebug *debug)
{
    memset(debug,0,sizeof *debug);
    if (!gfx_lock) return 0;
    SDL_LockMutex(gfx_lock);
    Frame *last = slots;
    for (int i = 1; i < NSLOTS; ++i)
        if (slots[i].serial > last->serial) last = &slots[i];
    int n = last->serial ? SDL_min(cap,last->npictures) : 0;
    if (last->serial) {
        *debug=last->picture_debug;
        debug->ordered_text=last->ntext;
        for (int i=0;i<last->npictures;++i)
            debug->picture_text+=last->pictures[i].rect.text[0]!=0;
    }
    memcpy(out,last->pictures,n*sizeof *out);
    SDL_UnlockMutex(gfx_lock);
    return n;
}

/* Producer-owned retirement queue. Only recycle a handle once every slot
   that might submit another ImGui draw using it has left circulation. */
static GfxTexture **retired;
static unsigned nretired, cretired;
void gfx_retire_texture(GfxTexture *tex)
{
    if (nretired == cretired) {
        cretired = cretired ? cretired*2 : 32;
        retired = realloc(retired,cretired*sizeof *retired);
        if (!retired) port_fatal("gfx: texture retirement queue");
    }
    retired[nretired++] = tex;
}
void flush_retired(void)
{
    for (unsigned i = 0; i < nretired;) {
        int referenced = 0;
        for (int k = 0; k < NSLOTS && !referenced; ++k) {
            /* Vulkan replays the slot's GX bindings after the producer may
               already have evicted a texture or replaced an EFB copy target. */
            if (port_renderer_vulkan()) {
                const Frame *f = &slots[k];
                for (unsigned j = 0; j < f->nbatches * PORT_GFX_TEX_MAPS && !referenced; ++j)
                    referenced = f->binds[j].texture == retired[i];
                for (unsigned j = 0; j < f->ncopies && !referenced; ++j)
                    referenced = f->copies[j].dst == retired[i];
            }
            for (int j = 0; j < slots[k].npictures && !referenced; ++j)
                referenced = slots[k].pictures[j].texture == retired[i] ||
                    slots[k].pictures[j].extra_texture[0] == retired[i] ||
                    slots[k].pictures[j].extra_texture[1] == retired[i];
        }
        if (referenced) { ++i; continue; }
        gfx_gpu_release_texture((GfxDevice *)gpu,retired[i]);
        retired[i] = retired[--nretired];
    }
}
long frame_serial;
int threaded;                  /* the window draws the slots itself (port_gfx_present_frame) */
long long latency;             /* port ticks the window stays behind the game's clock */
long long retrace_ticks;       /* port_vi_retrace: the retrace the current frame started at */

void port_vi_retrace(long long ticks) { retrace_ticks = ticks; }

/* ---- drawing a finished frame ------------------------------------------------------------ */
Frame *shown;
static Frame *held;  /* the window's last drawn slot; the slot it is drawing */
static long shown_serial;
static float shown_alpha = -1;

static unsigned cpu_prof_drawn_batches;   /* f->nbatches of the frame being presented */
static unsigned long long farm_presented, farm_reused;
int render_submit_done(int submitted)
{
    if (!submitted) {
        fog_history.valid = 0;
        fog_pending_ready = 0;
        env_valid_mask = 0;
        env_ready = 0;
        last_env_serial = 0;
        port_gfx_env_request_refresh();
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
        sky_cache_ready = 0;
        sky_cache_has_content = 0;
#endif
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
        atlas_valid_mask = 0;
        last_shadow_serial = 0;
        port_csm_request_refresh();
#endif
        shown = NULL;
        efb_valid = 0;
    }
    return submitted;
}

/* ---- present ----------------------------------------------------------------------------- */
/* the rectangle the picture occupies in a w x h window: fitted to the displayed frame's shape
   (4:3, or wider) and centred, as port_gfx_present draws it. The interface (port/ui) lays
   itself out over the same rectangle. */
void port_gfx_picture_rect(unsigned w, unsigned h, int *x, int *y, int *pw, int *ph)
{
    unsigned dw = w, dh = h;
    if ((unsigned long long)dw * DISP_SHOWN_H > (unsigned long long)dh * DISP_W)
        dw = (unsigned)((unsigned long long)dh * DISP_W / DISP_SHOWN_H);
    else
        dh = (unsigned)((unsigned long long)dw * DISP_SHOWN_H / DISP_W);
    if (x)
        *x = (int)((w - dw) / 2);
    if (y)
        *y = (int)((h - dh) / 2);
    if (pw)
        *pw = (int)dw;
    if (ph)
        *ph = (int)dh;
}

void present_disp(GfxCmd *cmd, GfxTexture *target, unsigned w, unsigned h, int valid)
{
    int x, y, dw, dh;
    port_gfx_picture_rect(w, h, &x, &y, &dw, &dh);
    const int covers_target = valid && gpu && !x && !y && dw == (int)w && dh == (int)h;
    if (!covers_target) {
        GfxColorTarget color = {0};
        color.texture = gfx_gpu_sdl_texture(target);
        color.clear_color = valid ? (SDL_FColor){0, 0, 0, 1}
            : (SDL_FColor){clear_rgba[0], clear_rgba[1], clear_rgba[2], 1};
        color.load_op = SDL_GPU_LOADOP_CLEAR;
        color.store_op = SDL_GPU_STOREOP_STORE;
        gfx_gpu_end_render(gfx_gpu_begin_render(cmd, &color, 1, NULL));
    }
    if (!valid || !gpu)
        return;
    GfxBlitInfo bi = {0};
    bi.source.texture = gfx_gpu_sdl_texture(disp);
    bi.source.w = DISP_W;
    bi.source.h = DISP_SHOWN_H;
    bi.destination.texture = gfx_gpu_sdl_texture(target);
    bi.destination.x = x;
    bi.destination.y = y;
    bi.destination.w = dw;
    bi.destination.h = dh;
    bi.load_op = covers_target ? SDL_GPU_LOADOP_DONT_CARE : SDL_GPU_LOADOP_LOAD;
    bi.filter = SDL_GPU_FILTER_LINEAR;
    gfx_gpu_blit(cmd, &bi);
}

void port_gfx_present(GfxCmd *cmd, GfxTexture *target, unsigned w, unsigned h)
{
    gfx_gpu_prof_begin(cmd, "present_copy");
    present_disp(cmd, target, w, h, efb_valid);
    gfx_gpu_prof_end(cmd);
}

void port_gfx_vk_clear(float rgba[4])
{
    SDL_LockMutex(gfx_lock);
    Frame *newest = NULL;
    for (int i = 0; i < NSLOTS; ++i)
        if (slots[i].serial && (!newest || slots[i].serial > newest->serial))
            newest = &slots[i];
    if (newest) memcpy(rgba, newest->clear_rgba, sizeof newest->clear_rgba);
    else { rgba[0] = rgba[1] = rgba[2] = 0; rgba[3] = 1; }
    SDL_UnlockMutex(gfx_lock);
}

void port_gfx_set_threaded(int on) { threaded = on; }

long port_gfx_frame_count(void) { return frames; }

/* the slot to show now and its blend: the game's time "now - latency" falls between the
   frame before the slot (alpha 0) and the slot (alpha 1) */
static Frame *pick(float *alpha, int newest_only)
{
    Frame *best = NULL, *oldest = NULL, *newest = NULL;
    long long at = port_ticks() - latency;
    for (int i = 0; i < NSLOTS; i++) {
        Frame *s = &slots[i];
        if (!s->serial)
            continue;
        if (!oldest || s->serial < oldest->serial)
            oldest = s;
        if (!newest || s->serial > newest->serial)
            newest = s;
        if (s->t_prev <= at && (!best || s->serial > best->serial))
            best = s;
    }
    *alpha = 1;
    if (newest_only || !port_config_interpolate())
        return newest;
    if (!best) {
        *alpha = 0;
        return oldest;
    }
    long long span = best->t - best->t_prev;
    if (span > 0) {
        float a = (float)(at - best->t_prev) / (float)span;
        *alpha = a < 0 ? 0 : a > 1 ? 1 : a;
    }
    return best;
}

/* from the window (main thread), once per displayed picture; port_gfx_present_done after
   the command buffer is submitted */
int port_gfx_vk_wait_source(uint64_t submitted)
{
    SDL_LockMutex(gfx_lock);
    /* The producer publishes under the same lock. Bound the wait so the
       main thread still pumps window events if the game stalls. */
#ifdef __ANDROID__
    const int timeout_ms = 16;
#else
    const int timeout_ms = 8;
#endif
    if ((uint64_t)frame_serial == submitted && fsr_frame_ready)
        SDL_WaitConditionTimeout(fsr_frame_ready, gfx_lock, timeout_ms);
    const int ready = (uint64_t)frame_serial != submitted;
    SDL_UnlockMutex(gfx_lock);
    if (!ready && !fsr_frame_ready)
        SDL_Delay(1);
    return ready;
}

static double submit_age_ms;
static uint64_t submitted_source;
static const Frame *farm_last_presented_frame;
static long farm_last_presented_serial;
double port_gfx_present_age_ms(void) { return submit_age_ms; }
uint64_t port_gfx_presented_source(void) { return submitted_source; }

static int farm_capture_pending(void)
{
    int pending = g_port.capture_request != 0 || ui_shot_pending || ui_shot_render;
    if (shot_lock) {
        SDL_LockMutex(shot_lock);
        pending |= shot_pending;
        SDL_UnlockMutex(shot_lock);
    }
    return pending;
}

void port_gfx_present_fsr_frame(GfxCmd *cmd, GfxTexture *target, unsigned w, unsigned h,
                              GfxTexture *hudless, PortFsrFrame *output)
{
    const double cpu_prof_entry_ns = port_cpu_prof_on() ? port_cpu_prof_ns() : 0.0;
    SDL_LockMutex(gfx_lock);
    float alpha = 1;
    Frame *f = gpu ? pick(&alpha, output != NULL) : NULL;
    apply_render_options(-1);
    fog_pending_ready = 0;
    fog_picture_has_history = 0;
    fog_recording_picture = 1;
    if (cpu_prof_entry_ns > 0.0)
        cpu_prof_drawn_batches = f ? f->nbatches : 0;
    submitted_source = f ? f->serial : 0;
    const float source_alpha = f && f->garage.active ? 1.0f : alpha;
    submit_age_ms = f ? ((double)(port_ticks() - f->t) + (1.0 - source_alpha) * (f->t - f->t_prev)) *
        1000.0 / TICKS_PER_SEC : 0.0;
    if (output) {
        *output = (PortFsrFrame){ .display_width = w, .display_height = h, .serial = f ? f->serial : 0 };
        if (f) {
            static uint64_t previous_serial;
            static int previous_scene;
            static unsigned previous_epoch;
            output->reset = !previous_serial || previous_serial + 1 != (uint64_t)f->serial ||
                previous_scene != f->scene_fade_generation || previous_epoch != f->fog_history_epoch;
            previous_serial = f->serial;
            previous_scene = f->scene_fade_generation;
            previous_epoch = f->fog_history_epoch;
        }
    }
    ui_frame = f;
    if (ui_shot_pending && f && f->serial == ui_shot_serial) {
        ui_shot_pending = 0;
        ui_shot_render = 1;
    }
    port_ui_build(w,h);
    int redraw = f && (hudless || !efb_valid || f->ui_mark >= 0 || f->generic_background ||
                       f != shown || f->serial != shown_serial || alpha != shown_alpha);
#ifdef ENABLE_DEBUG_MENU
    static int shown_rflags, shown_post_view;
    static float shown_ssgi, shown_ambient;
    static uint64_t shown_post_lighting;
    const int cur_rflags = port_dbg_menu_get_render_flags();
    const int cur_post_view = port_dbg_menu_get_post_view();
    const float cur_ssgi = ssgi_strength();
    const float cur_ambient = port_dbg_menu_get_ambient_light();
    const uint64_t cur_post_lighting = post_lighting_key();
    const int post_changed = cur_post_view != shown_post_view ||
                             cur_ssgi != shown_ssgi || cur_ambient != shown_ambient ||
                             cur_post_lighting != shown_post_lighting;
    redraw |= f && (cur_rflags != shown_rflags || post_changed);
    /* Benchmark reuse of the composed image on a repeated FARM source tick.
       The production path must keep the HUD and output history independent. */
    if (f && f->garage.active && !output && !port_config_interpolate() && !port_upscale_temporal(port_config_upscaler()) &&
        efb_valid && f == shown && f->serial == shown_serial && cur_rflags == shown_rflags &&
        !post_changed &&
        profile_gx_audit && port_dbg_int("prof_gx_variant") == 7)
        redraw = 0;
#else
    const int cur_rflags = 0;
#endif
    int reuse = 0;
    if (redraw && farm_reuse_enabled() && f && f->garage.active &&
        f == farm_last_presented_frame && f->serial == farm_last_presented_serial &&
        !output && efb_valid && alpha == 1.0f &&
        !port_config_interpolate() && !port_upscale_temporal(port_config_upscaler()) && !port_config_vk_fsr() &&
        !(f->ui_mark >= 0 && (unsigned)f->ui_mark < f->split) &&
        f->volfog_density <= 0.0f && port_scene_fade_alpha() <= 0.0f &&
        !farm_capture_pending() && farm_cache_matches(f, cur_rflags)) {
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
        reuse = !f->rain_valid && !f->sky.active;
#else
        reuse = !f->sky.active;
#endif
#else
        reuse = 1;
#endif
    }
    if (reuse)
        redraw = 0;
    if (redraw) {
        f->busy = 1;
        held = f;
        render_frame_with_fsr(f, alpha, cmd, hudless, output, w, h);
        shown = f;
        shown_serial = f->serial;
        shown_alpha = alpha;
#ifdef ENABLE_DEBUG_MENU
        shown_rflags = cur_rflags;
        shown_post_view = cur_post_view;
        shown_ssgi = cur_ssgi;
        shown_ambient = cur_ambient;
        shown_post_lighting = cur_post_lighting;
#endif
        efb_valid = 1;
    } else if (reuse) {
        f->busy = 1;
        held = f;
        render_reused_frame(f, cmd);
        shown = f;
        shown_serial = f->serial;
        shown_alpha = alpha;
#ifdef ENABLE_DEBUG_MENU
        shown_rflags = cur_rflags;
        shown_post_view = cur_post_view;
        shown_ssgi = cur_ssgi;
        shown_ambient = cur_ambient;
        shown_post_lighting = cur_post_lighting;
#endif
        efb_valid = 1;
    }
    if (farm_reuse_enabled()) {
        ++farm_presented;
        if (reuse)
            ++farm_reused;
        if (farm_presented % 600u == 0u)
            port_log("farm-reuse: presented=%llu reused=%llu\n",
                     farm_presented, farm_reused);
    }
    farm_last_presented_frame = f;
    farm_last_presented_serial = f ? f->serial : 0;
    fog_recording_picture = 0;
    if (!f || (redraw && !fog_picture_has_history))
        fog_history.valid = 0;
    port_gfx_present(cmd, target, w, h);
    if (cpu_prof_entry_ns > 0.0)
        cpu_prof_presented(cpu_prof_entry_ns, cpu_prof_drawn_batches);
}

void port_gfx_present_frame(GfxCmd *cmd, GfxTexture *target, unsigned w, unsigned h)
{
    port_gfx_present_fsr_frame(cmd, target, w, h, NULL, NULL);
}

void port_gfx_present_done(int submitted)
{
    render_submit_done(submitted);
    if (submitted && held && held->portrait_hash && !held->portrait_valid &&
        held->portrait_hash == portrait_cache_hash) {
        static unsigned long long last_portrait_skip_log_frame;
        const char *log = SDL_getenv("ZOIDS_GARAGE_FX_LOG");
        if (log && !strcmp(log, "1") &&
            (!last_portrait_skip_log_frame ||
             held->serial - last_portrait_skip_log_frame >= 60u)) {
            port_log("portrait: cache-skip hash=%016llx valid=%d batches=%u..%u serial=%llu\n",
                     held->portrait_hash, held->portrait_valid,
                     held->portrait_first, held->portrait_end,
                     (unsigned long long)held->serial);
            last_portrait_skip_log_frame = held->serial;
        }
        portrait_cache_stable_frames = 0;
        portrait_cache_last_serial = -1;
    }
    if (submitted && held && held->portrait_valid && held->portrait_hash) {
        const unsigned long long hash = held->portrait_hash;
        if (portrait_cache_hash != hash) {
            portrait_cache_hash = hash;
            portrait_cache_stable_frames = 0;
            portrait_cache_last_serial = -1;
            portrait_cache_checked = 0;
            portrait_cache_attempted = 0;
        }
        if (held->serial != portrait_cache_last_serial) {
            portrait_cache_last_serial = held->serial;
            ++portrait_cache_stable_frames;
        }
        if (!portrait_cache_checked) {
            portrait_cache_checked = 1;
            if (port_portrait_cache_exists(hash)) {
                const char *log = SDL_getenv("ZOIDS_GARAGE_FX_LOG");
                if (log && !strcmp(log, "1"))
                    port_log("portrait-cache: exists %016llx\n", hash);
                portrait_cache_attempted = 1;
            }
        }
        if (!portrait_cache_attempted && portrait_cache_stable_frames >= 2) {
            portrait_cache_attempted = 1;
            if (write_portrait_png(hash)) {
                const char *log = SDL_getenv("ZOIDS_GARAGE_FX_LOG");
                if (log && !strcmp(log, "1"))
                    port_log("portrait-cache: wrote %016llx\n", hash);
            } else {
                const char *log = SDL_getenv("ZOIDS_GARAGE_FX_LOG");
                if (log && !strcmp(log, "1"))
                    port_log("portrait-cache: write-failed %016llx (%s)\n",
                             hash, SDL_GetError());
            }
        }
    }
    if (submitted && held)
        finish_portrait_precache(held);
    if (submitted && fog_pending_ready)
        fog_history = fog_pending;
    else if (!submitted)
        fog_history.valid = 0;
    fog_pending_ready = 0;
    if (held)
        held->busy = 0;
    held = NULL;
    SDL_UnlockMutex(gfx_lock);
}
