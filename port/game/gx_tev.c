/* GX texture environment (TEV) on the port: the SDK calls that set the TEV stages, their order
   (texture coordinate, texture map and rasterized channel per stage), the TEV registers and
   konstant colors, the swap tables, alpha compare, fog and destination alpha. The state is kept
   in PortGfxTev form, which the host renderer hands as it is to its fragment shader
   (port/shaders/geom.frag), where the stages are evaluated with the hardware's integer math.

   Defaults are the SDK's GXInit ones (the port's GXInit does not run the SDK's). */
#include "types.h"
#include "gx_pixel.h"
#include "gx_tev.h"
#include "gx_tev_api.h"
#include "gx_internal.h"

#define NONE 15 /* no texture coordinate / map */

static PortGfxTev tev = {
    .stage = {{0xF | 0xF << 4 | 0xF << 8 | 8 << 12 | 7u << 16 | 7u << 19 | 7u << 22 | 4u << 25,
               1 << 5 | 1 << 13 | 6 << 16, 0 | 0 << 4 | 0 << 8}},
    .swap = {{0, 1, 2, 3}, {0, 0, 0, 3}, {1, 1, 1, 3}, {2, 2, 2, 3}},
    .misc = {1, 7 | 7 << 3, 0, 0},
    .fog = {0, 1, 0, 0},
};
static void set_bits(unsigned *w, u32 shift, u32 bits, u32 v)
{
    unsigned mask = ((1u << bits) - 1) << shift;
    *w = (*w & ~mask) | ((v << shift) & mask);
}

static void change(void) { port_gx_flush(); }

/* the stages 1..15 the SDK's GXInit leaves (all zero but the default order, konstant selects
   and swaps) */
static void init_once(void)
{
    static s32 done;
    if (done)
        return;
    done = 1;
    for (u32 s = 0; s < 16; s++) {
        if (s)
            tev.stage[s][2] = s < 8 ? (s | s << 4 | 0 << 8) : (NONE | NONE << 4 | 2 << 8);
        set_bits(&tev.stage[s][1], 16, 5, GX_TEV_KCSEL_1_4);
        set_bits(&tev.stage[s][1], 21, 5, GX_TEV_KASEL_1);
    }
}

/* ---- stages ------------------------------------------------------------------------------ */
void GXSetNumTevStages(u8 count)
{
    init_once();
    change();
    tev.misc[0] = count ? (count > 16 ? 16 : count) : 1;
}

void GXSetTevOrder(GXTevStageID stage, GXTexCoordID coord, GXTexMapID map, GXChannelID color)
{
    init_once();
    if ((u32)stage >= 16)
        return;
    change();
    u32 c = (u32)coord < 8 ? (u32)coord : NONE;
    /* GX_TEX_DISABLE with a map: the stage keeps its coordinate but samples nothing */
    u32 m = (map & GX_TEX_DISABLE) || (u32)(map & 0xFF) >= 8 ? NONE : (u32)map & 7;
    u32 ras = color == GX_COLOR0A0 || color == GX_COLOR0 || color == GX_ALPHA0 ? 0
              : color == GX_COLOR1A1 || color == GX_COLOR1 || color == GX_ALPHA1 ? 1 : 2;
    set_bits(&tev.stage[stage][2], 0, 4, c);
    set_bits(&tev.stage[stage][2], 4, 4, m);
    set_bits(&tev.stage[stage][2], 8, 2, ras);
}

void GXSetTevColorIn(GXTevStageID stage, GXTevColorArg a, GXTevColorArg b, GXTevColorArg c, GXTevColorArg d)
{
    init_once();
    if ((u32)stage >= 16)
        return;
    change();
    set_bits(&tev.stage[stage][0], 0, 16, (a & 15) | (b & 15) << 4 | (c & 15) << 8 | (d & 15) << 12);
}

void GXSetTevAlphaIn(GXTevStageID stage, GXTevAlphaArg a, GXTevAlphaArg b, GXTevAlphaArg c, GXTevAlphaArg d)
{
    init_once();
    if ((u32)stage >= 16)
        return;
    change();
    set_bits(&tev.stage[stage][0], 16, 12, (a & 7) | (b & 7) << 3 | (c & 7) << 6 | (d & 7) << 9);
}

/* as the SDK encodes it: ops 0 (add) and 1 (sub) with bias and scale; the compare ops (8..15)
   as bias 3, the compare kind in the scale field and the low bit for "equal" */
static u32 encode_op(GXTevOp op, GXTevBias bias, GXTevScale scale, u8 clamp, GXTevRegID out)
{
    u32 sub = op & 1, b = op <= 1 ? (u32)bias & 3 : 3, s = op <= 1 ? (u32)scale & 3 : ((u32)op >> 1) & 3;
    return sub | b << 1 | s << 3 | (clamp ? 1u : 0) << 5 | ((u32)out & 3) << 6;
}

void GXSetTevColorOp(GXTevStageID stage, GXTevOp op, GXTevBias bias, GXTevScale scale, u8 clamp, GXTevRegID out_reg)
{
    init_once();
    if ((u32)stage >= 16)
        return;
    change();
    set_bits(&tev.stage[stage][1], 0, 8, encode_op(op, bias, scale, clamp, out_reg));
}

void GXSetTevAlphaOp(GXTevStageID stage, GXTevOp op, GXTevBias bias, GXTevScale scale, u8 clamp, GXTevRegID out_reg)
{
    init_once();
    if ((u32)stage >= 16)
        return;
    change();
    set_bits(&tev.stage[stage][1], 8, 8, encode_op(op, bias, scale, clamp, out_reg));
}

/* the SDK's presets (src/sdk/gx/tev.c) */
void GXSetTevOp(GXTevStageID id, GXTevMode mode)
{
    GXTevColorArg carg = id == GX_TEVSTAGE0 ? GX_CC_RASC : GX_CC_CPREV;
    GXTevAlphaArg aarg = id == GX_TEVSTAGE0 ? GX_CA_RASA : GX_CA_APREV;
    switch (mode) {
    case GX_MODULATE:
        GXSetTevColorIn(id, GX_CC_ZERO, GX_CC_TEXC, carg, GX_CC_ZERO);
        GXSetTevAlphaIn(id, GX_CA_ZERO, GX_CA_TEXA, aarg, GX_CA_ZERO);
        break;
    case GX_DECAL:
        GXSetTevColorIn(id, carg, GX_CC_TEXC, GX_CC_TEXA, GX_CC_ZERO);
        GXSetTevAlphaIn(id, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, aarg);
        break;
    case GX_BLEND:
        GXSetTevColorIn(id, carg, GX_CC_ONE, GX_CC_TEXC, GX_CC_ZERO);
        GXSetTevAlphaIn(id, GX_CA_ZERO, GX_CA_TEXA, aarg, GX_CA_ZERO);
        break;
    case GX_REPLACE:
        GXSetTevColorIn(id, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC);
        GXSetTevAlphaIn(id, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA);
        break;
    case GX_PASSCLR:
        GXSetTevColorIn(id, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, carg);
        GXSetTevAlphaIn(id, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, aarg);
        break;
    default:
        break;
    }
    GXSetTevColorOp(id, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
    GXSetTevAlphaOp(id, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
}

void GXSetTevKColorSel(GXTevStageID stage, GXTevKColorSel sel)
{
    init_once();
    if ((u32)stage >= 16)
        return;
    change();
    set_bits(&tev.stage[stage][1], 16, 5, (u32)sel);
}

void GXSetTevKAlphaSel(GXTevStageID stage, GXTevKAlphaSel sel)
{
    init_once();
    if ((u32)stage >= 16)
        return;
    change();
    set_bits(&tev.stage[stage][1], 21, 5, (u32)sel);
}

void GXSetTevSwapMode(GXTevStageID stage, GXTevSwapSel ras_sel, GXTevSwapSel tex_sel)
{
    init_once();
    if ((u32)stage >= 16)
        return;
    change();
    set_bits(&tev.stage[stage][2], 12, 2, (u32)ras_sel);
    set_bits(&tev.stage[stage][2], 14, 2, (u32)tex_sel);
}

void GXSetTevSwapModeTable(GXTevSwapSel table, GXTevColorChan red, GXTevColorChan green, GXTevColorChan blue,
                           GXTevColorChan alpha)
{
    if ((u32)table >= 4)
        return;
    change();
    tev.swap[table][0] = (u32)red & 3;
    tev.swap[table][1] = (u32)green & 3;
    tev.swap[table][2] = (u32)blue & 3;
    tev.swap[table][3] = (u32)alpha & 3;
}

/* the TEV's clamp modes were removed from the hardware the SDK shipped with: nothing to do */
void GXSetTevClampMode(void) {}

/* ---- registers --------------------------------------------------------------------------- */
void GXSetTevColor(GXTevRegID id, GXColor color)
{
    if ((u32)id >= 4)
        return;
    change();
    tev.reg[id][0] = color.r;
    tev.reg[id][1] = color.g;
    tev.reg[id][2] = color.b;
    tev.reg[id][3] = color.a;
}

static int s10(s16 v) { return v < -1024 ? -1024 : v > 1023 ? 1023 : v; }

void GXSetTevColorS10(GXTevRegID id, GXColorS10 color)
{
    if ((u32)id >= 4)
        return;
    change();
    tev.reg[id][0] = s10(color.r);
    tev.reg[id][1] = s10(color.g);
    tev.reg[id][2] = s10(color.b);
    tev.reg[id][3] = s10(color.a);
}

void GXSetTevKColor(GXTevKColorID id, GXColor color)
{
    if ((u32)id >= 4)
        return;
    change();
    tev.konst[id][0] = color.r;
    tev.konst[id][1] = color.g;
    tev.konst[id][2] = color.b;
    tev.konst[id][3] = color.a;
}

/* ---- alpha compare, fog, destination alpha ------------------------------------------------ */
void GXSetAlphaCompare(GXCompare comp0, u8 ref0, GXAlphaOp op, GXCompare comp1, u8 ref1)
{
    change();
    tev.misc[1] = ((u32)comp0 & 7) | ((u32)comp1 & 7) << 3 | ((u32)op & 3) << 6 | (u32)ref0 << 8 | (u32)ref1 << 16;
}

/* the depth test always runs after texturing here, which gives the same picture */
void GXSetZCompLoc(u8 before_tex) { (void)before_tex; }

/* fog by view-space depth: the hardware's A / (B - z) - C (GXSetFog) works out to
   (depth - startz) / (endz - startz) for a perspective projection */
void GXSetFog(GXFogType type, f32 startz, f32 endz, f32 nearz, f32 farz, GXColor color)
{
    change();
    set_bits(&tev.misc[2], 0, 8, (u32)type & 7);
    tev.misc[3] = (u32)color.r | (u32)color.g << 8 | (u32)color.b << 16 | 0xFFu << 24;
    tev.fog[0] = startz;
    tev.fog[1] = endz;
    tev.fog[2] = nearz;
    tev.fog[3] = farz;
}

/* range adjustment widens the fog towards the screen's edges (as distance, not depth): not
   done, the difference is small at the game's fields of view */
void GXSetFogRangeAdj(u8 enable, u16 center, GXFogAdjTable *table) { (void)enable, (void)center, (void)table; }
void GXInitFogAdjTable(GXFogAdjTable *table, u16 width, f32 projmtx[4][4]) { (void)table, (void)width, (void)projmtx; }

void GXSetDstAlpha(u8 enable, u8 alpha)
{
    change();
    set_bits(&tev.misc[2], 8, 1, enable ? 1 : 0);
    set_bits(&tev.misc[2], 16, 8, alpha);
}

/* ---- for the geometry -------------------------------------------------------------------- */
/* The TEV state for the next primitive, the texture binding of each map a stage samples, and
   the texture coordinates the stages use (bit n: GX_TEXCOORDn). */
const PortGfxTev *port_gx_tev(unsigned tex[PORT_GFX_TEX_MAPS], u32 *coords, int shadow)
{
    init_once();
    *coords = 0;
    for (u32 m = 0; m < PORT_GFX_TEX_MAPS; m++)
        tex[m] = 0;
    if (shadow && port_tev_alpha_always_passes(tev.misc[1])) {
        static const PortGfxTev depth_only = {.misc = {0, 7 | 7 << 3, 0, 0}};
        return &depth_only;
    }
    for (u32 s = 0; s < tev.misc[0]; s++) {
        u32 c = tev.stage[s][2] & 15, m = (tev.stage[s][2] >> 4) & 15;
        if (m == NONE)
            continue;
        if (!tex[m])
            tex[m] = port_gx_tex_map(m);
        if (c < 8)
            *coords |= 1u << c;
    }
    return &tev;
}
