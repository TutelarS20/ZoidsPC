#ifndef ZOIDS_GFX_DEVICE_INTERNAL_H
#define ZOIDS_GFX_DEVICE_INTERNAL_H

#include "gfx_state.h"

#ifdef ENABLE_DEBUG_MENU
extern GfxShader *profile_flat_fs;
extern int profile_gx_audit;
#endif
extern SDL_Mutex *gfx_lock;
extern SDL_Condition *fsr_frame_ready;
extern GfxShader *vs, *raw_vs, *fs;
extern GfxShader *paint_fs;
extern GfxShader *shadow_vs, *shadow_raw_vs, *shadow_fs;
extern GfxPipeline *copy_pipe;
extern GfxPipeline *scene_fade_pipe;
extern GfxPipeline *reactive_pipe, *fxaa_pipe;
extern GfxSampler *copy_near, *copy_linear;
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
extern GfxPipeline *rain_pipe;
extern GfxPipeline *drift_pipe;
extern GfxSampler *rain_sampler;
#endif
int particle_half_prepare(void);

#endif
