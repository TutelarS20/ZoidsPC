#ifndef PORT_NET_ZOIDS_LOAD_H
#define PORT_NET_ZOIDS_LOAD_H

#include "../src/net_zoids.h"

#ifdef __cplusplus
extern "C" {
#endif
int zoids_load_attempt_map(const BattleConfig *config);
void zoids_init_attempt_units(void);
int zoids_commit_attempt_roster(const ZoidsNetPrepare *attempt);
int zoids_prepare_attempt(void);
void zoids_bind_attempt_cameras(void);
void zoids_update_dead_camera(void);
int zoids_view_channel(int player);
void zoids_result_camera(int player, int first, int won);
#ifdef __cplusplus
}
#endif
#endif
