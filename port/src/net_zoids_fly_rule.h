#ifndef PORT_NET_ZOIDS_FLY_RULE_H
#define PORT_NET_ZOIDS_FLY_RULE_H

#include "net_zoids.h"

enum {
    ZOIDS_FLY_HOST = 1u << 0,
    ZOIDS_FLY_JOIN = 1u << 1,
    ZOIDS_FLY_DATA_MISSING = 1u << ZOIDS_PARTY_CAPACITY,
    ZOIDS_FLY_PLAYERS = ZOIDS_FLY_DATA_MISSING - 1
};

#ifdef __cplusplus
extern "C" {
#endif
uint8_t zoids_fly_check(const BattleConfig *config);
int zoids_fly_valid_status(uint8_t status);
uint8_t zoids_lobby_fly_status(void);
const char *zoids_fly_message(uint8_t status, unsigned player);
#ifdef __cplusplus
}
#endif

#endif
