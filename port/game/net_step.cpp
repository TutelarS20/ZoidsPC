/* Attempt-tagged snapshot sender (C++ overload of the legacy entry). */
void port_net_mission_send(unsigned int attempt, unsigned int tick);

#include "battle_commands.h"
#include "net_remote_pad_timeout.h"
#include "net_remote_pad_debug.h"
#include "../src/port_online_result.h"

extern "C" {
#include "../../src/game/main_unit_internal.h"
#include "../src/net_internal.h"
#include "../src/net_zoids.h"
#include "net_battle_internal.h"
#include "net_zoids_vfx.h"
int port_net_mission_receive(int kind, const u8 *data, int length);
int port_net_mission_control_rx(const u8 *data, int length, u8 *reply, int *reply_length);
int port_net_mission_reply_rx(const u8 *data, int length);
void port_net_mission_send(u32 tick);
void mission_host_control(u32 tick, u32 applied, u32 timer, int start);
void mission_host_poll(u16 pressed);
void zb_step_cloak(void);
void zb_debug_defense(unsigned tick);
void zb_debug_pressure(unsigned tick);
void zoids_pause_pad(PortPad *out);

/* Little-endian IEEE binary32 (Windows x64). Only fixed width
   scalars, never engine structs. These size checks cover the full layout. */
using Sample = BattleSample;
static BattleCommands commands;
struct Input { u32 round; Sample recent[4]; };
struct Pilot { float pos[3], heading; int health; NetEquipment equipment; };
struct State { u32 round, tick, ack; Pilot pilot[4]; int timer, start, end, winner; NetShot shots[NET_SHOTS]; };
static_assert(sizeof(Input)==52 && sizeof(State)==1148, "LAN v5 layout");
static Sample history[64];
static PortPad pads[ZOIDS_PARTY_CAPACITY];
static u32 round_id, sequence, applied, tick;
static u32 mission_input_attempt;
static u16 mission_held_buttons, mission_previous_buttons;
static int active, age, blend;
extern u16 numActiveGenerators, numActiveParticles;
static bool reported_shot_fx;
static State last, previous;
struct ZbInputWire {
    u32 attempt, seq;
    PortPad pad;
};
static NetRemotePadTimeout zb_remote_pad[ZOIDS_PARTY_CAPACITY];
static u32 zb_local_seq, zb_tick;
static u32 zb_reset_attempt;

static void zb_reset_input(u32 attempt)
{
    zb_reset_attempt = attempt;
    for (auto &remote : zb_remote_pad) remote = {};
    for (auto &pad : pads) pad = {};
    zb_local_seq = zb_tick = 0;
    port_net_zoids_reset(attempt);
}

void port_net_zoids_reset_step(void) { zb_reset_input(0); }

u32 port_net_zoids_flush_pause(u32 attempt)
{
    // Normal snapshots cover even ticks. Do not advance time, capture a
    // fictitious final tick or resend effects already sent on even ticks.
    if (attempt != zb_reset_attempt) return 0;
    if (zb_tick & 1) port_net_zoids_send(attempt, zb_tick, 0);
    return zb_tick;
}

void port_net_zoids_send_final_frame(void)
{
    ZoidsNetPrepare attempt;
    if (zoids_lobby_attempt(&attempt, 0))
        port_net_zoids_send(attempt.attempt_id, zb_tick + 1, 1);
}

extern "C" int port_net_zoids_message(unsigned sender, int kind, const u8 *data, int length)
{
    if (sender >= zoids_lobby_player_count() || sender == (unsigned)zoids_lobby_player()) return 0;
    if (kind == ZOIDS_MSG_VFX && sender == ZOIDS_HOST)
        return port_net_zoids_receive(kind, data, length);
    if (!net_zoids_arena_active()) return 0;
    if (sender == ZOIDS_HOST)
        return port_net_zoids_receive(kind, data, length);
    if (zoids_lobby_player() != ZOIDS_HOST || kind != ZOIDS_MSG_INPUT || length != (int)sizeof(ZbInputWire)) return 0;
    ZoidsNetPrepare prepare = {};
    ZbInputWire wire;
    memcpy(&wire, data, sizeof wire);
    if (!zoids_lobby_attempt(&prepare, 0) || wire.attempt != prepare.attempt_id ||
        (wire.pad.buttons & 0x1000)) return 0;
    if (zb_reset_attempt != prepare.attempt_id) zb_reset_input(prepare.attempt_id);
    return zb_remote_pad[sender].accept(wire.seq, wire.pad);
}

/* Isolated from the VS round counter; called at the mission arena boundary. */
void mission_reset_input(u32 attempt)
{
    if (net_mission() != 21 || net_role() == NET_OFF ||
        GameMode.game_type != 4 || GameMode.map != 21 ||
        attempt == 0 || attempt > 0xfffffff0u) return;
    tick = sequence = applied = 0;
    for (Sample &sample : history) sample = {};
    age = active = 0;
    pads[0] = pads[1] = {};
    PortPad local = {};
    if (net_role() == NET_HOST) port_pad_read(0, &local);
    mission_held_buttons = mission_previous_buttons = local.buttons;
    mission_input_attempt = attempt;
}

void net_story_reset_rounds(void)
{
    round_id = active = 0;
    for (Sample &sample : history) sample = {};
}

void net_new_round(void)
{
    ++round_id;
    commands = {};
    for (auto &sample : history) sample = {};
    reported_shot_fx = false;
    sequence = applied = tick = 0;
    age = blend = active = 0;
    last = previous = {};
    pads[0] = pads[1] = {};
}

static void report(const char *role, const State &s)
{
    static int bullet_seen[130], winner;
    if (port_dbg_int("sim_trace")) {
        // State is zero-initialized by the host. Hash the same wire bytes
        // before interpolation, never pointers or local presentation data.
        unsigned hash = 2166136261u;
        const auto *bytes = (const u8 *)&s;
        for (unsigned i = 0; i < sizeof s; ++i) hash = (hash ^ bytes[i]) * 16777619u;
        OSReport("SIM %s round=%u tick=%u ack=%u state=%08x timer=%d win=%d\n",
                 role, s.round, s.tick, s.ack, hash, s.timer, s.winner);
    }
    if (s.shots[0].id && s.shots[0].bullet > 0 && s.shots[0].bullet < 130 &&
        !bullet_seen[s.shots[0].bullet]++)
        OSReport("LAN: %s projectile=%d tick=%u\n", role,s.shots[0].bullet,s.tick);
    if (s.tick % 120 == 0 || winner != s.winner) {
        OSReport("LAN: %s tick=%u ack=%u hp=%d/%d win=%d ammo2=%d/%d round=%u\n",
                 role,s.tick,s.ack,s.pilot[0].health,s.pilot[1].health,s.winner,
                 s.pilot[1].equipment.ammo[0],s.pilot[1].equipment.ammo[1],s.round);
        winner = s.winner;
    }
}

int net_step_pad(int channel, PortPad *pad)
{
    if (!active || (net_story_role() && !net_role())) return 0;
    const unsigned count = net_zoids_arena_active() ? zoids_lobby_player_count() : 2;
    if ((unsigned)channel >= count) return 0;
    *pad = pads[channel];
    return 1;
}

MissionReason mission_human_defeat(void)
{
    if (net_role() != NET_HOST || net_mission() != 21 ||
        GameMode.game_type != 4 || GameMode.map != 21)
        return MissionReason_None;
    const int host = port_net_mission_player_zoid(NET_HOST);
    const int join = port_net_mission_player_zoid(NET_JOIN);
    if (host < 0 || host >= 16 || join < 0 || join >= 16 || host == join)
        return MissionReason_InvalidRoster;
    const int host_down = !Zoid[host].joint || Zoid[host].death_started;
    const int join_down = !Zoid[join].joint || Zoid[join].death_started;
    if (host_down && join_down) return MissionReason_BothDown;
    if (host_down) return MissionReason_HostDown;
    if (join_down) return MissionReason_JoinDown;
    return MissionReason_None;
}

int port_net_mission_defeat(void)
{
    return mission_human_defeat() != MissionReason_None;
}

static int mission_poll(void)
{
    const int role = net_role();
    /* No legacy State/input packet is authoritative in the attempt protocol.
       07i must provide attempt-tagged input before input can be admitted. */
    pads[0] = pads[1] = {};
    for (int i = 0; i < 32; ++i) {
        u8 payload[1152], reply[12];
        int kind = 0, reply_length = 0;
        const int n = net_receive_message(payload, sizeof payload, &kind);
        if (n <= 0) break;
        int accepted = 0;
        if (kind == NET_MISSION_CONTROL && role == NET_JOIN) {
            accepted = port_net_mission_control_rx(payload, n, reply,
                                                   &reply_length);
            if (accepted && reply_length)
                net_send_message(reply, reply_length, NET_MISSION_REPLY);
        } else if (kind == NET_MISSION_REPLY && role == NET_HOST) {
            accepted = port_net_mission_reply_rx(payload, n);
        } else if (kind == NET_MISSION_HUD && role == NET_JOIN &&
                   n <= NET_MISSION_HUD_MAX) {
            /* 10d validates exact layout and correlation before RX is renewed. */
            accepted = port_net_mission_receive(kind, payload, n);
        } else if ((kind == 5 || kind == 6) && role == NET_JOIN) {
            /* Snapshot receiver validates direction, format and active attempt. */
            accepted = port_net_mission_receive(kind, payload, n);
        }
        if (accepted) net_mission_commit_rx();
        /* In particular, discard kind 3 (VS State/input), even if its round
           happens to look current. */
    }
    active = 0;
    if (role == NET_HOST) {
        PortPad local = {};
        port_pad_read(0, &local);
        const u16 pressed = local.buttons & ~mission_previous_buttons;
        mission_previous_buttons = local.buttons;
        mission_held_buttons &= local.buttons;
        mission_host_poll(pressed);
        if (mission_arena_view().host_can_step) {
            active = 1;
            local.buttons &= 0xfff & ~mission_held_buttons; /* no START or carried presses */
            pads[0] = local;
        }
    }
    return 0;
}

int port_net_before_step(void)
{
    if (net_zoids_arena_active()) {
        ZoidsNetPrepare attempt = {};
        if (!zoids_lobby_attempt(&attempt, 0)) return 0;
        if (zb_reset_attempt != attempt.attempt_id)
            zb_reset_input(attempt.attempt_id);
        PortPad local = {};
        zoids_pause_pad(&local);
        local.buttons &= 0xfff;
        port_zoids_filter_dead_pad(zoids_lobby_player(), &local);
        if (zoids_lobby_player() != ZOIDS_HOST) {
            ZbInputWire wire = {attempt.attempt_id, ++zb_local_seq, local};
            if (!zb_debug_drop_remote_pad(wire.seq))
                net_menu_session_send((const u8 *)&wire, sizeof wire, ZOIDS_MSG_INPUT);
            active = 0;
        } else {
            pads[ZOIDS_HOST] = local;
            const unsigned count = zoids_lobby_player_count();
            for (unsigned player = 1; player < count; ++player) {
                auto &remote = zb_remote_pad[player];
                pads[player] = remote.step();
                port_zoids_filter_dead_pad(player, &pads[player]);
                if (player == ZOIDS_JOIN)
                    zb_debug_trace_remote_pad(zb_tick, remote.sequence(), pads[player]);
            }
            active = 1;
        }
        return 0;
    }
    const int role = net_role();
    if (!role) return 0;
    if (net_story_role() == NET_HOST && !applied) net_story_offer();
    const int mission_online = net_mission() == 21 && role != NET_OFF &&
                               GameMode.game_type == 4 && GameMode.map == 21;
    if (mission_online && net_mission_flow_enabled())
        return mission_poll();
    active = 1;
    PortPad local = {};
    port_pad_read(0, &local);
    local.buttons &= 0xfff; /* START would pause one machine only */
    if (role == NET_JOIN) {
        ++sequence;
        history[sequence % 64] = {sequence,local};
        Input msg = {};
        msg.round = round_id;
        for (u32 i = 0; i < 4 && i < sequence; ++i)
            msg.recent[i] = history[(sequence-i)%64];
        net_send((const u8 *)&msg, sizeof msg);
        pads[1] = local;
    } else {
        pads[0] = local;
    }
    bool announce_round = false;
    for (int i = 0; i < 32; ++i) {
        union { Input input; State state; u8 payload[1152]; } msg;
        int kind = 0;
        int n = net_receive_message((u8 *)&msg, sizeof msg, &kind);
        if (!n) break;
        if (net_mission_active() && role == NET_JOIN) {
            if (net_story_role() && kind == 3 && net_story_result((const u8 *)&msg, n))
                return 1;
            if (kind == 5 || kind == 6 || kind == NET_STORY_FX || kind == NET_STORY_TRAILS)
                port_net_mission_receive(kind, (const u8 *)&msg, n);
            continue; /* Mission clients ignore combat State packets. */
        }
        if (kind != 3) continue;
        if (role == NET_HOST && n == sizeof(Input)) {
            if (msg.input.round == round_id) {
                for (const Sample &s : msg.input.recent) commands.offer(s);
            } else if (!applied && !net_mission_active() && round_id > 1 &&
                       msg.input.round == round_id - 1) {
                announce_round = true;
            }
        } else if (role == NET_JOIN && n == sizeof(State)) {
            if (msg.state.round == round_id+1) {
                active = 0;
                if (net_coop()) {
                    winF = last.winner;
                    GameMode.win = winF == 1 ? 2 : 3;
                } else {
                    GameMode.win = last.winner == 1 ? 2 : 3;
                }
                return 1;
            }
            if (msg.state.round != round_id || msg.state.tick <= last.tick ||
                msg.state.ack < last.ack ||
                msg.state.ack > sequence) continue;
            if (msg.state.start < 0 || msg.state.start > 2 ||
                msg.state.end < 0 || msg.state.end > 13 ||
                msg.state.winner < 0 || msg.state.winner > 3) continue;
            previous = last.tick ? last : msg.state;
            last = msg.state;
            blend = 0;
            report("replica", last);
        }
    }
    const Sample pending = commands.take();
    // Classic clients leave the results on observing the next epoch.
    // Repeat the notice on stale input until the peer switches rounds.
    // Tick zero cannot enter the interpolation history.
    if (announce_round && !pending.seq) {
        State notice = {};
        notice.round = round_id;
        net_send((const u8 *)&notice, sizeof notice);
    }
    if (pending.seq) {
        pads[1] = pending.pad;
        applied = pending.seq;
        age = 0;
    } else if (role == NET_HOST && ++age > 5) pads[1] = {};
    return 0;
}

int port_net_waiting_for_input(void)
{
    return net_role() == NET_HOST && !applied &&
           (net_story_role() || !net_mission_active());
}

int port_net_replica_step(void)
{
    active = 0;
    if (net_role() != NET_JOIN) return 0;
    if (net_mission_active()) {
        port_net_mission_replica_step();
        return 1;
    }
    if (!last.tick) return 1;
    /* Render one snapshot interval behind, without extrapolating the rival. */
    u32 interval = last.tick - previous.tick;
    float t = interval && (u32)blend < interval ? (float)blend/interval : 1.f;
    if (t < 1.f) ++blend;
    unsigned started = 0;
    net_present_shots(previous.shots, last.shots, t, &started);
    const int NET_PILOTS = net_coop() ? 4 : 2;
    for (int i = 0; i < NET_PILOTS; ++i) {
        ZoidState &z = Zoid[i];
        const Pilot &a = previous.pilot[i], &b = last.pilot[i];
        for (int j = 0; j < 3; ++j)
            z.position[j] = i == 1 ? b.pos[j] : a.pos[j] + t*(b.pos[j]-a.pos[j]);
        float dh = b.heading-a.heading;
        if (dh > 3.14159f) dh -= 6.28318f;
        if (dh < -3.14159f) dh += 6.28318f;
        z.heading = i == 1 ? b.heading : a.heading + t*dh;
        z.health = b.health;
        net_equipment(i, &last.pilot[i].equipment, 1);
    }
    /* Small movement-only predictor. Always rebase on the official pose;
       never replay fire buttons or predict a hit. Bound the disconnect horizon. */
    if (!last.start && !last.end && sequence-last.ack < 64) {
        ZoidState &z = Zoid[1];
        for (u32 i = last.ack+1; i <= sequence && i-last.ack <= 8; ++i) {
            const PortPad &pad = history[i%64].pad;
            z.heading += .00035f * pad.stick_x;
            z.position[0] += sinf(z.heading)*.035f*pad.stick_y;
            z.position[2] += cosf(z.heading)*.035f*pad.stick_y;
        }
    }
    gameTime = last.timer;
    gameStartF = last.start;
    gameEndF = last.end >= 4 ? 5 : last.end;
    winF = last.winner;
    ZoidAllAnim();
    ZoidAllMat();
    zb_update_effects();
    if (!reported_shot_fx && started && numActiveGenerators && numActiveParticles) {
        OSReport("LAN: replica shot fx tick=%u started=%u emitters=%u particles=%u\n",
                 last.tick, started, (unsigned)numActiveGenerators, (unsigned)numActiveParticles);
        reported_shot_fx = true;
    }
    for (int i=0; i<2; ++i) {
        camTmp = &sCamera[i];
        if (gameStartF == 1) camOnStart(camTmp);
        else sCameraON(camTmp);
    }
    camTmp = sCamera;
    sDispAnim();
    return 1;
}

void port_net_after_step(void)
{
    active = 0;
    if (net_zoids_arena_active() && zoids_lobby_player() == 0) {
        ++zb_tick;
        zb_step_cloak();
#ifdef ENABLE_DEBUG_MENU
        if (zoids_battle_debug_active() && port_dbg_int("weapon_probe") == 6)
            zb_debug_defense(zb_tick);
        if (zoids_battle_debug_active() && port_dbg_int("net_pressure"))
            zb_debug_pressure(zb_tick);
        // Exercise the native low-HP EX gate without waiting for incoming fire.
        if (zb_tick == 302 && zoids_battle_debug_active() && port_dbg_int("weapon_probe")) {
            Zoid[0].health = Zoid[0].max_health / 4;
            // Place the two B005 CPU targets in front of the first two pilots.
            for (int i = 0; i < 2; ++i) {
                // Keep the shield pilot clear and isolate the cloak from friendly fire.
                if ((!i && port_dbg_int("weapon_probe") == 6) ||
                    (i && port_dbg_int("weapon_probe") == 2 && zoids_lobby_player_count() == 4)) continue;
                auto &target = Zoid[3 + i * 2];
                if (!target.joint || !Zoid[i].joint) continue;
                target.position[0] = Zoid[i].position[0] - 18.f;
                target.position[2] = Zoid[i].position[2];
            }
        }
#endif
        squad_trace_host(zb_tick);
        if (!(zb_tick & 1)) {
            ZoidsNetPrepare attempt = {};
            if (zoids_lobby_attempt(&attempt, 0))
                port_net_zoids_send(attempt.attempt_id, zb_tick, 0);
        }
        return;
    }
    const int mission_online = net_mission() == 21 &&
                               net_role() != NET_OFF &&
                               GameMode.game_type == 4 && GameMode.map == 21;
    if (mission_online && net_mission_flow_enabled()) {
        const PortMissionArena arena = mission_arena_view();
        /* Called after a simulated tick only, including the one that latched
           Resultado; the poll handles all frozen control retransmissions. */
        if (net_role() == NET_HOST && arena.attempt &&
            arena.attempt == mission_input_attempt &&
            (arena.host_can_step || arena.phase == MISSION_RESULTADO)) {
            ++tick;
            mission_host_control(tick, applied, gameTime, gameStartF);
            if (tick % 2 == 0 || arena.phase == MISSION_RESULTADO)
                port_net_mission_send(arena.attempt, tick);
        }
        return;
    }
    if (net_story_role() == NET_HOST && net_role()) zb_step_cloak();
    if (net_role() != NET_HOST || (++tick % 2)) return;
    if (net_mission_active()) {
        port_net_mission_send(tick);
        return;
    }
    State msg = {};
    net_capture_shots(msg.shots);
    msg.round=round_id;
    msg.tick=tick; msg.ack=applied; msg.timer=gameTime; msg.start=gameStartF;
    msg.end=gameEndF; msg.winner=winF;
    const int NET_PILOTS = net_coop() ? 4 : 2;
    for (int i=0; i<NET_PILOTS; ++i) {
        Pilot &p=msg.pilot[i];
        for (int j=0; j<3; ++j) p.pos[j]=Zoid[i].position[j];
        p.heading=Zoid[i].heading;
        p.health=Zoid[i].health;
        net_equipment(i, &p.equipment, 0);
    }
    net_send((const u8 *)&msg, sizeof msg);
    report("host",msg);
}
}
