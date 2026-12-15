/* GX functions that compute values the game uses (sizes, line counts); no rendering here.
   Same results as the SDK's (src/sdk/gx/texture.c, framebuffer.c). */
#include "types.h"
#include "gx_texture.h"
#include "gx_framebuffer.h"

/* tile size of a texture format: 1 << shift_x texels wide, 1 << shift_y high, 32 bytes
   (64 for RGBA8 / Z24X8, stored as two 32-byte halves) */
static void tile_shift(u32 format, u32 *shift_x, u32 *shift_y)
{
    switch (format) {
    case 0x0: /* I4 */
    case 0x8: /* C4 */
    case 0xE: /* CMPR */
    case 0x20: /* R4 copy */
    case 0x30: /* Z4 copy */
        *shift_x = 3, *shift_y = 3;
        break;
    case 0x1: /* I8 */
    case 0x2: /* IA4 */
    case 0x9: /* C8 */
    case 0x11: /* Z8 */
    case 0x22: case 0x27: case 0x28: case 0x29: case 0x2A: case 0x39: case 0x3A:
        *shift_x = 3, *shift_y = 2;
        break;
    case 0x3: /* IA8 */
    case 0x4: /* RGB565 */
    case 0x5: /* RGB5A3 */
    case 0x6: /* RGBA8 */
    case 0xA: /* C14X2 */
    case 0x13: /* Z16 */
    case 0x16: /* Z24X8 */
    case 0x23: case 0x2B: case 0x2C: case 0x3C:
        *shift_x = 2, *shift_y = 2;
        break;
    default:
        *shift_x = *shift_y = 0;
        break;
    }
}

u32 GXGetTexBufferSize(u16 width, u16 height, u32 format, u8 mipmap, u8 max_lod)
{
    u32 sx, sy, tile_bytes, size = 0, level;
    tile_shift(format, &sx, &sy);
    tile_bytes = (format == 0x6 || format == 0x16) ? 64 : 32;
    if (mipmap == 1) {
        for (level = 0; level < max_lod; level++) {
            size += tile_bytes * (((width + (1u << sx) - 1) >> sx) * ((height + (1u << sy) - 1) >> sy));
            if (width == 1 && height == 1)
                break;
            width = width > 1 ? width >> 1 : 1;
            height = height > 1 ? height >> 1 : 1;
        }
        return size;
    }
    return tile_bytes * (((width + (1u << sx) - 1) >> sx) * ((height + (1u << sy) - 1) >> sy));
}

static u16 copy_src_height = 480;

void GXSetDispCopySrc(u16 left, u16 top, u16 width, u16 height)
{
    (void)left;
    (void)top;
    (void)width;
    copy_src_height = height;
}

/* lines of the external framebuffer produced from the copy source at this vertical scale */
u32 GXSetDispCopyYScale(f32 scale)
{
    u32 iscale = (u32)(256.0f / scale) & 0x1FF;
    if (iscale == 0)
        iscale = 256;
    return ((u32)(copy_src_height - 1) * 256) / iscale + 1;
}
