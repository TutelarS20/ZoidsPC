/* PC options: zoids_pc.ini next to the executable (or --config FILE), then the command line
   on top. The game's own OPTION menu (sound, rumble, VS rules) stays on the memory card;
    these are the port's settings, loaded at startup and applied live by CONFIG.
    A missing file is written with the
   defaults and a comment per key, so it can be edited by hand.

    [video]
    render_scale = 2        ; 1..8 times the GameCube's 640x480 (decimals too), lines like
                           ; 1080p, or auto (the monitor's height)
   aspect = auto           ; 4:3 (original), 16:9, 16:10, 21:9, W:H, or auto (the monitor's)
   fullscreen = 0
   window_width = 0        ; 0: from the aspect (720 lines high)
   window_height = 0

     frame_interpolation = 0 ; re-renders the whole scene per display refresh; fsr_frame_generation
                             ; is the cheaper option on displays above 60 Hz
    vsync = 1
    max_fps = 0             ; without vsync; 0: the display's refresh rate
    skip_movies = 0
    hd_textures = 1
    texture_pack = textures
    shadow_map_size = 2048  ; CSM atlas size: 1024, 2048 or 4096
    shadow_bias = 1.5
    shadow_slope_bias = 2.0

    [audio]
    mute = 0
    voice_lang = en

    Command line: --config FILE, --game bl|vs3, --scale N, --aspect A, --fullscreen, --windowed,
    --window WxH, --interp, --no-interp, --fsr-fg, --no-fsr-fg, --upscaler off|fsr|xess|dlss|fxaa,
    --upscale-preset custom|native|quality|balanced|performance|ultra, --anisotropy 1|2|4|8|16,
    --vsync, --no-vsync, --mute,
    --skip-movies, --no-hd-textures, --gpu-tl, --no-gpu-tl, --desktop N (Windows virtual desktop, 1-based). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include <SDL3/SDL.h>

#include "config_file.h"
#include "port.h"
#include "port_game.h"
#include "bl_content.h"
#include "mod/mod_loader.h"
#include "mod/mod_api.h"
#include "port_menu_settings.h"
#include "render_options.h"
#include "localization.h"
#include "../include/port_debug_menu_bridge.h"

int port_game = -1; /* which game runs: PORT_GAME_BL / PORT_GAME_VS3 (port_game.h), -1 = not chosen */
int port_bl_available;
int port_campaign = PORT_CAMPAIGN_DEFAULT; /* 0 stock, 1 Battle Legends story on VS III */

const char *port_card_filename(const char *default_name)
{
    if (PORT_IS_BL_CAMPAIGN)
        return "ZOIDSBL3.TEA";
    return default_name;
}

static void set_scale(const char *v)
{
    if (!port_config_parse_scale(v, &g_port.render_scale))
        port_log("config: render_scale %s out of range (1..8, 480p..3840p, auto)\n", v);
}

static char data_dir[PORT_CONFIG_PATH_SIZE], save_dir[1024], texture_pack[1024] = "textures"; /* from the file */
static char vs1_data_dir[PORT_CONFIG_PATH_SIZE];
static const char *base_dir;                 /* the executable's folder, with the separator */
static char mods_dir[PORT_CONFIG_PATH_SIZE];

static int vk_fsr, vk_hidden;
#ifdef __ANDROID__
enum { has_fsr_runtime = 0 };
#else
enum { has_fsr_runtime = 1 };
#endif
static SDL_AtomicInt fsr_preference;
static SDL_AtomicInt active_fsr;
static int renderer_vulkan, vk_validation, vk_clear_only, gpu_tl, voice_jp, post_fx, volumetric_fog;
static int bloom = 1;
static int emissive_glow = 2; /* 0 off, 1 low, 2 medium, 3 high */
static const char *const emissive_glow_keys[] = {"off", "low", "medium", "high"};
static const char *const emissive_glow_names[] = {"OFF", "LOW", "MEDIUM", "HIGH"};
static int light_glare = PORT_LIGHT_GLARE_SOLAR_ANIME;
static const char *const light_glare_keys[] = {"off", "low", "high", "solar_anime"};
static const char *const light_glare_names[] = {"OFF", "LOW", "HIGH", "SOLAR ANIME"};
static int glare_streaks = 4;
static float glare_rotation = 15.0f;
static float glare_intensity = 1.0f;
static int fog_godrays = 1;
static int menu_scene = 1;
static SDL_AtomicInt hud_palette;
static const char *const hud_palette_names[] = {"DEFAULT", "BATTLE LEGENDS"};
static const char *const hud_palette_keys[] = {"default", "battle_legends"};

int port_config_hud_palette(void) { return SDL_GetAtomicInt(&hud_palette); }
static const int shadow_sizes[] = {1024, 2048, 4096};
static const int shadow_modes[] = {PORT_DBG_SHADOW_VANILLA, PORT_DBG_SHADOW_OFF, PORT_DBG_SHADOW_CSM};
static int shadow_map_size = 2048;

static int shadow_choice(const int *values, int count, int value, int dir)
{
    for (int i = 0; i < count; ++i)
        if (values[i] == value) return values[(i + count + dir) % count];
    return values[0];
}
static int csm_stagger = 1;
/* 12 is the temporal default; legacy rendering maps it back to 24. */
static int volfog_steps = 12;
static int volfog_temporal = 1;
static int volfog_divisor = 4;
static int active_volfog_divisor = 4;
static int volfog_temporal_seen;
static int gtao;
static int ssgi, local_lights;
static SDL_AtomicInt live_ssgi, live_local_lights;
static const char *const ssgi_names[] = {"OFF", "ON", "TEMPORAL"};
static int zi_sky = 1;
static int env_cubemap, env_cubemap_size;
static int procedural_sky = 1;
int port_config_procedural_sky(void) { return procedural_sky; }
/* Cloud cache detail profile: 0 low, 1 medium, 2 high (default), 3 ultra. */
static const char *const cloud_quality_keys[] = {"low", "medium", "high", "ultra"};
static const char *const cloud_quality_names[] = {"LOW", "MEDIUM", "HIGH", "ULTRA"};
static int cloud_quality = 2, active_cloud_quality = 2;
int port_config_cloud_quality(void) { return active_cloud_quality; }
static int shadow_mode = -1; /* absent: preserve the debug/scene default */
int port_config_shadow_mode(void) { return shadow_mode; }
static SDL_AtomicInt live_interp, live_post, live_bloom, live_emissive_glow, live_light_glare, live_fog_godrays, live_fog_temporal, live_steps, live_zi_sky;
int port_config_interpolate(void) { return SDL_GetAtomicInt(&live_interp); }
int port_config_garage_fx(void) { return 1; }
int port_config_zi_sky(void) { return SDL_GetAtomicInt(&live_zi_sky); }
#ifdef __ANDROID__
static int android_profile_selected(void);
static SDL_AtomicInt live_android_profile;
int port_config_android_profile(void) { return SDL_GetAtomicInt(&live_android_profile); }
#endif
static void publish_live_options(void)
{
#ifdef __ANDROID__
    SDL_SetAtomicInt(&live_android_profile, android_profile_selected());
#endif
    SDL_SetAtomicInt(&live_interp, g_port.interpolate);
    SDL_SetAtomicInt(&live_zi_sky, zi_sky);
    SDL_SetAtomicInt(&live_post, post_fx);
    SDL_SetAtomicInt(&live_ssgi, ssgi);
    SDL_SetAtomicInt(&live_local_lights, local_lights);
    SDL_SetAtomicInt(&live_bloom, bloom);
    SDL_SetAtomicInt(&live_emissive_glow, emissive_glow);
    SDL_SetAtomicInt(&live_light_glare, light_glare);
    SDL_SetAtomicInt(&live_fog_godrays, fog_godrays);
    SDL_SetAtomicInt(&live_fog_temporal, volfog_temporal);
    SDL_SetAtomicInt(&live_steps, volfog_steps);
}
static float shadow_bias = 1.5f, shadow_slope_bias = 2.0f;
static float csm_distance = 1500.0f, csm_lambda = 0.9f;
int port_config_shadow_map_size(void)
{
    /* Keep a bindable depth target while shadows are off. Preserve the user's
       CSM size so enabling shadows again restores it on the next frame. */
    return shadow_mode == PORT_DBG_SHADOW_OFF ? shadow_sizes[0] : shadow_map_size;
}
float port_config_shadow_bias(void) { return shadow_bias; }
float port_config_shadow_slope_bias(void) { return shadow_slope_bias; }
float port_config_csm_distance(void) { return csm_distance; }
float port_config_csm_lambda(void) { return csm_lambda; }
int port_config_csm_stagger(void) { return csm_stagger; }
int port_config_voice_jp(void) { return port_game == PORT_GAME_BL && voice_jp; }
int port_config_gpu_tl(void) { return gpu_tl; }
int port_config_vk_fsr(void) { return SDL_GetAtomicInt(&active_fsr); }
int port_config_apply_vk_fsr(void)
{
    const int next = SDL_GetAtomicInt(&fsr_preference);
    return SDL_SetAtomicInt(&active_fsr, next) != next;
}
static int upscaler;
static int available_upscalers;
static SDL_AtomicInt active_upscaler, pending_upscaler;
int port_config_take_upscaler(void) { return SDL_SetAtomicInt(&pending_upscaler, -1); }
void port_config_apply_upscaler(int mode) { SDL_SetAtomicInt(&active_upscaler, mode); }
static const char *const upscaler_keys[] = {"off", "fsr", "xess", "dlss", "fxaa"};
static const char *const upscaler_names[] = {"OFF", "FSR 3.1", "XESS", "DLSS SR", "FXAA"};
static int upscale_preset;
static SDL_AtomicInt dlss_model;
static const char *const dlss_models[PORT_DLSS_COUNT] = {"AUTO", "J", "K", "L", "M"};
int port_config_dlss_model(void) { return SDL_GetAtomicInt(&dlss_model); }
static float fsr_sharpness = 0.3f;
static const char *const upscale_preset_keys[] = {"custom", "native", "quality", "balanced", "performance", "ultra"};
static const char *const upscale_preset_names[] = {"CUSTOM", "NATIVE AA", "QUALITY", "BALANCED", "PERFORMANCE", "ULTRA PERF"};
static SDL_AtomicInt anisotropy;
static const int anisotropy_values[] = {1, 2, 4, 8, 16};
static const char *const anisotropy_names[] = {"OFF", "2X", "4X", "8X", "16X"};
static int anisotropy_index(int value)
{
    for (unsigned i = 0; i < SDL_arraysize(anisotropy_values); ++i)
        if (anisotropy_values[i] == value)
            return (int)i;
    return 0;
}
int port_config_upscaler(void) { return renderer_vulkan ? SDL_GetAtomicInt(&active_upscaler) : PORT_UPSCALE_OFF; }
int port_config_upscale_preset(void) { return upscale_preset; }
const char *port_config_upscale_preset_name(void) { return upscale_preset_names[upscale_preset]; }
float port_config_fsr_sharpness(void) { return fsr_sharpness; }
int port_config_anisotropy(void) { return SDL_GetAtomicInt(&anisotropy); }
int port_config_vk_hidden(void) { return vk_hidden; }
int port_config_vk_clear_only(void) { return vk_clear_only; }
int port_renderer_vulkan(void) { return renderer_vulkan; }
int port_config_vk_validation(void) { return vk_validation; }
int port_config_post_fx(void) { return SDL_GetAtomicInt(&live_post); }
int port_config_bloom(void) { return SDL_GetAtomicInt(&live_bloom); }
void port_config_debug_set_bloom(int enabled) { SDL_SetAtomicInt(&live_bloom, enabled != 0); }
int port_config_emissive_glow(void) { return SDL_GetAtomicInt(&live_emissive_glow); }
void port_config_debug_set_emissive_glow(int level) { SDL_SetAtomicInt(&live_emissive_glow, SDL_clamp(level, 0, 3)); }
int port_config_light_glare(void) { return SDL_GetAtomicInt(&live_light_glare); }
/* Live A/B without touching the static option or the INI. */
void port_config_debug_set_light_glare(int level)
{
    SDL_SetAtomicInt(&live_light_glare, SDL_clamp(level, PORT_LIGHT_GLARE_OFF, PORT_LIGHT_GLARE_SOLAR_ANIME));
}
int port_config_glare_streaks(void) { return glare_streaks; }
float port_config_glare_rotation(void) { return glare_rotation; }
float port_config_glare_intensity(void) { return glare_intensity; }
int port_config_fog_godrays(void) { return SDL_GetAtomicInt(&live_fog_godrays); }
void port_config_debug_set_fog_godrays(int enabled)
{
    SDL_SetAtomicInt(&live_fog_godrays, enabled != 0);
}
int port_config_volumetric_fog(void) { return volumetric_fog; }
/* Preserve today's non-temporal defaults and valid legacy step settings. */
int port_config_volfog_steps(void)
{
    int steps = SDL_GetAtomicInt(&live_steps);
    return steps == 12 ? 24 : steps;
}

int port_config_volfog_temporal_steps(void)
{
    return SDL_GetAtomicInt(&live_steps);
}

int port_config_volfog_temporal(void)
{
    const char *env = getenv("ZOIDS_VOLFOG_TEMPORAL");
    return SDL_GetAtomicInt(&live_fog_temporal) && !(env && !strcmp(env, "0"));
}
static int effective_fog_divisor(void)
{
    const char *env = getenv("ZOIDS_VOLFOG_DIV");
    if (env && (!strcmp(env, "2") || !strcmp(env, "4")))
        return env[0] - '0';
    return volfog_divisor;
}
int port_config_volfog_divisor(void) { return active_volfog_divisor; }

void port_config_apply_atmosphere(int quality, int divisor)
{
    active_cloud_quality = quality;
    active_volfog_divisor = divisor;
}

static void request_render_options(void)
{
    port_gfx_request_options((PortRenderOptions){
        .scale = g_port.render_scale, .aspect = g_port.aspect, .atlas = port_config_shadow_map_size(),
        .cloud_quality = cloud_quality, .fog_divisor = effective_fog_divisor()
    });
}
int port_config_dlss_enabled(void) { return port_config_upscaler() == PORT_UPSCALE_DLSS; }

const char *port_config_dlss_model_name(int model)
{
    return model >= 0 && model < PORT_DLSS_COUNT ? dlss_models[model] : NULL;
}

void port_config_set_dlss_model(int model)
{
    if (!port_config_dlss_model_name(model)) return;
    /* The Vulkan context key includes the model. The presentation thread
       consumes this change at the next reconstruction, even during battle. */
    SDL_SetAtomicInt(&dlss_model, model);
}

int port_config_gtao(void) { return gtao; }
int port_config_ssgi(void) { return SDL_GetAtomicInt(&live_ssgi) != 0; }
int port_config_temporal_ssgi(void) { return SDL_GetAtomicInt(&live_ssgi) == 2; }
int port_config_local_lights(void) { return SDL_GetAtomicInt(&live_local_lights); }
int port_config_env_cubemap(void) { return env_cubemap; }
int port_config_env_cubemap_size(void) { return env_cubemap_size; }
int port_config_menu_scene(void) { return menu_scene; }
int port_config_hud_vector(void) { return 1; }

static void set_key(const char *key, const char *v, void *unused)
{
    if (!SDL_strcasecmp(key, "renderer")) {
        if (!SDL_strcasecmp(v, "vulkan")) renderer_vulkan = 1;
        else if (!SDL_strcasecmp(v, "sdlgpu")) renderer_vulkan = 0;
        else port_log("config: unknown renderer '%s'\n", v);
    } else if (!SDL_strcasecmp(key, "vk_validation"))
        vk_validation = atoi(v) != 0;
    else if (!SDL_strcasecmp(key, "fsr_frame_generation"))
        vk_fsr = atoi(v) != 0;
    else if (!SDL_strcasecmp(key, "upscaler")) {
        if (!SDL_strcasecmp(v, "taa")) upscaler = PORT_UPSCALE_FXAA;
        for (unsigned i = 0; i < SDL_arraysize(upscaler_keys); ++i)
            if (!SDL_strcasecmp(v, upscaler_keys[i])) upscaler = (int)i;
    } else if (!SDL_strcasecmp(key, "dlss_model")) {
        for (int i = 0; i < PORT_DLSS_COUNT; ++i)
            if (!SDL_strcasecmp(v, dlss_models[i])) SDL_SetAtomicInt(&dlss_model, i);
    } else if (!SDL_strcasecmp(key, "upscale_preset")) {
        for (unsigned i = 0; i < SDL_arraysize(upscale_preset_keys); ++i)
            if (!SDL_strcasecmp(v, upscale_preset_keys[i])) upscale_preset = (int)i;
    } else if (!SDL_strcasecmp(key, "fsr_sharpness")) {
        char *end;
        float value = strtof(v, &end);
        if (end != v && isfinite(value))
            fsr_sharpness = SDL_clamp(value, 0.0f, 1.0f);
        else
            port_log("config: fsr_sharpness '%s' is not a number (0.0..1.0)\n", v);
    } else if (!SDL_strcasecmp(key, "anisotropy")) {
        int value = atoi(v), valid = 0;
        for (unsigned i = 0; i < SDL_arraysize(anisotropy_values); ++i)
            if (anisotropy_values[i] == value) valid = 1;
        if (valid)
            SDL_SetAtomicInt(&anisotropy, value);
        else
            port_log("config: anisotropy %s out of range (1, 2, 4, 8, 16)\n", v);
    } else if (!SDL_strcasecmp(key, "vk_clear_only"))
        vk_clear_only = atoi(v) == 1;
    else if (!SDL_strcasecmp(key, "gpu_tl"))
        gpu_tl = atoi(v);
    else if (!SDL_strcasecmp(key, "post_fx"))
        post_fx = atoi(v) != 0;
    else if (!SDL_strcasecmp(key, "bloom"))
        bloom = atoi(v) != 0;
    else if (!SDL_strcasecmp(key, "emissive_glow")) {
        int level = 2;
        for (int i = 0; i < (int)SDL_arraysize(emissive_glow_keys); ++i)
            if (!SDL_strcasecmp(v, emissive_glow_keys[i])) { level = i; break; }
        emissive_glow = level;
    }
    else if (!SDL_strcasecmp(key, "light_glare")) {
        int level = PORT_LIGHT_GLARE_SOLAR_ANIME;
        for (int i = 0; i < (int)SDL_arraysize(light_glare_keys); ++i)
            if (!SDL_strcasecmp(v, light_glare_keys[i])) { level = i; break; }
        light_glare = level;
    }
    else if (!SDL_strcasecmp(key, "glare_streaks"))
        glare_streaks = SDL_clamp(atoi(v), 2, 8);
    else if (!SDL_strcasecmp(key, "glare_rotation")) {
        char *end;
        float r = strtof(v, &end);
        if (end != v && isfinite(r)) glare_rotation = SDL_fmodf(r, 360.0f);
    }
    else if (!SDL_strcasecmp(key, "glare_intensity")) {
        char *end;
        float f = strtof(v, &end);
        if (end != v && isfinite(f)) glare_intensity = SDL_clamp(f, 0.0f, 2.0f);
    }
    else if (!SDL_strcasecmp(key, "fog_godrays"))
        fog_godrays = atoi(v) != 0;
    else if (!SDL_strcasecmp(key, "volumetric_fog"))
        volumetric_fog = atoi(v) != 0;
    else if (!SDL_strcasecmp(key, "volfog_steps")) {
        int steps = atoi(v);
        volfog_steps = steps == 12 ? 12 : SDL_clamp(steps, 16, 64);
    }
    else if (!SDL_strcasecmp(key, "volfog_temporal")) {
        volfog_temporal = atoi(v) != 0;
        volfog_temporal_seen = 1;
    }
    else if (!SDL_strcasecmp(key, "volfog_resolution"))
        volfog_divisor = atoi(v) >= 4 ? 4 : 2;
    else if (!SDL_strcasecmp(key, "gtao"))
        gtao = atoi(v) != 0;
    else if (!SDL_strcasecmp(key, "ssgi"))
        ssgi = SDL_clamp(atoi(v), 0, 2);
    else if (!SDL_strcasecmp(key, "volumetric_lights"))
        local_lights = atoi(v) != 0;
    else if (!SDL_strcasecmp(key, "zi_sky"))
        zi_sky = atoi(v) != 0;
    else if (!SDL_strcasecmp(key, "env_cubemap"))
        env_cubemap = atoi(v) != 0;
    else if (!SDL_strcasecmp(key, "procedural_sky"))
        procedural_sky = atoi(v) != 0;
    else if (!SDL_strcasecmp(key, "cloud_quality")) {
        int quality = -1;
        for (int i = 0; i < (int)SDL_arraysize(cloud_quality_keys); ++i)
            if (!SDL_strcasecmp(v, cloud_quality_keys[i])) { quality = i; break; }
        if (quality >= 0)
            cloud_quality = quality;
        else
            port_log("config: unknown cloud_quality '%s' (use low, medium, high or ultra)\n", v);
    }
    else if (!SDL_strcasecmp(key, "env_cubemap_size"))
        env_cubemap_size = atoi(v) == 256 ? 256 : 128;
    else if (!SDL_strcasecmp(key, "menu_scene"))
        menu_scene = atoi(v) != 0;
    else if (!SDL_strcasecmp(key, "ui_language"))
        port_locale_set(v);
    else if (!SDL_strcasecmp(key, "hud_palette"))
        SDL_SetAtomicInt(&hud_palette, !SDL_strcasecmp(v, hud_palette_keys[PORT_HUD_PALETTE_BATTLE_LEGENDS])
            ? PORT_HUD_PALETTE_BATTLE_LEGENDS : PORT_HUD_PALETTE_DEFAULT);
    else if (!SDL_strcasecmp(key, "shadow_map_size"))
    {
        shadow_map_size = 2048;
        const int size = atoi(v);
        for (unsigned i = 0; i < SDL_arraysize(shadow_sizes); ++i)
            if (size == shadow_sizes[i]) shadow_map_size = size;
    }
    else if (!SDL_strcasecmp(key, "shadow_mode")) {
        shadow_mode = SDL_clamp(atoi(v), -1, 3);
        /* Retired projector in older INIs. Keep the debug enum and CSM ID stable. */
        if (shadow_mode == PORT_DBG_SHADOW_HD_SUN) shadow_mode = PORT_DBG_SHADOW_CSM;
    }
    else if (!SDL_strcasecmp(key, "csm_stagger"))
        csm_stagger = atoi(v) != 0;
    else if (!SDL_strcasecmp(key, "shadow_bias"))
        shadow_bias = SDL_clamp((float)atof(v), 0.0f, 8.0f);
    else if (!SDL_strcasecmp(key, "shadow_slope_bias"))
        shadow_slope_bias = SDL_clamp((float)atof(v), 0.0f, 8.0f);
    else if (!SDL_strcasecmp(key, "csm_distance")) {
        float distance = (float)atof(v);
        if (isfinite(distance) && distance > 1.0f) csm_distance = distance;
    } else if (!SDL_strcasecmp(key, "csm_lambda")) {
        char *end;
        float lambda = strtof(v, &end);
        if (end != v && isfinite(lambda)) csm_lambda = SDL_clamp(lambda, 0.0f, 1.0f);
    }
    else if (!SDL_strcasecmp(key, "data_dir"))
        snprintf(data_dir, sizeof data_dir, "%s", v);
    else if (!SDL_strcasecmp(key, "vs1_data_dir"))
        snprintf(vs1_data_dir, sizeof vs1_data_dir, "%s", v);
    else if (!SDL_strcasecmp(key, "save_dir"))
        snprintf(save_dir, sizeof save_dir, "%s", v);
    else if (!SDL_strcasecmp(key, "mods_dir")) {
        if (SDL_strlcpy(mods_dir, v, sizeof mods_dir) >= sizeof mods_dir) {
            mods_dir[0] = '\0';
            port_log("mods: mods_dir is too long; using the default\n");
        }
    }
    else if (!SDL_strcasecmp(key, "render_scale"))
        set_scale(v);
    else if (!SDL_strcasecmp(key, "aspect")) {
        if (!port_config_parse_aspect(v, &g_port.aspect))
            port_log("config: bad aspect '%s' (use 4:3, 16:9, 21:9 or auto)\n", v);
    } else if (!SDL_strcasecmp(key, "rain_mode")) {
        int mode = atoi(v);
        if (mode >= 0 && mode <= 2)
            g_port.rain_mode = mode;
        else
            port_log("config: rain_mode %s out of range (0..2)\n", v);
    } else if (!SDL_strcasecmp(key, "fullscreen"))
        g_port.fullscreen = atoi(v) != 0;
    else if (!SDL_strcasecmp(key, "window_width"))
        g_port.window_w = atoi(v);
    else if (!SDL_strcasecmp(key, "window_height"))
        g_port.window_h = atoi(v);
    else if (!SDL_strcasecmp(key, "frame_interpolation"))
        g_port.interpolate = atoi(v) != 0;
    else if (!SDL_strcasecmp(key, "vsync"))
        g_port.vsync = atoi(v) != 0;
    else if (!SDL_strcasecmp(key, "max_fps"))
        g_port.max_fps = atoi(v) > 0 ? atoi(v) : 0;
    else if (!SDL_strcasecmp(key, "mute"))
        g_port.mute = atoi(v) != 0;
    else if (!SDL_strcasecmp(key, "voice_lang")) {
        voice_jp = !SDL_strcasecmp(v, "jp");
        if (!voice_jp && SDL_strcasecmp(v, "en"))
            port_log("config: unknown voice_lang '%s', using English\n", v);
    } else if (!SDL_strcasecmp(key, "campaign")) {
        if (!SDL_strcasecmp(v, "bl") || !SDL_strcasecmp(v, "bl_story") || !SDL_strcasecmp(v, "vs2"))
            port_campaign = PORT_CAMPAIGN_BL;
        else if (!SDL_strcasecmp(v, "vs3") || !SDL_strcasecmp(v, "default") || !v[0])
            port_campaign = PORT_CAMPAIGN_DEFAULT;
        else
            port_log("config: unknown campaign '%s' (use vs3 or bl)\n", v);
    } else if (!SDL_strcasecmp(key, "garage_fx") || !SDL_strcasecmp(key, "hud_vector"))
        return; /* Legacy INIs may still contain these always-on features. */
    else if (!SDL_strcasecmp(key, "dolphin_tool"))
        return; /* launcher-only setting */
    else if (!SDL_strcasecmp(key, "prepare_paint"))
        g_port.prepare_paint = atoi(v) != 0;
    else if (!SDL_strcasecmp(key, "skip_movies"))
        g_port.skip_movies = atoi(v) != 0;
    else if (!SDL_strcasecmp(key, "hd_textures"))
        g_port.hd_textures = atoi(v) != 0;
    else if (!SDL_strcasecmp(key, "texture_pack"))
        snprintf(texture_pack, sizeof texture_pack, "%s", v);
    else if (!port_input_config_set(key, v)) /* the [controls] bindings and icons (input.c) */
        port_log("config: unknown key '%s'\n", key);
}

const char *port_config_vs1_data_dir(void)
{
    static char path[PORT_CONFIG_PATH_SIZE];
    if (!vs1_data_dir[0]) {
        static const char *tries[] = {"data-vs1", "../data-vs1", "../../data-vs1"};
        for (size_t i = 0; i < sizeof tries / sizeof tries[0]; ++i) {
            snprintf(path, sizeof path, "%s%s", base_dir ? base_dir : "", tries[i]);
            if (port_config_is_dir(path))
                return path;
        }
    } else {
        snprintf(path, sizeof path, "%s%s", port_config_is_absolute(vs1_data_dir) ? "" : base_dir,
                 vs1_data_dir);
    }
    return path;
}

static char ini_path[PORT_CONFIG_PATH_SIZE]; /* the file read, written back by port_config_save */
const char *port_config_ini_path(void) { return ini_path; }
const char *port_config_base_dir(void) { return base_dir ? base_dir : ""; }
void port_config_load_mods(void) { port_mod_init(base_dir, mods_dir, ini_path); }

void port_config_load(int argc, char **argv)
{
    char *path = ini_path;
    const char *file = NULL;
    renderer_vulkan = 1;
    vk_validation = vk_clear_only = vk_fsr = vk_hidden = 0;
    gpu_tl = 1;
    post_fx = 1;
    bloom = 1;
    emissive_glow = 2;
    light_glare = PORT_LIGHT_GLARE_SOLAR_ANIME;
    glare_streaks = 4;
    glare_rotation = 15.0f;
    glare_intensity = 1.0f;
    fog_godrays = 1;
    volumetric_fog = 1;
    volfog_steps = 12;
    volfog_temporal = 1;
    volfog_divisor = 4;
    active_volfog_divisor = 4;
    volfog_temporal_seen = 0;
    SDL_SetAtomicInt(&dlss_model, PORT_DLSS_AUTO);
    upscaler = -1;
    upscale_preset = PORT_UPSCALE_PRESET_CUSTOM;
    fsr_sharpness = 0.3f;
    SDL_SetAtomicInt(&anisotropy, 1);
    gtao = 1;
    ssgi = local_lights = 0;
    zi_sky = 1;
    env_cubemap = 1;
    env_cubemap_size = 128;
    procedural_sky = 1;
    cloud_quality = 2;
    menu_scene = 1;
    SDL_SetAtomicInt(&hud_palette, PORT_HUD_PALETTE_DEFAULT);
    g_port.render_scale = 2;
    g_port.aspect = 0; /* Auto: resolve once the display is available. */
    g_port.rain_mode = 1;
    g_port.interpolate = 0;
    g_port.vsync = 1;
    g_port.mute = 0;
    voice_jp = 0;
    g_port.prepare_paint = 1;
    g_port.skip_movies = 0;
    g_port.hd_textures = 1;
    for (int i = 1; i + 1 < argc; i++)
        if (!strcmp(argv[i], "--config"))
            file = argv[i + 1];
    port_locale_init();
    port_locale_set("auto");
#ifdef __ANDROID__
    base_dir = SDL_GetPrefPath("ZoidsPC", "Port");
#else
    base_dir = port_resource_base();
#endif
    if (!base_dir)
        base_dir = "";
    if (!file) {
        snprintf(path, sizeof ini_path, "%s" PORT_CONFIG_FILENAME, base_dir);
        file = path;
    } else
        snprintf(ini_path, sizeof ini_path, "%s", file);
    port_ini_load(file, set_key, NULL, port_log);
#ifdef __ANDROID__
    /* The desktop ini enables raw GPU T&L. On Adreno 725 that path loses
       the world. CPU T&L also lets GX coalesce adjacent geometry. */
    gpu_tl = 0;
#endif
    port_config_apply_atmosphere(cloud_quality, effective_fog_divisor());
    if (!volfog_temporal_seen && volfog_steps == 32) {
        volfog_steps = 12; /* pre-temporal ini: old default 32 -> new default 12 */
        port_log("config: volfog_steps 32 from an older ini migrated to 12 (temporal fog)\n");
    }
    const char *gtao_env = SDL_getenv("ZOIDS_GTAO");
    if (gtao_env && (!strcmp(gtao_env, "0") || !strcmp(gtao_env, "1")))
        gtao = gtao_env[0] == '1';
    const char *env_cube = SDL_getenv("ZOIDS_CUBEMAP");
    if (env_cube && (!strcmp(env_cube, "0") || !strcmp(env_cube, "1")))
        env_cubemap = env_cube[0] == '1';
    for (int i = 1; i < argc; i++) {
        const char *a = argv[i], *v = i + 1 < argc ? argv[i + 1] : NULL;
        if (!strcmp(a, "--vulkan"))
            renderer_vulkan = 1;
        else if (!strcmp(a, "--upscaler") && i + 1 < argc)
            set_key("upscaler", argv[++i], NULL);
        else if (!strcmp(a, "--upscale-preset") && i + 1 < argc)
            set_key("upscale_preset", argv[++i], NULL);
        else if (!strcmp(a, "--anisotropy") && i + 1 < argc)
            set_key("anisotropy", argv[++i], NULL);
        else if (!strcmp(a, "--fsr-fg"))
            renderer_vulkan = vk_fsr = 1;
        else if (!strcmp(a, "--no-fsr-fg"))
            vk_fsr = 0;
        else if (!strcmp(a, "--vk-hidden"))
            renderer_vulkan = vk_hidden = 1;
        else if (!strcmp(a, "--gpu-tl"))
            gpu_tl = 1;
        else if (!strcmp(a, "--gpu-tl-cpu"))
            gpu_tl = 2;
        else if (!strcmp(a, "--no-gpu-tl"))
            gpu_tl = 0;
        else if (!strcmp(a, "--vk-validation"))
            vk_validation = 1;
        else if (!strcmp(a, "--scale") && v)
            set_scale(v), i++;
        else if (!strcmp(a, "--aspect") && v) {
            if (!port_config_parse_aspect(v, &g_port.aspect))
                port_log("config: bad --aspect '%s'\n", v);
            i++;
        } else if (!strcmp(a, "--fullscreen"))
            g_port.fullscreen = 1;
        else if (!strcmp(a, "--windowed"))
            g_port.fullscreen = 0;
        else if (!strcmp(a, "--interp"))
            g_port.interpolate = 1;
        else if (!strcmp(a, "--no-interp"))
            g_port.interpolate = 0;
        else if (!strcmp(a, "--vsync"))
            g_port.vsync = 1;
        else if (!strcmp(a, "--no-vsync"))
            g_port.vsync = 0;
        else if (!strcmp(a, "--mute"))
            g_port.mute = 1;
        else if (!strcmp(a, "--skip-movies"))
            g_port.skip_movies = 1;
        else if (!strcmp(a, "--no-hd-textures"))
            g_port.hd_textures = 0;
        else if (!strcmp(a, "--window") && v) {
            int w, h;
            if (sscanf(v, "%dx%d", &w, &h) == 2)
                g_port.window_w = w, g_port.window_h = h;
            i++;
        } else if (!strcmp(a, "--desktop") && v) {
            char *end;
            long n = strtol(v, &end, 10);
            if (*v && !*end && n > 0 && n <= 2147483647L)
                g_port.desktop = (int)n;
            else
                port_log("config: bad --desktop '%s' (use a positive desktop number)\n", v);
            i++;
        } else if (!strcmp(a, "--dump-catalog") && v) {
            port_mod_set_dump_catalog_path(v);
            i++;
        }
    }
    if (vk_fsr || upscaler > PORT_UPSCALE_OFF)
        renderer_vulkan = 1;
    if (upscaler < 0)
        upscaler = renderer_vulkan ? PORT_UPSCALE_FXAA : PORT_UPSCALE_OFF;
    if (!has_fsr_runtime) {
        vk_fsr = 0;
        port_config_set_upscaler_support(0, 0);
    } else {
        available_upscalers = (1 << SDL_arraysize(upscaler_keys)) - 1;
    }
    port_config_apply_upscaler(upscaler);
    SDL_SetAtomicInt(&pending_upscaler, -1);
    SDL_SetAtomicInt(&active_fsr, vk_fsr);
    SDL_SetAtomicInt(&fsr_preference, vk_fsr);
    publish_live_options();
    port_log("config: mute=%d, skip_movies=%d, hd_textures=%d\n", g_port.mute, g_port.skip_movies,
             g_port.hd_textures);
}

int port_config_skip_movies(void)
{
    return g_port.skip_movies;
}

int port_config_rain_mode(void) { return g_port.rain_mode; }
void port_config_set_rain_mode(int mode)
{
    if (mode >= 0 && mode <= 2)
        g_port.rain_mode = mode;
}

const char *port_config_texture_pack(void)
{
    static char path[2048];
    if (!g_port.hd_textures || !texture_pack[0])
        return NULL;
    snprintf(path, sizeof path, "%s%s", port_config_is_absolute(texture_pack) ? "" : base_dir, texture_pack);
    return path;
}

/* Where the data and the memory cards are when the command line does not say: the file's
    data_dir / save_dir, else data-vs3 (Zoids VS III, --game vs3) next to the exe or up to two
    folders above it, or data-pc (Battle Legends' extracted data, with its menu folder), and
    the cards in 'save' ('save-vs3' for VS III) beside that folder. Started by a double click,
    the working directory says nothing, so everything starts at the exe. With no --game and no
    data_dir, the first list that matches names the game (data-vs3 before data-pc). */
void port_config_paths(void)
{
    static char data[PORT_CONFIG_PATH_SIZE], save[1024];
    if (!g_port.disc_root) {
        port_config_resolve_data(data, sizeof data, base_dir, data_dir, &port_game);
        g_port.disc_root = data;
    } else if (port_game < 0) { /* --disc: the data's size says which game it is */
        port_game = port_config_detect_game(g_port.disc_root);
    }
    if (port_game < 0)
        port_game = PORT_GAME_BL;
    if (PORT_IS_VS3) {
        char content[PORT_CONFIG_PATH_SIZE + 16];
        const int n = snprintf(content, sizeof content, "%s/../data-pc", g_port.disc_root);
        port_bl_available = n > 0 && (size_t)n < sizeof content && port_bl_content_installed(content);
        if (!port_bl_available && PORT_IS_BL_CAMPAIGN) {
            port_log("Battle Legends content missing or incomplete, using VS III.\n");
            port_campaign = PORT_CAMPAIGN_DEFAULT;
        }
    }
    if (!g_port.save_root) {
        if (save_dir[0])
            snprintf(save, sizeof save, "%s%s", port_config_is_absolute(save_dir) ? "" : base_dir, save_dir);
        else {
            /* beside the data folder: <parent of data>/save(-vs3) */
            const char *cards = port_game == PORT_GAME_VS3 ? "save-vs3" : "save";
            const char *d = g_port.disc_root;
            const char *slash = NULL;
            for (const char *c = d; *c; c++)
                if ((*c == '/' || *c == '\\') && c[1])
                    slash = c;
            if (slash)
                snprintf(save, sizeof save, "%.*s%s", (int)(slash - d + 1), d, cards);
            else
                snprintf(save, sizeof save, "%s%s", base_dir, cards);
        }
        g_port.save_root = save;
    }
    port_log("game: %s, data %s, memory cards %s\n", port_game == PORT_GAME_VS3 ? "Zoids VS III" : "Battle Legends",
             g_port.disc_root, g_port.save_root);
}

/* the render scale, once the monitor is known (auto) */
float port_config_render_scale(void)
{
    float s = g_port.render_scale;
    if (s <= 0) {
        const SDL_DisplayMode *m = SDL_GetDesktopDisplayMode(SDL_GetPrimaryDisplay());
        s = m && m->h > 0 ? (float)m->h / 480.0f : 2.0f;
    }
    return s < 1 ? 1 : s > 8 ? 8 : s;
}

/* the picture's aspect, once the monitor is known (auto) */
float port_config_aspect(void)
{
    float a = g_port.aspect;
    if (a <= 0) {
        const SDL_DisplayMode *m = SDL_GetDesktopDisplayMode(SDL_GetPrimaryDisplay());
        a = m && m->h > 0 ? (float)m->w / (float)m->h : 16.0f / 9.0f;
    }
    if (a < 4.0f / 3.0f)
        a = 4.0f / 3.0f;
    return a;
}

/* ---- the PC section of the OPTION screen (port/ui, src/ui/ttl_main.cpp) --------------------
   Rows: resolution, aspect, fullscreen, vsync, frame interpolation. Fullscreen and vsync are
   applied by the window loop, interpolation by the renderer, at once; resolution and aspect
   through posted target recreation. port_config_save writes them back to the file. */
static const float scales[] = {0, 1, 1.5f, 2, 2.25f, 3, 4.5f};
static const char *const scale_names[] = {"AUTO", "480p", "720p", "960p", "1080p", "1440p", "2160p"};
static const float aspects[] = {4.0f / 3.0f, 16.0f / 9.0f, 16.0f / 10.0f, 21.0f / 9.0f, 0};
static const char *const aspect_names[] = {"4:3", "16:9", "16:10", "21:9", "AUTO"};
#define COUNT(a) ((int)(sizeof a / sizeof a[0]))

/* the list entry nearest to v (values off the list come from the file or the command line) */
static int nearest(const float *list, int n, float v)
{
    int best = 0;
    for (int i = 1; i < n; i++)
        if (SDL_fabsf(list[i] - v) < SDL_fabsf(list[best] - v))
            best = i;
    return best;
}

enum { PC_OPTION_HUD_PALETTE = 5, PC_OPTION_FRAME_GENERATION, PC_OPTION_UPSCALER, PC_OPTION_UPSCALE_PRESET, PC_OPTION_ANISOTROPY };
static const int pc_menu_order[] = {
    2, 1, 3, PC_OPTION_HUD_PALETTE,
    0, PC_OPTION_UPSCALER, PC_OPTION_UPSCALE_PRESET, PC_OPTION_ANISOTROPY, PC_OPTION_FRAME_GENERATION, 4
};
int port_pc_option_rows(void) { return COUNT(pc_menu_order); }
int port_pc_menu_option(int row) { return pc_menu_order[row]; }

/* one step left (-1) or right (+1); 1 when the value changed */
static int pc_option_change(int row, int dir)
{
    int i, n;
    switch (row) {
    case 0:
        i = nearest(scales, n = COUNT(scales), g_port.render_scale) + dir;
        if (i < 0 || i >= n)
            return 0;
        g_port.render_scale = scales[i];
        return 1;
    case 1:
        i = nearest(aspects, n = COUNT(aspects), g_port.aspect) + dir;
        if (i < 0 || i >= n)
            return 0;
        g_port.aspect = aspects[i];
        return 1;
    case 2: /* ON on the left, OFF on the right, as the game's RUMBLE */
        if (g_port.fullscreen == (dir < 0))
            return 0;
        g_port.fullscreen = dir < 0;
        return 1;
    case 3:
        if (g_port.vsync == (dir < 0))
            return 0;
        g_port.vsync = dir < 0;
        return 1;
    case 4:
        if (g_port.interpolate == (dir < 0))
            return 0;
        g_port.interpolate = dir < 0;
        return 1;
    }
    return 0;
}

/* Device creation runs before the menus. Keep unavailable SDKs out of both
   selectors and start at native resolution if a saved choice cannot run. */
void port_config_set_upscaler_support(int xess, int dlss)
{
    available_upscalers = (1 << PORT_UPSCALE_OFF) | (1 << PORT_UPSCALE_FXAA);
    if (has_fsr_runtime) available_upscalers |= 1 << PORT_UPSCALE_FSR;
    if (xess) available_upscalers |= 1 << PORT_UPSCALE_XESS;
    if (dlss) available_upscalers |= 1 << PORT_UPSCALE_DLSS;
    if (!(available_upscalers & (1 << upscaler))) {
        port_log("upscale: %s unavailable on selected device, starting with OFF\n", upscaler_names[upscaler]);
        upscaler = PORT_UPSCALE_OFF;
        port_config_apply_upscaler(upscaler);
    }
}

static int next_upscaler(int dir)
{
    if (!dir) return upscaler;
    for (int i = upscaler + dir; i >= 0 && i < COUNT(upscaler_keys); i += dir)
        if (available_upscalers & (1 << i)) return i;
    return upscaler;
}

int port_pc_option_change(int row, int dir)
{
    if (row == PC_OPTION_UPSCALER) {
        int next = next_upscaler(dir);
        if (upscaler == next) return 0;
        upscaler = next;
        SDL_SetAtomicInt(&pending_upscaler, next);
        return 1;
    }
    if (row == PC_OPTION_UPSCALE_PRESET) {
        if (upscaler == PORT_UPSCALE_FXAA) return 0;
        int next = SDL_clamp(upscale_preset + dir, PORT_UPSCALE_PRESET_CUSTOM, PORT_UPSCALE_PRESET_ULTRA);
        if (upscale_preset == next) return 0;
        upscale_preset = next;
        request_render_options();
        return 1;
    }
    if (row == PC_OPTION_ANISOTROPY) {
        int current = anisotropy_index(port_config_anisotropy());
        int next = SDL_clamp(current + dir, 0, (int)SDL_arraysize(anisotropy_values) - 1);
        if (current == next) return 0;
        SDL_SetAtomicInt(&anisotropy, anisotropy_values[next]);
        return 1;
    }
    if (row == PC_OPTION_FRAME_GENERATION) {
        if (!has_fsr_runtime) return 0;
        const int current = SDL_GetAtomicInt(&fsr_preference);
        const int next = dir > 0;
        SDL_SetAtomicInt(&fsr_preference, next);
        return current != next;
    }
    if (row == PC_OPTION_HUD_PALETTE) {
        const int before = port_config_hud_palette();
        const int next = SDL_clamp(before + dir, 0, PORT_HUD_PALETTE_COUNT - 1);
        SDL_SetAtomicInt(&hud_palette, next);
        return before != next;
    }
    int changed = pc_option_change(row, dir);
    if (changed) {
        extern void port_window_request_options(void);
        publish_live_options();
        if (row < 2) request_render_options();
        port_window_request_options();
    }
    return changed;
}

/* 1 when a step that way is left (the arrows shown) */
int port_pc_option_can(int row, int dir)
{
    int i;
    switch (row) {
    case 0:
        i = nearest(scales, COUNT(scales), g_port.render_scale) + dir;
        return i >= 0 && i < COUNT(scales);
    case 1:
        i = nearest(aspects, COUNT(aspects), g_port.aspect) + dir;
        return i >= 0 && i < COUNT(aspects);
    case 2: return g_port.fullscreen != (dir < 0);
    case 3: return g_port.vsync != (dir < 0);
    case 4: return g_port.interpolate != (dir < 0);
    case PC_OPTION_FRAME_GENERATION:
        return has_fsr_runtime && SDL_GetAtomicInt(&fsr_preference) != (dir > 0);
    case PC_OPTION_UPSCALER:
        return next_upscaler(dir) != upscaler;
    case PC_OPTION_UPSCALE_PRESET:
        return upscaler != PORT_UPSCALE_FXAA && upscale_preset + dir >= PORT_UPSCALE_PRESET_CUSTOM && upscale_preset + dir <= PORT_UPSCALE_PRESET_ULTRA;
    case PC_OPTION_ANISOTROPY:
        i = anisotropy_index(port_config_anisotropy()) + dir;
        return i >= 0 && i < (int)SDL_arraysize(anisotropy_values);
    case PC_OPTION_HUD_PALETTE:
        i = port_config_hud_palette() + dir;
        return i >= 0 && i < PORT_HUD_PALETTE_COUNT;
    }
    return 0;
}

/* the value as shown; *restart set when it takes effect only at the next start */
const char *port_pc_option_value(int row, int *restart)
{
    *restart = 0;
    switch (row) {
    case 0: {
        int i = nearest(scales, COUNT(scales), g_port.render_scale);
        return scales[i] == g_port.render_scale ? scale_names[i] : "CUSTOM";
    }
    case 1: {
        int i = nearest(aspects, COUNT(aspects), g_port.aspect);
        return SDL_fabsf(aspects[i] - g_port.aspect) < 0.01f ? aspect_names[i] : "CUSTOM";
    }
    case 2:
        return g_port.fullscreen ? "ON" : "OFF";
    case 3:
        return g_port.vsync ? "ON" : "OFF";
    case 4:
        return g_port.interpolate ? "ON" : "OFF";
    case PC_OPTION_FRAME_GENERATION: {
        const int enabled = SDL_GetAtomicInt(&fsr_preference);
        *restart = enabled && !renderer_vulkan;
        return enabled ? "FSR 2X" : "OFF";
    }
    case PC_OPTION_HUD_PALETTE:
        return hud_palette_names[port_config_hud_palette()];
    case PC_OPTION_UPSCALER:
        *restart = !renderer_vulkan && upscaler != PORT_UPSCALE_OFF;
        return upscaler_names[upscaler];
    case PC_OPTION_UPSCALE_PRESET:
        return upscaler == PORT_UPSCALE_FXAA ? "OFF" : upscale_preset_names[upscale_preset];
    case PC_OPTION_ANISOTROPY:
        return anisotropy_names[anisotropy_index(port_config_anisotropy())];
    }
    return "";
}

/* the [video] and [controls] values into the file, keeping its comments and other keys */
void port_config_save(void)
{
    static const char *const keys[] = {"render_scale", "aspect", "rain_mode", "fullscreen", "frame_interpolation", "vsync", "max_fps", "menu_scene",
        "window_width", "window_height", "volumetric_fog", "volfog_steps", "gtao", "env_cubemap", "post_fx", "shadow_map_size", "csm_distance", "shadow_mode", "procedural_sky", "volfog_temporal", "volfog_resolution", "zi_sky", "hud_palette", "fsr_frame_generation", "upscaler", "upscale_preset", "anisotropy", "cloud_quality", "bloom", "fog_godrays", "fsr_sharpness", "emissive_glow", "light_glare", "ui_language", "ssgi", "volumetric_lights", "dlss_model"};
    char vals[COUNT(keys)][32];
    /* the [controls] keys and their current values come from input.c */
    char ckeys[PORT_INPUT_CONFIG_KEYS][16], cvals[PORT_INPUT_CONFIG_KEYS][32];
    PortIniEntry video[COUNT(keys)], controls[PORT_INPUT_CONFIG_KEYS];
    int nc = port_input_config_count();
    for (int i = 0; i < nc; i++) {
        port_input_config_get(i, ckeys[i], sizeof ckeys[i], cvals[i], sizeof cvals[i]);
        controls[i] = (PortIniEntry){ckeys[i], cvals[i]};
    }
    if (g_port.render_scale <= 0)
        snprintf(vals[0], 32, "auto");
    else
        snprintf(vals[0], 32, "%gp", g_port.render_scale * 480.0f);
    if (g_port.aspect <= 0)
        snprintf(vals[1], 32, "auto");
    else {
        int i = nearest(aspects, COUNT(aspects), g_port.aspect);
        if (SDL_fabsf(aspects[i] - g_port.aspect) < 0.01f && aspects[i] > 0)
            snprintf(vals[1], 32, "%s", aspect_names[i]);
        else
            snprintf(vals[1], 32, "%.4f", g_port.aspect);
    }
    snprintf(vals[2], 32, "%d", g_port.rain_mode);
    snprintf(vals[3], 32, "%d", g_port.fullscreen);
    snprintf(vals[4], 32, "%d", g_port.interpolate);
    snprintf(vals[5], 32, "%d", g_port.vsync);
    snprintf(vals[6], 32, "%d", g_port.max_fps);
    snprintf(vals[7], 32, "%d", menu_scene);
    snprintf(vals[8], 32, "%d", g_port.window_w);
    snprintf(vals[9], 32, "%d", g_port.window_h);
    snprintf(vals[10], 32, "%d", volumetric_fog);
    snprintf(vals[11], 32, "%d", volfog_steps);
    snprintf(vals[12], 32, "%d", gtao);
    snprintf(vals[13], 32, "%d", env_cubemap);
    snprintf(vals[14], 32, "%d", post_fx);
    snprintf(vals[15], 32, "%d", shadow_map_size);
    snprintf(vals[16], 32, "%g", csm_distance);
    snprintf(vals[17], 32, "%d", shadow_mode);
    snprintf(vals[18], 32, "%d", procedural_sky);
    snprintf(vals[19], 32, "%d", volfog_temporal);
    snprintf(vals[20], 32, "%d", volfog_divisor);
    snprintf(vals[21], 32, "%d", zi_sky);
    snprintf(vals[22], 32, "%s", hud_palette_keys[port_config_hud_palette()]);
    snprintf(vals[24], 32, "%s", upscaler_keys[upscaler]);
    snprintf(vals[25], 32, "%s", upscale_preset_keys[upscale_preset]);
    snprintf(vals[26], 32, "%d", port_config_anisotropy());
    snprintf(vals[27], 32, "%s", cloud_quality_keys[cloud_quality]);
    snprintf(vals[28], 32, "%d", bloom);
    snprintf(vals[29], 32, "%d", fog_godrays);
    snprintf(vals[30], 32, "%g", fsr_sharpness);
    snprintf(vals[31], 32, "%s", emissive_glow_keys[emissive_glow]);
    snprintf(vals[33], 32, "%s", port_locale_code());
    snprintf(vals[34], 32, "%d", ssgi);
    snprintf(vals[35], 32, "%d", local_lights);
    snprintf(vals[36], 32, "%s", dlss_models[port_config_dlss_model()]);
    snprintf(vals[32], 32, "%s", light_glare_keys[light_glare]);
    snprintf(vals[23], 32, "%d", SDL_GetAtomicInt(&fsr_preference));

    for (int i = 0; i < COUNT(keys); i++)
        video[i] = (PortIniEntry){keys[i], vals[i]};
    char mute[8];
    snprintf(mute, sizeof mute, "%d", g_port.mute);
    const PortIniEntry audio[] = {{"mute", mute}, {"voice_lang", voice_jp ? "jp" : "en"}};
    const PortIniGroup groups[] = {{video, COUNT(video), "[video]"}, {controls, (size_t)nc, "[controls]"},
        {audio, COUNT(audio), "[audio]"}};
    port_ini_save(ini_path, groups, COUNT(groups), port_log);
}

/* Scene CONFIG owns only port INI values, never the vanilla system-save record. */
enum {
    SCENE_DISPLAY_HUD, SCENE_DISPLAY_SCALE, SCENE_DISPLAY_ASPECT, SCENE_DISPLAY_FULLSCREEN,
    SCENE_DISPLAY_VSYNC, SCENE_DISPLAY_FPS, SCENE_DISPLAY_INTERPOLATION, SCENE_DISPLAY_RAIN,
    SCENE_DISPLAY_MENU_SCENE, SCENE_DISPLAY_WIDTH, SCENE_DISPLAY_HEIGHT,
    SCENE_DISPLAY_FRAME_GENERATION, SCENE_DISPLAY_UPSCALER, SCENE_DISPLAY_UPSCALE_PRESET,
    SCENE_DISPLAY_FSR_SHARPNESS, SCENE_DISPLAY_ANISOTROPY, SCENE_DISPLAY_LANGUAGE,
    SCENE_DISPLAY_DLSS_MODEL
};
enum {
    SCENE_GFX_FOG, SCENE_GFX_FOG_STEPS, SCENE_GFX_GTAO, SCENE_GFX_CUBEMAP, SCENE_GFX_RESERVED_4,
    SCENE_GFX_POST, SCENE_GFX_SHADOW_SIZE, SCENE_GFX_SHADOW_DISTANCE, SCENE_GFX_SHADOW_MODE,
    SCENE_GFX_SKY, SCENE_GFX_RESERVED_10, SCENE_GFX_ZI_SKY, SCENE_GFX_CLOUD_QUALITY,
    SCENE_GFX_BLOOM, SCENE_GFX_FOG_TEMPORAL, SCENE_GFX_FOG_RESOLUTION, SCENE_GFX_FOG_GODRAYS,
    SCENE_GFX_EMISSIVE_GLOW, SCENE_GFX_LIGHT_GLARE, SCENE_GFX_PRESET, SCENE_GFX_SSGI, SCENE_GFX_LOCAL_LIGHTS
};

/* One table drives both application and recognition after edits or INI reload.
   Resolution, reconstruction, frame generation, glare and HUD are independent. */
enum { GRAPHICS_LOW, GRAPHICS_MEDIUM, GRAPHICS_HIGH, GRAPHICS_ULTRA, GRAPHICS_ANDROID,
       GRAPHICS_TOTAL };
#ifdef __ANDROID__
enum { GRAPHICS_COUNT = GRAPHICS_TOTAL };
#else
enum { GRAPHICS_COUNT = GRAPHICS_ANDROID };
#endif
static const char *const graphics_names[GRAPHICS_TOTAL] = {"LOW", "MEDIUM", "HIGH", "ULTRA", "ANDROID 60"};
static const struct {
    int *setting;
    int value[GRAPHICS_TOTAL];
} graphics_profiles[] = {
    {&post_fx,          {0, 1, 1, 1, 1}},
    {&ssgi,             {0, 0, 0, 2, 0}},
    {&local_lights,     {0, 0, 0, 1, 1}},
    {&shadow_mode,      {PORT_DBG_SHADOW_OFF, PORT_DBG_SHADOW_CSM, PORT_DBG_SHADOW_CSM, PORT_DBG_SHADOW_CSM, PORT_DBG_SHADOW_OFF}},
    {&shadow_map_size,  {2048, 1024, 2048, 4096, 1024}},
    {&gtao,             {0, 0, 1, 1, 0}},
    {&env_cubemap,      {0, 0, 1, 1, 0}},
    {&procedural_sky,   {0, 1, 1, 1, 1}},
    {&cloud_quality,    {0, 1, 2, 3, 0}},
    {&zi_sky,           {0, 0, 1, 1, 1}},
    {&g_port.rain_mode, {2, 0, 1, 1, 1}},
    {&volumetric_fog,   {0, 0, 1, 1, 0}},
    {&volfog_steps,     {12, 12, 12, 24, 12}},
    {&volfog_temporal,  {1, 1, 1, 1, 1}},
    {&volfog_divisor,   {4, 4, 4, 2, 4}},
    {&fog_godrays,      {0, 0, 1, 1, 0}},
    {&bloom,            {0, 1, 1, 1, 1}},
    {&emissive_glow,    {0, 1, 2, 3, 3}},
};
static const float graphics_distance[GRAPHICS_TOTAL] = {500, 1000, 1500, 2000, 1000};

static int graphics_profile(void)
{
    for (int p = 0; p < GRAPHICS_COUNT; ++p) {
        if (csm_distance != graphics_distance[p]) continue;
        int i = 0;
        while (i < COUNT(graphics_profiles) &&
               *graphics_profiles[i].setting == graphics_profiles[i].value[p]) ++i;
        if (i == COUNT(graphics_profiles)) return p;
    }
    return -1;
}

#ifdef __ANDROID__
static int android_profile_selected(void) { return graphics_profile() == GRAPHICS_ANDROID; }
#endif

static int step_graphics_profile(int dir)
{
    if (!dir) return 0;
    int p = graphics_profile();
    if (p < 0) p = dir > 0 ? GRAPHICS_LOW : GRAPHICS_COUNT - 1;
    else p = (p + dir + GRAPHICS_COUNT) % GRAPHICS_COUNT;
    for (int i = 0; i < COUNT(graphics_profiles); ++i)
        *graphics_profiles[i].setting = graphics_profiles[i].value[p];
    csm_distance = graphics_distance[p];
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    PortDbgSkyConfig cfg;
    port_dbg_menu_get_sky_config(&cfg);
    cfg.enabled = procedural_sky;
    cfg.shadow_mode = shadow_mode;
    port_dbg_menu_set_sky_config(&cfg);
#endif
#ifdef ENABLE_DEBUG_MENU
    port_dbg_menu_set_ssgi_strength(ssgi ? 1.f : 0.f);
    port_dbg_menu_get_volumetric_fog();
    port_dbg_menu_set_volumetric_fog(volumetric_fog);
    port_dbg_menu_set_gtao(gtao);
    port_dbg_menu_set_env_cubemap(env_cubemap);
#endif
    return 1;
}


typedef struct SceneOption {
    int category, row;
} SceneOption;

/* Presentation order only. The original option IDs still own validation and live updates. */
static const SceneOption scene_display_options[] = {
    {2, SCENE_DISPLAY_FULLSCREEN}, {2, SCENE_DISPLAY_ASPECT}, {2, SCENE_DISPLAY_VSYNC},
    {2, SCENE_DISPLAY_FPS}, {2, SCENE_DISPLAY_WIDTH}, {2, SCENE_DISPLAY_HEIGHT},
    {2, SCENE_DISPLAY_HUD}, {2, SCENE_DISPLAY_MENU_SCENE},
    {2, SCENE_DISPLAY_LANGUAGE}
};
static const SceneOption scene_rendering_options[] = {
    {2, SCENE_DISPLAY_SCALE}, {2, SCENE_DISPLAY_UPSCALER}, {2, SCENE_DISPLAY_UPSCALE_PRESET},
    {2, SCENE_DISPLAY_DLSS_MODEL}, {2, SCENE_DISPLAY_FSR_SHARPNESS}, {2, SCENE_DISPLAY_ANISOTROPY},
    {2, SCENE_DISPLAY_FRAME_GENERATION}, {2, SCENE_DISPLAY_INTERPOLATION}
};
static const SceneOption scene_graphics_options[] = {
    {4, SCENE_GFX_PRESET}
};
static const SceneOption scene_shadows_options[] = {
    {4, SCENE_GFX_SHADOW_MODE}, {4, SCENE_GFX_SHADOW_SIZE}, {4, SCENE_GFX_SHADOW_DISTANCE}
};
static const SceneOption scene_lighting_options[] = {
    {4, SCENE_GFX_GTAO}, {4, SCENE_GFX_SSGI}, {4, SCENE_GFX_LOCAL_LIGHTS},
    {4, SCENE_GFX_CUBEMAP}
};
static const SceneOption scene_post_options[] = {
    {4, SCENE_GFX_POST}, {4, SCENE_GFX_BLOOM}, {4, SCENE_GFX_EMISSIVE_GLOW}, {4, SCENE_GFX_LIGHT_GLARE}
};
static const SceneOption scene_weather_options[] = {
    {4, SCENE_GFX_SKY}, {4, SCENE_GFX_CLOUD_QUALITY}, {4, SCENE_GFX_ZI_SKY},
    {2, SCENE_DISPLAY_RAIN}, {4, SCENE_GFX_FOG}, {4, SCENE_GFX_FOG_STEPS},
    {4, SCENE_GFX_FOG_TEMPORAL}, {4, SCENE_GFX_FOG_RESOLUTION}, {4, SCENE_GFX_FOG_GODRAYS}
};

int port_menu_setting_count(int tab)
{
    switch (tab) {
    case PORT_CONFIG_AUDIO: return 2;
    case PORT_CONFIG_GAMEPLAY: return 0; /* Owned by the game rules menu. */
    case PORT_CONFIG_DISPLAY: return COUNT(scene_display_options);
    case PORT_CONFIG_RENDERING: return COUNT(scene_rendering_options);
    case PORT_CONFIG_GRAPHICS: return COUNT(scene_graphics_options);
    case PORT_CONFIG_SHADOWS: return COUNT(scene_shadows_options);
    case PORT_CONFIG_LIGHTING: return COUNT(scene_lighting_options);
    case PORT_CONFIG_POST: return COUNT(scene_post_options);
    case PORT_CONFIG_WEATHER: return COUNT(scene_weather_options);
    case PORT_CONFIG_CONTROLS: return 18;
    case PORT_CONFIG_MODS: return port_mod_count() + 2;
    default: return 0;
    }
}

static SceneOption scene_option(int tab, int row)
{
    switch (tab) {
    case PORT_CONFIG_AUDIO: return (SceneOption){0, row};
    case PORT_CONFIG_DISPLAY: return scene_display_options[row];
    case PORT_CONFIG_RENDERING: return scene_rendering_options[row];
    case PORT_CONFIG_GRAPHICS: return scene_graphics_options[row];
    case PORT_CONFIG_SHADOWS: return scene_shadows_options[row];
    case PORT_CONFIG_LIGHTING: return scene_lighting_options[row];
    case PORT_CONFIG_POST: return scene_post_options[row];
    case PORT_CONFIG_WEATHER: return scene_weather_options[row];
    case PORT_CONFIG_CONTROLS: return (SceneOption){3, row};
    case PORT_CONFIG_MODS: return (SceneOption){5, row};
    default: return (SceneOption){1, row};
    }
}

int port_menu_setting_is_rain(int tab, int row)
{
    return tab == PORT_CONFIG_WEATHER && row >= 0 && row < COUNT(scene_weather_options) &&
           scene_weather_options[row].category == 2 && scene_weather_options[row].row == SCENE_DISPLAY_RAIN;
}

static void get_scene_option(int tab, int row, PortMenuSetting *o)
{
    static const char *const display[] = {"RENDER SCALE", "ASPECT RATIO", "FULLSCREEN", "VSYNC",
        "MAX FPS", "FRAME INTERPOLATION", "RAIN", "MENU SCENE", "WINDOW WIDTH", "WINDOW HEIGHT"};
    static const char *const display_desc[] = {
        "Internal rendering resolution. Applied at the next render boundary.", "Picture shape. Applied at the next render boundary.",
        "Switch between fullscreen and a desktop window.", "Synchronize presentation to the display.",
        "Presentation limit without VSync. 0 uses the display refresh rate.",
        "Blend game frames for smoother presentation.", "Vanilla rain, enhanced rain, or no rain.",
        "Use the sunset main menu after restarting the game.",
        "Desktop window width in pixels (retained while fullscreen).", "Desktop window height in pixels (retained while fullscreen)."};
    static const char *const enhanced[] = {"VOLUMETRIC FOG", "FOG STEPS", "GTAO", "ENV CUBEMAP",
        NULL, "POST FX", "SHADOW MAP SIZE", "CSM DISTANCE", "SHADOW MODE", "PROCEDURAL SKY",
        NULL, "PLANET ZI SKY", "CLOUD QUALITY", "BLOOM", "FOG TEMPORAL", "FOG RESOLUTION", "FOG LIGHT SHAFTS", "EMISSIVE GLOW", "LIGHT GLARE"};
    static const char *const enhanced_desc[] = {
        "Volumetric height fog in the 3D menu and supported battles.",
        "Samples per fog ray. More steps improve quality at a GPU cost.",
        "Contact ambient occlusion in supported scenes.", "Reflect the environment on supported materials.",
        NULL,
        "Enable the renderer post-processing pass.", "Reallocate the shadow atlas at the next render boundary.",
        "Maximum cascaded-shadow distance in world units.",
        "Choose automatic, disabled or cascaded sun shadows.",
        "Computed sky, sun and clouds in battles; also feeds reflections.",
        NULL,
        "Planet Zi skies with warm horizons and moons visible through gaps in the clouds.",
        "Higher quality renders clouds in more detail and refreshes them more often.",
        "Soft glow from bright pixels. Costs a small post-processing pass.",
        "Stabilize volumetric fog between frames to reduce banding and flicker.",
        "Choose Half for sharper fog or Quarter for better performance.",
        "Soft sun shafts in fog. At HIGH cloud quality it uses the existing cloud layer for light and shadow.",
        "Soft halo from Zoid visors, lights and eyes. Reuses the existing bloom chain; scene bloom remains unchanged.",
        "Star streaks from very bright points (sun, visors, explosions). Runs after the bloom prefilter at quarter resolution; OFF keeps the current image and allocates nothing."};
    *o = (PortMenuSetting){0};
    o->kind = PORT_SETTING_TOGGLE;
    int v = 0;
    if (tab == 0) {
        o->label = row ? "VOICE LANGUAGE" : "MUTE";
        o->description = row ? "English / Japanese voices for standalone Battle Legends; VS III is unaffected."
                             : "Silence the port's final audio mix.";
        v = row ? voice_jp : g_port.mute;
        if (row) { o->kind = PORT_SETTING_CHOICE; snprintf(o->value, sizeof o->value, "%s", v ? "JAPANESE" : "ENGLISH"); return; }
    } else if (tab == 1) {
        o->label = "Game options arrive in the next update";
        o->description = "Vanilla system-save options are not changed by this screen.";
        o->kind = PORT_SETTING_DISABLED;
        return;
    } else if (tab == 2) {
        if (row == SCENE_DISPLAY_LANGUAGE) {
            o->label = "LANGUAGE";
            o->description = "Interface language. AUTO follows the disc text.";
            o->kind = PORT_SETTING_CHOICE;
            snprintf(o->value, sizeof o->value, "%s", port_locale_name());
            return;
        }
        if (row == SCENE_DISPLAY_DLSS_MODEL) {
            o->label = "DLSS MODEL";
            o->description = "DLSS SR model preference. AUTO uses the driver default for each quality level.";
            o->kind = upscaler == PORT_UPSCALE_DLSS ? PORT_SETTING_CHOICE : PORT_SETTING_DISABLED;
            snprintf(o->value, sizeof o->value, "%s", dlss_models[port_config_dlss_model()]);
            return;
        }
        if (row == SCENE_DISPLAY_UPSCALER) {
            o->label = "UPSCALING";
            o->description = "Switch upscalers live in Vulkan. Switching from SDL GPU to Vulkan requires a restart.";
            o->kind = PORT_SETTING_CHOICE;
            int restart;
            snprintf(o->value, sizeof o->value, "%s", port_pc_option_value(PC_OPTION_UPSCALER, &restart));
            o->restart = restart;
            return;
        }
        if (row == SCENE_DISPLAY_UPSCALE_PRESET) {
            o->label = "UPSCALE QUALITY";
            o->description = "Temporal reconstruction quality preset. Applied immediately.";
            o->kind = upscaler == PORT_UPSCALE_FXAA ? PORT_SETTING_DISABLED : PORT_SETTING_CHOICE;
            int restart;
            snprintf(o->value, sizeof o->value, "%s", port_pc_option_value(PC_OPTION_UPSCALE_PRESET, &restart));
            o->restart = restart;
            return;
        }
        if (row == SCENE_DISPLAY_FSR_SHARPNESS) {
            o->label = "FSR SHARPNESS";
            o->description = "RCAS sharpening after FSR 3.1 reconstruction. 0 turns it off; DLSS and XeSS ignore it.";
            o->kind = has_fsr_runtime ? PORT_SETTING_SLIDER : PORT_SETTING_DISABLED;
            o->fraction = SDL_clamp(fsr_sharpness, 0.0f, 1.0f);
            snprintf(o->value, sizeof o->value, "%.2f", fsr_sharpness);
            return;
        }
        if (row == SCENE_DISPLAY_ANISOTROPY) {
            o->label = "ANISOTROPIC FILTER";
            o->description = "Sharpen linear-filtered mipmapped or wrapping textures. Applied immediately.";
            o->kind = PORT_SETTING_CHOICE;
            int restart;
            snprintf(o->value, sizeof o->value, "%s", port_pc_option_value(PC_OPTION_ANISOTROPY, &restart));
            o->restart = restart;
            return;
        }
        if (row == SCENE_DISPLAY_FRAME_GENERATION) {
            o->label = "FRAME GENERATION";
            o->description = "Generate one intermediate frame with FSR 3.1 on Vulkan. Switching rebuilds the swapchain.";
            o->kind = has_fsr_runtime ? PORT_SETTING_CHOICE : PORT_SETTING_DISABLED;
            int restart;
            snprintf(o->value, sizeof o->value, "%s", port_pc_option_value(PC_OPTION_FRAME_GENERATION, &restart));
            o->restart = restart;
            return;
        }
        if (row == 0) {
            o->label = "HUD PALETTE";
            o->palette_preview = 1;
            o->description = "Choose the colors of the battle HUD and menus. Takes effect immediately.";
            o->kind = PORT_SETTING_CHOICE;
            snprintf(o->value, sizeof o->value, "%s", hud_palette_names[port_config_hud_palette()]);
            return;
        }
        --row;
        o->label = display[row]; o->description = display_desc[row];
        o->restart = row == 7;
        if (row < 2) { int restart; o->kind = PORT_SETTING_CHOICE;
            snprintf(o->value, sizeof o->value, "%s", port_pc_option_value(row, &restart)); return; }
        if (row == 2) v = g_port.fullscreen;
        if (row == 3) v = g_port.vsync;
        if (row == 5) v = g_port.interpolate;
        if (row == 7) v = menu_scene;
        if (row == 4 || row >= 8) {
            o->kind = PORT_SETTING_SLIDER;
            v = row == 4 ? g_port.max_fps : row == 8 ? g_port.window_w : g_port.window_h;
            o->fraction = SDL_clamp(v / (row == 4 ? 360.f : 3840.f), 0.f, 1.f);
            if (row == 4 && v == 0)
                snprintf(o->value, sizeof o->value, "UNLIMITED");
            else
                snprintf(o->value, sizeof o->value, "%d", v);
            return;
        }
        if (row == 6) { o->kind = PORT_SETTING_CHOICE;
            snprintf(o->value, sizeof o->value, "%s", g_port.rain_mode == 0 ? "VANILLA" : g_port.rain_mode == 1 ? "ENHANCED" : "OFF"); return; }
    } else if (tab == 3) {
        o->description = "A: press a key or pad button to bind. Escape cancels; duplicate bindings swap.";
        if (row == 0) { o->label = "ICON STYLE"; o->kind = PORT_SETTING_CHOICE;
            snprintf(o->value, sizeof o->value, "%s", port_input_icons_name(port_input_icons())); return; }
        if (row == 17) { o->label = "RESET DEFAULTS"; o->kind = PORT_SETTING_ACTION;
            o->description = "Restore all eight pad and eight keyboard bindings."; return; }
        static const char *const labels[] = {"PAD A", "PAD B", "PAD X", "PAD Y", "PAD Z", "PAD L", "PAD R", "PAD START",
            "KEY A", "KEY B", "KEY X", "KEY Y", "KEY Z", "KEY L", "KEY R", "KEY START"};
        o->label = labels[row-1]; o->kind = PORT_SETTING_BINDING;
        port_input_binding_text((row-1)%8, row <= 8, o->value, sizeof o->value);
        return;
    } else if (tab == 5) {
        static char labels[32][48];
        static char descriptions[32][256];
        int nmods = port_mod_count();
        if (row < 0) return;
        if (row < nmods) {
            PortModInfo info;
            o->kind = PORT_SETTING_TOGGLE;
            if (row < 32) {
                labels[row][0] = '\0';
                descriptions[row][0] = '\0';
            }
            if (!port_mod_get_info(row, &info)) {
                o->label = row < 32 ? labels[row] : "";
                o->description = row < 32 ? descriptions[row] : "";
                o->kind = PORT_SETTING_DISABLED;
                snprintf(o->value, sizeof o->value, "INVALID");
                return;
            }
            if (row < 32) {
                size_t i;
                for (i = 0; i + 1 < sizeof labels[row] && info.name[i]; ++i) {
                    unsigned char c = (unsigned char)info.name[i];
                    labels[row][i] = (c >= 'a' && c <= 'z') ? (char)(c - 'a' + 'A') : (char)c;
                }
                labels[row][i] = '\0';
                if (info.error[0]) {
                    snprintf(descriptions[row], sizeof descriptions[row], "%s", info.error);
                } else {
                    int used = snprintf(descriptions[row], sizeof descriptions[row],
                        "v%s by %s, game %s", info.version, info.author, info.game);
                    if (used < 0) used = 0;
                    if (info.has_loadouts && (size_t)used < sizeof descriptions[row])
                        used += snprintf(descriptions[row] + used, sizeof descriptions[row] - (size_t)used, " loadouts");
                    if (info.has_stats && used >= 0 && (size_t)used < sizeof descriptions[row])
                        used += snprintf(descriptions[row] + used, sizeof descriptions[row] - (size_t)used, " stats");
                    if (info.has_textures && used >= 0 && (size_t)used < sizeof descriptions[row])
                        used += snprintf(descriptions[row] + used, sizeof descriptions[row] - (size_t)used, " textures");
                    if (info.has_script && used >= 0 && (size_t)used < sizeof descriptions[row])
                        snprintf(descriptions[row] + used, sizeof descriptions[row] - (size_t)used, " script");
                }
                o->label = labels[row];
                o->description = descriptions[row];
            } else {
                o->label = "";
                o->description = "";
            }
            if (!info.valid) {
                o->kind = PORT_SETTING_DISABLED;
                snprintf(o->value, sizeof o->value, "INVALID");
            } else if (!info.compatible) {
                o->kind = PORT_SETTING_DISABLED;
                snprintf(o->value, sizeof o->value, "WRONG GAME");
            } else {
                snprintf(o->value, sizeof o->value, "%s", info.enabled ? "ON" : "OFF");
            }
            return;
        }
        if (row == nmods) {
            o->label = "ALLOW SAVES WITH MODS";
            o->description = "Lets saves be written while mods that change loadouts or stats are active.";
            snprintf(o->value, sizeof o->value, "%s", port_mod_allow_saves() ? "ON" : "OFF");
        } else if (row == nmods + 1) {
            o->label = "OPEN MODS FOLDER";
            o->description = "Opens the mods folder in the file explorer.";
            o->kind = PORT_SETTING_ACTION;
        }
        return;
    } else {
        if (row == 11) {
            o->label = "PLANET ZI SKY";
            o->description = enhanced_desc[row];
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
            snprintf(o->value, sizeof o->value, "%s", zi_sky ? "ON" : "OFF");
#else
            o->kind = PORT_SETTING_DISABLED;
            snprintf(o->value, sizeof o->value, "UNAVAILABLE");
#endif
            return;
        }
        if (row == SCENE_GFX_PRESET) {
            int p = graphics_profile();
            o->label = "GRAPHICS PRESET";
            o->kind = PORT_SETTING_CHOICE;
            o->description = "Sets effects, shadows and sky. Resolution and upscaling stay unchanged.";
#ifdef __ANDROID__
            if (p == GRAPHICS_ANDROID)
                o->description = "Targets 60 FPS with a 384p world, 720p HUD and Planet Zi sky.";
#endif
            snprintf(o->value, sizeof o->value, "%s", p < 0 ? "CUSTOM" : graphics_names[p]);
            return;
        }
        if (row == SCENE_GFX_SSGI) {
            o->label = "INDIRECT LIGHT (SSGI)";
            o->kind = PORT_SETTING_CHOICE;
            o->description = "TEMPORAL combines indirect light across frames using motion and depth. Requires POST FX.";
            snprintf(o->value, sizeof o->value, "%s", ssgi_names[ssgi]);
            return;
        }
        if (row == SCENE_GFX_LOCAL_LIGHTS) {
            o->label = "VOLUMETRIC LIGHTS";
            o->description = "Scatter light through the air around explosions and burning wrecks. Requires POST FX.";
            snprintf(o->value, sizeof o->value, "%s", local_lights ? "ON" : "OFF");
            return;
        }
        o->label = enhanced[row];
        o->description = enhanced_desc[row];
        if (row == SCENE_GFX_CLOUD_QUALITY) {
            o->kind = PORT_SETTING_CHOICE;
            snprintf(o->value, sizeof o->value, "%s", cloud_quality_names[cloud_quality]);
            return;
        }
        if (row == SCENE_GFX_BLOOM) { v = bloom; goto graphics_toggle; }
        if (row == SCENE_GFX_EMISSIVE_GLOW) {
            o->kind = PORT_SETTING_CHOICE;
            snprintf(o->value, sizeof o->value, "%s", emissive_glow_names[emissive_glow]);
            return;
        }
        if (row == SCENE_GFX_LIGHT_GLARE) {
            o->kind = PORT_SETTING_CHOICE;
            snprintf(o->value, sizeof o->value, "%s", light_glare_names[light_glare]);
            return;
        }
        if (row == SCENE_GFX_FOG_TEMPORAL) { v = volfog_temporal; goto graphics_toggle; }
        if (row == SCENE_GFX_FOG_GODRAYS) { v = fog_godrays; goto graphics_toggle; }
        if (row == SCENE_GFX_FOG_RESOLUTION) {
            o->kind = PORT_SETTING_CHOICE;
            snprintf(o->value, sizeof o->value, "%s", volfog_divisor == 2 ? "HALF" : "QUARTER");
            return;
        }
        if (row == 8) {
            o->kind = PORT_SETTING_CHOICE;
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
            static const char *const names[] = {"VANILLA / AUTO", "OFF", "DEBUG", "CSM"};
            PortDbgSkyConfig cfg;
            port_dbg_menu_get_sky_config(&cfg);
            snprintf(o->value, sizeof o->value, "%s", names[SDL_clamp(cfg.shadow_mode, 0, 3)]);
#else
            o->kind = PORT_SETTING_DISABLED;
            snprintf(o->value, sizeof o->value, "UNAVAILABLE");
#endif
            return;
        }
        if (row == 9) {
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
            v = port_dbg_menu_sky_enabled();
#else
            o->kind = PORT_SETTING_DISABLED;
            snprintf(o->value, sizeof o->value, "UNAVAILABLE");
            return;
#endif
            snprintf(o->value, sizeof o->value, "%s", v ? "ON" : "OFF");
            return;
        }
        int values[] = {volumetric_fog, volfog_steps, gtao, env_cubemap, 0, post_fx, shadow_map_size, (int)csm_distance};
        v = values[row];
        if (row == 1 || row == 7) { o->kind = PORT_SETTING_SLIDER;
            o->fraction = row == 1 ? (v-16)/48.f : SDL_clamp(v/2000.f, 0.f, 1.f);
            snprintf(o->value, sizeof o->value, "%d", v); return; }
        if (row == 6) { o->kind = PORT_SETTING_CHOICE; snprintf(o->value, sizeof o->value, "%d", v); return; }
graphics_toggle:
        snprintf(o->value, sizeof o->value, "%s", v ? "ON" : "OFF");
        return;
    }
    snprintf(o->value, sizeof o->value, "%s", v ? "ON" : "OFF");
}

void port_menu_setting_get(int tab, int row, PortMenuSetting *o)
{
    if (row < 0 || row >= port_menu_setting_count(tab)) {
        *o = (PortMenuSetting){ .label = "", .kind = PORT_SETTING_DISABLED };
        return;
    }
    const SceneOption option = scene_option(tab, row);
    get_scene_option(option.category, option.row, o);
}

static int menu_setting_change(int tab, int row, int dir, int confirm)
{
    if (tab == 1) return 0;
    if (tab == 3) {
        if (row == 0) port_input_set_icons((port_input_icons()+dir+6)%6);
        else if (!confirm) return 0;
        else if (row == 17) port_input_reset_bindings();
        else port_input_listen((row-1)%8);
        return 1;
    }
    if (tab == 0) {
        if (row) voice_jp = !voice_jp;
        else {
            extern void port_audio_set_mute(int on);
            g_port.mute = !g_port.mute;
            port_audio_set_mute(g_port.mute);
        }
        return 1;
    }
    if (tab == 2) {
        if (row < 2) return port_pc_option_change(row, dir);
        if (row == 2) g_port.fullscreen = !g_port.fullscreen;
        if (row == 3) g_port.vsync = !g_port.vsync;
        if (row == 4) { int old = g_port.max_fps; g_port.max_fps = SDL_clamp(old+dir*30, 0, 360); return old != g_port.max_fps; }
        if (row == 5) g_port.interpolate = !g_port.interpolate;
        if (row == 6) g_port.rain_mode = (g_port.rain_mode+dir+3)%3;
        if (row == 7) menu_scene = !menu_scene;
        if (row >= 8) { int *p = row == 8 ? &g_port.window_w : &g_port.window_h;
            int old = *p; *p = SDL_clamp(old+dir*80, 480, 3840); return old != *p; }
    } else {
        if (tab == 4 && row == SCENE_GFX_LOCAL_LIGHTS) {
            local_lights = !local_lights;
            return 1;
        }
        if (tab == 4 && row == SCENE_GFX_SSGI) {
            ssgi = (ssgi + (confirm ? 1 : dir) + COUNT(ssgi_names)) % COUNT(ssgi_names);
#ifdef ENABLE_DEBUG_MENU
            port_dbg_menu_set_ssgi_strength(ssgi ? 1.f : 0.f);
#endif
            return 1;
        }
        if (tab == 4 && row == SCENE_GFX_PRESET)
            return step_graphics_profile(confirm ? 1 : dir);
        if (tab == 4 && row == 11) {
#ifdef ENABLE_DEBUG_MENU
            zi_sky = !zi_sky;
            return 1;
#else
            return 0;
#endif
        }
        if (row == SCENE_GFX_CLOUD_QUALITY) {
            int old = cloud_quality;
            cloud_quality = (cloud_quality + dir + 4) % 4;
            return old != cloud_quality;
        }
        if (row == SCENE_GFX_BLOOM) { bloom = !bloom; return 1; }
        if (row == SCENE_GFX_EMISSIVE_GLOW) {
            int old = emissive_glow;
            emissive_glow = (emissive_glow + dir + 4) % 4;
            return old != emissive_glow;
        }
        if (row == SCENE_GFX_LIGHT_GLARE) {
            int old = light_glare;
            const int count = (int)SDL_arraysize(light_glare_keys);
            light_glare = (light_glare + dir + count) % count;
            return old != light_glare;
        }
        if (row == SCENE_GFX_FOG_TEMPORAL) { volfog_temporal = !volfog_temporal; return 1; }
        if (row == SCENE_GFX_FOG_GODRAYS) { fog_godrays = !fog_godrays; return 1; }
        if (row == SCENE_GFX_FOG_RESOLUTION) {
            volfog_divisor = volfog_divisor == 4 ? 2 : 4;
            return 1;
        }
        if (row == 0) {
            volumetric_fog = !volumetric_fog;
#ifdef ENABLE_DEBUG_MENU
            port_dbg_menu_get_volumetric_fog(); /* initialize before overriding */
            port_dbg_menu_set_volumetric_fog(volumetric_fog);
#endif
        }
        if (row == 1) {
            int old = volfog_steps;
            if (dir < 0)
                volfog_steps = old <= 16 ? 12 : SDL_max(16, old - 8);
            else
                volfog_steps = old == 12 ? 16 : SDL_min(64, old + 8);
            return old != volfog_steps;
        }
        if (row == 2) { gtao = !gtao;
#ifdef ENABLE_DEBUG_MENU
            port_dbg_menu_set_gtao(gtao);
#endif
        }
        if (row == 3) { env_cubemap = !env_cubemap;
#ifdef ENABLE_DEBUG_MENU
            port_dbg_menu_set_env_cubemap(env_cubemap);
#endif
        }
        if (row == 5) post_fx = !post_fx;
        if (row == SCENE_GFX_SHADOW_SIZE)
            shadow_map_size = shadow_choice(shadow_sizes, COUNT(shadow_sizes), shadow_map_size, confirm ? 1 : dir);
        if (row == 7) { float old = csm_distance; csm_distance = SDL_clamp(old+dir*100,100.f,2000.f); return old != csm_distance; }
        if (row == 8) {
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
            PortDbgSkyConfig cfg;
            port_dbg_menu_get_sky_config(&cfg);
            cfg.shadow_mode = shadow_choice(shadow_modes, COUNT(shadow_modes), cfg.shadow_mode, confirm ? 1 : dir);
            shadow_mode = cfg.shadow_mode;
            port_dbg_menu_set_sky_config(&cfg);
#else
            return 0;
#endif
        }
        if (row == 9) {
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
            PortDbgSkyConfig cfg;
            port_dbg_menu_get_sky_config(&cfg);
            cfg.enabled = !cfg.enabled;
            procedural_sky = cfg.enabled;
            port_dbg_menu_set_sky_config(&cfg);
#else
            return 0;
#endif
        }
    }
    return 1;
}

int port_menu_setting_change(int tab, int row, int dir, int confirm)
{
    if (row < 0 || row >= port_menu_setting_count(tab))
        return 0;
    const SceneOption option = scene_option(tab, row);
    tab = option.category;
    row = option.row;
    if (tab == 2) {
        if (row == SCENE_DISPLAY_LANGUAGE)
            return port_locale_step(confirm ? 1 : dir);
        if (row == SCENE_DISPLAY_DLSS_MODEL) {
            if (upscaler != PORT_UPSCALE_DLSS) return 0;
            int current = port_config_dlss_model();
            int next = (current + (confirm ? 1 : dir) + PORT_DLSS_COUNT) % PORT_DLSS_COUNT;
            if (next == current) return 0;
            port_config_set_dlss_model(next);
            return 1;
        }
        if (row == SCENE_DISPLAY_UPSCALER) {
            if (confirm && !port_pc_option_can(PC_OPTION_UPSCALER, 1))
                dir = -upscaler;
            else if (confirm)
                dir = 1;
            return port_pc_option_change(PC_OPTION_UPSCALER, dir);
        }
        if (row == SCENE_DISPLAY_UPSCALE_PRESET) {
            if (confirm && !port_pc_option_can(PC_OPTION_UPSCALE_PRESET, 1))
                dir = -PORT_UPSCALE_PRESET_ULTRA;
            else if (confirm)
                dir = 1;
            return port_pc_option_change(PC_OPTION_UPSCALE_PRESET, dir);
        }
        if (row == SCENE_DISPLAY_FSR_SHARPNESS) {
            if (!has_fsr_runtime) return 0;
            if (confirm)
                dir = fsr_sharpness >= 0.999f ? -20 : 1;
            float next = SDL_clamp(fsr_sharpness + (float)dir * 0.05f, 0.0f, 1.0f);
            if (next == fsr_sharpness)
                return 0;
            fsr_sharpness = next;
            return 1;
        }
        if (row == SCENE_DISPLAY_ANISOTROPY) {
            if (confirm && !port_pc_option_can(PC_OPTION_ANISOTROPY, 1))
                dir = -(int)SDL_arraysize(anisotropy_values) + 1;
            else if (confirm)
                dir = 1;
            return port_pc_option_change(PC_OPTION_ANISOTROPY, dir);
        }
        if (row == SCENE_DISPLAY_FRAME_GENERATION) {
            if (confirm)
                dir = SDL_GetAtomicInt(&fsr_preference) ? -1 : 1;
            return port_pc_option_change(PC_OPTION_FRAME_GENERATION, dir);
        }
        if (row == 0) {
            if (confirm)
                dir = port_config_hud_palette() == PORT_HUD_PALETTE_DEFAULT ? 1 : -1;
            return port_pc_option_change(PC_OPTION_HUD_PALETTE, dir);
        }
        --row;
    }
    if (tab == 5) {
        int nmods = port_mod_count();
        if (row < 0) return 0;
        if (row < nmods) return port_mod_toggle(row) ? 1 : 0;
        if (row == nmods) return port_mod_set_allow_saves(!port_mod_allow_saves()) ? 1 : 0;
        if (row == nmods + 1 && confirm) {
            port_mod_open_folder();
            return 1;
        }
        return 0;
    }
    int changed = menu_setting_change(tab, row, dir, confirm);
    if (changed && (tab == 2 || tab == 4)) {
        extern void port_window_request_options(void);
#ifdef __ANDROID__
        const int was_mobile = port_config_android_profile();
#endif
        publish_live_options();
        /* Posting only: caller holds the menu lock. Never wait for the owner. */
        if (tab == 4 && (
#ifdef __ANDROID__
                         was_mobile != port_config_android_profile() ||
#endif
                         row == SCENE_GFX_SHADOW_MODE || row == SCENE_GFX_SHADOW_SIZE ||
                         row == SCENE_GFX_PRESET || row == SCENE_GFX_CLOUD_QUALITY ||
                         row == SCENE_GFX_FOG_RESOLUTION))
            request_render_options();
        if (tab == 2) port_window_request_options();
    }
    return changed;
}
