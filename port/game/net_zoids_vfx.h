#ifndef PORT_NET_ZOIDS_VFX_H
#define PORT_NET_ZOIDS_VFX_H

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif
struct HSD_JObj;
struct ZoidState;
struct Effect;
enum { ZB_FX_WORLD = 255, ZB_FX_ROOT = 30, ZB_FX_CHILD = 31, ZB_FX_FOOTSTEP = 56 };

void zb_record_effect(int type, int mode, const float *pos,
                      const struct HSD_JObj *source, const struct ZoidState *zoid);
void zb_record_footstep(const float *pos, float vx, float vz);
void zb_record_drift(const float *pos, float dx, float dz, int surface, int kind);
int zb_replay_effect(int type, int mode, const float matrix[3][4],
                      struct HSD_JObj *source, struct ZoidState *zoid, unsigned rgb);
int zb_replay_point_effect(int type, const float position[3]);
int zb_effect_has_point_basis(const float matrix[3][4]);
int zb_spawn_projectile_effect(int type, struct HSD_JObj *source, const float previous[3],
                               unsigned rgb);
void zb_seed_projectile_effect(struct Effect *effect, const float previous[3]);
void zb_detach_effects(struct HSD_JObj *source);
void zb_detach_beams(struct HSD_JObj *source);
void zb_clear_beams(void);
int zb_effect_mount_id(const struct ZoidState *zoid, const struct HSD_JObj *source);
struct HSD_JObj *zb_effect_mount(int slot, int mount);
int zb_dash_or_boost(const struct ZoidState *zoid);
const struct HSD_JObj *zb_dash_anchor(int slot);
void zb_flush_host_vfx(void);
void zb_present_result_vfx(u32 attempt);
int zb_sampling_pose(void);
void zb_sample_pose_animation(struct HSD_JObj *joint, float frame);
void zb_update_effects(void);
int zb_replay_dust(const float position[3]);

#ifdef __cplusplus
}
#endif
#endif
