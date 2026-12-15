extern "C" {
#include "../../src/game/main_unit_internal.h"
#include "../src/net_zoids_arena.h"
#include "net_zoids_load.h"
#include "net_battle_internal.h"

enum { NativeBattleMapFamily = 0, NativeBattleType = 1, OnlineLobbyReturnType = 201 };

int zoids_load_attempt_map(const BattleConfig *config)
{
    ZoidsNetArena arena;
    if (!zoids_catalog_arena(config->campaign_stage, config->arena_variant, &arena)) return 0;
    arena.difficulty = config->difficulty;
    if (!zoids_config_matches_arena(config, &arena) ||
        !rdMapInfo(NativeBattleMapFamily, config->arena_record_id) ||
        mgI.f2AD4 != config->physical_stage_id) return 0;
    if (zoids_stress_enemies && config->arena_record_id == 5) zoids_stress_map(&mgI);
    GameMode.game_type = NativeBattleType;
    GameMode.map = config->campaign_stage;
    GameMode.f24 = config->arena_variant;
    return zoids_prepare_roster(config);
}

int zoids_prepare_attempt(void)
{
    ZoidsNetPrepare attempt;
    BattleConfig config;
    if (!zoids_take_prepare(&attempt) || !zoids_lobby_attempt(0, &config) ||
        !zoids_load_attempt_map(&config)) {
        zoids_lobby_cancel();
        GameMode.game_type = OnlineLobbyReturnType;
        return 0;
    }
    port_net_zoids_reset_step();
    OSReport("ZOIDS BATTLE: arena B%03d stage=%d loaded roster humans=%u cpu=%u\n",
             config.arena_record_id, config.physical_stage_id, zoids_lobby_player_count(),
             config.roster_count - zoids_lobby_player_count());
    if (zoids_lobby_player() == ZOIDS_HOST)
        OSReport("ZOIDS BATTLE: host difficulty=%d\n", config.difficulty);
    OSReport("ZOIDS BATTLE: native selection stage=%u variant=%u fingerprint=%08x\n",
             config.campaign_stage, config.arena_variant, config.arena_fingerprint);
    return 1;
}

}
