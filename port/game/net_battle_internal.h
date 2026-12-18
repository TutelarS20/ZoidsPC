#ifndef NET_BATTLE_INTERNAL_H
#define NET_BATTLE_INTERNAL_H
#include "../include/port_host.h"

int net_step_pad(int channel, PortPad *pad);
void net_new_round(void);
void net_story_reset_rounds(void);
int port_net_prepare_mission_map(void);
int port_net_mission_player_zoid(int role);
typedef enum MissionReason {
    MissionReason_None = 0,
    MissionReason_HostDown = 3,
    MissionReason_JoinDown = 4,
    MissionReason_BothDown = 5,
    MissionReason_InvalidRoster = 6
} MissionReason;
MissionReason mission_human_defeat(void);
int port_net_mission_defeat(void);
enum { NET_SHOTS = 30, NET_SHOT_POOL = 200 };
#ifdef __cplusplus
struct HudEquip {
    int ammo[20][4];
    int selected_mount;
    int engaged_mount;
};
bool mission_equipment(int role, int identity, HudEquip *state, bool apply);
struct NetEquipment {
    int ammo[2], mount, animation, target;
};
void net_equipment(int side, NetEquipment *state, int apply);
struct NetShot {
    unsigned id;
    int bullet;
    float pos[3], rotation[3];
};
// Only the Battle/Squad stream carries these fields. Keep legacy NetShot intact.
struct ZbShotVisual {
    unsigned short hit, frame16;
    unsigned char clip, mask;
    unsigned short wide;
    // Compact records keep exact signed 1/64 steps. Wide records use world coordinates.
    float point[7][3];
    bool valid() const { return clip <= 1 && mask < 128 && (!mask || (mask & 1)) && (!wide || mask); }
    float position(int j, int k, float origin) const {
        return wide ? point[j][k] : origin + point[j][k] / 64.f;
    }
    void capture(const float origin[3], bool allow_wide) {
        for (int j = 0; allow_wide && j < 7; ++j) {
            if (!(mask & (1u << j))) continue;
            for (int k = 0; k < 3; ++k) {
                float x = (point[j][k] - origin[k]) * 64.f;
                if (x > 32767 || x < -32768) { wide = 1; return; }
            }
        }
        for (int j = 0; j < 7; ++j) {
            if (!(mask & (1u << j))) continue;
            for (int k = 0; k < 3; ++k) {
                float x = (point[j][k] - origin[k]) * 64.f;
                point[j][k] = x >= 32767 ? 32767 : x <= -32768 ? -32768 :
                              x > 0 ? (int)(x + .5f) : x < 0 ? (int)(x - .5f) : 0;
            }
        }
    }
};
static_assert(sizeof(ZbShotVisual) == 92);
int net_capture_shots(NetShot *out, unsigned *human_shots = nullptr, int capacity = NET_SHOTS,
                      ZbShotVisual *visuals = nullptr, bool wide_trails = false);
void squad_trace_host(unsigned tick);
void squad_trace_ids(const unsigned *generations, const int *ages, unsigned capacity);
void squad_trace_projectiles(unsigned tick, const NetShot *shots, int active);
void squad_trace_display(unsigned tick, int shown);
int net_present_shots(const NetShot *a, const NetShot *b, float t, unsigned *emitters = nullptr,
                      int capacity = NET_SHOTS, const ZbShotVisual *start = nullptr,
                      const ZbShotVisual *end = nullptr);
void zb_trace_trail(unsigned tick, unsigned id);
void net_trace_displayed_shots(unsigned tick, unsigned previous, unsigned hud, float blend);
void mission_reset_shot_ids(void);
int port_net_zoids_receive(int kind, const u8 *data, int length);
void port_net_zoids_send(u32 attempt, u32 tick, int final_frame);
void port_net_zoids_send_final_frame(void);
void port_net_zoids_reset(u32 attempt);
int port_net_zoids_replica_step(u32 attempt);
int port_net_zoids_freeze(u32 attempt, u32 tick);
void port_net_zoids_reset_step(void);
#endif
#endif
