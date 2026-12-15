#ifndef ZOIDS_GAME_API_INTERNAL_H
#define ZOIDS_GAME_API_INTERNAL_H

#include "../include/port_debug_menu_bridge.h"

extern int g_battle_visual_active;
extern int g_debug_paused;

extern float g_sky_time;
extern float g_surface_wetness;
extern float g_rain_frame_time;
extern int g_menu_scene_sky_saved;
extern PortDbgSkyConfig g_menu_scene_saved_sky;

void sky_new_cloud_seed(int shared_seed);
void restore_sky_lighting(void);
void update_rain_motion(PortDbgRainFrame *rain, const void *cam);

#endif
