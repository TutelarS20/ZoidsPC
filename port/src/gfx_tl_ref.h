#ifndef PORT_GFX_TL_REF_H
#define PORT_GFX_TL_REF_H
#include "port_host.h"
void port_gfx_tl_expand(const PortGfxRawVertex *raw, PortGfxVertex *out,
                        const PortGfxXform *xform);
void port_gfx_gpu_vertex(const PortGfxRawVertex *raw, PortGfxGpuVertex *gpu);
#endif
