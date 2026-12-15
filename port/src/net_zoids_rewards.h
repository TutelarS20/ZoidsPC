#pragma once

#include "net_zoids.h"
#include "../../include/game_save.h"

#ifdef __cplusplus
extern "C" {
#endif

enum { ZOIDS_BP_ROWS = 5, ZOIDS_BP_REVEAL = 60, ZOIDS_BP_FINISH = 300 };
enum { ZOIDS_BP_NATIVE_PARTNER = 2, ZOIDS_NATIVE_BATTLE_MODE = 1 };

void zoids_bp_rows(s32 rows[ZOIDS_BP_ROWS], s32 ticks, s32 leader_hp,
                   s32 partner_hp, s32 leader_bonus, s32 leader_bonus2);
unsigned zoids_bp_partner_slot(void);
void zoids_bp_award(ZoidsBattleResult *result);
unsigned zoids_native_campaign_rank(const GameSaveRecord *save, unsigned rank);
void zoids_native_victory(GameSaveRecord *save, GameSaveRecord *flags,
                          const BattleConfig *config, const ZoidsBattleResult *result);
void zoids_native_add_play_time(GameSaveRecord *save, unsigned ticks);
void zoids_native_init_catalog(void);
int zoids_native_rewards_silent(void);

#ifdef __cplusplus
}
#endif
