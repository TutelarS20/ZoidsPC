#include <SDL3/SDL.h>
#include <string.h>
#include "port.h"
#include "port_host.h"
#include "port_debug.h"
#include "net_internal.h"
#include "net_join_stats.h"
#include "net_squad_garage.h"
#include "net_zoids_wire.h"
#include "net_zoids_arena.h"
#include "net_zoids_campaign.h"
#include "net_zoids_fly_rule.h"
#include "net_zoids_fly_debug.h"
#include "net_zoids_ready.h"
#include "net_zoids_ready_debug.h"
#include "net_zoids_roster_ack.h"
#include "net_zoids_round.h"
#include "net_zoids_pause.h"

extern uint32_t port_net_zoids_flush_pause(uint32_t attempt);
extern void port_net_zoids_repeat_pose(unsigned player, uint32_t attempt, uint32_t tick);
extern int port_net_zoids_message(unsigned sender, int kind, const uint8_t *data, int length);

enum {
    RETRY_MS = 150, LOAD_MS = 60000, START_ACK_MS = 15000,
    RESULT_ACK_MS = 15000, RETURN_MS = 15000,
    COUNTER_MAX = 0x7fffffff
};

typedef struct {
    ZoidsNetProposal value;
    PaintStyle paint;
    uint32_t generation;
} Proposal;

static struct {
    ZoidsNetState state;
    ZoidsPause pause;
    ZoidsNetEndReason error;
    int player, squad;
    ZoidsNetCatalog catalog;
    ZoidsParty party;
    Proposal proposal[ZOIDS_PARTY_CAPACITY];
    ZoidsNetArena arena;
    int has_arena, config_dirty;
    uint32_t revision, last_attempt;
    BattleConfig config;
    uint8_t fly_status; /* Host verdict for this immutable config revision. */
    ZoidsReady ready;
    ZoidsNetPrepare attempt, closed;
    int prepare_pending;
    unsigned start_ack, result_ack, return_ack;
    ZoidsRosterAck loaded;
    ZoidsBattleResult result;
    ZoidsResultChoice choice[ZOIDS_PARTY_CAPACITY], return_choice, closed_choice;
    int retry_pending;
    ZoidsNetPrepare returned;
    ZoidsNetEndReason return_reason;
    int return_pending;
    Uint64 retry, deadline;
} lobby;

static void report(const char *event)
{
    const BattleConfig *c = &lobby.config;
    if (lobby.player) net_join_event(event, c->revision, lobby.attempt.attempt_id);
    port_log("ZOIDS LOBBY: %s %s rev=%u digest=%08x%08x%08x%08x%08x%08x%08x%08x attempt=%u\n",
             lobby.player ? "join" : "host", event, c->revision,
             zoids_get32(c->digest), zoids_get32(c->digest + 4),
             zoids_get32(c->digest + 8), zoids_get32(c->digest + 12),
             zoids_get32(c->digest + 16), zoids_get32(c->digest + 20),
             zoids_get32(c->digest + 24), zoids_get32(c->digest + 28),
             lobby.attempt.attempt_id);
}

static ZoidsResultChoice retry_action(void)
{
    return zoids_round_retry_action(squad_campaign_active());
}

static void invalidate_config(void)
{
    memset(&lobby.config, 0, sizeof lobby.config);
    lobby.fly_status = 0;
    lobby.ready = (ZoidsReady){0};
    lobby.config_dirty = 1;
    lobby.retry = 0;
}

static void clear_attempt(void)
{
    memset(&lobby.attempt, 0, sizeof lobby.attempt);
    lobby.prepare_pending = lobby.start_ack = 0;
    lobby.loaded = (ZoidsRosterAck){0};
    lobby.result_ack = lobby.return_ack = 0;
    lobby.deadline = 0;
}

static void queue_return(ZoidsNetEndReason reason)
{
    if (!lobby.attempt.attempt_id) return;
    lobby.returned = lobby.attempt;
    lobby.return_reason = reason;
    lobby.return_pending = 1;
}

void zoids_lobby_stop(void)
{
    net_join_end(ZOIDS_END_NORMAL);
    if (squad_campaign_active()) squad_stop();
    port_paint_remote(NULL, NULL);
    net_menu_session_stop();
    memset(&lobby, 0, sizeof lobby);
}

static void end_session(ZoidsNetEndReason reason, int notify_peer)
{
    int player = lobby.player;
    Proposal draft = lobby.proposal[player];
    if (zoids_squad_active()) memset(&draft, 0, sizeof draft);
    ZoidsNetArena arena = lobby.arena;
    int has_arena = lobby.has_arena;
    ZoidsBattleResult result = lobby.result;
    ZoidsNetPrepare returned;
    ZoidsNetEndReason return_reason;
    int return_pending;

    if (notify_peer) net_menu_session_send(NULL, 0, ZOIDS_MSG_CANCEL);
    queue_return(reason);
    returned = lobby.returned;
    return_reason = lobby.return_reason;
    return_pending = lobby.return_pending;
    port_log("ZOIDS LOBBY: %s disconnected reason=%d\n", player ? "join" : "host", reason);
    net_join_end(reason);
    zoids_lobby_stop();
    /* The local draft is editable data, never an accepted proposal after reset. */
    lobby.player = player;
    lobby.proposal[player] = draft;
    lobby.arena = arena;
    lobby.has_arena = has_arena;
    lobby.returned = returned;
    lobby.return_reason = return_reason;
    lobby.return_pending = return_pending;
    lobby.error = reason;
    lobby.state = ZOIDS_STATE_ERROR;
    lobby.result = result;
    lobby.result.outcome = zoids_round_closed_outcome(result.outcome, return_pending && return_reason != ZOIDS_END_NORMAL);
}

int zoids_squad_active(void) { return lobby.squad; }
unsigned zoids_squad_connected(void) { return net_menu_session_connected(); }

int zoids_squad_launch(void)
{
    return squad_campaign_active() && lobby.state == ZOIDS_STATE_CONNECTING && net_menu_session_launch();
}

static int open_lobby(int host, const char *join_ip, const ZoidsNetCatalog *catalog, int squad)
{
    unsigned int content;
    int player = host ? 0 : 1;
    if ((lobby.state != ZOIDS_STATE_OFF && lobby.state != ZOIDS_STATE_ERROR) ||
        lobby.return_pending || !catalog || !catalog->proposal || !catalog->config)
        return 0;
    if (lobby.player != player) {
        /* Keep the draft even if reconnecting with the other role. */
        lobby.proposal[player] = lobby.proposal[lobby.player];
        memset(&lobby.proposal[lobby.player], 0, sizeof lobby.proposal[0]);
    }
    lobby.player = player;
    lobby.squad = squad;
    const unsigned players = squad ? ZOIDS_PARTY_CAPACITY : ZOIDS_NET_MAX_HUMANS;
    if (!zoids_party_init(&lobby.party, player, players)) return 0;
    lobby.catalog = *catalog;
    if (!host) net_join_begin(zoids_squad_active() ? ZOIDS_SQUAD_VERSION : ZOIDS_MENU_VERSION);
    if (lobby.proposal[player].generation)
        lobby.proposal[player].generation = catalog->proposal(
            player, &lobby.proposal[player].value) ? 1 : 0;
    if (!zoids_battle_common_fingerprint(&content) ||
        net_menu_session_start(host ? NET_HOST : NET_JOIN, join_ip, content, players) != MENU_PENDING) {
        end_session(ZOIDS_END_TRANSPORT, 0);
        return 0;
    }
    lobby.error = ZOIDS_END_NORMAL;
    lobby.result.outcome = ZOIDS_RESULT_ONGOING;
    lobby.state = ZOIDS_STATE_CONNECTING;
    report("Connecting");
    return 1;
}

int zoids_lobby_start(int host, const char *ip, const ZoidsNetCatalog *catalog)
{
    return open_lobby(host, ip, catalog, 0);
}

int zoids_squad_open(int host, const char *ip, const ZoidsNetCatalog *catalog)
{
    if (!open_lobby(host, ip, catalog, 1)) return 0;
    if (squad_campaign_active()) return 1;
    /* The quick match uses a deterministic preset per seat. No campaign
       draft, shared inventory or paint data crosses this boundary. */
    for (unsigned i = 0; i < lobby.party.players; ++i) {
        lobby.proposal[i].value = zoids_squad_preset(i);
        lobby.proposal[i].generation = 1;
    }
    return 1;
}

void squad_set_build(unsigned seat, unsigned generation, const ZoidsNetProposal *build)
{
    if (!squad_campaign_active() || seat >= lobby.party.players || lobby.state != ZOIDS_STATE_LOBBY) return;
    if (lobby.proposal[seat].generation == generation &&
        zoids_proposal_equal(&lobby.proposal[seat].value, build)) return;
    lobby.proposal[seat].value = *build;
    lobby.proposal[seat].generation = generation;
    invalidate_config();
}

unsigned squad_ready_mask(void)
{
    unsigned mask = 0;
    for (unsigned i = 0; i < lobby.party.players; ++i)
        if (zoids_ready_get(&lobby.ready, i)) mask |= 1u << i;
    return mask;
}

void zoids_lobby_cancel(void)
{
    if (net_zoids_session()) end_session(ZOIDS_END_CANCELLED, 1);
}

int zoids_lobby_set_proposal(const ZoidsNetProposal *p)
{
    uint8_t wire[ZOIDS_WIRE_PROPOSAL + 4 * ZOIDS_NET_MAX_MOUNTS];
    Proposal *local = &lobby.proposal[lobby.player];
    if ((lobby.state != ZOIDS_STATE_LOBBY && lobby.state != ZOIDS_STATE_CONNECTING) ||
        !zoids_proposal_encode(p, 1, wire, sizeof wire) || !lobby.catalog.proposal(lobby.player, p))
        return 0;
    PaintStyle paint;
    port_paint_export(port_paint_model_for_type(p->loadout.zoid_id), &paint);
    if (local->generation && zoids_proposal_equal(&local->value, p) &&
        !memcmp(&paint, &local->paint, sizeof paint)) return 1;
    if (local->generation >= COUNTER_MAX) {
        end_session(ZOIDS_END_LIMIT, 1);
        return 0;
    }
    local->value = *p;
    local->paint = paint;
    ++local->generation;
    invalidate_config();
    return 1;
}

int zoids_lobby_get_proposal(unsigned player, ZoidsNetProposal *p)
{
    if (!p || player >= lobby.party.players || !lobby.proposal[player].generation) return 0;
    *p = lobby.proposal[player].value;
    return 1;
}

int zoids_lobby_set_arena(const ZoidsNetArena *arena)
{
    if ((lobby.state != ZOIDS_STATE_LOBBY && lobby.state != ZOIDS_STATE_CONNECTING) ||
        lobby.player || !arena || arena->arena_record_id > 999 || arena->physical_stage_id > 99 ||
        !arena->rules_id || !arena->cpu_count || arena->cpu_count > ZOIDS_NET_MAX_CPU ||
        arena->human_spawn[0] == arena->human_spawn[1])
        return 0;
    for (unsigned i = 1; i < arena->cpu_count; ++i)
        if (arena->cpu_spawn[i] <= arena->cpu_spawn[i - 1]) return 0;
    if (lobby.has_arena && zoids_arena_equal(&lobby.arena, arena)) return 1;
    lobby.arena = *arena;
    lobby.has_arena = 1;
    invalidate_config();
    return 1;
}

static void publish_config(void)
{
    if (lobby.player || lobby.return_pending || !lobby.config_dirty || !lobby.has_arena ||
        !lobby.party.players) return;
    for (unsigned i = 0; i < lobby.party.players; ++i)
        if (!lobby.proposal[i].generation || !lobby.catalog.proposal(i, &lobby.proposal[i].value))
            return;
    if (lobby.revision >= COUNTER_MAX) {
        end_session(ZOIDS_END_LIMIT, 1);
        return;
    }
    BattleConfig c = {0};
    c.schema = zoids_squad_active() ? ZOIDS_SQUAD_SCHEMA : ZOIDS_NET_SCHEMA;
    c.player_count = lobby.party.players;
    c.revision = lobby.revision + 1;
    if (!zoids_config_apply_arena(&c, &lobby.arena)) return;
    for (unsigned i = 0; i < lobby.party.players; ++i)
        c.roster[i].loadout = lobby.proposal[i].value.loadout;
    lobby.config_dirty = 0; /* Don't revalidate a rejected draft every tick. */
    if (!zoids_config_digest(&c, c.digest) || !lobby.catalog.config(&c)) return;
    lobby.revision = c.revision;
    lobby.config = c;
    lobby.fly_status = zoids_fly_check(&c);
    report("Config");
}

int zoids_lobby_get_config(BattleConfig *config)
{
    if (!config || !lobby.config.revision) return 0;
    *config = lobby.config;
    return 1;
}

static int set_ready(int ready)
{
    uint32_t *sequence = &lobby.ready.sequence[lobby.player];
    if (lobby.state != ZOIDS_STATE_LOBBY || !lobby.config.revision || lobby.fly_status) return 0;
    if (zoids_ready_get(&lobby.ready, lobby.player) == ready) return 1;
    if (lobby.ready.locked_host || *sequence == UINT32_MAX) return 0;
    ++*sequence;
    lobby.ready.offer = 0;
    lobby.ready.acknowledged = 0;
    lobby.retry = 0;
    report(ready ? "Ready" : "Unready");
    return 1;
}

int zoids_lobby_ready(void) { return set_ready(1); }
int zoids_lobby_unready(void) { return set_ready(0); }
int zoids_lobby_local_ready(void) { return zoids_ready_get(&lobby.ready, lobby.player); }
int zoids_lobby_peer_ready(void)
{
    for (unsigned i = 0; i < lobby.party.links; ++i)
        if (!zoids_ready_get(&lobby.ready, lobby.party.remote[i])) return 0;
    return lobby.party.links != 0;
}
uint8_t zoids_lobby_fly_status(void) { return lobby.fly_status; }
uint32_t zoids_lobby_attempt_number(void) { return lobby.last_attempt; }

void zoids_lobby_garage_changed(void)
{
    if (lobby.state == ZOIDS_STATE_LOBBY) invalidate_config();
}

static void prepare_attempt(uint32_t id)
{
    lobby.pause = (ZoidsPause){.previous = 0xffff};
    lobby.last_attempt = lobby.attempt.attempt_id = id;
    lobby.attempt.revision = lobby.config.revision;
    memcpy(lobby.attempt.digest, lobby.config.digest, sizeof lobby.attempt.digest);
    lobby.prepare_pending = 1;
    memset(&lobby.result, 0, sizeof lobby.result);
    for (unsigned i = 0; i < lobby.party.players; ++i) lobby.choice[i] = ZOIDS_RESULT_UNDECIDED;
    lobby.return_choice = ZOIDS_RESULT_UNDECIDED;
    lobby.retry_pending = 0;
    lobby.state = ZOIDS_STATE_PREPARING;
    lobby.deadline = SDL_GetTicks() + LOAD_MS;
    lobby.retry = 0;
    report("Prepare");
}

int zoids_lobby_begin(void)
{
    if (lobby.player || lobby.state != ZOIDS_STATE_LOBBY || lobby.return_pending ||
        !lobby.config.revision || lobby.fly_status ||
        !zoids_lobby_local_ready() || !zoids_lobby_peer_ready())
        return 0;
    if (!lobby.ready.offer) {
        lobby.ready.offer = 1;
        lobby.retry = 0;
    }
    if (!zoids_ready_confirmed(&lobby.ready, &lobby.party)) return 0;
    if (lobby.last_attempt >= COUNTER_MAX) {
        end_session(ZOIDS_END_LIMIT, 1);
        return 0;
    }
    prepare_attempt(lobby.last_attempt + 1);
    return 1;
}

int zoids_lobby_attempt(ZoidsNetPrepare *prepare, BattleConfig *config)
{
    if (!lobby.attempt.attempt_id) return 0;
    if (prepare) *prepare = lobby.attempt;
    if (config) *config = lobby.config;
    return 1;
}

int zoids_take_prepare(ZoidsNetPrepare *prepare)
{
    if (!prepare || !lobby.prepare_pending) return 0;
    *prepare = lobby.attempt;
    lobby.prepare_pending = 0;
    return 1;
}

int zoids_lobby_loaded(const ZoidsNetPrepare *p, uint32_t identity)
{
    if (!identity || !p || lobby.prepare_pending ||
        p->attempt_id != lobby.attempt.attempt_id || p->revision != lobby.attempt.revision ||
        memcmp(p->digest, lobby.attempt.digest, sizeof p->digest))
        return 0;
    if (lobby.state != ZOIDS_STATE_PREPARING) return 0;
    if (!lobby.loaded.local) {
        lobby.loaded.local = identity;
        lobby.retry = 0;
        report("Loaded");
    }
    return lobby.loaded.local == identity;
}

int zoids_lobby_set_result(const ZoidsBattleResult *result)
{
    if (lobby.player || lobby.state != ZOIDS_STATE_ARENA_ACTIVE ||
        !zoids_result_valid(result))
        return 0;
    lobby.result = *result;
    lobby.state = ZOIDS_STATE_RESULT;
    lobby.deadline = SDL_GetTicks() + RESULT_ACK_MS;
    lobby.retry = 0;
    report("Result");
    return 1;
}

int zoids_lobby_get_result(ZoidsNetResult *result, uint8_t *reason)
{
    if (lobby.result.outcome == ZOIDS_RESULT_ONGOING) return 0;
    if (result) *result = lobby.result.outcome;
    if (reason) *reason = (uint8_t)lobby.result.reason;
    return 1;
}

int zoids_lobby_result_view(ZoidsBattleResult *result, ZoidsResultChoice choice[2])
{
    if (lobby.state != ZOIDS_STATE_RESULT && lobby.state != ZOIDS_STATE_RETURNING) return 0;
    *result = lobby.result;
    choice[0] = lobby.choice[lobby.player];
    choice[1] = lobby.choice[lobby.party.remote[0]]; /* v16 two-row result UI */
    return 1;
}

int zoids_lobby_result_choose(ZoidsResultChoice choice)
{
    if (lobby.state != ZOIDS_STATE_RESULT || lobby.choice[lobby.player] ||
        (choice != ZOIDS_RESULT_CONTINUE && choice != ZOIDS_RESULT_RETRY &&
         !(choice == ZOIDS_RESULT_EXIT && lobby.result.campaign_rank))) return 0;
    lobby.choice[lobby.player] = choice;
    lobby.retry = 0;
    report(choice == ZOIDS_RESULT_EXIT ? "Exit" : choice == ZOIDS_RESULT_RETRY ? "RetryReady" : "Continue");
    return 1;
}

int zoids_lobby_exit_pending(void) { return lobby.closed_choice == ZOIDS_RESULT_EXIT; }
int zoids_lobby_retry_pending(void) { return lobby.retry_pending; }

int zoids_take_return(ZoidsNetPrepare *prepare, ZoidsNetEndReason *reason)
{
    if (!lobby.return_pending) return 0;
    if (prepare) *prepare = lobby.returned;
    if (reason) *reason = lobby.return_reason;
    lobby.return_pending = 0;
    return 1;
}

ZoidsNetState zoids_lobby_state(void) { return lobby.state; }
ZoidsNetEndReason zoids_lobby_error(void) { return lobby.error; }
void zoids_lobby_send_frame(unsigned player, const uint8_t *data, int length)
{
    for (unsigned i = 0; i < lobby.party.links; ++i)
        if (lobby.party.remote[i] == player)
            net_menu_session_send_to(i, data, length, ZOIDS_MSG_FRAME);
}

void zoids_lobby_send_trails(unsigned player, const uint8_t *data, int length)
{
    for (unsigned i = 0; i < lobby.party.links; ++i)
        if (lobby.party.remote[i] == player)
            net_menu_session_send_to(i, data, length, ZOIDS_MSG_TRAILS);
}

unsigned zoids_lobby_player_count(void) { return lobby.party.players; }
static int all_started(void) { return lobby.party.links && lobby.start_ack == lobby.party.remote_mask; }
int zoids_lobby_player(void) { return net_zoids_session() ? lobby.player : -1; }
int net_zoids_session(void)
{
    return lobby.state != ZOIDS_STATE_OFF && lobby.state != ZOIDS_STATE_ERROR;
}

int net_zoids_arena_active(void) { return lobby.state == ZOIDS_STATE_ARENA_ACTIVE; }
int zoids_battle_difficulty(int native_difficulty)
{
    return net_zoids_arena_active() ? lobby.config.difficulty : native_difficulty;
}
int zoids_lobby_paused(void) { return net_zoids_arena_active() && zoids_pause_active(&lobby.pause); }
uint32_t zoids_pause_tick(void) { return lobby.pause.tick; }
int zoids_pause_applied(void) { return lobby.pause.applied; }
void zoids_pause_mark_applied(void) { lobby.pause.applied = 1; }
int zoids_lobby_host_can_step(void) { return !lobby.player && all_started() && net_zoids_arena_active() && !zoids_lobby_paused(); }

static void write_attempt(uint8_t *wire, const ZoidsNetPrepare *attempt)
{
    zoids_put32(wire, attempt->attempt_id);
    zoids_put32(wire + 4, attempt->revision);
    memcpy(wire + 8, attempt->digest, sizeof attempt->digest);
}

static void send_attempt(int kind, const ZoidsNetPrepare *attempt)
{
    uint8_t wire[ZOIDS_WIRE_ATTEMPT];
    write_attempt(wire, attempt);
    net_menu_session_send(wire, sizeof wire, kind);
}

static void send_return(int kind, const ZoidsNetPrepare *attempt, ZoidsResultChoice choice)
{
    uint8_t wire[ZOIDS_WIRE_RETURN];
    write_attempt(wire, attempt);
    wire[ZOIDS_WIRE_ATTEMPT] = (uint8_t)choice;
    net_menu_session_send(wire, sizeof wire, kind);
}

static void send_result(int kind)
{
    uint8_t wire[ZOIDS_WIRE_RESULT];
    write_attempt(wire, &lobby.attempt);
    zoids_result_encode(wire + ZOIDS_WIRE_ATTEMPT, &lobby.result);
    wire[ZOIDS_WIRE_RESULT - 1] = (uint8_t)lobby.choice[lobby.player];
    net_menu_session_send(wire, sizeof wire, kind);
}

static int match_revision(const uint8_t *wire, uint32_t rev, const uint8_t *digest)
{
    return rev && zoids_get32(wire) == rev && !memcmp(wire + 4, digest, 32);
}

static int match_attempt(const uint8_t *wire, const ZoidsNetPrepare *attempt)
{
    return attempt->attempt_id && zoids_get32(wire) == attempt->attempt_id &&
           match_revision(wire + 4, attempt->revision, attempt->digest);
}

static void finish_return(void)
{
    report("LobbyReturned");
    lobby.closed = lobby.attempt;
    lobby.closed_choice = lobby.return_choice;
    lobby.retry_pending = lobby.return_choice == ZOIDS_RESULT_RETRY;
    if (lobby.retry_pending) report("RetryAgreed");
    queue_return(ZOIDS_END_NORMAL);
    clear_attempt();
    /* A unanimous retry keeps the locked roster and its config revision. */
    if (!lobby.retry_pending) invalidate_config();
    lobby.state = ZOIDS_STATE_LOBBY;
}

static int accept_result(unsigned sender, int kind, const uint8_t *wire)
{
    const uint8_t *data = wire + ZOIDS_WIRE_ATTEMPT;
    const ZoidsResultChoice vote = (ZoidsResultChoice)wire[ZOIDS_WIRE_RESULT - 1];
    ZoidsResultChoice *peer = &lobby.choice[sender];
    if (vote > ZOIDS_RESULT_EXIT || (*peer && vote && vote != *peer)) return 0;
    if (kind == ZOIDS_MSG_RESULT && net_zoids_arena_active()) {
        ZoidsBattleResult result;
        if (!zoids_result_decode(&result, data)) return 0;
        if (vote == ZOIDS_RESULT_EXIT && !result.campaign_rank) return 0;
        lobby.result = result;
        lobby.state = ZOIDS_STATE_RESULT;
        report("Result");
        report("AckResult");
    } else {
        uint8_t expected[ZOIDS_WIRE_RESULT_DATA];
        if (lobby.state != ZOIDS_STATE_RESULT ||
            (vote == ZOIDS_RESULT_EXIT && !lobby.result.campaign_rank)) return 0;
        zoids_result_encode(expected, &lobby.result);
        if (memcmp(expected, data, sizeof expected)) return 0;
    }
    if (vote && !*peer) {
        *peer = vote; /* A reordered undecided packet cannot undo Ready. */
        report(vote == ZOIDS_RESULT_EXIT ? "PeerExit" : vote == ZOIDS_RESULT_RETRY ? "PeerRetryReady" : "PeerContinue");
    }
    if (kind == ZOIDS_MSG_RESULT) send_result(ZOIDS_MSG_ACK_RESULT);
    else if (zoids_party_ack(&lobby.party, &lobby.result_ack, sender)) {
        lobby.deadline = 0;
        report("AckResult");
    }
    return 1;
}

static int accept_return(unsigned sender, int kind, const uint8_t *wire)
{
    const ZoidsResultChoice choice = (ZoidsResultChoice)wire[ZOIDS_WIRE_ATTEMPT];
    if (kind == ZOIDS_MSG_RETURN_LOBBY) {
        if (zoids_lobby_paused()) {
            if (choice != retry_action() || !(lobby.pause.votes & (1u << lobby.player))) return 0;
        } else if (lobby.state != ZOIDS_STATE_RESULT ||
                   (choice != ZOIDS_RESULT_CONTINUE &&
                    !(choice == ZOIDS_RESULT_EXIT && lobby.result.campaign_rank) &&
                    (choice != ZOIDS_RESULT_RETRY || lobby.choice[lobby.player] != ZOIDS_RESULT_RETRY)))
            return 0;
        lobby.return_choice = choice;
        report("ReturnLobby");
        send_return(ZOIDS_MSG_ACK_RETURN, &lobby.attempt, choice);
    } else if (lobby.state != ZOIDS_STATE_RETURNING || choice != lobby.return_choice) {
        return 0;
    } else if (!zoids_party_ack(&lobby.party, &lobby.return_ack, sender)) {
        return 1;
    }
    report("AckReturn");
    finish_return();
    return 1;
}

static int accept_proposal(unsigned remote, const uint8_t *wire, size_t length)
{
    Proposal p = {0};
    Proposal *old = &lobby.proposal[remote];
    if ((lobby.state != ZOIDS_STATE_LOBBY && lobby.state != ZOIDS_STATE_PREPARING) ||
        length < ZOIDS_WIRE_LOBBY_PROPOSAL ||
        !zoids_proposal_decode(&p.value, &p.generation, wire, length - sizeof p.paint) ||
        p.generation < old->generation || p.generation > COUNTER_MAX)
        return 0;
    memcpy(&p.paint, wire + length - sizeof p.paint, sizeof p.paint);
    if (!paint_style_valid(&p.paint)) return 0;
    if (p.generation == old->generation)
        return lobby.state == ZOIDS_STATE_LOBBY && zoids_proposal_equal(&p.value, &old->value) &&
               !memcmp(&p.paint, &old->paint, sizeof p.paint);
    if (!lobby.catalog.proposal(remote, &p.value)) return 0;
    if (lobby.state == ZOIDS_STATE_PREPARING) {
        /* An edit crossed Prepare: never load/play two different revisions. */
        end_session(ZOIDS_END_CHANGED, 1);
        return 0;
    }
    *old = p;
    port_paint_remote(port_paint_model_for_type(p.value.loadout.zoid_id), &p.paint);
    invalidate_config();
    report("Proposal");
    return 1;
}

static int accept_config(const uint8_t *wire, size_t length)
{
    BattleConfig c;
    const unsigned generations = lobby.party.players * 4;
    const unsigned prefix = generations + 1;
    if (length < prefix) return 0;
    for (unsigned i = 0; i < lobby.party.players; ++i)
        if (!lobby.proposal[i].generation || zoids_get32(wire + i * 4) != lobby.proposal[i].generation)
            return 0;
    const uint8_t fly_status = wire[generations];
    if (lobby.state != ZOIDS_STATE_LOBBY || lobby.return_pending ||

        !zoids_fly_valid_status(fly_status) ||
        !zoids_config_decode(&c, wire + prefix, length - prefix) ||
        zoids_config_players(&c) != lobby.party.players ||
        c.revision < lobby.revision || c.revision > COUNTER_MAX)
        return 0;
    if (c.revision == lobby.revision)
        return lobby.config.revision && lobby.fly_status == fly_status &&
               !memcmp(c.digest, lobby.config.digest, sizeof c.digest);
    for (unsigned i = 0; i < lobby.party.players; ++i) {
        ZoidsNetProposal p = lobby.proposal[i].value;
        p.loadout = c.roster[i].loadout;
        if (!zoids_proposal_equal(&p, &lobby.proposal[i].value)) return 0;
    }
    if (!lobby.catalog.config(&c)) return 0;
    invalidate_config();
    lobby.revision = c.revision;
    lobby.config = c;
    lobby.fly_status = fly_status;
    report("Config");
    return 1;
}

static int accept_ready(unsigned sender, const uint8_t *wire)
{
    if (lobby.state != ZOIDS_STATE_LOBBY || lobby.fly_status ||
        !match_revision(wire, lobby.config.revision, lobby.config.digest)) return 0;
    const int was_ready = zoids_lobby_peer_ready();
    if (!zoids_ready_receive(&lobby.ready, lobby.player, sender, zoids_get32(wire + ZOIDS_WIRE_REVISION),
                             zoids_get32(wire + ZOIDS_WIRE_READY_ECHO))) return 0;
    if (was_ready != zoids_lobby_peer_ready())
        report(was_ready ? "PeerUnready" : "PeerReady");
    return 1;
}

/* Only this dispatcher applies control. Each case validates the complete
 * tuple/phase before changing state; the caller commits only accepted RX. */
static int accept(unsigned sender, int kind, const uint8_t *wire, int length)
{
    if (kind == ZOIDS_MSG_SQUAD_PROFILE || kind == ZOIDS_MSG_SQUAD_STATUS ||
        kind == ZOIDS_MSG_SQUAD_STOCK || kind == ZOIDS_MSG_SQUAD_ORDER)
        return squad_receive(sender, kind, wire, length);
    if (zoids_squad_active() && kind == ZOIDS_MSG_PROPOSAL) return 0;
    if ((kind == ZOIDS_MSG_INPUT || kind == ZOIDS_MSG_FRAME ||
         kind == ZOIDS_MSG_TRAILS || kind == ZOIDS_MSG_SHOTS) && net_zoids_arena_active())
        return port_net_zoids_message(sender, kind, wire, length);
    if (kind == ZOIDS_MSG_VFX && lobby.player != ZOIDS_HOST &&
        (net_zoids_arena_active() || lobby.state == ZOIDS_STATE_RESULT))
        return port_net_zoids_message(sender, kind, wire, length);
    if (kind == ZOIDS_MSG_CANCEL) {
        end_session(ZOIDS_END_PEER_CANCELLED, zoids_squad_active() && !lobby.player);
        return 0;
    }
    if (kind == ZOIDS_MSG_PROPOSAL) return accept_proposal(sender, wire, length);
    if (kind == ZOIDS_MSG_CONFIG) return accept_config(wire, length);
    if (kind == ZOIDS_MSG_HEARTBEAT && !length)
        return lobby.state == ZOIDS_STATE_LOBBY;
    if (kind == ZOIDS_MSG_READY) return accept_ready(sender, wire);
    if (kind == ZOIDS_MSG_PREPARE && lobby.state == ZOIDS_STATE_LOBBY) {
        uint32_t id = zoids_get32(wire);
        if (lobby.return_pending || lobby.fly_status || !lobby.ready.locked_host ||
            id != lobby.last_attempt + 1 || id > COUNTER_MAX ||
            !match_revision(wire + 4, lobby.config.revision, lobby.config.digest)) return 0;
        prepare_attempt(id);
        return 1;
    }
    if (!match_attempt(wire, &lobby.attempt)) {
        if (kind == ZOIDS_MSG_RETURN_LOBBY && match_attempt(wire, &lobby.closed) &&
            wire[ZOIDS_WIRE_ATTEMPT] == lobby.closed_choice)
            send_return(ZOIDS_MSG_ACK_RETURN, &lobby.closed, lobby.closed_choice);
        return 0; /* Old closing traffic never extends the new attempt's life. */
    }
    switch (kind) {
    case ZOIDS_MSG_PAUSE:
        if (!net_zoids_arena_active() ||
            !zoids_pause_receive(&lobby.pause, sender, lobby.party.players, wire + ZOIDS_WIRE_ATTEMPT))
            return 0;
        // A paused peer echoes zero until it has applied this exact step.
        if (!lobby.player && lobby.pause.tick && !zoids_get32(wire + ZOIDS_WIRE_ATTEMPT + 5))
            port_net_zoids_repeat_pose(sender, lobby.attempt.attempt_id, lobby.pause.tick);
        return 1;
    case ZOIDS_MSG_PREPARE:
        return lobby.state == ZOIDS_STATE_PREPARING;
    case ZOIDS_MSG_LOADED:
        if (lobby.state != ZOIDS_STATE_PREPARING) return 0;
        if (!zoids_get32(wire + ZOIDS_WIRE_ATTEMPT)) return 0;
        lobby.loaded.remote[sender] = zoids_get32(wire + ZOIDS_WIRE_ATTEMPT);
        return 1;
    case ZOIDS_MSG_START:
        if (!lobby.loaded.local || zoids_get32(wire + ZOIDS_WIRE_ATTEMPT) != lobby.loaded.local)
            return (end_session(ZOIDS_END_CHANGED, 1), 0);
        if (lobby.state == ZOIDS_STATE_PREPARING) {
            lobby.state = ZOIDS_STATE_ARENA_ACTIVE;
            lobby.deadline = 0;
            report("Start");
        }
        if (!net_zoids_arena_active()) return 0;
        send_attempt(ZOIDS_MSG_ACK_START, &lobby.attempt);
        return 1;
    case ZOIDS_MSG_ACK_START:
        if (lobby.state != ZOIDS_STATE_ARENA_ACTIVE && lobby.state != ZOIDS_STATE_RESULT)
            return 0;
        if (zoids_party_ack(&lobby.party, &lobby.start_ack, sender)) {
            if (net_zoids_arena_active()) lobby.deadline = 0;
            report("AckStart");
        }
        return 1;
    case ZOIDS_MSG_HEARTBEAT:
        return net_zoids_arena_active() ||
               (!lobby.player && lobby.state == ZOIDS_STATE_PREPARING);
    case ZOIDS_MSG_RESULT:
    case ZOIDS_MSG_ACK_RESULT:
        return accept_result(sender, kind, wire);
    case ZOIDS_MSG_RETURN_LOBBY:
    case ZOIDS_MSG_ACK_RETURN:
        return accept_return(sender, kind, wire);
    default: return 0;
    }
}

static void send_ready(uint8_t *wire)
{
    zoids_put32(wire, lobby.config.revision);
    memcpy(wire + 4, lobby.config.digest, sizeof lobby.config.digest);
    zoids_put32(wire + ZOIDS_WIRE_REVISION, lobby.ready.sequence[lobby.player]);
    for (unsigned i = 0; i < lobby.party.links; ++i) {
        uint32_t echo = zoids_ready_echo(&lobby.ready, lobby.player, lobby.party.remote[i]);
        zoids_put32(wire + ZOIDS_WIRE_READY_ECHO, echo);
        net_menu_session_send_to(i, wire, ZOIDS_WIRE_READY, ZOIDS_MSG_READY);
    }
}

static void retransmit(void)
{
    uint8_t wire[ZOIDS_NET_MAX_PAYLOAD];
    switch (lobby.state) {
    case ZOIDS_STATE_LOBBY: {
        net_menu_session_send(NULL, 0, ZOIDS_MSG_HEARTBEAT);
        const Proposal *p = &lobby.proposal[lobby.player];
        size_t n = zoids_squad_active() ? 0 : zoids_proposal_encode(&p->value, p->generation, wire, sizeof wire - sizeof p->paint);
        if (n) {
            memcpy(wire + n, &p->paint, sizeof p->paint);
            net_menu_session_send(wire, (int)(n + sizeof p->paint), ZOIDS_MSG_PROPOSAL);
        }
        if (!lobby.config.revision) break;
        if (!lobby.player) {
            for (unsigned i = 0; i < lobby.party.players; ++i)
                zoids_put32(wire + i * 4, lobby.proposal[i].generation);
            const unsigned prefix = lobby.party.players * 4 + 1;
            wire[prefix - 1] = lobby.fly_status;
            n = zoids_config_encode(&lobby.config, wire + prefix, sizeof wire - prefix);
            if (n) net_menu_session_send(wire, (int)n + prefix, ZOIDS_MSG_CONFIG);
        }
        if (!lobby.fly_status) send_ready(wire);
        break;
    }
    case ZOIDS_STATE_PREPARING:
        if (lobby.player && lobby.loaded.local)
            zoids_roster_ack_send(ZOIDS_MSG_LOADED, &lobby.attempt, lobby.loaded.local);
        else send_attempt(lobby.player ? ZOIDS_MSG_HEARTBEAT : ZOIDS_MSG_PREPARE, &lobby.attempt);
        break;
    case ZOIDS_STATE_ARENA_ACTIVE:
        if (!lobby.player && !all_started())
            zoids_roster_ack_send(ZOIDS_MSG_START, &lobby.attempt, lobby.loaded.local);
        else {
            write_attempt(wire, &lobby.attempt);
            zoids_put32(wire + ZOIDS_WIRE_ATTEMPT, lobby.pause.generation);
            wire[ZOIDS_WIRE_ATTEMPT + 4] = lobby.player ? lobby.pause.request : lobby.pause.votes;
            zoids_put32(wire + ZOIDS_WIRE_ATTEMPT + 5,
                        lobby.player && !lobby.pause.applied ? 0 : lobby.pause.tick);
            net_menu_session_send(wire, ZOIDS_WIRE_PAUSE, ZOIDS_MSG_PAUSE);
        }
        break;
    case ZOIDS_STATE_RESULT:
        if (lobby.player) send_result(ZOIDS_MSG_ACK_RESULT);
        else if (!all_started()) zoids_roster_ack_send(ZOIDS_MSG_START, &lobby.attempt, lobby.loaded.local);
        else send_result(ZOIDS_MSG_RESULT);
        break;
    case ZOIDS_STATE_RETURNING:
        send_return(ZOIDS_MSG_RETURN_LOBBY, &lobby.attempt, lobby.return_choice);
        break;
    default: break;
    }
}

/* Engine-free fixture: use real B000/stage bytes for compatibility, but never
 * interpret the spawn/loadout IDs as a playable catalog or run the loader. */
static ZoidsNetArena debug_arena;

static ZoidsNetProposal debug_proposal(unsigned player)
{
    ZoidsNetProposal p = {0};
    p.loadout.pilot_id = (uint16_t)(player + 1);
    p.loadout.zoid_id = player ? 12 : 3;
    p.loadout.option_id = ZOIDS_NET_NO_OPTION;
    p.loadout.mount_count = 1;
    p.loadout.mounts[0].part_id = player ? 19 : 18;
    p.loadout.mounts[0].color_id = -1;
    for (unsigned i = 0; i < 3; ++i) p.loadout.additional[i] = -1;
    return p;
}

static int debug_validate_proposal(unsigned player, const ZoidsNetProposal *p)
{
    ZoidsNetProposal expected = debug_proposal(player);
    if (zoids_proposal_equal(p, &expected)) return 1;
    return zoids_fly_debug_draft(player, &expected) && zoids_proposal_equal(p, &expected);
}

static int debug_validate_config(const BattleConfig *c)
{
    return zoids_config_matches_arena(c, &debug_arena);
}

int zoids_lobby_debug(int host, const char *join_ip)
{
    const char *map = "menu/map_info_dat/B000.mg";
    const ZoidsNetCatalog catalog = {debug_validate_proposal, debug_validate_config};
    ZoidsNetProposal p = debug_proposal(host ? 0 : 1);
    zoids_fly_debug_draft(host ? 0 : 1, &p);
    ZoidsNetPrepare taken = {0};
    Uint64 load_at = 0, quit_at = 0;
    int ok = 0, loaded = 0, saw_start = 0;
    const int unready_debug = port_dbg_int("zoids_lobby_unready");
    int ready_phase = 0;
    uint8_t stage[4];
    unsigned fingerprint;
    int entry = port_dvd_entry(map);
    if (unready_debug && !zoids_ready_debug_ordering()) goto done;
    if (entry < 0 || port_dvd_read(entry, stage, 0x2ad4, sizeof stage) != sizeof stage ||
        zoids_get32(stage) > 99 ||
        !zoids_battle_arena_fingerprint(map, zoids_get32(stage), &fingerprint)) {
        port_log("ZOIDS LOBBY: debug fixture requires B000 and its VS III stage file\n");
        goto done;
    }
    debug_arena = (ZoidsNetArena){
        .physical_stage_id = (uint16_t)zoids_get32(stage), .rules_id = ZOIDS_NET_BATTLE_RULES_NATIVE,
        .fingerprint = fingerprint, .human_spawn = {0, 1}, .cpu_count = 1, .cpu_spawn = {2}
    };
    if (!zoids_lobby_start(host, join_ip, &catalog) || !zoids_lobby_set_proposal(&p) ||
        (host && !zoids_lobby_set_arena(&debug_arena))) goto done;
    net_menu_session_debug_loss(port_dbg_int("zoids_lobby_loss") != 0);
    port_log("ZOIDS LOBBY: debug fixture B000 stage=%u humans=2 cpu=1 fingerprint=%08x\n",
             debug_arena.physical_stage_id, fingerprint);
    Uint64 deadline = SDL_GetTicks() + 65000;
    while (SDL_GetTicks() < deadline && net_zoids_session()) {
        ZoidsNetPrepare attempt;
        ZoidsNetEndReason end;
        Uint64 now = SDL_GetTicks();
        zoids_lobby_tick();
        if (zoids_take_prepare(&attempt)) {
            if (unready_debug && !zoids_ready_debug_frozen(ready_phase)) goto done;
            BattleConfig c;
            ZoidsNetPrepare wrong = attempt;
            ++wrong.attempt_id;
            if (taken.attempt_id || net_zoids_arena_active() ||
                zoids_take_prepare(&wrong) || zoids_lobby_loaded(&wrong, fingerprint) ||
                !zoids_lobby_attempt(NULL, &c) || !debug_validate_config(&c) ||
                c.revision != attempt.revision || memcmp(c.digest, attempt.digest, sizeof c.digest))
                goto done;
            taken = attempt;
            load_at = now + (host ? 1 : 500);
        }
        if (load_at && !loaded && now >= load_at) {
            if (!zoids_lobby_loaded(&taken, fingerprint)) goto done;
            loaded = 1;
        }
        if (!quit_at && unready_debug && lobby.state == ZOIDS_STATE_LOBBY) {
            if (!zoids_ready_debug_step(host, &ready_phase)) goto done;
        } else if (!unready_debug && !quit_at && !zoids_fly_debug_recover(host, debug_proposal(1)) &&
                   zoids_lobby_ready() && host) zoids_lobby_begin();
        if (!saw_start && net_zoids_arena_active()) {
            if (!loaded) goto done;
            saw_start = 1;
            const ZoidsBattleResult result = {
                .outcome = ZOIDS_RESULT_VICTORY,
                .reason = ZOIDS_RESULT_ELIMINATION
            };
            if (host && (!zoids_lobby_set_result(&result) ||
                         !zoids_lobby_result_choose(ZOIDS_RESULT_CONTINUE))) goto done;
        }
        if (zoids_take_return(&attempt, &end)) {
            ZoidsNetResult result;
            uint8_t reason;
            if (quit_at || !saw_start || end != ZOIDS_END_NORMAL ||
                attempt.attempt_id != taken.attempt_id || attempt.revision != taken.revision ||
                memcmp(attempt.digest, taken.digest, sizeof attempt.digest) ||
                net_zoids_arena_active() || zoids_lobby_attempt(NULL, NULL) ||
                !zoids_lobby_get_result(&result, &reason) || result != ZOIDS_RESULT_VICTORY || reason != 1)
                goto done;
            /* Join keeps answering replays if its first AckReturn was lost. */
            quit_at = now + (host ? 0 : 2000);
        }
        if (quit_at && now >= quit_at) {
            port_log("ZOIDS LOBBY: debug complete result=3 reason=1\n");
            ok = 1;
            break;
        }
        SDL_Delay(5);
    }
done:
    if (!ok) port_log("ZOIDS LOBBY: debug failed (state=%d reason=%d)\n", lobby.state, lobby.error);
    zoids_lobby_stop();
    port_log_flush();
    return !ok;
}

static void tick_result(Uint64 now)
{
    if (lobby.player || lobby.state != ZOIDS_STATE_RESULT ||
        lobby.result_ack != lobby.party.remote_mask) return;
    // A faster peer cannot end a victory while another is still counting BP.
    if (lobby.result.outcome == ZOIDS_RESULT_VICTORY && squad_campaign_active()) {
        for (unsigned i = 0; i < lobby.party.players; ++i)
            if (!lobby.choice[i]) return;
    }
    unsigned retries = 0;
    for (unsigned i = 0; i < lobby.party.players; ++i) {
        if (lobby.choice[i] == ZOIDS_RESULT_EXIT && lobby.result.campaign_rank) {
            lobby.return_choice = ZOIDS_RESULT_EXIT;
            break;
        }
        if (lobby.choice[i] == ZOIDS_RESULT_CONTINUE)
            lobby.return_choice = ZOIDS_RESULT_CONTINUE;
        if (lobby.choice[i] == ZOIDS_RESULT_RETRY) ++retries;
    }
    if (retries == lobby.party.players)
        lobby.return_choice = retry_action();
    if (lobby.return_choice == ZOIDS_RESULT_UNDECIDED) return;
    lobby.state = ZOIDS_STATE_RETURNING;
    lobby.deadline = now + RETURN_MS;
    lobby.retry = 0;
    report("ReturnLobby");
}

void zoids_lobby_tick(void)
{
    if (!net_zoids_session()) return;
    Uint64 now = SDL_GetTicks();
    const ZoidsPause before = lobby.pause;
    // A blocking scene change can leave valid acknowledgements queued past the
    // deadline. Process the bounded receive batch before testing for silence.
    int status = net_menu_session_status();
    for (unsigned i = 0; status > MENU_OFF && i < 32; ++i) {
        uint8_t wire[ZOIDS_NET_MAX_PAYLOAD];
        int kind;
        unsigned link;
        int length = net_menu_session_receive(wire, sizeof wire, &kind, &link);
        status = net_menu_session_status();
        if (lobby.state == ZOIDS_STATE_CONNECTING && status == MENU_CONNECTED) {
            if (zoids_squad_active()) {
                lobby.player = (int)net_menu_session_player();
                zoids_party_init(&lobby.party, lobby.player, net_menu_session_players());
                port_log("SQUAD: connected player=%d participants=%u\n", lobby.player, lobby.party.players);
            }
            lobby.state = ZOIDS_STATE_LOBBY;
            report("Connected");
        }
        const int pending_cancel = length >= 0 && zoids_squad_active() && status == MENU_PENDING && kind == ZOIDS_MSG_CANCEL;
        if (length >= 0 && (status == MENU_CONNECTED || pending_cancel) && link < lobby.party.links &&
            accept(lobby.party.remote[link], kind, wire, length))
            net_menu_session_commit_rx(link);
        if (!net_zoids_session()) return;
        if (length == NET_UDP_EMPTY) break;
    }
    status = net_menu_session_poll();
    if (lobby.deadline && now >= lobby.deadline) {
        end_session(ZOIDS_END_TIMEOUT, 1);
        return;
    }
    if (status < MENU_OFF) {
        end_session(status == MENU_TIMEOUT ? ZOIDS_END_TIMEOUT : ZOIDS_END_TRANSPORT, 0);
        return;
    }
    if (squad_campaign_active()) squad_tick();
    if (zoids_battle_debug_active() && lobby.state == ZOIDS_STATE_LOBBY &&
        lobby.config.revision) {
        /* Quick matches and fixtures have no garage ready button. */
        zoids_lobby_ready();
        if (!lobby.player) zoids_lobby_begin();
    }
    if (lobby.state == ZOIDS_STATE_LOBBY) {
        if (lobby.retry_pending && !lobby.player) zoids_lobby_begin();
        else publish_config();
    }
    if (!lobby.player && lobby.state == ZOIDS_STATE_PREPARING && !lobby.fly_status &&
        lobby.loaded.local && zoids_roster_all_loaded(&lobby.loaded, &lobby.party)) {
        if (!zoids_roster_ack_matches(&lobby.loaded, &lobby.party)) return end_session(ZOIDS_END_CHANGED, 1);
        lobby.state = ZOIDS_STATE_ARENA_ACTIVE;
        lobby.deadline = now + START_ACK_MS;
        lobby.retry = 0;
        report("Start");
    }
    if (net_zoids_arena_active() && (lobby.player || all_started())) {
        zoids_pause_poll(&lobby.pause, lobby.player, lobby.party.players);
        // A remote resume and local pause can occur in the same poll.
        // Bind each new paused generation to its last simulated step.
        if (!lobby.player && before.generation != lobby.pause.generation && zoids_lobby_paused())
            lobby.pause.tick = port_net_zoids_flush_pause(lobby.attempt.attempt_id);
        if (before.generation != lobby.pause.generation || before.votes != lobby.pause.votes ||
            before.request != lobby.pause.request) {
            lobby.retry = 0;
            report(zoids_lobby_paused() ? "Paused" : "Running");
        }
        if (!lobby.player && lobby.pause.votes == zoids_party_mask(lobby.party.players)) {
            /* No result, campaign progress or reward for a mid-battle retry. */
            lobby.return_choice = retry_action();
            lobby.state = ZOIDS_STATE_RETURNING;
            lobby.deadline = now + RETURN_MS;
            lobby.retry = 0;
            report("PauseRetry");
        }
    }
    tick_result(now);
    if (now >= lobby.retry) {
        retransmit();
        lobby.retry = now + RETRY_MS;
    }
}
