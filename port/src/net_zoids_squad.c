/* Four-player quick match has no dependency on a two-player campaign save. */
#include "net_zoids_arena.h"
#include "net_zoids_wire.h"
#include "zoids_battle_spec.h"
#include "port_debug.h"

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
#ifdef ENABLE_DEBUG_MENU
    // Isolated Battle/Squad test presets only. Both ends validate the same kit.
    const int probe = port_dbg_int("weapon_probe");
    if (probe == 6) {
        if (!player) build->option_id = 103;
        if (player == 1) {
            build->zoid_id = 169;
            build->mounts[0].part_id = 190;
            build->mounts[1].part_id = 316;
        }
    } else if (probe == 1 || probe == 2) {
        const unsigned options[] = {277, 399, 103, 398};
        build->option_id = options[(player + (probe == 2 ? 2 : 0)) % 4];
    } else if (probe >= 3 && probe <= 5) {
        // The lobby validates before the factory tables are loaded.
        static const int kits[][5] = { // model, point, part, point, part
            {44, 0, 18, 1, 19}, {145, 0, 69, 3, 310},
            {44, 0, 264, 1, 19}, {169, 0, 190, 1, 316},
            {275, 2, 55, 4, 57}, {44, 0, 18, 1, 19}
        };
        const int *kit = kits[(probe - 3) * 2 + player % 2];
        build->zoid_id = kit[0];
        // Model 169 has no fourth palette (b33_D) in the VS III data.
        if (kit[0] == 169 && player == 3) build->color = 0;
        build->mount_count = 1 + (kit[1] > kit[3] ? kit[1] : kit[3]);
        for (unsigned i = 0; i < build->mount_count; ++i) {
            build->mounts[i].color_id = -1;
            build->mounts[i].part_id = i == kit[1] ? kit[2] : i == kit[3] ? kit[4] : -1;
        }
        if (probe == 3) build->option_id = player % 2 ? 280 : 102;
    }
#endif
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
