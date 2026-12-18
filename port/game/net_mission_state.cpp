extern "C" {
#include "../../src/game/main_unit_internal.h"
#include "../../src/camera/camera_vs3_internal.h"
#include "../src/net_internal.h"
#include "../src/net_zoids.h"
#include "net_battle_internal.h"
#include "net_zoids_load.h"
#include "net_zoids_visual.h"
#include "net_zoids_armament.h"
#include "net_zoids_vfx.h"
#include "../include/port_drift.h"
#include "joint.h"
#include "net_zoids_shots.h"

struct MissionSlot {
    u8 index, alive, gene;
    float pos[3], heading;
    s32 health;
};
struct MissionPacket {
    u32 round, tick;
    u8 part, count;
    MissionSlot slot[8];
};
enum MissionWireState {
    MISSION_WIRE_EMPTY = 0,
    MISSION_WIRE_ALIVE = 1,
    MISSION_WIRE_DEAD = 2
};
struct MissionWireIdentity {
    u8 state, source;
    u32 source_id, generation;
};
struct MissionIdentityPacket {
    MissionPacket poses;
    MissionWireIdentity identity[8];
};
struct MissionShots {
    u32 round, tick;
    NetShot shots[NET_SHOTS];
};
static_assert(sizeof(MissionSlot) == 24, "mission slot layout");
static_assert(sizeof(MissionPacket) == 204 && sizeof(MissionPacket) < 1152,
              "mission packet layout");
static_assert(sizeof(MissionShots) < 1152, "mission shots packet layout");

static MissionSlot previous[16], latest[16];
static u32 previous_tick[16], latest_tick[16], blend[16];
static u8 have_sample[16];
static u32 mission_round = 1;
enum MissionOriginSource {
    MISSION_ORIGIN_EMPTY = 0,
    MISSION_ORIGIN_HUMAN = 1,
    MISSION_ORIGIN_MAP_UNIT = 2,
    MISSION_ORIGIN_GENE = 3
};
struct MissionIdentity {
    u8 source;
    u32 source_id;
    u32 generation;
};
struct MissionVisualIdentity {
    u8 source;
    u32 source_id, generation;
};
enum MissionVisualWireState {
    MISSION_VISUAL_WIRE_EMPTY = 0,
    MISSION_VISUAL_WIRE_ALIVE = 1,
    MISSION_VISUAL_WIRE_DEAD = 2
};
extern bool mission_sync_visual(int slot, MissionVisualIdentity identity,
                                int state);
static MissionIdentity received_identity[16] = {
    { MISSION_ORIGIN_EMPTY, 0xffffffffu, 1 },
    { MISSION_ORIGIN_EMPTY, 0xffffffffu, 1 },
    { MISSION_ORIGIN_EMPTY, 0xffffffffu, 1 },
    { MISSION_ORIGIN_EMPTY, 0xffffffffu, 1 },
    { MISSION_ORIGIN_EMPTY, 0xffffffffu, 1 },
    { MISSION_ORIGIN_EMPTY, 0xffffffffu, 1 },
    { MISSION_ORIGIN_EMPTY, 0xffffffffu, 1 },
    { MISSION_ORIGIN_EMPTY, 0xffffffffu, 1 },
    { MISSION_ORIGIN_EMPTY, 0xffffffffu, 1 },
    { MISSION_ORIGIN_EMPTY, 0xffffffffu, 1 },
    { MISSION_ORIGIN_EMPTY, 0xffffffffu, 1 },
    { MISSION_ORIGIN_EMPTY, 0xffffffffu, 1 },
    { MISSION_ORIGIN_EMPTY, 0xffffffffu, 1 },
    { MISSION_ORIGIN_EMPTY, 0xffffffffu, 1 },
    { MISSION_ORIGIN_EMPTY, 0xffffffffu, 1 },
    { MISSION_ORIGIN_EMPTY, 0xffffffffu, 1 }
};
static MissionIdentity mission_origins[16] = {
    { MISSION_ORIGIN_EMPTY, 0xffffffffu, 1 },
    { MISSION_ORIGIN_EMPTY, 0xffffffffu, 1 },
    { MISSION_ORIGIN_EMPTY, 0xffffffffu, 1 },
    { MISSION_ORIGIN_EMPTY, 0xffffffffu, 1 },
    { MISSION_ORIGIN_EMPTY, 0xffffffffu, 1 },
    { MISSION_ORIGIN_EMPTY, 0xffffffffu, 1 },
    { MISSION_ORIGIN_EMPTY, 0xffffffffu, 1 },
    { MISSION_ORIGIN_EMPTY, 0xffffffffu, 1 },
    { MISSION_ORIGIN_EMPTY, 0xffffffffu, 1 },
    { MISSION_ORIGIN_EMPTY, 0xffffffffu, 1 },
    { MISSION_ORIGIN_EMPTY, 0xffffffffu, 1 },
    { MISSION_ORIGIN_EMPTY, 0xffffffffu, 1 },
    { MISSION_ORIGIN_EMPTY, 0xffffffffu, 1 },
    { MISSION_ORIGIN_EMPTY, 0xffffffffu, 1 },
    { MISSION_ORIGIN_EMPTY, 0xffffffffu, 1 },
    { MISSION_ORIGIN_EMPTY, 0xffffffffu, 1 }
};
/* Kept off until both peers negotiate the identity layout (09k). */
int mission_identity_wire_enabled(void)
{
    return 0;
}
static MissionShots shots_previous, shots_latest;
static u32 shots_blend;
static int have_shots;
/* HUD wire/cache are deliberately receive-only until 10c/10e define and
   negotiate the complete producer contract. */
struct MissionHud {
    u32 attempt, tick;
    u8 role, identity;
    u8 lock_kind, lock_state;
    u32 identity_generation, lock_generation;
    float lock_range;
    s32 part_hp[6], part_max[6];
    HudEquip equipment;
};
static MissionHud received_hud[2];
static u8 have_hud[2];
static void mission_reset_samples(u32 attempt);
static int mission_finite(float value);

/* Safe motor-side capture is not available yet; do not fabricate HUD data. */
static int mission_hud_wire_enabled(void)
{
    return 0;
}

/*
 * ZOIDS BATTLE snapshots deliberately have a private, fixed-slot cache. They
 * never share mission_round, M021 identities, or the legacy sample buffers.
 */
enum { ZB_STATE_EMPTY = 0, ZB_STATE_ALIVE = 1, ZB_STATE_DEAD = 2 };
struct ZbPoseSlot {
    u8 slot, state;
    u8 action, ally_smoke;
    float pos[3], heading;
    s32 health;
    ZbMotion motion;
};
struct ZbPoseBlock {
    u32 attempt, tick;
    u8 part, count;
    ZbPoseSlot slots[8];
    ZbHud hud;
};
static_assert(sizeof(ZbPoseSlot) == 52 && sizeof(ZbPoseBlock) == 1124 &&
              sizeof(ZbPoseBlock) <= ZOIDS_NET_MAX_PAYLOAD, "ZOIDS BATTLE v3 frame");
struct ZbPoseCache {
    ZbPoseSlot previous, latest;
    u32 previous_tick, latest_tick, blend;
    u32 damage_tick;
    u8 have;
    u8 bound, gene;
    bool snap_camera;
};
static ZbPoseCache zb_pose[ZOIDS_NET_MAX_SLOTS];
static ZbArmament zb_equipment;
static ZbRibbons zb_ribbons, zb_ribbon_pending;
static unsigned zb_ribbon_mask, zb_expected_ribbons;
struct ZbRibbonWire {
    u32 attempt, tick;
    u16 total, part;
    ZbRibbon rows[15];
};
static_assert(sizeof(ZbRibbonWire) <= ZOIDS_NET_MAX_PAYLOAD);
static_assert(sizeof(ZbArmament) == sizeof(ZbHud));
// Block zero contains a private HUD per seat. Block one is shared (index 0).
static ZbPoseBlock zb_sent[ZOIDS_PARTY_CAPACITY];
static u32 zb_received_tick[2];
static u32 zb_last_freeze; // minimum usable replica history for this attempt
static ZbShotFrame zb_shots_previous, zb_shots_latest;
static ZbShotAssembly zb_pending[2];
static u32 zb_shots_blend;
static int zb_have_shots;
static u32 zb_attempt;
static int zb_sim_trace;
static u32 zb_pose_rx_count;
static u32 zb_shots_rx_count;
static u32 zb_replica_report_tick;
static bool zb_result_pose_presented;
static unsigned zb_humans_fired;
static ZbHud zb_hud;
static u32 zb_hud_tick, zb_visual_ticks, zb_hud_draw_tick, zb_hud_report_tick;
static unsigned zb_anim_changes[2];
static ZbMotion zb_last_motion[2];

/* Optional cosmetic datagram. The last few ticks overlap between sends;
   attempt + serial deduplicate retries without a reliable queue. */
enum { ZB_FX_HISTORY = 20, ZB_FX_PENDING = 40, ZB_FX_AGE = 8 };
enum { ZB_FX_MOVEMENT = 4, ZB_FX_DRIFT = 5, ZB_FX_FRIENDLY_HIT = 8, ZB_FX_SKID = 0x39, ZB_FX_JUMP = 0x3c };
constexpr int ZB_FX_HEADER = 2 * sizeof(u32);
struct ZbFxEvent {
    u32 tick;
    u8 type, mode, slot, mount;
    float matrix[3][4]; // type 0: footstep position in column 3, vx/vz in row 0
};
struct ZbFxPacket {
    u32 attempt, first;
    ZbFxEvent events[ZB_FX_HISTORY];
};
static_assert(sizeof(ZbFxEvent) == 56 &&
              sizeof(ZbFxPacket) == ZB_FX_HEADER + ZB_FX_HISTORY * sizeof(ZbFxEvent) &&
              sizeof(ZbFxPacket) <= ZOIDS_NET_MAX_PAYLOAD,
              "ZOIDS BATTLE cosmetic datagram");
static ZbFxEvent zb_fx_history[ZB_FX_HISTORY], zb_fx_pending[ZB_FX_PENDING];
static u32 zb_fx_trace_id[ZB_FX_PENDING];
static u32 zb_fx_serial, zb_fx_host_tick, zb_fx_seen, zb_fx_read, zb_fx_write;
static unsigned zb_fx_dash, zb_fx_shot, zb_fx_steps, zb_fx_replayed;
static u32 zb_fx_dash_at, zb_fx_shot_at;
static u32 zb_fx_native_dash[16];
static bool zb_fx_dash_reported, zb_fx_shot_reported;
extern u16 numActiveGenerators, numActiveParticles;
void zoid_footstep_push_xyz(const float *pos, float vx, float vz);

static void zb_reset(u32 attempt)
{
    zb_sim_trace = port_dbg_int("sim_trace");
    for (int i = 0; i < ZOIDS_NET_MAX_SLOTS; ++i) zb_pose[i] = {};
    for (auto &block : zb_sent) block = {};
    zb_received_tick[0] = zb_received_tick[1] = zb_last_freeze = 0;
    zb_equipment = {};
    zb_ribbons = zb_ribbon_pending = {};
    zb_ribbon_mask = zb_expected_ribbons = 0;
    zb_shots_previous = {};
    for (auto &pending : zb_pending) pending.mask = 0;
    zb_shots_latest = {};
    zb_shots_blend = 0;
    zb_have_shots = 0;
    zb_attempt = attempt;
    zb_pose_rx_count = 0;
    zb_shots_rx_count = 0;
    zb_replica_report_tick = 0;
    zb_result_pose_presented = false;
    zb_humans_fired = 0;
    zb_hud = {};
    zb_hud_tick = zb_visual_ticks = zb_hud_draw_tick = zb_hud_report_tick = 0;
    zb_fx_serial = zb_fx_host_tick = zb_fx_seen = zb_fx_read = zb_fx_write = 0;
    zb_fx_dash = zb_fx_shot = zb_fx_steps = zb_fx_replayed = 0;
    zb_fx_dash_at = zb_fx_shot_at = 0;
    zb_fx_dash_reported = zb_fx_shot_reported = false;
    for (u32 &tick : zb_fx_native_dash) tick = 0;
    for (int i = 0; i < 2; ++i) {
        zb_anim_changes[i] = 0;
        zb_last_motion[i] = {};
        zb_last_motion[i].clip = -1;
    }
}

// Campaign owns the attempt and two pilot slots. It uses ZLAN instead of
// the arena lobby, but the combat data and presentation clock are shared.
static bool story_combat() { return net_story_role() && net_role(); }
static bool combat_active() { return story_combat() || net_zoids_arena_active(); }
static int combat_player()
{
    return story_combat() ? (net_role() == NET_HOST ? ZOIDS_HOST : ZOIDS_JOIN)
                          : zoids_lobby_player();
}
static int combat_slot(unsigned player)
{
    return story_combat() ? port_net_mission_player_zoid(player ? NET_JOIN : NET_HOST)
                          : zoids_roster_slot_for_identity(player);
}
static bool combat_attempt(ZoidsNetPrepare *prepare)
{
    if (!story_combat()) return zoids_lobby_attempt(prepare, 0);
    prepare->attempt_id = mission_round;
    return mission_round != 0;
}
static void combat_send(const u8 *data, int size, int kind)
{
    if (!story_combat()) return net_menu_session_send(data, size, kind);
    switch (kind) {
    case ZOIDS_MSG_FRAME: net_send_message(data, size, 5); break;
    case ZOIDS_MSG_SHOTS: net_send_message(data, size, 6); break;
    case ZOIDS_MSG_TRAILS: net_send_message(data, size, NET_STORY_TRAILS); break;
    case ZOIDS_MSG_VFX: net_send_message(data, size, NET_STORY_FX); break;
    }
}

static int zb_roster_slot(unsigned slot)
{
    if (story_combat()) return slot < ZOIDS_NET_MAX_SLOTS;
    BattleConfig config = {};
    ZoidsNetPrepare prepare = {};
    if (!zoids_lobby_attempt(&prepare, &config) ||
         (!combat_active() && zoids_lobby_state() != ZOIDS_STATE_RESULT))
        return 0;
    for (unsigned i = 0; i < config.roster_count; ++i)
        if (config.roster[i].slot == slot) return 1;
    return 0;
}

static int zb_finite(float value)
{
    return value == value && value <= 3.402823466e+38F &&
           value >= -3.402823466e+38F;
}

static void zb_fx_record(ZbFxEvent event)
{
    event.tick = zb_fx_host_tick + 2;
    zb_fx_history[zb_fx_serial++ % ZB_FX_HISTORY] = event;
    if (zb_sim_trace >= 2 && !event.mode && event.type)
        OSReport("SIM effect %u %u %u %.9g %.9g %.9g\n", zb_fx_serial, event.tick, event.type,
                 event.matrix[0][3], event.matrix[1][3], event.matrix[2][3]);
}

void zb_record_effect(int type, int mode, const float *pos,
                      const HSD_JObj *source, const ZoidState *zoid)
{
    if (!combat_active() || combat_player() != 0 || type == ZB_FX_FOOTSTEP ||
        (mode == 0 ? !pos : !source)) return; // Dust is covered by the footstep event.
    ZbFxEvent e = {};
    e.type = (u8)type;
    e.slot = e.mount = ZB_FX_WORLD;
    if (mode && source) memcpy(e.matrix, source->matrix, sizeof e.matrix);
    else for (int i = 0; i < 3; ++i) e.matrix[i][i] = 1.f;
    if (mode == 0)
        for (int i = 0; i < 3; ++i) e.matrix[i][3] = pos[i];
    if ((mode == 2 || mode == 3) && zoid) {
        for (int i = 0; i < 16; ++i) {
            if (zoid != &Zoid[i]) continue;
            e.slot = (u8)i;
            e.mount = (u8)zb_effect_mount_id(zoid, source);
            e.mode = (u8)mode;
            if (zb_dash_or_boost(zoid)) {
                e.mode |= ZB_FX_MOVEMENT;
                zb_fx_native_dash[i] = zb_fx_host_tick + 2;
            }
            break;
        }
    }
    zb_fx_record(e);
}

int zb_local_voice_slot(void)
{
    if (!story_combat() && !net_zoids_session()) return 0;
    const int slot = combat_slot(combat_player());
    return slot >= 0 && slot < ZOIDS_NET_MAX_SLOTS ? slot : 0;
}

// The host detects friendly fire. Reuse the ordered, deduplicated event
// stream so only the victim's machine runs its native reaction script.
bool zb_route_friendly_hit(unsigned slot)
{
    if (!combat_active()) return true;
    const int owner = story_combat()
        ? (slot == combat_slot(0) ? 0 : slot == combat_slot(1) ? 1 : -1)
        : zoids_roster_identity_for_slot(slot);
    const int local = combat_player();
    if (getenv("ZOIDS_SQUAD_TRACE"))
        OSReport("SQUAD: friendly hit slot=%u owner=%d local=%d\n", slot, owner, local);
    if (owner < 0 || owner == local) return true;
    if (local == ZOIDS_HOST) {
        ZbFxEvent e = {};
        e.mode = ZB_FX_FRIENDLY_HIT;
        e.slot = (u8)slot;
        e.mount = ZB_FX_WORLD;
        zb_fx_record(e);
    }
    return false;
}

void zb_record_footstep(const float *pos, float vx, float vz)
{
    if (!combat_active() || combat_player() != 0) return;
    ZbFxEvent e = {};
    e.slot = e.mount = ZB_FX_WORLD;
    for (int i = 0; i < 3; ++i) e.matrix[i][3] = pos[i];
    e.matrix[0][0] = vx;
    e.matrix[0][1] = vz;
    zb_fx_record(e);
}

void zb_record_drift(const float *pos, float dx, float dz, int surface, int kind)
{
    if (!combat_active() || combat_player() != 0) return;
    ZbFxEvent e = {};
    e.mode = ZB_FX_DRIFT;
    e.type = kind == CONTACT_STEP ? (u8)ZB_FX_FOOTSTEP :
             kind == CONTACT_JUMP ? ZB_FX_JUMP : ZB_FX_SKID;
    e.mount = ZB_FX_WORLD;
    e.slot = (u8)surface;
    e.matrix[0][0] = dx;
    e.matrix[0][1] = dz;
    for (int i = 0; i < 3; ++i) e.matrix[i][3] = pos[i];
    zb_fx_record(e);
}

static void zb_fx_send(u32 attempt, u32 tick)
{
    /* Some dash clips (including the B005 fixture) have no configured
       animation effect. Lay down native skid puffs along those trajectories. */
    if (tick % 6 == 0) {
        for (int i = 0; i < 16; ++i) {
            if (zb_fx_native_dash[i] && tick - zb_fx_native_dash[i] < 18) continue;
            const HSD_JObj *anchor = zb_dash_anchor(i);
            if (!anchor || !zb_roster_slot(i)) continue;
            ZbFxEvent e = {};
            e.type = ZB_FX_SKID;
            e.mode = ZB_FX_MOVEMENT;
            e.slot = (u8)i;
            e.mount = ZB_FX_WORLD;
            memcpy(e.matrix, anchor->matrix, sizeof e.matrix);
            zb_fx_record(e);
        }
    }
    zb_fx_host_tick = tick;
    ZbFxPacket packet = {};
    packet.attempt = attempt;
    const u32 first = zb_fx_serial > ZB_FX_HISTORY ? zb_fx_serial - ZB_FX_HISTORY : 0;
    int count = 0;
    for (u32 i = first; i < zb_fx_serial; ++i) {
        const ZbFxEvent &e = zb_fx_history[i % ZB_FX_HISTORY];
        if (e.tick + ZB_FX_AGE <= tick) continue;
        if (!count) packet.first = i + 1;
        packet.events[count++] = e;
    }
    if (count)
        combat_send((const u8 *)&packet, ZB_FX_HEADER +
                              count * sizeof(ZbFxEvent), ZOIDS_MSG_VFX);
}

void zb_flush_host_vfx(void)
{
    ZoidsNetPrepare prepare = {};
    if (combat_active() && combat_player() == 0 &&
        combat_attempt(&prepare) && prepare.attempt_id == zb_attempt)
        zb_fx_send(prepare.attempt_id, zb_fx_host_tick + 2);
}

static int zb_fx_rx(const u8 *data, int length)
{
    constexpr int header = ZB_FX_HEADER;
    constexpr int stride = sizeof(ZbFxEvent);
    if (!data || length <= header || length > (int)sizeof(ZbFxPacket) ||
        (length - header) % stride || combat_player() <= 0 ||
        (!combat_active() && zoids_lobby_state() != ZOIDS_STATE_RESULT)) return 0;
    ZbFxPacket packet = {};
    memcpy(&packet, data, length);
    ZoidsNetPrepare prepare = {};
    const int count = (length - header) / stride;
    if (!combat_attempt(&prepare) || !prepare.attempt_id ||
        packet.attempt != prepare.attempt_id || !packet.first ||
        packet.first > 0xffffffffu - count) return 0;
    for (int i = 0; i < count; ++i) {
        const ZbFxEvent &e = packet.events[i];
        if (!e.tick || e.tick > 0x7fffffffu || e.type >= 136 ||
            (i && e.tick < packet.events[i - 1].tick)) return 0;
        if (!e.mode) {
            if (e.slot != ZB_FX_WORLD || e.mount != ZB_FX_WORLD) return 0;
        } else if (e.mode == ZB_FX_FRIENDLY_HIT) {
            if (e.type || e.mount != ZB_FX_WORLD || e.slot >= ZOIDS_NET_MAX_SLOTS ||
                !zb_roster_slot(e.slot)) return 0;
        } else if (e.mode == ZB_FX_DRIFT) {
            if ((e.type != ZB_FX_SKID && e.type != ZB_FX_JUMP && e.type != ZB_FX_FOOTSTEP) ||
                e.slot >= DRIFT_SURFACES || e.mount != ZB_FX_WORLD ||
                !zb_finite(e.matrix[0][0]) || !zb_finite(e.matrix[0][1]) ||
                e.matrix[0][0]*e.matrix[0][0] + e.matrix[0][1]*e.matrix[0][1] > 100.f) return 0;
        } else if (!e.type || (e.mode == ZB_FX_MOVEMENT ?
                    e.type != ZB_FX_SKID || e.mount != ZB_FX_WORLD :
                    e.mode != 2 && e.mode != 3 && e.mode != 6 && e.mode != 7) ||
                   e.slot >= 16 || (e.mount > ZB_FX_CHILD && e.mount != ZB_FX_WORLD) ||
                   !zb_roster_slot(e.slot)) return 0;
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 4; ++c)
                if (!zb_finite(e.matrix[r][c]) ||
                    e.matrix[r][c] < -100000.f || e.matrix[r][c] > 100000.f) return 0;
    }
    if (zb_attempt != packet.attempt) zb_reset(packet.attempt);
    for (int i = 0; i < count; ++i) {
        const u32 serial = packet.first + i;
        if (serial <= zb_fx_seen) continue;
        zb_fx_seen = serial;
        if (zb_fx_write - zb_fx_read == ZB_FX_PENDING) ++zb_fx_read;
        if (zb_sim_trace >= 2) zb_fx_trace_id[zb_fx_write % ZB_FX_PENDING] = serial;
        zb_fx_pending[zb_fx_write++ % ZB_FX_PENDING] = packet.events[i];
    }
    return 1;
}

static void zb_fx_play(u32 tick)
{
    while (zb_fx_read != zb_fx_write) {
        const ZbFxEvent &e = zb_fx_pending[zb_fx_read % ZB_FX_PENDING];
        if (e.tick > tick) break;
        ++zb_fx_read;
        if (tick - e.tick > 2 * ZB_FX_AGE) continue;
        if (e.mode == ZB_FX_FRIENDLY_HIT) {
            if (zb_join_visual_active() && e.slot == zb_local_voice_slot() &&
                Zoid[e.slot].health > 0)
                zdVoiceSc(&Zoid[e.slot], 14);
            continue;
        }
        if (!e.type) {
            float pos[3] = {e.matrix[0][3], e.matrix[1][3], e.matrix[2][3]};
            zoid_footstep_push_xyz(pos, e.matrix[0][0], e.matrix[0][1]);
            if (port_footstep_mode() == FOOTSTEP_NATIVE) zb_replay_dust(pos);
            ++zb_fx_steps;
            continue;
        }
        const float position[3] = {e.matrix[0][3], e.matrix[1][3], e.matrix[2][3]};
        if (e.mode == ZB_FX_DRIFT) {
            int kind = e.type == ZB_FX_FOOTSTEP ? CONTACT_STEP :
                       e.type == ZB_FX_JUMP ? CONTACT_JUMP : CONTACT_SKID;
            if (kind == CONTACT_STEP) ++zb_fx_steps;
            drift_emit(position, e.matrix[0][0], e.matrix[0][1], e.slot, kind);
            continue;
        }
        const bool skid = e.mode == ZB_FX_MOVEMENT;
        HSD_JObj *source = e.mode && !skid ? zb_effect_mount(e.slot, e.mount) : 0;
        const bool point = !e.mode && zb_effect_has_point_basis(e.matrix);
        if (skid || point ? zb_replay_point_effect(skid ? ZB_FX_FOOTSTEP : e.type, position) :
            zb_replay_effect(e.type, e.mode & 3, e.matrix, source, source ? &Zoid[e.slot] : 0, 0)) {
            if (zb_sim_trace >= 2 && !e.mode)
                OSReport("SIM effect %u %u %u %.9g %.9g %.9g\n",
                         zb_fx_trace_id[(zb_fx_read - 1) % ZB_FX_PENDING], e.tick, e.type,
                         position[0], position[1], position[2]);
            ++zb_fx_replayed;
            if ((e.mode & ZB_FX_MOVEMENT) && e.slot == combat_slot(combat_player())) {
                ++zb_fx_dash;
                zb_fx_dash_at = zb_visual_ticks;
            }
        }
    }
}

extern "C" int port_net_zoids_replica_step(u32 attempt);

void zb_present_result_vfx(u32 attempt)
{
    if (!attempt || attempt != zb_attempt || combat_player() <= 0 ||
        zoids_lobby_state() != ZOIDS_STATE_RESULT) return;
    if (!zb_result_pose_presented) {
        zb_result_pose_presented = true;
        port_net_zoids_replica_step(attempt); // Consume the last cached authoritative pose once.
        return;
    }
    /* Result stops the pose clock. Drain final (e.g. lethal impact) events
       without advancing poses or producing any new simulated effects. */
    if (zb_fx_read != zb_fx_write)
        zb_fx_play(zb_fx_pending[(zb_fx_write - 1) % ZB_FX_PENDING].tick);
    zb_update_effects();
}

int zb_join_visual_active(void)
{
    return combat_active() && combat_player() > 0;
}

const ZbHud *zb_join_hud(void)
{
    return zb_join_visual_active() && zb_hud_tick ? &zb_hud : 0;
}

bool zb_join_health_bar(unsigned slot)
{
    if (slot >= ZOIDS_NET_MAX_SLOTS) return false;
    const auto &pose = zb_pose[slot];
    return pose.damage_tick && pose.latest.state == ZB_STATE_ALIVE &&
           pose.latest_tick - pose.damage_tick < 60;
}

void zb_report_hud_drawn(int hp, int max_hp, int ammo, int lock)
{
    if (zb_hud_tick < zb_hud_draw_tick + 120) return;
    zb_hud_draw_tick = zb_hud_tick;
    OSReport("ZOIDS BATTLE: join drawn tick=%u pilot=%d hp=%d/%d ammo=%d lock=%d\n",
             zb_hud_tick, combat_player(), hp, max_hp, ammo, lock);
}

bool zb_intro_ready(unsigned attempt, int player)
{
    // Use the same intro clock on both peers. Never conceal playable time or a pause.
    constexpr int settle_ticks = 75;
    if (zoids_lobby_paused() || zoids_lobby_get_result(nullptr, nullptr)) return true;
    if (!net_zoids_arena_active()) return false;
    if (gameStartF != 1) return true;
    if (gameStartTm < settle_ticks) return false;
    if (player == ZOIDS_HOST) return true;
    if (zb_attempt != attempt || !zb_visual_ticks || !zb_hud_tick) return false;
    for (unsigned i = 0; i < ZOIDS_NET_MAX_SLOTS; ++i)
        if (Zoid[i].joint && !zb_pose[i].have) return false;
    return true;
}

static bool valid_motion(const ZbMotion &m)
{
    if (m.clip < -1 || m.clip > 0x65 || !zb_finite(m.frame) ||
        m.frame < 0 || m.frame > 65535 || !zb_finite(m.height) ||
        !zb_finite(m.pitch)) return false;
    for (float k : m.child) if (!zb_finite(k)) return false;
    return true;
}

static bool zb_valid_hud(const ZbHud &h)
{
    if (h.sight_count < 0 || h.sight_count > 80) return false;
    for (int i = 0; i < h.sight_count; ++i) {
        const int model = h.sights[i].model;
        if (model != 0 && model != 1 && model != 3) return false;
    }
    return h.start >= 0 && h.start <= 2 && h.intro_tick >= 0 && h.intro_tick <= 301 &&
           h.hp >= 0 && h.max_hp > 0 &&
           h.selected >= -1 && h.selected < 20 && h.engaged >= -1 && h.engaged < 20 &&
           h.mount_count >= 0 && h.mount_count <= 20 &&
           h.ammo >= 0 && h.ammo <= 999 && h.lock_count >= 0 && h.lock_count <= 99 &&
           h.target >= -1 && h.target < 16 &&
           (h.in_range | h.radar_visible | h.map_visible) <= 0xffff &&
           (h.radar_battle == 0 || h.radar_battle == 1) &&
           zb_finite(h.radar_range) && h.radar_range >= 0 &&
           zb_finite(h.map_range) && h.map_range >= 0;
}

static void zb_report_hud(const char *role, u32 tick, int pilot, const ZbHud &h)
{
    OSReport("ZOIDS BATTLE: %s hud tick=%u pilot=%d selected=%d ammo=%d "
             "mount_ammo=%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",
             role, tick, pilot, h.selected, h.ammo,
             h.mount_ammo[0], h.mount_ammo[1], h.mount_ammo[2], h.mount_ammo[3],
             h.mount_ammo[4], h.mount_ammo[5], h.mount_ammo[6], h.mount_ammo[7],
             h.mount_ammo[8], h.mount_ammo[9], h.mount_ammo[10], h.mount_ammo[11],
             h.mount_ammo[12], h.mount_ammo[13], h.mount_ammo[14], h.mount_ammo[15],
             h.mount_ammo[16], h.mount_ammo[17], h.mount_ammo[18], h.mount_ammo[19]);
}

void port_net_zoids_reset(u32 attempt)
{
    if (zb_attempt != attempt) zb_reset(attempt);
}

extern "C" char *getenv(const char *name);

static u32 zb_hash(const void *data, unsigned size)
{
    const u8 *bytes = (const u8 *)data;
    u32 hash = 2166136261u;
    for (unsigned i = 0; i < size; ++i) hash = (hash ^ bytes[i]) * 16777619u;
    return hash;
}

static void zb_trace_shots(u32 attempt, const ZbShotFrame &frame, unsigned count)
{
    if (zb_sim_trace)
        OSReport("SIM shots %u %u %u %08x\n", attempt, frame.tick, count,
                 zb_hash(frame.shots, count * sizeof(NetShot)) ^
                 zb_hash(frame.visuals, count * sizeof(ZbShotVisual)));
}

static void send_ribbons(unsigned attempt, unsigned player)
{
    ZbRibbonWire packet;
    for (unsigned start = 0; start < zb_ribbons.count; start += 15) {
        packet.attempt = attempt;
        packet.tick = zb_ribbons.tick;
        packet.total = zb_ribbons.count;
        packet.part = start / 15;
        const unsigned left = packet.total - start;
        const unsigned bytes = (left < 15 ? left : 15) * sizeof(ZbRibbon);
        memcpy(packet.rows, zb_ribbons.rows + start, bytes);
        int size = sizeof packet - sizeof packet.rows + bytes;
        if (player) zoids_lobby_send_trails(player, (const u8 *)&packet, size);
        else combat_send((const u8 *)&packet, size, ZOIDS_MSG_TRAILS);
    }
}

static int receive_ribbons(const u8 *data, int length)
{
    constexpr int header = sizeof(ZbRibbonWire) - sizeof(ZbRibbonWire::rows);
    ZoidsNetPrepare attempt = {};
    if (!data || length <= header || length > (int)sizeof(ZbRibbonWire) ||
        !combat_attempt(&attempt) || !attempt.attempt_id) return 0;
    ZbRibbonWire p;
    memcpy(&p, data, length);
    const unsigned start = 15u * p.part;
    if (p.attempt != attempt.attempt_id || !p.tick || p.total > 100 || start >= p.total) return 0;
    const unsigned left = p.total - start;
    const unsigned count = left < 15 ? left : 15;
    if (length != header + count * sizeof(ZbRibbon)) return 0;
    if (zoids_lobby_paused() && (zoids_pause_applied() || p.tick != zoids_pause_tick())) return 0;
    if (zb_attempt != p.attempt) zb_reset(p.attempt);
    if ((!zoids_lobby_paused() && p.tick <= zb_last_freeze) ||
        p.tick <= zb_ribbons.tick || p.tick < zb_ribbon_pending.tick) return 0;
    if (p.tick != zb_ribbon_pending.tick) {
        zb_ribbon_mask = 0;
        zb_ribbon_pending.tick = p.tick;
        zb_ribbon_pending.count = p.total;
    }
    if (p.total != zb_ribbon_pending.count || (zb_ribbon_mask & (1u << p.part))) return 0;
    memcpy(zb_ribbon_pending.rows + start, p.rows, count * sizeof(ZbRibbon));
    zb_ribbon_mask |= 1u << p.part;
    if (zb_ribbon_mask == (1u << ((p.total + 14) / 15)) - 1) {
        if (!zb_ribbon_pending.valid()) { zb_ribbon_mask = 0; return 0; }
        zb_ribbons = zb_ribbon_pending;
    }
    return 1;
}

constexpr int pose_base_bytes = sizeof(ZbPoseBlock) - sizeof(ZbHud::sights);
extern "C" void port_net_zoids_repeat_pose(unsigned player, u32 attempt, u32 tick)
{
    if (!player || player >= zoids_lobby_player_count() || player >= ZOIDS_PARTY_CAPACITY ||
        !tick || zb_sent[player].attempt != attempt || zb_sent[player].tick != tick ||
        zb_sent[0].attempt != attempt || zb_sent[0].tick != tick) return;
    send_ribbons(attempt, player);
    const auto &first = zb_sent[player];
    zoids_lobby_send_frame(player, (const u8 *)&first,
                           pose_base_bytes + first.hud.sight_count * sizeof(ZbSight));
    zoids_lobby_send_frame(player, (const u8 *)&zb_sent[0], sizeof(ZbPoseBlock));
}

static void zb_trace_pose(const ZbPoseBlock &packet, unsigned player)
{
    if (zb_sim_trace) {
        const auto &hud = packet.hud;
        OSReport("SIM pose %u %u %u %u %08x\n", packet.attempt, packet.tick,
                 packet.part, packet.part ? 0u : player,
                 zb_hash(&packet, packet.part ? sizeof packet : pose_base_bytes + hud.sight_count * sizeof(ZbSight)));
        if (!packet.part)
            OSReport("SIM hud %u %u %u %d %d %d %08x\n", packet.attempt, packet.tick,
                     player, hud.timer, hud.start, hud.intro_tick, zb_hash(&hud, sizeof hud));
    }
    if (packet.tick % 30 || !getenv("ZOIDS_SQUAD_TRACE")) return;
    if (!packet.part && packet.hud.sight_count)
        OSReport("SQUAD: sights tick=%u player=%u count=%d first=%d,%d model=%d\n",
                 packet.tick, player, packet.hud.sight_count, packet.hud.sights[0].x,
                 packet.hud.sights[0].y, packet.hud.sights[0].model);
    OSReport("SQUAD: pose attempt=%u tick=%u part=%u player=%u hash=%08x\n",
             packet.attempt, packet.tick, packet.part, packet.part ? 0u : player,
             zb_hash(&packet, sizeof packet));
}

static int zb_pose_rx(const u8 *data, int length)
{
    if (!data || length < pose_base_bytes || length > (int)sizeof(ZbPoseBlock) ||
        !combat_active()) return 0;
    ZoidsNetPrepare prepare = {};
    if (!combat_attempt(&prepare) || !prepare.attempt_id)
        return 0;
    ZbPoseBlock packet = {};
    memcpy(&packet, data, length);
    if (zoids_lobby_paused() &&
        (zoids_pause_applied() || packet.tick != zoids_pause_tick())) return 0;
    ZbArmament equipment;
    if (packet.part == 1) {
        if (length != sizeof packet) return 0;
        memcpy(&equipment, &packet.hud, sizeof equipment);
        if (!equipment.valid()) return 0;
    } else if (packet.hud.sight_count < 0 || packet.hud.sight_count > 80 ||
               length != pose_base_bytes + packet.hud.sight_count * sizeof(ZbSight)) return 0;
    if (packet.attempt != prepare.attempt_id || !packet.tick || packet.part > 1 ||
        packet.count < 8 || packet.count > 108 ||
        (!packet.part && (packet.count != 8 || !zb_valid_hud(packet.hud)))) return 0;
    unsigned seen = 0;
    for (unsigned j = 0; j < 8; ++j) {
        const ZbPoseSlot &s = packet.slots[j];
        if (s.slot >= 16 || s.slot / 8 != packet.part ||
            (seen & (1u << (s.slot & 7))) || (s.state & 3) > ZB_STATE_DEAD ||
            (s.state >> 2) > (story_combat() ? 10 : 0) || s.action > 0x65 || s.ally_smoke > 60)
            return 0;
        seen |= 1u << (s.slot & 7);
        for (int k = 0; k < 3; ++k) if (!zb_finite(s.pos[k])) return 0;
        if (!zb_finite(s.heading)) return 0;
        if (!valid_motion(s.motion)) return 0;
    }
    if (seen != 0xffu) return 0;
    if (zb_attempt != packet.attempt) zb_reset(packet.attempt);
    if (!zoids_lobby_paused() && packet.tick <= zb_last_freeze) return 0;
    if (packet.tick > zb_received_tick[packet.part]) {
        zb_received_tick[packet.part] = packet.tick;
        if (packet.part) {
            zb_equipment = equipment;
            zb_expected_ribbons = packet.count - 8;
        }
    }
    zb_trace_pose(packet, combat_player());
    if (!packet.part && packet.tick > zb_hud_tick) {
        zb_hud = packet.hud;
        zb_hud_tick = packet.tick;
    }
    for (unsigned j = 0; j < 8; ++j) {
        ZbPoseSlot s = packet.slots[j];
        if (!zb_roster_slot(s.slot)) continue;
        ZbPoseCache &c = zb_pose[s.slot];
        if (c.have && packet.tick <= c.latest_tick) continue;
        if (story_combat()) {
            const u8 gene = s.state >> 2;
            s.state &= 3;
            if (gene != c.gene || s.state != c.latest.state) {
                c.have = c.bound = 0;
                c.gene = gene;
            }
        }
        // Clients present poses without running the damage simulation. Use the
        // host clock so packet duplication, pauses and display FPS cannot extend the bar.
        if (s.state != ZB_STATE_ALIVE || !c.have || c.latest.state != ZB_STATE_ALIVE)
            c.damage_tick = 0;
        else if (s.health > 0 && s.health < c.latest.health) {
            c.damage_tick = packet.tick;
            if (getenv("ZOIDS_SQUAD_TRACE"))
                OSReport("SQUAD: hit tick=%u slot=%u hp=%d->%d\n", packet.tick, s.slot, c.latest.health, s.health);
        }
        const bool blend = c.have && zb_can_interpolate(c.latest_tick, packet.tick, zb_last_freeze);
        // Latch across batched receives until a camera actually presents this pose.
        if (c.have && !blend) c.snap_camera = true;
        c.previous = blend ? c.latest : s;
        c.previous_tick = blend ? c.latest_tick : packet.tick;
        c.latest = s;
        c.latest_tick = packet.tick;
        c.blend = 0;
        c.have = 1;
    }
    ++zb_pose_rx_count;
    return 1;
}

static int zb_shots_rx(const u8 *data, int length)
{
    if (!data || length < (int)sizeof(ZbShotHeader) || length > ZOIDS_NET_MAX_PAYLOAD ||
        !combat_active()) return 0;
    ZoidsNetPrepare prepare = {};
    if (!combat_attempt(&prepare) || !prepare.attempt_id) return 0;
    ZbShotPacket packet;
    if (!packet.decode(data, length)) return 0;
    const auto &h = packet.header;
    if (h.attempt != prepare.attempt_id) return 0;
    if (zb_attempt != h.attempt) zb_reset(h.attempt);
    if (!h.tick || h.tick < zb_last_freeze || zb_snapshot_expired(h.tick, zb_hud_tick) ||
        (zb_have_shots && h.tick <= zb_shots_latest.tick)) return 0;
    for (unsigned i = 0; i < packet.count(); ++i) {
        const NetShot &shot = packet.records[i].shot;
        if (!shot.id || (shot.id & 255) >= NET_SHOT_POOL || shot.bullet <= 0 || shot.bullet >= 130) return 0;
        for (int j = 0; j < 3; ++j)
            if (!zb_finite(shot.pos[j]) || !zb_finite(shot.rotation[j])) return 0;
    }
    // Allow two interleaved ticks, replacing the oldest incomplete one.
    auto *pending = &zb_pending[0];
    for (auto &p : zb_pending) {
        if (p.mask && p.frame.tick == h.tick) { pending = &p; break; }
        if (!p.mask || (pending->mask && p.frame.tick < pending->frame.tick)) pending = &p;
    }
    if (pending->mask && pending->frame.tick > h.tick) return 0;
    if (!pending->accept(packet)) return 0;
    if (!pending->complete()) return 1;
    pending->mask = 0;
    const auto &frame = pending->frame;
    for (unsigned i = 1; i < h.total; ++i)
        if ((frame.shots[i-1].id & 255) >= (frame.shots[i].id & 255)) return 0;
    squad_trace_projectiles(h.tick, frame.shots, -1);
    zb_trace_shots(h.attempt, frame, h.total);
    const bool blend = zb_have_shots && zb_can_interpolate(zb_shots_latest.tick, h.tick, zb_last_freeze);
    zb_shots_previous = blend ? zb_shots_latest : frame;
    zb_shots_latest = frame;
    zb_shots_blend = 0;
    zb_have_shots = 1;
    ++zb_shots_rx_count;
    return 1;
}

extern "C" int port_net_zoids_receive(int kind, const u8 *data, int length)
{
    if (combat_player() <= 0) return 0;
    if (kind == ZOIDS_MSG_FRAME) return zb_pose_rx(data, length);
    if (kind == ZOIDS_MSG_SHOTS) return zb_shots_rx(data, length);
    if (kind == ZOIDS_MSG_TRAILS) return receive_ribbons(data, length);
    if (kind == ZOIDS_MSG_VFX) return zb_fx_rx(data, length);
    return 0;
}

extern "C" void port_net_zoids_send(u32 attempt, u32 tick, int final_frame)
{
    if (!combat_active() || combat_player() != 0 || !attempt) return;
    ZbPoseBlock packet = {};
    ZbHud official = {};
    if (zb_sim_trace >= 3) {
        zb_trace_mounts(tick, tick);
        zb_trace_actions(tick);
    }
    for (int part = 0; part < 2; ++part) {
        packet.hud = {};
        packet.attempt = attempt;
        packet.tick = tick;
        packet.part = (u8)part;
        packet.count = 8;
        for (int j = 0; j < 8; ++j) {
            const int i = part * 8 + j;
            const ZoidState &z = Zoid[i];
            ZbPoseSlot &slot = packet.slots[j];
            slot.slot = (u8)i;
            slot.state = z.joint ? (z.death_started ? ZB_STATE_DEAD : ZB_STATE_ALIVE)
                                : ZB_STATE_EMPTY;
            for (int k = 0; k < 3; ++k) slot.pos[k] = z.position[k];
            slot.heading = z.heading;
            slot.health = z.health;
            slot.ally_smoke = z.joint ? zb_ally_smoke(i) : 0;
            slot.action = (unsigned)z.action <= 0x65 ? z.action : 0;
            zb_capture_motion(i, &slot.motion);
            if (zb_sim_trace && slot.state != ZB_STATE_EMPTY)
                OSReport("SIM source %u %u %d %.9g %.9g %.9g %.9g %d %d\n",
                         attempt, tick, i, slot.pos[0], slot.pos[1], slot.pos[2], slot.heading,
                         slot.health, slot.state == ZB_STATE_DEAD);
            // Story v3 reserves bits 2..5 for reinforcement gene + 1 (zero = none).
            if (story_combat() && slot.state == ZB_STATE_ALIVE) {
                const unsigned gene = port_net_gene_for_zoid(i);
                if (gene < 10) slot.state |= (gene + 1) << 2;
            }
        }
        if (part) {
            ZbArmament equipment = {};
            zb_capture_equipment(&equipment);
            zb_ribbons.tick = tick;
            zb_ribbons.count = 0;
            zb_capture_weapons(&equipment, &zb_ribbons);
            packet.count += zb_ribbons.count; // Additional records required by a frozen pose.
            send_ribbons(attempt, 0);
            memcpy(&packet.hud, &equipment, sizeof equipment);
            zb_sent[0] = packet;
            zb_trace_pose(packet, 0);
            combat_send((const u8 *)&packet, sizeof packet, ZOIDS_MSG_FRAME);
            continue;
        }
        // Only the first block carries the recipient's HUD. Poses stay shared.
        for (unsigned player = 1; player < (story_combat() ? 2u : zoids_lobby_player_count()); ++player) {
            const int slot = combat_slot(player);
            packet.hud = {};
            zb_capture_pilot_hud(slot, &packet.hud);
            zb_capture_weapon_hud(slot, &packet.hud);
            packet.hud.timer = gameTime;
            packet.hud.start = gameStartF;
            packet.hud.intro_tick = gameStartTm;
            if (player == ZOIDS_JOIN) official = packet.hud;
            zb_sent[player] = packet;
            zb_trace_pose(packet, player);
            const int size = pose_base_bytes + packet.hud.sight_count * sizeof(ZbSight);
            if (story_combat()) combat_send((const u8 *)&packet, size, ZOIDS_MSG_FRAME);
            else zoids_lobby_send_frame(player, (const u8 *)&packet, size);
        }
    }
    if (final_frame || tick >= zb_hud_report_tick + 120) {
        ZbHud local = {};
        const int host = combat_slot(ZOIDS_HOST);
        zb_capture_pilot_hud(host, &local);
        zb_capture_weapon_hud(host, &local);
        zb_report_hud("host", tick, 0, local);
        zb_report_hud("host", tick, 1, official);
        zb_hud_report_tick = tick;
    }
    ZbShotFrame shots = {};
    shots.tick = tick;
    unsigned human_shots = zb_humans_fired;
    const bool wide_trails = story_combat() ? net_story_wide_trails() : net_menu_wide_trails();
    const int active_shots = net_capture_shots(shots.shots, story_combat() ? nullptr : &human_shots,
                                               NET_SHOT_POOL, shots.visuals, wide_trails);
    squad_trace_projectiles(tick, shots.shots, active_shots);
    zb_trace_shots(attempt, shots, active_shots);
    if (human_shots != zb_humans_fired) {
        zb_humans_fired = human_shots;
        OSReport("ZOIDS BATTLE: host human shots mask=%x tick=%u\n", human_shots, tick);
    }
    if (zb_sim_trace >= 2) {
        for (int i = 0; i < active_shots; ++i) {
            const auto &s = shots.shots[i];
            if (zb_sim_trace >= 4) zb_trace_trail(tick, s.id);
            OSReport("SIM bullet %u %u %d %.9g %.9g %.9g\n", tick, s.id, s.bullet,
                     s.pos[0], s.pos[1], s.pos[2]);
        }
    }
    shots.send(attempt, active_shots, combat_send);
    zb_fx_send(attempt, tick);
}

extern "C" int port_net_zoids_freeze(u32 attempt, u32 tick)
{
    if (!tick) return 1; // pause before the first step
    // Remember the boundary even if every frozen pose is lost and the
    // next control message resumes the match before retransmission.
    if (!attempt) return 0;
    if (attempt != zb_attempt) zb_reset(attempt);
    zb_last_freeze = tick;
    if (zb_expected_ribbons && (zb_ribbons.tick != tick || zb_ribbons.count != zb_expected_ribbons))
        return 0;
    if (zb_received_tick[0] != tick ||
        zb_received_tick[1] != tick || zb_hud_tick != tick) return 0;
    return port_net_zoids_replica_step(attempt);
}

extern "C" int port_net_zoids_replica_step(u32 attempt)
{
    const bool final = zoids_lobby_state() == ZOIDS_STATE_RESULT && combat_player() > 0;
    if ((!final && !zb_join_visual_active()) || !attempt || attempt != zb_attempt) return 0;
    int shots = 0, alive = 0;
    unsigned zero_hp = 0;
    u32 latest_tick = 0;
    const bool frozen = zoids_lobby_paused();
    if (!final && !frozen && zb_hud_tick < zb_last_freeze) return 0;
    // Poses and projectiles use independent UDP streams. If only shots stop,
    // retire the native models once, on the host clock. Do not simulate hits.
    if (zb_have_shots && zb_snapshot_expired(zb_shots_latest.tick, zb_hud_tick)) {
        zb_have_shots = 0;
        zb_shots_latest = {};
        net_present_shots(zb_shots_latest.shots, zb_shots_latest.shots, 1.f, nullptr, NET_SHOT_POOL);
    }
    if (zb_sim_trace >= 2 && !zb_have_shots)
        net_trace_displayed_shots(0, 0, zb_hud_tick, 1.f);
    if (!frozen && zb_have_shots && zb_shots_latest.tick >= zb_last_freeze) {
        const u32 span = zb_shots_latest.tick - zb_shots_previous.tick;
        const float t = span && zb_shots_blend < span
                      ? (float)zb_shots_blend / span : 1.f;
        if (t < 1.f) ++zb_shots_blend;
        unsigned started = 0;
        shots = net_present_shots(zb_shots_previous.shots, zb_shots_latest.shots, t, &started, NET_SHOT_POOL,
                                  zb_shots_previous.visuals, zb_shots_latest.visuals);
        if (zb_sim_trace >= 2)
            net_trace_displayed_shots(zb_shots_latest.tick, zb_shots_previous.tick, zb_hud_tick, t);
        if (!final) squad_trace_display(zb_shots_latest.tick, shots);
        if (started) {
            zb_fx_shot += started;
            zb_fx_shot_at = zb_visual_ticks + 1;
        }
    }
    if (zb_sim_trace && port_dbg_int("net_pressure"))
        OSReport("SIM pressure %u %u %d\n", zb_hud_tick, zb_shots_latest.tick, shots);
    for (unsigned i = 0; i < ZOIDS_NET_MAX_SLOTS; ++i) {
        ZbPoseCache &c = zb_pose[i];
        if (frozen && c.have) {
            // Do not rewind to the pre-pause interpolation on resume.
            c.previous = c.latest;
            c.previous_tick = c.latest_tick;
        }
        if (!c.have || c.latest_tick < zb_last_freeze) continue;
        if (story_combat()) {
            if (c.latest.state != ZB_STATE_ALIVE) {
                if (Zoid[i].joint && !Zoid[i].death_started) port_net_retire_zoid(i);
                continue;
            }
            if (!Zoid[i].joint && c.gene) port_net_spawn_gene(i, c.gene - 1);
            if (Zoid[i].joint && Zoid[i].death_started) port_net_revive_zoid(i);
        }
        if (!Zoid[i].joint) continue;
        if (c.latest_tick > latest_tick) latest_tick = c.latest_tick;
        if (c.latest.state == ZB_STATE_ALIVE) ++alive;
        const u32 span = c.latest_tick - c.previous_tick;
        const float t = !final && span && c.blend < span ? (float)c.blend / span : 1.f;
        if (t < 1.f) ++c.blend;
        for (int k = 0; k < 3; ++k)
            Zoid[i].position[k] = c.previous.pos[k] +
                t * (c.latest.pos[k] - c.previous.pos[k]);
        float dh = c.latest.heading - c.previous.heading;
        if (dh > 3.14159f) dh -= 6.28318f;
        if (dh < -3.14159f) dh += 6.28318f;
        Zoid[i].heading = c.previous.heading + t * dh;
        Zoid[i].health = c.latest.state == ZB_STATE_ALIVE ? c.latest.health : 0;
        Zoid[i].death_started = c.latest.state == ZB_STATE_DEAD;
        if (c.latest.state == ZB_STATE_EMPTY) continue;
        if (zb_sim_trace && (zb_sim_trace >= 2 || final || c.latest_tick % 30 == 0))
            OSReport("SIM view %u %u %u %u %.9g %.9g %.9g %.9g %.9g %d %d\n",
                     attempt, c.latest_tick, i, c.previous_tick, t, Zoid[i].position[0],
                     Zoid[i].position[1], Zoid[i].position[2], Zoid[i].heading,
                     Zoid[i].health, (int)Zoid[i].death_started);
        if (Zoid[i].health == 0) zero_hp |= 1u << i;
        const auto &sample = t < 1.f ? c.previous : c.latest;
        Zoid[i].action = sample.action;
        zb_present_ally_smoke(i, sample.ally_smoke);
        ZbMotion m = sample.motion;
        if (zb_sim_trace >= 3)
            OSReport("SIM motion %d %u %d %d\n", i, t < 1.f ? c.previous_tick : c.latest_tick,
                     Zoid[i].action, m.clip);
        if (t < 1.f) {
            const ZbMotion &b = c.latest.motion;
            if (m.clip == b.clip && b.frame >= m.frame)
                m.frame += t * (b.frame - m.frame);
            m.height += t * (b.height - m.height);
            m.pitch += t * (b.pitch - m.pitch);
            for (int k = 0; k < 3; ++k) m.child[k] += t * (b.child[k] - m.child[k]);
        }
        const int animated = zb_present_motion(i, &m, !c.bound);
        c.bound = animated;
        if (i < 2 && animated &&
            (m.clip != zb_last_motion[i].clip || m.frame != zb_last_motion[i].frame)) {
            ++zb_anim_changes[i];
            zb_last_motion[i] = m;
        }
    }
    if (!latest_tick) return 1;
    const bool have_equipment = zb_received_tick[1] && zb_received_tick[1] >= zb_last_freeze;
    if (have_equipment) zb_present_equipment(&zb_equipment);
    if (!frozen) grdObjAnim();
    ZoidAllMat();
    const bool have_trails = zb_expected_ribbons && zb_ribbons.tick && zb_ribbons.tick >= zb_last_freeze;
    if (have_equipment) zb_present_weapons(&zb_equipment, have_trails ? &zb_ribbons : nullptr);
    else zb_present_weapon_mounts();
    if (zb_sim_trace >= 3 && have_equipment) {
        zb_trace_mounts(zb_received_tick[1], have_trails ? zb_ribbons.tick : 0);
        zb_trace_actions(zb_received_tick[1]);
    }
    if (frozen) {
        gameTime = zb_hud.timer;
        gameStartF = zb_hud.start;
        gameStartTm = zb_hud.intro_tick;
        return 1;
    }
    ++zb_visual_ticks;
    if (const ZbHud *h = zb_join_hud()) {
        /* Only the renderer's intro phase; never run the start transition. */
        if (h->start == 1 && gameStartTm < 60 && h->intro_tick >= 60)
            zdVoiceSc(&Zoid[zb_local_voice_slot()], 2);
        gameTime = h->timer;
        gameStartF = h->start;
        gameStartTm = h->intro_tick;
        if (zb_sim_trace)
            OSReport("SIM applied %u %u %u %d %d %d %08x\n", attempt, zb_hud_tick,
                     combat_player(), gameTime, gameStartF, gameStartTm,
                     zb_hash(h, sizeof *h));
        const int local_slot = combat_slot(combat_player());
        if (zb_sim_trace >= 2)
            OSReport("SIM health %u %d %d\n", zb_hud_tick, local_slot, h->hp);
        zb_present_target(local_slot, h->target);
    }
    for (int i = 0; i < sCamNN; ++i) {
        camTmp = &sCamera[i];
        bool snap = false;
        for (unsigned slot = 0; slot < ZOIDS_NET_MAX_SLOTS; ++slot)
            if (camTmp->zoid == &Zoid[slot]) snap = zb_pose[slot].snap_camera;
        if (gameStartF == 1) camOnStart(camTmp);
        else if (snap && PORT_IS_VS3) {
            sCameraFollow_vs3(reinterpret_cast<CameraState2 *>(camTmp), 1);
            if (zb_sim_trace) OSReport("SIM camera snap %u %u %d\n", attempt, latest_tick, i);
        } else sCameraON(camTmp);
    }
    for (auto &pose : zb_pose) pose.snap_camera = false;
    if (!story_combat()) zoids_update_dead_camera();
    camTmp = sCamera;
    zb_fx_play(latest_tick);
    zb_update_effects();
    sCameraShadowAll();
    if (numActiveGenerators && numActiveParticles) {
        if (!zb_fx_dash_reported && zb_fx_dash && zb_visual_ticks - zb_fx_dash_at <= 12) {
            OSReport("ZOIDS BATTLE: join vfx dash tick=%u started=%u emitters=%u particles=%u\n",
                     latest_tick, zb_fx_dash, (unsigned)numActiveGenerators, (unsigned)numActiveParticles);
            zb_fx_dash_reported = true;
        }
        if (!zb_fx_shot_reported && zb_fx_shot && shots && zb_visual_ticks - zb_fx_shot_at <= 12) {
            OSReport("ZOIDS BATTLE: join vfx shot tick=%u started=%u emitters=%u particles=%u\n",
                     latest_tick, zb_fx_shot, (unsigned)numActiveGenerators, (unsigned)numActiveParticles);
            zb_fx_shot_reported = true;
        }
    }
    sDispAnim();
    if (story_combat()) {
        if (latest_tick >= zb_replica_report_tick + 120) {
            OSReport("LAN: mission replica tick=%u zoids=%d shots=%d hud=%u ammo=%d\n",
                     latest_tick, alive, shots, zb_hud_tick, zb_hud.ammo);
            zb_replica_report_tick = latest_tick;
        }
        return 1;
    }
    if (final || latest_tick >= zb_replica_report_tick + 120) {
        OSReport("ZOIDS BATTLE: join replica tick=%u zoids=%d shots=%d "
                 "pose_rx=%u shots_rx=%u zero_hp=%04x\n", latest_tick, alive, shots,
                 zb_pose_rx_count, zb_shots_rx_count, zero_hp);
        zb_replica_report_tick = latest_tick;
        OSReport("ZOIDS BATTLE: join vfx tick=%u events=%u steps=%u dash=%u shot=%u "
                 "emitters=%u particles=%u\n", latest_tick, zb_fx_replayed, zb_fx_steps,
                 zb_fx_dash, zb_fx_shot, (unsigned)numActiveGenerators, (unsigned)numActiveParticles);
        float body[2], mount[2];
        const int w0 = zb_weapon_distances(0, &body[0], &mount[0]);
        const int w1 = zb_weapon_distances(1, &body[1], &mount[1]);
        OSReport("ZOIDS BATTLE: join visual tick=%u matrices=%u anim=%u,%u clip=%d,%d "
                 "weapons=%d,%d body=%.3f,%.3f mount=%.3f,%.3f "
                 "hud_tick=%u pilot=%d hp=%d/%d ammo=%d selected=%d lock=%d radar=%x\n",
                 latest_tick, zb_visual_ticks, zb_anim_changes[0], zb_anim_changes[1],
                 zb_last_motion[0].clip, zb_last_motion[1].clip, w0, w1,
                 body[0], body[1], mount[0], mount[1], zb_hud_tick, combat_player(),
                  zb_hud.hp, zb_hud.max_hp, zb_hud.ammo, zb_hud.selected,
                  zb_hud.lock_count, zb_hud.radar_visible);
        zb_report_hud("join", latest_tick, zoids_lobby_player(), zb_hud);
    }
    return 1;
}

static int mission_capture_hud(int role, u32 attempt, u32 tick,
                               MissionHud *out)
{
    (void)role;
    (void)attempt;
    (void)tick;
    (void)out;
    return 0;
}

static int M()
{
    return net_mission_active() && GameMode.game_type == 4;
}
static int mission_host_guard();

void mission_reset_origins(void)
{
    if (!M()) return;
    for (int slot = 0; slot < 16; ++slot) {
        mission_origins[slot].source = MISSION_ORIGIN_EMPTY;
        mission_origins[slot].source_id = 0xffffffffu;
        mission_origins[slot].generation = 1;
    }
}

void mission_origin(int slot, u8 source, u32 source_id)
{
    if (!M() || slot < 0 || slot >= 16 ||
        source < MISSION_ORIGIN_HUMAN || source > MISSION_ORIGIN_GENE)
        return;
    mission_origins[slot].source = source;
    mission_origins[slot].source_id = source_id;
}

MissionIdentity mission_identity(int slot)
{
    MissionIdentity empty = { MISSION_ORIGIN_EMPTY, 0xffffffffu, 1 };
    if (!M() || slot < 0 || slot >= 16) return empty;
    return mission_origins[slot];
}

void mission_bump_generation(int slot)
{
    if (!mission_host_guard() || slot < 0 || slot >= 16) return;
    if (mission_origins[slot].generation != 0xffffffffu)
        mission_origins[slot].generation++;
}

/* Keep disabled until the attempt protocol is validated and versioned (07s). */
int net_mission_flow_enabled(void)
{
    return 0;
}

/* Transport records the event once; the receive call returns -1 to its caller. */
static int mission_transport_timeout;
void net_mission_timed_out(void)
{
    mission_transport_timeout = 1;
}

/* Attempt-control wire contract. Kept separate from the legacy snapshot epoch
   until the new flow is explicitly enabled and consumed. */
struct Control {
    u32 attempt, tick, input_ack, timer;
    u8 phase, result, reason;
    u32 result_tick, next_attempt;
};
struct Reply {
    u32 attempt;
    u8 tag;
    u32 result_tick;
};
enum MissionReplyTag { MISSION_READY, MISSION_ACK_RESULT, MISSION_ACK_CLOSE };
static_assert(sizeof(Control) == 28 && sizeof(Reply) == 12,
              "mission control layout");
static struct {
    u32 attempt, tick, sent_tick, input_ack, timer;
    u32 result_tick, next_attempt;
    u8 phase, result, reason;
    int open, terminal_applied, ready, close_acked;
    long long deadline;
} control_state;
static Control host_control;
static u32 arena_attempt;
static int arena_ready, arena_exit_taken;
static u32 retry_exit_granted;
static u32 retry_load_consumed;
/* Wall time: protocol deadlines must run while simulation tick is frozen. */
static const long long MISSION_PHASE_TIMEOUT = 10 * 40500000LL;
static const long long MISSION_LOAD_TIMEOUT = 60 * 40500000LL;
void mission_reset_input(u32 attempt);

static void mission_host_start(u32 attempt)
{
    host_control = {};
    control_state = {};
    host_control.attempt = attempt;
    host_control.phase = MISSION_INICIO;
    host_control.timer = gameTime;
    control_state.deadline = port_ticks() + MISSION_LOAD_TIMEOUT;
}

void mission_arena_begin(void)
{
    if (!M() || !net_mission_flow_enabled()) return;
    arena_attempt = retry_load_consumed ? retry_load_consumed : 1;
    arena_ready = arena_exit_taken = 0;
    mission_reset_samples(arena_attempt);
    mission_reset_input(arena_attempt);
}

void mission_arena_ready(void)
{
    if (!M() || !net_mission_flow_enabled() || !arena_attempt || arena_ready)
        return;
    arena_ready = 1;
    if (arena_attempt != 1) net_mission_reload_grace();
    if (net_role() == NET_HOST) {
        if (arena_attempt == 1) mission_host_start(arena_attempt);
        else control_state.deadline = port_ticks() + MISSION_LOAD_TIMEOUT;
    }
}

PortMissionArena mission_arena_view(void)
{
    PortMissionArena view = { 0, 0, MISSION_WAIT, 0 };
    if (!M() || !net_mission_flow_enabled() || !arena_ready ||
        arena_exit_taken) return view;
    if (net_role() == NET_HOST && host_control.attempt == arena_attempt) {
        view.attempt = host_control.attempt;
        view.timer = host_control.timer;
        view.phase = (PortMissionPhase)host_control.phase;
        view.host_can_step = control_state.ready && !mission_transport_timeout &&
                             view.phase <= MISSION_COMBATE;
    } else if (net_role() == NET_JOIN && control_state.open &&
               control_state.attempt == arena_attempt) {
        view.attempt = control_state.attempt;
        view.timer = control_state.timer;
        view.phase = (PortMissionPhase)control_state.phase;
    }
    return view;
}

struct MissionResultView {
    u32 attempt, result_tick;
    u8 result, reason;
};

int mission_result_view(struct MissionResultView *view)
{
    if (!view || net_mission() != 21 || net_role() == NET_OFF ||
        GameMode.game_type != 4 || GameMode.map != 21)
        return 0;
    const Control *terminal = 0;
    if (net_role() == NET_HOST && host_control.result_tick)
        terminal = &host_control;
    else if (net_role() == NET_JOIN && control_state.open &&
             control_state.result_tick &&
             control_state.phase >= MISSION_RESULTADO)
        terminal = 0;
    else
        return 0;
    view->attempt = terminal ? terminal->attempt : control_state.attempt;
    if (view->attempt != arena_attempt) return 0;
    view->result_tick = terminal ? terminal->result_tick : control_state.result_tick;
    view->result = terminal ? terminal->result : control_state.result;
    view->reason = terminal ? terminal->reason : control_state.reason;
    return 1;
}

static int mission_host_guard()
{
    return net_role() == NET_HOST && M();
}

void mission_latch_end(u8 result, u8 reason)
{
    if (!mission_arena_view().host_can_step || result == 0 ||
        result > 3 || reason > 7) return;
    host_control.phase = MISSION_RESULTADO;
    host_control.result = result;
    host_control.reason = reason;
    /* Stamped with the just-completed simulation tick by mission_host_control. */
    control_state.deadline = port_ticks() + MISSION_PHASE_TIMEOUT;
}

bool mission_accept_reply(const Reply &r)
{
    if (!mission_host_guard() || !arena_ready || arena_exit_taken)
        return false;
    if (host_control.phase == MISSION_REINTENTO && r.tag == MISSION_READY &&
        arena_attempt == host_control.next_attempt && r.attempt == arena_attempt &&
        r.result_tick == host_control.result_tick) {
        /* The peer loaded next. Publish Inicio(next) but wait for an ACK of
           that Inicio (Ready with result_tick=0) before either intro or shots. */
        mission_host_start(arena_attempt);
        return true;
    }
    if (r.attempt != host_control.attempt) return false;
    switch (r.tag) {
    case MISSION_READY:
        if (host_control.phase != MISSION_INICIO || r.result_tick != 0)
            return false;
        control_state.ready = 1;
        break;
    case MISSION_ACK_RESULT:
        if (host_control.phase != MISSION_RESULTADO || !host_control.result_tick ||
            r.result_tick != host_control.result_tick) return false;
        if (!control_state.terminal_applied) {
            control_state.terminal_applied = 1;
            control_state.deadline = port_ticks() + MISSION_PHASE_TIMEOUT;
        }
        break;
    case MISSION_ACK_CLOSE:
        if (host_control.phase != MISSION_CIERRE ||
            r.result_tick != host_control.result_tick) return false;
        control_state.close_acked = 1;
        break;
    default:
        return false;
    }
    return true;
}

static void mission_send_control()
{
    net_send_message((const u8 *)&host_control, sizeof host_control,
                     NET_MISSION_CONTROL);
}

void mission_host_control(u32 tick, u32 applied, u32 timer, int start)
{
    if (!mission_host_guard() || !control_state.ready ||
        host_control.attempt != arena_attempt || tick <= host_control.tick ||
        tick > 0x7fffffffU || applied > tick || timer > 0x7fffffffU)
        return;
    host_control.tick = tick;
    host_control.input_ack = applied;
    host_control.timer = timer;
    if (host_control.phase == MISSION_INICIO && !start)
        host_control.phase = MISSION_COMBATE;
    if (host_control.phase == MISSION_RESULTADO && !host_control.result_tick)
        host_control.result_tick = tick;
    mission_send_control();
}

void mission_host_poll(u16 pressed)
{
    if (!mission_host_guard() || !arena_ready || !host_control.attempt ||
        mission_transport_timeout) return;
    const long long now = port_ticks();
    const bool expired = now >= control_state.deadline;
    const bool decision = host_control.phase == MISSION_RESULTADO &&
                          control_state.terminal_applied && (pressed & 0x300);
    if (!expired && decision && (pressed & 0x100) && !(pressed & 0x200) &&
        host_control.attempt < 0xfffffff0u) {
        host_control.phase = MISSION_REINTENTO;
        host_control.next_attempt = host_control.attempt + 1;
        control_state.deadline = now + MISSION_LOAD_TIMEOUT;
    } else if ((host_control.phase == MISSION_INICIO && !control_state.ready && expired) ||
               (host_control.phase == MISSION_REINTENTO && expired) ||
               (host_control.phase == MISSION_RESULTADO && (expired || decision))) {
        host_control.phase = MISSION_CIERRE;
        host_control.next_attempt = 0;
        control_state.deadline = now + MISSION_PHASE_TIMEOUT;
    }
    if (!mission_arena_view().host_can_step)
        mission_send_control();
}

int mission_take_arena_exit(void)
{
    if (!M() || !net_mission_flow_enabled() || !arena_ready || arena_exit_taken)
        return 0;
    const bool host = net_role() == NET_HOST;
    const u8 phase = host ? host_control.phase : control_state.phase;
    const u32 next = host ? host_control.next_attempt : control_state.next_attempt;
    if (!mission_transport_timeout) {
        if (phase == MISSION_REINTENTO && next == arena_attempt + 1 &&
            next > retry_load_consumed) {
            retry_exit_granted = next;
        } else if (phase != MISSION_CIERRE ||
                   (!(host && control_state.close_acked) &&
                    port_ticks() < control_state.deadline)) {
            return 0;
        }
    }
    arena_exit_taken = 1;
    return 1;
}

/* Hand off the reload only after game0 left through its normal teardown. */
int mission_take_retry(void)
{
    if (!M() || !net_mission_flow_enabled() || !retry_exit_granted) return 0;
    retry_load_consumed = retry_exit_granted;
    retry_exit_granted = 0;
    return 1;
}

bool mission_accept_control(const Control &c)
{
    if (net_role() != NET_JOIN || !M() || !arena_ready || arena_exit_taken)
        return false;
    const u32 max_attempt = 0xfffffff0u;
    const u32 max_timer = 0x7fffffffu; /* bounded signed mission-frame range */
    if (c.attempt < 1 || c.attempt > max_attempt || c.tick > 0x7fffffffu ||
        c.input_ack > control_state.sent_tick || c.timer > max_timer ||
        c.phase > MISSION_CIERRE || c.result > 3 || c.reason > 7 ||
        c.result_tick > 0x7fffffffu || c.next_attempt > max_attempt)
        return false;

    const bool terminal = c.phase >= MISSION_RESULTADO;
    const bool new_attempt = !control_state.open ||
                             c.attempt != control_state.attempt;
    if (new_attempt) {
        if (c.phase != MISSION_INICIO || c.attempt != arena_attempt ||
            c.input_ack != 0) return false;
        if (control_state.open) {
            if (control_state.phase != MISSION_REINTENTO ||
                c.attempt != control_state.next_attempt) return false;
        } else if (c.attempt != 1) return false;
    } else {
        if (c.tick < control_state.tick || c.input_ack < control_state.input_ack ||
            c.phase < control_state.phase || c.timer > control_state.timer)
            return false;
        if (control_state.phase >= MISSION_RESULTADO &&
            (c.result_tick != control_state.result_tick ||
             c.result != control_state.result || c.reason != control_state.reason ||
             c.timer != control_state.timer ||
             (c.phase == control_state.phase &&
              c.next_attempt != control_state.next_attempt))) return false;
    }
    const bool empty_result = !c.result_tick && !c.result && !c.reason;
    if (terminal && (c.phase != MISSION_CIERRE || !empty_result)) {
        if (!c.result || !c.result_tick || c.result_tick > c.tick) return false;
    } else if (!empty_result) {
        return false;
    }
    if (c.phase == MISSION_REINTENTO ? c.next_attempt != c.attempt + 1
                                    : c.next_attempt != 0) return false;

    /* Duplicate Cierre requests another ACK, not another linger window. */
    if (c.phase == MISSION_CIERRE && control_state.phase != MISSION_CIERRE)
        control_state.deadline = port_ticks() + MISSION_PHASE_TIMEOUT;
    if (new_attempt) control_state.sent_tick = 0;
    control_state.attempt = c.attempt;
    control_state.tick = c.tick;
    control_state.input_ack = c.input_ack;
    control_state.timer = c.timer;
    control_state.phase = c.phase;
    control_state.open = 1;
    control_state.result_tick = c.result_tick;
    control_state.result = c.result;
    control_state.reason = c.reason;
    control_state.next_attempt = c.next_attempt;
    return true;
}

/* Byte-oriented poll boundary: only a fully accepted control produces an
   acknowledgement/reply. The wire structs remain private to this module. */
int port_net_mission_control_rx(const u8 *data, int length, u8 *reply,
                               int *reply_length)
{
    if (reply_length) *reply_length = 0;
    if (!data || !reply || !reply_length || length != (int)sizeof(Control))
        return 0;
    Control c;
    memcpy(&c, data, sizeof c);
    if (!mission_accept_control(c)) return 0;
    Reply r = {};
    r.attempt = c.attempt;
    r.result_tick = c.result_tick;
    if (c.phase == MISSION_INICIO) r.tag = MISSION_READY;
    else if (c.phase == MISSION_REINTENTO && arena_attempt == c.next_attempt) {
        r.attempt = c.next_attempt;
        r.tag = MISSION_READY;
    } else if (c.phase == MISSION_RESULTADO || c.phase == MISSION_REINTENTO)
        r.tag = MISSION_ACK_RESULT;
    else if (c.phase == MISSION_CIERRE) r.tag = MISSION_ACK_CLOSE;
    else return 1; /* Accepted Combate renews RX even without a reply. */
    memcpy(reply, &r, sizeof r);
    *reply_length = sizeof r;
    return 1;
}

int port_net_mission_reply_rx(const u8 *data, int length)
{
    if (!data || length != (int)sizeof(Reply)) return 0;
    Reply r;
    memcpy(&r, data, sizeof r);
    return mission_accept_reply(r) ? 1 : 0;
}

static void mission_reset_samples(u32 attempt)
{
    for (int i = 0; i < 16; ++i) {
        previous[i] = {};
        latest[i] = {};
        previous_tick[i] = latest_tick[i] = blend[i] = 0;
        have_sample[i] = 0;
        received_identity[i] = { MISSION_ORIGIN_EMPTY, 0xffffffffu, 1 };
    }
    shots_previous = {};
    shots_latest = {};
    shots_blend = 0;
    have_shots = 0;
    for (int role = 0; role < 2; ++role) {
        received_hud[role] = {};
        have_hud[role] = 0;
    }
    mission_round = attempt;
    if (M()) mission_reset_shot_ids();
}

void net_story_reset(unsigned attempt)
{
    zb_reset(attempt);
    mission_reset_samples(attempt);
}

static int mission_finite(float value)
{
    return value == value && value <= 3.402823466e+38F &&
           value >= -3.402823466e+38F;
}

int port_net_mission_receive(int kind, const u8 *data, int length)
{
    if (net_story_role()) {
        if (!data || net_role() != NET_JOIN) return 0;
        switch (kind) {
        case 5: return zb_pose_rx(data, length);
        case 6: return zb_shots_rx(data, length);
        case NET_STORY_FX: return zb_fx_rx(data, length);
        case NET_STORY_TRAILS: return receive_ribbons(data, length);
        default: return 0;
        }
    }
    if (!data || length < 0) return 0;
    const int new_flow = net_mission_flow_enabled();
    if (new_flow && (net_role() != NET_JOIN || !M() || !arena_ready ||
                     arena_exit_taken || !control_state.open ||
                     control_state.attempt != arena_attempt ||
                     control_state.phase > MISSION_RESULTADO)) return 0;
    if (kind == 9) {
        if (net_role() != NET_JOIN || !M() || !control_state.open ||
            length != (int)sizeof(MissionHud)) return 0;
        MissionHud hud;
        memcpy(&hud, data, sizeof hud);
        if (hud.attempt != control_state.attempt ||
            hud.tick > control_state.tick ||
            hud.role > NET_JOIN || hud.identity >= 16 ||
            hud.lock_kind > 2 || hud.lock_state > 1 ||
            !mission_finite(hud.lock_range) || hud.lock_range < 0.f)
            return 0;
        const MissionIdentity &identity = received_identity[hud.identity];
        if (identity.source == MISSION_ORIGIN_EMPTY ||
            identity.generation != hud.identity_generation)
            return 0;
        if (hud.lock_kind == 1 &&
            (identity.source == MISSION_ORIGIN_EMPTY ||
             identity.generation != hud.lock_generation))
            return 0;
        /* Object locks cannot be trusted until the scenario-ID validator is
           exposed; reject them rather than cache an unverifiable target. */
        if (hud.lock_kind == 2) return 0;
        if (hud.lock_kind == 0 && hud.lock_state) return 0;
        for (int i = 0; i < 6; ++i)
            if (hud.part_max[i] < 0 || hud.part_hp[i] < 0 ||
                hud.part_hp[i] > hud.part_max[i]) return 0;
        if (hud.equipment.selected_mount < -1 ||
            hud.equipment.selected_mount >= 20 ||
            hud.equipment.engaged_mount < -1 ||
            hud.equipment.engaged_mount >= 20) return 0;
        for (int m = 0; m < 20; ++m)
            for (int e = 0; e < 4; ++e)
                if (hud.equipment.ammo[m][e] < -1 ||
                    hud.equipment.ammo[m][e] > 9999) return 0;
        const int role = hud.role;
        if (have_hud[role] &&
            (hud.attempt < received_hud[role].attempt ||
             (hud.attempt == received_hud[role].attempt &&
              hud.tick <= received_hud[role].tick))) return 0;
        received_hud[role] = hud;
        have_hud[role] = 1;
        return 1;
    }
    if (kind == 6) {
        if (length != (int)sizeof(MissionShots)) return 0;
        MissionShots packet;
        memcpy(&packet, data, sizeof packet);
        if (new_flow && packet.round != control_state.attempt) return 0;
        if (!new_flow && packet.round != mission_round) return 0;
        for (int i = 0; i < NET_SHOTS; ++i) {
            const NetShot &shot = packet.shots[i];
            if (shot.id && (shot.bullet <= 0 || shot.bullet >= 130)) return 0;
            for (int j = 0; j < 3; ++j)
                if (!mission_finite(shot.pos[j]) ||
                    !mission_finite(shot.rotation[j])) return 0;
        }
        if (have_shots && packet.tick <= shots_latest.tick) return 0;
        shots_previous = have_shots ? shots_latest : packet;
        shots_latest = packet;
        shots_blend = 0;
        have_shots = 1;
        return 1;
    }
    if (kind != 5) return 0;
    const int identity_wire = net_role() == NET_JOIN &&
                              mission_identity_wire_enabled();
    if (identity_wire) {
        if (length != (int)sizeof(MissionIdentityPacket)) return 0;
    } else if (length != (int)sizeof(MissionPacket)) return 0;
    MissionIdentityPacket identity_packet = {};
    MissionPacket packet;
    if (identity_wire) {
        memcpy(&identity_packet, data, sizeof identity_packet);
        packet = identity_packet.poses;
    } else {
        memcpy(&packet, data, sizeof packet);
    }
    if (packet.part > 1 || packet.count != 8) return 0;
    if (new_flow && packet.round != control_state.attempt) return 0;
    if (!new_flow && packet.round != mission_round) return 0;
    unsigned seen = 0;
    for (int j = 0; j < packet.count; ++j) {
        const MissionSlot &slot = packet.slot[j];
        if (slot.index >= 16 || slot.index / 8 != packet.part ||
            (seen & (1u << (slot.index & 7))) || slot.alive > 1 ||
            (slot.alive && slot.gene != 255 && slot.gene >= 10)) return 0;
        seen |= 1u << (slot.index & 7);
        for (int k = 0; k < 3; ++k)
            if (!mission_finite(slot.pos[k])) return 0;
        if (!mission_finite(slot.heading)) return 0;
        if (identity_wire) {
            const MissionWireIdentity &wire = identity_packet.identity[j];
            if (wire.state > MISSION_WIRE_DEAD || wire.generation == 0)
                return 0;
            if (wire.state == MISSION_WIRE_EMPTY) {
                if (wire.source != MISSION_ORIGIN_EMPTY ||
                    wire.source_id != 0xffffffffu || slot.alive) return 0;
            } else {
                if (wire.source < MISSION_ORIGIN_HUMAN ||
                    wire.source > MISSION_ORIGIN_GENE ||
                    wire.source_id == 0xffffffffu ||
                    (wire.source == MISSION_ORIGIN_GENE && wire.source_id >= 10) ||
                    (wire.state == MISSION_WIRE_ALIVE) != (slot.alive != 0))
                    return 0;
            }
            const MissionIdentity &old = received_identity[slot.index];
            if (wire.generation < old.generation) return 0;
        }
    }
    if (seen != 0xffu) return 0;
    for (int j = 0; j < packet.count; ++j) {
        const MissionSlot &slot = packet.slot[j];
        const int i = slot.index;
        const MissionWireIdentity *wire = identity_wire
            ? &identity_packet.identity[j] : 0;
        const MissionIdentity old = received_identity[i];
        const int identity_changed = wire &&
            (wire->source != old.source || wire->source_id != old.source_id ||
             wire->generation != old.generation);
        if (have_sample[i] && packet.tick <= latest_tick[i]) continue;
        previous[i] = (!identity_changed && have_sample[i]) ? latest[i] : slot;
        previous_tick[i] = have_sample[i] ? latest_tick[i] : packet.tick;
        latest[i] = slot;
        latest_tick[i] = packet.tick;
        blend[i] = 0;
        have_sample[i] = 1;
        if (wire) {
            received_identity[i].source = wire->source;
            received_identity[i].source_id = wire->source_id;
            received_identity[i].generation = wire->generation;
            if (identity_changed) {
                previous[i] = latest[i] = slot;
                previous_tick[i] = latest_tick[i] = packet.tick;
                blend[i] = 0;
            }
        }
    }
    return 1;
}

}

void port_net_mission_send(u32 attempt, u32 tick)
{
    if (!mission_host_guard()) return;
    static u32 last_report;
    if (tick >= last_report + 600) {
        int zoids = 0, shots_alive = 0;
        for (int i = 0; i < 16; ++i)
            if (Zoid[i].joint && !Zoid[i].death_started) ++zoids;
        NetShot report_shots[NET_SHOTS] = {};
        net_capture_shots(report_shots);
        for (int i = 0; i < NET_SHOTS; ++i)
            if (report_shots[i].id) ++shots_alive;
        OSReport("LAN: mission host tick=%u zoids=%d shots=%d\n", tick,
                 zoids, shots_alive);
        last_report = tick;
    }
    const int identity_wire = mission_identity_wire_enabled();
    for (int part = 0; part < 2; ++part) {
        MissionIdentityPacket identity_packet = {};
        MissionPacket &packet = identity_packet.poses;
        packet.round = attempt;
        packet.tick = tick;
        packet.part = (u8)part;
        packet.count = 8;
        for (int j = 0; j < 8; ++j) {
            const int i = part * 8 + j;
            MissionSlot &slot = packet.slot[j];
            const ZoidState &z = Zoid[i];
            slot.index = (u8)i;
            slot.alive = z.joint != 0 && !z.death_started;
            slot.gene = identity_wire ? 255 :
                        (slot.alive ? (u8)port_net_gene_for_zoid(i) : 255);
            for (int k = 0; k < 3; ++k) slot.pos[k] = z.position[k];
            slot.heading = z.heading;
            slot.health = z.health;
            if (identity_wire) {
                const MissionIdentity origin = mission_identity(i);
                MissionWireIdentity &wire = identity_packet.identity[j];
                wire.state = !z.joint ? MISSION_WIRE_EMPTY :
                             (z.death_started ? MISSION_WIRE_DEAD :
                                                MISSION_WIRE_ALIVE);
                wire.source = wire.state == MISSION_WIRE_EMPTY
                            ? MISSION_ORIGIN_EMPTY : origin.source;
                wire.source_id = wire.state == MISSION_WIRE_EMPTY
                               ? 0xffffffffu : origin.source_id;
                wire.generation = origin.generation;
            }
        }
        static_assert(sizeof(MissionIdentityPacket) < 1152,
                      "mission identity packet must fit one datagram");
        if (identity_wire)
            net_send_message((const u8 *)&identity_packet,
                             sizeof identity_packet, 5);
        else
            net_send_message((const u8 *)&packet, sizeof packet, 5);
    }
    MissionShots shots = {};
    shots.round = attempt;
    shots.tick = tick;
    net_capture_shots(shots.shots);
    net_send_message((const u8 *)&shots, sizeof shots, 6);

    if (M() && mission_hud_wire_enabled()) {
        for (int role = NET_HOST; role <= NET_JOIN; ++role) {
            MissionHud hud = {};
            if (!mission_capture_hud(role, attempt, tick, &hud)) continue;
            hud.attempt = attempt;
            hud.tick = tick;
            hud.role = (u8)role;
            net_send_message((const u8 *)&hud, sizeof hud,
                             NET_MISSION_HUD);
        }
    }
}

/* Legacy sender remains available while the attempt flow is disabled. */
extern "C" void port_net_mission_send(u32 tick)
{
    if (story_combat()) port_net_zoids_send(mission_round, tick, 0);
    else port_net_mission_send(mission_round, tick);
}

extern "C" {
int port_net_mission_replica_step(void)
{
    /* A mission joiner is a presentation-only replica, including before the
       first authoritative sample. Never fall through to game1() as fallback. */
    if (net_role() != NET_JOIN || !M()) return 0;
    if (story_combat()) return port_net_zoids_replica_step(mission_round);
    static u32 last_report;
    if (latest_tick[0] >= last_report + 600) {
        int zoids = 0, shots_alive = 0;
        for (int i = 0; i < 16; ++i)
            if (have_sample[i] && latest[i].alive) ++zoids;
        if (have_shots)
            for (int i = 0; i < NET_SHOTS; ++i)
                if (shots_latest.shots[i].id) ++shots_alive;
        OSReport("LAN: mission replica tick=%u zoids=%d shots=%d\n",
                 latest_tick[0], zoids, shots_alive);
        last_report = latest_tick[0];
    }
    if (have_shots) {
        const u32 interval = shots_latest.tick - shots_previous.tick;
        const float t = interval && shots_blend < interval
                      ? (float)shots_blend / interval : 1.f;
        if (t < 1.f) ++shots_blend;
        net_present_shots(shots_previous.shots, shots_latest.shots, t);
    }
    for (int i = 0; i < 16; ++i) {
        ZoidState &z = Zoid[i];
        if (!have_sample[i]) continue;
        const MissionSlot &b = latest[i];
        const MissionSlot &a = previous[i];
        if (mission_identity_wire_enabled()) {
            const MissionIdentity &identity = received_identity[i];
            MissionVisualIdentity visual = {
                identity.source, identity.source_id, identity.generation
            };
            const int state = !b.alive
                ? (identity.source == MISSION_ORIGIN_EMPTY
                    ? MISSION_VISUAL_WIRE_EMPTY : MISSION_VISUAL_WIRE_DEAD)
                : MISSION_VISUAL_WIRE_ALIVE;
            if (!mission_sync_visual(i, visual, state)) continue;
            if (state == MISSION_VISUAL_WIRE_EMPTY) continue;
        } else {
            if (!z.joint && b.alive && b.gene < 10) {
                if (!port_net_spawn_gene(i, b.gene)) continue;
            } else if (z.joint && !b.alive) port_net_retire_zoid(i);
            else if (z.joint && b.alive) {
                /* Legacy layout has no generation; do not revive per snapshot. */
                if (z.death_started) port_net_revive_zoid(i);
            }
        }
        if (!z.joint) continue;
        const u32 interval = latest_tick[i] - previous_tick[i];
        const float t = interval && blend[i] < interval ? (float)blend[i] / interval : 1.f;
        if (t < 1.f) ++blend[i];
        for (int k = 0; k < 3; ++k) z.position[k] = a.pos[k] + t * (b.pos[k] - a.pos[k]);
        float dh = b.heading - a.heading;
        if (dh > 3.14159f) dh -= 6.28318f;
        if (dh < -3.14159f) dh += 6.28318f;
        z.heading = a.heading + t * dh;
        z.health = b.health;
    }
    /* Keep the received world visible without advancing combat, weapons,
       impacts, AI, mission timers, or locally-derived results. */
    ZoidAllAnim();
    ZoidAllMat();
    zb_update_effects();
    for (int i = 0; i < sCamNN; ++i) {
        camTmp = &sCamera[i];
        sCameraON(camTmp);
    }
    camTmp = sCamera;
    sDispAnim();
    return 1;
}
}
