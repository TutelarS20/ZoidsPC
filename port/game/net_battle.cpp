extern "C" {
#include "../../src/game/main_unit_internal.h"
#include "../src/net_internal.h"
#include "../src/net_rules.h"
#include "../src/net_zoids.h"
#include "../src/net_zoids_campaign.h"
#include "../src/port_game.h"
#include "net_battle_internal.h"
#include "net_zoids_load.h"
void net_prepare_roster(void);
void net_full_view(void *camera);

static bool zb_local_camera_active;

int port_battle_primary_camera(void)
{
    return sCamNN == 1 && (camTmp == sCamera || zb_local_camera_active);
}

int port_net_draw_camera(int channel)
{
    const ZoidsNetState state = zoids_lobby_state();
    if (GameMode.game_type == 1 && (state == ZOIDS_STATE_ARENA_ACTIVE ||
                                  state == ZOIDS_STATE_RESULT || state == ZOIDS_STATE_RETURNING)) {
        static int logged_local_camera = -1;
        const int local_channel = zoids_lobby_player();
        if (local_channel < 0 || (unsigned)local_channel >= zoids_lobby_player_count()) return 1;
        if (logged_local_camera != local_channel) {
            OSReport("ZOIDS BATTLE: local full-view camera channel=%d\n",
                     local_channel);
            logged_local_camera = local_channel;
        }
        if (channel == zoids_view_channel(local_channel) && camTmp->cobj) {
            net_full_view(camTmp->cobj);
            const int cameras = sCamNN;
            sCamNN = 1;
            zb_local_camera_active = true;
            draw1(0);
            zb_local_camera_active = false;
            sCamNN = cameras;
        }
        return 1;
    }
    if (!net_role()) return 0;
    if (channel == (net_role() == NET_JOIN) && camTmp->cobj) {
        net_full_view(camTmp->cobj);
        const int cameras = sCamNN;
        sCamNN = 1;
        draw1(0);
        sCamNN = cameras;
    }
    return 1;
}

int port_net_prepare_vs(void)
{
    if (zoids_battle_debug_active() || zoids_lobby_retry_pending() ||
        zoids_lobby_state() == ZOIDS_STATE_PREPARING) {
        while (net_zoids_session()) {
            if (zoids_lobby_state() == ZOIDS_STATE_PREPARING) return zoids_prepare_attempt();
            zoids_lobby_tick();
            VIWaitForRetrace();
        }
        zoids_lobby_cancel();
        return 0;
    }
    if (net_story_role() == NET_JOIN) {
        net_story_wait();
        return 1;
    }
    if (!net_role()) return 0;
    if (net_mission()) {
        port_campaign = PORT_CAMPAIGN_BL;
        GameMode.game_type = 4;
        GameMode.f08 = 0;
        GameMode.map = (s8)net_mission();
        if (!rdMapInfo(1, GameMode.map))
            port_fatal("LAN: missing BL mission M%03d", net_mission());
        if (net_mission() == 21 && !port_net_prepare_mission_map())
            port_fatal("LAN: invalid M021 human MapUnit roster");
        GameMode.win = 0;
        net_new_round();
        net_prepare_roster();
        OSReport("LAN: BL mission M%03d loaded via rdMapInfo(1); game_type=4, human units enabled\n",
                 net_mission());
        return 1;
    }
    /* Keep the VS arena record, not the attract battle's random CPU map. */
    GameMode.game_type = net_coop() ? 5 : 2;
    GameMode.f08 = 0;
    if (!rdMapInfo(3, NET_MAP)) {
        port_fatal("LAN: missing VS arena 0");
    }
    GameMode.map = NET_MAP;
    GameMode.win = 1;
    net_new_round();
    net_prepare_roster();
    OSReport(net_coop()
                 ? "LAN: VS arena 0, coop game_type=5, Shield Liger x4 (humans=2, AI=2), mounts 18/19\n"
                 : "LAN: VS arena 0, Shield Liger x2, mounts 18/19\n");
    return 1;
}
}
