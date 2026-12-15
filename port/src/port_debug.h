#ifndef ZOIDS_PORT_DEBUG_H
#define ZOIDS_PORT_DEBUG_H

#include "port_game.h"

/* Debug support, shared by the game (freestanding), the port layer and the interface:
   - named ints the game reads every frame (port_dbg_int / port_dbg_set_int, defined in
     port/src/debug_server.c), e.g. the interface's ui_off switch;
   - the TCP debug server (port_debug_server_start) that a test client drives the running
     game through (see tools/port/README.md);
   - the interface's state as one line of JSON (port_ui_debug_state, port/ui/ui.cpp). */

#ifdef __cplusplus
extern "C" {
#endif

/* named debug ints, default 0; names up to 31 chars, 32 slots */
int port_dbg_int(const char *name);
/* Native panels in VS III; the debug switch retains its original BL behavior. */
static inline int port_ui_panels_off(void)
{
    return PORT_IS_VS3 || port_dbg_int("ui_off");
}
/* Message dialogs use the port interface in both games; only the ui_off debug switch disables them. */
static inline int port_ui_dialogs_off(void) { return port_dbg_int("ui_off"); }
/* Battle mode menus (garage, setting, shop, map info, save/load) use the port interface in both games; ui_off disables them, vs3_native_menus brings back VS III native ones. */
static inline int port_ui_bm_off(void) { return port_dbg_int("ui_off") || (PORT_IS_VS3 && port_dbg_int("vs3_native_menus")); }
void port_dbg_set_int(const char *name, int value);
/* set several at once: "name=value,name=value" (a missing "=value" means 1) */
void port_dbg_parse(const char *list);

/* Startup-only dash trace, in both games for comparison. */
extern int port_dash_log_enabled;

/* Startup-only ZOIDS BATTLE debug options; -1 disables the timer. */
extern int port_debug_kill_key_enabled;
extern int port_debug_kill_seconds;
extern int port_debug_kill_human;
extern int port_debug_kill_scenario; /* 0=single human, 1=human then rivals, 2=both humans */
int port_debug_take_kill_key(void);

/* start the debug server on 127.0.0.1 (no-op when port <= 0) */
void port_debug_server_start(int port);

/* the interface's state as a JSON object (no newline), or 0 with nothing written */
int port_ui_debug_state(char *buf, int size);

#ifdef __cplusplus
}
#endif

#endif
