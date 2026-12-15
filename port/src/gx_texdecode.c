/* GameCube texture decoding, sizes and hashes (see port/include/gx_texdecode.h).

   Channel expansion follows the hardware: 5- and 6-bit fields replicate their high bits
   (v << 3 | v >> 2), 4-bit fields multiply by 0x11, the 3-bit alpha of RGB5A3 by 0x24 plus
   its top bit. Intensity formats (I4, I8) put the intensity in all four channels, as the
   texture unit returns it. CMPR is S3TC/BC1 with big-endian endpoints, 2-bit indices with
   the first texel in the high bits, and four 4x4 sub-blocks per 8x8 tile (left to right, top
   to bottom); its two interpolated colors are 5/8 + 3/8 blends on the hardware (BC1 uses
   thirds), and in three-color mode the fourth color is transparent. */
#include "gx_texdecode.h"

#include <stdio.h>
#include <string.h>

int gxt_is_ci(unsigned fmt) { return fmt == GXT_C4 || fmt == GXT_C8 || fmt == GXT_C14X2; }

int gxt_tile(unsigned fmt, unsigned *tw, unsigned *th, unsigned *bytes)
{
    unsigned w, h, b = 32;
    switch (fmt) {
    case GXT_I4: case GXT_C4: case GXT_CMPR: w = 8; h = 8; break;
    case GXT_I8: case GXT_IA4: case GXT_C8: w = 8; h = 4; break;
    case GXT_IA8: case GXT_RGB565: case GXT_RGB5A3: case GXT_C14X2: w = 4; h = 4; break;
    case GXT_RGBA8: w = 4; h = 4; b = 64; break;
    default: return 0;
    }
    if (tw) *tw = w;
    if (th) *th = h;
    if (bytes) *bytes = b;
    return 1;
}

int gxt_known(unsigned fmt) { return gxt_tile(fmt, NULL, NULL, NULL); }

const char *gxt_name(unsigned fmt)
{
    switch (fmt) {
    case GXT_I4: return "I4";
    case GXT_I8: return "I8";
    case GXT_IA4: return "IA4";
    case GXT_IA8: return "IA8";
    case GXT_RGB565: return "RGB565";
    case GXT_RGB5A3: return "RGB5A3";
    case GXT_RGBA8: return "RGBA8";
    case GXT_C4: return "C4";
    case GXT_C8: return "C8";
    case GXT_C14X2: return "C14X2";
    case GXT_CMPR: return "CMPR";
    default: return "?";
    }
}

size_t gxt_level_size(unsigned fmt, unsigned w, unsigned h)
{
    unsigned tw, th, b;
    if (!gxt_tile(fmt, &tw, &th, &b) || !w || !h)
        return 0;
    return (size_t)((w + tw - 1) / tw) * ((h + th - 1) / th) * b;
}

size_t gxt_size(unsigned fmt, unsigned w, unsigned h, unsigned levels)
{
    size_t total = 0;
    for (unsigned l = 0; l < levels; l++) {
        total += gxt_level_size(fmt, w, h);
        w = w > 1 ? w / 2 : 1;
        h = h > 1 ? h / 2 : 1;
    }
    return total;
}

/* ---- channel helpers ------------------------------------------------------------------- */
static unsigned be16(const uint8_t *p) { return (unsigned)p[0] << 8 | p[1]; }
static uint8_t x5(unsigned v) { return (uint8_t)(v << 3 | v >> 2); }
static uint8_t x6(unsigned v) { return (uint8_t)(v << 2 | v >> 4); }
static uint8_t x4(unsigned v) { return (uint8_t)(v * 0x11); }
static uint8_t x3(unsigned v) { return (uint8_t)(v << 5 | v << 2 | v >> 1); }

static void put(uint8_t *o, uint8_t r, uint8_t g, uint8_t b, uint8_t a) { o[0] = r, o[1] = g, o[2] = b, o[3] = a; }

static void rgb565(uint8_t *o, unsigned v) { put(o, x5(v >> 11), x6((v >> 5) & 63), x5(v & 31), 255); }

static void rgb5a3(uint8_t *o, unsigned v)
{
    if (v & 0x8000)
        put(o, x5((v >> 10) & 31), x5((v >> 5) & 31), x5(v & 31), 255);
    else
        put(o, x4((v >> 8) & 15), x4((v >> 4) & 15), x4(v & 15), x3((v >> 12) & 7));
}

/* palette entry (big-endian u16) */
static void tlut_color(uint8_t *o, unsigned v, unsigned tlut_fmt)
{
    switch (tlut_fmt) {
    case GXT_TL_IA8: put(o, (uint8_t)v, (uint8_t)v, (uint8_t)v, (uint8_t)(v >> 8)); break;
    case GXT_TL_RGB565: rgb565(o, v); break;
    default: rgb5a3(o, v); break;
    }
}

/* index of texel (x, y) inside its tile, for the tiled formats */
typedef struct Walk {
    unsigned tw, th, tiles_x, bytes;
} Walk;

static const uint8_t *tile_at(const uint8_t *data, const Walk *k, unsigned x, unsigned y)
{
    return data + ((size_t)(y / k->th) * k->tiles_x + x / k->tw) * k->bytes;
}

static unsigned texel_index(unsigned fmt, const uint8_t *data, const Walk *k, unsigned x, unsigned y)
{
    const uint8_t *t = tile_at(data, k, x, y);
    unsigned i = (y % k->th) * k->tw + x % k->tw;
    switch (fmt) {
    case GXT_C4: return (t[i / 2] >> ((i & 1) ? 0 : 4)) & 15;
    case GXT_C8: return t[i];
    default: return be16(t + i * 2) & 0x3FFF; /* C14X2 */
    }
}

/* ---- CMPR -------------------------------------------------------------------------------- */
static uint8_t blend58(unsigned a, unsigned b) { return (uint8_t)((a * 5 + b * 3) >> 3); }

static void cmpr_block(const uint8_t *blk, uint8_t pal[4][4])
{
    unsigned c0 = be16(blk), c1 = be16(blk + 2);
    rgb565(pal[0], c0);
    rgb565(pal[1], c1);
    for (int i = 0; i < 3; i++) {
        if (c0 > c1) {
            pal[2][i] = blend58(pal[0][i], pal[1][i]);
            pal[3][i] = blend58(pal[1][i], pal[0][i]);
        } else {
            pal[2][i] = (uint8_t)((pal[0][i] + pal[1][i]) / 2);
            pal[3][i] = pal[1][i];
        }
    }
    pal[2][3] = 255;
    pal[3][3] = c0 > c1 ? 255 : 0;
}

static void decode_cmpr(const uint8_t *data, unsigned w, unsigned h, uint8_t *rgba)
{
    unsigned tiles_x = (w + 7) / 8;
    for (unsigned ty = 0; ty < (h + 7) / 8; ty++)
        for (unsigned tx = 0; tx < tiles_x; tx++)
            for (unsigned s = 0; s < 4; s++) {
                const uint8_t *blk = data + ((size_t)ty * tiles_x + tx) * 32 + s * 8;
                uint8_t pal[4][4];
                cmpr_block(blk, pal);
                unsigned bx = tx * 8 + (s & 1) * 4, by = ty * 8 + (s >> 1) * 4;
                for (unsigned y = 0; y < 4; y++)
                    for (unsigned x = 0; x < 4; x++) {
                        unsigned px = bx + x, py = by + y;
                        if (px >= w || py >= h)
                            continue;
                        unsigned idx = (blk[4 + y] >> (6 - 2 * x)) & 3;
                        memcpy(rgba + ((size_t)py * w + px) * 4, pal[idx], 4);
                    }
            }
}

/* ---- decoding ---------------------------------------------------------------------------- */
int gxt_decode(unsigned fmt, const void *data_, unsigned w, unsigned h, const void *tlut_, unsigned tlut_fmt,
               unsigned n_entries, uint8_t *rgba)
{
    const uint8_t *data = data_, *tlut = tlut_;
    Walk k;
    if (!gxt_tile(fmt, &k.tw, &k.th, &k.bytes) || !data || !w || !h)
        return 0;
    if (fmt == GXT_CMPR) {
        decode_cmpr(data, w, h, rgba);
        return 1;
    }
    k.tiles_x = (w + k.tw - 1) / k.tw;
    int result = 1;
    for (unsigned y = 0; y < h; y++)
        for (unsigned x = 0; x < w; x++) {
            uint8_t *o = rgba + ((size_t)y * w + x) * 4;
            if (gxt_is_ci(fmt)) {
                unsigned i = texel_index(fmt, data, &k, x, y);
                if (!tlut || i >= n_entries) {
                    put(o, 0, 0, 0, 0);
                    result = 2;
                } else {
                    tlut_color(o, be16(tlut + i * 2), tlut_fmt);
                }
                continue;
            }
            const uint8_t *t = tile_at(data, &k, x, y);
            unsigned i = (y % k.th) * k.tw + x % k.tw;
            switch (fmt) {
            case GXT_I4: { uint8_t v = x4((t[i / 2] >> ((i & 1) ? 0 : 4)) & 15); put(o, v, v, v, v); break; }
            case GXT_I8: put(o, t[i], t[i], t[i], t[i]); break;
            case GXT_IA4: { uint8_t v = x4(t[i] & 15); put(o, v, v, v, x4(t[i] >> 4)); break; }
            case GXT_IA8: put(o, t[i * 2 + 1], t[i * 2 + 1], t[i * 2 + 1], t[i * 2]); break;
            case GXT_RGB565: rgb565(o, be16(t + i * 2)); break;
            case GXT_RGB5A3: rgb5a3(o, be16(t + i * 2)); break;
            case GXT_RGBA8: put(o, t[i * 2 + 1], t[32 + i * 2], t[32 + i * 2 + 1], t[i * 2]); break;
            }
        }
    return result;
}

void gxt_index_range(unsigned fmt, const void *data, unsigned w, unsigned h, unsigned *min, unsigned *max)
{
    Walk k;
    unsigned lo = ~0u, hi = 0;
    if (gxt_is_ci(fmt) && gxt_tile(fmt, &k.tw, &k.th, &k.bytes) && data) {
        k.tiles_x = (w + k.tw - 1) / k.tw;
        for (unsigned y = 0; y < h; y++)
            for (unsigned x = 0; x < w; x++) {
                unsigned i = texel_index(fmt, data, &k, x, y);
                lo = i < lo ? i : lo;
                hi = i > hi ? i : hi;
            }
    }
    *min = lo == ~0u ? 0 : lo;
    *max = hi;
}

/* ---- XXH64 ------------------------------------------------------------------------------- */
#define P1 0x9E3779B185EBCA87ull
#define P2 0xC2B2AE3D27D4EB4Full
#define P3 0x165667B19E3779F9ull
#define P4 0x85EBCA77C2B2AE63ull
#define P5 0x27D4EB2F165667C5ull

static uint64_t rotl(uint64_t v, int r) { return v << r | v >> (64 - r); }
static uint64_t rd64(const uint8_t *p) { uint64_t v = 0; for (int i = 7; i >= 0; i--) v = v << 8 | p[i]; return v; }
static uint32_t rd32(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static uint64_t round64(uint64_t acc, uint64_t in) { return rotl(acc + in * P2, 31) * P1; }
static uint64_t merge64(uint64_t h, uint64_t v) { return (h ^ round64(0, v)) * P1 + P4; }

uint64_t gxt_xxh64(const void *data, size_t len, uint64_t seed)
{
    const uint8_t *p = data, *end = p + len;
    uint64_t h;
    if (len >= 32) {
        uint64_t v1 = seed + P1 + P2, v2 = seed + P2, v3 = seed, v4 = seed - P1;
        for (; p + 32 <= end; p += 32) {
            v1 = round64(v1, rd64(p));
            v2 = round64(v2, rd64(p + 8));
            v3 = round64(v3, rd64(p + 16));
            v4 = round64(v4, rd64(p + 24));
        }
        h = rotl(v1, 1) + rotl(v2, 7) + rotl(v3, 12) + rotl(v4, 18);
        h = merge64(h, v1);
        h = merge64(h, v2);
        h = merge64(h, v3);
        h = merge64(h, v4);
    } else {
        h = seed + P5;
    }
    h += (uint64_t)len;
    for (; p + 8 <= end; p += 8)
        h = rotl(h ^ round64(0, rd64(p)), 27) * P1 + P4;
    if (p + 4 <= end) {
        h = rotl(h ^ (uint64_t)rd32(p) * P1, 23) * P2 + P3;
        p += 4;
    }
    for (; p < end; p++)
        h = rotl(h ^ *p * P5, 11) * P1;
    h ^= h >> 33;
    h *= P2;
    h ^= h >> 29;
    h *= P3;
    h ^= h >> 32;
    return h;
}

int gxt_name_texture(char *out, size_t size, unsigned fmt, const void *data, unsigned w, unsigned h, int mipmapped,
                     const void *tlut, unsigned n_entries)
{
    uint64_t th = gxt_xxh64(data, gxt_level_size(fmt, w, h), 0);
    if (!gxt_is_ci(fmt))
        return snprintf(out, size, "tex1_%ux%u%s_%016llx_%u", w, h, mipmapped ? "_m" : "", (unsigned long long)th, fmt);
    unsigned lo, hi;
    gxt_index_range(fmt, data, w, h, &lo, &hi);
    if (hi >= n_entries)
        hi = n_entries ? n_entries - 1 : 0;
    uint64_t lh = tlut && n_entries && lo <= hi ? gxt_xxh64((const uint8_t *)tlut + lo * 2, (size_t)(hi + 1 - lo) * 2, 0) : 0;
    return snprintf(out, size, "tex1_%ux%u%s_%016llx_%016llx_%u", w, h, mipmapped ? "_m" : "", (unsigned long long)th,
                    (unsigned long long)lh, fmt);
}
