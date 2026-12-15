#ifndef ZOIDS_GFX_OPTIONS_INTERNAL_H
#define ZOIDS_GFX_OPTIONS_INTERNAL_H

#include "gfx_state.h"

#define EFB_LINES 528 /* the GameCube EFB is 640x528; the displayed frame is its first 480 lines */
extern _Atomic float EFB_SCALE, DISP_SCALE;
extern _Atomic unsigned DISP_H;
extern SDL_AtomicInt scene_fade_recorded, scene_fade_rendered;
unsigned px(float scale, unsigned n);
unsigned wide_width(float scale, float aspect);
float display_layer_scale(float world_scale);
unsigned apply_upscale_preset(int mode, float aspect, float *world, float *output);
int apply_render_options(int mode);

#endif
