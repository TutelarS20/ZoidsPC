#ifndef PORT_NET_ZOIDS_H
#define PORT_NET_ZOIDS_H

/*
 * ZOIDS BATTLE online contract. This header is intentionally independent of
 * engine structs and the legacy CLI/mission profiles. Values here are not
 * serialized by copying this struct; the codec owns the wire representation.
 */
#if defined(ZOIDS_PORT64) && defined(__cplusplus)
typedef __SIZE_TYPE__ size_t;
typedef unsigned char uint8_t;
typedef unsigned short uint16_t;
typedef unsigned int uint32_t;
typedef signed short int16_t;
#else
#include <stddef.h>
#include <stdint.h>
#endif

#ifdef __cplusplus
extern "C" {
#endif

enum {
    ZOIDS_NET_MAX_SLOTS = 16,
    ZOIDS_PARTY_CAPACITY = 4,    /* runtime identities, independent of controller codes */
    ZOIDS_NET_MAX_HUMANS = 2,    /* v16 config, garage and save layout */
    ZOIDS_NET_MAX_CPU = 7,
    ZOIDS_NET_MAX_MOUNTS = 28,
    ZOIDS_NET_MAX_PAYLOAD = 1152,
    ZOIDS_NET_SCHEMA = 4,
    ZOIDS_SQUAD_SCHEMA = 6,
    ZOIDS_NET_NO_OPTION = 0xffff,
    ZOIDS_NET_BATTLE_RULES_NATIVE = 2,
    ZOIDS_HOST = 0, ZOIDS_JOIN = 1, ZOIDS_CPU = 2,
    ZOIDS_LEADER_SLOT = 0, ZOIDS_JOIN_SLOT = 1,
    ZOIDS_SPAWN_BUILD = 0, ZOIDS_SPAWN_MAP = 1
};

typedef enum ZoidsNetProfile {
    ZOIDS_PROFILE_NONE = 0,
    ZOIDS_PROFILE_BATTLE_ONLINE = 1
} ZoidsNetProfile;

/* Logical IDs only; these are not engine indices or native wire layouts. */
typedef struct ZoidsNetLoadout {
    uint16_t pilot_id;
    uint16_t zoid_id;
    uint8_t color;
    uint16_t option_id;
    uint8_t mount_count;
    struct {
        int16_t part_id;       /* -1 means no part */
        int16_t color_id;      /* -1 means default/no color */
    } mounts[ZOIDS_NET_MAX_MOUNTS];
    int16_t additional[3];     /* -1 means absent */
} ZoidsNetLoadout;

typedef struct ZoidsNetRosterEntry {
    uint8_t slot;              /* logical slot, 0..15 */
    uint8_t team;              /* 0 = allied, 1 = rival */
    uint8_t controller;        /* 0 = host, 1 = join, 2 = CPU */
    uint8_t spawn_kind;        /* ZOIDS_SPAWN_* */
    uint16_t spawn_id;         /* canonical catalog reference */
    uint16_t reserved;
    ZoidsNetLoadout loadout;   /* only for save builds */
} ZoidsNetRosterEntry;

typedef struct BattleConfig {
    uint16_t schema;
    uint16_t rules_id;
    uint32_t revision;
    uint8_t digest[32];
    uint16_t arena_record_id;  /* catalog B-record ID, not GameMode.map */
    uint16_t physical_stage_id;
    uint32_t arena_fingerprint;
    uint8_t player_count;     /* Negotiated once at squad launch. */
    uint8_t roster_count;
    uint8_t difficulty;
    uint8_t campaign_stage;
    uint8_t arena_variant;
    ZoidsNetRosterEntry roster[ZOIDS_NET_MAX_SLOTS];
} BattleConfig;

/* Controller code 2 belongs to the CPU in the original protocol. */
static inline unsigned zoids_controller_code(unsigned player)
{
    return player < ZOIDS_CPU ? player : player + 1;
}

static inline unsigned zoids_config_players(const BattleConfig *config)
{
    return config->schema == ZOIDS_SQUAD_SCHEMA ? config->player_count : ZOIDS_NET_MAX_HUMANS;
}

/* Wire discriminators belong only to this profile; never reuse CLI kinds. */
typedef enum ZoidsNetMessage {
    ZOIDS_MSG_HELLO = 32,
    ZOIDS_MSG_WELCOME,
    ZOIDS_MSG_PROPOSAL,
    ZOIDS_MSG_CONFIG,
    ZOIDS_MSG_READY,
    ZOIDS_MSG_PREPARE,
    ZOIDS_MSG_LOADED,
    ZOIDS_MSG_START,
    ZOIDS_MSG_INPUT,
    ZOIDS_MSG_FRAME,
    ZOIDS_MSG_RESULT,
    ZOIDS_MSG_ACK_RESULT,
    ZOIDS_MSG_RETURN_LOBBY,
    ZOIDS_MSG_ACK_RETURN,
    ZOIDS_MSG_CONFIRM,
    ZOIDS_MSG_ACK_START,
    ZOIDS_MSG_HEARTBEAT,
    ZOIDS_MSG_CANCEL,
    /* Combat shots are deliberately separate from the pose Frame. */
    ZOIDS_MSG_SHOTS,
    ZOIDS_MSG_GARAGE_ACTION,
    ZOIDS_MSG_GARAGE_STATE,
    ZOIDS_MSG_VFX,
    ZOIDS_MSG_PAUSE,
    ZOIDS_MSG_SQUAD_PROFILE, ZOIDS_MSG_SQUAD_STATUS,
    ZOIDS_MSG_SQUAD_ORDER, ZOIDS_MSG_SQUAD_STOCK,
    ZOIDS_MSG_TRAILS
} ZoidsNetMessage;

typedef enum ZoidsNetState {
    ZOIDS_STATE_OFF = 0,
    ZOIDS_STATE_LOBBY,
    ZOIDS_STATE_PREPARING,
    ZOIDS_STATE_ARENA_ACTIVE,
    ZOIDS_STATE_RETURNING,
    ZOIDS_STATE_ERROR,
    ZOIDS_STATE_CONNECTING,
    ZOIDS_STATE_RESULT
} ZoidsNetState;

typedef struct ZoidsNetPrepare {
    uint32_t attempt_id;
    uint32_t revision;
    uint8_t digest[32];
} ZoidsNetPrepare;

typedef struct ZoidsNetProposal {
    uint16_t arena_record_id;
    ZoidsNetLoadout loadout;
} ZoidsNetProposal;

typedef struct ZoidsNetArena {
    uint16_t arena_record_id, physical_stage_id, rules_id;
    uint32_t fingerprint;
    uint8_t difficulty, campaign_stage, arena_variant;
    uint16_t human_spawn[2];
    uint8_t cpu_count;
    uint16_t cpu_spawn[ZOIDS_NET_MAX_CPU];
} ZoidsNetArena;

/* Callbacks run on the game thread, must be side-effect free and validate
 * against the local catalog/content, not trust IDs or hashes from the wire. */
typedef struct ZoidsNetCatalog {
    int (*proposal)(unsigned player, const ZoidsNetProposal *proposal);
    int (*config)(const BattleConfig *config);
} ZoidsNetCatalog;

typedef enum ZoidsNetEndReason {
    ZOIDS_END_NORMAL, ZOIDS_END_CANCELLED, ZOIDS_END_PEER_CANCELLED,
    ZOIDS_END_TIMEOUT, ZOIDS_END_TRANSPORT, ZOIDS_END_CHANGED, ZOIDS_END_LIMIT
} ZoidsNetEndReason;

/* Codec reports encoded/decoded byte count, or 0 on invalid input/capacity. */
size_t zoids_config_encode(const BattleConfig *config,
                           uint8_t *output, size_t capacity);
int zoids_config_decode(BattleConfig *config,
                        const uint8_t *input, size_t length);
int zoids_config_validate(const BattleConfig *config);
int zoids_config_digest(const BattleConfig *config, uint8_t digest[32]);

typedef enum ZoidsNetResult {
    ZOIDS_RESULT_ONGOING = 0,
    ZOIDS_RESULT_DRAW = 1,
    ZOIDS_RESULT_DEFEAT = 2,
    ZOIDS_RESULT_VICTORY = 3,
    ZOIDS_RESULT_ABORTED = 4
} ZoidsNetResult;

typedef enum ZoidsResultReason {
    ZOIDS_RESULT_ELIMINATION = 1, ZOIDS_RESULT_TIMEOUT = 2
} ZoidsResultReason;

typedef enum ZoidsResultChoice {
    ZOIDS_RESULT_UNDECIDED, ZOIDS_RESULT_CONTINUE, ZOIDS_RESULT_RETRY, ZOIDS_RESULT_EXIT
} ZoidsResultChoice;

enum { ZOIDS_RESULT_TICKS_PER_SECOND = 60, ZOIDS_RESULT_MAX_TIME_BP = 9999 };

typedef struct ZoidsBattleResult {
    ZoidsNetResult outcome;
    ZoidsResultReason reason;
    uint32_t elapsed_ticks, remaining_ticks;
    uint32_t time_bp, host_hp_bp, join_hp_bp, bonus_bp[2], total_bp;
    uint8_t rank, campaign_rank; /* Nonzero only on the final victory. */
} ZoidsBattleResult;

/* Elimination takes precedence over clock expiry. native_end is calcEnd() for
 * type 1: ongoing=0, victory=1, draw=2, defeat=3. */
#define ZOIDS_NET_NO_TIME_LIMIT ((uint32_t)0xffffffffu)
ZoidsNetResult zoids_eval_result(int native_end, uint32_t ticks_remaining, int aborted);

/* Motor adapter: available only while the new-profile arena gate is active. */
int zoids_prepare_roster(const BattleConfig *config);
int zoids_roster_identity_for_slot(unsigned slot);
int zoids_roster_slot_for_identity(unsigned identity);
int zoids_roster_controller_for_slot(unsigned slot);

/* Single game-thread owner. Host/Join and internal player indices are distinct:
 * zoids_lobby_player() returns a zero-based seat, or -1 without a session. */
ZoidsNetProposal zoids_squad_preset(unsigned player);
int zoids_squad_start(int host, const char *ip, unsigned arena);
int zoids_squad_active(void);
int squad_campaign_active(void);
unsigned squad_campaign_final_rank(unsigned rank);
void squad_campaign_result(const ZoidsBattleResult *result);
int zoids_squad_open(int host, const char *ip, const ZoidsNetCatalog *catalog);
unsigned zoids_squad_connected(void);
int zoids_squad_launch(void);
int zoids_lobby_start(int host, const char *join_ip, const ZoidsNetCatalog *catalog);
void zoids_lobby_cancel(void);
void zoids_lobby_stop(void);
void zoids_lobby_tick(void);
ZoidsNetState zoids_lobby_state(void);
int zoids_lobby_player(void);
unsigned zoids_lobby_player_count(void);
void zoids_lobby_send_frame(unsigned player, const uint8_t *data, int length);
void zoids_lobby_send_trails(unsigned player, const uint8_t *data, int length);
ZoidsNetEndReason zoids_lobby_error(void);
int zoids_lobby_set_proposal(const ZoidsNetProposal *proposal);
int zoids_lobby_get_proposal(unsigned player, ZoidsNetProposal *proposal);
int zoids_lobby_set_arena(const ZoidsNetArena *arena); /* host only */
int zoids_lobby_get_config(BattleConfig *config);
int zoids_lobby_ready(void); /* accepts the currently published config */
int zoids_lobby_unready(void); /* revokes local Ready until the pair is locked */
int zoids_lobby_local_ready(void);
int zoids_lobby_peer_ready(void);
uint32_t zoids_lobby_attempt_number(void);
void zoids_lobby_garage_changed(void);
int zoids_lobby_begin(void); /* host only; both Ready for this exact config */
/* Take once for the menu handoff; peek/copy the same accepted tuple and config
 * during load, play or result. Loaded requires the exact tuple and a take. */
int zoids_take_prepare(ZoidsNetPrepare *prepare);
int zoids_lobby_attempt(ZoidsNetPrepare *prepare, BattleConfig *config);
int zoids_lobby_loaded(const ZoidsNetPrepare *prepare, uint32_t roster_identity);
int zoids_lobby_host_can_step(void);
int zoids_lobby_paused(void);
uint32_t zoids_pause_tick(void);
int zoids_pause_applied(void);
void zoids_pause_mark_applied(void);
int zoids_lobby_set_result(const ZoidsBattleResult *result); /* host only */
int zoids_lobby_get_result(ZoidsNetResult *result, uint8_t *reason);
int zoids_lobby_result_view(ZoidsBattleResult *result, ZoidsResultChoice choice[2]);
int zoids_lobby_result_choose(ZoidsResultChoice choice);
int zoids_lobby_retry_pending(void);
int zoids_lobby_exit_pending(void);
int zoids_take_return(ZoidsNetPrepare *prepare, ZoidsNetEndReason *reason);
int net_zoids_session(void);
int net_zoids_arena_active(void);
int zoids_battle_difficulty(int native_difficulty);
int zoids_lobby_debug(int host, const char *join_ip); /* explicit debug CLI only */
int zoids_battle_debug_start(int host, const char *join_ip, unsigned arena_id);
int zoids_squad_test_start(int host, const char *ip, unsigned record);
int zoids_battle_debug_active(void);

#ifdef __cplusplus
}
#endif

#endif
