#pragma once
/* The TEV (texture environment) as the fragment shader reads it (port/shaders/geom.frag,
   std140: every member is a multiple of 16 bytes). Per stage:
   [0] color inputs a | b << 4 | c << 8 | d << 12 (GXTevColorArg),
       alpha inputs a << 16 | b << 19 | c << 22 | d << 25 (GXTevAlphaArg)
   [1] color op: sub | bias << 1 | scale << 3 | clamp << 5 | dest << 6 (bias 3: compare,
       with the compare kind in scale and sub = equal); alpha op the same << 8;
       konst color select << 16, konst alpha select << 21
   [2] texture coordinate | map << 4 (15 = none) | rasterized channel << 8 (0 COLOR0A0,
       1 COLOR1A1, 2 zero) | ras swap table << 12 | tex swap table << 14 */
typedef struct PortGfxTev {
    unsigned stage[16][4];
    int reg[4][4];             /* PREV, C0, C1, C2 initial values: signed 10 bits */
    int konst[4][4];           /* K0..K3: 0..255 */
    unsigned swap[4][4];       /* swap tables: source channel of r, g, b, a */
    unsigned misc[4];          /* stages; alpha compare comp0 | comp1 << 3 | op << 6 | ref0 << 8 | ref1 << 16;
                                  fog type | dst alpha enable << 8 | dst alpha << 16; fog color RGBA8 */
    float fog[4];              /* fog start, end, near, far */
} PortGfxTev;

static inline int port_tev_alpha_test(unsigned cmp, int a, int ref)
{
    switch (cmp) {
    case 0: return 0;
    case 1: return a < ref;
    case 2: return a == ref;
    case 3: return a <= ref;
    case 4: return a > ref;
    case 5: return a != ref;
    case 6: return a >= ref;
    default: return 1;
    }
}

static inline int port_tev_alpha_always_passes(unsigned ac)
{
    unsigned c0 = ac & 7, c1 = (ac >> 3) & 7, op = (ac >> 6) & 3;
    if ((c0 == 0 || c0 == 7) && (c1 == 0 || c1 == 7)) {
        int p0 = c0 == 7, p1 = c1 == 7;
        return op == 0 ? p0 && p1 : op == 1 ? p0 || p1 : op == 2 ? p0 != p1 : p0 == p1;
    }
    int r0 = (ac >> 8) & 255, r1 = (ac >> 16) & 255;
    /* For byte alpha the predicates only change at a reference or just
       after it. Test the start of each interval, including equality. */
    int samples[] = {0, r0, r0 + 1, r1, r1 + 1};
    for (unsigned i = 0; i < sizeof samples / sizeof samples[0]; ++i) {
        int a = samples[i];
        if (a > 255) continue;
        int p0 = port_tev_alpha_test(c0, a, r0), p1 = port_tev_alpha_test(c1, a, r1);
        if (!(op == 0 ? p0 && p1 : op == 1 ? p0 || p1 : op == 2 ? p0 != p1 : p0 == p1))
            return 0;
    }
    return 1;
}
