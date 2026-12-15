#include "../src/net_squad_progress.h"
#include "../src/zoids_battle_spec.h"
#include <assert.h>
#include <string.h>

static void campaign_routes(void)
{
    SquadProgress p = {0};
    // Reproduce a save with B000, B004 ... B036 cleared.
    memset(p.flags + 10, 0x11, 5);
    for (unsigned roll = 0; roll < 3; ++roll)
        assert(squad_auto_variant(&p, 0, roll) == roll + 1);
    for (unsigned mask = 0; mask < 16; ++mask) {
        p.flags[14] = (int8_t)((mask << 4) | 15);
        for (unsigned last = 0; last < 4; ++last) {
            p.variant = last;
            unsigned seen = 0;
            for (unsigned roll = 0; roll < 4; ++roll) {
                unsigned next = squad_auto_variant(&p, last, roll);
                assert(next < 4);
                seen |= 1u << next;
            }
            unsigned expected = !mask ? 1u << last :
                mask == 15 ? 15 ^ (1u << last) : 15 ^ mask;
            assert(seen == expected);
        }
    }
}

static void campaign_loop(void)
{
    SquadProgress p = {.bp = STOCK_MAX_BP - 1, .variant = 3};
    p.stock.owned[109] = 2;
    assert(stock_add_model(&p.stock, 44));
    p.flags[14] = 0x10;
    assert(!squad_final_rank(&p, 4));
    p.stage = p.ranked = 9;
    p.rank_sum = 31;
    assert(squad_final_rank(&p, 4) == 3);
    p.ranked = p.rank_sum = 0;
    p.stage = 9; // Older files have no previous ranks.
    assert(squad_final_rank(&p, 4) == 4);
    p.stage = 10;
    squad_resume(&p);
    assert(!p.stage && p.bp == STOCK_MAX_BP - 1 && p.stock.owned[109] == 2);
    assert(stock_has_model(&p.stock, 44) && p.flags[14] == 0x10);
}

static void exclusive_models(void)
{
    SquadStock stock = {.kit = {{"Host", 2}, {"Guest", 6}, {"Third", 12}, {"Fourth", 9}}};
    stock.kit[1].part[8] = 109;
    assert(stock_select(&stock, 0, 6) == STOCK_IN_USE);
    assert(stock_select(&stock, 1, 2) == STOCK_IN_USE);
    assert(stock_select(&stock, 1, 6) == STOCK_OK && stock.kit[1].part[8] == 109);
    assert(stock_select(&stock, 2, 44) == STOCK_OK);
    assert(stock_select(&stock, 1, 44) == STOCK_IN_USE);
    assert(stock.kit[1].model == 6 && stock.kit[1].part[8] == 109);
    assert(stock_select(&stock, 1, 12) == STOCK_OK && !stock.kit[1].part[8]);
    assert(stock_owner(&stock, 6) == -1 && stock_owner(&stock, 12) == 1);
    assert(stock_select(&stock, 0, 6) == STOCK_OK);
    assert(stock_select(&stock, 4, 2) == STOCK_INVALID);
}

int main(void)
{
    exclusive_models();
    campaign_routes();
    campaign_loop();
    SquadStock stock = {0}, loaded;
    unsigned bp = 100;
    const unsigned slot = 8, part = 109;
    assert(stock_apply(&stock, &bp, 0, STOCK_BUY, slot, part, 101) == STOCK_POOR);
    assert(bp == 100 && !stock_free(&stock, part));
    assert(stock_apply(&stock, &bp, 0, STOCK_BUY, slot, part, 40) == STOCK_OK);
    assert(bp == 60 && stock_free(&stock, part) == 1);
    assert(stock_apply(&stock, &bp, 3, STOCK_EQUIP, slot, part, 40) == STOCK_OK);
    assert(stock_apply(&stock, &bp, 1, STOCK_EQUIP, slot, part, 40) == STOCK_EMPTY);
    assert(!stock_free(&stock, part) && bp == 60);
    strcpy(stock.kit[3].name, "Pilot");
    stock.kit[3].model = 64;
    uint8_t wire[STOCK_BYTES];
    stock_encode(&stock, wire);
    assert(stock_decode(&loaded, wire));
    assert(loaded.kit[3].part[slot] == part && loaded.owned[part] == 1);
    wire[part] = 0;
    assert(!stock_decode(&loaded, wire) && loaded.owned[part] == 1);
    SquadKit players[4] = {{"Pilot", 64}, {"Pilot", 64}, {"Guest", 44}, {"Fourth", 44}};
    stock_rebind(&loaded, players);
    assert(loaded.kit[0].part[slot] == part && !loaded.kit[1].part[slot]);
    assert(stock_apply(&loaded, &bp, 0, STOCK_RESET, slot, 0, 0) == STOCK_OK);
    assert(stock_free(&loaded, part) == 1 && bp == 60);
    assert(stock_apply(&loaded, &bp, 2, STOCK_EQUIP, slot, part, 40) == STOCK_OK);
    // Reopen a four-player campaign with only two participants. A missing
    // player's equipment must become available without duplicating stock.
    SquadStock pair = loaded;
    SquadKit smaller[STOCK_SEATS] = {players[1], players[0]};
    stock_rebind(&pair, smaller);
    assert(stock_free(&pair, part) == 1 && !pair.kit[2].model && !pair.kit[3].model);
    assert(stock_apply(&pair, &bp, 1, STOCK_EQUIP, slot, part, 40) == STOCK_OK);
    assert(!stock_free(&pair, part) && pair.owned[part] == 1);

    players[2].model = 63;
    stock_rebind(&loaded, players);
    assert(stock_free(&loaded, part) == 1 && bp == 60);
    assert(stock_apply(&loaded, &bp, 4, STOCK_BUY, slot, part, 10) == STOCK_INVALID);
    assert(stock_apply(&loaded, &bp, 1, STOCK_EQUIP, 12, part, 10) == STOCK_INVALID);
    assert(stock_apply(&loaded, &bp, 0, STOCK_BUY, slot, 450, 10) == STOCK_INVALID);
    assert(bp == 60);
    assert(stock_has_model(&stock, 2) && !stock_has_model(&stock, STOCK_MODELS));
    assert(stock_trade(&stock, &bp, STOCK_BUY_ZOID, 44, 61) == STOCK_POOR);
    assert(stock_trade(&stock, &bp, STOCK_BUY_ZOID, 44, 45) == STOCK_OK);
    assert(stock_trade(&stock, &bp, STOCK_BUY_ZOID, 44, 45) == STOCK_OWNED);
    assert(bp == 15 && stock_has_model(&stock, 44));
    stock_encode(&stock, wire);
    assert(stock_decode(&loaded, wire) && stock_has_model(&loaded, 44));
    for (unsigned seat = 0; seat < STOCK_SEATS; ++seat) {
        strcpy(loaded.kit[seat].name, "Player");
        loaded.kit[seat].model = 44;
        assert(stock_trade(&loaded, &bp, STOCK_SELL_ZOID, 44, 15) == STOCK_IN_USE);
        loaded.kit[seat].model = 2;
    }
    assert(stock_trade(&loaded, &bp, STOCK_SELL_ZOID, 44, 15) == STOCK_OK);
    assert(stock_trade(&loaded, &bp, STOCK_SELL_ZOID, 44, 15) == STOCK_EMPTY);
    assert(stock_trade(&loaded, &bp, STOCK_SELL_ZOID, 2, 15) == STOCK_IN_USE);
    SquadStock resale = {0};
    unsigned balance = 0;
    assert(stock_trade(&resale, &balance, STOCK_SELL_ZOID, 12, 15) == STOCK_OK);
    assert(stock_trade(&resale, &balance, STOCK_SELL_ZOID, 12, 15) == STOCK_EMPTY);
    stock_encode(&resale, wire);
    assert(stock_decode(&resale, wire) && !stock_has_model(&resale, 12));
    SquadKit party[STOCK_SEATS] = {{"P1",2}, {"P2",6}, {"P3",12}, {"P4",9}};
    stock_assign_models(&resale, party);
    stock_rebind(&resale, party);
    assert(stock_in_hangar(&resale, 12) && stock_owner(&resale, 12) == 2);
    assert(stock_trade(&resale, &balance, STOCK_SELL_ZOID, 12, 15) == STOCK_EMPTY);
    assert(balance == 15 && stock_add_model(&resale, 44));
    stock_assign_models(&resale, party);
    stock_rebind(&resale, party);
    assert(!stock_in_hangar(&resale, 12) && stock_owner(&resale, 44) == 2);
    assert(stock_trade(&resale, &balance, STOCK_BUY_ZOID, 12, 15) == STOCK_OK);
    assert(balance == 0 && stock_has_model(&resale, 12));
    assert(bp == 30 && !stock_has_model(&loaded, 44));
    SquadStock empty = {0};
    assert(stock_trade(&empty, &bp, STOCK_BUY_ZOID, 0, 10) == STOCK_OK);
    assert(stock_trade(&empty, &bp, STOCK_SELL_ZOID, 0, 10) == STOCK_OK);
    assert(stock_trade(&loaded, &bp, STOCK_BUY_ZOID, 299, 1) == STOCK_OK);
    stock_encode(&loaded, wire);
    assert(stock_decode(&loaded, wire) && stock_has_model(&loaded, 299));
    for (unsigned i = 0; i < STOCK_CAPACITY - STOCK_STARTERS - 1; ++i)
        assert(stock_add_model(&loaded, 100 + i));
    assert(stock_trade(&loaded, &bp, STOCK_BUY_ZOID, 200, 1) == STOCK_FULL && bp == 29);
    assert(stock_trade(&loaded, &bp, STOCK_SELL_ZOID, 299, 1) == STOCK_OK && bp == 30);
    wire[STOCK_BYTES - 1] = 0xff;
    assert(!stock_decode(&loaded, wire));
    assert(stock_apply(&stock, &bp, 0, STOCK_SELL_PART, 0, part, 20) == STOCK_EMPTY);
    assert(stock_apply(&stock, &bp, 3, STOCK_STRIP, 0, 0, 0) == STOCK_OK);
    assert(stock_apply(&stock, &bp, 0, STOCK_SELL_PART, 0, part, 20) == STOCK_OK);
    assert(bp == 50 && stock.owned[part] == 0);
    stock.owned[1] = 250;
    stock.owned[2] = 200;
    assert(stock_apply(&stock, &bp, 1, STOCK_BUY, 0, part, 10) == STOCK_FULL);
    assert(bp == 50);
    return 0;
}
