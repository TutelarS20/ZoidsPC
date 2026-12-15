#ifndef PORT_LENS_H
#define PORT_LENS_H
#include <stddef.h>
/* Per-model lens (visor/emissive) UV overrides, in texels of the 512x512
   reference atlas. The layout matches PortPaintParams.visor_uv:
   uv[0] = {y_min, y_max, t_min, t_max}
   uv[1] = {x_min at t_min, x_min at t_max, x_max at t_min, x_max at t_max}
   Precedence: ZOIDS_PAINT_LENS (environment) > masks.ini > built-in table.
   All functions are thread-safe; the tables live for the process lifetime. */
int port_lens_get(const char *model, float uv[2][4]); /* 1 when an override exists */
int port_lens_set(const char *model, const float uv[2][4]);
int port_lens_clear(const char *model);
void port_lens_path(char *out, size_t size); /* masks.ini next to paint.ini */
int port_lens_load(void); /* re-read masks.ini and ZOIDS_PAINT_LENS */
int port_lens_save(void); /* atomic rewrite of masks.ini (never the game data) */
int port_lens_parse_env(const char *text); /* "a08:90,108,...[;b02:...]" */
int port_lens_entry(unsigned index, char *model, size_t cap, float uv[2][4]);
unsigned port_lens_count(void);
#endif
