#include "../src/zoids_battle_spec.h"
#include "../src/net_zoids_arena.h"
#include "../src/net_zoids_wire.h"
#include "../src/net_zoids_round.h"
#include "../src/net_zoids_endrule.h"
#include "game_difficulty.h"

#include <assert.h>
#include <stdio.h>

static void native_rules(void)
{
    assert(zoids_battle_native_end(0, 1) == ZOIDS_NATIVE_ONGOING);
    assert(zoids_battle_native_end(1, 1) == ZOIDS_NATIVE_DEFEAT);
    assert(zoids_battle_native_end(1, 0) == ZOIDS_NATIVE_DRAW);
    assert(zoids_battle_native_end(0, 0) == ZOIDS_NATIVE_VICTORY);
    assert(zoids_battle_native_opponent(1, 1, 0, 1, 1));
    assert(!zoids_battle_native_opponent(1, 1, 0, 1, 0));
    assert(!zoids_battle_native_opponent(1, 0, 0, 0, 0));
    assert(!zoids_battle_native_opponent(0, 1, 0, 0, 0));
    assert(zoids_battle_native_final(9, ZOIDS_NATIVE_VICTORY));
    assert(!zoids_battle_native_final(8, ZOIDS_NATIVE_VICTORY));
    assert(!zoids_battle_native_final(9, ZOIDS_NATIVE_DRAW));
    assert(!zoids_battle_native_final(9, ZOIDS_NATIVE_DEFEAT));
    assert(zoids_battle_native_damage(ZOIDS_BATTLE_NORMAL, 1, 9) == 9);
    assert(zoids_battle_native_damage(ZOIDS_BATTLE_EASY, 1, 9) == 4);
    assert(zoids_battle_native_damage(ZOIDS_BATTLE_EASY, 0, 9) == 9);
    assert(zoids_eval_result(ZOIDS_NATIVE_ONGOING, ZOIDS_NET_NO_TIME_LIMIT, 0) == ZOIDS_RESULT_ONGOING);
    assert(zoids_eval_result(ZOIDS_NATIVE_ONGOING, 0, 0) == ZOIDS_RESULT_DRAW);
    assert(zoids_eval_result(ZOIDS_NATIVE_VICTORY, 0, 0) == ZOIDS_RESULT_VICTORY);
    assert(zoids_eval_result(ZOIDS_NATIVE_DEFEAT, 0, 0) == ZOIDS_RESULT_DEFEAT);
    assert(zoids_eval_result(ZOIDS_NATIVE_DRAW, 7, 0) == ZOIDS_RESULT_DRAW);
    assert(zoids_eval_result(ZOIDS_NATIVE_VICTORY, 7, 1) == ZOIDS_RESULT_ABORTED);
    assert(zoids_eval_result(99, 7, 0) == ZOIDS_RESULT_ABORTED);
    assert(zoids_round_retry_action(1) == ZOIDS_RESULT_CONTINUE);
    assert(zoids_round_retry_action(0) == ZOIDS_RESULT_RETRY);
    assert(zoids_round_closed_outcome(ZOIDS_RESULT_ONGOING, 1) == ZOIDS_RESULT_ABORTED);
    assert(zoids_round_closed_outcome(ZOIDS_RESULT_VICTORY, 1) == ZOIDS_RESULT_VICTORY);
}

static void online_end_rule(void)
{
    for (int host = 0; host <= 1; ++host)
        for (int join = 0; join <= 1; ++join)
            for (int rivals = 0; rivals <= 1; ++rivals) {
                ZoidsOnlineEndState s = {host, join, rivals};
                const ZoidsNativeOutcome expected =
                    (host || join) ? (rivals ? ZOIDS_NATIVE_ONGOING :
                                      ZOIDS_NATIVE_VICTORY) :
                    (rivals ? ZOIDS_NATIVE_DEFEAT : ZOIDS_NATIVE_DRAW);
                assert(zoids_online_end_rule(s) == expected);
            }
}

static void native_catalog(void)
{
    ZoidsBattleUnit units[ZOIDS_BATTLE_MAP_UNITS] = {
        [1] = {ZOIDS_MAP_RIVAL, 1, 0, 17}, [2] = {ZOIDS_MAP_RIVAL, 1, 0, 86},
        [3] = {ZOIDS_MAP_LEADER_START, 0}, [4] = {ZOIDS_MAP_ALLY_START, 1}
    };
    ZoidsBattleSpawns s;
    assert(zoids_battle_record_for_stage(1, 1) == 5);
    assert(zoids_battle_record_for_stage(3, 1) == 13);
    assert(zoids_battle_record_for_stage(9, 1) == 37);
    assert(zoids_battle_record_for_stage(9, 2) == 38);
    assert(zoids_battle_record_for_stage(9, 3) == 39);
    assert(zoids_battle_record_for_stage(10, 0) == -1);
    assert(zoids_battle_record_for_stage(9, 4) == -1);
    assert(zoids_battle_menu_variant(9 % ZOIDS_BATTLE_VARIANTS) == 1);
    assert(zoids_battle_menu_variant(-1) == 0 && zoids_battle_menu_variant(4) == 0);
    assert(zoids_battle_spawns(units, &s));
    assert(s.leader == 3 && s.ally == 4 && s.rival_count == 2 && s.rival[0] == 1 && s.rival[1] == 2);
    units[2] = units[3]; units[3] = units[4]; units[3].enabled = 0; units[4].kind = 0;
    assert(zoids_battle_spawns(units, &s));
    assert(s.leader == 2 && s.ally == 3 && s.rival_count == 1 && s.rival[0] == 1);
    units[3].kind = 0;
    assert(!zoids_battle_spawns(units, &s));
}

static void config_codec(void)
{
    ZoidsNetArena a = {
        .arena_record_id = 5, .physical_stage_id = 62, .fingerprint = 123,
        .difficulty = ZOIDS_BATTLE_EASY, .campaign_stage = 1, .arena_variant = 1,
        .rules_id = ZOIDS_NET_BATTLE_RULES_NATIVE,
        .human_spawn = {3, 4}, .cpu_count = 2, .cpu_spawn = {1, 2}
    };
    BattleConfig c = {.schema = ZOIDS_NET_SCHEMA, .revision = 1}, decoded;
    uint8_t bytes[ZOIDS_NET_MAX_PAYLOAD];
    assert(zoids_config_apply_arena(&c, &a));
    c.roster[0].loadout.mount_count = 1;
    c.roster[0].loadout.mounts[0].part_id = 19;
    const size_t n = zoids_config_encode(&c, bytes, sizeof bytes);
    assert(n && bytes[49] == ZOIDS_BATTLE_EASY && bytes[50] == 1 && bytes[51] == 1);
    assert(zoids_config_decode(&decoded, bytes, n));
    assert(zoids_config_matches_arena(&decoded, &a));
    assert(decoded.roster[0].loadout.mounts[0].part_id == 19);
    assert(!zoids_config_decode(&decoded, bytes, n - 1));
    bytes[49] = ZOIDS_BATTLE_NORMAL; /* Valid value, but covered by the digest. */
    assert(!zoids_config_decode(&decoded, bytes, n));

    BattleConfig invalid = c;
    invalid.arena_record_id = 4;
    assert(!zoids_config_encode(&invalid, bytes, sizeof bytes));
    invalid.arena_variant = 0; /* A self-consistent substitution still isn't the save's arena. */
    assert(zoids_config_validate(&invalid));
    assert(!zoids_config_matches_arena(&invalid, &a));

    invalid = c;
    invalid.difficulty = ZOIDS_BATTLE_EASY + 1;
    assert(!zoids_config_validate(&invalid));
    invalid = c;
    invalid.roster[2].spawn_id = 3;
    assert(!zoids_config_validate(&invalid));
    invalid.roster[2].spawn_id = ZOIDS_BATTLE_MAP_UNITS;
    assert(!zoids_config_validate(&invalid));
    invalid = c;
    --invalid.roster_count; /* Decodable but not the full arena roster. */
    assert(zoids_config_encode(&invalid, bytes, sizeof bytes));
    assert(!zoids_config_matches_arena(&invalid, &a));
    invalid = c;
    invalid.roster[0].spawn_id = 4; invalid.roster[1].spawn_id = 3;
    assert(zoids_config_validate(&invalid));
    assert(!zoids_config_matches_arena(&invalid, &a));

    for (unsigned players = 2; players <= ZOIDS_PARTY_CAPACITY; ++players) {
        BattleConfig squad = {.schema = ZOIDS_SQUAD_SCHEMA, .revision = 1, .player_count = players};
        assert(zoids_config_apply_arena(&squad, &a));
        assert(squad.difficulty == ZOIDS_BATTLE_EASY);
        size_t easy_size = zoids_config_encode(&squad, bytes, sizeof bytes);
        assert(easy_size && zoids_config_decode(&decoded, bytes, easy_size));
        assert(zoids_config_matches_arena(&decoded, &a));
        bytes[ZOIDS_WIRE_CONFIG_DIFFICULTY] = ZOIDS_BATTLE_EASY + 1;
        assert(!zoids_config_decode(&decoded, bytes, easy_size));
        squad.difficulty = ZOIDS_BATTLE_NORMAL;
        size_t size = zoids_config_encode(&squad, bytes, sizeof bytes);
        assert(size && zoids_config_decode(&decoded, bytes, size));
        assert(zoids_config_players(&decoded) == players && decoded.roster_count == players + a.cpu_count);
        assert(decoded.roster[players].controller == ZOIDS_CPU);
        bytes[ZOIDS_WIRE_CONFIG_HEADER] = 255;
        assert(!zoids_config_decode(&decoded, bytes, size));
    }
    assert(c.roster_count == 2 + a.cpu_count);
    assert(c.roster[ZOIDS_JOIN].spawn_id == a.human_spawn[ZOIDS_JOIN]);
    /* Reject the old third ally even when it copies Join's exact build. */
    invalid = c;
    ZoidsNetRosterEntry *extra = &invalid.roster[invalid.roster_count++];
    *extra = c.roster[ZOIDS_JOIN];
    extra->controller = ZOIDS_CPU;
    extra->slot = 2;
    extra->spawn_kind = 2;
    assert(!zoids_config_validate(&invalid));
    assert(!zoids_config_encode(&invalid, bytes, sizeof bytes));
    invalid = c;
    invalid.roster[2].team = 0;
    assert(!zoids_config_validate(&invalid));
}

int main(void)
{
    native_rules();
    online_end_rule();
    native_catalog();
    config_codec();
    puts("ZOIDS online battle end rule and 2-4 player roster codec PASS");
    return 0;
}
