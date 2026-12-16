/* Shared between the renderer's files (port/src/gfx*.c). */
#ifndef ZOIDS_GFX_INTERNAL_H
#define ZOIDS_GFX_INTERNAL_H

#include <SDL3/SDL.h>
#include "gfx_gpu.h"
#include "paint.h"

/* gfx_tex.c: textures for the GX layer's bindings */
int gfx_tex_init(GfxDevice *device);
/* log2(world/display) while a temporal upscaler is active, 0 otherwise or when disabled
   (gfx.c). gfx_tex.c adds it to mipmapped world draws only. */
float port_gfx_upscale_lod_bias(void);
/* records the uploads queued since the last call (textures first used this frame) */
void gfx_tex_upload(GfxCmd *cmd);
/* texture and sampler of a binding (0: a 1x1 white texture, for untextured draws) */
GfxTextureSamplerBinding gfx_tex_binding(unsigned binding);
int gfx_tex_opaque(unsigned binding);
Uint64 gfx_tex_source_hash(unsigned binding);
/* The presentation slots can outlive a cache entry (and can be replayed). */
void gfx_retire_texture(GfxTexture *texture);
/* after the frame's draws are submitted: bindings start over, unused textures are released */
void gfx_tex_end_frame(void);
/* EFB copies: the render target (w x h) a copy to dest goes to. A texture loaded from dest
   samples it while dest's size bytes stay as they are now (the caller has filled them). */
GfxTexture *gfx_tex_copy_target(const void *dest, unsigned size, unsigned w, unsigned h);
int gfx_tex_is_copy(unsigned binding);
int gfx_tex_paint(unsigned binding, int pack, int palette, GfxTextureSamplerBinding layers[PAINT_LAYERS],
                  GfxTextureSamplerBinding *source);
int gfx_tex_paint_auto(unsigned id, int *pack, int *variant);
void gfx_tex_stats(unsigned *textures, unsigned long long *bytes, unsigned *decoded, unsigned *hd);

#endif
