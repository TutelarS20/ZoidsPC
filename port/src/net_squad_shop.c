#include <SDL3/SDL.h>
#include <string.h>
#include "port.h"
#include "port_host.h"
#include "net_internal.h"
#include "net_squad_shop.h"
#include "zoids_battle_spec.h"
#include "net_zoids_native.h"

#include "net_zoids_campaign.h"
_Static_assert(STOCK_NAME == (int)SQUAD_NAME_BYTES && STOCK_SEATS == (int)ZOIDS_PARTY_CAPACITY,
               "squad inventory dimensions");

static const char *const feedback[] = {"OK",
                                       "TEAM STOCK CHANGED - TRY AGAIN",
                                       "UNAVAILABLE",
                                       "NOT ENOUGH BP",
                                       "NO FREE COPIES",
                                       "STOCK FULL",
                                       "SAVE FAILED",
                                       "ZOID IN USE",
                                       "ALREADY OWNED"};

void shop_reconcile(SquadShop *shop, SquadAccount a)
{
    SquadKit players[STOCK_SEATS] = {0};
    SquadStock *stock = &a.progress->stock;
    for (unsigned i = 0; i < zoids_lobby_player_count(); ++i) {
        const SquadProfile *p = &a.players[i];
        if (!p->generation) return;
        players[i].model = p->build.loadout.zoid_id;
        SDL_strlcpy(players[i].name, p->name, STOCK_NAME);
    }
    if (!shop->bound) {
        if (!stock_assign_models(stock, players)) {
            zoids_lobby_cancel();
            return;
        }
        stock_rebind(stock, players);
        if (a.slot == SQUAD_NATIVE_SLOT) {
            for (unsigned i = 0; i < zoids_lobby_player_count(); ++i)
                if (!squad_native_bind(stock, i)) {
                    zoids_lobby_cancel();
                    return;
                }
        }
        shop->bound = 1;
        ++shop->revision;
        for (unsigned i = 0; i < zoids_lobby_player_count(); ++i)
            squad_sync_build(i);
        return;
    }
    for (unsigned i = 0; i < zoids_lobby_player_count(); ++i) {
        SquadKit *k = &stock->kit[i];
        if (strcmp(k->name, players[i].name)) {
            SDL_strlcpy(k->name, players[i].name, sizeof k->name);
            ++shop->revision;
        }
    }
}

static int valid_revision(unsigned action, unsigned revision, unsigned current)
{
    if (!revision || revision > current) return 0;
    // Catalog IDs survive concurrent orders. Recheck funds and ownership on current stock.
    return revision == current || action == STOCK_SELECT || action == STOCK_BUY || action == STOCK_BUY_ZOID;
}

static int in_catalog(const SquadProgress *progress, unsigned model)
{
    const GameSaveRecord *catalog = squad_sale_catalog(progress);
    for (unsigned i = 0; i < (uint8_t)catalog->zoid_list_count; ++i)
        if (catalog->zoid_list[i] == (int)model) return 1;
    return 0;
}

// Both peers sort the same host-authorized IDs. Offline unlocks can differ
// even with matching campaign flags (for example, the player's loaded card).
static void encode_catalog(uint8_t *wire, const SquadProgress *p)
{
    const GameSaveRecord *save = squad_sale_catalog(p);
    memset(wire, 0, SQUAD_CATALOG_BYTES);
    for (unsigned i = 0; i < (uint8_t)save->zoid_list_count; ++i) {
        unsigned id = save->zoid_list[i];
        if (id < STOCK_MODELS) wire[id / 8] |= 1u << (id % 8);
    }
    for (unsigned id = 0; id < STOCK_PARTS; ++id)
        if (save->shop_flag[id] && zoids_store_price(id, 0) > 0)
            wire[STOCK_FLEET_BYTES + id / 8] |= 1u << (id % 8);
}

void squad_apply_catalog(SquadShop *shop, const SquadProgress *p, GameSaveRecord *save)
{
    if (!zoids_lobby_player()) encode_catalog(shop->catalog, p);
    unsigned count = 0;
    memset(save->zoid_list, -1, sizeof save->zoid_list);
    memset(save->zoid_got, 0, sizeof save->zoid_got);
    for (unsigned id = 0; id < STOCK_MODELS && count < UINT8_MAX; ++id) {
        if (!(shop->catalog[id / 8] & (1u << (id % 8)))) continue;
        save->zoid_list[count] = id;
        save->zoid_got[count++] = 1;
    }
    save->field_1A0F = count;
    save->zoid_list_count = (s8)count;
    save->shop_count = 0;
    for (unsigned id = 0; id < STOCK_PARTS; ++id) {
        save->shop_flag[id] = !!(shop->catalog[STOCK_FLEET_BYTES + id / 8] & (1u << (id % 8)));
        save->shop_count += save->shop_flag[id];
    }
}

// Only the host mutates the account. Validate the native record before acknowledging a purchase.
static int transact(SquadShop *shop, SquadAccount a, unsigned seat, const uint8_t *order)
{
    const unsigned point = order[13], id = zoids_get16(order + 14), action = order[12];
    const SquadProfile *player = &a.players[seat];
    const unsigned model = player->build.loadout.zoid_id;
    if (!shop->bound || !valid_revision(action, zoids_get32(order + 4), shop->revision) ||
        zoids_get32(order + 8) != player->generation || (squad_ready_mask() & (1u << seat)) ||
        a.progress->stock.kit[seat].model != model)
        return STOCK_STALE;
    if (action == STOCK_SELECT) {
        if (!stock_has_model(&a.progress->stock, id)) return STOCK_INVALID;
        if (model == id) return STOCK_OK;
        SquadStock updated = a.progress->stock;
        if (a.slot == SQUAD_NATIVE_SLOT && stock_has_model(&updated, model)) {
            for (unsigned j = 0; j < STOCK_POINTS; ++j) {
                unsigned part = updated.kit[seat].part[j];
                if (part && updated.owned[part]) --updated.owned[part];
            }
        }
        int status = stock_select(&updated, seat, id);
        if (status != STOCK_OK) return status;
        if (a.slot == SQUAD_NATIVE_SLOT && !squad_native_bind(&updated, seat)) return STOCK_FULL;
        a.progress->stock = updated;
        ++shop->revision;
        port_log("SQUAD: selected seat=%u model=%u rev=%u\n", seat, id, shop->revision);
        return STOCK_OK;
    }
    if (action == STOCK_SAVE) {
        if (a.slot == SQUAD_NATIVE_SLOT) return squad_native_commit(a.progress) ? STOCK_OK : STOCK_SAVE_ERROR;
        if (!squad_save(a.slot, a.progress, !*a.exists)) return STOCK_SAVE_ERROR;
        *a.exists = 1;
        return STOCK_OK;
    }
    SquadProgress next = *a.progress;
    int result;
    if (action == STOCK_BUY_ZOID || action == STOCK_SELL_ZOID) {
        if (id >= STOCK_MODELS || (action == STOCK_BUY_ZOID && !in_catalog(&next, id))) return STOCK_INVALID;
        for (unsigned i = 0; i < zoids_lobby_player_count(); ++i)
            if (action == STOCK_SELL_ZOID && a.players[i].model == id) return STOCK_IN_USE;
        const int price = zoids_model_price(id, action == STOCK_SELL_ZOID);
        result = stock_trade(&next.stock, &next.bp, action, id, price);
    } else {
        if (action == STOCK_BUY && (id >= STOCK_PARTS || !squad_sale_catalog(&next)->shop_flag[id]))
            return STOCK_INVALID;
        const int trade = action == STOCK_BUY || action == STOCK_SELL_PART;
        const int price = trade ? zoids_store_price(id, action == STOCK_SELL_PART)
                                : zoids_part_price(model, point, id);
        if (trade && price <= 0) return STOCK_INVALID;
        result = stock_apply(&next.stock, &next.bp, seat, action, point, id, price);
    }
    if (result != STOCK_OK) return result;
    ZoidsNetLoadout check;
    if (!zoids_custom_loadout(model, player->pilot, next.stock.kit[seat].part, player->colors, &check)) return STOCK_INVALID;
    if (a.slot == SQUAD_NATIVE_SLOT) {
        if (!squad_native_commit(&next)) return STOCK_INVALID;
    } else if (!squad_save(a.slot, &next, !*a.exists)) return STOCK_SAVE_ERROR;
    *a.exists = 1;
    *a.progress = next;
    ++shop->revision;
    if (action != STOCK_BUY) squad_sync_build(seat);
    port_log("SQUAD SHOP: seat=%u action=%u point=%u part=%u free=%u bp=%u rev=%u\n", seat, action, point,
             id, stock_free(&next.stock, id), next.bp, shop->revision);
    return STOCK_OK;
}

static int process_order(SquadShop *shop, SquadAccount a, unsigned seat, const uint8_t *order)
{
    unsigned seq = zoids_get32(order);
    if (seq != shop->ack[seat] + 1 || !seq) return 0;
    shop->result[seat] = (uint8_t)transact(shop, a, seat, order);
    if (shop->result[seat] != STOCK_OK)
        port_log("SQUAD SHOP: seat=%u refused=%s seq=%u\n", seat, feedback[shop->result[seat]], seq);
    shop->ack[seat] = seq;
    return 1;
}

void shop_send(const SquadShop *shop, SquadAccount a, int host)
{
    if (!host) {
        if (shop->pending) net_menu_session_send(shop->order, SQUAD_ORDER_BYTES, ZOIDS_MSG_SQUAD_ORDER);
        return;
    }
    _Static_assert((int)SQUAD_STOCK_BYTES <= (int)ZOIDS_NET_MAX_PAYLOAD, "Squad stock exceeds packet size");
    uint8_t data[SQUAD_STOCK_BYTES];
    encode_catalog(data + SQUAD_STOCK_CATALOG, a.progress);
    zoids_put32(data, shop->revision);
    zoids_put32(data + 4, a.progress->bp);
    for (unsigned i = 0; i < STOCK_SEATS; ++i) {
        zoids_put32(data + 8 + i * 4, shop->ack[i]);
        data[24 + i] = shop->result[i];
    }
    stock_encode(&a.progress->stock, data + 28);
    memcpy(data + SQUAD_STOCK_FLAGS, a.progress->flags, sizeof a.progress->flags);
    data[SQUAD_STOCK_STAGE] = a.progress->stage;
    data[SQUAD_STOCK_VARIANT] = a.progress->variant;
    data[SQUAD_STOCK_DIFFICULTY] = a.progress->difficulty;
    data[SQUAD_STOCK_BOUND] = shop->bound;
    data[SQUAD_STOCK_LOCKED] = shop->route_locked;
    net_menu_session_send(data, sizeof data, ZOIDS_MSG_SQUAD_STOCK);
}

int shop_receive(SquadShop *shop, SquadAccount a, unsigned sender, int kind, const uint8_t *wire, int len)
{
    if (zoids_lobby_state() != ZOIDS_STATE_LOBBY || sender >= zoids_lobby_player_count()) return 0;
    int local = zoids_lobby_player();
    if (kind == ZOIDS_MSG_SQUAD_ORDER)
        return local == 0 && sender && len == SQUAD_ORDER_BYTES && process_order(shop, a, sender, wire);
    if (sender || local <= 0 || len != SQUAD_STOCK_BYTES) return 0;
    unsigned revision = zoids_get32(wire);
    if (!revision || revision < shop->revision) return 0;
    if (revision > shop->revision) {
        SquadStock stock;
        if (wire[SQUAD_STOCK_STAGE] >= ZOIDS_BATTLE_STAGES ||
            wire[SQUAD_STOCK_VARIANT] >= ZOIDS_BATTLE_VARIANTS ||
            wire[SQUAD_STOCK_DIFFICULTY] > ZOIDS_BATTLE_EASY ||
            wire[SQUAD_STOCK_BOUND] > 1 || wire[SQUAD_STOCK_LOCKED] > ROUTE_RESUMED ||
            zoids_get32(wire + 4) > STOCK_MAX_BP || !stock_decode(&stock, wire + 28)) return 0;
        // Stage, BP and equipment belong to the same revision, even on reordered UDP.
        memcpy(shop->catalog, wire + SQUAD_STOCK_CATALOG, sizeof shop->catalog);
        memcpy(a.progress->flags, wire + SQUAD_STOCK_FLAGS, sizeof a.progress->flags);
        a.progress->stage = wire[SQUAD_STOCK_STAGE];
        const SquadStock old = a.progress->stock;
        a.progress->stock = stock;
        a.progress->bp = zoids_get32(wire + 4);
        a.progress->variant = wire[SQUAD_STOCK_VARIANT];
        a.progress->difficulty = wire[SQUAD_STOCK_DIFFICULTY];
        const int binding = !shop->bound && wire[SQUAD_STOCK_BOUND];
        shop->bound = wire[SQUAD_STOCK_BOUND];
        shop->route_locked = wire[SQUAD_STOCK_LOCKED];
        shop->revision = revision;
        for (unsigned i = 0; i < zoids_lobby_player_count(); ++i)
            if (binding || memcmp(old.kit[i].part, stock.kit[i].part, sizeof stock.kit[i].part)) squad_sync_build(i);
    }
    if (shop->pending && zoids_get32(wire + 8 + 4 * local) == zoids_get32(shop->order)) {
        shop->ack[local] = zoids_get32(shop->order);
        shop->pending = 0;
        unsigned status = wire[24 + local];
        port_log("SQUAD SHOP: ack=%u status=%u\n", shop->ack[local], status);
        shop->result[local] = status < SDL_arraysize(feedback) ? status : STOCK_INVALID;
    }
    return 1;
}

const char *shop_feedback(const SquadShop *shop, int seat)
{
    if (shop->pending) return "WAITING FOR HOST";
    return shop->result[seat] ? feedback[shop->result[seat]] : NULL;
}

int shop_request(SquadShop *shop, SquadAccount a, int local, unsigned revision, unsigned action, unsigned id)
{
    unsigned point = 0, operation;
    switch (action) {
    case ZOIDS_GARAGE_ZOID: operation = STOCK_SELECT; break;
    case ZOIDS_GARAGE_SAVE_REQUEST: operation = STOCK_SAVE; break;
    case ZOIDS_GARAGE_BUY_ZOID: operation = STOCK_BUY_ZOID; break;
    case ZOIDS_GARAGE_SELL_ZOID: operation = STOCK_SELL_ZOID; break;
    case ZOIDS_GARAGE_BUY_PART: operation = STOCK_BUY; break;
    case ZOIDS_GARAGE_SELL_PART: operation = STOCK_SELL_PART; break;
    case ZOIDS_GARAGE_STRIP: operation = STOCK_STRIP; break;
    case ZOIDS_GARAGE_EQUIP:
        point = id / 512;
        if (point >= STOCK_POINTS) return 0;
        id %= 512;
        operation = id ? STOCK_EQUIP : STOCK_RESET;
        if (id) --id;
        break;
    default: return 0;
    }
    if (!valid_revision(operation, revision, shop->revision)) {
        shop->result[local] = STOCK_STALE;
        return 0;
    }
    uint8_t *wire = shop->order;
    zoids_put32(wire, shop->ack[local] + 1);
    zoids_put32(wire + 4, revision);
    zoids_put32(wire + 8, a.players[local].generation);
    wire[12] = (uint8_t)operation;
    wire[13] = (uint8_t)point;
    zoids_put16(wire + 14, (uint16_t)id);
    if (local)
        shop->pending = 1;
    else
        process_order(shop, a, 0, wire);
    return local || shop->result[local] == STOCK_OK;
}
