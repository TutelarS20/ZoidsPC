#pragma once
#include "net_zoids.h"
enum {
    STOCK_MAX_BP = 999999999,
    STOCK_PARTS = 450,
    STOCK_POINTS = 12,
    STOCK_SEATS = 4,
    STOCK_NAME = 25,
    STOCK_MODELS = 300,
    STOCK_CAPACITY = 30,
    STOCK_FLEET_BYTES = (STOCK_MODELS + 7) / 8,
    STOCK_STARTERS = 4,
    STOCK_V2_BYTES = STOCK_PARTS + STOCK_SEATS * (STOCK_NAME + 2 + 2 * STOCK_POINTS),
    STOCK_BYTES = STOCK_V2_BYTES + STOCK_FLEET_BYTES
};

typedef struct {
    char name[STOCK_NAME];
    uint16_t model, part[STOCK_POINTS];
} SquadKit;

typedef struct {
    uint8_t owned[STOCK_PARTS]; /* Includes installed copies. Zero override means factory. */
    SquadKit kit[STOCK_SEATS];
    uint8_t fleet[STOCK_FLEET_BYTES]; // Changes relative to the starting roster.
} SquadStock;

enum { STOCK_BUY = 1, STOCK_EQUIP, STOCK_RESET, STOCK_BUY_ZOID, STOCK_SELL_ZOID, STOCK_SELL_PART, STOCK_STRIP, STOCK_SAVE, STOCK_SELECT };
enum {
    STOCK_OK,
    STOCK_STALE,
    STOCK_INVALID,
    STOCK_POOR,
    STOCK_EMPTY,
    STOCK_FULL,
    STOCK_SAVE_ERROR,
    STOCK_IN_USE,
    STOCK_OWNED
};
int stock_owner(const SquadStock *stock, unsigned model);
int stock_select(SquadStock *stock, unsigned seat, unsigned model);
unsigned stock_starter(unsigned seat);
int stock_is_starter(unsigned model);
int stock_in_hangar(const SquadStock *stock, unsigned model);
void stock_assign_models(const SquadStock *stock, SquadKit players[STOCK_SEATS]);
int stock_has_model(const SquadStock *stock, unsigned model);
int stock_add_model(SquadStock *stock, unsigned model);
int stock_trade(SquadStock *stock, unsigned *bp, unsigned action, unsigned model,
                int price);
unsigned stock_free(const SquadStock *s, unsigned part);
int stock_apply(SquadStock *s, unsigned *bp, unsigned seat, unsigned action, unsigned point, unsigned part,
                unsigned price);
void stock_encode(const SquadStock *s, uint8_t *wire);
int stock_decode(SquadStock *s, const uint8_t *wire);
void stock_rebind(SquadStock *s, const SquadKit players[STOCK_SEATS]);
