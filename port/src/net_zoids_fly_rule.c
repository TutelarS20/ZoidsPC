#include <stdio.h>
#include "port_host.h"
#include "net_zoids_fly_rule.h"
#include "net_zoids_wire.h"

/* Same fields as chkMapFly_vs3, but from the selected B record and
 * canonical human roster rather than the live map and offline save globals. */
enum { MAP_NO_FLY_OFFSET = 0x321d, PRM_MOVE_TYPE_OFFSET = 0xf8, MOVE_TYPE_FLYING = 3 };

static int read_field(const char *path, unsigned offset, void *out, unsigned size)
{
    const int entry = port_dvd_entry(path);
    return entry >= 0 && port_dvd_read(entry, out, offset, size) == size;
}

uint8_t zoids_fly_check(const BattleConfig *config)
{
    char path[48];
    uint8_t restricted, status = 0;
    snprintf(path, sizeof path, "menu/map_info_dat/B%03u.mg", (unsigned)config->arena_record_id);
    if (!read_field(path, MAP_NO_FLY_OFFSET, &restricted, sizeof restricted))
        return ZOIDS_FLY_DATA_MISSING;
    if (!restricted) return 0;

    for (unsigned player = 0; player < zoids_config_players(config); ++player) {
        uint8_t type[sizeof(uint32_t)];
        snprintf(path, sizeof path, "zoid/idp/zoid_%03u.prm",
                 (unsigned)config->roster[player].loadout.zoid_id);
        if (!read_field(path, PRM_MOVE_TYPE_OFFSET, type, sizeof type))
            status |= ZOIDS_FLY_DATA_MISSING;
        else if (zoids_get32(type) == MOVE_TYPE_FLYING)
            status |= 1u << player;
    }
    return status;
}

int zoids_fly_valid_status(uint8_t status)
{
    return !(status & ~(ZOIDS_FLY_PLAYERS | ZOIDS_FLY_DATA_MISSING));
}

const char *zoids_fly_message(uint8_t status, unsigned player)
{
    if (player < ZOIDS_PARTY_CAPACITY && (status & (1u << player)))
        return "YOUR ZOID CANNOT ENTER THIS ARENA";
    if (status & ZOIDS_FLY_PLAYERS)
        return "YOUR PARTNER'S ZOID CANNOT ENTER THIS ARENA";
    if (status & ZOIDS_FLY_DATA_MISSING)
        return "HOST COULD NOT CHECK THE ARENA FLIGHT RULE";
    return NULL;
}
