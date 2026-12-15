/* Portrait cache: PNG files of rendered zoid portraits, split out of gfx.c. */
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

static int portrait_cache_path(unsigned long long hash, char *path, size_t size)
{
    const char *base = port_config_base_dir();
    char dir[1024];
    if (SDL_snprintf(dir, sizeof dir, "%sportraits", base) < 0 ||
        SDL_snprintf(path, size, "%s/%016llx.png", dir, hash) < 0)
        return 0;
    return 1;
}

int port_portrait_cache_exists(unsigned long long hash)
{
    char path[1200];
    SDL_PathInfo info;
    return hash && portrait_cache_path(hash, path, sizeof path) &&
           SDL_GetPathInfo(path, &info);
}

void port_portrait_cache_set_hash(unsigned long long hash)
{
    requested_portrait_hash = hash;
}

/* Frame the visible pixels, which fit more tightly than a projected 3D box. */
static SDL_Surface *fit_portrait(SDL_Surface *surface)
{
    int left = surface->w, top = surface->h, right = -1, bottom = -1;
    for (int y = 0; y < surface->h; ++y) {
        const Uint8 *row = (const Uint8 *)surface->pixels + y * surface->pitch;
        for (int x = 0; x < surface->w; ++x) {
            if (row[x * 4 + 3] <= 8)
                continue;
            left = SDL_min(left, x);
            right = SDL_max(right, x);
            top = SDL_min(top, y);
            bottom = y;
        }
    }
    if (right < left || bottom < top)
        return NULL;
    const SDL_Rect crop = {left, top, right - left + 1, bottom - top + 1};
    const float scale = 440.0f / SDL_max(crop.w, crop.h);
    const int w = SDL_max(1, (int)(crop.w * scale + 0.5f));
    const int h = SDL_max(1, (int)(crop.h * scale + 0.5f));
    const SDL_Rect dst = {(surface->w - w) / 2, (surface->h - h) / 2, w, h};
    SDL_Surface *framed = SDL_CreateSurface(surface->w, surface->h, SDL_PIXELFORMAT_ABGR8888);
    if (!framed)
        return NULL;
    SDL_SetSurfaceBlendMode(surface, SDL_BLENDMODE_NONE);
    if (!SDL_FillSurfaceRect(framed, NULL, 0) ||
        !SDL_BlitSurfaceScaled(surface, &crop, framed, &dst, SDL_SCALEMODE_LINEAR)) {
        SDL_DestroySurface(framed);
        return NULL;
    }
    return framed;
}

int write_portrait_png_from(unsigned long long hash, GfxTexture *source)
{
    char path[1200], temp[1240], dir[1024];
    const char *base = port_config_base_dir();
    const unsigned w = 512, h = 512;
    const Uint32 bytes = w * h * 4;
    GfxTransferInfo ti = {SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD, bytes};
    GfxTransfer *transfer;
    GfxCmd *cmd;
    GfxPass *copy;
    GfxFence *fence;
    unsigned char *pixels;
    SDL_Surface *surface;
    int ok = 0;
    if (!source || !portrait_cache_path(hash, path, sizeof path))
        return 0;
    SDL_snprintf(dir, sizeof dir, "%sportraits", base);
    if (!SDL_CreateDirectory(dir) && !SDL_GetPathInfo(dir, NULL))
        return 0;
    SDL_snprintf(temp, sizeof temp, "%s.tmp-%lu.png", path, (unsigned long)SDL_GetTicks());
    transfer = gfx_gpu_create_transfer((GfxDevice *)gpu, &ti);
    if (!transfer) return 0;
    cmd = gfx_gpu_acquire_command((GfxDevice *)gpu);
    if (!cmd) goto done;
    copy = gfx_gpu_begin_copy(cmd);
    if (!copy) {
        gfx_gpu_release_command(cmd);
        goto done;
    }
    gfx_gpu_download_texture(copy, source, transfer, w, h);
    gfx_gpu_end_copy(copy);
    fence = gfx_gpu_submit_fence(cmd);
    if (!fence) goto done;
    if (!gfx_gpu_wait_fence((GfxDevice *)gpu, fence)) {
        gfx_gpu_release_fence((GfxDevice *)gpu, fence);
        goto done;
    }
    gfx_gpu_release_fence((GfxDevice *)gpu, fence);
    pixels = gfx_gpu_map_transfer((GfxDevice *)gpu, transfer, false);
    if (!pixels) goto done;
    surface = SDL_CreateSurfaceFrom((int)w, (int)h, SDL_PIXELFORMAT_ABGR8888, pixels, (int)w * 4);
    if (surface) {
        SDL_Surface *framed = fit_portrait(surface);
        if (framed)
            ok = SDL_SavePNG(framed, temp) && SDL_RenamePath(temp, path);
        SDL_DestroySurface(framed);
        SDL_DestroySurface(surface);
    }
    gfx_gpu_unmap_transfer((GfxDevice *)gpu, transfer);
    if (!ok) SDL_RemovePath(temp);
done:
    gfx_gpu_release_transfer((GfxDevice *)gpu, transfer);
    return ok;
}

int write_portrait_png(unsigned long long hash)
{
    return write_portrait_png_from(hash, portrait_texture);
}
