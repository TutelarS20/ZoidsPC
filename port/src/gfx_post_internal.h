#ifndef ZOIDS_GFX_POST_INTERNAL_H
#define ZOIDS_GFX_POST_INTERNAL_H

#include "gfx_state.h"

/* Froxel volumetric fog: FX x FY x FZ volume in one column-block atlas, where
   the 64 slices of a column are an 8x8 texel block, so its cost is independent
   of the display resolution. */
enum {
    FROXEL_X = 160,
    FROXEL_Y = 90,
    FROXEL_Z = 64,
    FROXEL_TILES = 8,
    FROXEL_ATLAS_W = FROXEL_X * FROXEL_TILES,
    FROXEL_ATLAS_H = FROXEL_Y * FROXEL_TILES
};
_Static_assert(FROXEL_Z == FROXEL_TILES * FROXEL_TILES,
               "froxel slice count must fill the 8x8 column block");
/* ZOIDS_VOLFOG_FROXEL=0 keeps the legacy per-pixel march (A/B reference);
   ZOIDS_VOLFOG_FROXEL=split renders froxel on the left half of the view and
   the legacy march on the right half in the same frame. */
enum { FOG_FROXEL_OFF, FOG_FROXEL_ON, FOG_FROXEL_SPLIT };
/*
 * Camera state a froxel inject was built with. The next inject reprojects its
 * slice centres through this snapshot, so it must describe the frame whose raw
 * atlas is now bound as history. Snapshot right after each successful inject.
 */
typedef struct FroxelSnapshot {
    float inv_view[12];   /* the inject's uniform+20 view block */
    float projection[16]; /* projection0/1 and viewport0/1 (POST_PROJECTION) */
    float src_rect[4];
    float zn, zf;
    unsigned epoch;
    unsigned scene;
    unsigned generation;  /* atlases are recreated -> history is invalid */
    int mode;             /* FOG_FROXEL_* the inject ran under */
    int valid;
} FroxelSnapshot;
extern GfxPipeline *post_pipe;
extern GfxPipeline *fog_pipe;
extern GfxTexture *fog_half;
extern GfxTexture *froxel_raw[2], *froxel_integrated;
extern int froxel_raw_index;
extern GfxPipeline *froxel_scan_pipe, *froxel_inject_pipe;
unsigned fog_grid_size(unsigned extent, unsigned divisor);
unsigned fog_grid_w(void);
unsigned fog_grid_h(void);
extern GfxPipeline *fog_temporal_pipe;
extern GfxTexture *fog_history_texture[2];
extern GfxTexture *fog_depth_history[2];
extern FroxelSnapshot froxel_prev;
extern unsigned froxel_generation;
extern unsigned froxel_jitter_cycle;
extern GfxTexture *gtao_raw, *gtao_blur;
extern GfxPipeline *gtao_pipe, *gtao_blur_pipe;
extern GfxPipeline *ssgi_pipe, *ssgi_temporal_pipe;
int draw_ssgi(GfxCmd *cmd, const float *uniform, const FogHistoryKey *key);
GfxTexture *ssgi_result(void);
void ssgi_reset(void);
extern GfxPipeline *ambient_light_filter_pipe, *ambient_light_composite_pipe;
float ssgi_strength(void);
uint64_t post_lighting_key(void);
extern int surface_compare_mode;
extern GfxSampler *post_linear;
extern int efb_depth_sampleable;
void post_projection(float uniform[POST_FLOATS], const float projection[7],
                            const float viewport[6], float camera_widen);
void draw_post(GfxCmd *cmd, const Frame *f, float uniform[POST_FLOATS],
                      const FogHistoryKey *key, int low_resolution, SunFrame *solar);
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
void post_inv_view(float *dst, const float cur[3][4], const float prev[3][4],
                          int has_prev, float alpha);
#endif
int post_camera_continuous(const float proj[7], const float prev[7],
                                  const float viewport[6], const float old_viewport[6]);

#endif
