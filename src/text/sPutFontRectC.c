#include "gx_tev.h"
#include "joint.h"

extern void sPutFontRect0(char *string, HSD_JObj *top_left, HSD_JObj *bottom_right, GXColor color, GXColor shadow,
                          s32 alpha, u32 flags, s32 mode);

void sPutFontRectC(char *string, HSD_JObj *top_left, HSD_JObj *bottom_right, BYVAL_PTR(GXColor, color), BYVAL_PTR(GXColor, shadow),
                  s32 alpha, u32 flags)
{
#ifdef ZOIDS_PORT64
    BYVAL_BIND(GXColor, color);
    BYVAL_BIND(GXColor, shadow);
#endif
    sPutFontRect0(string, top_left, bottom_right, *color, *shadow, alpha, flags, 1);
}
