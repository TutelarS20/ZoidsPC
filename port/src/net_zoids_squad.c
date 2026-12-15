/* Four-player quick match has no dependency on a two-player campaign save. */
#include "net_zoids_arena.h"
#include "net_zoids_wire.h"
#include "zoids_battle_spec.h"

ZoidsNetProposal zoids_squad_preset(unsigned player)
{
    ZoidsNetProposal p = {0};
    ZoidsNetLoadout *build = &p.loadout;
    build->pilot_id = player;
    build->zoid_id = 44; /* Shield Liger */
    build->color = player;
    build->option_id = ZOIDS_NET_NO_OPTION;
    build->mount_count = 2;
    for (unsigned i = 0; i < build->mount_count; ++i) {
        build->mounts[i].part_id = 18 + i;
        build->mounts[i].color_id = -1;
    }
    for (unsigned i = 0; i < 3; ++i) build->additional[i] = -1;
    return p;
}

static int valid_build(unsigned player, const ZoidsNetProposal *p)
{
    const ZoidsNetProposal expected = zoids_squad_preset(player);
    return zoids_proposal_equal(p, &expected);
}

static int valid_arena(const BattleConfig *config)
{
    ZoidsNetArena arena;
    return config->schema == ZOIDS_SQUAD_SCHEMA &&
           zoids_catalog_arena(config->campaign_stage, config->arena_variant, &arena) &&
           zoids_config_matches_arena(config, &arena);
}

int zoids_squad_start(int host, const char *ip, unsigned record)
{
    const ZoidsNetCatalog catalog = {valid_build, valid_arena};
    ZoidsNetArena arena;
    if (host && !zoids_catalog_arena(record / ZOIDS_BATTLE_VARIANTS,
                                     record % ZOIDS_BATTLE_VARIANTS, &arena)) return 0;
    if (!zoids_squad_open(host, ip, &catalog)) return 0;
    if (!host || zoids_lobby_set_arena(&arena)) return 1;
    zoids_lobby_stop();
    return 0;
}
