/* Game-thread snapshot publisher & command executor. */

#include "types.h"
#include "game_zoid_data.h"
#include "game_part_data.h"
#include "map_info.h"
#include "../src/port_game.h"
#include "../src/localization.h"
#include "../src/port_debug.h"
#include "../include/port_debug_menu_bridge.h"
#include "../src/mod/mod_api.h"
#include "../src/mod/mod_lua.h"
#include "game_api_internal.h"
#include "../include/port_drift.h"

#define DBG_ZOID_DATA_MAX 300
#define DBG_PART_DATA_MAX 451

extern MapInfo mgI;
extern s32 nowStage;
extern char *getenv(const char *name);
extern float strtof(const char *text, char **end);
extern const char *stagename_mis[73];
extern void HSD_AudioSFXKeyOffAll(void);
extern void sPadAll(void);
extern s32 SeOn(s32 id);
extern void TEA_VoiceOn(u8 character, s16 voice);
extern void TEA_VoiceOff(void);
extern int zoid_rt_apply_battle_loadout(int type, int field, int value);
extern int zoid_rt_apply_battle_stat(int type, int field, int value);
extern void port_log(const char *fmt, ...);

#ifndef ENABLE_DEBUG_MENU
/* The game API is always linked; these debug-UI hooks stay inert without the UI. */
int camera_rt_freecam_set(int enable) { (void)enable; return 0; }
void camera_rt_freecam_input(float fwd, float right, float up, float dyaw, float dpitch)
{
    (void)fwd; (void)right; (void)up; (void)dyaw; (void)dpitch;
}
void camera_rt_freecam_set_fov(float fov) { (void)fov; }
void camera_rt_freecam_apply(void *cam) { (void)cam; }
void camera_rt_freecam_read(int *active, float eye[3], float *yaw, float *pitch, float *fov)
{
    int i;
    if (active) *active = 0;
    if (eye) for (i = 0; i < 3; i++) eye[i] = 0.0f;
    if (yaw) *yaw = 0.0f;
    if (pitch) *pitch = 0.0f;
    if (fov) *fov = 60.0f;
}
void grd_rt_apply_ambient(void) {}
#endif

int g_battle_visual_active = 0;
static int g_in_battle = 0;
static int g_applying_battle_loadouts;
static int g_applying_battle_stats;
static int g_invincible = 0;
static int g_freeze_time = 0;
static int g_ai_disabled = 0;
int g_debug_paused = 0;
static int g_step_frames = 0;
static int g_pause_sfx_silenced = 0;
static int g_show_hitboxes = 0;
static int g_show_part_hitboxes = 1;
static int g_show_target_lines = 0;
static int g_catalog_published = 0;

static int g_vfx_stress_active = 0;
static int g_vfx_stress_rate = 4;
static int g_vfx_stress_random = 1;
static int g_vfx_stress_mute_sfx = 1;
static int g_vfx_stress_effect_id = 1;
static float g_vfx_stress_radius = 45.0f;
static float g_vfx_stress_dist = 55.0f;
static unsigned int g_vfx_stress_rng = 0x2468ACE1u;

/* Deterministic Zoid-death explosion + smoke hook (ZOIDS_VFX_DEATH_TEST).
   Always built so release captures can compare the same frame across renderer settings. */
#define VFX_DEATH_TEST_FIRST_FRAME 120
static int g_vfx_death_test_parsed = 0;
static int g_vfx_death_test_active = 0;
static int g_vfx_death_test_period = 0;
static float g_vfx_death_test_dist = 55.0f;
static int g_vfx_death_test_frame = 0;

static void vfx_death_test_parse(void)
{
    const char *value = getenv("ZOIDS_VFX_DEATH_TEST");
    char *end;
    float period;
    float dist = 55.0f;
    int ok = 0;

    g_vfx_death_test_parsed = 1;
    if (!value || !*value)
        return;
    period = strtof(value, &end);
    if (end == value || !(period >= 1.0f) || period > 1000000.0f)
        return;
    if (*end == ',') {
        const char *dist_text = end + 1;
        if (!*dist_text)
            return;
        dist = strtof(dist_text, &end);
        if (end == dist_text || *end != '\0' || !(dist >= 0.0f))
            return;
        if (dist > 300.0f)
            dist = 300.0f;
        ok = 1;
    } else if (*end == '\0') {
        ok = 1;
    }
    if (!ok)
        return;
    g_vfx_death_test_period = (int)period;
    if (g_vfx_death_test_period < 1)
        g_vfx_death_test_period = 1;
    g_vfx_death_test_dist = dist;
    g_vfx_death_test_active = 1;
    port_log("vfx death test: active (period %d frames, distance %.1f)\n",
             g_vfx_death_test_period, g_vfx_death_test_dist);
}

static void run_vfx_death_test_tick(void)
{
    int frame;
    if (!g_vfx_death_test_parsed)
        vfx_death_test_parse();
    if (!g_vfx_death_test_active || !g_in_battle || g_debug_paused)
        return;
    frame = g_vfx_death_test_frame++;
    if (frame < VFX_DEATH_TEST_FIRST_FRAME)
        return;
    if ((frame - VFX_DEATH_TEST_FIRST_FRAME) % g_vfx_death_test_period != 0)
        return;
    /* Same pair as ZoidActDead(): explosion 105 (mode 2) then smoke 47 (mode 3). */
    effect_rt_set_mute_sfx(1);
    zoid_rt_spawn_effect_offset(105, g_vfx_death_test_dist, 0.0f, 0.0f, 0.0f, 0);
    zoid_rt_spawn_effect_offset(47, g_vfx_death_test_dist, 0.0f, 0.0f, 0.0f, 0);
    effect_rt_set_mute_sfx(0);
}

/* Deterministic footstep probe (ZOIDS_VFX_FOOT_TEST="P" or "P,N").
   Every P battle frames from frame 120 it drops N synthetic foot contacts
   around player Zoid 0, so a capture can measure the game's effect 56 puff
   against the port's footstep-fed dust. Always built. */
#define VFX_FOOT_TEST_FIRST_FRAME 120
static int g_vfx_foot_test_parsed = 0;
static int g_vfx_foot_test_active = 0;
static int g_vfx_foot_test_period = 0;
static int g_vfx_foot_test_count = 2;
static int g_vfx_foot_test_frame = 0;
static unsigned int g_vfx_foot_test_rng = 0x13579BDFu;

/* Plain LCG: reproducible across runs and renderer settings. The top 24 bits
   give a uniform draw in [0, 1) without touching the sign bit. */
static float vfx_foot_test_rand01(void)
{
    g_vfx_foot_test_rng = g_vfx_foot_test_rng * 1664525u + 1013904223u;
    return (float)(g_vfx_foot_test_rng >> 8) * (1.0f / 16777216.0f);
}

static void vfx_foot_test_parse(void)
{
    const char *value = getenv("ZOIDS_VFX_FOOT_TEST");
    char *end;
    float period;

    g_vfx_foot_test_parsed = 1;
    if (!value || !*value)
        return;
    period = strtof(value, &end);
    if (end == value || !(period >= 1.0f) || period > 1000000.0f)
        return;
    if (*end == ',') {
        const char *count_text = end + 1;
        float count;
        if (!*count_text)
            return;
        count = strtof(count_text, &end);
        if (end == count_text || *end != '\0' || !(count >= 1.0f))
            return;
        if (count > 16.0f)
            count = 16.0f;
        g_vfx_foot_test_count = (int)count;
        if (g_vfx_foot_test_count < 1)
            g_vfx_foot_test_count = 1;
    } else if (*end != '\0') {
        return;
    }
    g_vfx_foot_test_period = (int)period;
    if (g_vfx_foot_test_period < 1)
        g_vfx_foot_test_period = 1;
    g_vfx_foot_test_active = 1;
    port_log("vfx foot test: active (period %d frames, %d footsteps)\n",
             g_vfx_foot_test_period, g_vfx_foot_test_count);
}

static void run_vfx_foot_test_tick(void)
{
    int frame;
    int i;

    if (!g_vfx_foot_test_parsed)
        vfx_foot_test_parse();
    if (!g_vfx_foot_test_active || !g_in_battle || g_debug_paused)
        return;
    frame = g_vfx_foot_test_frame++;
    if (frame < VFX_FOOT_TEST_FIRST_FRAME)
        return;
    if ((frame - VFX_FOOT_TEST_FIRST_FRAME) % g_vfx_foot_test_period != 0)
        return;
    effect_rt_set_mute_sfx(1);
    for (i = 0; i < g_vfx_foot_test_count; i++) {
        float r = vfx_foot_test_rand01();
        float forward_dist = 45.0f + r * 20.0f;
        float ox, oz;
        r = vfx_foot_test_rand01();
        ox = (r - 0.5f) * 40.0f;
        r = vfx_foot_test_rand01();
        oz = (r - 0.5f) * 40.0f;
        zoid_rt_test_footstep(forward_dist, ox, oz);
    }
    effect_rt_set_mute_sfx(0);
}

static int copy_ascii_trimmed(char *dst, int dst_size, const char *src, int src_max)
{
    int n = 0;
    int i;
    if (!dst || dst_size <= 0)
        return 0;
    dst[0] = '\0';
    if (!src || src_max <= 0)
        return 0;
    for (i = 0; i < src_max && n < dst_size - 1; i++) {
        unsigned char c = (unsigned char)src[i];
        if (c == 0)
            break;
        if (c < 0x20 || c > 0x7E)
            break;
        dst[n++] = (char)c;
    }
    while (n > 0 && dst[n - 1] == ' ')
        n--;
    dst[n] = '\0';
    return n;
}

void zoid_rt_copy_name(int zoid_type, const char *fallback, char *dst, int dst_size)
{
    if (!dst || dst_size <= 0)
        return;
    dst[0] = '\0';
    if (zoid_type >= 0 && zoid_type < DBG_ZOID_DATA_MAX) {
        const char *translated = PORT_IS_VS3 ? port_name_translation("zoid", zoid_type, Tea_zoiddat[zoid_type].name, 0) : 0;
        if (translated && copy_ascii_trimmed(dst, dst_size, translated, dst_size)) return;
        if (copy_ascii_trimmed(dst, dst_size, Tea_zoiddat[zoid_type].name,
                               (int)sizeof(Tea_zoiddat[zoid_type].name)) > 0)
            return;
        if (copy_ascii_trimmed(dst, dst_size, Tea_zoiddat[zoid_type].model_name,
                               (int)sizeof(Tea_zoiddat[zoid_type].model_name)) > 0)
            return;
    }
    if (fallback)
        copy_ascii_trimmed(dst, dst_size, fallback, 32);
}

void part_rt_copy_name(int part_type, char *dst, int dst_size)
{
    if (!dst || dst_size <= 0)
        return;
    dst[0] = '\0';
    if (part_type >= 0 && part_type < DBG_PART_DATA_MAX) {
        if (copy_ascii_trimmed(dst, dst_size, Tea_partsdat[part_type].english_name,
                               (int)sizeof(Tea_partsdat[part_type].english_name)) > 0)
            return;
        if (copy_ascii_trimmed(dst, dst_size, Tea_partsdat[part_type].name,
                               (int)sizeof(Tea_partsdat[part_type].name)) > 0)
            return;
        copy_ascii_trimmed(dst, dst_size, Tea_partsdat[part_type].model_name,
                           (int)sizeof(Tea_partsdat[part_type].model_name));
    }
}

int part_rt_copy_model(int part_type, char *dst, int dst_size)
{
    if (!dst || dst_size <= 0)
        return 0;
    dst[0] = '\0';
    if (part_type <= 0 || part_type >= DBG_PART_DATA_MAX)
        return 0;
    return copy_ascii_trimmed(dst, dst_size, Tea_partsdat[part_type].model_name,
                              (int)sizeof(Tea_partsdat[part_type].model_name));
}

static void sync_overlay_flag(void)
{
    int active = g_in_battle && (g_show_hitboxes || g_show_target_lines);
    port_dbg_menu_set_overlay_active(active);
    if (!active)
        port_dbg_menu_overlay_clear();
}

static void drain_commands(void)
{
    PortDbgCmd cmd;
    while (port_dbg_menu_cmd_pop(&cmd)) {
        switch (cmd.kind) {
        case PORT_DBG_CMD_SET_HEALTH:
            if (g_in_battle)
                zoid_rt_set_health(cmd.zoid_idx, cmd.i0);
            break;
        case PORT_DBG_CMD_SET_ENERGY:
            if (g_in_battle)
                zoid_rt_set_energy(cmd.zoid_idx, cmd.i0);
            break;
        case PORT_DBG_CMD_SET_INVINCIBLE:
#ifdef ENABLE_DEBUG_MENU
            g_invincible = cmd.i0 ? 1 : 0;
            if (g_invincible && g_in_battle)
                zoid_rt_apply_invincible();
#endif
            break;
        case PORT_DBG_CMD_SET_FREEZE_TIME:
            g_freeze_time = cmd.i0 ? 1 : 0;
            break;
        case PORT_DBG_CMD_SET_AI_DISABLED:
            g_ai_disabled = cmd.i0 ? 1 : 0;
            break;
        case PORT_DBG_CMD_TELEPORT_P1:
            if (g_in_battle)
                zoid_rt_teleport_p1(cmd.f[0], cmd.f[1], cmd.f[2], cmd.i0);
            break;
        case PORT_DBG_CMD_SET_PAUSE:
            if (g_in_battle) {
                g_debug_paused = cmd.i0 ? 1 : 0;
                g_step_frames = 0;
                if (!g_debug_paused)
                    g_pause_sfx_silenced = 0;
            }
            break;
        case PORT_DBG_CMD_STEP_FRAME:
            if (g_in_battle) {
                int n = cmd.i0 > 0 ? cmd.i0 : 1;
                if (n > 60)
                    n = 60;
                g_debug_paused = 1;
                g_step_frames += n;
            }
            break;
        case PORT_DBG_CMD_FREECAM_ENABLE:
            if (g_in_battle) {
                int active = camera_rt_freecam_set(cmd.i0 ? 1 : 0);
                port_dbg_menu_set_freecam_active(active);
            } else {
                camera_rt_freecam_set(0);
                port_dbg_menu_set_freecam_active(0);
            }
            break;
        case PORT_DBG_CMD_FREECAM_INPUT:
            if (g_in_battle)
                camera_rt_freecam_input(cmd.f[0], cmd.f[1], cmd.f[2], cmd.f2[0], cmd.f2[1]);
            break;
        case PORT_DBG_CMD_FREECAM_FOV:
            if (g_in_battle)
                camera_rt_freecam_set_fov(cmd.f[0]);
            break;
        case PORT_DBG_CMD_SET_OVERLAY:
            g_show_hitboxes = cmd.i0 ? 1 : 0;
            g_show_part_hitboxes = cmd.i1 ? 1 : 0;
            g_show_target_lines = cmd.i2 ? 1 : 0;
            sync_overlay_flag();
            break;
        case PORT_DBG_CMD_BGM_PLAY:
            audio_rt_play_bgm(cmd.i0);
            break;
        case PORT_DBG_CMD_BGM_STOP:
            audio_rt_play_bgm(-1);
            break;
        case PORT_DBG_CMD_SFX_PLAY:
            if (cmd.i0 >= 0 && cmd.i0 < 357)
                SeOn(cmd.i0);
            break;
        case PORT_DBG_CMD_SFX_STOP:
            HSD_AudioSFXKeyOffAll();
            break;
        case PORT_DBG_CMD_VOICE_PLAY:
            if (cmd.i0 >= 0 && cmd.i0 <= 255 && cmd.i1 >= 0 && cmd.i1 <= 99)
                TEA_VoiceOn((u8)cmd.i0, (s16)cmd.i1);
            break;
        case PORT_DBG_CMD_VOICE_STOP:
            TEA_VoiceOff();
            break;
        case PORT_DBG_CMD_EFFECT_SPAWN:
            if (g_in_battle)
                zoid_rt_spawn_effect(cmd.i0, cmd.i1, cmd.f[0]);
            break;
        case PORT_GAME_CMD_EFFECT_SPAWN_AT:
            if (g_in_battle && cmd.i0 >= 1 && cmd.i0 <= 135)
                zoid_rt_spawn_effect_at(cmd.i0, cmd.f[0], cmd.f[1], cmd.f[2]);
            break;
        case PORT_DBG_CMD_EFFECT_CLEAR_ALL:
            if (g_in_battle)
                effect_rt_clear_all();
            break;
        case PORT_DBG_CMD_VFX_STRESS:
            g_vfx_stress_active = (g_in_battle && cmd.i0) ? 1 : 0;
            g_vfx_stress_rate = cmd.i1 < 1 ? 1 : (cmd.i1 > 20 ? 20 : cmd.i1);
            g_vfx_stress_random = (cmd.i2 & 1) ? 1 : 0;
            g_vfx_stress_mute_sfx = (cmd.i2 & 2) ? 1 : 0;
            g_vfx_stress_effect_id = (cmd.zoid_idx >= 1 && cmd.zoid_idx < 136) ? cmd.zoid_idx : 1;
            g_vfx_stress_radius = cmd.f[0] < 5.0f ? 5.0f : (cmd.f[0] > 160.0f ? 160.0f : cmd.f[0]);
            g_vfx_stress_dist = cmd.f[1] < 0.0f ? 0.0f : (cmd.f[1] > 160.0f ? 160.0f : cmd.f[1]);
            break;
        case PORT_DBG_CMD_LOADOUT_SET_ZOID:
            if (!g_in_battle)
                ttl_rt_set_loadout_zoid(cmd.zoid_idx, cmd.i0, cmd.i1, cmd.i2);
            break;
        case PORT_DBG_CMD_LOADOUT_SET_PART:
            if (!g_in_battle)
                ttl_rt_set_loadout_part(cmd.zoid_idx, cmd.i0, cmd.i1, cmd.i2);
            break;
        case PORT_DBG_CMD_LOADOUT_SET_OPTION:
            if (!g_in_battle)
                ttl_rt_set_loadout_option(cmd.zoid_idx, cmd.i0, cmd.i2);
            break;
        case PORT_DBG_CMD_LOADOUT_SET_COLOR:
            if (!g_in_battle)
                ttl_rt_set_loadout_color(cmd.zoid_idx, cmd.i0, cmd.i2);
            break;
        case PORT_DBG_CMD_LOADOUT_REFRESH_PREVIEW:
            if (!g_in_battle)
                ttl_rt_refresh_loadout_preview(cmd.zoid_idx);
            break;
        default:
            break;
        }
    }
}

static float vfx_stress_rand_signed(void)
{
    unsigned int x = g_vfx_stress_rng;
    if (x == 0)
        x = 0x2468ACE1u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    g_vfx_stress_rng = x;
    return ((float)(x & 0xFFFFu) / 32767.5f) - 1.0f;
}

static void run_vfx_stress_tick(void)
{
    int i;
    int use_fc;
    if (!g_in_battle || !g_vfx_stress_active || g_debug_paused)
        return;
    use_fc = port_dbg_menu_is_freecam_active();
    if (g_vfx_stress_mute_sfx)
        effect_rt_set_mute_sfx(1);
    for (i = 0; i < g_vfx_stress_rate; i++) {
        int eid = g_vfx_stress_random
            ? effect_rt_pick_loaded_random(&g_vfx_stress_rng)
            : g_vfx_stress_effect_id;
        if (eid > 0) {
            float ox = vfx_stress_rand_signed() * g_vfx_stress_radius;
            float oy = (vfx_stress_rand_signed() * 0.5f + 0.5f) * (g_vfx_stress_radius * 0.55f);
            float oz = vfx_stress_rand_signed() * g_vfx_stress_radius;
            zoid_rt_spawn_effect_offset(eid, g_vfx_stress_dist, ox, oy, oz, use_fc);
        }
    }
    if (g_vfx_stress_mute_sfx)
        effect_rt_set_mute_sfx(0);
}

// Online replicas need the environment without running Lua, debug cheats or simulation.
void port_battle_visual_begin_frame(int shared_seed)
{
    const int first = !g_battle_visual_active;
    if (first) sky_new_cloud_seed(shared_seed);
    g_battle_visual_active = 1;
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    port_csm_begin_frame(first);
#endif
}

void port_dbg_menu_battle_begin_frame(void)
{
    const int battle_started = !g_in_battle;
    if (battle_started) {
        g_vfx_death_test_frame = 0;
        g_vfx_foot_test_frame = 0;
        g_vfx_foot_test_rng = 0x13579BDFu;
    }
    port_battle_visual_begin_frame(-1);
    g_in_battle = 1;
    if (port_dbg_menu_cmd_pending())
        drain_commands();
    port_lua_frame(1.0f / 60.0f);
#ifdef ENABLE_DEBUG_MENU
    if (g_invincible)
        zoid_rt_apply_invincible();
#endif
    run_vfx_stress_tick();
    run_vfx_death_test_tick();
    run_vfx_foot_test_tick();
    sync_overlay_flag();
}

int port_dbg_menu_battle_hold_pause(int can_pause)
{
    if (port_dbg_menu_cmd_pending())
        drain_commands();
    if (!g_debug_paused || !can_pause) {
        g_pause_sfx_silenced = 0;
        return 0;
    }
    if (g_step_frames > 0) {
        g_step_frames--;
        return 0;
    }
    if (!g_pause_sfx_silenced) {
        HSD_AudioSFXKeyOffAll();
        g_pause_sfx_silenced = 1;
    }
#ifdef ENABLE_DEBUG_MENU
    if (g_invincible)
        zoid_rt_apply_invincible();
#endif
    sPadAll();
    return 1;
}

void port_dbg_menu_battle_end(void)
{
    port_lua_battle_end(0);
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    port_csm_battle_end();
#endif
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    /* Post effects must not reuse the last battle projection in menus. */
    port_dbg_menu_publish_rain_frame(&(PortDbgRainFrame){0});
#endif
    PortDbgSkyFrame clear_sky;
    unsigned char *sp = (unsigned char *)&clear_sky;
    unsigned long si;
    restore_sky_lighting();
    if (g_menu_scene_sky_saved) {
        extern int port_config_shadow_mode(void);
        if (port_config_shadow_mode() >= 0)
            g_menu_scene_saved_sky.shadow_mode = port_config_shadow_mode();
        port_dbg_menu_set_sky_config(&g_menu_scene_saved_sky);
        g_menu_scene_sky_saved = 0;
    }
    g_sky_time = 0.0f;
    g_surface_wetness = 0.0f;
    g_rain_frame_time = 0.0f;
    drift_reset();
    for (si = 0; si < sizeof(clear_sky); si++)
        sp[si] = 0;
    port_dbg_menu_publish_sky_frame(&clear_sky);
    camera_rt_freecam_set(0);
    port_dbg_menu_set_freecam_active(0);
    g_battle_visual_active = 0;
    g_in_battle = 0;
    g_vfx_stress_active = 0;
    effect_rt_set_mute_sfx(0);
    g_debug_paused = 0;
    g_step_frames = 0;
    g_pause_sfx_silenced = 0;
    sync_overlay_flag();
}

int port_dbg_menu_time_frozen(void)
{
    return g_freeze_time;
}

int port_dbg_menu_invincible_flag(void)
{
    return g_invincible;
}

int port_dbg_menu_ai_disabled(void)
{
    return g_ai_disabled || port_dbg_int("no_ai");
}

void port_dbg_menu_apply_freecam(void *cam)
{
    if (!g_in_battle || !port_dbg_menu_is_freecam_active())
        return;
    if (!camera_rt_is_primary(cam))
        return;
    if (port_dbg_menu_cmd_pending())
        drain_commands();
    camera_rt_freecam_apply(cam);
}

#ifdef ENABLE_DEBUG_MENU
void port_dbg_menu_project_overlay(void *cam)
{
    PortDbgOverlay2D *ov;
    if (!g_in_battle || (!g_show_hitboxes && !g_show_target_lines))
        return;
    if (!camera_rt_is_primary(cam))
        return;
    ov = port_dbg_menu_overlay_begin();
    if (!ov)
        return;
    ov->valid = 1;
    ov->line_count = 0;
    ov->marker_count = 0;
    zoid_rt_project_debug_overlay(cam, ov, g_show_hitboxes, g_show_part_hitboxes, g_show_target_lines);
    port_dbg_menu_overlay_commit();
}
#endif

static void fill_map_info(PortDbgSnapshot *snap)
{
    snap->stage_id = nowStage;
    copy_ascii_trimmed(snap->map_name, PORT_DBG_MAP_NAME_LEN, mgI.title, (int)sizeof(mgI.title));
    copy_ascii_trimmed(snap->map_label, PORT_DBG_NAME_LEN, mgI.label, (int)sizeof(mgI.label));
    if (snap->map_name[0] == '\0' && !PORT_IS_VS3 && snap->game_type == 1 &&
        snap->map >= 0 && snap->map < 73 && stagename_mis[snap->map] != 0) {
        copy_ascii_trimmed(snap->map_name, PORT_DBG_MAP_NAME_LEN, stagename_mis[snap->map], 16);
    }
}

static void maybe_publish_catalog(void)
{
    PortDbgCatalog *cat;
    int max_zoids;
    int i;

    if (g_catalog_published)
        return;
    /* Wait until TEA_defstatusload() has populated Tea_zoiddat[0]. */
    if ((unsigned char)Tea_zoiddat[0].model_name[0] < 0x20 ||
        (unsigned char)Tea_zoiddat[0].model_name[0] > 0x7E)
        return;

    cat = port_dbg_menu_catalog_begin();
    if (!cat)
        return;

    max_zoids = PORT_IS_VS3 ? DBG_ZOID_DATA_MAX : 151;
    cat->zoid_count = max_zoids;
    for (i = 0; i < max_zoids; i++) {
        PortDbgCatalogZoid *cz = &cat->zoids[i];
        cz->id = i;
        cz->valid = (copy_ascii_trimmed(cz->model, (int)sizeof(cz->model),
                                        Tea_zoiddat[i].model_name,
                                        (int)sizeof(Tea_zoiddat[i].model_name)) > 0) ? 1 : 0;
        zoid_rt_copy_name(i, cz->model, cz->name, PORT_DBG_NAME_LEN);
    }

    cat->part_count = DBG_PART_DATA_MAX;
    for (i = 0; i < DBG_PART_DATA_MAX; i++) {
        PortDbgCatalogPart *cp = &cat->parts[i];
        char mdl[12];
        cp->id = i;
        cp->category = (int)Tea_partsdat[i].category;
        cp->valid = (copy_ascii_trimmed(mdl, (int)sizeof(mdl),
                                        Tea_partsdat[i].model_name,
                                        (int)sizeof(Tea_partsdat[i].model_name)) > 0) ? 1 : 0;
        part_rt_copy_name(i, cp->name, PORT_DBG_NAME_LEN);
    }

    port_dbg_menu_catalog_commit();
    g_catalog_published = 1;
}

static int stat_in_range(int field, int value)
{
    switch (field) {
    case PORT_GAME_STAT_HEALTH:       return value >= 1 && value <= 99999;
    case PORT_GAME_STAT_ENERGY:       return value >= 0 && value <= 30000;
    case PORT_GAME_STAT_ARMOR:        return value >= 1 && value <= 9999;
    case PORT_GAME_STAT_SPEED:        return value >= 1 && value <= 2000;
    case PORT_GAME_STAT_TURN:         return value >= 1 && value <= 360;
    case PORT_GAME_STAT_RADAR_RANGE:  return value >= 0 && value <= 20000;
    case PORT_GAME_STAT_SEARCH_RANGE: return value >= 0 && value <= 20000;
    default:                          return 0;
    }
}

void port_game_api_flush_battle_loadouts(void)
{
    if (!g_applying_battle_loadouts)
        return;
    PortGameCmd cmd;
    while (port_game_cmd_pop_battle_loadout(&cmd)) {
        int limit = PORT_IS_VS3 ? DBG_ZOID_DATA_MAX : 151;
        char model[12];
        if (cmd.zoid_idx < 0 || cmd.zoid_idx >= limit ||
            !copy_ascii_trimmed(model, sizeof model, Tea_zoiddat[cmd.zoid_idx].model_name,
                                sizeof Tea_zoiddat[cmd.zoid_idx].model_name) ||
            cmd.i0 < 0 || cmd.i0 > PORT_GAME_LOADOUT_COLOR ||
            (cmd.i0 == PORT_GAME_LOADOUT_COLOR ? cmd.i1 < 0 || cmd.i1 > 15 :
                cmd.i1 >= 450 || !part_rt_copy_model(cmd.i1, model, sizeof model))) {
            port_log("mods: rejected battle loadout command (Zoid %d, field %d, value %d)\n",
                     cmd.zoid_idx, cmd.i0, cmd.i1);
        } else if (zoid_rt_apply_battle_loadout(cmd.zoid_idx, cmd.i0, cmd.i1)) {
            port_mod_mark_loadout_applied();
        }
    }
}

void port_game_api_flush_battle_stats(void)
{
    if (!g_applying_battle_stats)
        return;
    PortGameCmd cmd;
    while (port_game_cmd_pop_battle_stat(&cmd)) {
        int limit = PORT_IS_VS3 ? DBG_ZOID_DATA_MAX : 151;
        char model[12];
        if (cmd.zoid_idx < 0 || cmd.zoid_idx >= limit ||
            !copy_ascii_trimmed(model, sizeof model, Tea_zoiddat[cmd.zoid_idx].model_name,
                                sizeof Tea_zoiddat[cmd.zoid_idx].model_name) ||
            !stat_in_range(cmd.i0, cmd.i1)) {
            port_log("mods: rejected battle stat command (Zoid %d, field %d, value %d)\n",
                     cmd.zoid_idx, cmd.i0, cmd.i1);
        } else if (zoid_rt_apply_battle_stat(cmd.zoid_idx, cmd.i0, cmd.i1)) {
            port_mod_set_save_protected(1);
        }
    }
}

void port_game_api_battle_setup(void)
{
    /* Reload mods on battle start so toggles in the Mods tab take effect on the next battle. */
    port_mod_reload_for_battle();
    port_lua_battle_start();
    if (!port_mod_has_loadout_mods())
        return;
    /* This safe point does not depend on the debug UI or its snapshot cadence. */
    maybe_publish_catalog();
    g_applying_battle_loadouts = 1;
    port_mod_battle_start();
    port_game_api_flush_battle_loadouts();
    g_applying_battle_loadouts = 0;
}

void port_game_api_battle_stats(void)
{
    if (!port_mod_has_stat_mods())
        return;
    maybe_publish_catalog();
    g_applying_battle_stats = 1;
    port_mod_battle_stats();
    port_game_api_flush_battle_stats();
    g_applying_battle_stats = 0;
}

void port_game_api_frame(void)
{
    PortDbgSnapshot *snap;
    unsigned char *p;
    unsigned long i;

    /* Deterministic death-VFX hook: read ZOIDS_VFX_DEATH_TEST once, at startup. */
    if (!g_vfx_death_test_parsed)
        vfx_death_test_parse();

    /* Interactive dust: publish the active Zoids' world positions once per
       game frame. Always built (no debug-menu gate); gfx.c copies this into
       the render frame snapshot, so the render thread only reads Frame data. */
    {
        PortZoidGroundFrame ground = {0};
        port_zoid_ground_positions(&ground, g_in_battle && PORT_IS_VS3);
        port_gfx_publish_zoid_ground(&ground);
    }
    /* Footstep dust: drained once per game frame, same thread/path as above. */
    {
        PortZoidFootstepFrame steps;
        steps.count = port_zoid_footsteps(&steps.xyzv[0][0],
                                          PORT_ZOID_FOOTSTEP_MAX);
        port_gfx_publish_zoid_footsteps(&steps);
    }

    if (!g_in_battle && port_dbg_menu_cmd_pending())
        drain_commands();

    maybe_publish_catalog();
    {
        const char *catalog_path = port_mod_dump_catalog_requested();
        if (catalog_path)
            port_mod_dump_catalog(catalog_path);
    }

    if (!port_dbg_menu_is_open() && !port_dbg_menu_is_freecam_active() && !port_lua_active())
        return;

    snap = port_dbg_menu_snapshot_begin();
    if (!snap)
        return;

    p = (unsigned char *)snap;
    for (i = 0; i < sizeof(*snap); i++)
        p[i] = 0;

    snap->valid = 1;
    snap->is_vs3 = PORT_IS_VS3 ? 1 : 0;
    snap->in_battle = g_in_battle;
    snap->invincible = g_invincible;
    snap->freeze_time = g_freeze_time;
    snap->ai_disabled = port_dbg_menu_ai_disabled();
    snap->debug_paused = g_debug_paused;
    snap->vfx_stress_active = g_vfx_stress_active;
    snap->vfx_stress_rate = g_vfx_stress_rate;
    snap->vfx_stress_random = g_vfx_stress_random;
    snap->vfx_stress_mute_sfx = g_vfx_stress_mute_sfx;
    snap->vfx_stress_radius = g_vfx_stress_radius;
    snap->vfx_stress_dist = g_vfx_stress_dist;
    snap->show_hitboxes = g_show_hitboxes;
    snap->show_part_hitboxes = g_show_part_hitboxes;
    snap->show_target_lines = g_show_target_lines;
    camera_rt_freecam_read(&snap->freecam_active, snap->freecam_eye,
                           &snap->freecam_yaw, &snap->freecam_pitch, &snap->freecam_fov);

    main_unit_rt_fill_debug_state(snap);
    fill_map_info(snap);
    audio_rt_fill_debug(snap);
    effect_rt_fill_debug(snap);
    ttl_rt_fill_loadout(snap);
    zoid_rt_fill_debug_zoids(snap);
    weapon_rt_fill_debug_weapons(snap);

    port_dbg_menu_snapshot_commit();
}

void port_dbg_menu_game_end_frame(void)
{
    port_game_api_frame();
}

