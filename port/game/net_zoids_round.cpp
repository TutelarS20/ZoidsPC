extern "C" {
#include "../src/net_zoids_round.h"
#include "../src/net_zoids_campaign.h"
#include "../src/port_ui_game.h"
#include "../../src/ui/ttl_main_vs3_internal.h"

extern GameModeState GameMode;
extern s32 rdMapInfo(s32 family, s32 record);
extern s8 menuZoidBattleStage;
extern u8 menuZoidBattleModeSingleTeam;

int zoids_round_open_farm(void)
{
    enum { NativeBattle = 1, NativeMapFamily = 0, NativeFarm = 222 };
    const GameSaveRecord &draft = zoids_campaign_native_records()[0];
    GameMode.game_type = NativeBattle;
    GameMode.win = 0; // Suppress offline rewards, never used for the network decision.
    GameMode.field_2C = 0;
    GameMode.map = menuZoidBattleStage = draft.next_stage;
    GameMode.field_24 = draft.field_1C89 % 4;
    menuZoidBattleModeSingleTeam = draft.single_team;
    rdMapInfo(NativeMapFamily, draft.field_1C89);
    return NativeFarm;
}
}
