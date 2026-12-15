#include "../../src/sdk/particle/ps_disp_internal.h"
#include "appsrt.h"

#define NULL 0

#ifdef ZOIDS_PORT64
extern char *getenv(const char *);
extern void port_log(const char *fmt, ...);
extern void port_gfx_particle_ghost(int eligible);
extern void port_gx_flush(void);

#define PS_STATS_MAX 128

typedef struct {
    int bank;
    int tex;
    int blend;
    int n;
    float cover;
    float max;
    u32 kind;
    int appsrt;
    int form;
} PSParticleStat;

static PSParticleStat psStats[PS_STATS_MAX];
static int psStatsCount;
static int psStatsEnabled = -1;
static int psStatsCalls;
static int psStatsCulled;

static PSParticleStat *psStatsFind(int bank, int tex, int blend)
{
    int i;

    for (i = 0; i < psStatsCount; i++) {
        if (psStats[i].bank == bank && psStats[i].tex == tex &&
            psStats[i].blend == blend)
            return &psStats[i];
    }
    if (psStatsCount >= PS_STATS_MAX)
        return NULL;
    psStats[psStatsCount].bank = bank;
    psStats[psStatsCount].tex = tex;
    psStats[psStatsCount].blend = blend;
    psStats[psStatsCount].n = 0;
    psStats[psStatsCount].cover = 0.0f;
    psStats[psStatsCount].max = 0.0f;
    psStats[psStatsCount].kind = 0;
    psStats[psStatsCount].appsrt = 0;
    psStats[psStatsCount].form = 0;
    return &psStats[psStatsCount++];
}

void psStatsRecord(HSD_Particle *pp, u8 *form)
{
    PSParticleStat *e;
    float x_extent, y_extent, depth, half_w, half_h, cover;
    float ax, ay;

    if (psStatsEnabled < 0) {
        char *value = getenv("ZOIDS_PARTICLE_STATS");
        psStatsEnabled = value != NULL && value[0] != '\0';
    }
    if (!psStatsEnabled || prj[0] != 0.0f)
        return;
    e = psStatsFind(pp->bank, pp->texGroup, (int)((pp->kind >> 22) & 3));
    if (e == NULL)
        return;
    e->n++;
    e->kind |= pp->kind;
    if (pp->appsrt != NULL)
        e->appsrt = 1;
    if (form != NULL)
        e->form = 1;
    if (pp->kind & DispPoint)
        return;

    if (pp->appsrt != NULL) {
        x_extent = pp->appsrt->view_scale_x * pp->size;
        y_extent = pp->appsrt->view_scale_y * pp->size;
        depth = -(pp->appsrt->vmmtx[2][0] * pp->pos.x +
                  pp->appsrt->vmmtx[2][1] * pp->pos.y +
                  pp->appsrt->vmmtx[2][2] * pp->pos.z +
                  pp->appsrt->vmmtx[2][3]);
    } else {
        x_extent = pp->size;
        y_extent = pp->size;
        depth = -(vmtx[2][0] * pp->pos.x + vmtx[2][1] * pp->pos.y +
                  vmtx[2][2] * pp->pos.z + vmtx[2][3]);
    }
    if (depth <= 0.0f)
        return;
    ax = prj[1] < 0.0f ? -prj[1] : prj[1];
    ay = prj[3] < 0.0f ? -prj[3] : prj[3];
    half_w = x_extent * ax / depth;
    half_h = y_extent * ay / depth;
    if (half_w > 1.0f)
        half_w = 1.0f;
    if (half_h > 1.0f)
        half_h = 1.0f;
    if (half_w < 0.0f)
        half_w = 0.0f;
    if (half_h < 0.0f)
        half_h = 0.0f;
    cover = half_w * half_h;
    e->cover += cover;
    if (cover > e->max)
        e->max = cover;
}

static void psStatsReset(void)
{
    psStatsCount = 0;
    psStatsCalls = 0;
    psStatsCulled = 0;
}

static void psStatsReport(void)
{
    int i, j, m, total_n, topn, best, used;
    float total_cover;
    int top[8];
    PSParticleStat *e;

    total_n = 0;
    total_cover = 0.0f;
    for (i = 0; i < psStatsCount; i++) {
        total_n += psStats[i].n;
        total_cover += psStats[i].cover;
    }
    topn = 0;
    for (j = 0; j < 8 && j < psStatsCount; j++) {
        best = -1;
        for (i = 0; i < psStatsCount; i++) {
            used = 0;
            for (m = 0; m < topn; m++)
                if (top[m] == i)
                    used = 1;
            if (used)
                continue;
            if (best < 0 || psStats[i].cover > psStats[best].cover)
                best = i;
        }
        if (best >= 0)
            top[topn++] = best;
    }
    for (j = 0; j < topn; j++) {
        e = &psStats[top[j]];
        port_log("particle-stats: bank=%d tex=%d blend=%d n=%d cover=%.2f "
                 "max=%.3f kind=%08x appsrt=%d form=%d\n",
                 e->bank, e->tex, e->blend, e->n, e->cover, e->max,
                 (unsigned)e->kind, e->appsrt, e->form);
    }
    port_log("particle-stats: total n=%d cover=%.2f culled=%d\n", total_n,
             total_cover, psStatsCulled);
}

/* ---- ZOIDS_PARTICLE_CULL: drop quads that cannot cover a pixel -----------
   O4/O10 of the particle audit. A culled particle only skips its draw: the
   test runs after the one-time state setup and before any per-particle state
   change, and it does not touch prev_kind or any other tracking variable, so
   the next drawn particle still sees the GX state it left behind.
   ZOIDS_PARTICLE_CULL=0 turns it off. ZOIDS_PARTICLE_CULL_MINPX=<px> also
   drops quads whose projected size is under that many GX pixels (0.5 is the
   audit's suggestion); it is off by default because a sub-pixel quad can still
   light a pixel. port_particle_cull_safe() (gfx.c) is the renderer's half of
   the contract: the cull is skipped while the interpolation mix or the
   FSR/upscaler velocity target could make dropping a batch visible. The
   half-resolution particle pass stays on: each dropped particle is reported
   as a ghost (port_gfx_particle_ghost) so the renderer groups its runs as if
   it had been drawn. */
static int psCullSetting = -1;
static int psCullMinPxSetting = -16;

static inline f32 psCullAbsF32(f32 v)
{
    *(s32*) &v &= 0x7FFFFFFF;
    return v;
}

int psCullActive(void)
{
    if (psCullSetting < 0) {
        char *value = getenv("ZOIDS_PARTICLE_CULL");
        psCullSetting = !(value != 0 && value[0] == '0');
    }
    return psCullSetting;
}

static f32 psCullMinPx(void)
{
    if (psCullMinPxSetting < 0) {
        char *value = getenv("ZOIDS_PARTICLE_CULL_MINPX");
        long whole = 0, frac = 0, scale = 1, milli;
        if (value != 0) {
            while (*value == ' ' || *value == '\t')
                value++;
            while (*value >= '0' && *value <= '9')
                whole = whole * 10 + (*value++ - '0');
            if (*value == '.') {
                value++;
                while (*value >= '0' && *value <= '9' && scale < 1000) {
                    frac = frac * 10 + (*value++ - '0');
                    scale *= 10;
                }
            }
        }
        milli = whole * 1000 + frac * (1000 / scale);
        if (milli > 64000)
            milli = 64000;
        psCullMinPxSetting = (int) milli;
    }
    return (f32) psCullMinPxSetting * 0.001f;
}

/* The half-resolution outcome the batch of this particle would have had
   (particle_half_eligible in gfx.c), for the ghost of a culled particle: kind
   PARTICLE in the world, so only the blend and depth state decide. setBlendMode
   maps particle modes 0 and 1 to GX_BM_BLEND with SRCALPHA and INVSRCALPHA or
   ONE, both eligible; modes 2 and 3 leave the previous mode. GXSetZMode turns
   depth writes on for a TexEdge particle, which particle_half_eligible rejects;
   the compare stays on either way. */
static int psGhostEligible(HSD_Particle *pp)
{
    u32 blend = (pp->kind >> 22) & 3;

    if (blend > 1)
        blend = prevBlendMode < 0 ? 2 : (u32) prevBlendMode;
    return blend <= 1 && !(pp->kind & TexEdge);
}

/* The form polygon reuses the quad axes with coordinates scaled from the form
   table; its vertices are not provably inside the +-size square, so those
   particles are never culled. */
int psParticleHasForm(HSD_Particle *pp)
{
    HSD_PSFormGroup *group;

    if (psFormGroupArray[pp->bank] == 0)
        return 0;
    group = psFormGroupArray[pp->bank][pp->texGroup];
    return group != 0 && group->formTable != 0;
}

void psStatsFrame(void)
{
        if (psStatsEnabled < 0) {
            char *value = getenv("ZOIDS_PARTICLE_STATS");
            psStatsEnabled = value != NULL && value[0] != '\0';
        }
        if (psStatsEnabled && ++psStatsCalls >= 60) {
            if (psStatsCount > 0) {
                psStatsReport();
                psStatsReset();
            }
            psStatsCalls = 0;
        }
}

void psCullGhost(HSD_Particle *pp)
{
                        port_gx_flush();
                        port_gfx_particle_ghost(psGhostEligible(pp));
                        if (psStatsEnabled)
                            ++psStatsCulled;
}

/* Plain billboard quads (psDispSub without Trail/DirVec) are emitted from the
   centre +- right and +- up, and right/up are inverse-view columns, so they lie
   in the view plane and all four corners share the centre's view depth. Their
   projection is therefore the centre's NDC plus a rectangle of exactly
   size*|proj|/depth per axis (bounded by sqrt(2) once rotated in that plane).
   limit is the widest viewport the port can show (its widescreen widen). */
int psCullParticle(HSD_Particle *pp, f32 limit)
{
    f32 ex, ey, ez, depth, ndc_x, ndc_y, hx, hy, radius, margin, min_px;

    if (pp->appsrt != 0)
        return 0;
    if (pp->kind & (DispPoint | Trail | DirVec))
        return 0;
    if (!(pp->size > 0.0f))
        return 0;
    radius = psCullAbsF32(pp->rotate) > 0.01f ? pp->size * 1.4142136f : pp->size;
    ex = vmtx[0][0] * pp->pos.x + vmtx[0][1] * pp->pos.y +
         vmtx[0][2] * pp->pos.z + vmtx[0][3];
    ey = vmtx[1][0] * pp->pos.x + vmtx[1][1] * pp->pos.y +
         vmtx[1][2] * pp->pos.z + vmtx[1][3];
    ez = vmtx[2][0] * pp->pos.x + vmtx[2][1] * pp->pos.y +
         vmtx[2][2] * pp->pos.z + vmtx[2][3];
    depth = -ez;
    /* Room for the rounding of the corner depths, which are equal to ez only
       in exact arithmetic. */
    margin = (psCullAbsF32(pp->pos.x) + psCullAbsF32(pp->pos.y) +
              psCullAbsF32(pp->pos.z) + radius) * 2e-6f + 1e-4f;
    if (depth <= -margin)
        return 1; /* every corner behind the eye: fully clipped */
    if (!(depth > margin))
        return 0; /* straddling the eye plane: the quad may cover the screen */
    ndc_x = (ex * prj[1] + ez * prj[2]) / depth;
    ndc_y = (ey * prj[3] + ez * prj[4]) / depth;
    hx = radius * psCullAbsF32(prj[1]) / depth * 1.002f + 0.005f;
    hy = radius * psCullAbsF32(prj[3]) / depth * 1.002f + 0.005f;
    if (ndc_x - hx > limit || ndc_x + hx < -limit ||
        ndc_y - hy > limit || ndc_y + hy < -limit)
        return 1; /* entirely outside the clip rectangle */
    min_px = psCullMinPx();
    /* 264 = half the GX picture height (528); both axes use it, so the pixel
       estimate is conservative in x (320). */
    if (min_px > 0.0f && hx * 264.0f < min_px && hy * 264.0f < min_px)
        return 1; /* projected size under min_px */
    return 0;
}
#endif

