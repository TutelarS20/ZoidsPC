// Read-only bridge for pre-v24 two-player saves. Saving always creates a
// separate squad file, and a squad file takes precedence on future loads.
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdio.h>
#endif
#include <SDL3/SDL.h>
#include <string.h>
#include "port.h"
#include "port_host.h"
#include "net_squad_progress.h"
#include "net_squad_profile.h"
#include "net_zoids_progress.h"
#include "net_zoids_native.h"
#include "zoids_battle_spec.h"

static int add_part(SquadStock *stock, int id)
{
    if (id <= 0) return 1;
    if (id >= STOCK_PARTS || stock->owned[id] == UINT8_MAX) return 0;
    ++stock->owned[id];
    return 1;
}

static int import_inventory(SquadStock *stock, const GameSaveRecord *save)
{
    if (save->owned_part_count < 0 || save->owned_part_count > STOCK_PARTS ||
        save->owned_zoid_count > 30) return 0;
    for (int i = 0; i < save->owned_part_count; ++i)
        if (!add_part(stock, save->owned_parts[i])) return 0;
    for (int i = 0; i < save->owned_zoid_count; ++i) {
        const int model = save->owned_zoids[i];
        if (!zoids_native_valid_build(save, i)) return 0;
        if (!stock_add_model(stock, model)) return 0;

        // The old record has no nicknames. Return custom parts to the
        // shared pool instead of guessing who owns each old slot.
        GameSaveRecord factory = {0};
        zoids_native_default_parts(&factory, 0, model);
        for (int j = 0; j < 8; ++j)
            if (save->zoid_parts[i][j] != factory.zoid_parts[0][j] &&
                !add_part(stock, save->zoid_parts[i][j])) return 0;
        if (save->zoid_field_119E[i] != factory.zoid_field_119E[0] &&
            !add_part(stock, save->zoid_field_119E[i])) return 0;
        for (int j = 0; j < 3; ++j)
            if (save->zoid_field_11DA[i][j] != factory.zoid_field_11DA[0][j] &&
                !add_part(stock, save->zoid_field_11DA[i][j])) return 0;
    }
    return 1;
}

int squad_import_pair(int slot, SquadProgress *progress)
{
    char path[1024];
    int n = SDL_snprintf(path, sizeof path, "%s/zoids-battle-online-%d.sav", g_port.save_root, slot + 1);
    if (n <= 0 || n >= (int)sizeof path) return -1;
    enum { HEADER = 24, BYTES = HEADER + SAVE_REC_SIZE + ZOIDS_CAMPAIGN_FLAG_BYTES };
    size_t length;
    uint8_t *bytes = SDL_LoadFile(path, &length);
    if (!bytes) {
#ifdef _WIN32
        return GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES ? 0 : -1;
#else
        struct stat st;
        return stat(path, &st) < 0 && errno == ENOENT ? 0 : -1;
#endif
    }
    GameSaveRecord save;
    int valid = length == BYTES && !memcmp(bytes, "ZBC2", 4) &&
        zoids_get32(bytes + 20) == SDL_crc32(SDL_crc32(0, bytes, 20), bytes + HEADER, BYTES - HEADER);
    if (valid) memcpy(&save, bytes + HEADER, SAVE_REC_SIZE);
    int8_t flags[ZOIDS_CAMPAIGN_FLAG_BYTES];
    if (valid) memcpy(flags, bytes + HEADER + SAVE_REC_SIZE, sizeof flags);
    SDL_free(bytes);
    if (!valid || save.next_stage < 0 || save.next_stage >= ZOIDS_BATTLE_STAGES ||
        save.money < 0 || save.money > STOCK_MAX_BP) return -1;
    *progress = (SquadProgress){.stage = save.next_stage, .bp = save.money,
        .variant = zoids_battle_menu_variant((s8)save.field_1C89 % ZOIDS_BATTLE_VARIANTS)};
    memcpy(progress->flags, flags, sizeof flags);
    return import_inventory(&progress->stock, &save) ? 1 : -1;
}
