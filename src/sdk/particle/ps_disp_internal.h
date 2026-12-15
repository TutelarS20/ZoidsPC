#ifndef ZOIDS_PS_DISP_INTERNAL_H
#define ZOIDS_PS_DISP_INTERNAL_H

#include "particle.h"
#include "matrix.h"

extern Mtx vmtx;
extern f32 prj[7];

#ifdef ZOIDS_PORT64
extern s32 prevBlendMode;

int psCullActive(void);
int psParticleHasForm(HSD_Particle *pp);
int psCullParticle(HSD_Particle *pp, f32 limit);
void psCullGhost(HSD_Particle *pp);
void psStatsFrame(void);
void psStatsRecord(HSD_Particle *pp, u8 *form);
#endif

#include "gx_state.h"
#include "gx_transform.h"

extern s32 prevPointSize;
extern s32 prevLineWidth;
extern volatile s32 currentMtx;
extern u8 psFrameNum;

void psDispParticleAppSRTPoint(HSD_Particle* pp);
void psDispParticleAppSRT(HSD_Particle* pp, u8* texform);

extern f64 __frsqrte(f64);
extern f32 atan2f(f32, f32);
extern void setVtxDesc(s32 fmt);
extern void calcTornadoLastPos(HSD_Particle *pp, f32 *x, f32 *y, f32 *z);
extern void getColorPrimEnv(HSD_Particle *pp, GXColor *primCol, GXColor *envCol);
#define FLT_MIN 1.17549435e-38F
#define GX_PNMTX0 0
#define GX_PNMTX1 3
static inline float sqrtf(float x)
{
    volatile float y;
    if (x > 0.0f) {
        double guess = __frsqrte((double)x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        y = (float)(x * guess);
        return y;
    }
    return x;
}

static inline void GXPosition3f32(f32 x, f32 y, f32 z)
{
    GXWGFifo.f32 = x;
    GXWGFifo.f32 = y;
    GXWGFifo.f32 = z;
}

static inline void GXColor4u8(u8 r, u8 g, u8 b, u8 a)
{
    GXWGFifo.u8 = r;
    GXWGFifo.u8 = g;
    GXWGFifo.u8 = b;
    GXWGFifo.u8 = a;
}

static inline void GXTexCoord1x8(u8 x)
{
    GXWGFifo.u8 = x;
}

static inline void getClrTrail(HSD_Particle* pp, GXColor* color)
{
    GXColor env_color;

    switch (pp->kind & (DispLighting | PrimEnv)) {
    case 0:
    case DispLighting:
        getColorPrimEnv(pp, color, &env_color);
        break;
    case PrimEnv:
    case DispLighting | PrimEnv:
        color->r = color->g = color->b = color->a = 0xFF;
        break;
    }
}

static inline void psSetCurrentMtx(s32 idx)
{
    if (currentMtx != idx) {
        currentMtx = idx;
        GXSetCurrentMtx(idx);
    }
}

static inline void psMaskAbsF32(f32* value)
{
    *(s32*) value &= 0x7FFFFFFF;
}

static inline int psMaskAbsLtF32(f32 value, f32 limit)
{
    psMaskAbsF32(&value);
    return value < limit;
}

static inline int psMaskAbsGtF32(f32 value, f64 limit)
{
    psMaskAbsF32(&value);
    return value > limit;
}

#endif
