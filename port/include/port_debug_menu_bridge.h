#ifndef ZOIDS_PORT_DEBUG_MENU_BRIDGE_H
#define ZOIDS_PORT_DEBUG_MENU_BRIDGE_H

/* Shared C ABI for the Dear ImGui debug menu (ENABLE_DEBUG_MENU).
 * Uses only built-in C types so freestanding zoids_game (-nostdinc),
 * host C11 port, and C++17 port_ui can all include it identically. */

#ifdef __cplusplus
extern "C" {
#endif

#include "port_game_cmd.h"

#define PORT_DBG_MAX_ZOIDS 16
#define PORT_DBG_MAX_WEAPONS 100
#define PORT_DBG_MAX_MOUNTED_WEAPONS 20
#define PORT_DBG_NAME_LEN 32
#define PORT_DBG_MAP_NAME_LEN 64
#define PORT_DBG_MAX_LINES 1536
#define PORT_DBG_MAX_MARKERS 48
#define PORT_DBG_CATALOG_MAX_ZOIDS 300
#define PORT_DBG_CATALOG_MAX_PARTS 451

typedef struct PortDbgLoadoutSnap {
    int zoid_slot;
    int zoid_type;
    int zoid_color;
    char zoid_name[PORT_DBG_NAME_LEN];
    int option_part;
    char option_name[PORT_DBG_NAME_LEN];
    int weapon_parts[8];
    char weapon_names[8][PORT_DBG_NAME_LEN];
    int weapon_mounts[8];
    int weapon_has_joint[8];
    int preview_active;
    int preview_zoid_type;
} PortDbgLoadoutSnap;

typedef struct PortDbgCatalogZoid {
    int id;
    int valid;
    char name[PORT_DBG_NAME_LEN];
    char model[12];
} PortDbgCatalogZoid;

typedef struct PortDbgCatalogPart {
    int id;
    int valid;
    int category;
    char name[PORT_DBG_NAME_LEN];
} PortDbgCatalogPart;

typedef struct PortDbgCatalog {
    int ready;
    int zoid_count;
    int part_count;
    PortDbgCatalogZoid zoids[PORT_DBG_CATALOG_MAX_ZOIDS];
    PortDbgCatalogPart parts[PORT_DBG_CATALOG_MAX_PARTS];
} PortDbgCatalog;

typedef struct PortDbgMountedWeapon {
    int mount_index;
    int sub_count;
    int weapon_indices[4];
    int weapon_type;
    int ammo;
    int is_selected;
    char name[PORT_DBG_NAME_LEN];
} PortDbgMountedWeapon;

typedef struct PortDbgZoidSnap {
    int active;
    int index;
    int type;
    int person;
    int team_slot;
    int health;
    int max_health;
    int option_energy;
    int option_energy_max;
    int armor;
    int speed;
    int turn;
    float radar_range;
    float search_range;
    float pos[3];
    float heading;
    int current_animation;
    int action;
    int animation_frame;
    int ai_active;
    int has_ai;
    int death_started;
    int selected_weapon_mount;
    int weapon_mount_count;
    int mounted_count;
    char name[PORT_DBG_NAME_LEN];
    char model_name[16];
    PortDbgMountedWeapon mounted[PORT_DBG_MAX_MOUNTED_WEAPONS];
} PortDbgZoidSnap;

typedef struct PortDbgWeaponSnap {
    int slot_index;
    int type;
    int owner_zoid;
    int ammo;
    int animation;
    int bullet_kind;
    int marker_count;
    unsigned int flags;
    unsigned int state_flags;
    float range;
    float rate;
    char name[PORT_DBG_NAME_LEN];
} PortDbgWeaponSnap;

typedef struct PortDbgSnapshot {
    unsigned int seq;
    int valid;
    int is_vs3;
    int in_battle;
    int invincible;
    int freeze_time;
    int ai_disabled;
    int debug_paused;
    int vfx_stress_active;
    int vfx_stress_rate;
    int vfx_stress_random;
    int vfx_stress_mute_sfx;
    float vfx_stress_radius;
    float vfx_stress_dist;
    int freecam_active;
    float freecam_eye[3];
    float freecam_yaw;
    float freecam_pitch;
    float freecam_fov;
    int show_hitboxes;
    int show_part_hitboxes;
    int show_target_lines;
    int game_type;
    int map;
    int stage_id;
    char map_name[PORT_DBG_MAP_NAME_LEN];
    char map_label[PORT_DBG_NAME_LEN];
    int win_mode;
    int mission_sub;
    int mode_f38;
    int mode_f44;
    int vs3_mode_c;
    int vs3_mode_14;
    int game_time;
    int elapsed_time;
    int game_start_f;
    int game_start_tm;
    int game_end_f;
    int game_end_tm;
    int win_f;
    int pause_f;
    int active_zoid_count;
    int active_weapon_count;
    int bgm_no;
    int bgm_count;
    char bgm_name[PORT_DBG_NAME_LEN];
    int active_effect_count;
    int loaded_effect_count;
    unsigned int loaded_effect_mask[5];
    PortDbgLoadoutSnap loadout[2];
    PortDbgZoidSnap zoids[PORT_DBG_MAX_ZOIDS];
    PortDbgWeaponSnap weapons[PORT_DBG_MAX_WEAPONS];
} PortDbgSnapshot;

/* 2D projected debug overlay (sCameraPt2d coordinates in GameCube 640x480 space). */
typedef struct PortDbgLine2D {
    float x0, y0;
    float x1, y1;
    unsigned int color; /* ImGui ABGR packed color */
    float thickness;
} PortDbgLine2D;

typedef struct PortDbgMarker2D {
    float x, y;
    unsigned int color;
    char label[24];
} PortDbgMarker2D;

typedef struct PortDbgOverlay2D {
    unsigned int seq;
    int valid;
    int line_count;
    int marker_count;
    PortDbgLine2D lines[PORT_DBG_MAX_LINES];
    PortDbgMarker2D markers[PORT_DBG_MAX_MARKERS];
} PortDbgOverlay2D;

#define PortDbgCmd PortGameCmd
#define PortDbgCmdKind PortGameCmdKind
#define PORT_DBG_CMD_NONE PORT_GAME_CMD_NONE
#define PORT_DBG_CMD_SET_HEALTH PORT_GAME_CMD_SET_HEALTH
#define PORT_DBG_CMD_SET_ENERGY PORT_GAME_CMD_SET_ENERGY
#define PORT_DBG_CMD_SET_INVINCIBLE PORT_GAME_CMD_SET_INVINCIBLE
#define PORT_DBG_CMD_SET_FREEZE_TIME PORT_GAME_CMD_SET_FREEZE_TIME
#define PORT_DBG_CMD_SET_AI_DISABLED PORT_GAME_CMD_SET_AI_DISABLED
#define PORT_DBG_CMD_TELEPORT_P1 PORT_GAME_CMD_TELEPORT_P1
#define PORT_DBG_CMD_SET_PAUSE PORT_GAME_CMD_SET_PAUSE
#define PORT_DBG_CMD_STEP_FRAME PORT_GAME_CMD_STEP_FRAME
#define PORT_DBG_CMD_FREECAM_ENABLE PORT_GAME_CMD_FREECAM_ENABLE
#define PORT_DBG_CMD_FREECAM_INPUT PORT_GAME_CMD_FREECAM_INPUT
#define PORT_DBG_CMD_FREECAM_FOV PORT_GAME_CMD_FREECAM_FOV
#define PORT_DBG_CMD_SET_OVERLAY PORT_GAME_CMD_SET_OVERLAY
#define PORT_DBG_CMD_BGM_PLAY PORT_GAME_CMD_BGM_PLAY
#define PORT_DBG_CMD_BGM_STOP PORT_GAME_CMD_BGM_STOP
#define PORT_DBG_CMD_SFX_PLAY PORT_GAME_CMD_SFX_PLAY
#define PORT_DBG_CMD_SFX_STOP PORT_GAME_CMD_SFX_STOP
#define PORT_DBG_CMD_VOICE_PLAY PORT_GAME_CMD_VOICE_PLAY
#define PORT_DBG_CMD_VOICE_STOP PORT_GAME_CMD_VOICE_STOP
#define PORT_DBG_CMD_EFFECT_SPAWN PORT_GAME_CMD_EFFECT_SPAWN
#define PORT_DBG_CMD_EFFECT_CLEAR_ALL PORT_GAME_CMD_EFFECT_CLEAR_ALL
#define PORT_DBG_CMD_VFX_STRESS PORT_GAME_CMD_VFX_STRESS
#define PORT_DBG_CMD_LOADOUT_SET_ZOID PORT_GAME_CMD_LOADOUT_SET_ZOID
#define PORT_DBG_CMD_LOADOUT_SET_PART PORT_GAME_CMD_LOADOUT_SET_PART
#define PORT_DBG_CMD_LOADOUT_SET_OPTION PORT_GAME_CMD_LOADOUT_SET_OPTION
#define PORT_DBG_CMD_LOADOUT_SET_COLOR PORT_GAME_CMD_LOADOUT_SET_COLOR
#define PORT_DBG_CMD_LOADOUT_REFRESH_PREVIEW PORT_GAME_CMD_LOADOUT_REFRESH_PREVIEW

/* Atomic open state, freecam/overlay state & input capture flags. */
void port_dbg_menu_set_open(int open);
int  port_dbg_menu_is_open(void);
void port_dbg_menu_set_freecam_active(int active);
int  port_dbg_menu_is_freecam_active(void);
void port_dbg_menu_set_overlay_active(int active);
int  port_dbg_menu_is_overlay_active(void);
void port_dbg_menu_set_input_capture(int capture_kb, int capture_mouse);
int  port_dbg_menu_captures_keyboard(void);
int  port_dbg_menu_captures_mouse(void);
int  port_dbg_menu_captures_input(void);

/* GX/TEV renderer debug flags & per-frame statistics (port/src/gfx.c <-> port_ui). */
#define PORT_DBG_RFLAG_WIREFRAME   (1 << 0)
#define PORT_DBG_RFLAG_NO_TEXTURES (1 << 1)
#define PORT_DBG_RFLAG_NO_SHADOWS  (1 << 2)
#define PORT_DBG_RFLAG_NO_FOG      (1 << 3)

typedef struct PortDbgRenderStats {
    unsigned int batches;
    unsigned int vertices;
    unsigned int world_batches;
    unsigned int world_vertices;
    unsigned int ui2d_batches;
    unsigned int ui2d_vertices;
    unsigned int particle_batches;
    unsigned int effect_batches;
    unsigned int copies;
    int pipelines;
    unsigned int tex_count;
    unsigned int tex_kb;
    float frame_ms;
} PortDbgRenderStats;

void port_dbg_menu_set_render_flags(int flags);
int  port_dbg_menu_get_render_flags(void);
void port_dbg_menu_set_post_view(int mode);
int  port_dbg_menu_get_post_view(void);
void port_dbg_menu_set_gtao(int enabled);
int  port_dbg_menu_get_gtao(void);
void port_dbg_menu_set_ao_strength(float strength);
float port_dbg_menu_get_ao_strength(void);
void  port_dbg_menu_set_ssgi_strength(float strength);
float port_dbg_menu_get_ssgi_strength(void);
void  port_dbg_menu_set_ambient_light(float strength);
float port_dbg_menu_get_ambient_light(void);
typedef enum {
    PORT_DBG_POST_GODRAYS,
    PORT_DBG_POST_GLARE,
    PORT_DBG_POST_BLOOM,
    PORT_DBG_POST_VISOR_GLOW,
    PORT_DBG_POST_EFFECT_COUNT
} PortDbgPostEffect;
void port_dbg_menu_set_post_strength(PortDbgPostEffect effect, float strength);
float port_dbg_menu_get_post_strength(PortDbgPostEffect effect);
unsigned port_dbg_menu_post_strength_revision(void);
int port_config_fog_godrays(void);
void port_config_debug_set_fog_godrays(int enabled);
int port_config_dlss_model(void);
const char *port_config_dlss_model_name(int model);
void port_config_set_dlss_model(int model);
int port_config_dlss_enabled(void);
int port_config_light_glare(void);
void port_config_debug_set_light_glare(int level);
int port_config_bloom(void);
void port_config_debug_set_bloom(int enabled);
int port_config_emissive_glow(void);
void port_config_debug_set_emissive_glow(int level);
void port_dbg_menu_set_ao_radius(float radius);
float port_dbg_menu_get_ao_radius(void);
void port_dbg_menu_set_volumetric_fog(int enabled);
int  port_dbg_menu_get_volumetric_fog(void);
void port_dbg_menu_set_fog_density(float value);
float port_dbg_menu_get_fog_density(void);
void port_dbg_menu_set_fog_height_falloff(float value);
float port_dbg_menu_get_fog_height_falloff(void);
void port_dbg_menu_set_split_weapons(int enable);
int  port_dbg_menu_get_split_weapons(void);
void port_dbg_menu_publish_render_stats(const PortDbgRenderStats *stats);
int  port_dbg_menu_read_render_stats(PortDbgRenderStats *out);

/* Per-map procedural sky prototype (GLSL 450 -> Vulkan SPIR-V, port/shaders/sky.{vert,frag}). */
typedef enum PortDbgSkyPreset {
    PORT_DBG_SKY_AUTO = 0,
    PORT_DBG_SKY_CLEAR_DAY,
    PORT_DBG_SKY_SUNSET,
    PORT_DBG_SKY_NIGHT,
    PORT_DBG_SKY_DESERT,
    PORT_DBG_SKY_VOLCANO,
    PORT_DBG_SKY_ARCTIC,
    PORT_DBG_SKY_ZI_TWILIGHT,
    PORT_DBG_SKY_OVERCAST,
    PORT_DBG_SKY_DESERT_DUSK,
    PORT_DBG_SKY_PRESET_COUNT
} PortDbgSkyPreset;

typedef enum PortDbgShadowMode {
    PORT_DBG_SHADOW_VANILLA = 0,
    PORT_DBG_SHADOW_OFF = 1,
    PORT_DBG_SHADOW_HD_SUN = 2,
    PORT_DBG_SHADOW_CSM = 3
} PortDbgShadowMode;

typedef struct PortDbgSkyConfig {
    int enabled;           /* 0 = original game sky dome, 1 = procedural Vulkan SPIR-V sky */
    int preset;            /* PortDbgSkyPreset (0 = Auto per map) */
    int custom_sun;        /* 0 = auto sun angle per map/preset, 1 = user sun_elev/sun_azim */
    int sync_lighting;     /* 1 = sync HSD_LObj sun/ambient + SkyAmbient + fogG with sky */
    int shadow_mode;       /* PortDbgShadowMode */
    int shadow_weapons;    /* 1 = cast mounted weapon shadows in HD Shadow mode */
    float sun_elev_deg;    /* -10..80 degrees */
    float sun_azim_deg;    /* 0..360 degrees */
    float cloud_coverage;  /* 0..1 (< 0 = preset default) */
    float cloud_speed;     /* 0..3 */
    float haze_strength;   /* 0..1.5 */
    float star_strength;   /* 0..1 (< 0 = preset default) */
    float fog_blend;       /* 0..1 blend horizon into map's fogG color */
    float light_strength;  /* 0.3..1.6 multiplier for sky-synced directional & ambient lights */
    float shadow_radius;   /* 20..120 world units (tighter = sharper HD shadows) */
    float shadow_darkness; /* 0.1..0.9 shadow opacity (0.55 default) */
    int dynamic_weather;   /* 1 = cyclic storm buildup */
    float weather_period;  /* seconds per cycle */
    float shadow_softness; /* 0.0..4.0 PCF blur radius in texels (1.75 default) */
} PortDbgSkyConfig;

/* std140 UBO layout shared verbatim with port/shaders/sky.frag (11 x vec4 = 176 bytes). */
typedef struct PortDbgSkyUBO {
    float cam_fwd[4];     /* xyz = forward, w = tan(fov_y * 0.5) */
    float cam_right[4];   /* xyz = right,   w = aspect * widen */
    float cam_up[4];      /* xyz = up,      w = time (s) */
    float sun_dir[4];     /* xyz = WORLD-space direction toward sun, w = sun_intensity */
    float zenith_col[4];  /* rgb, w = cloud_coverage */
    float horizon_col[4]; /* rgb, w = cloud_speed */
    float ground_col[4];  /* rgb, w = haze_strength */
    float sun_col[4];     /* rgb, w = star_strength */
    float cloud_col[4];   /* rgb, w = cloud_scale */
    float fog_tint[4];    /* rgb, w = fog_blend */
    float zi[4];          /* x = sunset, y = horizon dust, z = fill moon azimuth, w = 0 legacy, 1 sun, 2 night */
    float lightning[4];   /* intensity, azimuth (rad), descent, noise seed */
} PortDbgSkyUBO;

typedef struct PortDbgSkyFrame {
    int active;
    int resolved_preset;
    int stage_id;
    PortDbgSkyUBO ubo;
    float paint_light_strength;
} PortDbgSkyFrame;

enum { PORT_RAIN_LIGHTS = 4 };
typedef struct PortRainLight {
    float source[4]; /* world position, inverse squared radius */
    float rgb[4];
    float cone[4];   /* spot direction and cutoff cosine, -1 for points */
} PortRainLight;

typedef struct PortDbgRainFrame {
    int stage_id;
    float intensity;
    float wetness;
    float time;
    float eye[4];
    float forward[4];
    float right[4];
    float up[4];
    float tint[4];
    float ground_y;
    float travel[2];    /* filtered XZ velocity of the followed Zoid, units/s */
    float rush;         /* normalized speed with a brief acceleration response */
    float fall_offset;  /* integrated extra fall time, seconds */
    int light_count;
    PortRainLight lights[PORT_RAIN_LIGHTS];
    float view[3][4]; /* GX row-major affine world-to-view matrix */
    float projection[7];
    float viewport[6];
    float snow;        /* 0..1 snowfall intensity (Arctic maps); drawn by the rain pass */
    float ground_roughness_boost; /* campaign adjustment, 0 keeps the usual wet surface */
} PortDbgRainFrame;

enum { PORT_CSM_CASCADES = 4, PORT_CSM_ALL_TILES = (1u << PORT_CSM_CASCADES) - 1u };
typedef struct PortCsmFrame {
    int active;
    unsigned update_mask, generation;
    unsigned tile_tick[PORT_CSM_CASCADES]; /* producer revision, even if the matrix did not move */
    /* Row-major; xy in [-1,1] (y up), z in [0,1], before the atlas tile transform. */
    float world_to_light_clip[PORT_CSM_CASCADES][4][4];
    float slice_sphere[PORT_CSM_CASCADES][4]; /* world-space center and radius, including blend band */
    float split[PORT_CSM_CASCADES + 1]; /* positive main-view depths, including near */
    float inv_view[3][4];
    float gx_projection[7]; /* GXGetProjectionv (before widescreen and GX-to-GPU depth remap) */
    float gx_viewport[6];   /* GXGetViewportv, in unscaled EFB pixels */
    float widen;            /* main world projection divides clip x by this factor */
    float darkness;
    int garage;
    float garage_floor[3], garage_light[3];
} PortCsmFrame;

/* Orthographic clip: project the sphere center, then test its support along
   each light axis. Keep a guard for snapping, PCF and floating-point error. */
static inline int port_csm_slice_fits(const float sphere[4], const float clip[4][4])
{
    for (int i = 0; i < 3; ++i) {
        const float *row = clip[i];
        float p = row[0]*sphere[0] + row[1]*sphere[1] + row[2]*sphere[2] + row[3];
        float lo = p - (i == 2 ? 0.01f : -0.98f);
        float hi = (i == 2 ? 0.99f : 0.98f) - p;
        float d = lo < hi ? lo : hi;
        float r2 = sphere[3]*sphere[3] * (row[0]*row[0] + row[1]*row[1] + row[2]*row[2]);
        if (!(lo > 0 && hi > 0 && d*d >= r2))
            return 0;
    }
    return 1;
}

void port_dbg_menu_set_sky_config(const PortDbgSkyConfig *cfg);
void port_dbg_menu_get_sky_config(PortDbgSkyConfig *out);
#define PORT_DBG_PAINT_TUNE_COUNT 16
void port_dbg_menu_get_paint_tune(float out[PORT_DBG_PAINT_TUNE_COUNT]);
void port_dbg_menu_set_paint_tune(int index, float value);
void port_dbg_menu_reset_paint_tune(void);
int  port_dbg_menu_sky_enabled(void);
void port_dbg_menu_publish_sky_frame(const PortDbgSkyFrame *frame);
int  port_dbg_menu_read_sky_frame(PortDbgSkyFrame *out);
void port_dbg_menu_publish_rain_frame(const PortDbgRainFrame *frame);
void port_rain_capture_lights(void);
int  port_dbg_menu_read_rain_frame(PortDbgRainFrame *out);
void port_csm_publish_frame(const PortCsmFrame *frame);
int  port_csm_read_frame(PortCsmFrame *out);
void port_csm_request_refresh(void);
int  port_csm_take_refresh_request(void);
unsigned port_csm_mode_epoch(void);
int  port_gfx_csm_partial_supported(void);
void port_csm_begin_frame(int battle_started);
void port_csm_draw(const void *cam, const void *cobj, int main_single_camera);
void port_csm_battle_end(void);
void port_dbg_menu_set_env_cubemap(int enabled);
int port_dbg_menu_get_env_cubemap(void);
void port_dbg_menu_set_rain_override(float value);
float port_dbg_menu_get_rain_override(void);
void port_dbg_menu_set_snow_override(float value);
float port_dbg_menu_get_snow_override(void);
/* Returns true when the procedural sky replaces the original dome. */
int port_dbg_menu_sky_begin_camera(void *cam, int single_cam);
int port_config_rain_mode(void);
void port_config_set_rain_mode(int mode);
void port_config_save(void);
float port_weather_rain_intensity(void);
void port_dbg_menu_apply_sky_lighting(void *lobj_head);
int  port_dbg_menu_get_shadow_mode(void);
float port_dbg_menu_get_shadow_softness(void);
int  port_dbg_menu_get_hd_shadow_params(float sun_dir[3], float *radius, int *intensity, int *include_weapons);
int  camera_rt_read_basis(const void *cam, float fwd[3], float right[3], float up[3], float *fov_deg);
int  camera_rt_read_eye(const void *cam, float eye[3]);
void camera_rt_read_gx_projection(const void *cam, float projection[7], float viewport[6]);
int  camera_rt_read_target_y(const void *cam, float *target_y);
const void *camera_rt_follow_position(const void *cam, float xz[2]);
void grd_rt_apply_ambient(void);
void zoid_rt_add_hd_shadow_objects(void *shadow, int center_idx, float max_dist, int include_weapons);
void zoid_rt_get_position_by_index(int zoid_idx, float out_pos[3]);
void weapon_rt_add_hd_shadow_objects(void *shadow, const void *owner_zoid);

/* Double-buffered game snapshot (written by game thread at frame end, read by UI thread). */
PortDbgSnapshot *port_dbg_menu_snapshot_begin(void);
void             port_dbg_menu_snapshot_commit(void);
int              port_dbg_menu_snapshot_read(PortDbgSnapshot *out);

/* Double-buffered 2D overlay (projected with sCameraPt2d on game thread, drawn by UI thread). */
PortDbgOverlay2D *port_dbg_menu_overlay_begin(void);
void              port_dbg_menu_overlay_commit(void);
void              port_dbg_menu_overlay_clear(void);
int               port_dbg_menu_overlay_read(PortDbgOverlay2D *out);

/* Mutex-protected command queue (pushed by UI thread, popped by game thread at frame start). */
#define port_dbg_menu_cmd_push port_game_cmd_push
#define port_dbg_menu_cmd_pop port_game_cmd_pop
#define port_dbg_menu_cmd_pending port_game_cmd_pending

/* Game-thread lifecycle hooks (implemented in port/game/debug_menu_game.c). */
void port_dbg_menu_game_end_frame(void);
void port_battle_visual_begin_frame(int shared_seed);
void port_dbg_menu_battle_begin_frame(void);
int  port_dbg_menu_battle_hold_pause(int can_pause);
void port_dbg_menu_battle_end(void);
int  port_dbg_menu_time_frozen(void);
int  port_dbg_menu_invincible_flag(void);
int  port_dbg_menu_ai_disabled(void);
void port_dbg_menu_apply_freecam(void *cam);
void port_dbg_menu_project_overlay(void *cam);

/* Game-thread snapshot & mutation helpers (main_unit.cpp, zoid.cpp, s_weapon.cpp, camera.cpp). */
void main_unit_rt_fill_debug_state(PortDbgSnapshot *snap);
void zoid_rt_fill_debug_zoids(PortDbgSnapshot *snap);
int  zoid_rt_index_of(const void *ptr);
int  zoid_rt_is_invincible(const void *ptr);
void zoid_rt_set_health(int zoid_idx, int hp);
void zoid_rt_set_energy(int zoid_idx, int energy);
void zoid_rt_teleport_p1(float x, float y, float z, int snap_to_ground);
void zoid_rt_apply_invincible(void);
void zoid_rt_project_debug_overlay(void *cam, PortDbgOverlay2D *ov,
                                   int show_hitboxes, int show_part_hitboxes,
                                   int show_target_lines);
void weapon_rt_fill_debug_weapons(PortDbgSnapshot *snap);
void zoid_rt_copy_name(int zoid_type, const char *fallback, char *dst, int dst_size);
void part_rt_copy_name(int part_type, char *dst, int dst_size);
int  part_rt_copy_model(int part_type, char *dst, int dst_size);

/* Menu-only 3D preview helpers in src/zoid/zoid.cpp (real 64-bit ZoidState layout). */
int  zoid_rt_preview_is_active(int side);
int  zoid_rt_preview_type(int side);
int  zoid_rt_preview_has_mount_joint(int side, int mount);
int  zoid_rt_preview_reload_zoid(int side, int zoid_id, int color);
void zoid_rt_preview_apply_color(int side, int color);
void zoid_rt_preview_remount_weapons(int side, const int parts[10],
                                     const int mounts[10], const int colors[10],
                                     int option_part);

/* Camera-thread helpers in src/camera/camera.cpp (freecam save/apply/restore). */
int  camera_rt_freecam_set(int enable);
void camera_rt_freecam_input(float fwd, float right, float up, float dyaw, float dpitch);
void camera_rt_freecam_set_fov(float fov);
void camera_rt_freecam_apply(void *cam);
void camera_rt_menu_scene_camera(void *cam);
float camera_rt_menu_scene_sun_azimuth(void);
void camera_rt_freecam_read(int *active, float eye[3], float *yaw, float *pitch, float *fov);
int  camera_rt_is_primary(const void *cam);

/* Audio & VFX helpers (sub_unit.cpp, seff.c, zoid.cpp). */
void audio_rt_fill_debug(PortDbgSnapshot *snap);
void audio_rt_play_bgm(int track_id);
int  effect_rt_is_loaded(int effect_id);
void effect_rt_fill_debug(PortDbgSnapshot *snap);
void effect_rt_clear_all(void);
void effect_rt_set_mute_sfx(int mute);
int  effect_rt_pick_loaded_random(unsigned int *rng_state);
void zoid_rt_spawn_effect(int effect_id, int place_mode, float dist);
void zoid_rt_spawn_effect_offset(int effect_id, float forward_dist, float ox, float oy, float oz, int use_freecam);
void zoid_rt_test_footstep(float forward_dist, float ox, float oz);
void zoid_rt_spawn_effect_at(int effect_id, float x, float y, float z);

/* One-time Zoid/Part catalog & menu-only loadout helpers (debug_menu_host.c, ttl_main.cpp). */
PortDbgCatalog *port_dbg_menu_catalog_begin(void);
void            port_dbg_menu_catalog_commit(void);
int             port_dbg_menu_catalog_read(PortDbgCatalog *out);
void ttl_rt_fill_loadout(PortDbgSnapshot *snap);
void ttl_rt_set_loadout_zoid(int side, int zoid_id, int reset_parts, int live_preview);
void ttl_rt_set_loadout_part(int side, int slot_idx, int part_id, int live_preview);
void ttl_rt_set_loadout_option(int side, int part_id, int live_preview);
void ttl_rt_set_loadout_color(int side, int color, int live_preview);
void ttl_rt_refresh_loadout_preview(int side);

#ifdef __cplusplus
}
#endif

#endif /* ZOIDS_PORT_DEBUG_MENU_BRIDGE_H */
