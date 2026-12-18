extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "zoid_internal.h"
#include "game_mode.h"
#include "ground_collision.h"
#include "../../include/port64/zoidstate_offsets.h"
#ifdef ZOIDS_PORT64
#include "../../port/src/net_zoids_campaign.h"
#include "../../port/src/mod/mod_api.h"
#endif

typedef struct PartDataS {
    u8 pad_0000[0x50];
    s32 field_50;
    u8 pad_0054[0x4];
    s32 field_58;
    u8 pad_005C[0xC];
    s16 category;
    s16 armor_bonus;
    s16 power;
    u8 pad_006E[0x4];
    s16 radar_range_bonus;
    u8 pad_0074[0x70];
    s16 field_E4;
    s16 speed_bonus;
    s16 search_range_bonus;
    s16 turn_bonus;
    u8 pad_00EC[0x124 - 0xEC];
} PartDataS;

void zdCalcWeaponS(ZoidState *zoid, s32 part)
{
    if (part > 0) {
        PartDataS *data = (PartDataS *)&Tea_partsdat[part];
        zoid->field_20C4 += data->field_58;
        zoid->radar_range_bonus += data->radar_range_bonus;
        zoid->search_range_bonus += data->search_range_bonus;
        zoid->armor_bonus += data->armor_bonus;
        zoid->field_20D8 += data->field_E4;
        zoid->speed_bonus += data->speed_bonus;
        zoid->turn_bonus += data->turn_bonus;
        if (data->category == 3) {
            zoid->bullet_power_bonus += data->power;
            zoid->melee_power_bonus += data->power;
        }
        zoid->field_20F4 += data->field_50;
    }
}
extern void zdCalcWeaponS(ZoidState *zoid, s32 part);

void zdCalcWeapon(ZoidState *zoid, s32 weapon)
{
    Weapon3 *entry;

    if (zoid != 0 && weapon >= 0) {
        entry = &sWeapon[weapon];
        if (entry->active != 0) {
            zdCalcWeaponS(zoid, entry->type);
        }
    }
}
#include "game_person_data.h"

void zdCalcMan(ZoidState *zoid, s32 person)
{
    if (zoid != 0 && person >= 0) {
        PersonData *pilot = &Tea_persondat[person];
        zoid->turn_bonus += pilot->turn_bonus;
        zoid->melee_power_bonus += pilot->melee_power_bonus;
        zoid->bullet_power_bonus += pilot->bullet_power_bonus;
    }
}
void zdCalcPre(ZoidState *zoid)
{
    zoid->field_20C0 = 0;
    zoid->field_20C4 = 0;
    zoid->radar_range_bonus = 0;
    zoid->search_range_bonus = 0;
    *(s32 *)((u8 *)zoid + ZS_1F6C) = 0;
    zoid->armor_bonus = 0;
    zoid->field_20D8 = 0;
    zoid->speed_bonus = 0;
    zoid->bullet_power_bonus = 0;
    zoid->melee_power_bonus = 0;
    zoid->turn_bonus = 0;
    zoid->field_20F4 = 0;
}
typedef struct ZoidDataE {
    u8 pad_000[0x34];
    u8 us_pad_0034[0x14];
    u8 pad_000_us[0x3C - 0x34];
    s32 field_003C;
    u8 pad_040[0x4];
    s32 field_0044;
    u8 pad_048[0xC];
    s16 armor;
    s16 speed;
    u8 pad_058[0x78A - 0x58];
    s16 turn;
    u8 pad_78C[0x4];
    s16 radar_range;
    s16 search_range;
    u8 pad_794[0x7E8 - 0x794];
} ZoidDataE;
typedef struct AnimDataE {
    u8 pad_000[0xBC];
    s32 speed;
} AnimDataE;

#define Zoid ((ZoidState *)Zoid)

#ifdef ZOIDS_PORT64
static_assert(__builtin_offsetof(ZoidState, armor) == ZS_1DE4, "farm defense");
static_assert(__builtin_offsetof(ZoidState, field_1F04) == ZS_1DE8, "farm speed");
static_assert(__builtin_offsetof(ZoidState, field_20F8) == ZS_1F94, "farm BP");
#endif
void zdCalcEpi(ZoidState *zoid)
{
    ZoidDataE *data = &((ZoidDataE *)Tea_zoiddat)[zoid->type];
    AnimDataE *anim = (AnimDataE *)zoid->anim_data;

    zoid->field_1EF8 = (f32)(data->radar_range + zoid->radar_range_bonus);
    zoid->search_range = (f32)(data->search_range + zoid->search_range_bonus);
    zoid->armor = data->armor + zoid->armor_bonus;
    if (zoid->armor < 1) {
        zoid->armor = 1;
    }
    if (anim != 0) {
        zoid->field_1F04 = anim->speed + zoid->speed_bonus;
    } else {
        zoid->field_1F04 = data->speed + zoid->speed_bonus;
    }
    zoid->field_20F8 = data->field_003C + zoid->field_20F4;
    zoid->field_20C0 = data->field_0044 + zoid->field_20C4;
    if (zoid->field_20C0 < 0) {
        zoid->field_20C0 = 0;
    }
    zoid->field_20EC = data->turn + zoid->turn_bonus;
}
#undef Zoid
extern void zdCalcPre(ZoidState *zoid);
extern void zdCalcWeapon(ZoidState *zoid, s32 weapon);
extern void zdCalcWeaponS(ZoidState *zoid, s32 part);
extern void zdCalcMan(ZoidState *zoid, s32 person);
extern void zdCalcEpi(ZoidState *zoid);

void zdCalc(ZoidState *zoid)
{
    s32 i;

    if (zoid != 0 && zoid->joint != 0) {
        zdCalcPre(zoid);
        for (i = 0; i < 30; i++) {
            if (zoid->weapon_slots[i].joint != 0 && zoid->weapon_slots[i].weapon != -1) {
                zdCalcWeapon(zoid, zoid->weapon_slots[i].weapon);
            }
        }
        for (i = 0; i < 3; i++) {
            zdCalcWeaponS(zoid, zoid->additional_parts[i]);
        }
        if (zoid->field_1EA0 > 0) {
            zdCalcWeaponS(zoid, zoid->field_1EA0);
        }
        zdCalcMan(zoid, zoid->person);
        zdCalcEpi(zoid);
#ifdef ZOIDS_PORT64
        if (PORT_IS_VS3 && port_vs_variant(zoid->type))
            OSReport("mods: combat stats id=%d hp=%d armor=%d speed=%d turn=%d radar=%d search=%d section=%d option=%d/%d\n",
                     zoid->type, zoid->max_health, zoid->armor, zoid->field_1F04, zoid->field_20EC,
                     (int)zoid->field_1EF8, (int)zoid->search_range, zoid->damages[0].maximum_health,
                     zoid->option_energy, zoid->option_energy_max);
#endif
        OSReport("add power z%d \222e=%d , \212i\223\254=%d \n", zoid->index,
                 zoid->bullet_power_bonus, zoid->melee_power_bonus);
    }
}
#undef lit_1350
#define lit_1350 "add power z%d \x92" "e=%d , \x8ai\x93\xac=%d \n"
#define Zoid ((ZoidState *)Zoid)
void ZoidCalcAll(void)
{
    s32 i;
    for (i = 0; i < 16; i++) {
        zdCalc(&Zoid[i]);
    }
}
#undef Zoid
extern u8 IveSave[];
extern void zdCalcWeaponS(ZoidState *zoid, s32 part);
extern void zdCalcMan(ZoidState *zoid, s32 person);
extern void zdCalcPre(ZoidState *zoid);
extern void zdCalcEpi(ZoidState *zoid);

s32 zdCalcFarm(ZoidState *zoid, s32 slot, s32 a, s32 b)
{
    s32 index;
    s32 i;
    s32 w;
    u8 *base;

    if (zoid == 0)
        return 0;
    if (slot < 0)
        return 0;
    if (slot >= 4)
        slot = 0;
#ifdef ZOIDS_PORT64
    base = (u8 *)zoids_campaign_native_records() + slot * SAVE_REC_SIZE;
#else
    base = IveSave + slot * SAVE_REC_SIZE;
#endif
    index = *(s16 *)(base + 0x15f6);
    if (a != -1)
        index = a;
    if (b == -2) {
        b = b;
    }
    if (b == -3) {
        b = b;
    }
    if (index < 0)
        index = 0;
    zoid->type = *(s16 *)(base + 4 + index * 2);
    zdCalcPre(zoid);
    for (i = 0; i < 10; i++) {
        w = *(s16 *)(base + 0xb0e + index * 0x38 + i * 2);
        if (w != -1)
            zdCalcWeaponS(zoid, w);
    }
    for (i = 0; i < 3; i++) {
        do { w = *(s16 *)(base + 0x11da + index * 6 + i * 2); } while (0);
        if (w != -1)
            zdCalcWeaponS(zoid, w);
    }
    if (*(s16 *)(base + 0x119e + index * 2) > 0)
        zdCalcWeaponS(zoid, *(s16 *)(base + 0x119e + index * 2));
    zdCalcMan(zoid, -1);
    zdCalcEpi(zoid);
    return index;
}
void zdCalcZoid(ZoidState *zoid, s32 type, s32 arg)
{
    ZoidData *data;
    s32 part;
    s32 i;
    s32 weapon;

    if (zoid == 0) {
        return;
    }
    zoid->type = type;
    data = &Tea_zoiddat[type];
    zdCalcPre(zoid);
    for (i = 0; i < 8; i++) {
        part = data->default_parts[i];
        if (part != -1) {
            zdCalcWeaponS(zoid, part);
        }
    }
    weapon = -1;
    if (data->weapon_permissions[8] != 0) {
        weapon = data->default_parts[8];
    }
    if (data->weapon_permissions[9] != 0) {
        weapon = data->default_parts[9];
    }
    if (data->weapon_permissions[10] != 0) {
        weapon = 0x115;
    }
    if (data->weapon_permissions[11] != 0) {
        weapon = 0x18E;
    }
    if (weapon > 0) {
        zdCalcWeaponS(zoid, weapon);
    }
    zdCalcMan(zoid, -1);
    zdCalcEpi(zoid);
    arg = arg;
}

}
