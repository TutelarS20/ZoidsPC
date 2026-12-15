#ifndef ZOIDS_GFX_REPLAY_INTERNAL_H
#define ZOIDS_GFX_REPLAY_INTERNAL_H

#include "gfx_state.h"

extern GfxTexture *efb, *efb_depth, *efb_velocity, *efb_coverage, *efb_effects, *shadow_atlas;
extern GfxTexture *portrait_precache_texture, *portrait_precache_depth;
extern GfxSampler *shadow_sampler;
extern int shadow_atlas_size, shadow_atlas_sampleable;
extern SDL_AtomicInt live_atlas_size;
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
extern GfxPipeline *shadow_clear_pipe;
#endif
extern GfxTexture *disp_depth;
extern GfxTextureFormat depth_format;
extern GfxTexture *env_cube, *env_cube_depth, *env_cube_fallback;
extern GfxSampler *env_cube_sampler;
extern const SDL_FColor env_clear;
int garage_fx_log_enabled(void);
extern GfxTextureFormat shadow_depth_format;
extern int replay_shadow_filter;
extern int recording_env, replay_env_filter;
extern int replay_portrait_filter;
void garage_fx_log_frame(const Frame *f, Uint64 frame_start,
                                double shadow_ms, double env_ms, unsigned shadow_batches,
                                unsigned env_replays);
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
unsigned replay_shadow_atlas(Frame *f, GfxCmd *cmd);
#endif
void replay_env_cube(const Frame *f, GfxCmd *cmd);
void replay_portrait(const Frame *f, GfxCmd *cmd);
void finish_portrait_precache(const Frame *f);
void replay_portrait_precache(const Frame *f, GfxCmd *cmd);

#endif
