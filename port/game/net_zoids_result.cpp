extern "C" {
#include "../../src/game/main_unit_internal.h"
#include "../src/net_zoids_campaign.h"
#include "../src/net_internal.h"
#include "../src/net_zoids_wire.h"
#include "../src/net_zoids_rewards.h"
#include "../src/net_squad_garage.h"
#include "../src/net_zoids_preview.h"
#include "../src/net_zoids_endrule.h"
#include "../src/port_online_result.h"
#include "../src/port_main_menu.h"
#include "../src/port_debug.h"
#include "../include/port_host.h"
#include "net_battle_internal.h"
#include "net_zoids_vfx.h"
#include "net_zoids_load.h"

int calcEnd(void);
void HSD_VIWaitXFBFlush(void);

namespace {
constexpr int kContinuePressed = 0x5d;
constexpr int kRetryPressed = 0x60;
constexpr int kInputGraceFrames = 20;
constexpr int kDebugRetryWaitFrames = 60;
constexpr int kCameraCut = 24;
constexpr long long kTicksPerSecond = 40500000LL;
long long result_start;
bool result_orbit, tally_complete;
int result_frames, panel_frames;
int rank_frame, fade_frames;
ZoidsResultChoice final_choice;
unsigned campaign_rank;
int next_preview = -1;

// Campaign fixture: exercise the real result evaluator and persistence even on
// bosses whose native death animation is not triggered by setting HP alone.
void inject_campaign_test_deaths()
{
    constexpr int kFixtureTick = 300;
    constexpr int kForceDefeat = 1, kForceVictory = 2;
    if (!port_debug_kill_key_enabled || gametime + 1 != kFixtureTick) return;
    const int fixture = port_dbg_int("zb_test_terminal");
    if (fixture == kForceDefeat) {
        Zoid[ZOIDS_LEADER_SLOT].health = 0;
        Zoid[ZOIDS_LEADER_SLOT].death_started = 1;
    } else if (fixture == kForceVictory) {
        for (auto &z : Zoid) if (z.joint && z.slot != Zoid[ZOIDS_LEADER_SLOT].slot) {
            z.health = 0;
            z.death_started = 1;
            z.field_1F58 = 0;
        }
    }
}
}

void zoids_battle_debug_kill_enemies(void)
{
    if (!port_debug_kill_key_enabled) return;
    const bool key = port_debug_take_kill_key() != 0;
    if (GameMode.game_type != 1 || gameStartF || gameEndF || net_role() != NET_OFF) return;
    const bool online = net_zoids_session() != 0;
    if (online && !zoids_lobby_host_can_step()) return;
    const s32 tick = gametime + 1;
    const s32 seconds = port_debug_kill_seconds;
    const bool staged_victory = port_debug_kill_scenario == 1;
    const bool kill_both_humans = port_debug_kill_scenario == 2;
    const bool staged_enemy_tick = staged_victory &&
        tick == 10 * ZOIDS_RESULT_TICKS_PER_SECOND;
    if (!key && !staged_enemy_tick &&
        (seconds < 0 || tick != (seconds ? seconds * ZOIDS_RESULT_TICKS_PER_SECOND : 1)))
        return;

    const bool kill_human = port_debug_kill_human >= 0 ||
                            kill_both_humans || staged_victory;
    unsigned killed = 0;
    for (unsigned slot = 0; slot < ZOIDS_NET_MAX_SLOTS; ++slot) {
        auto &z = Zoid[slot];
        if (!z.joint || z.death_started || z.health <= 0) continue;
        if (kill_human) {
            const int target = kill_both_humans ? -1 :
                (staged_victory ? (tick < 10 * ZOIDS_RESULT_TICKS_PER_SECOND
                                   ? ZOIDS_JOIN : ZOIDS_CPU) :
                 (port_debug_kill_human == ZOIDS_HOST ? ZOIDS_HOST : ZOIDS_JOIN));
            if (kill_both_humans &&
                zoids_roster_controller_for_slot(slot) == ZOIDS_CPU) continue;
            if (target >= 0 && zoids_roster_controller_for_slot(slot) != target) continue;
        } else if (z.slot == Zoid[ZOIDS_LEADER_SLOT].slot ||
                   (online && zoids_roster_controller_for_slot(slot) != ZOIDS_CPU)) continue;
        z.health = 0; // Let the native motor process death.
        killed |= 1u << slot;
    }
    if (killed)
        OSReport("ZOIDS BATTLE: %s debug kill %s trigger=%s sim_tick=%d mask=%04x\n",
                 online ? "host" : "offline",
                 staged_victory ? (tick < 10 * ZOIDS_RESULT_TICKS_PER_SECOND ? "human" : "enemies") :
                 kill_both_humans ? "both-humans" : kill_human ? "human" : "enemies",
                 key ? "F8" : "timer", tick, killed);
}

void port_zoids_check_host_end(void)
{
    if (!zoids_lobby_host_can_step() || gameStartF != 0) return;
    if (gameTime > 0 && battle_frame_timer_running()) --gameTime;
    const unsigned remaining = gameTime < 0 ? ZOIDS_NET_NO_TIME_LIMIT : (unsigned)gameTime;
    inject_campaign_test_deaths();
    const int native = calcEnd();
    const auto outcome = zoids_eval_result(native, remaining, 0);
    if (outcome == ZOIDS_RESULT_ONGOING) return;
    if (outcome == ZOIDS_RESULT_ABORTED) return zoids_lobby_cancel();
    const auto reason = native ? ZOIDS_RESULT_ELIMINATION : ZOIDS_RESULT_TIMEOUT;
    unsigned alive = 0;
    for (unsigned i = 0; i < ZOIDS_NET_MAX_SLOTS; ++i)
        if (Zoid[i].joint && !Zoid[i].death_started) alive |= 1u << i;
    const unsigned elapsed = (unsigned)gametime + 1;
    const unsigned display_time = remaining == ZOIDS_NET_NO_TIME_LIMIT ? 0 : remaining;
    OSReport("ZOIDS BATTLE: motor Result=%d reason=%s sim_tick=%u alive=%04x timer=%u kind=%d condition=%d\n",
             outcome, native ? "elimination" : "timeout", elapsed, alive, display_time,
             mgI.kind, mgI.condition);
    port_net_zoids_send_final_frame();
    zb_flush_host_vfx();
    if (!port_zoids_result_publish_host(outcome, reason, elapsed, display_time))
        zoids_lobby_cancel();
}

int port_zoids_online_end(void)
{
    if (!net_zoids_arena_active()) return ZOIDS_NATIVE_ONGOING;
    ZoidsOnlineEndState state = {};
    for (unsigned i = 0; i < ZOIDS_NET_MAX_SLOTS; ++i) {
        const auto &z = Zoid[i];
        const int controller = zoids_roster_controller_for_slot(i);
        const int alive = z.joint && !z.death_started;
        if (controller == ZOIDS_HOST) state.host_alive |= alive;
        else if (zoids_roster_identity_for_slot(i) > 0) state.join_alive |= alive;
        else if (zoids_battle_native_opponent(z.joint != 0, z.slot,
                                              Zoid[ZOIDS_LEADER_SLOT].slot,
                                              z.death_started, z.field_1F58))
            state.rivals_alive = 1;
    }
    return zoids_online_end_rule(state);
}

void port_zoids_filter_dead_pad(int identity, PortPad *pad)
{
    const int slot = identity >= 0 && (unsigned)identity < zoids_lobby_player_count()
        ? zoids_roster_slot_for_identity((unsigned)identity) : -1;
    if (pad && slot >= 0 && (!Zoid[slot].joint || Zoid[slot].death_started)) *pad = {};
}

namespace {
void select_action(int player, int panel_frames)
{
    if (panel_frames <= kInputGraceFrames) return;
    if (zoids_battle_debug_active()) {
        const bool retry = port_dbg_int("zb_result_retry") && zoids_lobby_attempt_number() == 1;
        if (!retry || player == 0 || panel_frames > kDebugRetryWaitFrames)
            zoids_lobby_result_choose(retry ? ZOIDS_RESULT_RETRY : ZOIDS_RESULT_CONTINUE);
    } else if (sPad1[kContinuePressed]) {
        zoids_lobby_result_choose(ZOIDS_RESULT_CONTINUE);
    } else if (sPad1[kRetryPressed]) {
        zoids_lobby_result_choose(ZOIDS_RESULT_RETRY);
    }
}
}

int port_zoids_result_publish_host(ZoidsNetResult outcome, ZoidsResultReason reason,
                                   unsigned elapsed, unsigned remaining)
{
    ZoidsBattleResult result = {};
    result.outcome = outcome;
    result.reason = reason;
    result.elapsed_ticks = elapsed;
    result.remaining_ticks = remaining;
    if (outcome == ZOIDS_RESULT_VICTORY) {
        zoids_bp_award(&result);
        if (squad_campaign_active()) result.campaign_rank = (uint8_t)squad_campaign_final_rank(result.rank);
    }
    if (!zoids_lobby_set_result(&result)) return 0;
    if (squad_campaign_active()) squad_campaign_result(&result);
    return 1;
}

int port_zoids_result_active(void)
{
    const ZoidsNetState state = zoids_lobby_state();
    return state == ZOIDS_STATE_RESULT || state == ZOIDS_STATE_RETURNING;
}

int port_zoids_result_orbit(void)
{
    return result_orbit;
}

void port_zoids_result_step(void)
{
    PortOnlineResult view = {};
    ZoidsResultChoice choice[2];
    if (!zoids_lobby_result_view(&view.battle, choice)) return;
    campaign_rank = view.battle.campaign_rank;
    if (zoids_lobby_player() > 0) gameTime = (s32)view.battle.remaining_ticks;
    const int player = zoids_lobby_player();
    if (!result_frames) {
        result_start = port_ticks();
        SeOn(0x74);
        BattleConfig config;
        const bool victory = view.battle.outcome == ZOIDS_RESULT_VICTORY;
        if (squad_campaign_active() &&
            !campaign_rank && zoids_lobby_attempt(nullptr, &config))
            next_preview = config.campaign_stage + (victory ? 1 : 0);
    }
    // Keep the authoritative terminal pose and score. Only the local camera
    // and presentation clock advance while the lobby exchanges the result.
    ++result_frames;
    view.visible = 1;
    const bool won = view.battle.outcome == ZOIDS_RESULT_VICTORY;
    const int orbit = result_frames - kCameraCut;
    if (!orbit) voiceSet(won ? 1 : view.battle.outcome == ZOIDS_RESULT_DRAW ? 2 : 3);
    const bool use_orbit = won || view.battle.outcome == ZOIDS_RESULT_DEFEAT;
    if (use_orbit) {
        if (orbit < 0) {
            view.camera_fade = float(result_frames) / kCameraCut;
        } else {
            result_orbit = true;
            if (!orbit) OSReport("ZOIDS BATTLE: result orbit player=%d outcome=%d\n", player, view.battle.outcome);
            zoids_result_camera(player, !orbit, won);
            if (orbit < kCameraCut) view.camera_fade = 1.f - float(orbit) / kCameraCut;
        }
    }
    const long long elapsed = port_ticks() - result_start;
    const int delay = won ? ZOIDS_VICTORY_DELAY_SECONDS * ZOIDS_RESULT_TICKS_PER_SECOND
                          : ZOIDS_DEFEAT_DELAY_FRAMES;
    if (elapsed < delay * kTicksPerSecond / ZOIDS_RESULT_TICKS_PER_SECOND ||
        (won && orbit < kCameraCut)) {
        port_online_result_publish(&view);
        return;
    }
    view.panel_frame = ++panel_frames;
    if (panel_frames == 1)
        OSReport("ZOIDS BATTLE: result delay_ms=%d orbit=%d\n", (int)(elapsed / 40500), result_orbit);
    if (view.panel_frame == 1)
        zoids_result_log(&view.battle, zoids_lobby_attempt_number(), player);
    view.show_rank = tally_complete;
    zoids_tally_step(&view, view.panel_frame, sPad1[kContinuePressed]);
    if (view.show_rank && !tally_complete) {
        tally_complete = true;
        rank_frame = panel_frames;
        OSReport("ZOIDS BATTLE: tally complete attempt=%u frame=%u bp=%u\n",
                 zoids_lobby_attempt_number(), view.panel_frame, view.shown[ZOIDS_BP_ROWS]);
    }
    // Never turn the press that skips counting into a vote.
    if (!choice[0] && (!won || (tally_complete && panel_frames > rank_frame + kInputGraceFrames))) {
        if (campaign_rank) {
            if (!final_choice) {
                if (sPad1[0x5e]) final_choice = ZOIDS_RESULT_EXIT;
                else if (sPad1[kContinuePressed] || zoids_battle_debug_active())
                    final_choice = ZOIDS_RESULT_CONTINUE;
            }
            // Keep the lobby pumping during the fade. The host waits for all
            // choices, so no player loses their last screen mid-transition.
            if (final_choice && ++fade_frames >= kCameraCut)
                zoids_lobby_result_choose(final_choice);
        } else if (!won || sPad1[kContinuePressed] || zoids_battle_debug_active()) {
            select_action(player, view.panel_frame);
        }
    }
    view.exit_fade = float(fade_frames) / kCameraCut;
    zoids_lobby_result_view(&view.battle, choice);
    view.choosing = zoids_lobby_state() == ZOIDS_STATE_RESULT;
    view.cleared_stage = squad_campaign_active() && view.battle.outcome == ZOIDS_RESULT_VICTORY;
    view.local = choice[0];
    view.peer = choice[1];
    view.squad = zoids_squad_active();
    port_online_result_publish(&view);
}

void port_zoids_result_clear(void)
{
    rank_frame = fade_frames = 0;
    tally_complete = false;
    final_choice = ZOIDS_RESULT_UNDECIDED;
    if (campaign_rank && zoids_lobby_exit_pending()) {
        OSReport("ZOIDS BATTLE: campaign exit to title\n");
        zoids_lobby_stop();
        // The title restores a connected lobby from its last UI snapshot.
        const PortOnlineLobbySnapshot closed = {};
        port_main_menu_publish_online(&closed);
        campaign_rank = 0;
    }
    if (campaign_rank && squad_campaign_active()) {
        while (zoids_lobby_state() == ZOIDS_STATE_LOBBY && !squad_next_run()) {
            zoids_lobby_tick();
            HSD_VIWaitXFBFlush();
        }
    }
    if (next_preview >= 0 && zoids_lobby_state() == ZOIDS_STATE_LOBBY)
        zoids_preview_request(next_preview);
    next_preview = -1;
    campaign_rank = 0;
    const PortOnlineResult view = {};
    port_online_result_publish(&view);
    result_frames = panel_frames = 0;
    result_orbit = false;
}
}
