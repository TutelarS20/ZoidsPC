#include "types.h"
#include "cobj.h"
#include "map_info.h"
#include "lobj.h"
#include "fog.h"
#include "../src/port_game.h"
#include "../include/port_debug_menu_bridge.h"
#include "game_api_internal.h"
#include "stage_sky.h"

extern MapInfo mgI;
extern s32 nowStage;
extern int port_bl_opening_mission(void);
extern int port_menu_scene_active(void);
extern int port_menu_preview_rain(void);
extern float camera_rt_menu_scene_sun_azimuth(void);
extern char *getenv(const char *name);
extern float strtof(const char *text, char **end);
extern s32 SkyAmbient;
extern HSD_Fog *fogG;
extern f32 sinf(f32 x);
extern f32 cosf(f32 x);
extern f32 atan2f(f32 y, f32 x);
extern f32 tanf(f32 x);
extern f32 sqrtf(f32 x);
extern f32 floorf(f32 x);
extern f32 expf(f32 x);
extern void ZoidAmbientSetSkyAll(void);

#define DBG_MAX_SAVED_LIGHTS 8
typedef struct SavedLightState {
    HSD_LObj *lobj;
    GXColor color;
    Vec3 pos;
    int has_pos;
    int moon_fill;
} SavedLightState;

static int g_light_overridden = 0;
static int g_saved_light_count = 0;
static SavedLightState g_saved_lights[DBG_MAX_SAVED_LIGHTS];
static s32 g_saved_sky_ambient = 0;
static int g_saved_has_fog = 0;
static u8 g_saved_fog_rgba[4];
static s32 g_last_applied_ambient = 0;
static float g_zoid_ambient_gain = 1.0f;
static float g_last_sun_dir[3] = {0.42f, 0.78f, 0.46f};
static int g_last_resolved_preset = PORT_DBG_SKY_CLEAR_DAY;


float g_sky_time = 0.0f;
/* GOAL B: random phase offset for cloud advection, so every boot/battle gets a different cloud pattern. */
static float g_cloud_seed = 0.0f;
float g_surface_wetness = 0.0f;
float g_rain_frame_time = 0.0f;
static float g_published_rain_intensity = 0.0f;
static float g_published_snow_intensity = 0.0f;
static float g_frame_sky_storm = 0.0f;
static float sky_storm(const PortDbgSkyConfig *cfg);
int g_menu_scene_sky_initialized = 0;
static float g_menu_scene_sun_azimuth;
static float g_menu_scene_sun_offset = 20.0f;
static float g_menu_scene_sun_elevation = 8.0f;

/* GOAL B: this file is built freestanding without SDL headers, but the port links SDL3. */
extern u64 SDL_GetTicks(void);

void sky_new_cloud_seed(int shared_seed)
{
    /* Benchmark hook: a fixed cloud phase keeps frame timing comparable across runs. */
    {
        const char *value = getenv("ZOIDS_CLOUD_SEED");
        if (value && *value) {
            char *end;
            float parsed = strtof(value, &end);
            if (end != value && *end == '\0') {
                if (!(parsed >= 0.0f))        /* also rejects NaN */
                    parsed = 0.0f;
                if (parsed >= 4096.0f)
                    parsed = 4095.0f;
                g_cloud_seed = parsed;
                return;
            }
        }
    }
    {
        if (shared_seed >= 0) {
            g_cloud_seed = (float)(shared_seed & 4095);
            return;
        }
        u64 t = SDL_GetTicks();
        u64 x = t * 6364136223846793005ull + (u64)(void *)&g_cloud_seed;
        x ^= x >> 33;
        x *= 0xff51afd7ed558ccdull;
        x ^= x >> 33;
        g_cloud_seed = (float)(x & 4095ull); /* [0, 4096) seconds of cloud drift */
    }
}

/* GOAL B: always linked (no #ifdef) so the renderer can fold the seeded cloud phase into its
   own fog-wind clock for the sky UBO. */
float port_sky_cloud_seed(void)
{
    return g_cloud_seed;
}

static void menu_scene_sky_configure(void)
{
    if (!port_menu_scene_active() || g_menu_scene_sky_initialized)
        return;
    /* The Zoid heading is mutable gameplay state, not a celestial reference.
       Capture the spawn heading before the first scene light/camera upload. */
    g_menu_scene_sun_azimuth = camera_rt_menu_scene_sun_azimuth();
    {
        const char *value = getenv("ZOIDS_SCENE_SUN");
        if (value && *value) {
            char *end;
            float offset = strtof(value, &end);
            if (value[0] == 'o' && value[1] == 'f' && value[2] == 'f' &&
                value[3] == '\0') {
                g_menu_scene_sun_offset = 0.0f;
                g_menu_scene_sun_elevation = 5.0f;
            } else if (end != value) {
                g_menu_scene_sun_offset = offset;
                if (*end == ',') {
                    const char *elev = end + 1;
                    float parsed = strtof(elev, &end);
                    if (end != elev && *end == '\0')
                        g_menu_scene_sun_elevation = parsed;
                } else if (*end != '\0') {
                    g_menu_scene_sun_offset = 0.0f;
                }
            }
        }
    }
    g_menu_scene_sky_initialized = 1;
    sky_new_cloud_seed(-1); /* GOAL B: fresh cloud pattern when the title scene starts */
}

void port_menu_scene_get_sun(float *offset, float *elevation)
{
    menu_scene_sky_configure();
    if (offset) *offset = g_menu_scene_sun_offset;
    if (elevation) *elevation = g_menu_scene_sun_elevation;
}

static float sky_storm_for_frame(const PortDbgSkyConfig *cfg)
{
    float storm = sky_storm(cfg);
    if (cfg->enabled && storm < g_published_rain_intensity)
        storm = g_published_rain_intensity;
    if (cfg->enabled && storm < g_published_snow_intensity * 0.6f)
        storm = g_published_snow_intensity * 0.6f;
    return storm;
}

/* Shared weather envelope: clear, buildup, overcast, clearing. */
static float sky_storm(const PortDbgSkyConfig *cfg)
{
    float period, phase, x;
    if (!cfg->dynamic_weather) return 0.0f;
    period = cfg->weather_period >= 20.0f ? cfg->weather_period : 120.0f;
    phase = g_sky_time / period;
    phase -= floorf(phase);
    if (phase < 0.15f || phase >= 0.95f) return 0.0f;
    if (phase < 0.50f) x = (phase - 0.15f) / 0.35f;
    else if (phase < 0.70f) return 1.0f;
    else x = (0.95f - phase) / 0.25f;
    return x * x * (3.0f - 2.0f * x);
}

/* Enclosed arenas have no outdoor weather or sun-lit static casters. */
enum { ZB_ENCLOSED_ARENA_STAGE = 62, INDOOR_STAGE = 70 };
static const int g_indoor_stages[] = {ZB_ENCLOSED_ARENA_STAGE, INDOOR_STAGE};

int port_battle_stage_indoor(void)
{
    int i;
    for (i = 0; i < (int)(sizeof g_indoor_stages / sizeof g_indoor_stages[0]); i++)
        if (nowStage == g_indoor_stages[i])
            return 1;
    return 0;
}

/* Always linked (no #ifdef), like port_sky_cloud_seed(): the renderer keys its
   dust profiles by the battle map even when ENABLE_DEBUG_MENU is off and the
   rain frame (which carries stage_id) is not built. */
int port_battle_stage_id(void)
{
    return (int)nowStage;
}

float port_game_zoid_ambient_gain(void)
{
    return g_battle_visual_active ? g_zoid_ambient_gain : 1.0f;
}

float port_game_visor_emission(void)
{
    if (!g_battle_visual_active)
        return port_menu_scene_active() ? 0.65f : 0.0f;

    PortDbgSkyFrame sky;
    if (port_dbg_menu_read_sky_frame(&sky) && sky.stage_id == nowStage &&
        sky.resolved_preset == PORT_DBG_SKY_NIGHT)
        return 1.0f;

    /* SkyAmbient already reflects the active map or the synced weather and
       light settings. Use that shared light level so the visor stays stable
       as the Zoid turns or crosses a shadow. */
    const unsigned char *rgb = (const unsigned char *)&SkyAmbient;
    const float luminance = (0.2126f * rgb[0] + 0.7152f * rgb[1] + 0.0722f * rgb[2]) / 255.0f;
    const float dark = 0.20f, bright = 0.38f;
    float t = (bright - luminance) / (bright - dark);
    const int rain_mode = port_config_rain_mode();
    const float rain = rain_mode == 2 ? 0.0f :
        rain_mode == 0 && nowStage == 16 ? 0.75f : g_published_rain_intensity;
    if (t < rain / 0.35f)
        t = rain / 0.35f;
    if (t <= 0.0f) return 0.25f;
    if (t >= 1.0f) return 1.0f;
    return 0.25f + 0.75f * t * t * (3.0f - 2.0f * t);
}

float port_weather_rain_intensity(void)
{
    PortDbgSkyConfig cfg;
    float storm = 0.0f;
    if (port_config_rain_mode() == 2)
        return 0.0f;
    if (port_dbg_menu_sky_enabled()) {
        port_dbg_menu_get_sky_config(&cfg);
        if (cfg.enabled)
            storm = sky_storm(&cfg);
    }
    if (nowStage == 16)
        return storm < 0.75f ? 0.75f : storm;
    if (port_battle_stage_indoor())
        return 0.0f;
    return storm;
}

static int str_has_ci(const char *hay, const char *needle)
{
    int i, j;
    if (!hay || !needle || !needle[0])
        return 0;
    for (i = 0; hay[i]; i++) {
        for (j = 0; needle[j]; j++) {
            unsigned char a = (unsigned char)hay[i + j];
            unsigned char b = (unsigned char)needle[j];
            if (a == 0)
                return 0;
            if (a >= 'A' && a <= 'Z') a = (unsigned char)(a + ('a' - 'A'));
            if (b >= 'A' && b <= 'Z') b = (unsigned char)(b + ('a' - 'A'));
            if (a != b)
                break;
        }
        if (needle[j] == 0)
            return 1;
    }
    return 0;
}

static int detect_map_sky_preset(float fog_rgb[3], float amb_rgb[3], int has_fog)
{
    const int family = stage_sky_family(nowStage, PORT_DBG_SKY_AUTO);
    if (family > SKY_NATIVE)
        return stage_skies[family].preset;

    float ref_r = has_fog ? fog_rgb[0] : amb_rgb[0];
    float ref_g = has_fog ? fog_rgb[1] : amb_rgb[1];
    float ref_b = has_fog ? fog_rgb[2] : amb_rgb[2];
    float lum = 0.299f * ref_r + 0.587f * ref_g + 0.114f * ref_b;
    float amb_lum = 0.299f * amb_rgb[0] + 0.587f * amb_rgb[1] + 0.114f * amb_rgb[2];
    float mx = ref_r > ref_g ? (ref_r > ref_b ? ref_r : ref_b) : (ref_g > ref_b ? ref_g : ref_b);
    float mn = ref_r < ref_g ? (ref_r < ref_b ? ref_r : ref_b) : (ref_g < ref_b ? ref_g : ref_b);
    float sat = mx > 0.01f ? (mx - mn) / mx : 0.0f;

    /* Rain map: grey overcast deck instead of the snowy Arctic preset. */
    if (nowStage == 16)
        return PORT_DBG_SKY_OVERCAST;

    /* Stage 21 (BL M003 Republic desert road): Golden Sunset is closest to the original amber sky (user choice). */
    if (nowStage == 21)
        return PORT_DBG_SKY_SUNSET;

    /* 1. Strong keyword hints from map title / label if present */
    if (str_has_ci(mgI.title, "night") || str_has_ci(mgI.title, "moon") ||
        str_has_ci(mgI.title, "midnight") || str_has_ci(mgI.label, "night"))
        return PORT_DBG_SKY_NIGHT;
    if (str_has_ci(mgI.title, "volcan") || str_has_ci(mgI.title, "magma") ||
        str_has_ci(mgI.title, "lava") || str_has_ci(mgI.title, "crater"))
        return PORT_DBG_SKY_VOLCANO;
    if (str_has_ci(mgI.title, "sunset") || str_has_ci(mgI.title, "dusk") ||
        str_has_ci(mgI.title, "evening") || str_has_ci(mgI.title, "twilight"))
        return PORT_DBG_SKY_SUNSET;
    if (str_has_ci(mgI.title, "snow") || str_has_ci(mgI.title, "ice") ||
        str_has_ci(mgI.title, "arctic") || str_has_ci(mgI.title, "glacier") ||
        str_has_ci(mgI.title, "frozen") || str_has_ci(mgI.title, "polar"))
        return PORT_DBG_SKY_ARCTIC;
    if (str_has_ci(mgI.title, "desert") || str_has_ci(mgI.title, "sand") ||
        str_has_ci(mgI.title, "dune") || str_has_ci(mgI.title, "canyon") ||
        str_has_ci(mgI.title, "wasteland"))
        return PORT_DBG_SKY_DESERT;

    /* 2. Data-driven classification from each stage's real fogG->color & SkyAmbient.
     * Keep bright daytime maps in vibrant Clear Day even when canyon/ground fog is warm sandy gray. */
    if (lum < 0.22f || (amb_lum < 0.20f && lum < 0.32f)) {
        if (ref_r > ref_b + 0.12f)
            return PORT_DBG_SKY_VOLCANO;
        return PORT_DBG_SKY_NIGHT;
    }
    if (ref_r > ref_b + 0.30f) {
        if (ref_g < ref_r * 0.58f)
            return PORT_DBG_SKY_VOLCANO;
        if (lum < 0.52f)
            return PORT_DBG_SKY_SUNSET;
        return PORT_DBG_SKY_DESERT;
    }
    if (sat < 0.10f && lum > 0.68f && amb_lum > 0.60f)
        return PORT_DBG_SKY_ARCTIC;
    if (ref_r > ref_g + 0.10f && ref_b > ref_g + 0.10f)
        return PORT_DBG_SKY_ZI_TWILIGHT;
    return PORT_DBG_SKY_CLEAR_DAY;
}

typedef struct SkyPresetParams {
    float zenith[3];
    float horizon[3];
    float ground[3];
    float sun_col[3];
    float cloud_col[3];
    float sun_elev;
    float sun_intensity;
    float cloud_coverage;
    float cloud_scale;
    float star_strength;
} SkyPresetParams;

static const SkyPresetParams g_sky_presets[PORT_DBG_SKY_PRESET_COUNT] = {
    /* 0: placeholder (AUTO resolves to 1..9) */
    {{0.03f, 0.21f, 0.82f}, {0.72f, 0.88f, 0.99f}, {0.52f, 0.60f, 0.68f},
     {1.00f, 0.97f, 0.88f}, {1.00f, 1.00f, 1.00f}, 38.0f, 1.05f, 0.54f, 1.0f, 0.0f},
    /* 1: Clear Day (vivid cobalt blue sky + big sweeping feathery clouds) */
    {{0.03f, 0.21f, 0.82f}, {0.72f, 0.88f, 0.99f}, {0.54f, 0.62f, 0.70f},
     {1.00f, 0.97f, 0.88f}, {1.00f, 1.00f, 1.00f}, 40.0f, 1.05f, 0.54f, 1.0f, 0.0f},
    /* 2: Golden Sunset */
    {{0.25f, 0.13f, 0.23f}, {1.00f, 0.54f, 0.31f}, {0.36f, 0.24f, 0.20f},
     {1.00f, 0.82f, 0.57f}, {1.00f, 0.86f, 0.74f}, 12.0f, 1.25f, 0.52f, 1.05f, 0.0f},
    /* 3: Starry Night */
    {{0.010f, 0.022f, 0.078f}, {0.055f, 0.092f, 0.180f}, {0.025f, 0.035f, 0.055f},
     {0.80f, 0.88f, 1.00f}, {0.22f, 0.28f, 0.42f}, 30.0f, 0.65f, 0.30f, 0.95f, 0.95f},
    /* 4: Desert Mirage (deep azure overhead + warm sunlit horizon) */
    {{0.07f, 0.30f, 0.78f}, {0.88f, 0.82f, 0.70f}, {0.62f, 0.54f, 0.42f},
     {1.00f, 0.94f, 0.78f}, {1.00f, 0.96f, 0.88f}, 46.0f, 1.15f, 0.34f, 1.1f, 0.0f},
    /* 5: Volcanic Storm */
    {{0.10f, 0.045f, 0.060f}, {0.62f, 0.22f, 0.10f}, {0.24f, 0.10f, 0.07f},
     {1.00f, 0.46f, 0.18f}, {0.72f, 0.36f, 0.26f}, 15.0f, 1.05f, 0.74f, 1.15f, 0.0f},
    /* 6: Arctic Overcast */
    {{0.24f, 0.40f, 0.64f}, {0.82f, 0.88f, 0.94f}, {0.64f, 0.70f, 0.76f},
     {0.94f, 0.97f, 1.00f}, {0.96f, 0.98f, 1.00f}, 26.0f, 0.80f, 0.66f, 0.95f, 0.0f},
    /* 7: Planet Zi Twilight */
     {{0.06f, 0.09f, 0.30f}, {0.66f, 0.38f, 0.58f}, {0.22f, 0.16f, 0.26f},
      {1.00f, 0.76f, 0.58f}, {0.92f, 0.70f, 0.82f}, 16.0f, 1.05f, 0.48f, 1.0f, 0.48f},
    /* 8: Rain Overcast (low grey deck, weak diffuse sun) */
    {{0.34f, 0.38f, 0.44f}, {0.60f, 0.64f, 0.69f}, {0.36f, 0.39f, 0.42f},
     {0.78f, 0.81f, 0.86f}, {0.66f, 0.69f, 0.74f}, 38.0f, 0.55f, 0.92f, 1.05f, 0.0f},
    /* 9: Desert Dusk (hazy amber dusk, low sun) */
    {{0.46f, 0.34f, 0.17f}, {0.92f, 0.74f, 0.38f}, {0.55f, 0.43f, 0.25f},
     {1.00f, 0.74f, 0.40f}, {0.98f, 0.80f, 0.54f}, 24.0f, 1.15f, 0.28f, 1.1f, 0.0f}
};

static void sky_storm_gray(int preset, float out[3])
{
    const SkyPresetParams *p = &g_sky_presets[
        (preset > 0 && preset < PORT_DBG_SKY_PRESET_COUNT) ? preset : PORT_DBG_SKY_CLEAR_DAY];
    float hlum = 0.299f * p->horizon[0] + 0.587f * p->horizon[1] + 0.114f * p->horizon[2];
    float scale = hlum / 0.85f;
    if (scale < 0.12f) scale = 0.12f;
    if (scale > 1.0f) scale = 1.0f;
    out[0] = 0.28f * scale;
    out[1] = 0.32f * scale;
    out[2] = 0.37f * scale;
}

/* The shadow camera and key light follow the sun or the large moon. */
static void sky_world_sun(const PortDbgSkyConfig *cfg, int preset, int zi_mode, float dir[3])
{
    float elevation = zi_mode == 2 ? 14.0f : g_sky_presets[preset].sun_elev;
    float azimuth = (float)((nowStage * 47 + 125) % 360);
    /* B032/B017/B010/B007 share a steep basin. Clear its rim with the
       same direction for the lunar disc, terrain shadows and model light. */
    if (PORT_IS_VS3 && !PORT_IS_BL_CAMPAIGN && nowStage == 24 &&
        preset == PORT_DBG_SKY_NIGHT && cfg->preset == PORT_DBG_SKY_AUTO) {
        elevation = 42.0f;
        azimuth = 125.0f;
    }
    float el = (cfg->custom_sun ? cfg->sun_elev_deg : elevation) * (3.14159265f / 180.0f);
    float az = (cfg->custom_sun ? cfg->sun_azim_deg : azimuth) * (3.14159265f / 180.0f);
    float ce = cosf(el);
    dir[0] = sinf(az) * ce;
    dir[1] = sinf(el);
    dir[2] = cosf(az) * ce;
}

static int zi_arid_stage(int preset)
{
    return preset == PORT_DBG_SKY_DESERT || preset == PORT_DBG_SKY_DESERT_DUSK ||
           (PORT_IS_VS3 && !PORT_IS_BL_CAMPAIGN && (nowStage == 26 || nowStage == 5 || nowStage == 56));
}

// The secondary moon supplies soft fill without another shadow atlas.
static float moon_fill_azimuth(const float key[3])
{
    return atan2f(key[0], key[2]) + 25.0f * (3.14159265f / 180.0f);
}

static inline int sky_zi_mode(int preset, int single_cam, int ending)
{
    /* The title scene shares the battle sky, so the battle-only gates skip it. */
    if (!PORT_IS_VS3 || !port_config_zi_sky())
        return 0;
    if (!ending && !port_menu_scene_active() && (!g_battle_visual_active || !single_cam))
        return 0;
    if (preset == PORT_DBG_SKY_NIGHT)
        return 2;
    return preset == PORT_DBG_SKY_SUNSET || preset == PORT_DBG_SKY_ZI_TWILIGHT ||
           preset == PORT_DBG_SKY_CLEAR_DAY || preset == PORT_DBG_SKY_DESERT ||
           preset == PORT_DBG_SKY_DESERT_DUSK;
}

/* Stages that really are snowfields. Auto-detected "Arctic" (grey fog) is NOT enough. Fill in as confirmed. */
static const int g_snow_stages[] = {-1};

static int stage_has_snow(void)
{
    int i;
    for (i = 0; i < (int)(sizeof g_snow_stages / sizeof g_snow_stages[0]); i++)
        if (g_snow_stages[i] == nowStage)
            return 1;
    return 0;
}

/* Snow on any map only when the user explicitly picked Arctic Overcast (not Auto). */
static int sky_preset_forced_arctic(void)
{
    PortDbgSkyConfig cfg;
    port_dbg_menu_get_sky_config(&cfg);
    return cfg.enabled && cfg.preset == PORT_DBG_SKY_ARCTIC;
}

/* One tick per staff-roll frame, independent of generated presentation frames. */
static struct {
    unsigned tick;
    float daylight, sunset, moon, flash, strike_age, strike_az, strike_seed;
} credits;

void port_ending_weather_end(void)
{
    PortDbgRainFrame dry = {0};
    port_dbg_menu_publish_rain_frame(&dry);
    credits.tick = 0;
    g_frame_sky_storm = 0;
}

static float credits_ramp(float x, float a, float b)
{
    float t = (x - a) / (b - a);
    if (t < 0)
        return 0;
    if (t > 1)
        return 1;
    return t * t * (3 - 2 * t);
}
static float credits_mix(float d, float s, float n)
{
    return credits.daylight * d + credits.sunset * s + credits.moon * n;
}
static void credits_weather(const HSD_CObj *camera, PortDbgSkyConfig *cfg)
{
    const int rain_enabled = port_config_rain_mode() != 2;
    float t = (credits.tick % 2520) / 60.f;
    float elapsed = credits.tick++ / 60.f;
    credits.moon = credits_ramp(t, 21, 26) - credits_ramp(t, 32, 37);
    credits.daylight = 1 - credits_ramp(t, 14, 20) + credits_ramp(t, 37, 42);
    credits.sunset = 1 - credits.moon - credits.daylight;
    float rain_amount = rain_enabled ? credits_ramp(t, 5, 9) - credits_ramp(t, 12, 16) : 0;
    int event = t < 9 ? 0 : t < 12 ? 1 : 2;
    credits.strike_age = t - (event == 0 ? 7.45f : event == 1 ? 9.94f : 13.15f);
    credits.strike_az = (event == 0 ? 130.f : event == 1 ? 138.f : 123.f) * 0.017453293f;
    credits.strike_seed = 12.7f + event * 19.3f + floorf(elapsed / 42.f) * 3.7f;
    credits.flash = rain_amount * (credits_ramp(credits.strike_age, 0, .10f) -
                                   credits_ramp(credits.strike_age, .23f, .59f));
    cfg->preset = credits.moon > .5f       ? PORT_DBG_SKY_NIGHT
                  : credits.daylight > .5f ? PORT_DBG_SKY_CLEAR_DAY
                                           : PORT_DBG_SKY_SUNSET;
    cfg->custom_sun = 1;
    cfg->sun_azim_deg = 142.f + 17.f * cosf(t * 6.2831853f / 42.f);
    cfg->sun_elev_deg =
        credits_mix(26, 6, 11) - 15 * (credits_ramp(t, 21, 23.5f) - credits_ramp(t, 23.5f, 26) +
                                       credits_ramp(t, 32, 34.5f) - credits_ramp(t, 34.5f, 37));
    cfg->cloud_coverage = credits_mix(.33f, .24f, .16f);
    g_frame_sky_storm = rain_enabled ? credits_ramp(t, 3, 8) - credits_ramp(t, 13, 18) : 0;
    PortDbgRainFrame r = {0};
    r.stage_id = -1;
    r.time = elapsed;
    r.intensity = rain_amount;
    r.wetness = rain_enabled ? credits_ramp(t, 5, 10) - credits_ramp(t, 14, 23) : 0;
    r.ground_y = -1.0f;
    for (int i = 0; i < 3; i++) {
        r.forward[i] = -camera->view_mtx[2][i];
        r.up[i] = camera->view_mtx[1][i];
        r.right[i] = camera->view_mtx[0][i];
        for (int k = 0; k < 3; k++)
            r.eye[i] -= camera->view_mtx[k][i] * camera->view_mtx[k][3];
    }
    r.forward[3] = tanf(camera->projection_param.perspective.fov * 3.14159265f / 360.f);
    r.tint[0] = .68f;
    r.tint[1] = .78f;
    r.tint[2] = .94f;
    memcpy(r.view, camera->view_mtx, sizeof r.view);
    GXGetProjectionv(r.projection);
    GXGetViewportv(r.viewport);
    port_dbg_menu_publish_rain_frame(&r);
}

static int publish_camera_sky(void *cam, int single_cam, const HSD_CObj *ending_camera);

int port_dbg_menu_sky_begin_camera(void *cam, int single_cam)
{
    unsigned long fi;
    menu_scene_sky_configure();

#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    /* Publish independently of sky enablement: rainy maps include stage 16. */
    {
        PortDbgRainFrame rain;
        float rf[3], rr[3], ru[3], eye[3], view[3][4], projection[7], viewport[6], rfov, target_y;
        unsigned char *rp = (unsigned char *)&rain;
        for (fi = 0; fi < sizeof(rain); fi++) rp[fi] = 0;
        g_published_rain_intensity = 0.0f;
        if ((g_battle_visual_active || port_menu_scene_active()) &&
            (single_cam || port_menu_scene_active()) &&
            camera_rt_read_basis(cam, rf, rr, ru, &rfov) && camera_rt_read_eye(cam, eye) &&
            camera_rt_read_target_y(cam, &target_y) && camera_rt_read_view(cam, view)) {
            camera_rt_read_gx_projection(cam, projection, viewport);
            const int menu = port_menu_scene_active();
            const int preview_rain = menu && port_config_rain_mode() == 1 && port_menu_preview_rain();
            float intensity = menu ? (preview_rain ? 0.75f : 0.0f) :
                (port_config_rain_mode() == 1 ? port_weather_rain_intensity() : 0.0f);
            rain.stage_id = nowStage;
            /* Both BL routes open on the rain-soaked city streets. */
            rain.ground_roughness_boost = nowStage == 16 && port_bl_opening_mission() ? 1.0f : 0.0f;
            float override = port_dbg_menu_get_rain_override();
            if ((menu && !preview_rain) || port_config_rain_mode() == 2) {
                intensity = 0.0f;
                g_surface_wetness = 0.0f;
            }
            else if (override >= 0.0f) intensity = override;
            float snow = 0.0f;
            {
                float snow_override = port_dbg_menu_get_snow_override();
                if (port_menu_scene_active() || port_config_rain_mode() == 2)
                    snow = 0.0f;
                else if (snow_override >= 0.0f)
                    snow = snow_override;
                else if (port_dbg_menu_sky_enabled() && (stage_has_snow() || sky_preset_forced_arctic())) {
                    /* Arctic maps: base snowfall; a weather storm falls as heavier snow, not rain. */
                    snow = intensity > 0.55f ? intensity : 0.55f;
                    if (override < 0.0f)
                        intensity = 0.0f;
                }
            }
            g_published_snow_intensity = snow;
            g_published_rain_intensity = intensity;
            if (preview_rain || (override >= 0.0f && port_config_rain_mode() != 2))
                g_surface_wetness = intensity;
            else {
                float target = intensity;
                float blend = 1.0f - expf(-1.0f / (target > g_surface_wetness ? 8.0f : 45.0f) / 60.0f);
                g_surface_wetness += (target - g_surface_wetness) * blend;
            }
            if (g_surface_wetness < 0.0001f) g_surface_wetness = 0.0f;
            update_rain_motion(&rain, PORT_IS_VS3 && intensity >= 0.01f &&
                               !port_dbg_menu_is_freecam_active() ? cam : 0);
            if (!g_debug_paused) g_rain_frame_time += 1.0f / 60.0f;
            rain.intensity = intensity;
            rain.snow = snow;
            rain.wetness = g_surface_wetness;
            rain.time = g_rain_frame_time;
            rain.eye[0] = eye[0]; rain.eye[1] = eye[1]; rain.eye[2] = eye[2];
            rain.forward[0] = rf[0]; rain.forward[1] = rf[1]; rain.forward[2] = rf[2];
            rain.right[0] = rr[0]; rain.right[1] = rr[1]; rain.right[2] = rr[2];
            rain.up[0] = ru[0]; rain.up[1] = ru[1]; rain.up[2] = ru[2];
            rain.forward[3] = tanf(rfov * (3.14159265f / 360.0f));
            rain.tint[0] = 0.68f; rain.tint[1] = 0.75f; rain.tint[2] = 0.82f;
            rain.ground_y = target_y;
            memcpy(rain.view, view, sizeof view);
            memcpy(rain.projection, projection, sizeof projection);
            memcpy(rain.viewport, viewport, sizeof viewport);
        }
        port_dbg_menu_publish_rain_frame(&rain);
    }
#endif

    return publish_camera_sky(cam, single_cam, 0);
}

static int publish_camera_sky(void *cam, int single_cam, const HSD_CObj *ending_camera)
{
    PortDbgSkyConfig cfg;
    PortDbgSkyFrame frame = {0};
    float fwd[3] = {0}, right[3] = {0}, up[3] = {0};
    float fov_deg = 60.0f;
    float tan_half_fov = 0.577350269f;
    float fog_rgb[3] = {0.6f, 0.75f, 0.9f};
    float amb_rgb[3] = {0.5f, 0.5f, 0.5f};
    int has_fog = 0;
    int preset;
    const SkyPresetParams *p;
    if ((!ending_camera && !g_battle_visual_active && !port_menu_scene_active()) ||
        (!single_cam && !port_menu_scene_active()) ||
        !port_dbg_menu_sky_enabled()) {
        port_dbg_menu_publish_sky_frame(&frame);
        return 0;
    }

    port_dbg_menu_get_sky_config(&cfg);
    if (port_menu_scene_active()) {
        /* GOAL A: sunset framing, but clouds and Zi sky shared with battle. */
        cfg.preset = PORT_DBG_SKY_SUNSET;
        cfg.custom_sun = 1;
        cfg.sun_elev_deg = g_menu_scene_sun_elevation;
        cfg.sun_azim_deg = g_menu_scene_sun_azimuth + g_menu_scene_sun_offset;
        cfg.sync_lighting = 1;
        cfg.cloud_coverage = -1.0f;
        cfg.dynamic_weather = 0;
    }
    int camera_ok;
    if (ending_camera) {
        /* The ending archive owns its camera. The arena has already been purged. */
        for (int i = 0; i < 3; ++i) {
            right[i] = ending_camera->view_mtx[0][i];
            up[i] = ending_camera->view_mtx[1][i];
            fwd[i] = -ending_camera->view_mtx[2][i];
        }
        fov_deg = ending_camera->projection_param.perspective.fov;
        camera_ok = ending_camera->projection_type == PROJ_PERSPECTIVE;
        if (camera_ok && cfg.enabled)
            credits_weather(ending_camera, &cfg);
    } else {
        g_frame_sky_storm = sky_storm_for_frame(&cfg);
        camera_ok = camera_rt_read_basis(cam, fwd, right, up, &fov_deg);
    }
    if (camera_ok)
        tan_half_fov = tanf(fov_deg * (3.14159265f / 360.0f));
    const int family = ending_camera ? SKY_UNKNOWN : stage_sky_family(nowStage, cfg.preset);
    if (!cfg.enabled || !camera_ok || family == SKY_NATIVE) {
        port_dbg_menu_publish_sky_frame(&frame);
        return 0;
    }

    if (!g_debug_paused)
        g_sky_time += (1.0f / 60.0f);

    /* Extract SkyAmbient & fogG (use saved originals if sky lighting already overrode them) */
    {
        s32 amb_src = g_light_overridden ? g_saved_sky_ambient : SkyAmbient;
        const unsigned char *ab = (const unsigned char *)&amb_src;
        amb_rgb[0] = (float)ab[0] / 255.0f;
        amb_rgb[1] = (float)ab[1] / 255.0f;
        amb_rgb[2] = (float)ab[2] / 255.0f;
    }
    if (g_light_overridden) {
        if (g_saved_has_fog) {
            fog_rgb[0] = (float)g_saved_fog_rgba[0] / 255.0f;
            fog_rgb[1] = (float)g_saved_fog_rgba[1] / 255.0f;
            fog_rgb[2] = (float)g_saved_fog_rgba[2] / 255.0f;
            has_fog = 1;
        }
    } else if (fogG != 0) {
        fog_rgb[0] = (float)fogG->color.r / 255.0f;
        fog_rgb[1] = (float)fogG->color.g / 255.0f;
        fog_rgb[2] = (float)fogG->color.b / 255.0f;
        has_fog = 1;
    }

    preset = cfg.preset;
    if (preset <= PORT_DBG_SKY_AUTO || preset >= PORT_DBG_SKY_PRESET_COUNT)
        preset = detect_map_sky_preset(fog_rgb, amb_rgb, has_fog);
    p = &g_sky_presets[preset];

    const int zi_mode = sky_zi_mode(preset, single_cam, ending_camera != 0);
    const int zi_day = zi_mode == 1 && (preset == PORT_DBG_SKY_CLEAR_DAY || preset == PORT_DBG_SKY_DESERT);
    const StageSky *map = family > SKY_NATIVE ? &stage_skies[family] : 0;
    const int arid = zi_arid_stage(preset);
    if (!map && zi_day)
        map = &stage_skies[arid ? SKY_DUNES : SKY_BLUE];

    frame.active = 1;
    frame.paint_light_strength = cfg.sync_lighting ? cfg.light_strength : 0.0f;
    frame.resolved_preset = preset;
    frame.stage_id = ending_camera ? -1 : nowStage;

    frame.ubo.cam_fwd[0] = fwd[0];
    frame.ubo.cam_fwd[1] = fwd[1];
    frame.ubo.cam_fwd[2] = fwd[2];
    frame.ubo.cam_fwd[3] = tan_half_fov;

    frame.ubo.cam_right[0] = right[0];
    frame.ubo.cam_right[1] = right[1];
    frame.ubo.cam_right[2] = right[2];
    frame.ubo.cam_right[3] = 4.0f / 3.0f; /* multiplied by gfx.c widen on render thread */

    frame.ubo.cam_up[0] = up[0];
    frame.ubo.cam_up[1] = up[1];
    frame.ubo.cam_up[2] = up[2];
    frame.ubo.cam_up[3] = g_sky_time + g_cloud_seed; /* GOAL B: seeded cloud drift phase */

    sky_world_sun(&cfg, preset, zi_mode, frame.ubo.sun_dir);
    frame.ubo.sun_dir[3] = p->sun_intensity;
    if (ending_camera && preset == PORT_DBG_SKY_SUNSET)
        frame.ubo.sun_dir[3] *= 0.65f;

    g_last_sun_dir[0] = frame.ubo.sun_dir[0];
    g_last_sun_dir[1] = frame.ubo.sun_dir[1];
    g_last_sun_dir[2] = frame.ubo.sun_dir[2];
    g_last_resolved_preset = preset;

    /* Apply the authored palette before weather. Keep the map fog separate
       from the cloud colour so it only softens the distant horizon. */
    float harm = has_fog && cfg.preset == PORT_DBG_SKY_AUTO ? 0.10f : 0.0f;
    for (int c = 0; c < 3; ++c) {
        float horizon = map ? map->horizon[c] : p->horizon[c];
        frame.ubo.zenith_col[c] = map ? map->zenith[c] : p->zenith[c];
        frame.ubo.horizon_col[c] = horizon + (fog_rgb[c] - horizon) * harm;
        frame.ubo.ground_col[c] = has_fog ? fog_rgb[c] : p->ground[c];
        frame.ubo.sun_col[c] = p->sun_col[c];
        frame.ubo.cloud_col[c] = map ? map->cloud[c] : p->cloud_col[c];
        frame.ubo.fog_tint[c] = map || !has_fog ? frame.ubo.horizon_col[c] : fog_rgb[c];
    }
    frame.ubo.zenith_col[3] = cfg.cloud_coverage >= 0.0f ? cfg.cloud_coverage :
                              map ? map->coverage : p->cloud_coverage;
    {
        float storm = g_frame_sky_storm;
        float gray[3];
        int c;
        sky_storm_gray(preset, gray);
        frame.ubo.zenith_col[3] += (1.0f - frame.ubo.zenith_col[3]) * storm;
        frame.ubo.sun_dir[3] *= 1.0f - 0.82f * storm;
        for (c = 0; c < 3; c++) {
            frame.ubo.zenith_col[c] += (gray[c] - frame.ubo.zenith_col[c]) * storm * 0.85f;
            frame.ubo.horizon_col[c] += (gray[c] - frame.ubo.horizon_col[c]) * storm * 0.65f;
            frame.ubo.cloud_col[c] *= 1.0f - 0.52f * storm;
        }
    }
    frame.ubo.horizon_col[3] = cfg.cloud_speed;
    frame.ubo.ground_col[3] = cfg.haze_strength;
    frame.ubo.sun_col[3] = (cfg.star_strength >= 0.0f) ? cfg.star_strength : p->star_strength;
    frame.ubo.sun_col[3] *= 1.0f - 0.85f * g_frame_sky_storm;
    frame.ubo.cloud_col[3] = p->cloud_scale;
    frame.ubo.fog_tint[3] = has_fog ? cfg.fog_blend : (cfg.fog_blend * 0.35f);

    {
        frame.ubo.zi[0] = preset == PORT_DBG_SKY_SUNSET ? 1.0f - g_frame_sky_storm : 0.0f;
        frame.ubo.zi[1] = zi_day ? (arid ? 1.0f : 0.35f) : 0.0f;
        frame.ubo.zi[2] = zi_mode == 2 ? moon_fill_azimuth(frame.ubo.sun_dir) : 0.0f;
        frame.ubo.zi[3] = (float)zi_mode;
        if (zi_day) {
            /* Yellow-white daylight, slightly warmer through desert dust. */
            frame.ubo.sun_col[0] = 1.0f;
            frame.ubo.sun_col[1] = arid ? 0.92f : 0.97f;
            frame.ubo.sun_col[2] = arid ? 0.78f : 0.89f;
        } else if (family == SKY_DUSK) {
            frame.ubo.sun_col[1] = 0.88f;
            frame.ubo.sun_col[2] = 0.82f;
        } else if (zi_mode == 2) {
            frame.ubo.sun_col[0] = 0.72f;
            frame.ubo.sun_col[1] = 0.43f;
            frame.ubo.sun_col[2] = 0.38f;
        } else if (preset == PORT_DBG_SKY_ZI_TWILIGHT && zi_mode == 1) {
            frame.ubo.sun_col[0] = 1.00f;
            frame.ubo.sun_col[1] = 0.94f;
            frame.ubo.sun_col[2] = 0.90f;
        }
    }

    if (ending_camera) {
        PortDbgSkyUBO *u = &frame.ubo;
        float storm = g_frame_sky_storm;
        u->zenith_col[3] = cfg.cloud_coverage + (0.73f - cfg.cloud_coverage) * storm;
        for (int c = 0; c < 3; c++) {
#define CLOCK_COLOR(field)                                                                                   \
    credits_mix(g_sky_presets[1].field[c], g_sky_presets[2].field[c], g_sky_presets[3].field[c])
            u->zenith_col[c] = CLOCK_COLOR(zenith) * (1 - storm) + (.26f + .05f * c) * storm;
            u->horizon_col[c] = CLOCK_COLOR(horizon) * (1 - storm) + (.47f + .05f * c) * storm;
            u->cloud_col[c] = CLOCK_COLOR(cloud_col) * (1 - storm) + (.46f + .04f * c) * storm;
            u->sun_col[c] = CLOCK_COLOR(sun_col);
            u->fog_tint[c] = u->ground_col[c] = u->horizon_col[c];
#undef CLOCK_COLOR
        }
        u->lightning[0] = credits.flash;
        u->lightning[1] = credits.strike_az;
        u->lightning[2] = credits_ramp(credits.strike_age, .04f, .17f);
        u->lightning[3] = credits.strike_seed;
        u->sun_col[3] = credits.moon;
        u->sun_dir[3] =
            credits_mix(.85f, .65f, .12f) * (1 - .72f * storm) * credits_ramp(cfg.sun_elev_deg, -4, 4);
        u->zi[0] = credits.sunset * (1 - storm);
        u->zi[1] = u->zi[3] == 2.f ? (2.f * credits.moon - 2.f) : credits.daylight * .35f;
        u->cloud_col[3] = 1.f;
        u->fog_tint[3] = .08f;
    }
    port_dbg_menu_publish_sky_frame(&frame);
    return 1;
}

static u8 clamp_u8f(float v)
{
    if (v <= 0.0f) return 0;
    if (v >= 255.0f) return 255;
    return (u8)(v + 0.5f);
}

void restore_sky_lighting(void)
{
    int i;
    if (!g_light_overridden)
        return;
    for (i = 0; i < g_saved_light_count; i++) {
        HSD_LObj *l = g_saved_lights[i].lobj;
        if (!l)
            continue;
        l->color = g_saved_lights[i].color;
        if (g_saved_lights[i].has_pos && l->position != 0)
            HSD_LObjSetPosition(l, &g_saved_lights[i].pos);
        l->flags |= (LOBJ_DIFF_DIRTY | LOBJ_SPEC_DIRTY);
    }
    SkyAmbient = g_saved_sky_ambient;
    g_zoid_ambient_gain = 1.0f;
    grd_rt_apply_ambient();
    ZoidAmbientSetSkyAll();
    if (g_saved_has_fog && fogG != 0) {
        fogG->color.r = g_saved_fog_rgba[0];
        fogG->color.g = g_saved_fog_rgba[1];
        fogG->color.b = g_saved_fog_rgba[2];
        fogG->color.a = g_saved_fog_rgba[3];
    }
    g_light_overridden = 0;
    g_saved_light_count = 0;
    g_saved_has_fog = 0;
}

typedef struct SkyLightPalette {
    float key_rgb[3];   /* primary directional sun/moon light color */
    float fill_rgb[3];  /* secondary fill light tint */
    float amb_rgb[3];   /* SkyAmbient & LOBJ_AMBIENT color */
    float fog_rgb[3];   /* map distance fog color when synced */
} SkyLightPalette;

static const SkyLightPalette g_sky_light_palettes[PORT_DBG_SKY_PRESET_COUNT] = {
    /* 0: placeholder */
    {{1.00f, 0.96f, 0.88f}, {0.42f, 0.52f, 0.68f}, {0.42f, 0.46f, 0.54f}, {0.72f, 0.84f, 0.94f}},
    /* 1: Clear Day */
    {{1.00f, 0.96f, 0.88f}, {0.40f, 0.52f, 0.72f}, {0.42f, 0.47f, 0.56f}, {0.72f, 0.85f, 0.95f}},
    /* 2: Golden Sunset */
    {{1.00f, 0.61f, 0.30f}, {0.53f, 0.40f, 0.51f}, {0.36f, 0.25f, 0.28f}, {0.86f, 0.50f, 0.30f}},
    /* 3: Starry Night */
    {{0.42f, 0.52f, 0.78f}, {0.14f, 0.19f, 0.32f}, {0.15f, 0.19f, 0.30f}, {0.07f, 0.10f, 0.19f}},
    /* 4: Desert Mirage */
    {{1.00f, 0.90f, 0.70f}, {0.52f, 0.46f, 0.38f}, {0.48f, 0.42f, 0.34f}, {0.86f, 0.78f, 0.64f}},
    /* 5: Volcanic Storm */
    {{1.00f, 0.42f, 0.18f}, {0.42f, 0.16f, 0.14f}, {0.32f, 0.15f, 0.13f}, {0.54f, 0.21f, 0.12f}},
    /* 6: Arctic Overcast */
    {{0.78f, 0.84f, 0.92f}, {0.55f, 0.62f, 0.70f}, {0.52f, 0.57f, 0.64f}, {0.80f, 0.85f, 0.90f}},
    /* 7: Planet Zi Twilight */
     {{0.92f, 0.64f, 0.58f}, {0.36f, 0.26f, 0.50f}, {0.28f, 0.22f, 0.36f}, {0.58f, 0.36f, 0.52f}},
    /* 8: Rain Overcast */
    {{0.66f, 0.70f, 0.76f}, {0.44f, 0.48f, 0.54f}, {0.46f, 0.50f, 0.56f}, {0.56f, 0.60f, 0.65f}},
    /* 9: Desert Dusk */
    {{1.00f, 0.76f, 0.46f}, {0.50f, 0.40f, 0.30f}, {0.46f, 0.38f, 0.27f}, {0.80f, 0.64f, 0.36f}}
};

/* Only touch lights owned by ending.dat. Battle lighting also updates
   stage and garage state, which must stay independent of the credits. */
int port_ending_sky(const HSD_CObj *camera, HSD_LObj *lights)
{
    if (!publish_camera_sky(0, 1, camera))
        return 0;
    PortDbgSkyConfig cfg;
    port_dbg_menu_get_sky_config(&cfg);
    if (!cfg.sync_lighting)
        return 1;

    SkyLightPalette blend;
    for (int c = 0; c < 3; c++) {
#define CLOCK_LIGHT(field)                                                                                   \
    credits_mix(g_sky_light_palettes[1].field[c], g_sky_light_palettes[2].field[c],                          \
                g_sky_light_palettes[3].field[c])
        blend.key_rgb[c] = CLOCK_LIGHT(key_rgb) * (1 - .32f * g_frame_sky_storm);
        blend.amb_rgb[c] = CLOCK_LIGHT(amb_rgb) * (1.3f + .16f * g_frame_sky_storm);
        blend.fill_rgb[c] =
            CLOCK_LIGHT(fill_rgb) * (1.25f + .10f * g_frame_sky_storm + credits.flash * (.25f + .16f * c));
        blend.fog_rgb[c] = CLOCK_LIGHT(fog_rgb);
#undef CLOCK_LIGHT
    }
    const SkyLightPalette *palette = &blend;
    int key = 1;
    for (HSD_LObj *l = lights; l; l = l->next) {
        int ambient = (l->flags & LOBJ_TYPE_MASK) == LOBJ_AMBIENT;
        const float *rgb = ambient ? palette->amb_rgb : key ? palette->key_rgb : palette->fill_rgb;
        float gain = 255.f * cfg.light_strength;
        /* Backlit armour needs extra fill on the camera side. */
        if (ambient || !key) gain *= 1.f + .3f * credits.sunset;
        l->color.r = clamp_u8f(rgb[0] * gain);
        l->color.g = clamp_u8f(rgb[1] * gain);
        l->color.b = clamp_u8f(rgb[2] * gain);
        if (!ambient && key) {
            Vec3 pos = {1000.f * g_last_sun_dir[0], 1000.f * g_last_sun_dir[1], 1000.f * g_last_sun_dir[2]};
            if (l->position) HSD_LObjSetPosition(l, &pos);
            key = 0;
        }
        l->flags |= LOBJ_DIFF_DIRTY | LOBJ_SPEC_DIRTY;
    }
    return 1;
}

void port_dbg_menu_apply_sky_lighting(void *lobj_head)
{
    PortDbgSkyConfig cfg;
    HSD_LObj *l;
    int preset;
    const SkyLightPalette *pal;
    float mult;
    float storm;
    float sdir[3];
    int key_done = 0;
    s32 packed_amb = 0;
    unsigned char *ab = (unsigned char *)&packed_amb;

    if ((!g_battle_visual_active && !port_menu_scene_active()) || !lobj_head) {
        if (g_light_overridden)
            restore_sky_lighting();
        return;
    }

    menu_scene_sky_configure();
    port_dbg_menu_get_sky_config(&cfg);
    if (port_menu_scene_active()) {
        /* GOAL A: sunset framing, but clouds and Zi sky shared with battle. */
        cfg.preset = PORT_DBG_SKY_SUNSET;
        cfg.custom_sun = 1;
        cfg.sun_elev_deg = g_menu_scene_sun_elevation;
        cfg.sun_azim_deg = g_menu_scene_sun_azimuth + g_menu_scene_sun_offset;
        cfg.sync_lighting = 1;
        cfg.light_strength = 1.12f;
        cfg.dynamic_weather = 0;
    }
    if (!cfg.enabled || !cfg.sync_lighting || stage_sky_family(nowStage, cfg.preset) == SKY_NATIVE) {
        if (g_light_overridden)
            restore_sky_lighting();
        return;
    }

    if (!g_light_overridden) {
        g_saved_light_count = 0;
        for (l = (HSD_LObj *)lobj_head; l != 0 && g_saved_light_count < DBG_MAX_SAVED_LIGHTS; l = l->next) {
            SavedLightState *sv = &g_saved_lights[g_saved_light_count++];
            sv->moon_fill = 0;
            sv->lobj = l;
            sv->color = l->color;
            sv->has_pos = (l->position != 0 && HSD_LObjGetPosition(l, &sv->pos) != 0) ? 1 : 0;
        }
        g_saved_sky_ambient = SkyAmbient;
        g_last_applied_ambient = SkyAmbient;
        if (fogG != 0) {
            g_saved_fog_rgba[0] = fogG->color.r;
            g_saved_fog_rgba[1] = fogG->color.g;
            g_saved_fog_rgba[2] = fogG->color.b;
            g_saved_fog_rgba[3] = fogG->color.a;
            g_saved_has_fog = 1;
        } else {
            g_saved_has_fog = 0;
        }
        g_light_overridden = 1;
    }

    /* Resolve preset using the ORIGINAL saved fog/ambient so modifying fogG doesn't feedback-loop AUTO! */
    preset = cfg.preset;
    if (preset <= PORT_DBG_SKY_AUTO || preset >= PORT_DBG_SKY_PRESET_COUNT) {
        float ofog[3] = {g_saved_fog_rgba[0] / 255.0f, g_saved_fog_rgba[1] / 255.0f, g_saved_fog_rgba[2] / 255.0f};
        const unsigned char *oab = (const unsigned char *)&g_saved_sky_ambient;
        float oamb[3] = {oab[0] / 255.0f, oab[1] / 255.0f, oab[2] / 255.0f};
        preset = detect_map_sky_preset(ofog, oamb, g_saved_has_fog);
    }
    if (preset <= 0 || preset >= PORT_DBG_SKY_PRESET_COUNT)
        preset = PORT_DBG_SKY_CLEAR_DAY;
    g_last_resolved_preset = preset;
    pal = &g_sky_light_palettes[preset];
    extern s32 sCamNN;
    const int zi_mode = sky_zi_mode(preset, sCamNN == 1, 0);
    const int sand = zi_mode == 1 && zi_arid_stage(preset) &&
                     (preset == PORT_DBG_SKY_CLEAR_DAY || preset == PORT_DBG_SKY_DESERT);
    /* Sand already has a warm albedo. Use a mild ochre tint. */
    static const SkyLightPalette ochre = {
        {0.895f,0.76f,0.57f}, {0.435f,0.365f,0.30f}, {0.395f,0.335f,0.27f}, {0.725f,0.55f,0.38f}};
    /* Ae casts warm shadows with blue fill from Se. Keep ambient cool. */
    static const SkyLightPalette moonlight = {
        {0.81f,0.52f,0.46f}, {0.11f,0.23f,0.49f}, {0.16f,0.19f,0.29f}, {0.07f,0.10f,0.19f}};
    if (sand) pal = &ochre;
    if (zi_mode == 2) pal = &moonlight;
    storm = g_frame_sky_storm;

    mult = cfg.light_strength;
    if (mult < 0.25f) mult = 0.25f;
    if (mult > 1.8f) mult = 1.8f;
    mult *= 1.0f - 0.48f * storm;

    sky_world_sun(&cfg, preset, zi_mode, sdir);
    g_last_sun_dir[0] = sdir[0];
    g_last_sun_dir[1] = sdir[1];
    g_last_sun_dir[2] = sdir[2];

    /* Do not raise the key light independently of the visible solar disc. */
    {
        Vec3 lpos;
        /* Sky fill is independent of map ambient and the visor light level. */
        const float sky_fill = g_battle_visual_active && preset == PORT_DBG_SKY_SUNSET ? 1.0f : 0.0f;
        lpos.x = sdir[0] * 1000.0f;
        lpos.y = sdir[1] * 1000.0f;
        lpos.z = sdir[2] * 1000.0f;

        int index = 0;
        for (l = (HSD_LObj *)lobj_head; l != 0; l = l->next, ++index) {
            u16 ltype = (u16)(l->flags & LOBJ_TYPE_MASK);
            if (ltype == LOBJ_AMBIENT) {
                l->color.r = clamp_u8f((pal->amb_rgb[0] + 0.11f * sky_fill) * 255.0f * mult);
                l->color.g = clamp_u8f((pal->amb_rgb[1] + 0.10f * sky_fill) * 255.0f * mult);
                l->color.b = clamp_u8f((pal->amb_rgb[2] + 0.17f * sky_fill) * 255.0f * mult);
                l->flags |= LOBJ_DIFF_DIRTY;
            } else if (!key_done) {
                const float *key = pal->key_rgb;
                float zi_key[3];
                if (zi_mode == 1 && !sand) {
                    const float f[3] = {1.0f, 0.91f, 0.81f};
                    float Y = 0.299f*key[0] + 0.587f*key[1] + 0.114f*key[2];
                    float norm = Y / (0.299f*f[0] + 0.587f*f[1] + 0.114f*f[2]);
                    for (int c = 0; c < 3; ++c)
                        zi_key[c] = key[c]*0.55f + f[c]*norm*0.45f;
                    key = zi_key;
                }
                l->color.r = clamp_u8f(key[0] * 255.0f * mult);
                l->color.g = clamp_u8f(key[1] * 255.0f * mult);
                l->color.b = clamp_u8f(key[2] * 255.0f * mult);
                if (l->position != 0)
                    HSD_LObjSetPosition(l, &lpos);
                l->flags |= (LOBJ_DIFF_DIRTY | LOBJ_SPEC_DIRTY);
                key_done = 1;
            } else {
                SavedLightState *sv = index < g_saved_light_count ? &g_saved_lights[index] : 0;
                if (sv && sv->lobj == l && sv->has_pos && l->position) {
                    if (zi_mode == 2) {
                        float az = moon_fill_azimuth(sdir);
                        float el = 16.0f * (3.14159265f / 180.0f);
                        Vec3 fill = {1000.f*sinf(az)*cosf(el), 1000.f*sinf(el), 1000.f*cosf(az)*cosf(el)};
                        HSD_LObjSetPosition(l, &fill);
                        sv->moon_fill = 1;
                    } else if (sv->moon_fill) {
                        HSD_LObjSetPosition(l, &sv->pos);
                        sv->moon_fill = 0;
                    }
                }
                l->color.r = clamp_u8f(pal->fill_rgb[0] * 255.0f * mult);
                l->color.g = clamp_u8f(pal->fill_rgb[1] * 255.0f * mult);
                l->color.b = clamp_u8f(pal->fill_rgb[2] * 255.0f * mult);
                l->flags |= (LOBJ_DIFF_DIRTY | LOBJ_SPEC_DIRTY);
            }
        }
    }

    ab[0] = clamp_u8f(pal->amb_rgb[0] * 255.0f * mult);
    ab[1] = clamp_u8f(pal->amb_rgb[1] * 255.0f * mult);
    ab[2] = clamp_u8f(pal->amb_rgb[2] * 255.0f * mult);
    ab[3] = 255;
    /* Keep backlit armour readable. The shared map ambient still drives the
       terrain and visor activation. */
    float zoid_gain = 1.0f;
    if (g_battle_visual_active) {
        if (preset == PORT_DBG_SKY_SUNSET || preset == PORT_DBG_SKY_DESERT_DUSK)
            zoid_gain = 1.85f;
        else if (sand || preset == PORT_DBG_SKY_DESERT)
            zoid_gain = 2.1f;
    }
    int refresh_zoids = zoid_gain != g_zoid_ambient_gain;
    g_zoid_ambient_gain = zoid_gain;
    if (packed_amb != g_last_applied_ambient) {
        SkyAmbient = packed_amb;
        grd_rt_apply_ambient();
        g_last_applied_ambient = packed_amb;
        refresh_zoids = 1;
    }
    if (refresh_zoids)
        ZoidAmbientSetSkyAll();

    if (fogG != 0) {
        /* Blend original map fog color toward sky preset fog color (80% sky mood, 20% map identity) */
        float w = (cfg.preset == PORT_DBG_SKY_AUTO) ? 0.55f : 0.85f;
        float or0 = g_saved_has_fog ? (float)g_saved_fog_rgba[0] : 180.0f;
        float og0 = g_saved_has_fog ? (float)g_saved_fog_rgba[1] : 200.0f;
        float ob0 = g_saved_has_fog ? (float)g_saved_fog_rgba[2] : 220.0f;
        float fr = or0 * (1.0f - w) + pal->fog_rgb[0] * 255.0f * w;
        float fg = og0 * (1.0f - w) + pal->fog_rgb[1] * 255.0f * w;
        float fb = ob0 * (1.0f - w) + pal->fog_rgb[2] * 255.0f * w;
        if (storm > 0.0f) {
            float gray[3];
            float blend = 0.55f * storm;
            sky_storm_gray(preset, gray);
            fr += (gray[0] * 255.0f - fr) * blend;
            fg += (gray[1] * 255.0f - fg) * blend;
            fb += (gray[2] * 255.0f - fb) * blend;
        }
        fogG->color.r = clamp_u8f(fr);
        fogG->color.g = clamp_u8f(fg);
        fogG->color.b = clamp_u8f(fb);
    }
}

int port_dbg_menu_get_hd_shadow_params(float sun_dir[3], float *radius, int *intensity, int *include_weapons)
{
    PortDbgSkyConfig cfg;
    float dx, dy, dz, len;
    float dark;
    int inten;

    port_dbg_menu_get_sky_config(&cfg);
    if (cfg.enabled) {
        dx = g_last_sun_dir[0];
        dy = g_last_sun_dir[1];
        dz = g_last_sun_dir[2];
    } else {
        /* Default crisp angled daylight sun when procedural sky is OFF */
        float az = (float)((nowStage * 47 + 125) % 360) * (3.14159265f / 180.0f);
        float el = 42.0f * (3.14159265f / 180.0f);
        dx = sinf(az) * cosf(el);
        dy = sinf(el);
        dz = cosf(az) * cosf(el);
    }

    /* Preserve the actual sky sun elevation; the old independent clamp made
       dusk shadows disagree with both the disc and fog scattering. */
    if (!cfg.enabled && dy < 0.38f)
        dy = 0.38f;
    if (port_menu_scene_active()) {
        float min_elev = 0.0f;
        const char *value = getenv("ZOIDS_SCENE_SHADOW_ELEV");
        if (value && *value) {
            char *end;
            float parsed = strtof(value, &end);
            if (end != value && *end == '\0' && parsed == parsed &&
                parsed != 1.0f / 0.0f && parsed != -1.0f / 0.0f) {
                if (parsed < 0.0f) parsed = 0.0f;
                if (parsed > 89.0f) parsed = 89.0f;
                min_elev = parsed;
            }
        }
        {
            float min_y = sinf(min_elev * (3.14159265f / 180.0f));
            if (min_elev > 0.0f && dy < min_y) {
                float horizontal = sqrtf(dx * dx + dz * dz);
                float target = sqrtf(1.0f - min_y * min_y);
                if (horizontal > 1e-4f) {
                    dx *= target / horizontal;
                    dz *= target / horizontal;
                }
                dy = min_y;
            }
        }
    }
    len = sqrtf(dx * dx + dy * dy + dz * dz);
    if (len < 1e-4f) {
        dx = 0.35f; dy = 0.85f; dz = 0.39f;
    } else {
        dx /= len; dy /= len; dz /= len;
    }
    if (sun_dir) {
        sun_dir[0] = dx;
        sun_dir[1] = dy;
        sun_dir[2] = dz;
    }

    if (radius) {
        float r = cfg.shadow_radius;
        if (r < 18.0f) r = 18.0f;
        if (r > 140.0f) r = 140.0f;
        *radius = r;
    }

    dark = cfg.shadow_darkness;
    if (dark < 0.05f) dark = 0.05f;
    if (dark > 0.92f) dark = 0.92f;
    /* Account for diffuse fill, including light reflected by sunlit sand. */
    if (cfg.enabled && cfg.sync_lighting) {
        dark *= 1.0f - 0.62f * g_frame_sky_storm;
        if (g_last_resolved_preset == PORT_DBG_SKY_NIGHT)
            dark *= 0.65f;
        else if (g_last_resolved_preset == PORT_DBG_SKY_DESERT)
            dark *= 0.68f;
        else if (g_last_resolved_preset == PORT_DBG_SKY_ARCTIC)
            dark *= 0.72f;
        else if (g_last_resolved_preset == PORT_DBG_SKY_OVERCAST)
            dark *= 0.55f;
    }
    inten = (int)(255.0f - dark * 225.0f + 0.5f);
    if (inten < 24) inten = 24;
    if (inten > 245) inten = 245;
    if (intensity)
        *intensity = inten;
    if (include_weapons)
        *include_weapons = cfg.shadow_weapons ? 1 : 0;
    return 1;
}
