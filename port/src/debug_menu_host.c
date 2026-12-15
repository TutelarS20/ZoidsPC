/* Host-side synchronization state shared by game API and debug-menu clients. */

#include <string.h>
#include <stdlib.h>
#include <SDL3/SDL.h>
#include "port.h"
#include "port_debug.h"
#include "port_debug_menu_bridge.h"

static SDL_SpinLock paint_tune_lock;
static const float paint_tune_defaults[PORT_DBG_PAINT_TUNE_COUNT] = {
    1.60f, 0.60f, 0.70f, 0.45f, 0.20f, 0.35f,
    0.22f, 0.80f, 0.85f, 1.00f, 64.0f, 0.00f,
    1.00f, 0.50f, 0.00f, 0.00f
};
static float paint_tune[PORT_DBG_PAINT_TUNE_COUNT] = {
    1.60f, 0.60f, 0.70f, 0.45f, 0.20f, 0.35f,
    0.22f, 0.80f, 0.85f, 1.00f, 64.0f, 0.00f,
    1.00f, 0.50f, 0.00f, 0.00f
};

void port_dbg_menu_get_paint_tune(float out[PORT_DBG_PAINT_TUNE_COUNT])
{
    if (!out) return;
    SDL_LockSpinlock(&paint_tune_lock);
    SDL_memcpy(out, paint_tune, sizeof paint_tune);
    SDL_UnlockSpinlock(&paint_tune_lock);
}

void port_dbg_menu_set_paint_tune(int index, float value)
{
    static const float mins[PORT_DBG_PAINT_TUNE_COUNT] = {0,0,0,0,0,0,0,0,0,0.5f,8,0,0,0,0,0};
    static const float maxs[PORT_DBG_PAINT_TUNE_COUNT] = {3,2,2,1.5f,0.6f,1,1,2,2,1.5f,256,1,3,1,1,1};
    if (index < 0 || index >= PORT_DBG_PAINT_TUNE_COUNT) return;
    value = SDL_clamp(value, mins[index], maxs[index]);
    SDL_LockSpinlock(&paint_tune_lock);
    paint_tune[index] = value;
    SDL_UnlockSpinlock(&paint_tune_lock);
}

void port_dbg_menu_reset_paint_tune(void)
{
    SDL_LockSpinlock(&paint_tune_lock);
    SDL_memcpy(paint_tune, paint_tune_defaults, sizeof paint_tune);
    SDL_UnlockSpinlock(&paint_tune_lock);
}
#include "port_host.h"


static SDL_AtomicInt g_menu_open;
static SDL_AtomicInt g_freecam_active;
static SDL_AtomicInt g_overlay_active;
static SDL_AtomicInt g_capture_kb;
static SDL_AtomicInt g_capture_mouse;
static SDL_AtomicInt g_render_flags;
static SDL_AtomicInt g_split_weapons = { 1 };

static SDL_Mutex *g_rstat_lock;
static PortDbgRenderStats g_rstat;
static int g_rstat_valid = 0;

static SDL_Mutex *g_cat_lock;
static PortDbgCatalog g_cat;
static int g_cat_ready = 0;

static SDL_Mutex *g_sky_lock;
static SDL_AtomicInt g_sky_inited;
static SDL_AtomicInt g_sky_enabled;
static SDL_AtomicInt g_shadow_mode;
static PortDbgSkyConfig g_sky_cfg = {
    0,                      /* enabled: set from procedural_sky in zoids_pc.ini (default ON) */
    PORT_DBG_SKY_AUTO,      /* preset */
    0,                      /* custom_sun */
    1,                      /* sync_lighting (ON when Procedural Sky is enabled) */
    PORT_DBG_SHADOW_VANILLA,/* shadow_mode (Vanilla by default) */
    1,                      /* shadow_weapons (cast mounted weapon shadows in HD mode) */
    28.0f,                  /* sun_elev_deg */
    135.0f,                 /* sun_azim_deg */
    -1.0f,                  /* cloud_coverage (< 0 = preset default) */
    1.0f,                   /* cloud_speed */
    0.55f,                  /* haze_strength */
    -1.0f,                  /* star_strength (< 0 = preset default) */
    0.30f,                  /* fog_blend */
    1.0f,                   /* light_strength */
    46.0f,                  /* shadow_radius */
    0.58f,                  /* shadow_darkness */
    0,                      /* dynamic_weather (opt-in) */
    120.0f,                 /* weather_period */
    1.75f                   /* shadow_softness (PCF texels) */
};
static PortDbgSkyFrame g_sky_frame;
static SDL_Mutex *g_rain_lock;
static PortDbgRainFrame g_rain_frame;
static SDL_Mutex *g_csm_lock;
static PortCsmFrame g_csm_frame;
static SDL_AtomicInt g_csm_force_refresh, g_csm_mode_epoch;
static float g_rain_override = -1.0f;
static int g_rain_override_changed;
static int g_rain_env_checked;
static float g_rain_env_override = -1.0f;
static float g_snow_override = -1.0f;
static int g_snow_override_changed;
static int g_snow_env_checked;
static float g_snow_env_override = -1.0f;
static SDL_Mutex *lazy_mutex(SDL_Mutex **slot);

void port_dbg_menu_publish_rain_frame(const PortDbgRainFrame *frame)
{
    SDL_Mutex *m;
    if (!frame) return;
    m = lazy_mutex(&g_rain_lock);
    if (!m) return;
    SDL_LockMutex(m); g_rain_frame = *frame; SDL_UnlockMutex(m);
}
int port_dbg_menu_read_rain_frame(PortDbgRainFrame *out)
{
    SDL_Mutex *m;
    if (!out || !(m = lazy_mutex(&g_rain_lock))) return 0;
    SDL_LockMutex(m); *out = g_rain_frame; SDL_UnlockMutex(m);
    return out->projection[1] != 0.0f;
}
void port_csm_publish_frame(const PortCsmFrame *frame)
{
    SDL_Mutex *m = lazy_mutex(&g_csm_lock);
    if (!m) return;
    SDL_LockMutex(m);
    g_csm_frame = frame ? *frame : (PortCsmFrame){0};
    SDL_UnlockMutex(m);
}
int port_csm_read_frame(PortCsmFrame *out)
{
    SDL_Mutex *m = lazy_mutex(&g_csm_lock);
    if (!m) return 0;
    SDL_LockMutex(m); *out = g_csm_frame; SDL_UnlockMutex(m);
    return out->active;
}
void port_csm_request_refresh(void) { SDL_SetAtomicInt(&g_csm_force_refresh, 1); }
int port_csm_take_refresh_request(void) { return SDL_SetAtomicInt(&g_csm_force_refresh, 0); }
unsigned port_csm_mode_epoch(void) { return (unsigned)SDL_GetAtomicInt(&g_csm_mode_epoch); }
void port_dbg_menu_set_rain_override(float value)
{
    SDL_Mutex *m = lazy_mutex(&g_rain_lock);
    if (!m) return;
    SDL_LockMutex(m);
    g_rain_override = value;
    g_rain_override_changed = 1;
    SDL_UnlockMutex(m);
}
float port_dbg_menu_get_rain_override(void)
{
    float value;
    SDL_Mutex *m = lazy_mutex(&g_rain_lock);
    if (!m) return -1.0f;
    SDL_LockMutex(m);
    if (!g_rain_env_checked) {
        const char *env = SDL_getenv("ZOIDS_RAIN_OVERRIDE");
        if (env) {
            g_rain_env_override = SDL_atof(env);
            if (!(g_rain_env_override >= 0.0f)) g_rain_env_override = 0.0f;
            if (g_rain_env_override > 1.0f) g_rain_env_override = 1.0f;
        }
        g_rain_env_checked = 1;
    }
    value = g_rain_override_changed ? g_rain_override :
        (g_rain_env_override >= 0.0f ? g_rain_env_override : g_rain_override);
    SDL_UnlockMutex(m);
    return value;
}
void port_dbg_menu_set_snow_override(float value)
{
    SDL_Mutex *m = lazy_mutex(&g_rain_lock);
    if (!m) return;
    SDL_LockMutex(m);
    g_snow_override = value;
    g_snow_override_changed = 1;
    SDL_UnlockMutex(m);
}
float port_dbg_menu_get_snow_override(void)
{
    float value;
    SDL_Mutex *m = lazy_mutex(&g_rain_lock);
    if (!m) return -1.0f;
    SDL_LockMutex(m);
    if (!g_snow_env_checked) {
        const char *env = SDL_getenv("ZOIDS_SNOW_OVERRIDE");
        if (env) {
            g_snow_env_override = SDL_atof(env);
            if (!(g_snow_env_override >= 0.0f)) g_snow_env_override = 0.0f;
            if (g_snow_env_override > 1.0f) g_snow_env_override = 1.0f;
        }
        g_snow_env_checked = 1;
    }
    value = g_snow_override_changed ? g_snow_override :
        (g_snow_env_override >= 0.0f ? g_snow_env_override : g_snow_override);
    SDL_UnlockMutex(m);
    return value;
}

/* Double-buffered snapshot: game thread fills g_snaps[g_write_idx] lock-free,
 * then acquires g_snap_lock briefly to publish it as g_read_idx. The UI thread
 * copies g_snaps[g_read_idx] under g_snap_lock only when seq changes. */
static SDL_Mutex *g_snap_lock;
static PortDbgSnapshot g_snaps[2];
static int g_write_idx = 0;
static int g_read_idx = 1;
static unsigned int g_snap_seq = 0;

/* Double-buffered 2D overlay (sCameraPt2d projected hitboxes & targeting lines). */
static SDL_Mutex *g_ov_lock;
static PortDbgOverlay2D g_ov_snaps[2];
static int g_ov_write_idx = 0;
static int g_ov_read_idx = 1;
static unsigned int g_ov_seq = 0;

static SDL_Mutex *lazy_mutex(SDL_Mutex **slot)
{
    SDL_Mutex *m = (SDL_Mutex *)SDL_GetAtomicPointer((void **)slot);
    if (m)
        return m;
    m = SDL_CreateMutex();
    if (!m)
        return NULL;
    if (!SDL_CompareAndSwapAtomicPointer((void **)slot, NULL, m)) {
        SDL_DestroyMutex(m);
        m = (SDL_Mutex *)SDL_GetAtomicPointer((void **)slot);
    }
    return m;
}

void port_dbg_menu_set_open(int open)
{
    SDL_SetAtomicInt(&g_menu_open, open ? 1 : 0);
}

int port_dbg_menu_is_open(void)
{
    return SDL_GetAtomicInt(&g_menu_open) != 0;
}

void port_dbg_menu_set_freecam_active(int active)
{
    SDL_SetAtomicInt(&g_freecam_active, active ? 1 : 0);
}

int port_dbg_menu_is_freecam_active(void)
{
    return SDL_GetAtomicInt(&g_freecam_active) != 0;
}

void port_dbg_menu_set_overlay_active(int active)
{
    SDL_SetAtomicInt(&g_overlay_active, active ? 1 : 0);
}

int port_dbg_menu_is_overlay_active(void)
{
    return SDL_GetAtomicInt(&g_overlay_active) != 0;
}

void port_dbg_menu_set_input_capture(int capture_kb, int capture_mouse)
{
    SDL_SetAtomicInt(&g_capture_kb, capture_kb ? 1 : 0);
    SDL_SetAtomicInt(&g_capture_mouse, capture_mouse ? 1 : 0);
}

int port_dbg_menu_captures_keyboard(void)
{
    return SDL_GetAtomicInt(&g_capture_kb) != 0;
}

int port_dbg_menu_captures_mouse(void)
{
    return SDL_GetAtomicInt(&g_capture_mouse) != 0;
}

int port_dbg_menu_captures_input(void)
{
    return SDL_GetAtomicInt(&g_capture_kb) != 0 || SDL_GetAtomicInt(&g_capture_mouse) != 0;
}

PortDbgSnapshot *port_dbg_menu_snapshot_begin(void)
{
    if (!lazy_mutex(&g_snap_lock))
        return NULL;
    return &g_snaps[g_write_idx];
}

void port_dbg_menu_snapshot_commit(void)
{
    SDL_Mutex *m = lazy_mutex(&g_snap_lock);
    if (!m)
        return;
    SDL_LockMutex(m);
    g_snap_seq++;
    if (g_snap_seq == 0)
        g_snap_seq = 1;
    g_snaps[g_write_idx].seq = g_snap_seq;
    g_read_idx = g_write_idx;
    g_write_idx ^= 1;
    SDL_UnlockMutex(m);
}

int port_dbg_menu_snapshot_read(PortDbgSnapshot *out)
{
    if (!out)
        return 0;
    SDL_Mutex *m = lazy_mutex(&g_snap_lock);
    if (!m)
        return 0;
    int updated = 0;
    SDL_LockMutex(m);
    const PortDbgSnapshot *src = &g_snaps[g_read_idx];
    if (src->valid && out->seq != src->seq) {
        memcpy(out, src, sizeof(*out));
        updated = 1;
    }
    SDL_UnlockMutex(m);
    return updated;
}

int port_game_snapshot_read(void *out)
{
    return port_dbg_menu_snapshot_read((PortDbgSnapshot *)out);
}

PortDbgOverlay2D *port_dbg_menu_overlay_begin(void)
{
    if (!lazy_mutex(&g_ov_lock))
        return NULL;
    return &g_ov_snaps[g_ov_write_idx];
}

void port_dbg_menu_overlay_commit(void)
{
    SDL_Mutex *m = lazy_mutex(&g_ov_lock);
    if (!m)
        return;
    SDL_LockMutex(m);
    g_ov_seq++;
    if (g_ov_seq == 0)
        g_ov_seq = 1;
    g_ov_snaps[g_ov_write_idx].seq = g_ov_seq;
    g_ov_read_idx = g_ov_write_idx;
    g_ov_write_idx ^= 1;
    SDL_UnlockMutex(m);
}

void port_dbg_menu_overlay_clear(void)
{
    SDL_Mutex *m = lazy_mutex(&g_ov_lock);
    if (!m)
        return;
    SDL_LockMutex(m);
    g_ov_seq++;
    if (g_ov_seq == 0)
        g_ov_seq = 1;
    g_ov_snaps[g_ov_write_idx].valid = 0;
    g_ov_snaps[g_ov_write_idx].line_count = 0;
    g_ov_snaps[g_ov_write_idx].marker_count = 0;
    g_ov_snaps[g_ov_write_idx].seq = g_ov_seq;
    g_ov_read_idx = g_ov_write_idx;
    g_ov_write_idx ^= 1;
    SDL_UnlockMutex(m);
}

int port_dbg_menu_overlay_read(PortDbgOverlay2D *out)
{
    if (!out)
        return 0;
    SDL_Mutex *m = lazy_mutex(&g_ov_lock);
    if (!m)
        return 0;
    int updated = 0;
    SDL_LockMutex(m);
    const PortDbgOverlay2D *src = &g_ov_snaps[g_ov_read_idx];
    if (out->seq != src->seq) {
        memcpy(out, src, sizeof(*out));
        updated = 1;
    }
    SDL_UnlockMutex(m);
    return updated;
}

void port_dbg_menu_set_render_flags(int flags)
{
    SDL_SetAtomicInt(&g_render_flags, flags);
}

int port_dbg_menu_get_render_flags(void)
{
    return SDL_GetAtomicInt(&g_render_flags);
}

static SDL_AtomicInt g_post_view;
static int g_post_view_env_checked;
static SDL_AtomicInt g_volumetric_fog = {1};
static SDL_AtomicInt g_fog_density_bits;
static SDL_AtomicInt g_fog_falloff_bits;
static SDL_AtomicInt g_fog_falloff_set;
static int g_volfog_env_checked;
static int g_volfog_env = -1;
static int g_volfog_initialized;
void port_dbg_menu_set_volumetric_fog(int enabled) { SDL_SetAtomicInt(&g_volumetric_fog, enabled != 0); }
int port_dbg_menu_get_volumetric_fog(void)
{
    if (!g_volfog_initialized) {
        SDL_SetAtomicInt(&g_volumetric_fog, port_config_volumetric_fog());
        g_volfog_initialized = 1;
    }
    if (!g_volfog_env_checked) {
        const char *v = SDL_getenv("ZOIDS_VOLFOG");
        if (v) {
            g_volfog_env = atoi(v) != 0;
            SDL_SetAtomicInt(&g_volumetric_fog, g_volfog_env);
        }
        g_volfog_env_checked = 1;
    }
    return SDL_GetAtomicInt(&g_volumetric_fog);
}
void port_dbg_menu_set_fog_density(float v) { SDL_SetAtomicInt(&g_fog_density_bits, (int)(SDL_clamp(v, .2f, 3.0f) * 100000.0f)); }
float port_dbg_menu_get_fog_density(void) { int v=SDL_GetAtomicInt(&g_fog_density_bits); return v ? v/100000.0f : 1.0f; }
void port_dbg_menu_set_fog_height_falloff(float v) { SDL_SetAtomicInt(&g_fog_falloff_bits, (int)(SDL_clamp(v, 0.0f, .1f) * 1000000.0f)); SDL_SetAtomicInt(&g_fog_falloff_set, 1); }
float port_dbg_menu_get_fog_height_falloff(void) { int v=SDL_GetAtomicInt(&g_fog_falloff_bits); return SDL_GetAtomicInt(&g_fog_falloff_set) ? v/1000000.0f : .02f; }
static SDL_AtomicInt g_gtao_override; /* 0 = use startup config, -1 = off, 1 = on */
static SDL_AtomicInt g_env_cube_override;

void port_dbg_menu_set_env_cubemap(int enabled)
{
    const int changed = (enabled != 0) != port_dbg_menu_get_env_cubemap();
    SDL_SetAtomicInt(&g_env_cube_override, enabled ? 1 : -1);
    if (changed)
        port_gfx_env_request_refresh();
}
int port_dbg_menu_get_env_cubemap(void)
{
    int v = SDL_GetAtomicInt(&g_env_cube_override);
    return v ? v > 0 : port_config_env_cubemap();
}
static SDL_AtomicInt g_ao_strength = {1000};
/* Zero means inherit the launcher preference; other values encode 0–4x + 1. */
static SDL_AtomicInt g_ssgi_strength;
static SDL_AtomicInt g_ambient_light_strength;
/* Zero-initialized entries get the default multiplier of one. */
static SDL_AtomicInt g_post_strength[PORT_DBG_POST_EFFECT_COUNT];
static SDL_AtomicInt g_post_strength_revision;
static SDL_AtomicInt g_ao_radius = {3000};
void port_dbg_menu_set_gtao(int enabled) { SDL_SetAtomicInt(&g_gtao_override, enabled ? 1 : -1); }
int port_dbg_menu_get_gtao(void)
{
    int v = SDL_GetAtomicInt(&g_gtao_override);
    return v ? v > 0 : port_config_gtao();
}
void port_dbg_menu_set_ao_strength(float v) { SDL_SetAtomicInt(&g_ao_strength, (int)(SDL_clamp(v, 0.0f, 2.0f) * 1000.0f + 0.5f)); }
float port_dbg_menu_get_ao_strength(void) { return SDL_GetAtomicInt(&g_ao_strength) * 0.001f; }
void port_dbg_menu_set_ssgi_strength(float v) { SDL_SetAtomicInt(&g_ssgi_strength, (int)(SDL_clamp(v, 0.0f, 4.0f) * 1000.0f + 0.5f) + 1); }
float port_dbg_menu_get_ssgi_strength(void)
{
    const int v = SDL_GetAtomicInt(&g_ssgi_strength);
    return v ? (v - 1) * 0.001f : (float)port_config_ssgi();
}
void port_dbg_menu_set_ambient_light(float v) { SDL_SetAtomicInt(&g_ambient_light_strength, (int)(SDL_clamp(v, 0.0f, 2.0f) * 1000.0f + 0.5f)); }
float port_dbg_menu_get_ambient_light(void) { return SDL_GetAtomicInt(&g_ambient_light_strength) * 0.001f; }
void port_dbg_menu_set_post_strength(PortDbgPostEffect effect, float strength)
{
    const int value = (int)(SDL_clamp(strength, 0.0f, 4.0f) * 1000.0f + 0.5f) - 1000;
    if (SDL_SetAtomicInt(&g_post_strength[effect], value) != value)
        SDL_AddAtomicInt(&g_post_strength_revision, 1);
}
float port_dbg_menu_get_post_strength(PortDbgPostEffect effect)
{
    return (SDL_GetAtomicInt(&g_post_strength[effect]) + 1000) / 1000.0f;
}
unsigned port_dbg_menu_post_strength_revision(void)
{
    return (unsigned)SDL_GetAtomicInt(&g_post_strength_revision);
}
void port_dbg_menu_set_ao_radius(float v) { SDL_SetAtomicInt(&g_ao_radius, (int)(SDL_clamp(v, 0.5f, 10.0f) * 1000.0f + 0.5f)); }
float port_dbg_menu_get_ao_radius(void) { return SDL_GetAtomicInt(&g_ao_radius) * 0.001f; }

void port_dbg_menu_set_post_view(int mode) { SDL_SetAtomicInt(&g_post_view, SDL_clamp(mode, 0, 8)); }
int port_dbg_menu_get_post_view(void)
{
    if (!g_post_view_env_checked) {
        const char *v = SDL_getenv("ZOIDS_POST_VIEW");
        if (v) SDL_SetAtomicInt(&g_post_view, SDL_clamp(atoi(v), 0, 8));
        g_post_view_env_checked = 1;
    }
    return SDL_GetAtomicInt(&g_post_view);
}

void port_dbg_menu_set_split_weapons(int enable)
{
    SDL_SetAtomicInt(&g_split_weapons, enable ? 1 : 0);
}

int port_dbg_menu_get_split_weapons(void)
{
    return SDL_GetAtomicInt(&g_split_weapons) != 0 ? 1 : 0;
}

void port_dbg_menu_publish_render_stats(const PortDbgRenderStats *stats)
{
    if (!stats)
        return;
    SDL_Mutex *m = lazy_mutex(&g_rstat_lock);
    if (!m)
        return;
    SDL_LockMutex(m);
    g_rstat = *stats;
    g_rstat_valid = 1;
    SDL_UnlockMutex(m);
}

int port_dbg_menu_read_render_stats(PortDbgRenderStats *out)
{
    if (!out)
        return 0;
    SDL_Mutex *m = lazy_mutex(&g_rstat_lock);
    if (!m)
        return 0;
    int valid = 0;
    SDL_LockMutex(m);
    if (g_rstat_valid) {
        *out = g_rstat;
        valid = 1;
    }
    SDL_UnlockMutex(m);
    return valid;
}

PortDbgCatalog *port_dbg_menu_catalog_begin(void)
{
    if (!lazy_mutex(&g_cat_lock))
        return NULL;
    return &g_cat;
}

void port_dbg_menu_catalog_commit(void)
{
    SDL_Mutex *m = lazy_mutex(&g_cat_lock);
    if (!m)
        return;
    SDL_LockMutex(m);
    g_cat.ready = 1;
    g_cat_ready = 1;
    SDL_UnlockMutex(m);
}

int port_dbg_menu_catalog_read(PortDbgCatalog *out)
{
    if (!out)
        return 0;
    SDL_Mutex *m = lazy_mutex(&g_cat_lock);
    if (!m)
        return 0;
    int ok = 0;
    SDL_LockMutex(m);
    if (g_cat_ready) {
        memcpy(out, &g_cat, sizeof(*out));
        ok = 1;
    }
    SDL_UnlockMutex(m);
    return ok;
}

int port_game_catalog_read(void *out)
{
    return port_dbg_menu_catalog_read((PortDbgCatalog *)out);
}

static void ensure_sky_init(void)
{
    if (SDL_GetAtomicInt(&g_sky_inited))
        return;
    SDL_Mutex *m = lazy_mutex(&g_sky_lock);
    if (!m)
        return;
    SDL_LockMutex(m);
    if (!SDL_GetAtomicInt(&g_sky_inited)) {
        extern int port_config_procedural_sky(void);
        if (port_config_procedural_sky() || port_dbg_int("sky") > 0) {
            g_sky_cfg.enabled = 1;
            SDL_SetAtomicInt(&g_sky_enabled, 1);
        }
        if (port_dbg_int("sky_weather") > 0)
            g_sky_cfg.dynamic_weather = 1;
        /* Reproduce a debug-menu sky preset in isolated headless captures. */
        int preset = port_dbg_int("sky_preset");
        if (preset > PORT_DBG_SKY_AUTO && preset < PORT_DBG_SKY_PRESET_COUNT)
            g_sky_cfg.preset = preset;
        int sm = port_dbg_int("hd_shadow");
        if (sm > 0) {
            g_sky_cfg.shadow_mode = (sm == 1) ? PORT_DBG_SHADOW_HD_SUN : PORT_DBG_SHADOW_OFF;
        }
        const char *shadow = getenv("ZOIDS_SHADOW_MODE");
        if (shadow && !SDL_strcasecmp(shadow, "csm"))
            g_sky_cfg.shadow_mode = PORT_DBG_SHADOW_CSM;
        {
            extern int port_config_shadow_mode(void);
            if (port_config_shadow_mode() >= 0 && !shadow)
                g_sky_cfg.shadow_mode = port_config_shadow_mode();
        }
        SDL_SetAtomicInt(&g_shadow_mode, g_sky_cfg.shadow_mode);
        SDL_SetAtomicInt(&g_sky_inited, 1);
    }
    SDL_UnlockMutex(m);
}

void port_dbg_menu_set_sky_config(const PortDbgSkyConfig *cfg)
{
    if (!cfg)
        return;
    ensure_sky_init();
    SDL_Mutex *m = lazy_mutex(&g_sky_lock);
    if (!m)
        return;
    SDL_LockMutex(m);
    if (g_sky_cfg.shadow_mode == PORT_DBG_SHADOW_CSM && cfg->shadow_mode != PORT_DBG_SHADOW_CSM)
        SDL_AddAtomicInt(&g_csm_mode_epoch, 1);
    g_sky_cfg = *cfg;
    SDL_SetAtomicInt(&g_sky_enabled, cfg->enabled ? 1 : 0);
    SDL_SetAtomicInt(&g_shadow_mode, cfg->shadow_mode);
    if (!cfg->enabled)
        g_sky_frame.active = 0;
    SDL_UnlockMutex(m);
}

int port_dbg_menu_get_shadow_mode(void)
{
    ensure_sky_init();
    int mode = SDL_GetAtomicInt(&g_shadow_mode);
    if (mode == PORT_DBG_SHADOW_VANILLA && SDL_GetAtomicInt(&g_sky_enabled)) {
        PortDbgSkyConfig cfg;
        port_dbg_menu_get_sky_config(&cfg);
        /* A silhouette texture has no light-space receiver depth: on a dune
           it also darkens terrain IN FRONT of the caster (toward the sun).
           Use the depth-tested terrain receiver, not the HD decal projector.
           Keep explicit choices and the stored preference intact. */
        if (cfg.sync_lighting)
            return PORT_DBG_SHADOW_CSM;
    }
    return mode;
}

float port_dbg_menu_get_shadow_softness(void)
{
    PortDbgSkyConfig cfg;
    port_dbg_menu_get_sky_config(&cfg);
    return cfg.shadow_softness;
}

void port_dbg_menu_get_sky_config(PortDbgSkyConfig *out)
{
    if (!out)
        return;
    ensure_sky_init();
    SDL_Mutex *m = lazy_mutex(&g_sky_lock);
    if (!m) {
        *out = g_sky_cfg;
        return;
    }
    SDL_LockMutex(m);
    *out = g_sky_cfg;
    SDL_UnlockMutex(m);
}

int port_dbg_menu_sky_enabled(void)
{
    ensure_sky_init();
    return SDL_GetAtomicInt(&g_sky_enabled) != 0 ? 1 : 0;
}

void port_dbg_menu_publish_sky_frame(const PortDbgSkyFrame *frame)
{
    if (!frame)
        return;
    SDL_Mutex *m = lazy_mutex(&g_sky_lock);
    if (!m)
        return;
    SDL_LockMutex(m);
    g_sky_frame = *frame;
    SDL_UnlockMutex(m);
}

int port_dbg_menu_read_sky_frame(PortDbgSkyFrame *out)
{
    if (!out)
        return 0;
    SDL_Mutex *m = lazy_mutex(&g_sky_lock);
    if (!m)
        return 0;
    int active = 0;
    SDL_LockMutex(m);
    *out = g_sky_frame;
    active = g_sky_frame.active;
    SDL_UnlockMutex(m);
    return active;
}
