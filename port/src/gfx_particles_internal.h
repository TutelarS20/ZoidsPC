#ifndef ZOIDS_GFX_PARTICLES_INTERNAL_H
#define ZOIDS_GFX_PARTICLES_INTERNAL_H

#include "gfx_state.h"

void port_cpu_prof_game_frame(void);
extern GfxTexture *particle_half_color, *particle_half_depth, *particle_half_cov;
extern GfxPipeline *particle_depth_pipe, *particle_composite_pipe;
extern unsigned particle_half_w, particle_half_h;
extern int particle_half_failed, particle_half_pipeline;
void run_copy(GfxCmd *cmd, const Copy *k);
void draw_text_batches(GfxCmd *cmd, GfxPass **pass,
                              GfxColorTarget *colors, unsigned color_count,
                              GfxColorTarget *color, GfxDepthTarget *depth,
                              const Frame *f, float alpha, unsigned from, unsigned to,
                              unsigned *text, unsigned text_end,
                              unsigned w, unsigned h, unsigned visible, float scale, int mrt);
int particle_half_enabled(void);
void cpu_prof_presented(double entry_ns, unsigned batches);
void particle_half_release(void);
void particle_half_fail(const char *what);
void draw_world_text_batches(GfxCmd *cmd, GfxPass **pass,
                                    GfxColorTarget *colors, unsigned color_count,
                                    GfxColorTarget *color, GfxDepthTarget *depth,
                                    const Frame *f, float alpha, unsigned from, unsigned to,
                                    unsigned *text, unsigned text_end,
                                    unsigned w, unsigned h, unsigned visible, float scale, int mrt);
void particle_half_frame_tick(void);
void draw_merge_frame_tick(void);

#endif
