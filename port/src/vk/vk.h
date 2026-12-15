#ifndef ZOIDS_VK_H
#define ZOIDS_VK_H
#include "../gfx_gpu.h"
int port_vk_init(SDL_Window *window, int vsync, int validation, const char *ini_path);
void port_vk_shutdown(void);
void port_vk_save_cache(void);
int port_vk_frame(void);
int port_vk_prepare_swapchain(void); /* 1: ready, 0: try again, -1: failed */
GfxTextureFormat port_vk_swapchain_format(void);
int port_vk_fsr_active(void);
void port_vk_report_frame_rates(Uint64 elapsed_ns, unsigned submitted);
void port_vk_resize(void);
void port_vk_set_vsync(int vsync);
#endif
