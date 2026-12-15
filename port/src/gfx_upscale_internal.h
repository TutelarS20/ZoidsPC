#ifndef ZOIDS_GFX_UPSCALE_INTERNAL_H
#define ZOIDS_GFX_UPSCALE_INTERNAL_H

#include "gfx_state.h"
#include "vk/vk_fsr.h"

extern GfxTexture *world_post_color, *upscale_result, *upscale_depth, *upscale_velocity;
extern GfxTexture *reactive_mask;
extern uint64_t reactive_serial;
extern float world_jitter_x, world_jitter_y;
int get_temporal_inputs(const Frame *f, PortFsrFrame *output);
int draw_fxaa(GfxCmd *cmd, GfxTexture *source, unsigned source_height);
int ensure_world_post_color(void);
int ensure_temporal_targets(void);
int ensure_upscale_targets(unsigned width, unsigned height);
int fsr_reactive_enabled(void);
int ensure_reactive_mask(void);
void draw_reactive_mask(GfxCmd *cmd);
int ensure_debug_velocity(void);
void draw_debug_velocity(GfxCmd *cmd);
int ensure_debug_reactive(void);
void draw_debug_reactive(GfxCmd *cmd);
float jitter_sample(unsigned index, unsigned base);

#endif
