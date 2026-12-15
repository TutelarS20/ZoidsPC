#ifndef TTL_BATTLE_LOADOUT_H
#define TTL_BATTLE_LOADOUT_H

#include "ttl_internal.h"

#ifdef __cplusplus
extern "C" {
#endif
enum { TTL_BATTLE_MOUNTS = 28, TTL_BATTLE_PART_SLOTS = 10, TTL_BATTLE_ADDITIONAL = 3 };

/* Writes only loadout fields of out. A missing mount is reported to strict callers. */
int ttl_battle_export_loadout(const GameSaveRecord *save, s16 slot, int partner,
                              GameZoidEntry *out);
#ifdef __cplusplus
}
#endif
#endif
