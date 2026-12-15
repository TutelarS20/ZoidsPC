#include "net_zoids_arena.h"
#include "net_zoids_wire.h"
#include "zoids_battle_spec.h"
#include "net_internal.h"
#include "port.h"
#include "port_host.h"

#include <stdio.h>
#include <string.h>

enum {
    MAP_UNITS = 0x12c, MAP_UNIT_BYTES = 0x24c, UNIT_KIND = 0x20,
    UNIT_X = 0xb0, UNIT_Z = 0xb8, UNIT_ENABLED = 0xbc, UNIT_MODEL = 0xc0,
    UNIT_HUMAN_INDEX = 0x111, MAP_CONDITION = 0x2aa8, MAP_PHYSICAL_STAGE = 0x2ad4,
    MAP_GENES = 0x2c6c, MAP_GENE_BYTES = 0x68, MAP_GENE_COUNT = 10,
    GENE_COUNT = 0x64, MAP_TIMER = 0x308a, MAP_REQUIRED_BYTES = MAP_TIMER + 2
};

static const uint8_t *unit_at(const uint8_t *map, unsigned index)
{
    return map + MAP_UNITS + index * MAP_UNIT_BYTES;
}

int zoids_stress_enemies;

// Only --squad-test B005. Use identical placements for the catalog and
// the live map. Keep the original pair and add alternating left/right ranks.
void zoids_stress_map(void *map)
{
    for (int i = 2; i < zoids_stress_enemies; ++i) {
        const uint8_t *source = unit_at(map, 1 + i % 2);
        uint8_t *copy = (uint8_t *)map + MAP_UNITS + (i + 3) * MAP_UNIT_BYTES;
        memcpy(copy, source, MAP_UNIT_BYTES);
        const int z = (int16_t)zoids_get16(source + UNIT_Z);
        zoids_put16(copy + UNIT_Z, (uint16_t)(z + (i % 2 ? -1 : 1) * 55 * (i / 2)));
    }
}

static int read_spawns(const uint8_t *map, ZoidsBattleSpawns *spawns)
{
    ZoidsBattleUnit units[ZOIDS_BATTLE_MAP_UNITS];
    for (unsigned i = 0; i < ZOIDS_BATTLE_MAP_UNITS; ++i) {
        const uint8_t *u = unit_at(map, i);
        units[i] = (ZoidsBattleUnit){(int)zoids_get32(u + UNIT_KIND), u[UNIT_ENABLED],
                                   u[UNIT_HUMAN_INDEX], (int)zoids_get32(u + UNIT_MODEL)};
    }
    if (!zoids_battle_spawns(units, spawns)) return 0;
    const uint8_t *leader = unit_at(map, spawns->leader), *ally = unit_at(map, spawns->ally);
    return zoids_get16(leader + UNIT_X) != zoids_get16(ally + UNIT_X) ||
           zoids_get16(leader + UNIT_Z) != zoids_get16(ally + UNIT_Z);
}

static int static_map(const uint8_t *map)
{
    if (zoids_get32(map + MAP_CONDITION)) return 0;
    for (unsigned i = 0; i < MAP_GENE_COUNT; ++i) {
        const uint8_t *gene = map + MAP_GENES + i * MAP_GENE_BYTES;
        if (*gene && (int)zoids_get32(gene + GENE_COUNT) > 0) return 0;
    }
    return 1;
}

int zoids_catalog_arena(unsigned stage, unsigned variant, ZoidsNetArena *out)
{
    const int record = zoids_battle_record_for_stage(stage, variant);
    if (!out || record < 0) return 0;
    char path[48];
    uint8_t map[MAP_REQUIRED_BYTES];
    ZoidsBattleSpawns spawns;
    snprintf(path, sizeof path, "menu/map_info_dat/B%03d.mg", record);
    const int entry = port_dvd_entry(path);
    if (entry < 0 || port_dvd_read(entry, map, 0, sizeof map) != sizeof map ||
        !static_map(map)) return 0;
    if (zoids_stress_enemies && record == 5) zoids_stress_map(map);
    if (!read_spawns(map, &spawns)) return 0;
    const unsigned physical = zoids_get32(map + MAP_PHYSICAL_STAGE);
    unsigned fingerprint;
    if (physical > 99 || !zoids_battle_arena_fingerprint(path, physical, &fingerprint))
        return 0;
    *out = (ZoidsNetArena){
        .arena_record_id = (uint16_t)record, .physical_stage_id = (uint16_t)physical,
        .campaign_stage = (uint8_t)stage, .arena_variant = (uint8_t)variant,
        .rules_id = ZOIDS_NET_BATTLE_RULES_NATIVE, .fingerprint = fingerprint,
        .human_spawn = {(uint16_t)spawns.leader, (uint16_t)spawns.ally},
        .cpu_count = (uint8_t)spawns.rival_count
    };
    for (unsigned i = 0; i < spawns.rival_count; ++i) out->cpu_spawn[i] = spawns.rival[i];
    return 1;
}
