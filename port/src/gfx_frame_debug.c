#include "gfx_frame_debug_internal.h"
#include "gfx_device_internal.h"
#include "gfx_draw_internal.h"
#include "gfx_motion_internal.h"
#include "gfx_options_internal.h"
#include "gfx_post_internal.h"
#include "gfx_present_internal.h"
#include "gfx_record_internal.h"
#include "gfx_replay_internal.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "config_file.h"

static void compare_capture(Frame *f, const float (*positions)[4], const char *prefix)
{
    GfxCmd *cmd = gfx_gpu_acquire_command(gpu);
    if (!cmd)
        return;
    unsigned bytes = f->nverts * sizeof *positions;
    void *map = gfx_gpu_map_transfer(gpu, f->pt, true);
    memcpy(map, positions, bytes);
    gfx_gpu_unmap_transfer(gpu, f->pt);
    GfxPass *cp = gfx_gpu_begin_copy(cmd);
    gfx_gpu_upload_buffer(cp, f->pt, f->pbuf, 0, bytes, true);
    gfx_gpu_end_copy(cp);
    gfx_gpu_submit(cmd);
    for (unsigned i = 0; i < 3; i++) {
        cmd = gfx_gpu_acquire_command(gpu);
        if (!cmd)
            continue;
        render_frame(f, i * 0.5f, cmd);
        if (!render_submit_done(gfx_gpu_submit(cmd)))
            continue;
        char suffix[64];
        snprintf(suffix, sizeof suffix, "_%s_a%03u", prefix, i * 50);
        save_texture((GfxTexture *)disp, DISP_W, DISP_SHOWN_H, suffix);
    }
}


/* Reuse the submitted pose, copies, rain time and atlas. Alternating fenced
   full-frame timings exclude uploads, game simulation and screenshot readback. */
static void surface_compare_capture(Frame *f)
{
    if (!getenv("ZOIDS_SURFACE_COMPARE")) return;
    static const char *suffix[] = {"_ao_off", "_ao_on", "_unmasked", "_ao_view", "_csm_off"};
    for (int pair = 0; pair < 5; ++pair) {
        double timing[2] = {0};
        for (int order = 0; order < (pair ? 2 : 5); ++order) {
            int mode = pair ? order ^ (pair & 1) : order;
            surface_compare_mode = mode;
            Uint64 start = SDL_GetTicksNS();
            GfxCmd *cmd = gfx_gpu_acquire_command(gpu);
            if (!cmd) continue;
            render_frame(f, 1.0f, cmd);
            GfxFence *fence = gfx_gpu_submit_fence(cmd);
            if (!fence) continue;
            int ok = gfx_gpu_wait_fence(gpu, fence);
            gfx_gpu_release_fence(gpu, fence);
            if (mode < 2) timing[mode] = (SDL_GetTicksNS() - start) / 1e6;
            if (ok && !pair) save_texture(disp, DISP_W, DISP_SHOWN_H, suffix[mode]);
        }
        if (pair) port_log("surface-bench: frame=%ld pair=%d ao_off_ms=%.4f ao_on_ms=%.4f\n",
                          frames, pair, timing[0], timing[1]);
    }
    surface_compare_mode = -1;
    save_texture(efb_coverage, EFB_W, EFB_SHOWN_H, "_coverage");
    save_texture(efb_effects, EFB_W, EFB_SHOWN_H, "_effects");
}

/* Opt-in same-tick GPU readbacks and paired synchronous full-frame replay
   timings. No game update, screenshots or texture uploads inside the timer. */
static void paint_compare_capture(Frame *f)
{
    if (!paint_fs || !getenv("ZOIDS_PAINT_COMPARE")) return;
    float *bits = malloc(f->nbatches * sizeof *bits);
    if (!bits) return;
    unsigned painted = 0;
    for (unsigned i = 0; i < f->nbatches; i++) {
        bits[i] = f->batches[i].paint.control[2];
        painted += bits[i] > 0;
    }
    if (!painted) { free(bits); return; }
    for (unsigned pair = 0; pair < 10; pair++) {
        double timing[2] = {0};
        for (unsigned order = 0; order < 2; order++) {
            unsigned on = order ^ (pair & 1); /* alternate order */
            for (unsigned i = 0; i < f->nbatches; i++)
                f->batches[i].paint.control[2] = on ? bits[i] : 0;
            Uint64 start = SDL_GetTicksNS();
            GfxCmd *cmd = gfx_gpu_acquire_command(gpu);
            if (!cmd) continue;
            render_frame(f, 1.f, cmd);
            GfxFence *fence = gfx_gpu_submit_fence(cmd);
            if (!fence) continue;
            int ok = gfx_gpu_wait_fence(gpu, fence);
            gfx_gpu_release_fence(gpu, fence);
            timing[on] = (SDL_GetTicksNS()-start)/1e6;
            if (ok && pair == 0)
                save_texture(disp, DISP_W, DISP_SHOWN_H, on ? "_paint_on" : "_paint_off");
        }
        if (pair >= 2)
            port_log("paint-bench: frame=%ld pair=%u off_ms=%.4f on_ms=%.4f painted_batches=%u\n",
                     frames, pair, timing[0], timing[1], painted);
    }
    for (unsigned i = 0; i < f->nbatches; i++)
        f->batches[i].paint.control[2] = bits[i];
    free(bits);
}

/* The producer waits for completion so this exact slot and its copy textures stay alive.
   SDL dispatches windowed captures on the UI thread; headless has only the main thread. */
void SDLCALL capture_frame(void *arg)
{
    CaptureJob *job = arg;
    Frame *f = job->frame;
    Uint64 debug_shot = 0;
    if (g_port.headless && shot_lock) {
        SDL_LockMutex(shot_lock);
        if (shot_pending)
            debug_shot = shot_generation;
        SDL_UnlockMutex(shot_lock);
    }
    const int headless_ui = g_port.headless && (job->save || debug_shot) &&
                            port_ui_offscreen_ready();
    ui_frame = f;
    if (!headless_ui)
        port_ui_build_capture();
    SDL_LockMutex(gfx_lock);
    apply_render_options(-1);
    GfxCmd *cmd = gfx_gpu_acquire_command(gpu);
    if (cmd) {
        static float shot_alpha = -1;
        if (shot_alpha < 0)
            shot_alpha = getenv("ZOIDS_SHOT_ALPHA") ? (float)atof(getenv("ZOIDS_SHOT_ALPHA")) : 1.0f;
        /* The garage underlay is drawn during replay. Build it for this frame
           before replay, then composite the remaining UI on the display. */
        if (headless_ui)
            port_ui_build(DISP_W, DISP_SHOWN_H);
        render_frame(f, job->save ? shot_alpha : 1.0f, cmd);
        if (headless_ui)
            port_ui_render(cmd, (GfxTexture *)disp, DISP_W, DISP_SHOWN_H);
        if (!render_submit_done(gfx_gpu_submit(cmd))) {
            SDL_UnlockMutex(gfx_lock);
            return;
        }
        finish_portrait_precache(f);
        efb_valid = 1;
        shown = NULL;
        /* A request arriving during replay belongs to the next frame:
           this one may have been rendered without its ImGui overlay. */
        if (debug_shot || (!g_port.headless && !port_config_vk_hidden()))
            service_debug_shot(debug_shot);
        if (job->save) {
            nshot_copies = 0;
            for (unsigned i = 0; i < f->ncopies && nshot_copies < 8; i++)
                if (f->copies[i].dst) {
                    shot_copies[nshot_copies] = gfx_gpu_sdl_texture(f->copies[i].dst);
                    shot_copy_size[nshot_copies][0] = f->copies[i].w;
                    shot_copy_size[nshot_copies][1] = f->copies[i].h;
                    nshot_copies++;
                }
            save_shot();
            farm_compare_capture(f);
            surface_compare_capture(f);
            paint_compare_capture(f);
            tev_compare_capture(f);
            merge_compare_capture(f);
            vtx_compare_capture(f);
            if (!g_port.headless && getenv("ZOIDS_SHOT_UI") &&
                !strcmp(getenv("ZOIDS_SHOT_UI"), "1")) {
                ui_shot_pending = 1;
                ui_shot_frame = frames;
                ui_shot_serial = f->serial;
            }
            if (legacypos && getenv("ZOIDS_INTERP_COMPARE")) {
                compare_capture(f, legacypos, "legacy");
                compare_capture(f, prevpos, "fixed");
            }
            /* Diagnostic replays of exactly the captured frame, not a later simulation tick. */
            const char *probe = getenv("ZOIDS_GFX_PROBE");
            while (probe && *probe) {
                char *end;
                debug_skip_batch = (int)strtol(probe, &end, 10);
                if (end == probe)
                    break;
                cmd = gfx_gpu_acquire_command(gpu);
                if (cmd) {
                    render_frame(f, 1.0f, cmd);
                    if (render_submit_done(gfx_gpu_submit(cmd))) {
                        char suffix[48];
                        snprintf(suffix, sizeof suffix, "_skip%d", debug_skip_batch);
                        save_texture((GfxTexture *)disp, DISP_W, DISP_SHOWN_H, suffix);
                    }
                }
                probe = *end == ',' ? end + 1 : end;
            }
            debug_skip_batch = -1;
            if (getenv("ZOIDS_GFX_PROBE")) {
                const char *suffixes[] = {"_noshadow", "_noparticles", "_noshadow_noparticles"};
                for (unsigned mode = 0; mode < 3; mode++) {
                    debug_no_shadow = mode != 1;
                    debug_no_particles = mode != 0;
                    cmd = gfx_gpu_acquire_command(gpu);
                    if (cmd) {
                    render_frame(f, 1.0f, cmd);
                    if (render_submit_done(gfx_gpu_submit(cmd)))
                        save_texture((GfxTexture *)disp, DISP_W, DISP_SHOWN_H, suffixes[mode]);
                    }
                }
                debug_no_shadow = debug_no_particles = 0;
            }
        }
    }
    SDL_UnlockMutex(gfx_lock);
}

