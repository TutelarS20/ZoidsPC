#include "types.h"
#include "../src/port_game.h"
#include "ground_collision.h"
#include "game_api_internal.h"
#include "net_zoids_vfx.h"
#include "../include/port_drift.h"

#include "stage_surface.h"

extern float sqrtf(float x);

static unsigned contact_stage;

void drift_set_stage(unsigned stage)
{
    contact_stage = stage;
    drift_reset();
}

static int contact_surface(const float pos[3], unsigned polygon)
{
    int surface = stage_surface_at(contact_stage, pos[0], pos[2]);
    /* A roof or bridge can share XZ with a soft surface. Only override the
       map for separate built colliders, never for the general terrain mask. */
    if (surface != DRIFT_METAL && surface != DRIFT_ROAD && pos[1] > 2.0f &&
        polygon < (unsigned)grdcPn && grdcPolygon && grdcMat) {
        unsigned m = grdcPolygon[polygon].material;
        if (m < (unsigned)grdcMn && grdcMat[m].bits[0] == 1 && !grdcMat[m].bits[1])
            return DRIFT_ROAD;
    }
    return surface;
}

/* Game thread only. Keep the last foot contacts in world space so trails
   stay on the bend instead of rotating with the Zoid. */
static DriftBurst trail[DRIFT_BURSTS];
static unsigned head, count;

void drift_reset(void)
{
    head = count = 0;
}

int drift_pending(void) { return count != 0; }

int contact_dust_active(void)
{
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    extern s32 sCamNN;
    extern int net_zoids_arena_active(void);
    /* Online simulates both camera channels but displays one full viewport. */
    return PORT_IS_VS3 && (sCamNN == 1 || net_zoids_arena_active());
#else
    return 0;
#endif
}

void drift_emit(const float pos[3], float dx, float dz, int surface, int kind)
{
    if (surface < 0 || surface >= DRIFT_SURFACES || (kind == CONTACT_SKID && dx*dx + dz*dz < 0.0025f)) return;
    DriftBurst *b = &trail[head];
    *b = (DriftBurst){{pos[0], pos[1], pos[2], g_rain_frame_time},
                     {dx, dz, (float)surface, g_surface_wetness},
                     {0, 0, 0, (float)kind}};
    head = (head + 1) % DRIFT_BURSTS;
    if (count < DRIFT_BURSTS) ++count;
}

static void emit_contact(const float pos[3], float dx, float dz, unsigned polygon, int kind)
{
    int surface = contact_surface(pos, polygon);
    drift_emit(pos, dx, dz, surface, kind);
    zb_record_drift(pos, dx, dz, surface, kind);
}

void drift_contact(const float pos[3], float dx, float dz, unsigned polygon)
{
    emit_contact(pos, dx, dz, polygon, CONTACT_SKID);
}

void contact_step(const float pos[3], float dx, float dz, unsigned polygon)
{
    emit_contact(pos, dx, dz, polygon, CONTACT_STEP);
}

void contact_jump(const float pos[3], unsigned polygon, float strength)
{
    emit_contact(pos, strength > 1.6f ? 1.6f : strength, 0, polygon, CONTACT_JUMP);
}

static float spark_energy(int surface)
{
    switch (surface) {
    case DRIFT_METAL: return 1.15f;
    case DRIFT_ROAD: return 1.0f;
    case DRIFT_ROCK: return 0.55f;
    case DRIFT_GRASS: case DRIFT_SNOW: return 0;
    default: return 0.14f;
    }
}

void drift_snapshot(DriftFrame *out)
{
    out->count = 0;
    if (!count) return;
    int lights = 0;
    for (unsigned i = 0; i < count; ++i) {
        DriftBurst b = trail[(head + DRIFT_BURSTS - 1 - i) % DRIFT_BURSTS];
        float age = g_rain_frame_time - b.origin[3];
        if (age > 0.75f || age < 0.0f) {
            count = i;
            break;
        }
        if (b.dust[3] == CONTACT_STEP && age > 0.38f) continue;
        b.origin[3] = age;
        out->bursts[out->count++] = b;
        if (b.dust[3] != CONTACT_SKID || lights >= DRIFT_LIGHTS || age >= 0.16f) continue;
        float *light = out->lights[lights++];
        float speed = sqrtf(b.motion[0]*b.motion[0] + b.motion[1]*b.motion[1]);
        float energy = spark_energy((int)b.motion[2]);
        light[0] = b.origin[0];
        light[1] = b.origin[1] + 0.6f;
        light[2] = b.origin[2];
        light[3] = energy * (speed < 1.0f ? speed : 1.0f) * (1.0f - age/0.16f)
                 * (1.0f - 0.65f*b.motion[3]);
    }
    while (lights < DRIFT_LIGHTS) out->lights[lights++][3] = 0.0f;
}
