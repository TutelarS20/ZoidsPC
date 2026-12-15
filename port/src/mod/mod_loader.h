#ifndef PORT_MOD_LOADER_H
#define PORT_MOD_LOADER_H

#include "port_debug_menu_bridge.h"

typedef void (*PortModTexDirFn)(const char *mod_folder, const char *tex_dir, void *user);
typedef void (*PortModScriptFn)(const char *folder, const char *name, const char *script_path, void *user);

/* Discovery on the host thread before game startup; resolution/application on the game thread. */
void port_mod_init(const char *base, const char *configured_dir, const char *ini_path);
void port_mod_apply_loadouts(const PortDbgCatalog *catalog);
void port_mod_apply_stats(const PortDbgCatalog *catalog);
/* Visit enabled, compatible, valid mods' [replace] textures folders in load order (last wins). */
void port_mod_visit_texture_dirs(PortModTexDirFn fn, void *user);
void port_mod_visit_scripts(PortModScriptFn fn, void *user);
void port_mod_script_failed(const char *folder, const char *message);
/* Incremented whenever the mod list or enabled states change. */
unsigned int port_mod_generation(void);

#endif
