#pragma once
#ifdef __cplusplus
extern "C" {
#endif
/* Display order differs from the disc selectors for Museum (5) and 4P (4). */
static inline int port_main_menu_mode(int row)
{
    return row == 4 ? 5 : row == 5 ? 4 : row;
}

/* Single-player choices retain their native selector values. */
typedef enum PortMainMenuSelector {
    PORT_MAIN_MENU_SELECTOR_NEW = 0,
    PORT_MAIN_MENU_SELECTOR_LOAD = 1
} PortMainMenuSelector;
enum { PORT_MAIN_MENU_BACK_TO_CLASSIC = -2 };
typedef struct PortMainMenuChoice {
    int mode;       /* vanilla VS III main selector result, -1 until final */
    int campaign;   /* 0 VS III, 1 BL */
    int selector;   /* NEW/LOAD or 2P/CPU vanilla result */
    int slot;       /* selected occupied card sector, or -1 */
    int new_option; /* difficulty row or BL story route */
    int host_room; /* open a native room on first arrival in Battle Farm */
} PortMainMenuChoice;
int port_main_menu_editing_name(void);
/* Engine-independent lobby view contract. Producers publish a complete
   snapshot; UI consumers submit actions separately and never retain pointers. */
typedef enum PortOnlineLobbyState {
    PORT_ONLINE_LOBBY_OFF = 0,
    PORT_ONLINE_LOBBY_ROLE_SELECT = 1,
    PORT_ONLINE_LOBBY_CONNECTING = 2,
    PORT_ONLINE_LOBBY_ERROR = 4
} PortOnlineLobbyState;
typedef enum PortOnlineLobbyAction {
    PORT_ONLINE_LOBBY_NO_ACTION = 0,
    PORT_ONLINE_LOBBY_CANCEL,
    PORT_ONLINE_SQUAD_LAUNCH,
    PORT_ONLINE_SQUAD_HOST,
    PORT_ONLINE_SQUAD_JOIN, PORT_ONLINE_SQUAD_SLOTS,
    PORT_ONLINE_STORY_HOST, PORT_ONLINE_STORY_JOIN
} PortOnlineLobbyAction;
typedef struct PortOnlineSaveSlot {
    int status;
    unsigned arena, stage, bp;
} PortOnlineSaveSlot;
#include "port_online_farm_state.h"
typedef struct PortOnlineLobbySnapshot {
    int state;       /* PortOnlineLobbyState */
    int can_launch;
    int story_connected;
    char message[80];
    PortOnlineSaveSlot slots[4];
} PortOnlineLobbySnapshot;
typedef struct PortOnlineLobbyActions {
    int action;      /* PortOnlineLobbyAction */
    int load, slot;
    PortMainMenuChoice story;
    char ipv4[16];   /* copied on submit; no engine/socket dependency */
} PortOnlineLobbyActions;
typedef struct PortMainMenuSave {
    int occupied, stage, zoids, money, play_time, year, month, day;
} PortMainMenuSave;
void port_main_menu_reset(void);
/* Preserve native SAVE, LOAD/LEAVE and TITLE animation/message indices. */
enum { PORT_SYSTEM_CONFIG = 3, PORT_SYSTEM_ROOM = 4 };
extern const char *port_farm_room_message;
enum { PORT_SYSTEM_LOCAL, PORT_SYSTEM_BATTLE, PORT_SYSTEM_STORY_HOST, PORT_SYSTEM_STORY_GUEST };
static inline int port_story_system(int role) {
    return role == 1 ? PORT_SYSTEM_STORY_HOST : role == 2 ? PORT_SYSTEM_STORY_GUEST : PORT_SYSTEM_LOCAL;
}
static inline int port_system_count(int online, int mission) {
    if (online == PORT_SYSTEM_STORY_GUEST) return 1;
    if (online == PORT_SYSTEM_STORY_HOST) return 3;
    return online ? 3 : mission ? 4 : 5;
}
static inline int port_system_action(int row, int online) {
    if (online == PORT_SYSTEM_STORY_GUEST) return PORT_SYSTEM_CONFIG;
    if (online == PORT_SYSTEM_STORY_HOST) return row == 2 ? PORT_SYSTEM_ROOM : row ? PORT_SYSTEM_CONFIG : 0;
    if (!online && row == 4) return PORT_SYSTEM_ROOM;
    int config = online ? 1 : 2;
    return row == config ? PORT_SYSTEM_CONFIG : row > config ? row - 1 : row;
}
void port_farm_config_open(void);
int port_farm_config_active(void);
void port_farm_config_close(void);
int port_farm_config_input(void);
void port_main_menu_open_mode(int mode);
void port_main_menu_publish_online(const PortOnlineLobbySnapshot *snapshot);
int port_main_menu_take_online_action(PortOnlineLobbyActions *action);
/* Game thread: 4-bit occupancy masks at bits 0..3 (battle), 4..7 (VS III),
   and 8..11 (BL story).
   Returns vanilla SFX event: 1 move, 2 confirm, 3 back. */
int port_main_menu_update(int step, int horizontal, int tab, int confirm, int back, unsigned saves,
                          const PortMainMenuSave *save_info, PortMainMenuChoice *choice);
/* Read-only probe: first valid occupied slot, or -1. */
int port_scene_save_sector(int campaign, int battle);
unsigned port_scene_save_mask(int campaign, int battle);
int port_scene_save_info(int campaign, int battle, int slot, PortMainMenuSave *info);
#ifdef __cplusplus
}
#endif
