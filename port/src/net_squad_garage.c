#include <SDL3/SDL.h>
#include <string.h>
#include <stddef.h>
#include "port.h"
#include "port_host.h"
#include "port_debug_menu_bridge.h"
#include "portrait_frame.h"
#include "paint.h"
#include "net_internal.h"
#include "net_join_stats.h"
#include "net_zoids_wire.h"
#include "net_zoids_arena.h"
#include "net_squad_profile.h"
#include "net_squad_shop.h"
#include "net_zoids_native.h"
#include "net_zoids_campaign.h"
#include "net_zoids_preview.h"
#include "zoids_battle_spec.h"


static struct {
    int active, host, slot, exists, save_failed, blocked, next, entered;
    unsigned result_attempt, ready, record;
    SquadProfile profiles[ZOIDS_PARTY_CAPACITY];
    uint64_t faces[ZOIDS_PARTY_CAPACITY];
    SquadProgress progress;
    SquadShop shop;
    unsigned sent_profile[ZOIDS_PARTY_CAPACITY];
    uint64_t profile_retry[ZOIDS_PARTY_CAPACITY];
    uint64_t send_at, last_ping[ZOIDS_PARTY_CAPACITY];
    int ping[ZOIDS_PARTY_CAPACITY];
} team;

static SquadAccount account(void)
{
    return (SquadAccount){&team.progress, team.profiles, team.slot, &team.exists};
}

void squad_sync_build(unsigned seat)
{
    SquadProfile *profile = &team.profiles[seat];
    if (!profile->generation) return;
    SquadKit *kit = &team.progress.stock.kit[seat];
    const unsigned model = profile->build.loadout.zoid_id;
    const uint16_t *parts = team.shop.bound && kit->model == model ? kit->part : NULL;
    ZoidsNetLoadout equipped;
    if (zoids_custom_loadout(model, profile->pilot, parts, profile->colors, &equipped))
        profile->build.loadout = equipped;
    // Equipment and paint, never nickname or seat, identify an Entry banner.
    const ZoidsNetLoadout *loadout = &profile->build.loadout;
    const uint8_t *appearance = (const uint8_t *)&loadout->zoid_id;
    const size_t bytes = sizeof *loadout - offsetof(ZoidsNetLoadout, zoid_id);
    const uint64_t hash = SDL_crc32(0x46414330u + PORTRAIT_FACE_VERSION, appearance, bytes);
    team.faces[seat] = (hash << 32) | SDL_crc32(0, &profile->style, sizeof profile->style);
    squad_set_build(seat, profile->generation, &profile->build);
}

int squad_campaign_active(void) { return team.active; }
unsigned long long squad_face(unsigned seat, ZoidsNetLoadout *model)
{
    if (seat >= zoids_lobby_player_count() || !team.faces[seat]) return 0;
    *model = team.profiles[seat].build.loadout;
    return team.faces[seat];
}

void squad_stop(void)
{
    squad_native_end();
    zoids_preview_request(-1);
    port_squad_hud_publish(NULL, 0, -1);
    memset(&team, 0, sizeof team);
}

const GameSaveRecord *squad_catalog(void)
{
    return zoids_native_catalog(team.progress.flags);
}

int squad_available(unsigned index)
{
    return team.shop.bound ? stock_in_hangar(&team.progress.stock, index)
                           : stock_is_starter(index) || stock_has_model(&team.progress.stock, index);
}

// The bound inventory is authoritative. A profile update alone cannot claim a Zoid.
int squad_model_owner(int type)
{
    return team.active && team.shop.bound ? stock_owner(&team.progress.stock, type) : -1;
}

unsigned long long squad_model_face(int type)
{
    const int seat = squad_model_owner(type);
    return seat >= 0 && team.profiles[seat].build.loadout.zoid_id == type ? team.faces[seat] : 0;
}

static int assigned(unsigned seat, unsigned index)
{
    return squad_available(index) &&
           (!team.shop.bound || team.progress.stock.kit[seat].model == index);
}

static void sync_local_model(unsigned seat)
{
    SquadProfile *p = &team.profiles[seat];
    if (!team.shop.bound || !p->generation || assigned(seat, p->model)) return;
    const unsigned index = team.progress.stock.kit[seat].model;
    squad_profile_edit(p, seat, SQUAD_SELECT, index);
    team.send_at = 0;
}

static int valid_build(unsigned seat, const ZoidsNetProposal *p)
{
    return seat < zoids_lobby_player_count() && team.profiles[seat].generation &&
           assigned(seat, team.profiles[seat].model) && zoids_proposal_equal(p, &team.profiles[seat].build);
}

static int valid_config(const BattleConfig *config)
{
    ZoidsNetArena arena;
    return config->schema == ZOIDS_SQUAD_SCHEMA && squad_arena(&team.progress, &arena) &&
           zoids_config_matches_arena(config, &arena);
}

static void select_arena(void)
{
    ZoidsNetArena arena;
    team.next = 0;
    team.blocked = !squad_arena(&team.progress, &arena) || !zoids_lobby_set_arena(&arena);
    if (!team.blocked) {
        team.record = arena.arena_record_id;
        if (team.shop.route_locked == ROUTE_SELECTED) squad_native_route(&arena);
    }
    port_log("SQUAD: stage=%u record=%u blocked=%d\n", team.progress.stage, team.record, team.blocked);
}

int squad_host_from_farm(void)
{
    if (net_zoids_session() || team.active) return 0;
    squad_stop();
    if (!squad_native_begin(&team.progress)) return 0;
    team.active = team.host = team.exists = 1;
    team.slot = SQUAD_NATIVE_SLOT;
    team.shop.revision = 1;
    team.shop.route_locked = ROUTE_RESUMED;
    const ZoidsNetCatalog catalog = {valid_build, valid_config};
    if (!zoids_squad_open(1, NULL, &catalog)) {
        squad_stop();
        return 0;
    }
    net_menu_session_limit(zoids_campaign_native_records()[0].owned_zoid_count);
    select_arena();
    port_log("FARM ROOM: Battle open stage=%u bp=%u\n", team.progress.stage, team.progress.bp);
    return 1;
}

int squad_start(int host, const PortOnlineLobbyActions *action)
{
    const int slot = action->slot, load = action->load;
    if (net_zoids_session()) return 0;
    squad_stop();
    if (host && squad_read(slot, &team.progress, &team.exists) != !!load) return 0;
    team.active = 1;
    team.host = host;
    if (host && load) {
        squad_resume(&team.progress);
        if (team.progress.stage || team.progress.run_started) {
            team.progress.run_started = 1;
            team.shop.route_locked = ROUTE_RESUMED;
        }
    }
    if (host && !load) {
        zoids_native_initial_flags(team.progress.flags);
        team.progress.bp = squad_catalog()->money;
    }
    unsigned models = 0;
    if (host) {
        for (unsigned id = 0; id < STOCK_MODELS; ++id)
            models += stock_has_model(&team.progress.stock, id);
        if (models < 2) { squad_stop(); return 0; }
    }
    team.shop.revision = host ? 1 : 0;
    team.slot = slot;
    const ZoidsNetCatalog catalog = {valid_build, valid_config};
    if (!zoids_squad_open(host, action->ipv4, &catalog)) {
        squad_stop();
        return 0;
    }
    if (host) net_menu_session_limit(models);
    if (host && SDL_getenv("ZOIDS_SQUAD_TRACE")) squad_trace_campaign(&team.progress);
    if (host) select_arena();
    return 1;
}

static void save_progress(void)
{
    team.save_failed = team.slot == SQUAD_NATIVE_SLOT ? !squad_native_commit(&team.progress)
                                                     : !squad_save(team.slot, &team.progress, !team.exists);
    if (!team.save_failed) team.exists = 1;
}

unsigned squad_campaign_final_rank(unsigned rank)
{
    return team.host ? squad_final_rank(&team.progress, rank) : 0;
}

void squad_campaign_result(const ZoidsBattleResult *result)
{
    unsigned attempt = zoids_lobby_attempt_number();
    BattleConfig config;
    if (!team.host || attempt == team.result_attempt || !zoids_lobby_attempt(NULL, &config) ||
        config.campaign_stage != team.progress.stage || config.arena_record_id != team.record) return;
    team.result_attempt = attempt;
    if (result->outcome == ZOIDS_RESULT_VICTORY) {
        squad_victory(&team.progress, &config, result);
        if (!team.progress.stage) {
            team.progress.run_started = 0;
            team.shop.route_locked = ROUTE_OPEN;
            port_log("SQUAD: cleared B%03u catalog=%u\n", team.record,
                     (uint8_t)squad_catalog()->zoid_list_count);
        }
        ++team.shop.revision;
        team.next = 1;
    }
    save_progress();
}

// Status is cosmetic. A guest reports only its own measured RTT to the host.
static int ping(unsigned seat, uint64_t now)
{
    if (seat == 0) return team.host ? 0 : net_join_rtt();
    if (seat == (unsigned)zoids_lobby_player()) return net_join_rtt();
    return !team.last_ping[seat] || now - team.last_ping[seat] > 4000 ? -1 : team.ping[seat];
}

static void send_status(uint64_t now)
{
    uint8_t wire[SQUAD_STATUS_BYTES] = {0};
    if (team.host) {
        wire[SQUAD_STATUS_READY] = squad_ready_mask();
        wire[SQUAD_STATUS_BLOCKED] = team.blocked;
        for (unsigned i = 1; i < zoids_lobby_player_count(); ++i)
            zoids_put16(wire + SQUAD_STATUS_RTT + 2 * i, (uint16_t)ping(i, now));
    } else
        zoids_put16(wire + SQUAD_STATUS_RTT, (uint16_t)net_join_rtt());
    net_menu_session_send(wire, sizeof wire, ZOIDS_MSG_SQUAD_STATUS);
}

int squad_receive(unsigned sender, int kind, const uint8_t *wire, int len)
{
    if (!team.active || sender >= zoids_lobby_player_count() || (!team.host && sender)) return 0;
    if (kind == ZOIDS_MSG_SQUAD_ORDER || kind == ZOIDS_MSG_SQUAD_STOCK)
        return shop_receive(&team.shop, account(), sender, kind, wire, len);
    int local = zoids_lobby_player();
    if (kind == ZOIDS_MSG_SQUAD_PROFILE) {
        if (len != SQUAD_PROFILE_BYTES || zoids_lobby_state() != ZOIDS_STATE_LOBBY) return 0;
        unsigned seat = wire[0];
        if (seat >= zoids_lobby_player_count() || seat == (unsigned)local || (team.host && seat != sender)) return 0;
        if (team.host && !assigned(seat, zoids_get16(wire + SQUAD_PROFILE_MODEL))) return 0;
        return squad_profile_receive(&team.profiles[seat], seat, wire);
    }
    if (kind != ZOIDS_MSG_SQUAD_STATUS || len != SQUAD_STATUS_BYTES) return 0;
    uint64_t now = SDL_GetTicks();
    if (team.host) {
        team.ping[sender] = (int16_t)zoids_get16(wire + SQUAD_STATUS_RTT);
        team.last_ping[sender] = now;
    } else {
        team.ready = wire[SQUAD_STATUS_READY];
        team.blocked = wire[SQUAD_STATUS_BLOCKED];
        for (unsigned i = 1; i < zoids_lobby_player_count(); ++i) {
            team.ping[i] = (int16_t)zoids_get16(wire + SQUAD_STATUS_RTT + 2 * i);
            team.last_ping[i] = now;
        }
    }
    return 1;
}

void squad_tick(void)
{
    const int garage = zoids_lobby_state() == ZOIDS_STATE_LOBBY;
    if (!garage && !net_zoids_arena_active()) return;
    const unsigned local = zoids_lobby_player();
    if (garage) {
        if (team.next) select_arena();
        SquadProfile *p = &team.profiles[local];
        if (!p->generation && team.shop.revision) squad_profile_edit(p, local, SQUAD_INITIALIZE, 0);
        if (team.host) shop_reconcile(&team.shop, account());
        if (!team.active) return;
        sync_local_model(local);
        // A host picking a route in a new lobby must not skip guest entry.
        if (!team.entered && team.shop.bound && p->generation &&
            team.shop.route_locked == ROUTE_RESUMED) {
            team.entered = 1;
            zoids_preview_request(team.progress.stage);
        }
        if (team.host && team.shop.bound && !team.blocked) zoids_lobby_begin();
    }
    uint64_t now = SDL_GetTicks();
    if (now < team.send_at) return;
    team.send_at = now + (garage ? 150 : 500);
    send_status(now);
    if (!garage) return;
    shop_send(&team.shop, account(), team.host);
    // Changes go out on the next lobby tick. Periodic refresh covers UDP loss
    // and late peers without repeating the full palette on every heartbeat.
    for (unsigned i = 0; i < zoids_lobby_player_count(); ++i) {
        unsigned generation = team.profiles[i].generation;
        if ((!team.host && i != local) || !generation) continue;
        if (team.sent_profile[i] == generation && now < team.profile_retry[i]) continue;
        squad_profile_send(&team.profiles[i], i);
        team.sent_profile[i] = generation;
        team.profile_retry[i] = now + 1000;
    }
}

void squad_members(PortSquadMember *members)
{
    uint64_t now = SDL_GetTicks();
    unsigned mask = team.host ? squad_ready_mask() : team.ready;
    for (unsigned i = 0; i < zoids_lobby_player_count(); ++i) {
        const SquadProfile *p = &team.profiles[i];
        PortSquadMember *m = &members[i];
        SDL_strlcpy(m->name, p->name, sizeof m->name);
        zoid_rt_copy_name(p->generation ? (int)p->model : -1, "...", m->model, sizeof m->model);
        m->pilot_id = p->generation ? p->pilot : -1;
        m->portrait = team.faces[i];
        m->ping = ping(i, now);
        m->ready = !!(mask & (1u << i));
    }
}

int squad_return_ready(unsigned stage, int new_run)
{
    // LobbyReturned can precede the stock packet carrying stage, BP and flags.
    if (team.progress.stage != stage) return 0;
    if (new_run) team.entered = 0;
    return 1;
}

int squad_entry_available(void)
{
    const int seat = zoids_lobby_player();
    return team.active && !team.entered && team.shop.bound &&
           zoids_lobby_state() == ZOIDS_STATE_LOBBY && seat >= 0 && team.profiles[seat].generation;
}

int squad_entry_begin(GameSaveRecord *draft)
{
    if (!squad_entry_available()) return 0;
    *draft = *squad_catalog();
    draft->field_1600 = team.profiles[zoids_lobby_player()].pilot;
    draft->field_1602 = -1;
    draft->single_team = 0;
    return 1;
}

int squad_entry_routes(void)
{
    return team.host && !team.shop.route_locked ? ZOIDS_BATTLE_VARIANTS : 0;
}

int squad_entry_confirm(unsigned pilot, unsigned route)
{
    if (!squad_entry_available() || route > (unsigned)squad_entry_routes()) return 0;
    const int seat = zoids_lobby_player();
    SquadProfile *profile = &team.profiles[seat];
    if (!squad_profile_edit(profile, seat, SQUAD_PILOT, pilot)) return 0;
    if (team.host && !team.shop.route_locked) {
        team.progress.variant = route ? route - 1 :
            squad_auto_variant(&team.progress, zoids_native_variant(pilot), SDL_rand_bits());
        team.shop.route_locked = ROUTE_SELECTED;
        select_arena();
        team.progress.run_started = 1;
        ++team.shop.revision;
    }
    team.entered = 1;
    team.send_at = 0;
    zoids_preview_request(team.progress.stage);
    return 1;
}

int squad_farm_ready(void) { return team.active && team.entered && team.shop.bound && team.shop.route_locked && !team.next; }

// Farm indexes a local save by slot. The wire protocol identifies a model
// by its native ID and carries the exclusive assignment in each player kit.
int squad_farm_refresh(GameSaveRecord *save, unsigned *revision)
{
    if (!squad_farm_ready() || *revision == team.shop.revision) return 0;
    const int seat = zoids_lobby_player();
    if (seat < 0) return 0;
    ZoidsNetArena arena;
    if (!squad_arena(&team.progress, &arena)) return 0;
    squad_project_farm(save, &team.progress, &team.profiles[seat], seat, &arena);
    squad_apply_catalog(&team.shop, &team.progress, save);
    *revision = team.shop.revision;
    if (SDL_getenv("ZOIDS_SQUAD_TRACE")) {
        uint8_t wire[STOCK_BYTES];
        stock_encode(&team.progress.stock, wire);
        port_log("SQUAD: FARM stage=%u bp=%u rev=%u stock=%08x buy=%u flags=%08x catalog=%08x record=%u difficulty=%u\n", team.progress.stage,
                 team.progress.bp, *revision, SDL_crc32(0, wire, sizeof wire), (uint8_t)save->zoid_list_count,
                 SDL_crc32(0, team.progress.flags, sizeof team.progress.flags),
                 SDL_crc32(0, team.shop.catalog, sizeof team.shop.catalog), arena.arena_record_id,
                 (unsigned)save->system_flags[ZOIDS_BATTLE_DIFFICULTY_FLAG]);
    }
    return 1;
}

int squad_farm_request(const GameSaveRecord *save, unsigned revision, unsigned action, unsigned item)
{
    const int seat = zoids_lobby_player();
    if (!squad_farm_ready() || seat < 0 || zoids_lobby_state() != ZOIDS_STATE_LOBBY ||
        zoids_lobby_local_ready() || team.shop.pending || item > UINT16_MAX) return 0;
    if (action == ZOIDS_GARAGE_COLOR && revision != team.shop.revision) {
        team.shop.result[seat] = STOCK_STALE;
        return 0;
    }
    team.send_at = 0;
    team.shop.result[seat] = STOCK_OK;
    if (action == ZOIDS_GARAGE_SAVE_REQUEST) item = 0;
    if (action == ZOIDS_GARAGE_COLOR) {
        return squad_profile_edit(&team.profiles[seat], seat, SQUAD_COLOR, item);
    }
    if (action == ZOIDS_GARAGE_ZOID || action == ZOIDS_GARAGE_SELL_ZOID) {
        if (item >= save->owned_zoid_count) return 0;
        item = save->owned_zoids[item];
    }
    if (action == ZOIDS_GARAGE_ZOID || action == ZOIDS_GARAGE_SELL_ZOID || action == ZOIDS_GARAGE_BUY_ZOID) {
        if (item >= STOCK_MODELS) return 0;
        if (action == ZOIDS_GARAGE_ZOID) {
            if (!squad_available(item)) { team.shop.result[seat] = STOCK_STALE; return 0; }
            const int owner = squad_model_owner(item);
            if (owner == seat) return 1;
            if (owner >= 0) {
                team.shop.result[seat] = STOCK_IN_USE;
                return 0;
            }
        }
    }
    const int accepted = shop_request(&team.shop, account(), seat, revision, action, item);
    if (accepted && team.host && action == ZOIDS_GARAGE_ZOID) sync_local_model(seat);
    return accepted;
}

void squad_farm_painted(void)
{
    int seat = zoids_lobby_player();
    if (seat < 0) return;
    squad_profile_edit(&team.profiles[seat], seat, SQUAD_WORKSHOP, 0);
    team.send_at = 0;
}

int squad_farm_save(void)
{
    if (!team.host) return 0;
    save_progress();
    return !team.save_failed;
}

int squad_farm_toggle(void)
{
    if (zoids_lobby_local_ready()) return zoids_lobby_unready();
    if (team.shop.pending || team.blocked) return 0;
    return zoids_lobby_ready();
}

int squad_trade_pending(void) { return team.active && team.shop.pending; }

int squad_trade_succeeded(void)
{
    const int seat = zoids_lobby_player();
    return team.active && seat >= 0 && !team.shop.pending && team.shop.result[seat] == STOCK_OK;
}

const char *squad_farm_status(void)
{
    if (team.save_failed) return "SAVE FAILED";
    if (team.blocked) return "ARENA UNAVAILABLE";
    int seat = zoids_lobby_player();
    return seat >= 0 ? shop_feedback(&team.shop, seat) : NULL;
}
