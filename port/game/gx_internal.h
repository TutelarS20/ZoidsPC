/* Shared between the parts of the port's GX layer (port/game/gx_*.c). */
#ifndef ZOIDS_PORT_GX_INTERNAL_H
#define ZOIDS_PORT_GX_INTERNAL_H

#include "types.h"
#include "../include/port_host.h"

/* gx_geom.c: decodes the pending write-gather primitive; every GX call that changes how
   primitives are drawn calls it first */
void port_gx_flush(void);

/* gx_tex.c: the binding of what texture map m holds (0 = none) */
unsigned port_gx_tex_map(u32 m);

/* gx_tev.c: the TEV state for the next primitive, the binding of each map its stages sample,
   and the texture coordinates they use (bit n: GX_TEXCOORDn) */
const PortGfxTev *port_gx_tev(unsigned tex[PORT_GFX_TEX_MAPS], u32 *coords, int shadow);

/* gx_geom.c: whether the EFB pixel format keeps alpha (GXSetPixelFmt: only RGBA6_Z24 does;
   in the others destination alpha reads as 1) */
extern u8 port_gx_efb_alpha;
/* gx_frame.c: sends the clear color again (its alpha depends on the pixel format) */
void port_gx_clear_update(void);

#endif
