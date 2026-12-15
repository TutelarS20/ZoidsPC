/* GX frame state that reaches the host window: the copy clear color (GXSetCopyClear) is
   what the window clears to until the renderer draws the game's frames. */
#include "types.h"
#include "gx_tev.h"
#include "gx_framebuffer.h"
#include "gx_internal.h"

static GXColor clear_color;

void port_gx_clear_update(void)
{
    port_gx_set_clear(clear_color.r, clear_color.g, clear_color.b, port_gx_efb_alpha ? clear_color.a : 255);
}

void GXSetCopyClear(GXColor clear_clr, u32 clear_z)
{
    (void)clear_z;
    clear_color = clear_clr;
    port_gx_clear_update();
}
