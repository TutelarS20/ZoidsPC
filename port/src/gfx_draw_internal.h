#ifndef ZOIDS_GFX_DRAW_INTERNAL_H
#define ZOIDS_GFX_DRAW_INTERNAL_H

#include "gfx_state.h"

extern int debug_view;
extern int debug_skip_batch;
extern int debug_no_shadow;
extern int debug_no_particles;
extern unsigned long long stat_prims;
void profile_vertex_residency(void);
int particle_fog_on(void);
void draw_batches(GfxCmd *cmd, GfxPass *pass, const Frame *f, float alpha, unsigned from,
                         unsigned to, int w, int h, float scale, int mrt);

#endif
