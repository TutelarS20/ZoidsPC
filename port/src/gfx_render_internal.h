#ifndef ZOIDS_GFX_RENDER_INTERNAL_H
#define ZOIDS_GFX_RENDER_INTERNAL_H

#include "gfx_state.h"
#include "vk/vk_fsr.h"

int farm_reuse_enabled(void);
void gfx_draw_weather(const Frame *f, GfxCmd *cmd, GfxPass *pass,
                      const PortGfxXform *xform, float alpha);
void render_frame_with_fsr(Frame *f, float alpha, GfxCmd *cmd, GfxTexture *hudless, PortFsrFrame *fg,
                                  unsigned hudless_w, unsigned hudless_h);

#endif
