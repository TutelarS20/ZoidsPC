/* The game window: SDL3 with an SDL_GPU device (Vulkan; Direct3D 12 / Metal where SPIR-V is
   not available later). Every retrace the window shows the last frame the renderer
   (port/src/gfx.c) produced.

   Keys: F11 or Alt+Enter toggles fullscreen; closing the window quits the game.
   Window events are pumped on every present and, during long loads, from port_pump_events. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define CINTERFACE
#define COBJMACROS
#ifndef NTDDI_VERSION
#define NTDDI_VERSION 0x0A000000
#endif
#include <windows.h>
#include <shobjidl.h>
static const GUID port_iid_virtual_desktop_manager =
    {0xA5CD92FF, 0x29BE, 0x454C, {0x8D, 0x04, 0xD8, 0x28, 0x79, 0xFB, 0x3F, 0x1B}};
#endif

#include "port.h"
#include "vk/vk.h"
#include "port_debug.h"
#include "port_game.h"
#include "port_host.h"
#include "gfx_gpu.h"

static SDL_Window *window;
static SDL_GPUDevice *gpu;
static Uint64 last_pump;
static int threaded; /* port_window_loop runs on the main thread, the game on its own */

static int applied_vsync = -1, applied_fullscreen = -1; /* what the window has of g_port's */
static SDL_SpinLock option_lock;
static int option_pending, option_w, option_h, option_full, option_vsync, option_fps;
static int applied_w, applied_h, applied_fps;
void port_window_request_options(void)
{
    SDL_LockSpinlock(&option_lock);
    option_w = g_port.window_w; option_h = g_port.window_h;
    option_full = g_port.fullscreen; option_vsync = g_port.vsync;
    option_fps = g_port.max_fps;
    option_pending = 1;
    SDL_UnlockSpinlock(&option_lock);
}

#ifdef _WIN32
/* This API moves the game's own HWND without activating the destination desktop. */
static void move_to_virtual_desktop(void)
{
    HKEY key = NULL;
    BYTE *ids = NULL;
    DWORD type, bytes = 0;
    HRESULT hr;
    IVirtualDesktopManager *manager = NULL;
    int initialized = 0;
    HWND hwnd = (HWND)SDL_GetPointerProperty(SDL_GetWindowProperties(window),
                                               SDL_PROP_WINDOW_WIN32_HWND_POINTER, NULL);
    if (g_port.desktop <= 0)
        return;
    if (!hwnd || RegOpenKeyExW(HKEY_CURRENT_USER,
            L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\VirtualDesktops",
            0, KEY_QUERY_VALUE, &key) != ERROR_SUCCESS ||
        RegQueryValueExW(key, L"VirtualDesktopIDs", NULL, &type, NULL, &bytes) != ERROR_SUCCESS ||
        type != REG_BINARY || bytes < 16 || bytes % 16 ||
        (size_t)g_port.desktop > bytes / 16) {
        port_log("window: --desktop %d failed (desktop list unavailable or out of range)\n", g_port.desktop);
        goto done;
    }
    ids = malloc(bytes);
    if (!ids || RegQueryValueExW(key, L"VirtualDesktopIDs", NULL, &type, ids, &bytes) != ERROR_SUCCESS) {
        port_log("window: --desktop %d failed (cannot read desktop list)\n", g_port.desktop);
        goto done;
    }
    hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if (SUCCEEDED(hr))
        initialized = 1;
    else if (hr != RPC_E_CHANGED_MODE) {
        port_log("window: --desktop %d failed (COM initialization)\n", g_port.desktop);
        goto done;
    }
    hr = CoCreateInstance(&CLSID_VirtualDesktopManager, NULL, CLSCTX_ALL,
                          &port_iid_virtual_desktop_manager, (void **)&manager);
    if (FAILED(hr) || !manager) {
        port_log("window: --desktop %d failed (virtual desktop manager unavailable)\n", g_port.desktop);
        goto done;
    }
    {
        GUID desktop, actual;
        BOOL current = FALSE;
        memcpy(&desktop, ids + (g_port.desktop - 1) * 16, sizeof desktop);
        hr = manager->lpVtbl->MoveWindowToDesktop(manager, hwnd, &desktop);
        if (FAILED(hr)) {
            port_log("window: --desktop %d failed (MoveWindowToDesktop)\n", g_port.desktop);
        } else {
            BOOL confirmed = manager->lpVtbl->GetWindowDesktopId(manager, hwnd, &actual) == S_OK &&
                             IsEqualGUID(&actual, &desktop);
            manager->lpVtbl->IsWindowOnCurrentVirtualDesktop(manager, hwnd, &current);
            port_log("window: --desktop %d move %s, current-desktop=%s\n", g_port.desktop,
                     confirmed ? "confirmed" : "requested", current ? "yes" : "no");
        }
    }
done:
    if (manager)
        manager->lpVtbl->Release(manager);
    if (initialized)
        CoUninitialize();
    free(ids);
    if (key)
        RegCloseKey(key);
}

#endif

/* The window shows pictures at the display's rate from the main thread (port_window_loop),
   the game runs on its own: vsync paces the pictures. Without vsync: mailbox (no tearing)
   or immediate, paced by max_fps. */
static const char *set_present_mode(int vsync)
{
    const char *mode = "vsync";
    applied_vsync = vsync;
    if (port_renderer_vulkan()) {
        port_vk_set_vsync(vsync);
        return vsync ? "vsync" : "mailbox/immediate";
    }
    if (vsync) {
        SDL_SetGPUSwapchainParameters(gpu, window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, SDL_GPU_PRESENTMODE_VSYNC);
    } else if (SDL_WindowSupportsGPUPresentMode(gpu, window, SDL_GPU_PRESENTMODE_MAILBOX)) {
        SDL_SetGPUSwapchainParameters(gpu, window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, SDL_GPU_PRESENTMODE_MAILBOX);
        mode = "mailbox";
    } else if (SDL_WindowSupportsGPUPresentMode(gpu, window, SDL_GPU_PRESENTMODE_IMMEDIATE)) {
        SDL_SetGPUSwapchainParameters(gpu, window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, SDL_GPU_PRESENTMODE_IMMEDIATE);
        mode = "immediate";
    } else
        mode = "vsync (the only one)";
    return mode;
}

/* options changed elsewhere (the OPTION screen's PC section, F11) */
static void apply_options(void)
{
    int w, h, full, vsync;
    SDL_LockSpinlock(&option_lock);
    if (!option_pending) {
        SDL_UnlockSpinlock(&option_lock);
        return;
    }
    w = option_w; h = option_h; full = option_full; vsync = option_vsync;
    applied_fps = option_fps;
    option_pending = 0;
    SDL_UnlockSpinlock(&option_lock);
    if (vsync != applied_vsync)
        port_log("window: present mode %s\n", set_present_mode(vsync));
    if (full != applied_fullscreen) {
        applied_fullscreen = full;
        if (!SDL_SetWindowFullscreen(window, full != 0))
            port_log("window: fullscreen change failed: %s\n", SDL_GetError());
        else port_log("window: live fullscreen %d\n", full);
    }
    if (!full && (w != applied_w || h != applied_h)) {
        int requested_w = w, requested_h = h;
        if (w <= 0 || h <= 0) {
            h = 720; w = (int)(h * port_config_aspect() + .5f);
        }
        if (SDL_SetWindowSize(window, w, h)) {
            applied_w = requested_w; applied_h = requested_h;
            port_log("window: live size %dx%d\n", w, h);
        } else port_log("window: resize failed: %s\n", SDL_GetError());
    }
}

int port_window_init(void)
{
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
        port_log("window: SDL_Init failed: %s\n", SDL_GetError());
        return 0;
    }
    /* 720 lines high in the picture's shape (4:3: the 640x480 game at 1.5x), unless
       zoids_pc.ini gives a size */
    int ww = g_port.window_w, wh = g_port.window_h;
    applied_fps = g_port.max_fps;
    if (ww <= 0 || wh <= 0)
        wh = 720, ww = (int)(720.0f * port_config_aspect() + 0.5f);
#ifdef _WIN32
    int restore = 0, x = 0, y = 0, full = 0, foreground = 0;
    if (port_reset_code()) {
        char path[1024];
        snprintf(path, sizeof path, "%s/reset_window.txt", g_port.save_root);
        FILE *f = fopen(path, "r");
        if (f) {
            int valid, w, h;
            if (fscanf(f, "%d %d %d %d %d %d %d", &valid, &x, &y, &w, &h,
                       &full, &foreground) == 7 && valid && w > 0 && h > 0) {
                restore = 1;
                ww = w; wh = h;
                g_port.fullscreen = full != 0;
            }
            fclose(f);
            remove(path);
        }
    }
#endif
    if (port_config_vk_hidden())
        g_port.fullscreen = 0;
    window = SDL_CreateWindow(port_game == PORT_GAME_VS3 ? "Zoids VS III" : "Zoids: Battle Legends", ww, wh,
                              SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY |
                                  (port_renderer_vulkan() ? SDL_WINDOW_VULKAN : 0) |
                                  (port_config_vk_hidden() ? SDL_WINDOW_HIDDEN : 0) |
                                  (g_port.fullscreen
#ifdef _WIN32
                                   && !restore && !port_config_vk_hidden()
#endif
                                   ? SDL_WINDOW_FULLSCREEN : 0));
    applied_fullscreen = g_port.fullscreen;
    applied_w = g_port.window_w; applied_h = g_port.window_h;
    if (!window) {
        port_log("window: SDL_CreateWindow failed: %s\n", SDL_GetError());
        return 0;
    }
    SDL_HideCursor();
#ifdef _WIN32
    if (restore && !port_config_vk_hidden()) {
        SDL_SetWindowPosition(window, x, y);
        SDL_SyncWindow(window);
        if (g_port.fullscreen) {
            SDL_SetWindowFullscreen(window, true);
            SDL_SyncWindow(window);
        }
        if (foreground && g_port.desktop <= 0) {
            SDL_RaiseWindow(window);
            SetForegroundWindow((HWND)port_window_hwnd());
        }
    }
    move_to_virtual_desktop();
#endif
    if (port_renderer_vulkan()) {
        if (!port_vk_init(window, g_port.vsync, port_config_vk_validation(), port_config_ini_path())) {
            port_window_shutdown();
            return 0;
        }
        gfx_gpu_use_vulkan();
        GfxDevice *device = gfx_gpu_vk_device();
        if (!device || !port_gfx_init(port_config_vk_clear_only() ? NULL : device)) {
            port_window_shutdown();
            return 0;
        }
#ifdef _WIN32
        move_to_virtual_desktop();
#endif
        applied_vsync = g_port.vsync;
        return 1;
    }
    gfx_gpu_use_sdl();
    /* SPIR-V: one shader format for Vulkan on Windows, Linux and Android */
    gpu = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, true, NULL);
    if (!gpu || !SDL_ClaimWindowForGPUDevice(gpu, window)) {
        port_log("window: no SDL_GPU device: %s\n", SDL_GetError());
        return 0;
    }
    port_log("window: SDL %d.%d.%d, GPU driver %s, present mode %s\n", SDL_MAJOR_VERSION, SDL_MINOR_VERSION,
             SDL_MICRO_VERSION, SDL_GetGPUDeviceDriver(gpu), set_present_mode(g_port.vsync));
    port_gfx_init(gfx_gpu_sdl_device(gpu));
    return 1;
}

/* the window's HWND (NULL without one), for the debug server's screenshot command */
void *port_window_hwnd(void)
{
    if (!window)
        return NULL;
    return SDL_GetPointerProperty(SDL_GetWindowProperties(window), SDL_PROP_WINDOW_WIN32_HWND_POINTER, NULL);
}

void port_window_shutdown(void)
{
    if (port_renderer_vulkan()) port_vk_shutdown();
    if (gpu && window)
        SDL_ReleaseWindowFromGPUDevice(gpu, window);
    if (gpu)
        SDL_DestroyGPUDevice(gpu);
    if (window)
        SDL_DestroyWindow(window);
    gpu = NULL;
    window = NULL;
    SDL_Quit();
}

static void toggle_fullscreen(void)
{
    bool full = (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN) != 0;
    g_port.fullscreen = applied_fullscreen = !full;
    SDL_SetWindowFullscreen(window, !full);
}

void port_pump_events(void)
{
    SDL_Event ev;
    if (!window)
        return;
    last_pump = SDL_GetTicks();
    while (SDL_PollEvent(&ev)) {
        if (threaded && port_ui_event(&ev))
            continue;
        switch (ev.type) {
        case SDL_EVENT_QUIT:
        case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
            if (port_boot_cancel_paint()) {
                SDL_HideWindow(window);
                return;
            }
            port_log("window closed: quitting\n");
            if (threaded) { /* the game thread may be using the device: just leave */
                if (port_renderer_vulkan()) port_vk_save_cache();
                port_log_flush();
                _Exit(0);
            }
            port_window_shutdown();
            exit(0);
        case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
        case SDL_EVENT_WINDOW_RESTORED:
            if (port_renderer_vulkan()) port_vk_resize();
            port_input_event(&ev);
            break;
        case SDL_EVENT_KEY_DOWN:
            if (!ev.key.repeat && ev.key.key == SDLK_F9) {
                int on = !port_dbg_int("tint2d");
                port_dbg_set_int("tint2d", on);
                port_log("F9: 2D tint %s\n", on ? "on" : "off");
                break;
            }
            if (!ev.key.repeat &&
                (ev.key.key == SDLK_F11 || (ev.key.key == SDLK_RETURN && (ev.key.mod & SDL_KMOD_ALT)))) {
                toggle_fullscreen();
                break; /* Alt+Enter is not START */
            }
            if (!ev.key.repeat && ev.key.key == SDLK_F12) {
                g_port.capture_request = 1;
                port_log("F12: capturing the next frame\n");
                break;
            }
            port_input_event(&ev);
            break;
        default:
            port_input_event(&ev);
            break;
        }
    }
}

void port_window_present(void)
{
    if (!window || threaded) /* the window loop presents */
        return;
    port_pump_events();
    if (port_renderer_vulkan()) { port_vk_frame(); return; }
    SDL_GPUCommandBuffer *cmd = SDL_AcquireGPUCommandBuffer(gpu);
    if (!cmd)
        return;
    SDL_GPUTexture *target = NULL;
    Uint32 w, h;
    /* no waiting: when no swapchain image is free the frame is simply not shown */
    if (SDL_AcquireGPUSwapchainTexture(cmd, window, &target, &w, &h) && target)
        port_gfx_present((GfxCmd *)cmd, (GfxTexture *)target, w, h);
    SDL_SubmitGPUCommandBuffer(cmd);
}

/* called from file reads: a load can take seconds without a retrace */
void port_pump_events_throttled(void)
{
    if (window && !threaded && SDL_GetTicks() - last_pump >= 50)
        port_pump_events();
}

int port_window_threaded(void) { return threaded; }

/* The main thread once the game runs on its own: events, and a picture per display refresh
   (vsync), each drawn for that moment from the game's last frames (port/src/gfx.c). */
void port_window_loop(void)
{
    Uint64 next = 0, stat_start = SDL_GetTicksNS();
    unsigned pictures = 0;
    GfxTextureFormat vk_ui_format = GFX_TEXTUREFORMAT_INVALID;
    threaded = 1;
    if (port_config_vk_hidden())
        port_gfx_init_debug_capture();
    port_gfx_set_threaded(1);
    if (gpu) port_ui_init(gfx_gpu_sdl_device(gpu), SDL_GetGPUSwapchainTextureFormat(gpu, window), window);
    for (;;) {
        port_pump_events();
        apply_options();
        if (port_renderer_vulkan()) {
            int rc = port_vk_prepare_swapchain();
            if (rc > 0) {
                if (!port_config_vk_clear_only()) {
                    GfxTextureFormat format = port_vk_swapchain_format();
                    if (vk_ui_format == GFX_TEXTUREFORMAT_INVALID)
                        port_ui_init(gfx_gpu_vk_device(), format, window);
                    else if (vk_ui_format != format && !port_ui_set_target_format(format))
                        port_fatal("ui: could not rebuild ImGui swapchain pipelines");
                    vk_ui_format = format;
                }
                rc = port_vk_frame();
            }
            if (rc < 0) { port_log("vulkan: frame failed\n"); port_log_flush(); _Exit(1); }
            if (!rc && !port_vk_fsr_active()) SDL_Delay(10);
            if (rc > 0) pictures++;
        } else {
        SDL_GPUCommandBuffer *cmd = SDL_AcquireGPUCommandBuffer(gpu);
        if (!cmd) {
            SDL_Delay(1);
            continue;
        }
        SDL_GPUTexture *target = NULL;
        Uint32 w, h;
        if (SDL_WaitAndAcquireGPUSwapchainTexture(cmd, window, &target, &w, &h) && target) {
            port_gfx_present_frame((GfxCmd *)cmd, (GfxTexture *)target, w, h);
            port_ui_render((GfxCmd *)cmd, (GfxTexture *)target, w, h);
            if (port_gfx_ui_shot_record((GfxCmd *)cmd, (GfxTexture *)target, w, h,
                    SDL_GetGPUSwapchainTextureFormat(gpu, window) == SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM)) {
                GfxFence *fence = gfx_gpu_submit_fence((GfxCmd *)cmd);
                port_gfx_present_done(fence != NULL);
                if (fence) {
                    if (gfx_gpu_wait_fence(gfx_gpu_sdl_device(gpu), fence))
                        port_gfx_ui_shot_finish();
                    gfx_gpu_release_fence(gfx_gpu_sdl_device(gpu), fence);
                }
            } else {
            port_gfx_present_done(SDL_SubmitGPUCommandBuffer(cmd));
            }
            pictures++;
        } else {
            SDL_SubmitGPUCommandBuffer(cmd);
            SDL_Delay(10); /* minimized */
        }
        }
        Uint64 now = SDL_GetTicksNS();
        if (!applied_vsync && !port_vk_fsr_active()) {
            float hz = (float)applied_fps;
            if (hz <= 0) {
                const SDL_DisplayMode *m = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(window));
                hz = m && m->refresh_rate > 0 ? m->refresh_rate : 60.0f;
            }
            Uint64 period = (Uint64)(1e9f / hz);
            next = next && next + period > now && next < now + period ? next + period : now + period;
            if (next > now)
                SDL_DelayPrecise(next - now);
        }
        if (now - stat_start >= 10000000000ull) {
            if (port_renderer_vulkan())
                port_vk_report_frame_rates(now - stat_start, pictures);
            port_log("window: %.1f pictures/s%s\n", pictures * 1e9 / (double)(now - stat_start),
                     port_vk_fsr_active() ? " (FSR source)" : port_config_interpolate() ? " (interpolated)" : "");
            pictures = 0;
            stat_start = now;
        }
    }
}
