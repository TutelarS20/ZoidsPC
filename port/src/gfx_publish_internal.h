#ifndef ZOIDS_GFX_PUBLISH_INTERNAL_H
#define ZOIDS_GFX_PUBLISH_INTERNAL_H

#include "gfx_state.h"

extern int recording_shadow;
int fog_camera_inverse(const float view[3][4], const float projection[7],
                       const float viewport[6], float inv[3][4]);

#endif
