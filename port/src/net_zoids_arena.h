#ifndef PORT_NET_ZOIDS_ARENA_H
#define PORT_NET_ZOIDS_ARENA_H

#include "net_zoids.h"

extern int zoids_stress_enemies;
void zoids_stress_map(void *map);

/* Resolve exactly one already selected record, without touching mgI. */
int zoids_catalog_arena(unsigned stage, unsigned variant, ZoidsNetArena *out);
int zoids_config_matches_arena(const BattleConfig *config, const ZoidsNetArena *arena);
int zoids_arena_equal(const ZoidsNetArena *a, const ZoidsNetArena *b);
int zoids_config_apply_arena(BattleConfig *config, const ZoidsNetArena *arena);

#endif
