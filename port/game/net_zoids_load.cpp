extern "C" {
#include "../../src/zoid/zoid_internal.h"
#include "../../src/zoid/zoid_vs3_internal.h"
#include "../../src/zoid/zoid_vs3.h"
#include "net_zoids_load.h"
#include "../src/port_debug.h"

extern s32 infoLoadZoid0(ZoidState *zoid, void *info);
extern s32 infoLoadZoid1(ZoidState *zoid, void *info);
extern int zoids_loaded_weapon(int index, int *color, int *ammo);

enum {
    MapStartHeightMode = 0xbe,
    MapUnitBehavior = 0x1fa, MapUnitBehaviorSeconds = 0x1fb
};

static bool init_unit(const ZoidsNetRosterEntry &entry, const MapUnitV2 &anchor)
{
    ZoidState *zoid = &((ZoidState *)Zoid)[entry.slot];
    MapUnitV2 &unit = mgI.units[entry.spawn_id];
    if (entry.spawn_kind != ZOIDS_SPAWN_MAP) {
        ZoidInit1_vs3(zoid, entry.slot, entry.team);
        if (entry.controller != ZOIDS_HOST) zoid->field_20A0 = unit.f10E | (unit.f10C << 8);
        port_log("ZOIDS BATTLE: destination Zoid[%d] human team=%d MapUnit[%d]\n",
                 entry.slot, entry.team, entry.spawn_id);
    } else {
        if (!infoLoadZoid0(zoid, &unit.info) || !zoid->joint) return false;
        zoid->gene_x = (s16)(u16)unit.x;
        zoid->gene_z = (s16)(u16)unit.z;
        zoid_vs3(zoid)->start_height_20ac = (s16)((u32)unit.x >> 16);
        zoid_vs3(zoid)->start_height_mode_20b0 = *((s8 *)&unit + MapStartHeightMode);
        zoid->field_20BC = *((s8 *)&unit + MapUnitBehavior);
        zoid->field_20B8 = zoid->field_20B4 =
            *((s8 *)&unit + MapUnitBehaviorSeconds) * ZOIDS_RESULT_TICKS_PER_SECOND;
        if (!infoLoadZoid1(zoid, &unit.info)) return false;
        port_log("ZOIDS BATTLE: MapUnit[%d] -> Zoid[%d] CPU team=%d model=%d\n",
                 entry.spawn_id, entry.slot, entry.team, unit.info);
    }
    if (!zoid->joint) return false;
    zoid->slot = entry.team;
    MapUnitV2 placement = unit;
    const int player = zoids_roster_identity_for_slot(entry.slot);
    if (zoids_squad_active() && player >= 0) {
        // B005 curves inward behind the second start. Place two pairs
        // ahead of the leader, preserving each unit's encoded height.
        const float angle = (s16)anchor.heading * 0.01745329252f;
        const float forward = player & 1 ? 56.f : 8.f;
        const float lateral = player < 2 ? 24.f : -32.f;
        const s16 x = (s16)anchor.x + (s16)(forward * sinf(angle) + lateral * cosf(angle));
        const s16 z = (s16)anchor.z + (s16)(forward * cosf(angle) - lateral * sinf(angle));
        placement.x = (unit.x & 0xffff0000u) | (u16)x;
        placement.z = (unit.z & 0xffff0000u) | (u16)z;
    }
    ZoidStartPos_vs3(zoid, &placement);
    if (zoids_squad_active())
        port_log("SQUAD: spawn player=%d slot=%u x=%.1f y=%.1f z=%.1f\n",
                 player, entry.slot, zoid->position[0], zoid->position[1], zoid->position[2]);
    return true;
}

void zoids_init_attempt_units(void)
{
    BattleConfig config;
    if (zoids_lobby_attempt(0, &config)) {
        for (unsigned i = 0; i < config.roster_count; ++i)
            if (!init_unit(config.roster[i], mgI.units[config.roster[0].spawn_id])) {
                port_log("ZOIDS BATTLE: controlled roster load failure MapUnit[%d]\n",
                         config.roster[i].spawn_id);
                zoids_lobby_cancel();
                return;
            }
        return;
    }
    zoids_lobby_cancel();
}

static void hash_word(uint32_t &hash, uint32_t value)
{
    constexpr uint32_t FnvPrime = 16777619u;
    for (unsigned i = 0; i < sizeof value; ++i, value >>= 8)
        hash = (hash ^ (u8)value) * FnvPrime;
}

static void hash_float(uint32_t &hash, f32 value)
{
    uint32_t bits;
    __builtin_memcpy(&bits, &value, sizeof bits);
    hash_word(hash, bits);
}

static bool identify_weapons(const ZoidState &z, const ZoidsNetLoadout *build, uint32_t &hash)
{
    for (unsigned i = 0; i < sizeof z.weapon_slots / sizeof *z.weapon_slots; ++i) {
        int color = 0, ammo = 0;
        const int part = zoids_loaded_weapon(z.weapon_slots[i].weapon, &color, &ammo);
        if (build && i < build->mount_count && build->mounts[i].part_id > 0 &&
            part != build->mounts[i].part_id) return false;
        hash_word(hash, part);
        hash_word(hash, color);
        hash_word(hash, ammo);
    }
    return true;
}

static bool identify_unit(const ZoidsNetRosterEntry &entry, uint32_t &hash)
{
    const ZoidState &z = ((const ZoidState *)Zoid)[entry.slot];
    const bool map = entry.spawn_kind == ZOIDS_SPAWN_MAP;
    const int model = map ? mgI.units[entry.spawn_id].info : entry.loadout.zoid_id;
    if (!z.joint || z.slot != entry.team || z.type != model ||
        (!map && (z.person != entry.loadout.pilot_id || z.field_1E9A != entry.loadout.color)) ||
        zoids_roster_controller_for_slot(entry.slot) != entry.controller) return false;
    hash_word(hash, entry.slot | entry.controller << 8 | entry.spawn_id << 16);
    hash_word(hash, z.type);
    hash_word(hash, z.person);
    hash_word(hash, z.slot);
    hash_word(hash, z.health);
    hash_word(hash, z.field_1E9A);
    hash_word(hash, z.option_type);
    hash_word(hash, z.field_1EA0);
    for (const auto part : z.additional_parts) hash_word(hash, part);
    for (const auto coordinate : z.position) hash_float(hash, coordinate);
    hash_float(hash, z.heading);
    return identify_weapons(z, map ? nullptr : &entry.loadout, hash);
}

int zoids_commit_attempt_roster(const ZoidsNetPrepare *attempt)
{
    BattleConfig config;
    if (zoids_lobby_state() != ZOIDS_STATE_PREPARING || !zoids_lobby_attempt(0, &config))
        return 0;
    uint32_t hash = 2166136261u;
    unsigned occupied = 0;
    for (unsigned i = 0; i < config.roster_count; ++i) {
        const auto &entry = config.roster[i];
        if (!identify_unit(entry, hash)) {
            port_log("ZOIDS BATTLE: post-load mismatch slot=%u source=%u\n", entry.slot, entry.spawn_id);
            return 0;
        }
        occupied |= 1u << entry.slot;
    }
    for (unsigned i = 0; i < ZOIDS_NET_MAX_SLOTS; ++i)
        if (!!((const ZoidState *)Zoid)[i].joint != !!(occupied & (1u << i))) return 0;
    if (!hash) hash = 1;
    if (zoids_battle_debug_active() && zoids_lobby_player() == ZOIDS_JOIN &&
        port_dbg_int("zb_roster_mismatch")) hash ^= (hash == 1 ? 2u : 1u);
    port_log("ZOIDS BATTLE: post-load roster attempt=%u identity=%08x slots=%04x\n",
             attempt->attempt_id, hash, occupied);
    return zoids_lobby_loaded(attempt, hash);
}
}
