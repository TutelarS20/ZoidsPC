#ifndef PORT_NET_ZOIDS_WIRE_H
#define PORT_NET_ZOIDS_WIRE_H

#include "net_zoids.h"
#include "paint_style.h"
#include "net_squad_stock.h"

enum {
    ZOIDS_MENU_VERSION = 23, ZOIDS_SQUAD_VERSION = 35,
    ZOIDS_WIRE_SQUAD_NAME = 25, ZOIDS_CAMPAIGN_FLAG_BYTES = 50,
    SQUAD_COLOR_POINTS = 9,
    SQUAD_PROFILE_MODEL = 8 + ZOIDS_WIRE_SQUAD_NAME + sizeof(PaintStyle) + SQUAD_COLOR_POINTS,
    SQUAD_PROFILE_BYTES = SQUAD_PROFILE_MODEL + 2,
    SQUAD_STATUS_READY = 0, SQUAD_STATUS_BLOCKED = 1, SQUAD_STATUS_RTT = 2,
    SQUAD_STATUS_BYTES = SQUAD_STATUS_RTT + 2 * STOCK_SEATS,
    SQUAD_ORDER_BYTES = 16, SQUAD_STOCK_FLAGS = 28 + STOCK_BYTES,
    SQUAD_STOCK_STAGE = SQUAD_STOCK_FLAGS + ZOIDS_CAMPAIGN_FLAG_BYTES,
    SQUAD_STOCK_VARIANT, SQUAD_STOCK_DIFFICULTY, SQUAD_STOCK_BOUND, SQUAD_STOCK_LOCKED, SQUAD_STOCK_CATALOG,
    SQUAD_CATALOG_BYTES = STOCK_FLEET_BYTES + (STOCK_PARTS + 7) / 8,
    SQUAD_STOCK_BYTES = SQUAD_STOCK_CATALOG + SQUAD_CATALOG_BYTES,
    ZOIDS_WIRE_LOADOUT = 14,
    ZOIDS_WIRE_PROPOSAL = 6 + ZOIDS_WIRE_LOADOUT,
    ZOIDS_WIRE_LOBBY_PROPOSAL = ZOIDS_WIRE_PROPOSAL + sizeof(PaintStyle),
    ZOIDS_WIRE_CONFIG_DIFFICULTY = 49,
    ZOIDS_WIRE_CONFIG_STAGE = 50,
    ZOIDS_WIRE_CONFIG_VARIANT = 51,
    ZOIDS_WIRE_CONFIG_HEADER = 52,
    ZOIDS_WIRE_ENTRY = 8 + ZOIDS_WIRE_LOADOUT,
    ZOIDS_WIRE_GENERATIONS = 8,
    ZOIDS_WIRE_CONFIG_PREFIX = ZOIDS_WIRE_GENERATIONS + 1, /* host flight status byte */
    ZOIDS_WIRE_REVISION = 36,
    ZOIDS_WIRE_READY_ECHO = ZOIDS_WIRE_REVISION + 4,
    ZOIDS_WIRE_READY = ZOIDS_WIRE_READY_ECHO + 4,
    ZOIDS_WIRE_ATTEMPT = 40,
    ZOIDS_WIRE_PAUSE = ZOIDS_WIRE_ATTEMPT + 9,
    ZOIDS_WIRE_LOADED = ZOIDS_WIRE_ATTEMPT + 4,
    ZOIDS_WIRE_RESULT_BP_END = 2 + 8 * 4,
    ZOIDS_WIRE_RESULT_DATA = ZOIDS_WIRE_RESULT_BP_END + 2,
    ZOIDS_WIRE_RESULT = ZOIDS_WIRE_ATTEMPT + ZOIDS_WIRE_RESULT_DATA + 1,
    ZOIDS_WIRE_RETURN = ZOIDS_WIRE_ATTEMPT + 1,
    ZOIDS_WIRE_GARAGE_ACTION = 16,
    ZOIDS_WIRE_GARAGE_STATE = 1024
};

static inline void zoids_put16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
}

static inline void zoids_put32(uint8_t *p, uint32_t v)
{
    zoids_put16(p, (uint16_t)v);
    zoids_put16(p + 2, (uint16_t)(v >> 16));
}

static inline uint16_t zoids_get16(const uint8_t *p)
{
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static inline uint32_t zoids_get32(const uint8_t *p)
{
    return (uint32_t)zoids_get16(p) | ((uint32_t)zoids_get16(p + 2) << 16);
}

size_t zoids_proposal_encode(const ZoidsNetProposal *proposal, uint32_t generation,
                             uint8_t *out, size_t capacity);
int zoids_proposal_decode(ZoidsNetProposal *proposal, uint32_t *generation,
                           const uint8_t *in, size_t length);

int zoids_proposal_equal(const ZoidsNetProposal *a, const ZoidsNetProposal *b);
int zoids_result_valid(const ZoidsBattleResult *result);
void zoids_result_encode(uint8_t *out, const ZoidsBattleResult *result);
int zoids_result_decode(ZoidsBattleResult *result, const uint8_t *in);
void zoids_result_log(const ZoidsBattleResult *result, unsigned attempt, int player);

#endif
