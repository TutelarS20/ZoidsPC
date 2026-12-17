#ifndef ZOIDS_PORT_GAME_H
#define ZOIDS_PORT_GAME_H

/* Which game the engine runs, chosen by --game bl|vs3 (pc_main.c) or by the data's size
   (config.c): 0 Zoids Battle Legends, 1 Zoids VS III. Usable from the C and C++ game code. */
#ifdef __cplusplus
extern "C" {
#endif

extern int port_game; /* 0 Battle Legends, 1 Zoids VS III */
extern int port_bl_available; /* Battle Legends content beside the active VS III data */
extern int port_campaign; /* 0 stock campaign, 1 Battle Legends story on VS III */

#define PORT_GAME_BL 0
#define PORT_GAME_VS3 1
#define PORT_IS_VS3 (port_game == PORT_GAME_VS3)

/* Scale world visibility consistently in the camera and coarse render culling. */
static inline float port_draw_distance_scale(void)
{
    return PORT_IS_VS3 ? 2.0f : 1.0f;
}

#define PORT_CAMPAIGN_DEFAULT 0
#define PORT_CAMPAIGN_BL 1
#define PORT_IS_BL_CAMPAIGN (PORT_IS_VS3 && port_campaign == PORT_CAMPAIGN_BL)

/* Active memory-card filename: isolates legacy campaign saves from stock saves. */
const char *port_card_filename(const char *default_name);

/* Ground positions of the active Zoids, published once per game frame by
   game_api.c and copied into the render frame snapshot by gfx.c. xz drives the
   interactive dust simulation; y is kept for diagnostics. */
#define PORT_ZOID_GROUND_MAX 16
typedef struct PortZoidGroundFrame {
    int count;
    float xyz[PORT_ZOID_GROUND_MAX][3];
    float wrecks[PORT_ZOID_GROUND_MAX][4]; /* joint xyz, slot + 1 (zero ends list) */
} PortZoidGroundFrame;

void port_zoid_ground_positions(PortZoidGroundFrame *frame, int include_wrecks);
void port_gfx_publish_zoid_ground(const PortZoidGroundFrame *frame);

/* Footstep dust events, recorded where the game spawns its own footstep effect
   (ftSmoke, effect 56) and published once per game frame like the ground
   positions above. xyzv = foot joint world position (x, y, z) plus the Zoid's
   horizontal velocity (vx, vz, world units per game frame). */
#define PORT_ZOID_FOOTSTEP_MAX 32
typedef struct PortZoidFootstepFrame {
    int count;
    float xyzv[PORT_ZOID_FOOTSTEP_MAX][5];
} PortZoidFootstepFrame;

/* Returns the pending events (up to max), then clears them. */
int port_zoid_footsteps(float *xyzv, int max);
void port_gfx_publish_zoid_footsteps(const PortZoidFootstepFrame *frame);

enum PortFootstepMode { FOOTSTEP_NATIVE, FOOTSTEP_FROXEL, FOOTSTEP_CONTACT };
int port_footstep_mode(void);

/* Read on the game thread when snapshotting the frame's applied lighting. */
float port_game_visor_emission(void);
float port_game_zoid_ambient_gain(void);
struct HSD_LObj;
struct HSD_JObj;
unsigned int port_game_projectile_rgb(struct HSD_JObj *model);
float port_game_projectile_texture_rgb(unsigned fmt, const void *data, unsigned w, unsigned h,
                                     const void *palette, unsigned palette_fmt, unsigned entries, float rgb[3]);
void port_game_add_projectile_light(struct HSD_LObj *light, int missile, unsigned int rgb);
void port_game_restore_projectile_lights(void);
int port_battle_primary_camera(void);

int port_menu_scene_active(void);
void port_scene_fade_begin(void);
typedef enum {
    PORT_LOAD_HIDDEN, PORT_LOAD_LOCAL, PORT_LOAD_WAIT_PEER, PORT_LOAD_READY, PORT_LOAD_SOLO
} PortBattleLoad;
/* The producer records boot progress with each loading frame. */
typedef enum { PORT_BOOT_NONE, PORT_BOOT_PAINT, PORT_BOOT_DATA, PORT_BOOT_PORTRAITS, PORT_BOOT_STORY } PortBootPhase;
typedef struct { PortBootPhase phase; int done, total; } PortBootProgress;
void port_boot_progress(PortBootPhase phase, int done, int total);
PortBootProgress port_frame_boot_progress(void);
void port_boot_prepare_paint(void);
int port_boot_cancel_paint(void);
void port_battle_loading_begin(void);
void port_battle_loading_update(PortBattleLoad state);
PortBattleLoad port_battle_loading_state(void);
int port_battle_fade_ready(void);
void port_battle_fade_end(void);
void port_scene_fade_record(void);
float port_scene_fade_alpha(void);
int port_config_menu_scene(void);
int port_config_zi_sky(void);
int port_config_hud_vector(void);
/* Game thread, immediately after polling pads. True requests ordinary battle teardown. */
int port_menu_scene_input(void);

#ifdef __cplusplus
}
#endif

#endif
