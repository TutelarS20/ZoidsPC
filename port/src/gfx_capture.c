/* Debug frame capture: BMP readback of the EFB/display and the --shot / debug-shot
   request handshake, split out of gfx.c. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <float.h>

#include <SDL3/SDL.h>

#include "port.h"
#include "config_file.h"
#include "port_ui_game.h"
#include "port_debug.h"
#include "port_host.h"
#include "gfx_internal.h"
#include "gfx_state.h"
#include "gfx_gpu.h"
#include "vk/vk_fsr.h"
#include "vk/vk_dlss.h"
#include "vk/vk_upscale.h"
#include "port_game.h"
#include "gfx_tl_ref.h"
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
#include "port_debug_menu_bridge.h"
#endif

/* One debug client, one outstanding request. Generation distinguishes a timed-out
   readback from the next request while the render thread is outside the lock. */
SDL_Mutex *shot_lock;
static SDL_Condition *shot_cond;
Uint64 shot_generation;
static char requested_path[4096];
int shot_pending, shot_result, requested_w, requested_h;
static GfxTransfer *ui_shot_transfer;
static unsigned ui_shot_width, ui_shot_height;
static float requested_scale;
long ui_shot_frame;
Uint64 ui_shot_serial;
static int ui_shot_bgra;
int ui_shot_pending, ui_shot_render;
static Uint64 ui_shot_request;

void port_gfx_init_debug_capture(void)
{
    shot_lock = SDL_CreateMutex();
    shot_cond = SDL_CreateCondition();
}

/* ---- frame capture ----------------------------------------------------------------------- */
static int write_texture(GfxTexture *tex, unsigned w, unsigned h, const char *path, int out_w, int out_h)
{
    int ok = 0;
    Uint32 size = w * h * 4;
    GfxTransferInfo tci = {SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD, size};
    GfxTransfer *tb = gfx_gpu_create_transfer((GfxDevice *)gpu, &tci);
    if (!tb)
        return 0;
    GfxCmd *cmd = gfx_gpu_acquire_command((GfxDevice *)gpu);
    if (!cmd)
        goto done;
    GfxPass *cp = gfx_gpu_begin_copy(cmd);
    gfx_gpu_download_texture(cp, tex, tb, w, h);
    gfx_gpu_end_copy(cp);
    GfxFence *fence = gfx_gpu_submit_fence(cmd);
    if (!fence)
        goto done;
    bool ready = gfx_gpu_wait_fence((GfxDevice *)gpu, fence);
    gfx_gpu_release_fence((GfxDevice *)gpu, fence);
    if (!ready)
        goto done;
    unsigned char *px = gfx_gpu_map_transfer((GfxDevice *)gpu, tb, false);
    if (!px)
        goto done;
    for (Uint32 i = 3; i < size; i += 4) /* the EFB's alpha is not part of the picture */
        px[i] = 255;
    SDL_Surface *s = SDL_CreateSurfaceFrom((int)w, (int)h, SDL_PIXELFORMAT_ABGR8888, px, (int)w * 4);
    if (s && out_w) {
        SDL_Surface *rgb = SDL_CreateSurface(out_w, out_h, SDL_PIXELFORMAT_BGR24);
        ok = rgb && SDL_BlitSurfaceScaled(s, NULL, rgb, NULL, SDL_SCALEMODE_NEAREST) && SDL_SaveBMP(rgb, path);
        SDL_DestroySurface(rgb);
    } else if (s)
        ok = SDL_SaveBMP(s, path);
    SDL_DestroySurface(s);
    gfx_gpu_unmap_transfer((GfxDevice *)gpu, tb);
done:
    gfx_gpu_release_transfer((GfxDevice *)gpu, tb);
    return ok;
}

/* Synchronous RGBA readback for the opt-in compare diagnostics. */
unsigned char *read_texture_rgba(GfxTexture *tex, unsigned w, unsigned h)
{
    const Uint32 size = w * h * 4;
    GfxTransferInfo tci = {SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD, size};
    GfxTransfer *tb = gfx_gpu_create_transfer((GfxDevice *)gpu, &tci);
    unsigned char *out = NULL;
    if (!tb)
        return NULL;
    GfxCmd *cmd = gfx_gpu_acquire_command((GfxDevice *)gpu);
    if (cmd) {
        GfxPass *cp = gfx_gpu_begin_copy(cmd);
        if (cp) {
            gfx_gpu_download_texture(cp, tex, tb, w, h);
            gfx_gpu_end_copy(cp);
            GfxFence *fence = gfx_gpu_submit_fence(cmd);
            if (fence) {
                if (gfx_gpu_wait_fence((GfxDevice *)gpu, fence)) {
                    unsigned char *pixels = gfx_gpu_map_transfer((GfxDevice *)gpu, tb, false);
                    if (pixels) {
                        out = malloc(size);
                        if (out)
                            memcpy(out, pixels, size);
                        gfx_gpu_unmap_transfer((GfxDevice *)gpu, tb);
                    }
                }
                gfx_gpu_release_fence((GfxDevice *)gpu, fence);
            } else {
                gfx_gpu_release_command(cmd);
            }
        } else {
            gfx_gpu_release_command(cmd);
        }
    }
    gfx_gpu_release_transfer((GfxDevice *)gpu, tb);
    return out;
}

void save_texture(GfxTexture *tex, unsigned w, unsigned h, const char *suffix)
{
    char path[1024];
    snprintf(path, sizeof path, "%s/frame_%05ld%s.bmp", g_port.shot_dir ? g_port.shot_dir : ".", frames, suffix);
    if (write_texture(tex, w, h, path, 0, 0))
        port_log("gfx: saved %s\n", path);
    else
        port_log("gfx: could not save %s: %s\n", path, SDL_GetError());
}

int port_gfx_debug_shot(const char *path, float scale, int *w, int *h)
{
    if (!shot_lock || !shot_cond)
        return 0;
    SDL_LockMutex(shot_lock);
    ++shot_generation;
    snprintf(requested_path, sizeof requested_path, "%s", path);
    *w = requested_w = SDL_max(1, (int)(DISP_W * scale + 0.5f));
    *h = requested_h = SDL_max(1, (int)(DISP_SHOWN_H * scale + 0.5f));
    requested_scale = scale;
    shot_pending = 1;
    Uint64 deadline = SDL_GetTicks() + 5000, now;
    while (shot_pending && (now = SDL_GetTicks()) < deadline)
        SDL_WaitConditionTimeout(shot_cond, shot_lock, (Sint32)(deadline - now));
    int rc = shot_pending ? -1 : shot_result;
    *w = requested_w;
    *h = requested_h;
    shot_pending = 0;
    SDL_UnlockMutex(shot_lock);
    return rc;
}

void service_debug_shot(Uint64 rendered_generation)
{
    if (!shot_lock)
        return;
    SDL_LockMutex(shot_lock);
    if (shot_pending && (!rendered_generation || shot_generation == rendered_generation)) {
        Uint64 id = shot_generation;
        char path[sizeof requested_path];
        memcpy(path, requested_path, sizeof path);
        int w = requested_w, h = requested_h;
        SDL_UnlockMutex(shot_lock);
        int ok = write_texture((GfxTexture *)disp, DISP_W, DISP_SHOWN_H, path, w, h);
        SDL_LockMutex(shot_lock);
        if (shot_pending && shot_generation == id) {
            shot_result = ok;
            shot_pending = 0;
            SDL_SignalCondition(shot_cond);
        }
    }
    SDL_UnlockMutex(shot_lock);
}

/* the shot frame's EFB copies are saved with it (frame_N_copyK.bmp) */
GfxTexture *shot_copies[8];
unsigned shot_copy_size[8][2], nshot_copies;

void save_shot(void)
{
    save_texture((GfxTexture *)disp, DISP_W, DISP_SHOWN_H, "");
    if (debug_velocity_enabled() && debug_velocity_tex &&
        debug_velocity_w == EFB_W && debug_velocity_h == EFB_SHOWN_H)
        save_texture(debug_velocity_tex, EFB_W, EFB_SHOWN_H, "_velocity");
    if (debug_reactive_enabled() && debug_reactive_tex &&
        debug_reactive_w == EFB_W && debug_reactive_h == EFB_SHOWN_H)
        save_texture(debug_reactive_tex, EFB_W, EFB_SHOWN_H, "_reactive");
    for (unsigned i = 0; i < nshot_copies; i++) {
        char suffix[32];
        snprintf(suffix, sizeof suffix, "_copy%u", i);
        save_texture(shot_copies[i], shot_copy_size[i][0], shot_copy_size[i][1], suffix);
    }
}

int port_gfx_ui_shot_record(GfxCmd *cmd, GfxTexture *target, unsigned w, unsigned h, int bgra)
{
    static int enabled = -1;
    if (enabled < 0) enabled = getenv("ZOIDS_SHOT_UI") && !strcmp(getenv("ZOIDS_SHOT_UI"), "1");
    ui_shot_request = 0;
    if (port_config_vk_hidden() && shot_lock) {
        SDL_LockMutex(shot_lock);
        if (shot_pending)
            ui_shot_request = shot_generation;
        SDL_UnlockMutex(shot_lock);
    }
    if ((!ui_shot_request && (!enabled || !ui_shot_render)) || !w || !h) return 0;
    ui_shot_render = 0;
    ui_shot_width = w;
    ui_shot_height = h;
    ui_shot_bgra = bgra;
    GfxTransferInfo info = {SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD, w * h * 4};
    ui_shot_transfer = gfx_gpu_create_transfer(gpu, &info);
    if (!ui_shot_transfer) return 0;
    GfxPass *copy = gfx_gpu_begin_copy(cmd);
    if (!copy) {
        gfx_gpu_release_transfer(gpu, ui_shot_transfer);
        ui_shot_transfer = NULL;
        return 0;
    }
    gfx_gpu_download_texture(copy, target, ui_shot_transfer, w, h);
    gfx_gpu_end_copy(copy);
    return 1;
}

void port_gfx_ui_shot_finish(void)
{
    if (!ui_shot_transfer) return;
    const Uint32 size = ui_shot_width * ui_shot_height * 4;
    unsigned char *pixels = gfx_gpu_map_transfer(gpu, ui_shot_transfer, false);
    char path[4096];
    snprintf(path, sizeof path, "%s/frame_%05ld.bmp",
             g_port.shot_dir ? g_port.shot_dir : ".", ui_shot_frame);
    int want_w = 0, want_h = 0;
    if (ui_shot_request) {
        SDL_LockMutex(shot_lock);
        if (shot_pending && shot_generation == ui_shot_request) {
            snprintf(path, sizeof path, "%s", requested_path);
            want_w = SDL_max(1, (int)(ui_shot_width * requested_scale + 0.5f));
            want_h = SDL_max(1, (int)(ui_shot_height * requested_scale + 0.5f));
        } else {
            path[0] = 0;
        }
        SDL_UnlockMutex(shot_lock);
    }
    int ok = 0;
    if (pixels) {
        for (Uint32 i = 0; i < size; i += 4) {
            if (ui_shot_bgra) {
                unsigned char b = pixels[i];
                pixels[i] = pixels[i + 2];
                pixels[i + 2] = b;
            }
            pixels[i + 3] = 255;
        }
        SDL_Surface *surface = SDL_CreateSurfaceFrom((int)ui_shot_width, (int)ui_shot_height,
            SDL_PIXELFORMAT_ABGR8888, pixels, (int)ui_shot_width * 4);
        if (surface) {
            SDL_Surface *resized = want_w && want_h &&
                (want_w != surface->w || want_h != surface->h)
                ? SDL_ScaleSurface(surface, want_w, want_h, SDL_SCALEMODE_LINEAR) : NULL;
            SDL_Surface *bmp = ui_shot_request ? SDL_ConvertSurface(resized ? resized : surface,
                SDL_PIXELFORMAT_BGR24) : NULL;
            if (*path && (!ui_shot_request || bmp))
                ok = SDL_SaveBMP(bmp ? bmp : surface, path);
            SDL_DestroySurface(bmp);
            SDL_DestroySurface(resized);
            SDL_DestroySurface(surface);
        }
        gfx_gpu_unmap_transfer(gpu, ui_shot_transfer);
    }
    if (ui_shot_request) {
        SDL_LockMutex(shot_lock);
        if (shot_pending && shot_generation == ui_shot_request) {
            requested_w = want_w;
            requested_h = want_h;
            shot_result = ok;
            shot_pending = 0;
            SDL_SignalCondition(shot_cond);
        }
        SDL_UnlockMutex(shot_lock);
        ui_shot_request = 0;
    }
    if (ok) port_log("gfx: saved final UI frame %s\n", path);
    else port_log("gfx: could not save final UI frame %s: %s\n", path, SDL_GetError());
    gfx_gpu_release_transfer(gpu, ui_shot_transfer);
    ui_shot_transfer = NULL;
}
