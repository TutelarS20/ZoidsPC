/* Phase 1 compatibility key: the arena/spawns, fighter and gameplay tables
   used by this ruleset. Cosmetic replacements need not be identical. */
#include "net_internal.h"
#include "net_rules.h"
#include "port.h"
#include "../include/port_host.h"
#include <stdio.h>

int net_content_id(unsigned int *id)
{
    char mission_map[64];
    const char *duel_files[] = {
        "menu/map_info_dat/V000.mg", "stage/st00.dat", "zoid/a03.dat",
        "etc/n_Zoid.dat", "etc/n_Parts.dat", "etc/n_Bullet.dat"
    };
    const char *mission_files[] = {
        mission_map, 0, "zoid/a03.dat",
        "etc/n_Zoid.dat", "etc/n_Parts.dat", "etc/n_Bullet.dat"
    };
    const int mission = net_mission();
    const char *const *files = duel_files;
    unsigned file_count = sizeof duel_files / sizeof duel_files[0];
    if (mission != 0) {
        /* rdMapInfo_vs3(mode=1) uses this BL campaign path and mission number. */
        snprintf(mission_map, sizeof mission_map,
                 "menu/map_info_dat_US/M%03d.mg", mission);
        files = mission_files;
        file_count = sizeof mission_files / sizeof mission_files[0];
        int map_entry = port_dvd_entry(mission_map);
        unsigned char stage_bytes[4];
        if (map_entry < 0 || port_dvd_read(map_entry, stage_bytes, 0x2ad4, 4) != 4) {
            port_log("LAN: missing mission stage field %s\n", mission_map);
            return 0;
        }
        unsigned stage = (unsigned)stage_bytes[0] | ((unsigned)stage_bytes[1] << 8) |
                         ((unsigned)stage_bytes[2] << 16) | ((unsigned)stage_bytes[3] << 24);
        static char stage_path[32];
        snprintf(stage_path, sizeof stage_path, "stage/st%02u.dat", stage);
        mission_files[1] = stage_path;
    }
    unsigned int hash = 2166136261u;
    const unsigned int rules[] = { NET_MAP, NET_FIGHTER, NET_CANNON, NET_MISSILE, (unsigned int)net_coop(),
                                   (unsigned int)net_mission() };
    for (unsigned i = 0; i < sizeof rules / sizeof rules[0]; ++i)
        hash = (hash ^ rules[i]) * 16777619u;
    unsigned char buf[16384];
    for (unsigned i = 0; i < file_count; ++i) {
        int entry = port_dvd_entry(files[i]);
        long long size = entry < 0 ? 0 : port_dvd_entry_size(entry);
        if (size <= 0) {
            port_log("LAN: missing %s data %s\n",
                     mission ? "mission" : "duel", files[i]);
            return 0;
        }
        hash = (hash ^ (unsigned int)size) * 16777619u;
        for (long long offset = 0; offset < size;) {
            int n = (int)(size-offset < (long long)sizeof buf ? size-offset : sizeof buf);
            if (port_dvd_read(entry, buf, offset, n) != n) return 0;
            for (int j = 0; j < n; ++j) hash = (hash ^ buf[j]) * 16777619u;
            offset += n;
        }
    }
    *id = hash;
    return 1;
}

/* New ZOIDS BATTLE online fingerprints. These helpers are deliberately not
   called by the CLI/session path; their caller must be behind that profile's
   development gate. */
static int zoids_hash_file(unsigned int *hash, const char *path)
{
    int entry = port_dvd_entry(path);
    long long size = entry < 0 ? 0 : port_dvd_entry_size(entry);
    unsigned char buf[16384];
    if (size <= 0) return 0;
    for (const unsigned char *p = (const unsigned char *)path; *p; ++p)
        *hash = (*hash ^ *p) * 16777619u;
    *hash = (*hash ^ 0xffu) * 16777619u;
    *hash = (*hash ^ (unsigned int)size) * 16777619u;
    for (long long offset = 0; offset < size;) {
        int n = (int)(size - offset < (long long)sizeof buf
                      ? size - offset : (long long)sizeof buf);
        if (port_dvd_read(entry, buf, offset, n) != n) return 0;
        for (int i = 0; i < n; ++i)
            *hash = (*hash ^ buf[i]) * 16777619u;
        offset += n;
    }
    return 1;
}

int zoids_battle_common_fingerprint(unsigned int *id)
{
    static const char *const files[] = {
        "etc/n_Zoid.dat", "etc/n_Parts.dat", "etc/n_Bullet.dat"
    };
    unsigned int hash = 2166136261u;
    if (!id) return 0;
    for (unsigned i = 0; i < sizeof files / sizeof files[0]; ++i)
        if (!zoids_hash_file(&hash, files[i])) return 0;
    *id = hash;
    return 1;
}

int zoids_battle_arena_fingerprint(const char *record_path,
                                   unsigned int physical_stage_id,
                                   unsigned int *id)
{
    unsigned char stage_bytes[4];
    char stage_path[32];
    int entry;
    unsigned int stored_stage, hash = 2166136261u;
    if (!record_path || !id) return 0;
    entry = port_dvd_entry(record_path);
    if (entry < 0 || port_dvd_entry_size(entry) <= 0 ||
        port_dvd_read(entry, stage_bytes, 0x2ad4, 4) != 4)
        return 0;
    stored_stage = (unsigned int)stage_bytes[0] |
                   ((unsigned int)stage_bytes[1] << 8) |
                   ((unsigned int)stage_bytes[2] << 16) |
                   ((unsigned int)stage_bytes[3] << 24);
    if (stored_stage != physical_stage_id) return 0;
    snprintf(stage_path, sizeof stage_path, "stage/st%02u.dat",
             physical_stage_id);
    if (!zoids_hash_file(&hash, record_path) ||
        !zoids_hash_file(&hash, stage_path))
        return 0;
    /* game0_vs3 falls back to stage 3 if either stage resource is absent. */
    snprintf(stage_path, sizeof stage_path, "stage/skymap%02u.dat", physical_stage_id);
    if (!zoids_hash_file(&hash, stage_path)) return 0;
    *id = hash;
    return 1;
}
