#pragma once
#include "net_zoids_wire.h"
#include "net_squad_stock.h"
typedef struct SquadProgress {
    unsigned stage, bp;
    unsigned ranked, rank_sum, variant, difficulty;
    int run_started;
    int8_t flags[ZOIDS_CAMPAIGN_FLAG_BYTES];
    SquadStock stock;
} SquadProgress;
unsigned squad_auto_variant(const SquadProgress *progress, unsigned preferred, unsigned roll);
unsigned squad_final_rank(const SquadProgress *progress, unsigned rank);
void squad_trace_campaign(const SquadProgress *progress);
void squad_resume(SquadProgress *progress);
void squad_victory(SquadProgress *progress, const BattleConfig *config, const ZoidsBattleResult *result);
int squad_save(int slot, const SquadProgress *progress, int create);
int squad_read(int slot, SquadProgress *progress, int *exists);
int squad_import_pair(int slot, SquadProgress *progress);
int squad_arena(const SquadProgress *progress, ZoidsNetArena *arena);
