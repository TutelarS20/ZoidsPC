#ifndef ZOIDS_CONFIG_FILE_H
#define ZOIDS_CONFIG_FILE_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PORT_CONFIG_FILENAME "zoids_pc.ini"
#define PORT_CONFIG_PATH_SIZE 1024

typedef void (*PortConfigLog)(const char *fmt, ...);
typedef void (*PortIniReadKey)(const char *key, const char *value, void *user);
typedef void (*PortIniVisitKey)(const char *section, const char *key, const char *value, void *user);

typedef struct {
    const char *key;
    const char *value;
} PortIniEntry;

typedef struct {
    const PortIniEntry *entries;
    size_t count;
    const char *header; /* bracketed section name for new entries, or NULL for the top level */
} PortIniGroup;

void port_ini_load(const char *path, PortIniReadKey read_key, void *user, PortConfigLog log);
void port_ini_defaults(const char *section, PortIniReadKey read_key, void *user);
void port_ini_load_section(const char *path, const char *section, PortIniReadKey read_key, void *user);
/* Read-only traversal, in file order; section names omit brackets. */
int port_ini_visit(const char *path, PortIniVisitKey visit, void *user);
/* Original text including the header; SDL_free the result. NULL if missing or unreadable. */
char *port_ini_section_text(const char *path, const char *section);
int port_ini_save(const char *path, const PortIniGroup *groups, size_t count, PortConfigLog log);
/* Update or insert keys strictly inside one bracketed section (e.g. "[mods]"),
   preserving comments, formatting, and all other sections. */
int port_ini_save_section(const char *path, const char *section, const PortIniEntry *entries,
                          size_t count, PortConfigLog log);

int port_config_parse_scale(const char *value, float *out);
int port_config_parse_aspect(const char *value, float *out);
int port_config_is_absolute(const char *path);
int port_config_is_dir(const char *path);
int port_config_detect_game(const char *data);
void port_config_resolve_data(char *data, size_t size, const char *base, const char *configured, int *game);
const char *port_config_vs1_data_dir(void);
const char *port_config_base_dir(void);
const char *port_resource_base(void);

#ifdef __cplusplus
}
#endif

#endif
