#include <string.h>
#include "net_zoids_pilots.h"
#include "net_zoids_arena.h"
#include "net_squad_shop.h"
#include "net_zoids_native.h"
#include "net_zoids_rewards.h"
#include "../../include/game_difficulty.h"

_Static_assert(sizeof(((GameSaveRecord *)0)->system_flags) == ZOIDS_CAMPAIGN_FLAG_BYTES, "VS III flags");
_Static_assert(sizeof(((GameSaveRecord *)0)->owned_zoids) / sizeof(s16) == STOCK_CAPACITY, "VS III garage");


// The open offline card is the host's campaign. Squad's projection is only a
// working view. Keep the full native record (including partner and paint)
// outside the arena globals and return it to the normal Save menu on exit.
extern GameSaveRecord IveSave[9], IveSaveFlag;
static struct {
    int active;
    GameSaveRecord record, flags;
} native;

int squad_native_host(void) { return native.active; }

const GameSaveRecord *squad_sale_catalog(const SquadProgress *p)
{
    return native.active ? &native.record : zoids_native_catalog(p->flags);
}

static s16 *mount_part(GameSaveRecord *s, int i, unsigned point)
{
    if (point < 8) return &s->zoid_parts[i][point];
    if (point == 8) return &s->zoid_field_119E[i];
    return &s->zoid_field_11DA[i][point - 9];
}

static int find_model(const GameSaveRecord *s, unsigned model)
{
    for (int i = 0; i < s->owned_zoid_count; ++i)
        if (s->owned_zoids[i] == (int)model) return i;
    return -1;
}

int squad_native_begin(SquadProgress *p)
{
    const GameSaveRecord *s = &IveSave[0];
    if (native.active || s->owned_zoid_count < 2 || s->owned_zoid_count > STOCK_CAPACITY ||
        (unsigned)s->zoid_slot >= s->owned_zoid_count ||
        (unsigned)s->owned_part_count > STOCK_PARTS || (unsigned)s->money > STOCK_MAX_BP ||
        s->stage < 0 || s->field_1C89 < 0) return 0;
    p->stage = s->stage;
    p->variant = s->field_1C89 % 4;
    p->difficulty = s->system_flags[ZOIDS_BATTLE_DIFFICULTY_FLAG] != 0;
    p->run_started = 1;
    p->bp = s->money;
    p->ranked = p->stage;
    p->rank_sum = s->system_flags[48] > 0 ? s->system_flags[48] : 0;
    memcpy(p->flags, IveSaveFlag.system_flags, sizeof p->flags);
    ZoidsNetArena arena;
    if (!squad_arena(p, &arena)) return 0;
    SquadStock *stock = &p->stock;
    for (unsigned model = 0; model < STOCK_MODELS; ++model)
        if (stock_is_starter(model)) stock->fleet[model / 8] |= 1u << (model % 8);
    for (int i = 0; i < s->owned_zoid_count; ++i) {
        const unsigned model = s->owned_zoids[i];
        if (stock_has_model(stock, model) || !stock_add_model(stock, model)) return 0;
    }
    for (int i = 0; i < s->owned_part_count; ++i) {
        unsigned id = s->owned_parts[i];
        if (!id || id >= STOCK_PARTS || stock->owned[id] == UINT8_MAX) return 0;
        ++stock->owned[id];
    }
    native.record = *s;
    native.flags = IveSaveFlag;
    native.active = 1;
    return 1;
}

void squad_native_profile(SquadProfile *player)
{
    if (!native.active) return;
    const GameSaveRecord *s = &native.record;
    player->model = s->owned_zoids[s->zoid_slot];
    if (zoids_pilot_allowed(squad_catalog(), s->field_1600)) player->pilot = s->field_1600;
    if ((unsigned)s->zoid_color[s->zoid_slot] < 26)
        player->colors[8] = s->zoid_color[s->zoid_slot] + 1;
}

// Only assigned kits participate in shared stock. Unassigned models retain
// their own mounted parts and never donate them to the shop.
int squad_native_bind(SquadStock *stock, unsigned seat)
{
    if (!native.active) return 1;
    SquadKit *kit = &stock->kit[seat];
    const int i = find_model(&native.record, kit->model);
    if (i < 0) return 0;
    GameSaveRecord factory = {0};
    zoids_native_init_unit(&factory, 0, kit->model);
    for (unsigned j = 0; j < STOCK_POINTS; ++j) {
        const unsigned id = *mount_part(&native.record, i, j);
        if (id == (unsigned)*mount_part(&factory, 0, j)) continue;
        if (id >= STOCK_PARTS || !zoids_part_price(kit->model, j, id)) continue;
        if (stock->owned[id] == UINT8_MAX) return 0;
        kit->part[j] = id;
        ++stock->owned[id];
    }
    return 1;
}

static void copy_unit(GameSaveRecord *s, int dst, int src)
{
    s->owned_zoids[dst] = s->owned_zoids[src];
    s->zoid_color[dst] = s->zoid_color[src];
    s->zoid_field_0AD2[dst] = s->zoid_field_0AD2[src];
    s->zoid_field_119E[dst] = s->zoid_field_119E[src];
    memcpy(s->zoid_parts[dst], s->zoid_parts[src], sizeof s->zoid_parts[dst]);
    memcpy(s->zoid_field_11DA[dst], s->zoid_field_11DA[src], sizeof s->zoid_field_11DA[dst]);
    memcpy(s->part_colors[dst], s->part_colors[src], sizeof s->part_colors[dst]);
}

int squad_native_commit(const SquadProgress *p)
{
    if (!native.active) return 0;
    GameSaveRecord next = native.record;
    const SquadStock *stock = &p->stock;
    for (int i = next.owned_zoid_count - 1; i >= 0; --i) {
        if (stock_has_model(stock, next.owned_zoids[i])) continue;
        if (i == next.zoid_slot || i == next.partner_slot) return 0;
        GameSaveRecord factory = {0};
        zoids_native_init_unit(&factory, 0, next.owned_zoids[i]);
        for (unsigned j = 0; j < STOCK_POINTS; ++j)
            if (*mount_part(&factory, 0, j) != *mount_part(&next, i, j) &&
                zoids_part_price(next.owned_zoids[i], j, *mount_part(&next, i, j))) return 0;
        int last = --next.owned_zoid_count;
        if (i != last) copy_unit(&next, i, last);
        if (next.zoid_slot == last) next.zoid_slot = i;
        if (next.partner_slot == last) next.partner_slot = i;
        next.owned_zoids[last] = -1;
    }
    for (unsigned id = 0; id < STOCK_MODELS; ++id) {
        if (!stock_has_model(stock, id) || find_model(&next, id) >= 0) continue;
        if (next.owned_zoid_count >= STOCK_CAPACITY) return 0;
        zoids_native_init_unit(&next, next.owned_zoid_count++, id);
    }
    for (unsigned seat = 0; seat < STOCK_SEATS; ++seat) {
        const SquadKit *k = &stock->kit[seat];
        if (!k->name[0]) continue;
        int slot = find_model(&next, k->model);
        if (slot < 0) return 0;
        GameSaveRecord factory = {0};
        zoids_native_init_unit(&factory, 0, k->model);
        for (unsigned j = 0; j < STOCK_POINTS; ++j) {
            s16 *part = mount_part(&next, slot, j);
            if (k->part[j]) *part = k->part[j];
            else if (zoids_part_price(k->model, j, *part)) *part = *mount_part(&factory, 0, j);
        }
        if (!zoids_native_valid_build(&next, slot)) return 0;
    }
    next.owned_part_count = 0;
    memset(next.owned_parts, -1, sizeof next.owned_parts);
    for (unsigned id = 1; id < STOCK_PARTS; ++id) {
        unsigned n = stock_free(stock, id);
        if (n + next.owned_part_count > STOCK_PARTS) return 0;
        while (n--) next.owned_parts[next.owned_part_count++] = id;
    }
    next.money = p->bp;
    native.record = next;
    return 1;
}

// Entry after the ending chooses a new route before the first battle.
// A Close & Save here must resume the same arena that Farm previewed.
void squad_native_route(const ZoidsNetArena *arena)
{
    if (!native.active) return;
    native.record.field_1C89 = arena->arena_record_id;
    native.record.map_no = arena->physical_stage_id;
}

void squad_native_end(void)
{
    if (!native.active) return;
    IveSave[0] = native.record;
    IveSaveFlag = native.flags;
    native.active = 0;
}

// Translate the shared inventory into the per-player records used by VS III.
void squad_project_farm(GameSaveRecord *save, const SquadProgress *progress,
                        const SquadProfile *player, unsigned seat, const ZoidsNetArena *arena)
{
    const SquadStock *stock = &progress->stock;
    *save = *zoids_native_catalog(progress->flags);
    save->has_data = 1;
    save->single_team = 0;
    save->partner_slot = save->field_15FA = -1;
    save->field_1600 = player->pilot;
    save->field_1602 = -1;
    save->money = progress->bp;
    save->system_flags[ZOIDS_BATTLE_DIFFICULTY_FLAG] = arena->difficulty;
    save->stage = save->next_stage = progress->stage;
    save->field_1C89 = arena->arena_record_id;
    save->map_no = arena->physical_stage_id;
    // The host supplies the stock available for purchase separately.
    save->owned_zoid_count = 0;
    memset(save->owned_zoids, -1, sizeof save->owned_zoids);
    for (unsigned row = 0; row < STOCK_STARTERS + STOCK_MODELS; ++row) {
        unsigned model = row < STOCK_STARTERS ? stock_starter(row) : row - STOCK_STARTERS;
        if (!stock_in_hangar(stock, model)) continue;
        if (row >= STOCK_STARTERS && stock_is_starter(model)) continue;
        if (player->model == model) save->zoid_slot = save->owned_zoid_count;
        zoids_native_init_unit(save, save->owned_zoid_count++, model);
    }
    save->field_15F4 = save->owned_zoids[save->zoid_slot];
    save->owned_part_count = 0;
    const SquadKit *kit = &stock->kit[seat];
    const uint16_t *parts = kit->model == save->field_15F4 ? kit->part : NULL;
    zoids_native_apply_kit(save, parts, player->colors);
    save->owned_part_count = save->shop_count = 0;
    memset(save->owned_parts, -1, sizeof save->owned_parts);
    for (unsigned id = 0; id < STOCK_PARTS; ++id) {
        for (unsigned n = stock_free(stock, id); n && save->owned_part_count < STOCK_PARTS; --n)
            save->owned_parts[save->owned_part_count++] = id;
    }
}

void squad_victory(SquadProgress *progress, const BattleConfig *config, const ZoidsBattleResult *result)
{
    GameSaveRecord save = *zoids_native_catalog(progress->flags), flags = {0};
    memcpy(flags.system_flags, progress->flags, sizeof progress->flags);
    save.money = progress->bp;
    save.stage = save.next_stage = progress->stage;
    save.system_flags[ZOIDS_BATTLE_DIFFICULTY_FLAG] = config->difficulty;
    if (native.active) {
        save = native.record;
        flags = native.flags;
    }
    zoids_native_victory(&save, &flags, config, result);
    if (native.active) {
        ZoidsNetArena next;
        if (zoids_catalog_arena(save.next_stage, save.field_1C89 % 4, &next))
            save.map_no = next.physical_stage_id;
        native.record = save;
        native.flags = flags;
    }
    memcpy(progress->flags, flags.system_flags, sizeof progress->flags);
    progress->bp = save.money;
    progress->stage = save.next_stage;
    progress->variant = config->arena_variant; // Remember the last route across the stage-zero save.
    progress->ranked = progress->stage ? progress->ranked + 1 : 0;
    progress->rank_sum = progress->stage ? progress->rank_sum + (result->rank ? result->rank : 1) : 0;
}
