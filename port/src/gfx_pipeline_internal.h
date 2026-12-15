#ifndef ZOIDS_GFX_PIPELINE_INTERNAL_H
#define ZOIDS_GFX_PIPELINE_INTERNAL_H

#include "gfx_state.h"

/* Ids and types mirror the layout(constant_id) declarations in shaders/geom.frag. */
enum {
    TEV_SPEC_ID_ON = 0,
    TEV_SPEC_ID_NSTAGES,
    TEV_SPEC_ID_STAGE0,
    TEV_SPEC_ID_ALPHA_CMP = TEV_SPEC_ID_STAGE0 + 16,
    TEV_SPEC_ID_ALPHA_ALWAYS,
    TEV_SPEC_ID_MISC_Z,
    TEV_SPEC_ID_SWAP0,
    TEV_SPEC_ID_SWAP1,
    TEV_SPEC_ID_SWAP2,
    TEV_SPEC_ID_SWAP3,
    TEV_SPEC_COUNT
};
extern int npipes;
extern unsigned tev_spec_created;
extern double tev_spec_create_ms_total, tev_spec_create_ms_max;
GfxPipeline *pipeline(unsigned key);
void tev_spec_values(const PortGfxTev *t, unsigned *v);
GfxPipeline *tev_spec_pipeline(unsigned key, const unsigned *v);

#endif
