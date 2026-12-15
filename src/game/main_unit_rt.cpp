extern "C" {
#pragma readonly_strings on
#pragma bool off
#include "types.h"
#ifdef ZOIDS_PORT64
#if defined(ENABLE_DEBUG_MENU) || defined(PORT_GAME_API)
#include "../../port/include/port_debug_menu_bridge.h"
#endif
#endif

/* GameMode is shared by both games. VS III's GameMode is the superset: its 0xC and 0x14
   have no BL/port equivalent and map to the two extra s32 at port offsets 0x48 / 0x4C
   (named vs3_mode_c / vs3_mode_14 in the GameModeState view in src/ui/ttl_main.cpp; the
   port reserves 0x50 bytes for GameMode). BL only uses the first 0x48 bytes. */
typedef struct GameMode3 {
    s32 f00;
    s32 game_type;
    s32 f08;
    s32 win;
    s32 f14;
    s32 f18;
    s32 map;
    s32 f24;
    s32 f28;
    s32 f2C;
    s32 f30;
    s32 f34;
    s32 f38;
    s32 f3C;
    s32 f40;
    s32 f44;
    s32 f48;
    s32 f4C;
    s32 vs3_mode_c;
    s32 vs3_mode_14;
} GameMode3;
extern GameMode3 GameMode;
extern s32 gameTime;
extern s32 gametime;
extern s32 pause;
extern s32 gameEndTm;
extern s32 gameEndF;
extern s32 gameStartTm;
extern s32 gameStartF;
extern s32 winF;

#pragma force_active on
#if defined(ENABLE_DEBUG_MENU) || defined(PORT_GAME_API)
void main_unit_rt_fill_debug_state(PortDbgSnapshot *snap)
{
    if (!snap)
        return;
    snap->game_type = GameMode.game_type;
    snap->map = GameMode.map;
    snap->win_mode = GameMode.win;
    snap->mission_sub = GameMode.f24;
    snap->mode_f38 = GameMode.f38;
    snap->mode_f44 = GameMode.f44;
    snap->vs3_mode_c = GameMode.vs3_mode_c;
    snap->vs3_mode_14 = GameMode.vs3_mode_14;
    snap->game_time = gameTime;
    snap->elapsed_time = gametime;
    snap->game_start_f = gameStartF;
    snap->game_start_tm = gameStartTm;
    snap->game_end_f = gameEndF;
    snap->game_end_tm = gameEndTm;
    snap->win_f = winF;
    snap->pause_f = pause;
}
#endif
#pragma force_active off
#pragma readonly_strings off
}
