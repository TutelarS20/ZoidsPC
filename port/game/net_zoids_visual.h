#ifndef PORT_NET_ZOIDS_VISUAL_H
#define PORT_NET_ZOIDS_VISUAL_H

/* Value-only presentation data for the menu profile. No game pointers, pool
   indexes or engine struct layouts cross the wire. */
// At 60 Hz a 24-step outage spans the entire remote input lifetime.
// Treat it as a fresh sample instead of playing through old motion.
static inline bool zb_snapshot_expired(unsigned tick, unsigned current)
{
    return current > tick && current - tick >= 24;
}

// A missed freeze also breaks continuity, even for a short gap.
static inline bool zb_can_interpolate(unsigned previous, unsigned current, unsigned freeze)
{
    return previous && previous >= freeze && current > previous && !zb_snapshot_expired(previous, current);
}

struct ZbMotion {
    int clip;                  // -1: no animation resource bound
    float frame, height, pitch;
    float child[3];            // root-motion/ground corrections made by host
};

// Native 640x480 HUD coordinates. Four entries with twenty markers each.
struct ZbSight { short x, y, model; };
struct ZbHud {
    int timer, start, intro_tick;
    int hp, max_hp, part_hp[6], part_max[6];
    int option_type, energy, max_energy, option_ready;
    int selected, engaged, mount_count, ammo, lock_count, target;
    int mount_ammo[20];       // -1 means inactive/unknown
    unsigned in_range, radar_visible, map_visible;
    int radar_battle;
    float radar_range, map_range;
    int sight_count;
    ZbSight sights[80]; // Variable-length tail on the wire.
};

int zb_capture_motion(int slot, ZbMotion *out);
int zb_present_motion(int slot, const ZbMotion *motion, int bind);
void zb_capture_pilot_hud(int slot, ZbHud *out);
void zb_present_target(int slot, int target);
void zb_update_camera_projections(void);
void zb_capture_sights(int slot, void *camera, ZbHud *out);
bool zb_record_sight(int x, int y, int model);
bool zb_capturing_sights(void);
void zb_capture_weapon_hud(int slot, ZbHud *out);
void zb_present_weapon_mounts(void);
void zb_trace_mounts(unsigned tick, unsigned trail_tick);
void zb_trace_actions(unsigned tick);
int zb_weapon_distances(int slot, float *body_to_model, float *mount_to_model);
int zb_local_voice_slot(void);
bool zb_route_friendly_hit(unsigned slot);
int zb_join_visual_active(void);
bool zb_intro_ready(unsigned attempt, int player);
const ZbHud *zb_join_hud(void);
bool zb_join_health_bar(unsigned slot);
void zb_report_hud_drawn(int hp, int max_hp, int ammo, int lock);

#endif
