#include "zoids_battle_spec.h"
#include "../../include/game_difficulty.h"

int zoids_battle_menu_variant(int selector)
{
    return selector >= 0 && selector < ZOIDS_BATTLE_VARIANTS ? selector : 0;
}

int zoids_battle_record_for_stage(unsigned stage, unsigned variant)
{
    if (stage >= ZOIDS_BATTLE_STAGES || variant >= ZOIDS_BATTLE_VARIANTS) return -1;
    return (int)(stage * ZOIDS_BATTLE_VARIANTS + variant);
}

int zoids_battle_spawns(const ZoidsBattleUnit units[ZOIDS_BATTLE_MAP_UNITS],
                        ZoidsBattleSpawns *spawns)
{
    ZoidsBattleSpawns s = {.leader = -1, .ally = -1};
    for (unsigned i = 0; i < ZOIDS_BATTLE_MAP_UNITS; ++i) {
        const ZoidsBattleUnit *u = &units[i];
        switch (u->kind) {
        case 0: break;
        case ZOIDS_MAP_LEADER_START:
            if (s.leader >= 0) return 0;
            s.leader = (int)i;
            break;
        case ZOIDS_MAP_ALLY_START:
            if (s.ally >= 0) return 0;
            s.ally = (int)i;
            break;
        case ZOIDS_MAP_RIVAL:
            if (!u->enabled) break;
            /* Native team is (human_index + 1) & 1. This profile has
               no room for additional friendly map actors. */
            if (u->human_index != 0 || u->model < 0 || u->model >= 300 ||
                s.rival_count == ZOIDS_NET_MAX_CPU) return 0;
            s.rival[s.rival_count++] = (uint16_t)i;
            break;
        default: return 0;
        }
    }
    if (s.leader < 0 || s.ally < 0 || !s.rival_count) return 0;
    *spawns = s;
    return 1;
}

ZoidsNativeOutcome zoids_battle_native_end(int leader_dying, int opponents_alive)
{
    if (!leader_dying) return opponents_alive ? ZOIDS_NATIVE_ONGOING : ZOIDS_NATIVE_VICTORY;
    return opponents_alive ? ZOIDS_NATIVE_DEFEAT : ZOIDS_NATIVE_DRAW;
}

int zoids_battle_native_opponent(int loaded, int team, int leader_team,
                                int dying, int death_protected)
{
    return loaded && team != leader_team && (!dying || death_protected);
}

ZoidsNetResult zoids_eval_result(int native_end, uint32_t ticks_remaining, int aborted)
{
    if (aborted) return ZOIDS_RESULT_ABORTED;
    switch (native_end) {
    case ZOIDS_NATIVE_ONGOING:
        return ticks_remaining ? ZOIDS_RESULT_ONGOING : ZOIDS_RESULT_DRAW;
    case ZOIDS_NATIVE_VICTORY: return ZOIDS_RESULT_VICTORY;
    case ZOIDS_NATIVE_DRAW: return ZOIDS_RESULT_DRAW;
    case ZOIDS_NATIVE_DEFEAT: return ZOIDS_RESULT_DEFEAT;
    default: return ZOIDS_RESULT_ABORTED;
    }
}

int zoids_battle_native_final(unsigned stage, ZoidsNativeOutcome outcome)
{
    return stage == ZOIDS_BATTLE_STAGES - 1 && outcome == ZOIDS_NATIVE_VICTORY;
}

int zoids_battle_native_damage(int difficulty, int friendly, int damage)
{
    return difficulty == ZOIDS_BATTLE_EASY && friendly ? damage / 2 : damage;
}
