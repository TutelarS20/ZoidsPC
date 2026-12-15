#include "net_squad_stock.h"
#include "net_zoids_wire.h"
#include <string.h>

#include "../../include/zoids_battle_starters.h"

static const unsigned starters[STOCK_STARTERS] = {VS3_STARTING_ZOIDS};

unsigned stock_starter(unsigned seat) { return starters[seat]; }

int stock_is_starter(unsigned model)
{
    for (unsigned i = 0; i < STOCK_STARTERS; ++i)
        if (starters[i] == model) return 1;
    return 0;
}

int stock_has_model(const SquadStock *stock, unsigned model)
{
    if (model >= STOCK_MODELS) return 0;
    // Existing saves start with a zero bitset. Each bit records a change
    // from the starting roster, so a sold starter stays sold after loading.
    return stock_is_starter(model) != !!(stock->fleet[model / 8] & (1u << (model % 8)));
}

// A larger returning party can borrow a starter for a missing seat.
// A loan is visible only while assigned and never has a resale value.
int stock_in_hangar(const SquadStock *stock, unsigned model)
{
    return stock_has_model(stock, model) ||
           (stock_is_starter(model) && stock_owner(stock, model) >= 0);
}

void stock_assign_models(const SquadStock *stock, SquadKit players[STOCK_SEATS])
{
    uint8_t taken[STOCK_MODELS] = {0};
    for (unsigned i = 0; i < STOCK_SEATS; ++i) {
        if (!players[i].name[0]) continue;
        unsigned model = players[i].model;
        if (!stock_has_model(stock, model) || taken[model])
            players[i].model = STOCK_MODELS;
        else
            taken[model] = 1;
    }
    for (unsigned i = 0; i < STOCK_SEATS; ++i) {
        if (players[i].model != STOCK_MODELS) continue;
        unsigned model = 0;
        while (model < STOCK_MODELS && (taken[model] || !stock_has_model(stock, model))) ++model;
        if (model == STOCK_MODELS) {
            _Static_assert(STOCK_STARTERS >= STOCK_SEATS, "one starter per seat");
            unsigned j = 0;
            while (taken[starters[j]]) ++j;
            model = starters[j];
        }
        taken[model] = 1;
        players[i].model = model;
    }
}

static unsigned fleet_size(const SquadStock *stock)
{
    unsigned count = 0;
    for (unsigned i = 0; i < STOCK_MODELS; ++i) count += stock_in_hangar(stock, i);
    return count;
}

int stock_add_model(SquadStock *stock, unsigned model)
{
    if (model >= STOCK_MODELS) return 0;
    if (stock_has_model(stock, model)) return 1;
    if (!stock_in_hangar(stock, model) && fleet_size(stock) >= STOCK_CAPACITY) return 0;
    stock->fleet[model / 8] ^= 1u << (model % 8);
    return 1;
}

int stock_owner(const SquadStock *stock, unsigned model)
{
    for (unsigned i = 0; i < STOCK_SEATS; ++i)
        if (stock->kit[i].name[0] && stock->kit[i].model == model) return (int)i;
    return -1;
}

int stock_select(SquadStock *stock, unsigned seat, unsigned model)
{
    if (seat >= STOCK_SEATS || !stock->kit[seat].name[0] || model >= STOCK_MODELS) return STOCK_INVALID;
    SquadKit *kit = &stock->kit[seat];
    if (kit->model == model) return STOCK_OK;
    if (stock_owner(stock, model) >= 0) return STOCK_IN_USE;
    kit->model = model;
    memset(kit->part, 0, sizeof kit->part);
    return STOCK_OK;
}

// Buying unlocks a shared model. Only one active seat may equip it.
int stock_trade(SquadStock *stock, unsigned *bp, unsigned action, unsigned model, int price)
{
    if (model >= STOCK_MODELS || price <= 0) return STOCK_INVALID;
    if (action == STOCK_BUY_ZOID) {
        if (stock_has_model(stock, model)) return STOCK_OWNED;
        if (*bp < (unsigned)price) return STOCK_POOR;
        if (!stock_add_model(stock, model)) return STOCK_FULL;
        *bp -= price;
    } else if (action == STOCK_SELL_ZOID) {
        if (!stock_has_model(stock, model)) return STOCK_EMPTY;
        if (stock_owner(stock, model) >= 0) return STOCK_IN_USE;
        if ((unsigned)price > STOCK_MAX_BP || *bp > STOCK_MAX_BP - price) return STOCK_FULL;
        *bp += price;
        stock->fleet[model / 8] ^= 1u << (model % 8);
    } else
        return STOCK_INVALID;
    return STOCK_OK;
}

unsigned stock_free(const SquadStock *s, unsigned part)
{
    if (!part || part >= STOCK_PARTS) return 0;
    unsigned n = s->owned[part];
    for (unsigned i = 0; i < STOCK_SEATS; ++i)
        for (unsigned j = 0; j < STOCK_POINTS; ++j)
            if (s->kit[i].part[j] == part && n) --n;
    return n;
}

int stock_apply(SquadStock *s, unsigned *bp, unsigned seat, unsigned action, unsigned point, unsigned part,
                unsigned price)
{
    if (seat >= STOCK_SEATS || point >= STOCK_POINTS || part >= STOCK_PARTS) return STOCK_INVALID;
    uint16_t *installed = &s->kit[seat].part[point];
    if (action == STOCK_RESET) {
        *installed = 0;
        return STOCK_OK;
    }
    if (action == STOCK_STRIP) {
        memset(s->kit[seat].part, 0, sizeof s->kit[seat].part);
        return STOCK_OK;
    }
    if (!part || !price) return STOCK_INVALID;
    if (action == STOCK_SELL_PART) {
        if (!stock_free(s, part)) return STOCK_EMPTY;
        if (price > STOCK_MAX_BP || *bp > STOCK_MAX_BP - price) return STOCK_FULL;
        --s->owned[part];
        *bp += price;
        return STOCK_OK;
    }
    if (action == STOCK_BUY) {
        unsigned total = 0;
        for (unsigned i = 1; i < STOCK_PARTS; ++i) total += s->owned[i];
        if (total >= 450) return STOCK_FULL;
        if (price > *bp) return STOCK_POOR;
        if (s->owned[part] == UINT8_MAX) return STOCK_FULL;
        *bp -= price;
        ++s->owned[part];
        return STOCK_OK;
    }
    if (action != STOCK_EQUIP) return STOCK_INVALID;
    if (*installed != part && !stock_free(s, part)) return STOCK_EMPTY;
    *installed = (uint16_t)part;
    return STOCK_OK;
}

// On reconnect the same players can arrive in a different order. Never
// duplicate a kit if two players happened to choose the same nickname.
void stock_rebind(SquadStock *s, const SquadKit players[STOCK_SEATS])
{
    SquadKit old[STOCK_SEATS];
    memcpy(old, s->kit, sizeof old);
    for (unsigned i = 0; i < STOCK_SEATS; ++i) {
        s->kit[i] = players[i];
        if (!players[i].name[0]) continue;
        for (unsigned j = 0; j < STOCK_SEATS; ++j) {
            if (old[j].model != players[i].model || strcmp(old[j].name, players[i].name)) continue;
            memcpy(s->kit[i].part, old[j].part, sizeof old[j].part);
            old[j].name[0] = 0;
            break;
        }
    }
}

void stock_encode(const SquadStock *s, uint8_t *wire)
{
    memcpy(wire, s->owned, STOCK_PARTS);
    wire += STOCK_PARTS;
    for (unsigned i = 0; i < STOCK_SEATS; ++i) {
        const SquadKit *k = &s->kit[i];
        memcpy(wire, k->name, STOCK_NAME);
        wire += STOCK_NAME;
        zoids_put16(wire, k->model);
        wire += 2;
        for (unsigned j = 0; j < STOCK_POINTS; ++j, wire += 2)
            zoids_put16(wire, k->part[j]);
    }
    memcpy(wire, s->fleet, sizeof s->fleet);
}

int stock_decode(SquadStock *s, const uint8_t *wire)
{
    SquadStock next = {0};
    uint8_t used[STOCK_PARTS] = {0};
    memcpy(next.owned, wire, STOCK_PARTS);
    wire += STOCK_PARTS;
    for (unsigned i = 0; i < STOCK_SEATS; ++i) {
        SquadKit *k = &next.kit[i];
        memcpy(k->name, wire, STOCK_NAME);
        wire += STOCK_NAME;
        k->model = zoids_get16(wire);
        if (k->model >= 300 || !memchr(k->name, 0, STOCK_NAME)) return 0;
        wire += 2;
        for (unsigned j = 0; j < STOCK_POINTS; ++j, wire += 2) {
            unsigned id = zoids_get16(wire);
            if (id >= STOCK_PARTS || (id && ++used[id] > next.owned[id])) return 0;
            k->part[j] = (uint16_t)id;
        }
    }
    memcpy(next.fleet, wire, sizeof next.fleet);
    if ((next.fleet[STOCK_FLEET_BYTES - 1] >> (STOCK_MODELS % 8)) || fleet_size(&next) > STOCK_CAPACITY)
        return 0;
    *s = next;
    return 1;
}
