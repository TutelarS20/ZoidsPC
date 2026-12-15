#ifndef PORT_ONLINE_RESULT_H
#define PORT_ONLINE_RESULT_H

#include "net_zoids.h"
#include "../include/port_host.h"

#ifdef __cplusplus
extern "C" {
#endif

enum { ZOIDS_RESULT_BANNER_FRAMES = 90, ZOIDS_VICTORY_DELAY_SECONDS = 2, ZOIDS_DEFEAT_DELAY_FRAMES = 181 };
typedef struct PortOnlineResult {
    int visible, choosing, cleared_stage;
    unsigned panel_frame;
    float camera_fade, exit_fade;
    unsigned tally_frame, can_skip, show_rank, shown[6];
    ZoidsBattleResult battle;
    ZoidsResultChoice local, peer;
    int squad;
} PortOnlineResult;

void port_online_result_publish(const PortOnlineResult *view);
PortOnlineResult port_online_result_view(void);
int port_zoids_result_publish_host(ZoidsNetResult outcome, ZoidsResultReason reason,
                                   unsigned elapsed, unsigned remaining);
int port_zoids_result_active(void);
int port_zoids_result_orbit(void);
void port_zoids_check_host_end(void);
int port_zoids_online_end(void);
void port_zoids_filter_dead_pad(int identity, PortPad *pad);
void zoids_battle_debug_kill_enemies(void);
void zoids_tally_step(PortOnlineResult *view, unsigned frame, int skip);
void port_zoids_result_step(void);
void port_zoids_result_clear(void);

#ifdef __cplusplus
}
#endif
#endif
