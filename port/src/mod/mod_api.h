#ifndef PORT_MOD_API_H
#define PORT_MOD_API_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct PortModInfo {
    char folder[64];
    char name[64];
    char version[24];
    char game[16];
    char author[64];
    char error[128];
    int enabled;
    int valid;
    int compatible;
    int order;
    int has_loadouts;
    int has_stats;
    int has_textures;
    int has_script;
} PortModInfo;

/* Game-thread entry points during battle setup. */
void port_mod_reload_for_battle(void);
void port_mod_battle_start(void);
void port_mod_battle_stats(void);
void port_mod_set_dump_catalog_path(const char *path);
const char *port_mod_dump_catalog_requested(void);
int port_mod_dump_catalog(const char *path);
int port_mod_has_loadout_mods(void);
int port_mod_has_stat_mods(void);
int port_mod_queue_loadout(int zoid, int field, int value);
int port_mod_queue_stat(int zoid, int field, int value);
void port_mod_mark_loadout_applied(void);
void port_mod_set_save_protected(int on);
/* True when a gameplay mod applied in this session and [mods] allow_saves == 0. */
int port_mod_save_protected(void);
/* Log and trigger the short on-screen notice when a save is skipped. */
void port_mod_notify_save_skipped(void);
/* UI-thread query: returns non-zero while the save-skipped notice is active. */
int port_mod_save_notice_active(unsigned int now_ms, char *out, int out_size);

/* Options UI (Mods tab) queries and actions. */
void port_mod_reload(void);
int port_mod_count(void);
int port_mod_get_info(int index, PortModInfo *out);
int port_mod_error_count(void);
int port_mod_get_error(int index, char *out, int out_size);
int port_mod_toggle(int index);
int port_mod_allow_saves(void);
int port_mod_set_allow_saves(int allow);
void port_mod_open_folder(void);

#ifdef __cplusplus
}
#endif
#endif
