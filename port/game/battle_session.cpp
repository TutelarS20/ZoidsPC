#include "battle_session.h"
extern "C" {
#include "../../src/game/main_unit_internal.h"
#include "../src/net_internal.h"
#include "../src/net_zoids.h"
#include "../src/port_ui_game.h"
#include "../src/net_squad_garage.h"
#include "../src/port_online_result.h"
#include "../src/net_zoids_rewards.h"
#include "net_zoids_visual.h"
#include "net_zoids_vfx.h"
#include "net_battle_internal.h"
}

BattleAction BattleSession::poll(bool loading) const
{
    if (arena) {
        const bool was_paused = zoids_lobby_paused();
        const bool had_pose = was_paused && zoids_pause_applied();
        const int frozen_timer = gameTime;
        zoids_lobby_tick();
        if (squad_campaign_active()) squad_hud_tick();
        if (loading)
            port_battle_loading_update(net_zoids_arena_active() ? PORT_LOAD_READY : PORT_LOAD_WAIT_PEER);
        if (was_paused && !zoids_lobby_paused()) {
            // A guest can see the menu even when the freeze packet never arrives.
            port_ui_pause(nullptr);
            if (had_pose) OSReport("ZOIDS BATTLE: pause=0 timer=%d\n", frozen_timer);
        }
        if (zoids_take_return(0, 0) || !net_zoids_session() ||
            zoids_lobby_error() != ZOIDS_END_NORMAL)
            return BattleAction::Exit;
        if (zoids_lobby_get_result(0, 0)) {
            /* The result phase is presentation-only: keep pumping the
               lobby and drawing the frozen arena, but never call game1. */
            sPadAll();
            if (player > 0) zb_present_result_vfx(attempt);
            else zb_update_effects();
            port_zoids_result_step();
        } else if (zoids_lobby_paused()) {
            if (!zoids_pause_applied()) {
                if (player > 0 && !port_net_zoids_freeze(attempt, zoids_pause_tick()))
                    return BattleAction::Hold;
                zoids_pause_mark_applied();
                OSReport("ZOIDS BATTLE: pause=1 timer=%d\n", gameTime);
            }
            // Sample the actual model state used by the next draw, not the network cache.
            if (port_dbg_int("sim_trace") >= 3) {
                OSReport("SIM held %u %d\n", attempt, gameTime);
                zb_trace_mounts(zoids_pause_tick(), zoids_pause_tick());
                zb_trace_actions(zoids_pause_tick());
            }
            if (port_dbg_int("sim_trace")) {
                for (int i = 0; i < ZOIDS_NET_MAX_SLOTS; ++i) {
                    const auto &z = Zoid[i];
                    if (!z.joint) continue;
                    ZbMotion m = {};
                    zb_capture_motion(i, &m);
                    OSReport("SIM frozen %u %d %d %.9g %.9g %.9g %.9g %d %d %d %.9g %.9g %.9g %.9g %.9g\n",
                             attempt, gameTime, i, z.position[0], z.position[1], z.position[2],
                             z.heading, z.health, (int)z.death_started, m.clip, m.height, m.pitch,
                             m.child[0], m.child[1], m.child[2]);
                }
            }
        } else if (zoids_lobby_host_can_step()) {
            if (port_net_before_step()) return BattleAction::Exit;
            return BattleAction::Host;
        } else if (net_zoids_arena_active() && player > 0) {
            if (port_net_before_step()) return BattleAction::Exit;
            port_net_zoids_replica_step(attempt);
        }
        /* Join and a host awaiting Start only present; neither simulates. */
    } else if (mission) {
        port_net_before_step(); /* Control/Reply even during wait and result. */
        if (mission_take_arena_exit()) return BattleAction::Exit; /* shared teardown below */

        const PortMissionArena arena = mission_arena_view();
        if (net_role() == NET_JOIN) {
            if (arena.attempt) {
                gameTime = arena.timer;
                gameStartF = arena.phase == MISSION_INICIO ? 1 : 0;
            }
            port_net_mission_replica_step();
        } else if (arena.host_can_step) {
            return BattleAction::Host;
        }
    } else {
        if (net_role() == NET_OFF) return BattleAction::Local;
        if (port_net_before_step()) return BattleAction::Exit;
        if (net_role() == NET_JOIN) return BattleAction::Present;
        if (!port_net_waiting_for_input()) return BattleAction::Host;
    }
    return BattleAction::Hold;
}
