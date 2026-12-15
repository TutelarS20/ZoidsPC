#ifndef PORT_DRIFT_H
#define PORT_DRIFT_H
#ifdef __cplusplus
extern "C" {
#endif

/* Stable indices shared with bake_stage_surfaces.py, drift.vert and net VFX. */
enum DriftSurface {
    DRIFT_ROAD, DRIFT_SAND, DRIFT_SOIL, DRIFT_SNOW,
    DRIFT_ROCK, DRIFT_GRASS, DRIFT_METAL, DRIFT_SURFACES
};
enum { DRIFT_BURSTS = 48, DRIFT_LIGHTS = 4 };

enum ContactKind { CONTACT_SKID, CONTACT_STEP, CONTACT_JUMP };

typedef struct DriftBurst {
    float origin[4]; /* world position, age in seconds */
    float motion[4]; /* horizontal velocity per tick, surface, wetness */
    float dust[4]; /* RGB illumination (render thread), contact kind */
} DriftBurst;

typedef struct DriftFrame {
    DriftBurst bursts[DRIFT_BURSTS];
    float lights[DRIFT_LIGHTS][4]; /* position and energy */
    int count;
} DriftFrame;

void drift_set_stage(unsigned stage);
void drift_reset(void);
void drift_contact(const float pos[3], float dx, float dz, unsigned polygon);
void drift_emit(const float pos[3], float dx, float dz, int surface, int kind);
int contact_dust_active(void);
void contact_step(const float pos[3], float dx, float dz, unsigned polygon);
void contact_jump(const float pos[3], unsigned polygon, float strength);
int drift_pending(void);
void drift_snapshot(DriftFrame *out);

#ifdef __cplusplus
}
#endif
#endif
