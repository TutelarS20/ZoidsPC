#ifndef ZOIDS_PORT_GAME_CMD_H
#define ZOIDS_PORT_GAME_CMD_H

/* Thread-safe command queue shared by game-thread clients. */
#ifdef __cplusplus
extern "C" {
#endif

typedef enum PortGameCmdKind {
    PORT_GAME_CMD_NONE = 0,
    PORT_GAME_CMD_SET_HEALTH,
    PORT_GAME_CMD_SET_ENERGY,
    PORT_GAME_CMD_SET_INVINCIBLE,
    PORT_GAME_CMD_SET_FREEZE_TIME,
    PORT_GAME_CMD_SET_AI_DISABLED,
    PORT_GAME_CMD_TELEPORT_P1,
    PORT_GAME_CMD_SET_PAUSE,
    PORT_GAME_CMD_STEP_FRAME,
    PORT_GAME_CMD_FREECAM_ENABLE,
    PORT_GAME_CMD_FREECAM_INPUT,
    PORT_GAME_CMD_FREECAM_FOV,
    PORT_GAME_CMD_SET_OVERLAY,
    PORT_GAME_CMD_BGM_PLAY,
    PORT_GAME_CMD_BGM_STOP,
    PORT_GAME_CMD_SFX_PLAY,
    PORT_GAME_CMD_SFX_STOP,
    PORT_GAME_CMD_VOICE_PLAY,
    PORT_GAME_CMD_VOICE_STOP,
    PORT_GAME_CMD_EFFECT_SPAWN,
    PORT_GAME_CMD_EFFECT_CLEAR_ALL,
    PORT_GAME_CMD_VFX_STRESS,
    PORT_GAME_CMD_LOADOUT_SET_ZOID,
    PORT_GAME_CMD_LOADOUT_SET_PART,
    PORT_GAME_CMD_LOADOUT_SET_OPTION,
    PORT_GAME_CMD_LOADOUT_SET_COLOR,
    PORT_GAME_CMD_LOADOUT_REFRESH_PREVIEW,
    /* Battle setup only: zoid_idx = catalog type, i0 = field, i1 = part/color. */
    PORT_GAME_CMD_BATTLE_LOADOUT,
    /* Battle setup (after ZoidCalcAll): zoid_idx = catalog type, i0 = PortGameStatField, i1 = value. */
    PORT_GAME_CMD_BATTLE_STAT,
    PORT_GAME_CMD_EFFECT_SPAWN_AT
} PortGameCmdKind;

#define PORT_GAME_LOADOUT_COLOR 8 /* fields 0..7 are the garage's weapon slots */

typedef enum PortGameStatField {
    PORT_GAME_STAT_HEALTH = 0,
    PORT_GAME_STAT_ENERGY,
    PORT_GAME_STAT_ARMOR,
    PORT_GAME_STAT_SPEED,
    PORT_GAME_STAT_TURN,
    PORT_GAME_STAT_RADAR_RANGE,
    PORT_GAME_STAT_SEARCH_RANGE,
    PORT_GAME_STAT_COUNT
} PortGameStatField;

typedef struct PortGameCmd {
    int kind;
    int zoid_idx;
    int i0, i1, i2;
    float f[3];
    float f2[2];
} PortGameCmd;

int port_game_cmd_push(const PortGameCmd *cmd);
int port_game_cmd_pop(PortGameCmd *out);
/* Game-thread battle setup: consume only battle-loadout / battle-stat commands. */
int port_game_cmd_pop_battle_loadout(PortGameCmd *out);
int port_game_cmd_pop_battle_stat(PortGameCmd *out);
int port_game_cmd_pending(void);

/* Game-thread API and read-only catalog/state access. */
void port_game_api_frame(void);
void port_game_api_battle_setup(void);
void port_game_api_battle_stats(void);
void port_game_api_flush_battle_loadouts(void);
void port_game_api_flush_battle_stats(void);
int port_game_snapshot_read(void *out);
int port_game_catalog_read(void *out);

#ifdef __cplusplus
}
#endif
#endif
