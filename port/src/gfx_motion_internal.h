#ifndef ZOIDS_GFX_MOTION_INTERNAL_H
#define ZOIDS_GFX_MOTION_INTERNAL_H

#include "gfx_state.h"

extern PortGfxXform *last_raw_xforms;
extern unsigned nlast_raw_xforms;
extern float (*prevpos)[4];
extern float (*legacypos)[4];
extern unsigned long long stat_matched, stat_match_total;
void save_raw_xforms(void);
extern unsigned legacy_bad_edges;
void match_previous(void);

#endif
