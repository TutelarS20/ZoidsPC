#include <string.h>
#include "net_squad_shop.h"
#include "net_zoids_native.h"
#include "net_zoids_rewards.h"
#include "../../include/game_difficulty.h"

_Static_assert(sizeof(((GameSaveRecord *)0)->system_flags) == ZOIDS_CAMPAIGN_FLAG_BYTES, "VS III flags");
_Static_assert(sizeof(((GameSaveRecord *)0)->owned_zoids) / sizeof(s16) == STOCK_CAPACITY, "VS III garage");

// Translate the shared inventory into the per-player records used by VS III.
void squad_project_farm(GameSaveRecord *save, const SquadProgress *progress,
                        const SquadProfile *player, unsigned seat, const ZoidsNetArena *arena)
{
    const SquadStock *stock = &progress->stock;
    *save = *zoids_native_catalog(progress->flags);
    save->has_data = 1;
    save->single_team = 0;
    save->partner_slot = save->field_15FA = -1;
    save->field_1600 = player->pilot;
    save->field_1602 = -1;
    save->money = progress->bp;
    save->system_flags[ZOIDS_BATTLE_DIFFICULTY_FLAG] = ZOIDS_BATTLE_NORMAL;
    save->stage = save->next_stage = progress->stage;
    save->field_1C89 = arena->arena_record_id;
    save->map_no = arena->physical_stage_id;
    // BUY keeps its native order. Only the owned hangar changes with purchases.
    save->owned_zoid_count = 0;
    memset(save->owned_zoids, -1, sizeof save->owned_zoids);
    for (unsigned row = 0; row < STOCK_STARTERS + STOCK_MODELS; ++row) {
        unsigned model = row < STOCK_STARTERS ? stock_starter(row) : row - STOCK_STARTERS;
        if (!stock_in_hangar(stock, model)) continue;
        if (row >= STOCK_STARTERS && stock_is_starter(model)) continue;
        if (player->model == model) save->zoid_slot = save->owned_zoid_count;
        zoids_native_default_parts(save, save->owned_zoid_count++, model);
    }
    save->field_15F4 = save->owned_zoids[save->zoid_slot];
    save->owned_part_count = 0;
    const SquadKit *kit = &stock->kit[seat];
    const uint16_t *parts = kit->model == save->field_15F4 ? kit->part : NULL;
    zoids_native_apply_kit(save, parts, player->colors);
    save->owned_part_count = save->shop_count = 0;
    memset(save->owned_parts, -1, sizeof save->owned_parts);
    for (unsigned id = 0; id < STOCK_PARTS; ++id) {
        save->shop_flag[id] = save->shop_flag[id] && zoids_store_price(id, 0) > 0;
        save->shop_count += save->shop_flag[id];
        for (unsigned n = stock_free(stock, id); n && save->owned_part_count < STOCK_PARTS; --n)
            save->owned_parts[save->owned_part_count++] = id;
    }
}

void squad_victory(SquadProgress *progress, const BattleConfig *config, const ZoidsBattleResult *result)
{
    GameSaveRecord save = *zoids_native_catalog(progress->flags), flags = {0};
    memcpy(flags.system_flags, progress->flags, sizeof progress->flags);
    save.money = progress->bp;
    save.stage = save.next_stage = progress->stage;
    save.system_flags[ZOIDS_BATTLE_DIFFICULTY_FLAG] = ZOIDS_BATTLE_NORMAL;
    zoids_native_victory(&save, &flags, config, result);
    memcpy(progress->flags, flags.system_flags, sizeof progress->flags);
    progress->bp = save.money;
    progress->stage = save.next_stage;
    progress->variant = config->arena_variant; // Remember the last route across the stage-zero save.
    progress->ranked = progress->stage ? progress->ranked + 1 : 0;
    progress->rank_sum = progress->stage ? progress->rank_sum + (result->rank ? result->rank : 1) : 0;
}
