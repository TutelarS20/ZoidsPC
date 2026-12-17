extern "C" {
#include "../src/net_zoids_native.h"
#include "../src/net_zoids_rewards.h"
#include "../src/net_zoids_wire.h"
#include "../src/net_zoids_campaign.h"
#include "../src/zoids_battle_spec.h"
#include "../src/port_ui_game.h"
#include "../../src/ui/ttl_internal.h"
#include "../../src/ui/ttl_main_vs3_internal.h"

extern GameSaveRecord IveSaveFlag;
extern PersonDataEntry Tea_persondat[121];
extern PartDataEntry Tea_partsdat[451];
extern s16 menuwepdispnum, menuwepdispmount[28];
extern s32 ttl_ZoidWepPointPermission(s16 zoid, s16 point);
extern s32 partsCompatible_vs3(s16 part, s16 zoid);
extern void *memcpy(void *, const void *, u32);

int zoids_factory_loadout(unsigned model, unsigned pilot, ZoidsNetLoadout *out)
{
    return zoids_custom_loadout(model, pilot, nullptr, nullptr, out);
}

// Build both the native Farm view and the network proposal from factory
// equipment plus the same per-seat overrides. Displaced defaults are not stock.
int zoids_native_apply_kit(GameSaveRecord *save, const uint16_t *parts, const uint8_t *colors)
{
    const int model = save->owned_zoids[save->zoid_slot];
    for (unsigned point = 0; parts && point < STOCK_POINTS; ++point) {
        const int id = parts[point];
        if (!id) continue;
        if (!zoids_part_price(model, point, id)) return 0;
        save->owned_part_count = 1;
        save->owned_parts[0] = (s16)id;
        if (!zoids_native_equip(save, 0, point, id)) return 0;
        save->owned_part_count = 0;
    }
    for (unsigned point = 0; colors && point < SQUAD_COLOR_POINTS; ++point)
        if (colors[point]) zoids_native_color(save, 0, point, colors[point] - 1);
    return 1;
}

// Building the room inventory must not change the open Setting menu.
void zoids_native_init_unit(GameSaveRecord *record, s16 slot, s16 model)
{
    const s16 count = menuwepdispnum;
    s16 mounts[28];
    memcpy(mounts, menuwepdispmount, sizeof mounts);
    zoids_native_default_parts(record, slot, model);
    menuwepdispnum = count;
    memcpy(menuwepdispmount, mounts, sizeof mounts);
}

int zoids_custom_loadout(unsigned model, unsigned pilot, const uint16_t *parts, const uint8_t *colors,
                         ZoidsNetLoadout *out)
{
    if (model >= 300 || pilot >= 120) return 0;
    GameSaveRecord draft = {};
    draft.owned_zoid_count = 1;
    draft.field_1600 = (s16)pilot;
    draft.person_got[pilot] = 1;
    zoids_native_init_unit(&draft, 0, (s16)model);
    if (!zoids_native_apply_kit(&draft, parts, colors)) return 0;
    return zoids_native_loadout(&draft, 0, out);
}

// A new co-op slot inherits the host's unlocked content once. Subsequent
// victories write only to the squad save, never to the offline card.
void zoids_native_initial_flags(s8 *flags)
{
    static_assert(sizeof IveSaveFlag.system_flags == ZOIDS_CAMPAIGN_FLAG_BYTES, "VS III system flags");
    memcpy(flags, IveSaveFlag.system_flags, sizeof IveSaveFlag.system_flags);
}

// Generate the same BUY lists as a native new game, isolated from the memory card.
const GameSaveRecord *zoids_native_catalog(const s8 *flags)
{
    static GameSaveRecord catalog;
    static s8 key[ZOIDS_CAMPAIGN_FLAG_BYTES];
    static bool cached;
    if (cached && !__builtin_memcmp(key, flags, sizeof key)) return &catalog;
    const GameSaveRecord previous = IveSave[0], previous_flags = IveSaveFlag;
    const s16 previous_count = menuwepdispnum;
    s16 previous_mounts[28];
    memcpy(previous_mounts, menuwepdispmount, sizeof previous_mounts);
    IveSaveFlag = {};
    memcpy(IveSaveFlag.system_flags, flags, sizeof key);
    zoids_native_init_catalog();
    catalog = IveSave[0];
    memcpy(key, flags, sizeof key);
    cached = true;
    IveSave[0] = previous;
    IveSaveFlag = previous_flags;
    menuwepdispnum = previous_count;
    memcpy(menuwepdispmount, previous_mounts, sizeof previous_mounts);
    return &catalog;
}

int zoids_native_variant(s16 pilot)
{
    if (pilot < 0 || pilot >= 120) return 0;
    const int variant = *(const s16 *)((const u8 *)&Tea_persondat[pilot] + 0x2e);
    return zoids_battle_menu_variant(variant);
}

int zoids_native_valid_build(const GameSaveRecord *save, unsigned slot)
{
    const int zoid = save->owned_zoids[slot];
    const int option = save->zoid_field_119E[slot];
    if (zoid < 0 || zoid >= 300 || save->zoid_color[slot] < 0 || option < -1 || option >= 450)
        return 0;
    for (int point = 0; point < 10; ++point) {
        const int part = save->zoid_parts[slot][point];
        if (part < -1 || part >= 450) return 0;
        if (part > 0) {
            const int mount = ttl_GetMountNo((s16)zoid, (s16)point);
            if (mount < 0 || mount >= ZOIDS_NET_MAX_MOUNTS || save->part_colors[slot][mount] < -1)
                return 0;
        }
    }
    for (int i = 0; i < 3; ++i)
        if (save->zoid_field_11DA[slot][i] < -1 || save->zoid_field_11DA[slot][i] >= 450)
            return 0;
    return 1;
}

int zoids_model_price(unsigned model, int selling)
{
    if (model >= 300) return 0;
    if (!selling) return Tea_zoiddat[model].field_50;
    s32 price;
    memcpy(&price, Tea_zoiddat[model].field_54, sizeof price);
    return price;
}

static int compatible(int zoid, unsigned point, int part)
{
    if (zoid < 0 || zoid >= 300 || point >= 12) return 0;
    if (point < 8) {
        if (!ttl_ZoidWepPointPermission((s16)zoid, (s16)point)) return 0;
        const int mount = ttl_GetMountNo((s16)zoid, (s16)point);
        if (mount < 0 || mount >= ZOIDS_NET_MAX_MOUNTS) return 0;
        if (part == -1) return 1;
        if (part <= 0 || part >= 450) return 0;
        for (int i = 0; i < 10; ++i)
            if (Tea_zoiddat[zoid].mount_parts[i] == part && Tea_zoiddat[zoid].weapon_points[i] == point)
                return 1;
        return 0;
    }
    if (part == -1) return 1;
    const int category = point == 8 ? 2 : 3;
    return part > 0 && part < 450 && Tea_partsdat[part].category == category &&
        partsCompatible_vs3((s16)part, (s16)zoid);
}

int zoids_store_price(unsigned id, int selling)
{
    if (!id || id >= 450 || Tea_partsdat[id].price <= 0) return 0;
    return selling ? Tea_partsdat[id].field_54 : Tea_partsdat[id].price;
}

int zoids_part_price(unsigned model, unsigned point, unsigned id)
{
    if (!id || id >= 450 || model >= 300 || point >= 12 || Tea_partsdat[id].price <= 0 ||
        !compatible(model, point, id)) return 0;
    if (point < 8 && Tea_zoiddat[model].default_parts[point] == id) return 0;
    return Tea_partsdat[id].price;
}

int zoids_native_equip(GameSaveRecord *save, unsigned player, unsigned point, int part)
{
    const int slot = player == 0 ? save->zoid_slot : save->partner_slot;
    if (!compatible(save->owned_zoids[slot], point, part)) return 0;
    s16 &installed = point < 8 ? save->zoid_parts[slot][point] : point == 8
        ? save->zoid_field_119E[slot] : save->zoid_field_11DA[slot][point - 9];
    const int old = installed;
    if (old == part) return 0;
    if (part > 0) {
        int index = 0;
        while (index < save->owned_part_count && save->owned_parts[index] != part) ++index;
        if (index == save->owned_part_count) return 0;
        save->owned_parts[index] = save->owned_parts[--save->owned_part_count];
        save->owned_parts[save->owned_part_count] = -1;
    }
    if (old > 0) {
        if (save->owned_part_count >= 450) return 0;
        save->owned_parts[save->owned_part_count++] = (s16)old;
    }
    installed = (s16)part;
    if (point < 8) {
        const int mount = ttl_GetMountNo(save->owned_zoids[slot], (s16)point);
        save->part_colors[slot][mount] = part > 0 ? (s8)Tea_partsdat[part].color : 0;
    }
    return 1;
}

int zoids_native_color(GameSaveRecord *save, unsigned player, unsigned point, unsigned color)
{
    const int slot = player ? save->partner_slot : save->zoid_slot;
    if (color > ('Z' - 'A') || point > 8) return 0;
    if (point == 8) {
        save->zoid_color[slot] = (s8)color;
        return 1;
    }
    const int mount = ttl_GetMountNo(save->owned_zoids[slot], (s16)point);
    if (mount < 0 || mount >= 28 || save->zoid_parts[slot][point] <= 0) return 0;
    save->part_colors[slot][mount] = (s8)color;
    return 1;
}

}
