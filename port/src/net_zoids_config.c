#include "net_zoids_wire.h"
#include "net_zoids_arena.h"
#include "zoids_battle_spec.h"
#include "../../include/game_difficulty.h"

#include <string.h>

/* Preserve native rival slots. Squad seats 3 and 4 use the free ally slots. */
static const uint8_t allied_slots[ZOIDS_PARTY_CAPACITY] = {0, 1, 2, 4};
static const uint8_t rival_slots[ZOIDS_NET_MAX_CPU] = {3, 5, 7, 9, 11, 13, 15};

static int loadout_valid(const ZoidsNetLoadout *l)
{
    if (l->pilot_id >= 120 || l->zoid_id >= 300 || l->color > 0x7f ||
        l->mount_count > ZOIDS_NET_MAX_MOUNTS ||
        (l->option_id >= 450 && l->option_id != ZOIDS_NET_NO_OPTION) ||
        l->additional[0] < -1 || l->additional[1] < -1 || l->additional[2] < -1)
        return 0;
    for (unsigned i = 0; i < 3; ++i)
        if (l->additional[i] >= 450) return 0;
    for (unsigned m = 0; m < l->mount_count; ++m) {
        if (l->mounts[m].part_id < -1 || l->mounts[m].part_id >= 450 || l->mounts[m].color_id < -1 ||
            l->mounts[m].color_id > 0x7f)
            return 0;
    }
    return 1;
}

static size_t write_loadout(const ZoidsNetLoadout *l, uint8_t *o)
{
    size_t n = 8;
    zoids_put16(o, l->pilot_id); zoids_put16(o + 2, l->zoid_id);
    o[4] = l->color; o[5] = (uint8_t)l->option_id;
    o[6] = l->mount_count; o[7] = (uint8_t)(l->option_id >> 8);
    for (unsigned m = 0; m < l->mount_count; ++m) {
        zoids_put16(o + n, (uint16_t)l->mounts[m].part_id);
        zoids_put16(o + n + 2, (uint16_t)l->mounts[m].color_id); n += 4;
    }
    for (unsigned a = 0; a < 3; ++a) {
        zoids_put16(o + n, (uint16_t)l->additional[a]); n += 2;
    }
    return n;
}

static size_t read_loadout(ZoidsNetLoadout *l, const uint8_t *in, size_t len)
{
    size_t n = 8;
    if (len < ZOIDS_WIRE_LOADOUT || in[6] > ZOIDS_NET_MAX_MOUNTS ||
        len < ZOIDS_WIRE_LOADOUT + (size_t)in[6] * 4)
        return 0;
    l->pilot_id = zoids_get16(in); l->zoid_id = zoids_get16(in + 2);
    l->color = in[4]; l->option_id = (uint16_t)(in[5] | (uint16_t)in[7] << 8);
    l->mount_count = in[6];
    for (unsigned m = 0; m < l->mount_count; ++m) {
        l->mounts[m].part_id = (int16_t)zoids_get16(in + n);
        l->mounts[m].color_id = (int16_t)zoids_get16(in + n + 2); n += 4;
    }
    for (unsigned a = 0; a < 3; ++a) {
        l->additional[a] = (int16_t)zoids_get16(in + n); n += 2;
    }
    return n;
}

size_t zoids_proposal_encode(const ZoidsNetProposal *p, uint32_t generation,
                             uint8_t *out, size_t capacity)
{
    if (!out || !p || !generation || p->arena_record_id > 999 ||
        !loadout_valid(&p->loadout) ||
        capacity < ZOIDS_WIRE_PROPOSAL + (size_t)p->loadout.mount_count * 4)
        return 0;
    zoids_put32(out, generation);
    zoids_put16(out + 4, p->arena_record_id);
    return 6 + write_loadout(&p->loadout, out + 6);
}

int zoids_proposal_decode(ZoidsNetProposal *p, uint32_t *generation,
                           const uint8_t *in, size_t len)
{
    ZoidsNetProposal tmp = {0};
    if (len < ZOIDS_WIRE_PROPOSAL || !zoids_get32(in) ||
        read_loadout(&tmp.loadout, in + 6, len - 6) != len - 6 ||
        !loadout_valid(&tmp.loadout))
        return 0;
    tmp.arena_record_id = zoids_get16(in + 4);
    if (tmp.arena_record_id > 999) return 0;
    *p = tmp;
    *generation = zoids_get32(in);
    return 1;
}

int zoids_proposal_equal(const ZoidsNetProposal *a, const ZoidsNetProposal *b)
{
    uint8_t x[ZOIDS_WIRE_PROPOSAL + 4 * ZOIDS_NET_MAX_MOUNTS], y[sizeof x];
    const size_t n = zoids_proposal_encode(a, 1, x, sizeof x);
    return n && n == zoids_proposal_encode(b, 1, y, sizeof y) && !memcmp(x, y, n);
}

int zoids_config_validate(const BattleConfig *c)
{
    uint16_t last_cpu_spawn = 0;
    uint32_t spawn_mask = 0;
    if (!c || (c->schema != ZOIDS_NET_SCHEMA && c->schema != ZOIDS_SQUAD_SCHEMA)) return 0;
    const unsigned players = zoids_config_players(c);
    if (players < 2 || players > ZOIDS_PARTY_CAPACITY) return 0;
    if (c->rules_id != ZOIDS_NET_BATTLE_RULES_NATIVE ||
        !c->revision || !c->arena_fingerprint || c->physical_stage_id > 99 ||
        c->arena_record_id != zoids_battle_record_for_stage(c->campaign_stage, c->arena_variant) ||
        c->difficulty > ZOIDS_BATTLE_EASY ||
        (c->schema == ZOIDS_SQUAD_SCHEMA && c->difficulty != ZOIDS_BATTLE_NORMAL) ||
        c->roster_count <= players || c->roster_count > players + ZOIDS_NET_MAX_CPU)
        return 0;
    for (unsigned i = 0; i < c->roster_count; ++i) {
        const ZoidsNetRosterEntry *e = &c->roster[i];
        if (e->reserved) return 0;
        if (e->spawn_id >= ZOIDS_BATTLE_MAP_UNITS) return 0;
        if (i >= 2 && i < players) {
            if (e->spawn_id != c->roster[i - 2].spawn_id) return 0;
        } else {
            if (spawn_mask & (1u << e->spawn_id)) return 0;
            spawn_mask |= 1u << e->spawn_id;
        }
        if (i < players) {
            if (e->slot != allied_slots[i] || e->controller != zoids_controller_code(i) || e->team != 0 ||
                e->spawn_kind != ZOIDS_SPAWN_BUILD || !loadout_valid(&e->loadout))
                return 0;
        } else {
            if (i >= players + ZOIDS_NET_MAX_CPU ||
                e->slot != rival_slots[i - players] || e->controller != ZOIDS_CPU || e->team != 1 ||
                e->spawn_kind != ZOIDS_SPAWN_MAP || e->loadout.mount_count ||
                (i > players && e->spawn_id <= last_cpu_spawn))
                return 0;
            last_cpu_spawn = e->spawn_id;
        }
    }
    return 1;
}

int zoids_arena_equal(const ZoidsNetArena *a, const ZoidsNetArena *b)
{
    return a->arena_record_id == b->arena_record_id && a->physical_stage_id == b->physical_stage_id &&
           a->rules_id == b->rules_id && a->fingerprint == b->fingerprint &&
           a->campaign_stage == b->campaign_stage && a->arena_variant == b->arena_variant &&
           a->difficulty == b->difficulty && a->cpu_count == b->cpu_count &&
           !memcmp(a->human_spawn, b->human_spawn, sizeof a->human_spawn) &&
           !memcmp(a->cpu_spawn, b->cpu_spawn, a->cpu_count * sizeof a->cpu_spawn[0]);
}

int zoids_config_apply_arena(BattleConfig *c, const ZoidsNetArena *a)
{
    if (!a || !a->cpu_count || a->cpu_count > ZOIDS_NET_MAX_CPU) return 0;
    c->rules_id = a->rules_id;
    c->arena_record_id = a->arena_record_id;
    c->physical_stage_id = a->physical_stage_id;
    c->arena_fingerprint = a->fingerprint;
    c->campaign_stage = a->campaign_stage;
    c->arena_variant = a->arena_variant;
    c->difficulty = a->difficulty;
    const unsigned players = zoids_config_players(c);
    if (players < 2 || players > ZOIDS_PARTY_CAPACITY) return 0;
    c->roster_count = players + a->cpu_count;
    for (unsigned i = 0; i < players; ++i) {
        c->roster[i] = (ZoidsNetRosterEntry){
            .slot = allied_slots[i], .controller = zoids_controller_code(i),
            .spawn_id = a->human_spawn[i % 2]};
    }
    for (unsigned i = players; i < c->roster_count; ++i) {
        c->roster[i] = (ZoidsNetRosterEntry){
            .slot = rival_slots[i - players], .team = 1, .controller = ZOIDS_CPU,
            .spawn_kind = ZOIDS_SPAWN_MAP, .spawn_id = a->cpu_spawn[i - players]};
    }
    return 1;
}

int zoids_config_matches_arena(const BattleConfig *c, const ZoidsNetArena *a)
{
    if (!a || !zoids_config_validate(c) || c->rules_id != a->rules_id ||
        c->arena_record_id != a->arena_record_id || c->physical_stage_id != a->physical_stage_id ||
        c->arena_fingerprint != a->fingerprint || c->difficulty != a->difficulty ||
        c->campaign_stage != a->campaign_stage || c->arena_variant != a->arena_variant ||
        c->roster_count != zoids_config_players(c) + a->cpu_count ||
        c->roster[0].spawn_id != a->human_spawn[0] || c->roster[1].spawn_id != a->human_spawn[1])
        return 0;
    for (unsigned i = 0; i < a->cpu_count; ++i)
        if (c->roster[zoids_config_players(c) + i].spawn_id != a->cpu_spawn[i]) return 0;
    return 1;
}

static size_t write_config(const BattleConfig *c, uint8_t *o, int with_digest)
{
    size_t n = ZOIDS_WIRE_CONFIG_HEADER;
    memset(o, 0, ZOIDS_WIRE_CONFIG_HEADER);
    zoids_put16(o, c->schema); zoids_put16(o + 2, c->rules_id);
    zoids_put32(o + 4, c->revision);
    if (with_digest) memcpy(o + 8, c->digest, 32);
    zoids_put16(o + 40, c->arena_record_id); zoids_put16(o + 42, c->physical_stage_id);
    zoids_put32(o + 44, c->arena_fingerprint);
    o[48] = c->roster_count;
    o[ZOIDS_WIRE_CONFIG_DIFFICULTY] = c->difficulty;
    o[ZOIDS_WIRE_CONFIG_STAGE] = c->campaign_stage;
    o[ZOIDS_WIRE_CONFIG_VARIANT] = c->arena_variant;
    if (c->schema == ZOIDS_SQUAD_SCHEMA) o[n++] = c->player_count;
    for (unsigned i = 0; i < c->roster_count; ++i) {
        const ZoidsNetRosterEntry *e = &c->roster[i];
        o[n] = e->slot; o[n + 1] = e->team; o[n + 2] = e->controller;
        o[n + 3] = e->spawn_kind; zoids_put16(o + n + 4, e->spawn_id);
        o[n + 6] = o[n + 7] = 0;
        n += 8;
        if (e->spawn_kind != ZOIDS_SPAWN_MAP) n += write_loadout(&e->loadout, o + n);
        else {
            memset(o + n, 0, ZOIDS_WIRE_LOADOUT);
            n += ZOIDS_WIRE_LOADOUT;
        }
    }
    return n;
}

int zoids_config_digest(const BattleConfig *c, uint8_t digest[32])
{
    uint8_t wire[2048];
    size_t n;
    uint32_t h[8] = {2166136261u, 0x9e3779b9u, 0x85ebca6bu, 0xc2b2ae35u,
                     0x27d4eb2fu, 0x165667b1u, 0xd3a2646cu, 0xfd7046c5u};
    if (!digest || !zoids_config_validate(c)) return 0;
    n = write_config(c, wire, 0);
    if (n > ZOIDS_NET_MAX_PAYLOAD) return 0;
    for (size_t i = 0; i < n; ++i)
        for (unsigned k = 0; k < 8; ++k)
            h[k] = (h[k] ^ (uint32_t)(wire[i] + k * 29u)) * 16777619u;
    for (unsigned k = 0; k < 8; ++k) zoids_put32(digest + k * 4, h[k]);
    return 1;
}

size_t zoids_config_encode(const BattleConfig *c, uint8_t *out, size_t cap)
{
    uint8_t wire[2048];
    uint8_t digest[32];
    size_t n;
    if (!out || !zoids_config_digest(c, digest)) return 0;
    n = write_config(c, wire, 0);
    if (n > cap || n > ZOIDS_NET_MAX_PAYLOAD) return 0;
    memcpy(wire + 8, digest, sizeof digest);
    memcpy(out, wire, n);
    return n;
}

int zoids_config_decode(BattleConfig *c, const uint8_t *in, size_t len)
{
    BattleConfig t;
    uint8_t digest[32];
    size_t n = ZOIDS_WIRE_CONFIG_HEADER;
    if (!c || !in || len < n || len > ZOIDS_NET_MAX_PAYLOAD)
        return 0;
    memset(&t, 0, sizeof t);
    t.schema = zoids_get16(in); t.rules_id = zoids_get16(in + 2);
    t.revision = zoids_get32(in + 4);
    memcpy(t.digest, in + 8, 32);
    t.arena_record_id = zoids_get16(in + 40); t.physical_stage_id = zoids_get16(in + 42);
    t.arena_fingerprint = zoids_get32(in + 44);
    t.roster_count = in[48];
    t.difficulty = in[ZOIDS_WIRE_CONFIG_DIFFICULTY];
    t.campaign_stage = in[ZOIDS_WIRE_CONFIG_STAGE];
    t.arena_variant = in[ZOIDS_WIRE_CONFIG_VARIANT];
    if (t.schema == ZOIDS_SQUAD_SCHEMA) {
        if (n == len || in[n] < 2 || in[n] > ZOIDS_PARTY_CAPACITY) return 0;
        t.player_count = in[n++];
    }
    if (t.roster_count < 3 || t.roster_count > zoids_config_players(&t) + ZOIDS_NET_MAX_CPU) return 0;
    for (unsigned i = 0; i < t.roster_count; ++i) {
        if (n + ZOIDS_WIRE_ENTRY > len || in[n+6] || in[n+7]) return 0;
        ZoidsNetRosterEntry *e = &t.roster[i];
        e->slot = in[n]; e->team = in[n+1]; e->controller = in[n+2];
        e->spawn_kind = in[n+3]; e->spawn_id = zoids_get16(in+n+4); n += 8;
        if (e->spawn_kind != ZOIDS_SPAWN_MAP) {
            size_t size = read_loadout(&e->loadout, in + n, len - n);
            if (!size) return 0;
            n += size;
        } else {
            for (unsigned k = 0; k < ZOIDS_WIRE_LOADOUT; ++k)
                if (in[n+k]) return 0;
            n += ZOIDS_WIRE_LOADOUT;
        }
    }
    if (n != len || !zoids_config_digest(&t, digest) ||
        memcmp(digest, t.digest, sizeof digest) != 0)
        return 0;
    *c = t;
    return 1;
}
