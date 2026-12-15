/* GameCube texture formats: sizes, decoding to RGBA8 and stable content hashes.
   Pure C, no graphics API: used by the renderer (port/src/gfx_tex.c) and the tests
   (port/tests/textest.c).

   Texture data is read as the GameCube stores it: big-endian, in 32-byte tiles (8x8 texels
   at 4 bpp, 8x4 at 8 bpp, 4x4 at 16 bpp; RGBA8 and its 4x4 tiles take two 32-byte halves,
   AR then GB). Palettes (TLUTs) are big-endian u16 entries. Levels of a mipmapped texture
   follow each other, each padded to whole tiles. */
#ifndef ZOIDS_GX_TEXDECODE_H
#define ZOIDS_GX_TEXDECODE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* GXTexFmt / GXCITexFmt values */
enum {
    GXT_I4 = 0x0, GXT_I8 = 0x1, GXT_IA4 = 0x2, GXT_IA8 = 0x3,
    GXT_RGB565 = 0x4, GXT_RGB5A3 = 0x5, GXT_RGBA8 = 0x6,
    GXT_C4 = 0x8, GXT_C8 = 0x9, GXT_C14X2 = 0xA,
    GXT_CMPR = 0xE,
};
/* GXTlutFmt */
enum { GXT_TL_IA8 = 0, GXT_TL_RGB565 = 1, GXT_TL_RGB5A3 = 2 };

int gxt_is_ci(unsigned fmt);                /* C4, C8, C14X2 */
int gxt_known(unsigned fmt);                /* a format this decoder handles */
const char *gxt_name(unsigned fmt);
/* tile size in texels and bytes per tile (RGBA8: 64) */
int gxt_tile(unsigned fmt, unsigned *tw, unsigned *th, unsigned *bytes);
/* bytes of one level / of `levels` levels (GXGetTexBufferSize), 0 for an unknown format */
size_t gxt_level_size(unsigned fmt, unsigned w, unsigned h);
size_t gxt_size(unsigned fmt, unsigned w, unsigned h, unsigned levels);

/* Decodes one level of w x h texels to RGBA8 (w * h * 4 bytes, rows top to bottom).
   Color-indexed formats need tlut (n_entries big-endian u16) and tlut_fmt; an index past
   the palette decodes as transparent black and makes the call return 2. Returns 0 for an
   unknown format, 1 on success. */
int gxt_decode(unsigned fmt, const void *data, unsigned w, unsigned h, const void *tlut, unsigned tlut_fmt,
               unsigned n_entries, uint8_t *rgba);

/* Smallest and largest palette index one level uses (color-indexed formats only). */
void gxt_index_range(unsigned fmt, const void *data, unsigned w, unsigned h, unsigned *min, unsigned *max);

/* XXH64 (https://github.com/Cyan4973/xxHash, the algorithm, written from its specification) */
uint64_t gxt_xxh64(const void *data, size_t len, uint64_t seed);

/* Stable texture name, independent of where the data sits in memory: hashes of the level-0
   texels and, for color-indexed formats, of the palette entries the texels use. Follows the
   naming of Dolphin's texture dumps and packs (tex1_<w>x<h>[_m]_<hash>[_<tlut hash>]_<fmt>),
   so packs made from Dolphin dumps can be matched. Returns the length written. */
int gxt_name_texture(char *out, size_t size, unsigned fmt, const void *data, unsigned w, unsigned h, int mipmapped,
                     const void *tlut, unsigned n_entries);

#ifdef __cplusplus
}
#endif

#endif
