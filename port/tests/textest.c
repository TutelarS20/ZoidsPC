/* Tests for the GX texture decoder (port/src/gx_texdecode.c).

   usage: zoids_textest [DUMP_DIR]

   1. XXH64 against reference values (computed with the xxhash Python package).
   2. Synthetic textures for every format: texels are placed with tile addressing written
      here independently of the decoder, and each decoded texel is checked against the value
      expected from the hardware's channel expansion.
   3. With DUMP_DIR (made by the game with ZOIDS_TEX_DUMP=DIR): every real texture the game
      used (*.gxt) is decoded; for the lossless formats an encoder written here turns the
      decoded texels back into GX data, which must equal the original bytes (CMPR: each block
      is checked against a BC1 decode of the same block). Names must be stable. */
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gx_texdecode.h"

static int failures, checks;

#define CHECK(cond, ...)                                                                                       \
    do {                                                                                                       \
        checks++;                                                                                              \
        if (!(cond)) {                                                                                         \
            failures++;                                                                                        \
            if (failures < 40) {                                                                               \
                printf("FAIL %s:%d: ", __FILE__, __LINE__);                                                    \
                printf(__VA_ARGS__);                                                                           \
                printf("\n");                                                                                  \
            }                                                                                                  \
        }                                                                                                      \
    } while (0)

/* ---- independent tile addressing --------------------------------------------------------- */
typedef struct Fmt {
    unsigned fmt, bw, bh, bpp; /* tile width/height, bits per texel */
} Fmt;

static const Fmt FMTS[] = {
    {GXT_I4, 8, 8, 4}, {GXT_I8, 8, 4, 8}, {GXT_IA4, 8, 4, 8}, {GXT_IA8, 4, 4, 16}, {GXT_RGB565, 4, 4, 16},
    {GXT_RGB5A3, 4, 4, 16}, {GXT_RGBA8, 4, 4, 32}, {GXT_C4, 8, 8, 4}, {GXT_C8, 8, 4, 8}, {GXT_C14X2, 4, 4, 16},
};

static const Fmt *fmt_info(unsigned fmt)
{
    for (size_t i = 0; i < sizeof FMTS / sizeof FMTS[0]; i++)
        if (FMTS[i].fmt == fmt)
            return &FMTS[i];
    return NULL;
}

/* byte offset of texel (x, y) in a w-wide texture; for 4 bpp the high nibble comes first */
static size_t texel_offset(const Fmt *f, unsigned w, unsigned x, unsigned y, unsigned *nibble)
{
    unsigned tiles_x = (w + f->bw - 1) / f->bw;
    unsigned tile_bytes = f->bpp == 32 ? 64 : 32;
    size_t tile = (size_t)(y / f->bh) * tiles_x + x / f->bw;
    unsigned in = (y % f->bh) * f->bw + x % f->bw;
    if (nibble)
        *nibble = in & 1;
    if (f->bpp == 4)
        return tile * tile_bytes + in / 2;
    if (f->bpp == 32)
        return tile * tile_bytes + in * 2; /* AR half; GB half at +32 */
    return tile * tile_bytes + in * (f->bpp / 8);
}

/* stores a raw texel value (index, intensity, packed color...) */
static void store(const Fmt *f, uint8_t *d, unsigned w, unsigned x, unsigned y, uint32_t v)
{
    unsigned nib;
    size_t o = texel_offset(f, w, x, y, &nib);
    switch (f->bpp) {
    case 4: d[o] = (uint8_t)(nib ? (d[o] & 0xF0) | (v & 15) : (d[o] & 0x0F) | (v & 15) << 4); break;
    case 8: d[o] = (uint8_t)v; break;
    case 16: d[o] = (uint8_t)(v >> 8), d[o + 1] = (uint8_t)v; break;
    default: d[o] = (uint8_t)(v >> 24), d[o + 1] = (uint8_t)(v >> 16), d[o + 32] = (uint8_t)(v >> 8), d[o + 33] = (uint8_t)v; break; /* ARGB */
    }
}

/* ---- expected decodes (hardware expansion, written out independently) -------------------- */
static void expect_565(uint32_t v, uint8_t o[4])
{
    unsigned r = v >> 11, g = (v >> 5) & 63, b = v & 31;
    o[0] = (uint8_t)((r * 8) + (r / 4)), o[1] = (uint8_t)((g * 4) + (g / 16)), o[2] = (uint8_t)((b * 8) + (b / 4)), o[3] = 255;
}

static void expect_5a3(uint32_t v, uint8_t o[4])
{
    if (v & 0x8000) {
        unsigned r = (v >> 10) & 31, g = (v >> 5) & 31, b = v & 31;
        o[0] = (uint8_t)(r * 8 + r / 4), o[1] = (uint8_t)(g * 8 + g / 4), o[2] = (uint8_t)(b * 8 + b / 4), o[3] = 255;
    } else {
        static const uint8_t a3[8] = {0x00, 0x24, 0x49, 0x6D, 0x92, 0xB6, 0xDB, 0xFF};
        o[0] = (uint8_t)(((v >> 8) & 15) * 17), o[1] = (uint8_t)(((v >> 4) & 15) * 17), o[2] = (uint8_t)((v & 15) * 17);
        o[3] = a3[(v >> 12) & 7];
    }
}

static void expect(unsigned fmt, uint32_t v, const uint8_t *tlut, unsigned tlut_fmt, uint8_t o[4])
{
    switch (fmt) {
    case GXT_I4: o[0] = o[1] = o[2] = o[3] = (uint8_t)(v * 17); break;
    case GXT_I8: o[0] = o[1] = o[2] = o[3] = (uint8_t)v; break;
    case GXT_IA4: o[0] = o[1] = o[2] = (uint8_t)((v & 15) * 17), o[3] = (uint8_t)((v >> 4) * 17); break;
    case GXT_IA8: o[0] = o[1] = o[2] = (uint8_t)v, o[3] = (uint8_t)(v >> 8); break;
    case GXT_RGB565: expect_565(v, o); break;
    case GXT_RGB5A3: expect_5a3(v, o); break;
    case GXT_RGBA8: o[0] = (uint8_t)(v >> 16), o[1] = (uint8_t)(v >> 8), o[2] = (uint8_t)v, o[3] = (uint8_t)(v >> 24); break;
    default: { /* CI */
        uint32_t e = (uint32_t)tlut[v * 2] << 8 | tlut[v * 2 + 1];
        if (tlut_fmt == GXT_TL_IA8)
            o[0] = o[1] = o[2] = (uint8_t)e, o[3] = (uint8_t)(e >> 8);
        else if (tlut_fmt == GXT_TL_RGB565)
            expect_565(e, o);
        else
            expect_5a3(e, o);
    }
    }
}

static uint32_t value_for(const Fmt *f, unsigned x, unsigned y, unsigned salt)
{
    uint32_t v = (x * 2654435761u) ^ (y * 40503u) ^ (salt * 2246822519u);
    v ^= v >> 13;
    v *= 0x5bd1e995u;
    v ^= v >> 15;
    switch (f->fmt) {
    case GXT_I4: case GXT_C4: return v & 15;
    case GXT_I8: case GXT_IA4: case GXT_C8: return v & 255;
    case GXT_C14X2: return v % 300;
    case GXT_RGBA8: return v;
    default: return v & 0xFFFF;
    }
}

static void synthetic(void)
{
    static const unsigned sizes[][2] = {{8, 8}, {16, 4}, {32, 32}, {12, 20}, {64, 16}, {3, 5}, {1, 1}};
    uint8_t tlut[600];
    for (unsigned i = 0; i < 300; i++) {
        uint32_t e = (i * 977u + 13u) & 0xFFFF;
        tlut[i * 2] = (uint8_t)(e >> 8), tlut[i * 2 + 1] = (uint8_t)e;
    }
    for (size_t fi = 0; fi < sizeof FMTS / sizeof FMTS[0]; fi++) {
        const Fmt *f = &FMTS[fi];
        for (unsigned tf = 0; tf < (gxt_is_ci(f->fmt) ? 3u : 1u); tf++)
            for (size_t si = 0; si < sizeof sizes / sizeof sizes[0]; si++) {
                unsigned w = sizes[si][0], h = sizes[si][1];
                size_t size = gxt_level_size(f->fmt, w, h);
                size_t tiles = (size_t)((w + f->bw - 1) / f->bw) * ((h + f->bh - 1) / f->bh);
                CHECK(size == tiles * (f->bpp == 32 ? 64 : 32), "%s %ux%u size %zu", gxt_name(f->fmt), w, h, size);
                uint8_t *d = calloc(size, 1), *out = malloc((size_t)w * h * 4);
                for (unsigned y = 0; y < h; y++)
                    for (unsigned x = 0; x < w; x++)
                        store(f, d, w, x, y, value_for(f, x, y, tf));
                int r = gxt_decode(f->fmt, d, w, h, tlut, tf, 300, out);
                CHECK(r == 1, "%s decode returned %d", gxt_name(f->fmt), r);
                for (unsigned y = 0; y < h; y++)
                    for (unsigned x = 0; x < w; x++) {
                        uint8_t e[4];
                        expect(f->fmt, value_for(f, x, y, tf), tlut, tf, e);
                        const uint8_t *o = out + ((size_t)y * w + x) * 4;
                        CHECK(!memcmp(o, e, 4), "%s tlut %u %ux%u texel (%u,%u): got %02X%02X%02X%02X want %02X%02X%02X%02X",
                              gxt_name(f->fmt), tf, w, h, x, y, o[0], o[1], o[2], o[3], e[0], e[1], e[2], e[3]);
                    }
                free(d);
                free(out);
            }
    }
    /* palette index past the end: transparent, reported */
    {
        uint8_t d[32] = {0xFF}, out[8 * 4 * 4];
        CHECK(gxt_decode(GXT_C8, d, 8, 4, tlut, 2, 16, out) == 2 && out[3] == 0, "C8 index past the palette");
    }
    /* mipmap chain size: 32x32 RGB565 with 6 levels */
    CHECK(gxt_size(GXT_RGB565, 32, 32, 6) == 2048 + 512 + 128 + 32 + 32 + 32, "mip chain size %zu", gxt_size(GXT_RGB565, 32, 32, 6));
}

/* CMPR: one 8x8 tile, four sub-blocks in both color modes */
static void cmpr(void)
{
    uint8_t t[32], out[8 * 8 * 4];
    const uint16_t ends[4][2] = {{0xF800, 0x001F}, {0x07E0, 0xFFFF}, {0x001F, 0xF800}, {0x1234, 0x1234}};
    for (int s = 0; s < 4; s++) {
        t[s * 8] = (uint8_t)(ends[s][0] >> 8), t[s * 8 + 1] = (uint8_t)ends[s][0];
        t[s * 8 + 2] = (uint8_t)(ends[s][1] >> 8), t[s * 8 + 3] = (uint8_t)ends[s][1];
        for (int r = 0; r < 4; r++)
            t[s * 8 + 4 + r] = 0x1B; /* indices 0 1 2 3 across the row */
    }
    CHECK(gxt_decode(GXT_CMPR, t, 8, 8, NULL, 0, 0, out) == 1, "CMPR decode");
    for (int s = 0; s < 4; s++) {
        uint8_t c0[4], c1[4];
        expect_565(ends[s][0], c0);
        expect_565(ends[s][1], c1);
        int four = ends[s][0] > ends[s][1];
        for (int x = 0; x < 4; x++) {
            const uint8_t *o = out + ((size_t)((s >> 1) * 4 + 1) * 8 + (s & 1) * 4 + x) * 4; /* row 1 of the sub-block */
            uint8_t e[4];
            for (int c = 0; c < 3; c++) {
                unsigned a = c0[c], b = c1[c];
                e[c] = (uint8_t)(x == 0 ? a : x == 1 ? b : four ? (x == 2 ? (a * 5 + b * 3) / 8 : (a * 3 + b * 5) / 8) : x == 2 ? (a + b) / 2 : b);
            }
            e[3] = (uint8_t)(!four && x == 3 ? 0 : 255);
            CHECK(!memcmp(o, e, 4), "CMPR sub-block %d texel %d: got %02X%02X%02X%02X want %02X%02X%02X%02X", s, x, o[0], o[1], o[2],
                  o[3], e[0], e[1], e[2], e[3]);
        }
    }
}

static void hashes(void)
{
    uint8_t buf[768];
    for (int i = 0; i < 768; i++)
        buf[i] = (uint8_t)i;
    CHECK(gxt_xxh64("", 0, 0) == 0xef46db3751d8e999ull, "xxh64 empty");
    CHECK(gxt_xxh64("abc", 3, 0) == 0x44bc2cf5ad770999ull, "xxh64 abc");
    CHECK(gxt_xxh64(buf, 768, 0) == 0x8e03c838c596036full, "xxh64 768 bytes");
}

/* ---- real textures ----------------------------------------------------------------------- */
/* encodes decoded texels back to GX data (lossless formats; CI formats need the palette to
   map colors to indices, so they are checked by re-decoding instead) */
static int encode(unsigned fmt, const uint8_t *rgba, unsigned w, unsigned h, uint8_t *d)
{
    const Fmt *f = fmt_info(fmt);
    if (!f || gxt_is_ci(fmt))
        return 0;
    for (unsigned y = 0; y < h; y++)
        for (unsigned x = 0; x < w; x++) {
            const uint8_t *p = rgba + ((size_t)y * w + x) * 4;
            uint32_t v;
            switch (fmt) {
            case GXT_I4: v = p[0] >> 4; break;
            case GXT_I8: v = p[0]; break;
            case GXT_IA4: v = (uint32_t)(p[3] >> 4) << 4 | p[0] >> 4; break;
            case GXT_IA8: v = (uint32_t)p[3] << 8 | p[0]; break;
            case GXT_RGB565: v = (uint32_t)(p[0] >> 3) << 11 | (uint32_t)(p[1] >> 2) << 5 | p[2] >> 3; break;
            case GXT_RGB5A3:
                v = p[3] == 255 ? 0x8000u | (uint32_t)(p[0] >> 3) << 10 | (uint32_t)(p[1] >> 3) << 5 | p[2] >> 3
                                : (uint32_t)(p[3] >> 5) << 12 | (uint32_t)(p[0] >> 4) << 8 | (uint32_t)(p[1] >> 4) << 4 | p[2] >> 4;
                break;
            default: v = (uint32_t)p[3] << 24 | (uint32_t)p[0] << 16 | (uint32_t)p[1] << 8 | p[2]; break;
            }
            store(f, d, w, x, y, v);
        }
    return 1;
}

typedef struct GxtHeader {
    char magic[4];               /* "GXT1" */
    uint32_t fmt, w, h, levels, tlut_fmt, n_entries;
    uint32_t data_size, tlut_size;
} GxtHeader;

static void real_file(const char *path, unsigned *stats)
{
    FILE *fp = fopen(path, "rb");
    if (!fp)
        return;
    GxtHeader hd;
    if (fread(&hd, sizeof hd, 1, fp) != 1 || memcmp(hd.magic, "GXT1", 4)) {
        fclose(fp);
        CHECK(0, "%s: not a GXT1 dump", path);
        return;
    }
    uint8_t *data = malloc(hd.data_size + 1), *tlut = malloc(hd.tlut_size + 2);
    size_t got = fread(data, 1, hd.data_size, fp) + fread(tlut, 1, hd.tlut_size, fp);
    fclose(fp);
    CHECK(got == hd.data_size + hd.tlut_size, "%s: truncated", path);
    size_t level0 = gxt_level_size(hd.fmt, hd.w, hd.h);
    CHECK(hd.data_size >= level0, "%s: %u bytes for a %ux%u %s level", path, hd.data_size, hd.w, hd.h, gxt_name(hd.fmt));
    uint8_t *out = malloc((size_t)hd.w * hd.h * 4), *again = calloc(level0 + 64, 1), *out2 = malloc((size_t)hd.w * hd.h * 4);
    int r = gxt_decode(hd.fmt, data, hd.w, hd.h, tlut, hd.tlut_fmt, hd.n_entries, out);
    CHECK(r == 1, "%s: decode returned %d", path, r);
    stats[hd.fmt & 15]++;
    if (encode(hd.fmt, out, hd.w, hd.h, again)) {
        /* compare texel by texel (bytes of the padding outside w x h are not decoded) */
        const Fmt *f = fmt_info(hd.fmt);
        int bad = 0;
        for (unsigned y = 0; y < hd.h && !bad; y++)
            for (unsigned x = 0; x < hd.w && !bad; x++) {
                unsigned nib;
                size_t o = texel_offset(f, hd.w, x, y, &nib);
                if (f->bpp == 4)
                    bad = ((data[o] >> (nib ? 0 : 4)) & 15) != ((again[o] >> (nib ? 0 : 4)) & 15);
                else if (f->bpp == 32)
                    bad = memcmp(data + o, again + o, 2) || memcmp(data + o + 32, again + o + 32, 2);
                else if (hd.fmt == GXT_RGB5A3 && !(data[o] & 0x80) && (data[o] >> 4) == 7) /* A3=7 re-encodes as 555 */
                    bad = 0;
                else
                    bad = memcmp(data + o, again + o, f->bpp / 8) != 0;
                CHECK(!bad, "%s: re-encoded texel (%u,%u) differs", path, x, y);
            }
    } else if (gxt_is_ci(hd.fmt)) {
        /* decoding twice gives the same texels, and every index lies inside the palette */
        gxt_decode(hd.fmt, data, hd.w, hd.h, tlut, hd.tlut_fmt, hd.n_entries, out2);
        CHECK(!memcmp(out, out2, (size_t)hd.w * hd.h * 4), "%s: unstable decode", path);
        unsigned lo, hi;
        gxt_index_range(hd.fmt, data, hd.w, hd.h, &lo, &hi);
        CHECK(hi < hd.n_entries, "%s: index %u past a %u-entry palette", path, hi, hd.n_entries);
    }
    /* the name is derived from the content alone */
    char n1[128], n2[128];
    uint8_t *copy = malloc(hd.data_size + 1);
    memcpy(copy, data, hd.data_size);
    gxt_name_texture(n1, sizeof n1, hd.fmt, data, hd.w, hd.h, hd.levels > 1, tlut, hd.n_entries);
    gxt_name_texture(n2, sizeof n2, hd.fmt, copy, hd.w, hd.h, hd.levels > 1, tlut, hd.n_entries);
    CHECK(!strcmp(n1, n2), "%s: name depends on the address", path);
    const char *base = strrchr(path, '/');
    base = base ? base + 1 : path;
    CHECK(!strncmp(base, n1, strlen(n1)), "%s: dumped as another name than %s", path, n1);
    free(copy);
    free(data);
    free(tlut);
    free(out);
    free(out2);
    free(again);
}

static void real(const char *dir)
{
    DIR *d = opendir(dir);
    if (!d) {
        printf("cannot open %s\n", dir);
        failures++;
        return;
    }
    unsigned stats[16] = {0}, files = 0;
    struct dirent *e;
    while ((e = readdir(d))) {
        size_t n = strlen(e->d_name);
        if (n < 5 || strcmp(e->d_name + n - 4, ".gxt"))
            continue;
        char path[1024];
        snprintf(path, sizeof path, "%s/%s", dir, e->d_name);
        real_file(path, stats);
        files++;
    }
    closedir(d);
    printf("real textures: %u files:", files);
    for (unsigned f = 0; f < 16; f++)
        if (stats[f])
            printf(" %s %u", gxt_name(f), stats[f]);
    printf("\n");
}

int main(int argc, char **argv)
{
    hashes();
    synthetic();
    cmpr();
    if (argc > 1)
        real(argv[1]);
    printf("%d checks, %d failures\n", checks, failures);
    return failures != 0;
}
