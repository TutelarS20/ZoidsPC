#include "../src/net_zoids_preview.h"
#include "../src/net_zoids_campaign.h"
#include "../src/net_zoids_round.h"
extern "C" {
#include "../src/port_ui_game.h"
#include "../../src/ui/ttl_main_vs3_internal.h"
void HSD_VIWaitXFBFlush(void);
void TeaMenuBGM(s16);
void OSReport(const char *, ...);
}

namespace {
int pending_stage = -1;
bool playing;
}

extern "C" void zoids_preview_request(int stage) { pending_stage = stage; }

extern "C" int zoids_preview_pump(void)
{
    if (!playing) return 1;
    zoids_campaign_tick();
    return zoids_lobby_state() == ZOIDS_STATE_LOBBY;
}

extern "C" int zoids_preview_play(void)
{
    if (pending_stage < 0 || !zoids_campaign_native_active()) return 1;
    const int stage = pending_stage;
    pending_stage = -1;
    playing = true;
    // Join can receive Return before the first complete snapshot of the next stage.
    while (zoids_preview_pump()) {
        zoids_campaign_native_refresh();
        const auto &draft = zoids_campaign_native_records()[0];
        if (draft.next_stage == stage) {
            zoids_round_open_farm();
            OSReport("ZOIDS PREVIEW: begin B%03d\n", draft.field_1C89);
            TeaMenuBGM(8);
            ttlMenu_sDispBattleNextYokok_vs3();
            OSReport("ZOIDS PREVIEW: end B%03d\n", draft.field_1C89);
            break;
        }
        HSD_VIWaitXFBFlush();
    }
    playing = false;
    return zoids_lobby_state() == ZOIDS_STATE_LOBBY;
}
