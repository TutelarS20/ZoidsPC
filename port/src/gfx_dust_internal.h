#ifndef ZOIDS_GFX_DUST_INTERNAL_H
#define ZOIDS_GFX_DUST_INTERNAL_H

#include "gfx_state.h"

enum { DUST_SIM_RES = 256, DUST_SIM_MAX_BRUSH = 16, DUST_SIM_MAX_FOOT = 32 };
#define DUST_SIM_SIZE 512.0f
typedef struct DustSimLast {
    float x, z;
    int valid;
} DustSimLast;
extern GfxTexture *dust_sim_tex[2];
extern GfxPipeline *dust_sim_pipe;
extern int dust_sim_index;
extern int dust_sim_ready;
extern long dust_sim_serial;
extern float dust_sim_min[2];
extern int dust_sim_have_min;
extern DustSimLast dust_sim_last[DUST_SIM_MAX_BRUSH];
void dust_fill_post(const Frame *f, float uniform[POST_FLOATS],
                           int ground_valid, float ground_y);
int dust_sim_requested(void);
extern SDL_AtomicInt footstep_dust_live;
int dust_path_available(const Frame *f, int froxel);
GfxTexture *dust_sim_step(GfxCmd *cmd, const Frame *f,
                                 const float uniform[POST_FLOATS]);

#endif
