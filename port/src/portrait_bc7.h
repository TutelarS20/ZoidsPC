#pragma once
#include <SDL3/SDL.h>
#define PORT_PORTRAIT_BC7_BYTES (512u * 512u)
#define PORT_PORTRAIT_DDS_HEADER 148u
#ifdef __cplusplus
extern "C" {
#endif
void port_portrait_bc7_start(const char *base);
/* Returns the entire DDS allocation, including the header. Free with SDL_free. */
void *port_portrait_bc7_read(const char *path);
#ifdef __cplusplus
}
#endif
