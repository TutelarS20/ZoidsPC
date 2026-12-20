#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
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
#include "net_zoids_wire.h"
#include "net_zoids_arena.h"
#include "net_zoids_native.h"
#include "zoids_battle_spec.h"
#include "../../include/game_difficulty.h"

static int save_path(int slot, char *path)
{
    if (!g_port.save_root || slot < 0 || slot >= 4) return 0;
    int n = SDL_snprintf(path, 1024, "%s/zoids-battle-squad-%d.sav", g_port.save_root, slot + 1);
    return n > 0 && n < 1024;
}

// Old fleet bits refer to rows of the original 18-model co-op list.
static int read_old_stock(SquadStock *stock, const uint8_t *data, int version)
{
    uint8_t wire[STOCK_BYTES] = {0};
    memcpy(wire, data, STOCK_V2_BYTES);
    if (!stock_decode(stock, wire)) return 0;
    if (version == 2) {
        for (unsigned i = 0; i < STOCK_SEATS; ++i)
            if (stock->kit[i].name[0] && !stock_add_model(stock, stock->kit[i].model)) return 0;
        return 1;
    }
    unsigned bits = zoids_get32(data + STOCK_V2_BYTES);
    if ((bits >> 18) || (bits & 15)) return 0;
    if (version == 3) bits = (bits & ~0x7fu) | 0x70u;
    for (unsigned i = STOCK_STARTERS; i < 18; ++i)
        if ((bits & (1u << i)) && !stock_add_model(stock, squad_legacy_model(i))) return 0;
    return 1;
}

int squad_read(int slot, SquadProgress *p, int *exists)
{
    char path[1024];
    if (!save_path(slot, path)) return -1;
    size_t n;
    uint8_t *data = SDL_LoadFile(path, &n);
    if (exists) *exists = data != NULL;
    if (!data) {
#ifdef _WIN32
        if (GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES) return -1;
        DWORD error = GetLastError();
        if (error != ERROR_FILE_NOT_FOUND && error != ERROR_PATH_NOT_FOUND) return -1;
#else
        struct stat st;
        if (!stat(path, &st) || errno != ENOENT) return -1;
#endif
        return squad_import_pair(slot, p);
    }
    const int version = n >= 20 && !memcmp(data, "Z4P", 3) ? data[3] - '0' : 0;
    const size_t sizes[] = {0, 20, 20 + STOCK_V2_BYTES, 24 + STOCK_V2_BYTES, 24 + STOCK_V2_BYTES,
                            24 + STOCK_V2_BYTES, 20 + STOCK_BYTES + ZOIDS_CAMPAIGN_FLAG_BYTES};
    int ok = version > 0 && version < (int)SDL_arraysize(sizes) && n == sizes[version] &&
             SDL_crc32(0, data, n - 4) == zoids_get32(data + n - 4);
    if (ok) {
        *p = (SquadProgress){.stage = zoids_get32(data + 4), .bp = zoids_get32(data + 8)};
        if (version >= 5) {
            p->ranked = data[12];
            p->rank_sum = data[13];
            p->variant = data[14];
        }
        ok = p->stage <= ZOIDS_BATTLE_STAGES && p->bp <= STOCK_MAX_BP &&
             p->variant < ZOIDS_BATTLE_VARIANTS &&
             (version >= 5 ? p->stage < ZOIDS_BATTLE_STAGES : p->stage == zoids_get32(data + 12)) &&
             p->ranked <= p->stage && p->rank_sum >= p->ranked && p->rank_sum <= 5 * p->ranked;
        if (ok && version == 6) {
            memcpy(p->flags, data + 16 + STOCK_BYTES, sizeof p->flags);
            // Byte 15 was reserved. Old stage-zero saves without a cleared
            // final are still on their first run. An ending starts a new run.
            p->run_started = data[15] == 1 || (!data[15] && !(p->flags[14] & 0xf0));
            ok = stock_decode(&p->stock, data + 16);
        } else if (ok) {
            // Old squad files never tracked clears. Seed their catalog just like a new slot.
            zoids_native_initial_flags(p->flags);
            if (version > 1) ok = read_old_stock(&p->stock, data + 16, version);
        }
    }
    SDL_free(data);
    return ok ? 1 : -1;
}

static int publish_save(const char *tmp, const char *path, int create)
{
#ifdef _WIN32
    return MoveFileExA(tmp, path, MOVEFILE_WRITE_THROUGH | (create ? 0 : MOVEFILE_REPLACE_EXISTING));
#else
    return renameat2(AT_FDCWD, tmp, AT_FDCWD, path, create ? RENAME_NOREPLACE : 0) == 0;
#endif
}

int squad_save(int slot, const SquadProgress *p, int create)
{
    char path[1024], tmp[1100];
    if (!save_path(slot, path) || !SDL_CreateDirectory(g_port.save_root)) return 0;
#ifdef _WIN32
    unsigned long pid = GetCurrentProcessId();
#else
    unsigned long pid = getpid();
#endif
    SDL_snprintf(tmp, sizeof tmp, "%s.%lu.tmp", path, pid);
    uint8_t data[20 + STOCK_BYTES + ZOIDS_CAMPAIGN_FLAG_BYTES] = {'Z', '4', 'P', '6'};
    zoids_put32(data + 4, p->stage);
    zoids_put32(data + 8, p->bp);
    data[12] = p->ranked;
    data[13] = p->rank_sum;
    data[14] = p->variant;
    data[15] = p->run_started ? 1 : 2;
    stock_encode(&p->stock, data + 16);
    memcpy(data + 16 + STOCK_BYTES, p->flags, sizeof p->flags);
    zoids_put32(data + sizeof data - 4, SDL_crc32(0, data, sizeof data - 4));
    if (SDL_SaveFile(tmp, data, sizeof data) && publish_save(tmp, path, create)) {
        port_log("SQUAD: saved slot=%d wins=%u bp=%u\n", slot, p->stage, p->bp);
        return 1;
    }
#ifdef _WIN32
    DeleteFileA(tmp);
#else
    unlink(tmp);
#endif
    return 0;
}

int squad_slot(int slot, PortOnlineSaveSlot *out)
{
    SquadProgress p = {0};
    int status = squad_read(slot, &p, NULL);
    *out = (PortOnlineSaveSlot){status, 0, p.stage, p.bp};
    return status;
}

// The selected record also determines which native clear bit the team earns.
int squad_arena(const SquadProgress *progress, ZoidsNetArena *arena)
{
    if (!zoids_catalog_arena(progress->stage, progress->variant, arena)) return 0;
    if (progress->difficulty > ZOIDS_BATTLE_EASY) return 0;
    arena->difficulty = progress->difficulty;
    return 1;
}
