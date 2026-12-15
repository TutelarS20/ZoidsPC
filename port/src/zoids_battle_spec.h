#ifndef PORT_ZOIDS_BATTLE_SPEC_H
#define PORT_ZOIDS_BATTLE_SPEC_H

#include "net_zoids.h"

#ifdef __cplusplus
extern "C" {
#endif

enum {
    ZOIDS_BATTLE_STAGES = 10, ZOIDS_BATTLE_VARIANTS = 4,
    ZOIDS_BATTLE_MAP_UNITS = 17,
    ZOIDS_MAP_RIVAL = 1, ZOIDS_MAP_LEADER_START = 3, ZOIDS_MAP_ALLY_START = 4
};

typedef struct {
    int kind;
    int enabled, human_index, model;
} ZoidsBattleUnit;

typedef struct {
    int leader, ally;
    unsigned rival_count;
    uint16_t rival[ZOIDS_NET_MAX_CPU];
} ZoidsBattleSpawns;

typedef enum {
    ZOIDS_NATIVE_ONGOING, ZOIDS_NATIVE_VICTORY, ZOIDS_NATIVE_DRAW, ZOIDS_NATIVE_DEFEAT
} ZoidsNativeOutcome;

int zoids_battle_menu_variant(int selector);
int zoids_battle_record_for_stage(unsigned stage, unsigned variant);
int zoids_battle_spawns(const ZoidsBattleUnit units[ZOIDS_BATTLE_MAP_UNITS],
                        ZoidsBattleSpawns *spawns);
ZoidsNativeOutcome zoids_battle_native_end(int leader_dying, int opponents_alive);
int zoids_battle_native_opponent(int loaded, int team, int leader_team,
                                int dying, int death_protected);
int zoids_battle_native_final(unsigned stage, ZoidsNativeOutcome outcome);
int zoids_battle_native_damage(int difficulty, int friendly, int damage);

#ifdef __cplusplus
}
#endif
#endif
