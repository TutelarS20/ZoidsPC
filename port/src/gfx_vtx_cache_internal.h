#ifndef ZOIDS_GFX_VTX_CACHE_INTERNAL_H
#define ZOIDS_GFX_VTX_CACHE_INTERNAL_H

#include "gfx_state.h"

extern size_t vtx_cache_pending_bytes;
void vtx_cache_prepare(Frame *f);
void vtx_cache_log_window(void);
void vtx_cache_upload_raw(Frame *f, GfxPass *cp);
void vtx_cache_submit_result(int submitted);

#endif
