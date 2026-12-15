#include "joint.h"
#include "os_font.h"
#include "gx_attr.h"
#include "gx_geometry.h"
#ifdef ZOIDS_PORT64
#include "port_os_font.h"
extern OSFontHeader *FontData;
extern s16 FontSize;
#endif

extern void *LastSheet;
extern void LoadSheet(void *image, GXTexMapID id);
#ifdef ZOIDS_PORT64
/* port64: the definition's parameter order (floats and integers use separate registers
   on PowerPC, so this prototype worked there); the macro keeps the calls below as they are */
extern void DrawFontChar2b(f32 x, s32 s, s32 t, s32 width, f32 y, f32 z, f32 scale);
#define DrawFontChar2b(s, t, width, x, y, z, scale) DrawFontChar2b(x, s, t, width, y, z, scale)
#else
extern void DrawFontChar2b(s32 s, s32 t, s32 width, f32 x, f32 y, f32 z, f32 scale);
#endif
extern f32 fontWX(char *text);

void DrawFontChar00(char *string, HSD_JObj *joint, f32 scale, f32 limit
#ifdef ZOIDS_PORT64
                    , f32 box_width
#endif
)
{
    s32 width;
    void *image;
    s32 s;
    s32 t;
    GXColor color = { 0xFF, 0x00, 0xFF, 0xC8 };
    register f32 dx;
    f32 x;
    f32 y;
    f32 z;

    x = joint->matrix[0][3];
    y = joint->matrix[1][3];
    z = joint->matrix[2][3];
    LastSheet = 0;
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 4);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_S16, 0);
#ifdef ZOIDS_PORT64
    if (port_os_font_collect(string,x,y,z,scale,
            scale*(FontData->cellHeight*FontSize/16/FontData->cellWidth),
            -24.f*scale,0,box_width,'\r',limit>0?1:0,0)) return;
    f32 x0=0,x1=0,unused;
    port_gx_text_point(0,x,y,z,&x0,&unused);
    port_gx_text_point(0,x+box_width,y,z,&x1,&unused);
    int group=port_native_rect_begin(x0,x1);
#endif
    dx = 0.0f;
    if (limit)
        dx = 0.5 * (limit - scale * fontWX(string));
    while (*string != 0) {
        if (*string == '\n') {
            dx = 0.0f;
            string++;
            if (limit)
                dx = 0.5 * (limit - scale * fontWX(string));
        } else if (*string == '\r') {
            y -= 24.0f * scale;
            dx = 0.0f;
            string++;
            if (limit)
                dx = 0.5 * (limit - scale * fontWX(string));
        } else {
            string = OSGetFontTexture(string, &image, &s, &t, &width);
            LoadSheet(image, GX_TEXMAP0);
            DrawFontChar2b(s, t, width, x + dx, y, z, scale);
            dx += width * scale;
        }
    }
#ifdef ZOIDS_PORT64
    port_native_text_end(group);
#endif
    joint = joint;
}
