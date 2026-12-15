#include <SDL3/SDL.h>
#include "port.h"
#include "port_host.h"
#include "net_squad_progress.h"
#include "net_zoids_native.h"
#include "net_zoids_pilots.h"
#include "net_zoids_arena.h"
#include "port_debug.h"
#include "net_zoids_wire.h"
#include "zoids_battle_spec.h"
#include <string.h>

static ZoidsNetArena debug_arena;
static int active;

static ZoidsNetProposal debug_proposal(unsigned player)
{
    // Preserve the v16 fixture's pilot and colors.
    ZoidsNetProposal p = zoids_squad_preset(player);
    p.loadout.pilot_id = 0;
    p.loadout.color = (uint8_t)(player + 1);
    return p;
}

static int validate_proposal(unsigned player, const ZoidsNetProposal *p)
{
    const ZoidsNetProposal expected = debug_proposal(player);
    return zoids_proposal_equal(p, &expected);
}

static int validate_config(const BattleConfig *config)
{
    return zoids_config_matches_arena(config, &debug_arena);
}

int zoids_battle_debug_start(int host, const char *join_ip, unsigned record)
{
    const ZoidsNetCatalog catalog = {validate_proposal, validate_config};
    const ZoidsNetProposal proposal = debug_proposal(host ? 0 : 1);
    if (!zoids_catalog_arena(record / ZOIDS_BATTLE_VARIANTS, record % ZOIDS_BATTLE_VARIANTS,
                            &debug_arena) || !zoids_lobby_start(host, join_ip, &catalog)) return 0;
    if (!zoids_lobby_set_proposal(&proposal) || (host && !zoids_lobby_set_arena(&debug_arena))) {
        zoids_lobby_cancel();
        zoids_lobby_stop();
        return 0;
    }
    active = 1;
    return 1;
}

int zoids_squad_test_start(int host, const char *ip, unsigned record)
{
    const int count = port_dbg_int("squad_enemies");
    if (count && (record != 5 || count < 2 || count > ZOIDS_NET_MAX_CPU)) return 0;
    zoids_stress_enemies = count;
    active = zoids_squad_start(host, ip, record);
    return active;
}

int zoids_battle_debug_active(void) { return active; }

// Rotate the unlocked catalog through every seat and round-trip the actual
// Battle packet. A truncated pilot ID must fail even if it is a valid starter.
static int check_pilot_rosters(const GameSaveRecord *catalog, const ZoidsNetArena *arena)
{
    BattleConfig sent = {.schema = ZOIDS_SQUAD_SCHEMA, .player_count = ZOIDS_PARTY_CAPACITY, .revision = 1};
    BattleConfig received;
    uint8_t wire[ZOIDS_NET_MAX_PAYLOAD];
    const int count = catalog->person_count;
    if (count < ZOIDS_PARTY_CAPACITY || !zoids_config_apply_arena(&sent, arena)) return 0;
    for (int row = 0; row < count; ++row) {
        for (unsigned seat = 0; seat < sent.player_count; ++seat) {
            const int pilot = catalog->persons[(row + seat) % count];
            if (!zoids_pilot_allowed(catalog, pilot) ||
                !zoids_factory_loadout(stock_starter(seat), pilot, &sent.roster[seat].loadout)) return 0;
        }
        if (!zoids_config_digest(&sent, sent.digest)) return 0;
        const size_t length = zoids_config_encode(&sent, wire, sizeof wire);
        if (!length || !zoids_config_decode(&received, wire, length)) return 0;
        for (unsigned seat = 0; seat < sent.player_count; ++seat)
            if (received.roster[seat].loadout.pilot_id != catalog->persons[(row + seat) % count]) return 0;
    }
    return 1;
}

// Exercise the real victory and catalog paths on a disposable campaign.
// Neither the lobby account nor the user's saves participate in this probe.
static void check_routes(void)
{
    SquadProgress test = {0};
    const ZoidsBattleResult victory = {.rank = 3, .total_bp = 1};
    for (unsigned route = 0; route < ZOIDS_BATTLE_VARIANTS; ++route) {
        test.variant = route;
        for (unsigned stage = 0; stage < ZOIDS_BATTLE_STAGES; ++stage) {
            ZoidsNetArena arena;
            if (test.stage != stage || !squad_arena(&test, &arena) || arena.difficulty ||
                arena.arena_record_id != zoids_battle_record_for_stage(stage, route)) {
                port_log("SQUAD CHECK: failed route=%u stage=%u\n", route, stage);
                return;
            }
            BattleConfig config = {.campaign_stage = stage, .arena_variant = route,
                                   .arena_record_id = arena.arena_record_id};
            ZoidsBattleResult result = victory;
            result.campaign_rank = squad_final_rank(&test, result.rank);
            squad_victory(&test, &config, &result);
        }
        const GameSaveRecord *catalog = zoids_native_catalog(test.flags);
        port_log("SQUAD CHECK: route=%u stage=%u bp=%u finals=%02x catalog=%u pilots=%u\n",
                 route, test.stage, test.bp, (uint8_t)test.flags[14], (uint8_t)catalog->zoid_list_count,
                 (uint8_t)catalog->person_count);
    }
    const GameSaveRecord *all = zoids_native_catalog(test.flags);
    ZoidsNetArena arena;
    if (!squad_arena(&test, &arena) || !check_pilot_rosters(all, &arena))
        port_log("SQUAD CHECK: invalid pilot roster\n");
    else
        port_log("SQUAD CHECK: pilots=%d seats=%d\n", all->person_count, ZOIDS_PARTY_CAPACITY);
    for (unsigned i = 0; i < (uint8_t)all->zoid_list_count; ++i) {
        ZoidsNetLoadout loadout;
        unsigned id = all->zoid_list[i];
        if (!zoids_factory_loadout(id, 0, &loadout) || loadout.zoid_id != id || zoids_model_price(id, 0) <= 0)
            port_log("SQUAD CHECK: invalid model=%u\n", id);
    }
    port_log("SQUAD CHECK: complete\n");
}

void squad_trace_campaign(const SquadProgress *progress)
{
    if (SDL_getenv("ZOIDS_CHECK_ROUTES")) check_routes();
    const GameSaveRecord *catalog = zoids_native_catalog(progress->flags);
    port_log("SQUAD: catalog=%u pilots=%u\n", (uint8_t)catalog->zoid_list_count, (uint8_t)catalog->person_count);
    for (int i = 0; i < (uint8_t)catalog->zoid_list_count; ++i)
        port_log("SQUAD: buy row=%d model=%d\n", i, catalog->zoid_list[i]);
    for (int i = 0; i < catalog->person_count; ++i)
        port_log("SQUAD: pilot=%d variant=%d\n", catalog->persons[i], zoids_native_variant(catalog->persons[i]));
}
