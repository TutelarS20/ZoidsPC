#pragma once

/* Included with the native missile declarations in scope. */
void vs3_projectile_bind_trail(Missile3 *missile);
void vs3_projectile_step_trail(Missile3 *missile);
void vs3_projectile_light_start(Missile3 *missile);
unsigned vs3_projectile_color(Missile3 *missile);
void vs3_projectile_reset_colors(void);
bool zb_projectile_spawn(Missile3 *missile, int bullet);
struct ZbShotVisual;
int zb_projectile_present(Missile3 *missile, const float from[3], const float to[3],
                          const float rotation[3], float t, bool created,
                          const ZbShotVisual *prior, const ZbShotVisual *latest);
