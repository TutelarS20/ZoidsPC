extern "C" {
#include "../../src/game/main_unit_internal.h"
#include "../src/net_zoids_rewards.h"
#include "../src/zoids_battle_spec.h"
#include "net_battle_internal.h"

void ttlMain_BattleFlagChkSet_vs3(void);
void menuZoidBattle_NonSaveData_InitData_vs3(void);
void menuZoidBattle_SaveData_AddData_vs3(void);
}

namespace {
constexpr int kBpShownOffset = 6;
constexpr int kNativeWin = 2;
constexpr int kNativeWinFlag = 1;
constexpr int kMaxMoney = 999999999;
constexpr s32 kMaxPlayTime = 0x7fffffff;
constexpr int kRankSum = 48;
constexpr int kLastRank = 49;
constexpr unsigned kMaxRank = 5;
unsigned partner_slot = ZOIDS_BP_NATIVE_PARTNER;
bool silent_unlocks;

GameSaveRecord &native_record() { return *reinterpret_cast<GameSaveRecord *>(IveSave); }

// Resolve the award once on Host. Both screens animate the replicated rows
// independently, so skipping the tally never changes the score.
unsigned finish_native_bp(const s32 (&rows)[ZOIDS_BP_ROWS], unsigned partner)
{
    const auto old_timer = bpTm;
    const auto old_rank = GameMode.f40;
    s32 old_bp[12];
    for (unsigned i = 0; i < sizeof old_bp / sizeof *old_bp; ++i) old_bp[i] = bp[i];
    for (int i = 0; i < ZOIDS_BP_ROWS; ++i) bp[i] = bp[kBpShownOffset + i] = rows[i];
    bpTm = {ZOIDS_BP_REVEAL, ZOIDS_BP_FINISH};
    GameMode.f40 = 0;
    partner_slot = partner;
    putBP_vs3();
    const unsigned rank = GameMode.f40;
    partner_slot = ZOIDS_BP_NATIVE_PARTNER;
    for (unsigned i = 0; i < sizeof old_bp / sizeof *old_bp; ++i) bp[i] = old_bp[i];
    bpTm = old_timer;
    GameMode.f40 = old_rank;
    return rank;
}

struct NativeRewardScope {
    const GameMode3 mode = GameMode;
    const s32 winner = winF;
    const GameSaveRecord record = native_record();
    GameSaveRecord &flags = *reinterpret_cast<GameSaveRecord *>(IveSaveFlag);
    const GameSaveRecord old_flags = flags;

    NativeRewardScope(const GameSaveRecord &save, const GameSaveRecord &new_flags,
                      const BattleConfig &config)
    {
        native_record() = save;
        flags = new_flags;
        GameMode.game_type = ZOIDS_NATIVE_BATTLE_MODE;
        GameMode.win = kNativeWin;
        GameMode.map = config.campaign_stage;
        GameMode.f24 = config.arena_variant;
        winF = kNativeWinFlag;
        silent_unlocks = true;
    }
    ~NativeRewardScope()
    {
        silent_unlocks = false;
        native_record() = record;
        flags = old_flags;
        GameMode = mode;
        winF = winner;
    }
};

void advance_native_stage(GameSaveRecord &save)
{
    if (GameMode.map == ZOIDS_BATTLE_STAGES - 1) {
        // Native ending's save branch; do not persist the transient post-credits increment.
        GameMode.map = 0;
        save.field_1C87 = save.field_1C8D = 0;
        GameMode.f24 = 0;
    } else {
        ++GameMode.map;
    }
    save.stage = save.next_stage = (s8)GameMode.map;
    save.field_1C89 = (s8)zoids_battle_record_for_stage(save.next_stage, GameMode.f24);
}

unsigned rank_sum(const GameSaveRecord &save, unsigned rank)
{
    const int previous = save.system_flags[kRankSum];
    const unsigned sum = (previous > 0 ? (unsigned)previous : 0) + rank;
    constexpr unsigned max_sum = kMaxRank * ZOIDS_BATTLE_STAGES;
    return sum > max_sum ? max_sum : sum;
}
}

extern "C" unsigned zoids_bp_partner_slot(void) { return partner_slot; }
extern "C" int zoids_native_rewards_silent(void) { return silent_unlocks; }

extern "C" void zoids_native_init_catalog(void)
{
    const bool previous = silent_unlocks;
    silent_unlocks = true;
    menuZoidBattle_NonSaveData_InitData_vs3();
    silent_unlocks = previous;
}

extern "C" void zoids_bp_award(ZoidsBattleResult *result)
{
    const unsigned join = zoids_roster_slot_for_identity(ZOIDS_JOIN);
    const auto &leader = Zoid[ZOIDS_LEADER_SLOT];
    // The native tally has one partner row. Keep its scale for three allies.
    s32 partner_hp = Zoid[join].health;
    if (zoids_squad_active()) {
        const unsigned count = zoids_lobby_player_count();
        partner_hp = 0;
        for (unsigned player = 1; player < count; ++player) {
            const int slot = zoids_roster_slot_for_identity(player);
            if (slot >= 0 && Zoid[slot].health > 0) partner_hp += Zoid[slot].health;
        }
        partner_hp /= (s32)(count - 1);
    }
    s32 rows[ZOIDS_BP_ROWS];
    zoids_bp_rows(rows, (s32)result->remaining_ticks, leader.health,
                  partner_hp, leader.field_1DC8, leader.field_1DCC);
    // The native reveal starts at zero and only counts positive rows.
    for (auto &row : rows) if (row < 0) row = 0;
    result->time_bp = rows[0];
    result->host_hp_bp = rows[1];
    result->join_hp_bp = rows[2];
    result->bonus_bp[0] = rows[3];
    result->bonus_bp[1] = rows[4];
    for (auto row : rows) result->total_bp += (unsigned)row;
    result->rank = finish_native_bp(rows, join);
}

extern "C" void zoids_native_add_play_time(GameSaveRecord *save, unsigned ticks)
{
    const unsigned seconds = ticks / ZOIDS_RESULT_TICKS_PER_SECOND;
    const unsigned room = (unsigned)(kMaxPlayTime - save->play_time);
    save->play_time += (s32)(seconds > room ? room : seconds);
}

extern "C" void zoids_native_victory(GameSaveRecord *save, GameSaveRecord *flags,
                                     const BattleConfig *config, const ZoidsBattleResult *result)
{
    NativeRewardScope scope(*save, *flags, *config);
    auto &draft = native_record();
    const unsigned room = (unsigned)(kMaxMoney - draft.money);
    draft.money += (s32)(result->total_bp > room ? room : result->total_bp);
    draft.system_flags[kRankSum] = result->campaign_rank ? 0 : (s8)rank_sum(draft, result->rank);
    draft.system_flags[kLastRank] = result->campaign_rank ? 0 : (s8)result->rank;
    ttlMain_BattleFlagChkSet_vs3();
    menuZoidBattle_SaveData_AddData_vs3(); // Includes clearFlagThink_vs3(0, 1).
    advance_native_stage(draft);
    *save = draft;
    *flags = scope.flags;
}

extern "C" unsigned zoids_native_campaign_rank(const GameSaveRecord *save, unsigned rank)
{
    const unsigned average = rank_sum(*save, rank) / ZOIDS_BATTLE_STAGES;
    return average ? average : 1;
}
