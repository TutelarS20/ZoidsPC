#include "gfx_dust_internal.h"
#include "gfx_device_internal.h"
#include "gfx_post_internal.h"
#include "gfx_present_internal.h"

#include <stdlib.h>
#include <math.h>
#include "config_file.h"
#include "port_game.h"
#include "../include/port_drift.h"

extern int port_battle_stage_id(void);
extern int port_battle_stage_indoor(void);

GfxTexture *dust_sim_tex[2];
GfxPipeline *dust_sim_pipe;
int dust_sim_index;        /* texture written by the next step */
int dust_sim_ready;        /* the previous step left a usable state */
long dust_sim_serial = -1; /* game frame serial of the last step */
float dust_sim_min[2];     /* world xz of the window's min corner */
int dust_sim_have_min;
DustSimLast dust_sim_last[DUST_SIM_MAX_BRUSH];
/* Per-map dust profiles, keyed by the battle map (game_api.c nowStage, always
   linked through port_battle_stage_id()). Only the froxel path carries dust. */
typedef struct DustProfile {
    int stage;
    float color[3];
    float density, kick, height, wind, scale;
} DustProfile;

static const DustProfile dust_profiles[] = {
    /* Map 21: BL campaign mission 3, Republic side - open desert road. */
    { 21, {0.78f, 0.66f, 0.48f}, 0.0012f, 0.03f, 18.0f, 4.0f, 0.03f },
};

/* Maps without a profile still get the interactive footstep dust: no ambient
   dust at all, only the puffs the walking feet kick up. Neutral dry dust,
   mixed 30% toward the stage fog colour in dust_fill_post(). */
static const DustProfile dust_kick_default = {
    0, {0.66f, 0.60f, 0.52f}, 0.0f, 0.03f, 18.0f, 4.0f, 0.03f
};

typedef struct DustEnv {
    int init, force_on, force_off;
    int have_density, have_kick, have_height, have_wind, have_scale;
    float density, kick, height, wind, scale;
} DustEnv;

static DustEnv dust_env;

static void dust_env_init(void)
{
    const char *v;
    if (dust_env.init)
        return;
    dust_env.init = 1;
    v = SDL_getenv("ZOIDS_DUST");
    dust_env.force_off = v && v[0] == '0' && v[1] == '\0';
    dust_env.force_on = v && v[0] == '1' && v[1] == '\0';
    v = SDL_getenv("ZOIDS_DUST_DENSITY");
    if (v && *v) { dust_env.density = (float)atof(v); dust_env.have_density = 1; }
    v = SDL_getenv("ZOIDS_DUST_KICK");
    if (v && *v) { dust_env.kick = (float)atof(v); dust_env.have_kick = 1; }
    v = SDL_getenv("ZOIDS_DUST_HEIGHT");
    if (v && *v) { dust_env.height = (float)atof(v); dust_env.have_height = 1; }
    v = SDL_getenv("ZOIDS_DUST_WIND");
    if (v && *v) { dust_env.wind = (float)atof(v); dust_env.have_wind = 1; }
    v = SDL_getenv("ZOIDS_DUST_SCALE");
    if (v && *v) { dust_env.scale = (float)atof(v); dust_env.have_scale = 1; }
}

static int dust_profile_for(int stage, DustProfile *out)
{
    unsigned i;
    for (i = 0; i < SDL_arraysize(dust_profiles); i++)
        if (dust_profiles[i].stage == stage) {
            *out = dust_profiles[i];
            return 1;
        }
    return 0;
}

/*
 * Fill this frame's dust uniforms. dust_color.w = kick density = 0 means off.
 * The profile is keyed by the battle map through port_battle_stage_id(), which
 * game_api.c always links, so this path does not depend on ENABLE_DEBUG_MENU.
 * Maps without a profile get a kick-only default: ambient density 0 (so the
 * ambient term is exactly 0), only the footstep puffs. That default is only
 * enabled while puffs can exist: for 4 s after the last footstep event, and
 * only on a real battle map (port_battle_stage_id() >= 0).
 * Ground y is the rain frame's target height when available (the value the
 * rain code uses); otherwise the camera eye y minus 30. That estimate can sit
 * below the real terrain and flatten the puffs, so the kicked term gets its
 * own ground y: the lowest foot joint y of this frame's footstep events.
 */
#define DUST_KICK_WINDOW_TICKS (4ll * TICKS_PER_SEC)
static long long dust_last_footstep_tick;
static int dust_last_footstep_valid;
static float dust_kick_ground_y;
static int dust_kick_ground_valid;

void dust_fill_post(const Frame *f, float uniform[POST_FLOATS],
                           int ground_valid, float ground_y)
{
    DustProfile p;
    int stage = port_battle_stage_id();
    static int logged_stage = -1;
    int on = 0;

    dust_env_init();
    /* The kick-only default only runs while puffs can still be alive: 4 s
       after the last footstep event in the rendered snapshot. */
    if (f->zoid_footsteps.count > 0) {
        int i;
        float min_y = f->zoid_footsteps.xyzv[0][1];
        dust_last_footstep_tick = f->t;
        dust_last_footstep_valid = 1;
        /* Feet touch the ground: the lowest joint y is the best ground hint. */
        for (i = 1; i < f->zoid_footsteps.count; i++)
            if (f->zoid_footsteps.xyzv[i][1] < min_y)
                min_y = f->zoid_footsteps.xyzv[i][1];
        dust_kick_ground_y = min_y;
        dust_kick_ground_valid = 1;
    }
    if (!dust_env.force_off && port_config_volumetric_fog() &&
        !f->garage.active && !port_menu_scene_active() &&
        !port_battle_stage_indoor()) {
        if (dust_env.force_on) {
            p = dust_profiles[0]; /* map 21's desert look on any map */
            on = 1;
        } else if (dust_profile_for(stage, &p)) {
            on = 1;
        } else {
            p = dust_kick_default;
            /* Dry neutral dust warmed toward the stage fog when it has one. */
            if (uniform[114] > 1.5f && uniform[POST_FOG_DENSITY] > 0.0f) {
                p.color[0] += 0.3f * (uniform[116] - p.color[0]);
                p.color[1] += 0.3f * (uniform[117] - p.color[1]);
                p.color[2] += 0.3f * (uniform[118] - p.color[2]);
            }
            on = stage >= 0 && dust_last_footstep_valid &&
                 f->t - dust_last_footstep_tick <= DUST_KICK_WINDOW_TICKS;
        }
    }
    if (!on)
        return;
    if (dust_env.have_density) p.density = dust_env.density;
    if (dust_env.have_kick) p.kick = dust_env.kick;
    if (dust_env.have_height) p.height = dust_env.height;
    if (dust_env.have_wind) p.wind = dust_env.wind;
    if (dust_env.have_scale) p.scale = dust_env.scale;
    if (!(p.density > 0.0f || p.kick > 0.0f) || !(p.height > 0.0f))
        return;

    uniform[POST_DUST_COLOR] = p.color[0];
    uniform[POST_DUST_COLOR + 1] = p.color[1];
    uniform[POST_DUST_COLOR + 2] = p.color[2];
    uniform[POST_DUST_COLOR + 3] = p.density;
    uniform[POST_DUST_KICK] = p.kick;
    /* inv_view row 1 .w is the camera eye y once post_inv_view filled it. */
    uniform[POST_DUST_SHAPE] = ground_valid ? ground_y : uniform[27] - 30.0f;
    uniform[POST_DUST_SHAPE + 1] = p.height;
    uniform[POST_DUST_SHAPE + 2] = p.wind;
    uniform[POST_DUST_SHAPE + 3] = p.scale;
    /* Own ground y for the kicked term: the estimate above can be too low and
       would zero the puffs (post.frag dust_density). */
    uniform[POST_DUST_KICK + 1] = dust_kick_ground_y;
    uniform[POST_DUST_KICK + 2] = dust_kick_ground_valid ? 1.0f : 0.0f;

    if (stage != logged_stage) {
        port_log("gfx: dust profile map %d on (density %.5f, kick %.5f, height %.1f, wind %.1f, scale %.3f)\n",
                 stage, p.density, p.kick, p.height, p.wind, p.scale);
        logged_stage = stage;
    }
}

int dust_sim_requested(void)
{
    static int cached = -1;
    if (cached < 0) {
        const char *value = SDL_getenv("ZOIDS_DUST_SIM");
        cached = !(value && !strcmp(value, "0"));
    }
    return cached;
}

/* Set by the render thread: our froxel dust path is available for battle
   frames, so with ZOIDS_FOOTSTEP_DUST=1 ftSmoke() could drop the game's white
   footstep puff (effect 56) and leave the dust to the simulation. It must NOT
   reflect the kick-only default's 4 s window (the first footstep after a pause
   still has to be replaced), so it is computed from the gates minus that
   window. The game's own puff is the default: our dust adds the wakes the
   simulation keeps receiving either way. */
SDL_AtomicInt footstep_dust_live;

int dust_path_available(const Frame *f, int froxel)
{
    if (port_battle_stage_id() < 0)
        return 0;
    if (dust_env.force_off || !port_config_volumetric_fog())
        return 0;
    if (f->garage.active || port_menu_scene_active() ||
        port_battle_stage_indoor())
        return 0;
    if (!dust_sim_requested() || !dust_sim_pipe ||
        !dust_sim_tex[0] || !dust_sim_tex[1] || !froxel)
        return 0;
    return 1;
}

/* Game thread. Keep the explicit native/froxel A/B overrides and choose
   one emitter for local, replayed and diagnostic contacts alike. */
int port_footstep_mode(void)
{
    static int requested = -1;
    if (requested < 0) {
        const char *dust = SDL_getenv("ZOIDS_FOOTSTEP_DUST");
        const char *keep = SDL_getenv("ZOIDS_FOOTSTEP_PARTICLES");
        requested = keep && !strcmp(keep, "1") ? FOOTSTEP_NATIVE :
                    dust && !strcmp(dust, "1") ? FOOTSTEP_FROXEL : FOOTSTEP_CONTACT;
    }
    if (requested == FOOTSTEP_CONTACT && contact_dust_active()) return FOOTSTEP_CONTACT;
    if (requested == FOOTSTEP_FROXEL && SDL_GetAtomicInt(&footstep_dust_live)) return FOOTSTEP_FROXEL;
    return FOOTSTEP_NATIVE;
}

/* Fragment block of dust_sim.frag (std140: 4-float slots only). */
typedef struct DustSimUniform {
    float params[4];  /* scroll x, scroll y, dt, have_prev */
    float params2[4]; /* settle, damping, vorticity, footstep count */
    float params3[4]; /* capsule radius uv, unused, world size, 1 / size */
    float from[DUST_SIM_MAX_BRUSH][4]; /* last uv x, y, radius uv, strength */
    float to[DUST_SIM_MAX_BRUSH][4];   /* current uv x, y, velocity uv/s */
    float foot[DUST_SIM_MAX_FOOT][4];  /* uv x, y, radius uv, strength */
} DustSimUniform;

/* One full-screen simulation step: reads last frame's window and writes the
   next one. The state is only shifted by `scroll` (camera window motion), so
   everything outside the previous window reads as zero. */
static int draw_dust_sim_pass(GfxCmd *cmd, const DustSimUniform *uniform,
                              GfxTexture *dst, GfxTexture *src)
{
    static const float rect[4] = {0.0f, 0.0f, 1.0f, 1.0f};
    GfxColorTarget color = {0};
    color.texture = gfx_gpu_sdl_texture(dst);
    color.load_op = SDL_GPU_LOADOP_DONT_CARE;
    color.store_op = SDL_GPU_STOREOP_STORE;
    GfxPass *pass = gfx_gpu_begin_render(cmd, &color, 1, NULL);
    if (!pass) return 0;
    gfx_gpu_bind_pipeline(pass, dust_sim_pipe);
    GfxTextureSamplerBinding tex = {src, copy_near ? copy_near : post_linear};
    gfx_gpu_bind_fragment_samplers(pass, 0, &tex, 1);
    /* post.vert only needs src_rect; the shader works in gl_FragCoord uv. */
    gfx_gpu_push_vertex_uniform(cmd, 0, rect, sizeof rect);
    gfx_gpu_push_fragment_uniform(cmd, 0, uniform, sizeof *uniform);
    GfxViewport vp = {0, 0, (float)DUST_SIM_RES, (float)DUST_SIM_RES, 0, 1};
    gfx_gpu_viewport(pass, &vp);
    gfx_gpu_draw(pass, 3, 1, 0, 0);
    gfx_gpu_end_render(pass);
    return 1;
}

/* Advance the dust simulation by one game frame and return the state texture
   to read, or NULL when it could not run. Called once per new f->serial. */
GfxTexture *dust_sim_step(GfxCmd *cmd, const Frame *f,
                                 const float uniform[POST_FLOATS])
{
    DustSimUniform sim;
    float size = DUST_SIM_SIZE;
    float inv = 1.0f / size;
    float texel = size / (float)DUST_SIM_RES;
    float dt = (float)(f->t - f->t_prev) / (float)TICKS_PER_SEC;
    int reset = !dust_sim_ready || !dust_sim_have_min;
    int count, i;
    GfxTexture *dst, *src;

    if (!(dt > 0.0f))
        dt = 1.0f / 60.0f;
    dt = SDL_clamp(dt, 1.0f / 240.0f, 1.0f / 20.0f);

    /* Window min snapped to whole texels around the ground point under the
       camera (uniform 20..31 is the world -> view inverse: eye at .w). */
    float min_x = floorf((uniform[23] - size * 0.5f) / texel) * texel;
    float min_z = floorf((uniform[31] - size * 0.5f) / texel) * texel;
    float scroll_x = dust_sim_have_min ? (min_x - dust_sim_min[0]) * inv : 0.0f;
    float scroll_z = dust_sim_have_min ? (min_z - dust_sim_min[1]) * inv : 0.0f;

    memset(&sim, 0, sizeof sim);
    sim.params[0] = scroll_x;
    sim.params[1] = scroll_z;
    sim.params[2] = dt;
    sim.params[3] = dust_sim_ready ? 1.0f : 0.0f;
    sim.params2[0] = 0.9f;  /* settle: puffs last ~1.5-2 s */
    sim.params2[1] = 1.2f;  /* damping */
    sim.params2[2] = 0.03f; /* vorticity confinement */
    sim.params2[3] = 0.0f;  /* footstep event count, filled below */
    sim.params3[0] = 10.0f * inv; /* stir radius, world units -> uv */
    sim.params3[1] = 0.0f;        /* unused (soft edge comes from the radius) */
    sim.params3[2] = size;
    sim.params3[3] = inv;

    count = f->zoid_ground.count;
    if (count < 0)
        count = 0;
    if (count > DUST_SIM_MAX_BRUSH)
        count = DUST_SIM_MAX_BRUSH;
    if (reset) {
        for (i = 0; i < DUST_SIM_MAX_BRUSH; ++i)
            dust_sim_last[i].valid = 0;
    }
    /* Velocity is the world delta between game frames, by Zoid slot. A jump
       over 100 units in one step (respawn, cut) gives zero velocity. */
    for (i = 0; i < count; ++i) {
        float px = f->zoid_ground.xyz[i][0];
        float pz = f->zoid_ground.xyz[i][2];
        float vx = 0.0f, vz = 0.0f;
        float from_x = px, from_z = pz;
        if (dust_sim_last[i].valid) {
            float dx = px - dust_sim_last[i].x;
            float dz = pz - dust_sim_last[i].z;
            if (dx * dx + dz * dz <= 100.0f * 100.0f) {
                vx = dx * inv / dt;
                vz = dz * inv / dt;
                from_x = dust_sim_last[i].x;
                from_z = dust_sim_last[i].z;
            }
        }
        sim.from[i][0] = (from_x - min_x) * inv;
        sim.from[i][1] = (from_z - min_z) * inv;
        sim.from[i][2] = 10.0f * inv;
        sim.from[i][3] = 1.0f;
        sim.to[i][0] = (px - min_x) * inv;
        sim.to[i][1] = (pz - min_z) * inv;
        sim.to[i][2] = vx;
        sim.to[i][3] = vz;
    }

    /* Footstep puffs: one soft disc of radius 7 world units per touchdown
       event, at the recorded foot joint position. Standing footsteps (no
       horizontal velocity) still puff, at half strength. */
    {
        int feet = f->zoid_footsteps.count;
        if (feet < 0)
            feet = 0;
        if (feet > DUST_SIM_MAX_FOOT)
            feet = DUST_SIM_MAX_FOOT;
        sim.params2[3] = (float)feet;
        for (i = 0; i < feet; ++i) {
            float wx = f->zoid_footsteps.xyzv[i][0];
            float wz = f->zoid_footsteps.xyzv[i][2];
            float vx = f->zoid_footsteps.xyzv[i][3];
            float vz = f->zoid_footsteps.xyzv[i][4];
            float strength = vx * vx + vz * vz > 0.01f * 0.01f ? 1.0f : 0.5f;
            sim.foot[i][0] = (wx - min_x) * inv;
            sim.foot[i][1] = (wz - min_z) * inv;
            sim.foot[i][2] = 7.0f * inv;
            sim.foot[i][3] = strength;
        }
    }

    dst = dust_sim_tex[dust_sim_index];
    src = dust_sim_tex[1 - dust_sim_index];
    gfx_gpu_prof_begin(cmd, "dust_sim");
    int ok = draw_dust_sim_pass(cmd, &sim, dst, src);
    gfx_gpu_prof_end(cmd);
    if (!ok)
        return NULL;

    for (i = 0; i < DUST_SIM_MAX_BRUSH; ++i) {
        if (i < count) {
            dust_sim_last[i].x = f->zoid_ground.xyz[i][0];
            dust_sim_last[i].z = f->zoid_ground.xyz[i][2];
            dust_sim_last[i].valid = 1;
        } else {
            dust_sim_last[i].valid = 0;
        }
    }
    dust_sim_index = 1 - dust_sim_index;
    dust_sim_ready = 1;
    dust_sim_min[0] = min_x;
    dust_sim_min[1] = min_z;
    dust_sim_have_min = 1;
    dust_sim_serial = f->serial;
    return dust_sim_tex[dust_sim_index];
}

