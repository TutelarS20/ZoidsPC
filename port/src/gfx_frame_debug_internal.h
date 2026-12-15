#ifndef ZOIDS_GFX_FRAME_DEBUG_INTERNAL_H
#define ZOIDS_GFX_FRAME_DEBUG_INTERNAL_H

#include "gfx_state.h"

typedef struct CaptureJob { Frame *frame; int save; } CaptureJob;
void SDLCALL capture_frame(void *arg);

#endif
