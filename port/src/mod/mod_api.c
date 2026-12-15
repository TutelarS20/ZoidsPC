#include <SDL3/SDL.h>
#include <stdlib.h>
#include "../port.h"
#include "../port_game.h"
#include "mod_api.h"
#include "mod_loader.h"
#include "../../include/port_debug_menu_bridge.h"

static SDL_AtomicInt save_protected;
static SDL_AtomicInt notice_tick;
static SDL_AtomicInt notice_logged;
static char dump_catalog_path[1024];

void port_mod_set_dump_catalog_path(const char *path)
{
    SDL_strlcpy(dump_catalog_path, path ? path : "", sizeof dump_catalog_path);
}

const char *port_mod_dump_catalog_requested(void)
{
    return dump_catalog_path[0] ? dump_catalog_path : NULL;
}

int port_mod_dump_catalog(const char *path)
{
    PortDbgCatalog catalog;
    PortDbgSnapshot snapshot;
    SDL_IOStream *out;
    int i, bgm_count = -1;
    if (!path || !*path || !port_game_catalog_read(&catalog) || !catalog.ready)
        return 0;
    if (port_dbg_menu_snapshot_read(&snapshot) && snapshot.valid)
        bgm_count = snapshot.bgm_count;
    out = SDL_IOFromFile(path, "wb");
    if (!out) {
        port_log("catalog: cannot open '%s': %s\n", path, SDL_GetError());
        return 0;
    }
    SDL_IOprintf(out, "# game: %s\n[zoids]\n", PORT_IS_VS3 ? "vs3" : "bl");
    for (i = 0; i < catalog.zoid_count && i < PORT_DBG_CATALOG_MAX_ZOIDS; i++)
        if (catalog.zoids[i].valid)
            SDL_IOprintf(out, "%d = %s\n", catalog.zoids[i].id, catalog.zoids[i].name);
    SDL_IOprintf(out, "[parts]\n");
    for (i = 0; i < catalog.part_count && i < PORT_DBG_CATALOG_MAX_PARTS; i++)
        if (catalog.parts[i].valid)
            SDL_IOprintf(out, "%d = %s (category %d)\n", catalog.parts[i].id,
                         catalog.parts[i].name, catalog.parts[i].category);
    SDL_IOprintf(out, "[effects]\n# IDs 1..135; names are not available.\n[sfx]\n# IDs 0..356.\n[bgm]\n");
    if (bgm_count >= 0)
        SDL_IOprintf(out, "# IDs from 0, count %d.\n", bgm_count);
    if (!SDL_CloseIO(out)) {
        port_log("catalog: failed writing '%s': %s\n", path, SDL_GetError());
        return 0;
    }
    port_log("catalog: wrote '%s'\n", path);
    dump_catalog_path[0] = '\0';
    exit(0); /* Same process shutdown path used when zoids_main() returns. */
    return 1;
}

void port_mod_reload_for_battle(void)
{
    port_mod_reload();
}

void port_mod_battle_start(void)
{
    if (!port_mod_has_loadout_mods())
        return;
    static PortDbgCatalog catalog;
    if (!port_game_catalog_read(&catalog)) {
        port_log("mods: catalog not ready; no loadouts applied to this battle\n");
        return;
    }
    port_mod_apply_loadouts(&catalog);
}

void port_mod_battle_stats(void)
{
    if (!port_mod_has_stat_mods())
        return;
    static PortDbgCatalog catalog;
    if (!port_game_catalog_read(&catalog)) {
        port_log("mods: catalog not ready; no stat overrides applied to this battle\n");
        return;
    }
    port_mod_apply_stats(&catalog);
}

int port_mod_queue_loadout(int zoid, int field, int value)
{
    PortGameCmd cmd = {.kind = PORT_GAME_CMD_BATTLE_LOADOUT, .zoid_idx = zoid, .i0 = field, .i1 = value};
    if (port_game_cmd_push(&cmd))
        return 1;
    /* A large registry can exceed the queue capacity. We are already on the game thread. */
    port_game_api_flush_battle_loadouts();
    return port_game_cmd_push(&cmd);
}

int port_mod_queue_stat(int zoid, int field, int value)
{
    PortGameCmd cmd = {.kind = PORT_GAME_CMD_BATTLE_STAT, .zoid_idx = zoid, .i0 = field, .i1 = value};
    if (port_game_cmd_push(&cmd))
        return 1;
    port_game_api_flush_battle_stats();
    return port_game_cmd_push(&cmd);
}

void port_mod_set_save_protected(int on)
{
    int flag = on ? 1 : 0;
    int prev = SDL_SetAtomicInt(&save_protected, flag);
    if (flag && !prev) {
        port_log("mods: save-protection flag set (%s)\n",
                 port_mod_allow_saves()
                     ? "overridden by [mods] allow_saves = 1"
                     : "memory card saves blocked; set [mods] allow_saves = 1 to allow");
    }
}

void port_mod_mark_loadout_applied(void)
{
    port_mod_set_save_protected(1);
}

int port_mod_save_protected(void)
{
    return SDL_GetAtomicInt(&save_protected) && !port_mod_allow_saves();
}

void port_mod_notify_save_skipped(void)
{
    Uint32 now = (Uint32)SDL_GetTicks();
    if (!now)
        now = 1;
    SDL_SetAtomicInt(&notice_tick, (int)now);
    int count = SDL_AddAtomicInt(&notice_logged, 1);
    if (count < 8)
        port_log("mods: skipped memory card save (save protection active; set [mods] allow_saves = 1 to allow)\n");
}

int port_mod_save_notice_active(unsigned int now_ms, char *out, int out_size)
{
    Uint32 tick = (Uint32)SDL_GetAtomicInt(&notice_tick);
    if (!tick)
        return 0;
    if ((int)(now_ms - tick) > 4500)
        return 0;
    if (out && out_size > 0)
        SDL_snprintf(out, (size_t)out_size, "SAVE SKIPPED - MODS ACTIVE (SAVE PROTECTION ON)");
    return 1;
}
