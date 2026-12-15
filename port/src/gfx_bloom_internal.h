#ifndef ZOIDS_GFX_BLOOM_INTERNAL_H
#define ZOIDS_GFX_BLOOM_INTERNAL_H

#include "gfx_state.h"

enum { BLOOM_LEVELS = 5 };
extern GfxTextureFormat bloom_format;
extern GfxPipeline *bloom_down_pipe, *bloom_up_pipe, *bloom_composite_pipe;
extern int bloom_unavailable_logged;
extern GfxPipeline *glare_pipe, *solar_glare_pipe;
extern GfxPipeline *sun_shafts_pipe;
typedef struct SolarGlareUniform {
    float screen[4], sun[4], world_rect[4], animation[4];
} SolarGlareUniform;
struct SunFrame {
    SolarGlareUniform uniform;
    GfxTextureSamplerBinding clouds;
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    PortDbgSkyUBO sky;
#endif
};
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
extern GfxPipeline *solar_glare_probe_pipe;
void draw_sun_shafts(GfxCmd *cmd, GfxTexture *target, unsigned target_w, unsigned target_h,
                     const float *post, float rain, SunFrame *solar);
#endif
int bloom_env_off(void);
void bloom_release(void);
void draw_bloom(GfxCmd *cmd, GfxTexture *target, unsigned target_w,
                       unsigned target_h, float visor_emission, const float world_rect[4],
                       SunFrame *solar);

#endif
