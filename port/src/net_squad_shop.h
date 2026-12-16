#pragma once
#include "net_squad_profile.h"
#include "net_squad_progress.h"
#include "net_zoids_wire.h"

enum { ROUTE_OPEN, ROUTE_SELECTED, ROUTE_RESUMED };

typedef struct {
    unsigned revision, ack[STOCK_SEATS];
    uint8_t result[STOCK_SEATS], order[SQUAD_ORDER_BYTES];
    int bound, pending, route_locked;
} SquadShop;

typedef struct {
    SquadProgress *progress;
    SquadProfile *players;
    int slot, *exists;
} SquadAccount;

void shop_reconcile(SquadShop *shop, SquadAccount account);
void shop_send(const SquadShop *shop, SquadAccount account, int host);
int shop_receive(SquadShop *shop, SquadAccount account, unsigned sender, int kind, const uint8_t *wire,
                 int len);
const char *shop_feedback(const SquadShop *shop, int seat);
int shop_request(SquadShop *shop, SquadAccount account, int local, unsigned revision, unsigned action, unsigned id);
void squad_project_farm(struct GameSaveRecord *save, const SquadProgress *progress,
                        const SquadProfile *player, unsigned seat, const ZoidsNetArena *arena);
