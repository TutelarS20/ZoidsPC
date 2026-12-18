#include "../../port/src/port_menu_scope.h"
extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "types.h"
#ifndef MODELARCHIVE_MODELS_OFS /* port64: include/port64/static_desc.h */
#define MODELARCHIVE_MODELS_OFS 0x3C
#endif

#define NULL ((void *)0)

#include "ttl_main_vs3_internal.h"
#include "game_save.h"
#include "ttl_internal.h"
#include "ttl_battle_loadout.h"
#include "../../port/src/port_vanilla_config.h"
#ifdef ZOIDS_PORT64
#include "joint.h"
#include "dvd_file.h"
#define TTL_JOBJ_FLAGS(j) ((j)->flags)
#define TTL_JOBJ_ROT_Y(j) ((j)->rotation[1])
#define TTL_JOBJ_SCALE_X(j) ((j)->scale.x)
#define TTL_JOBJ_TRANS_X(j) ((j)->translation.x)
#define TTL_JOBJ_TRANS_Y(j) ((j)->translation.y)
#else
#define TTL_JOBJ_FLAGS(j) (((u32 *)(j))[5])
#define TTL_JOBJ_ROT_Y(j) (((f32 *)(j))[8])
#define TTL_JOBJ_SCALE_X(j) (((f32 *)(j))[11])
#define TTL_JOBJ_TRANS_X(j) (((f32 *)(j))[14])
#define TTL_JOBJ_TRANS_Y(j) (((f32 *)(j))[15])
#endif
#ifdef ZOIDS_PORT64
#include "../../port/src/port_ui_game.h"
#include "../../port/src/port_game.h"
#include "../../port/src/port_main_menu.h"
#include "../../port/src/port_debug.h"
#include "../zoid/zoid_vs3.h"
#endif

#include "ttl_main_internal.h"
#ifdef ZOIDS_PORT64
#include "../../port/src/net_zoids_campaign.h"
#define IveSave (zoids_campaign_native_records())
#endif

// VS III part IDs grouped by how the model attaches, independent of the
// weapon's attack type. Linked weapons need the next joint as well.
// Only regular loadout parts belong here, never special attacks or options.
enum WeaponSocket { Unknown, Dorsal, SidePair, SideSingle, Front, Tail, Belly, Head };

static WeaponSocket weaponSocket(int part)
{
    static const short pairs[] = {
        2,6,10,13,19,21,29,31,32,45,47,49,54,55,58,60,68,73,75,76,77,
        80,81,82,84,112,119,120,121,122,127,133,158,166,167,172,176,177,
        178,179,183,184,185,192,195,242,258,261,263,264,265,267,269,272,
        273,291,292,298,302,312,316,318,320,405,406,410,421
    };
    static const short dorsal[] = {
        1,3,5,7,9,12,15,16,17,18,20,24,26,27,28,30,34,35,42,48,56,57,
        61,62,65,67,69,70,71,72,74,78,79,83,85,86,87,90,91,93,94,95,98,
        107,109,110,111,113,114,115,116,117,126,130,131,138,146,161,163,
        164,165,171,173,186,187,189,194,196,197,198,199,240,241,245,247,
        249,254,255,260,268,270,271,274,275,293,295,296,299,300,301,303,
        304,305,307,308,309,310,311,313,315,319,321,323,419,420,424,448,449
    };
    static const short side[] = {8,44,46,64,193,244,256,266,276,322};
    static const short front[] = {4,11,14,23,25,50,51,53,66,96,97,123,170,243,297,407,409,447};
    static const short tail[] = {43,59,182,246,288,289};
    static const short belly[] = {190,238,290};
    static const short head[] = {22,33,63,141,168,175,188,239,259,294,317,408};
    for (int id : pairs) if (part == id) return SidePair;
    for (int id : dorsal) if (part == id) return Dorsal;
    for (int id : side) if (part == id) return SideSingle;
    for (int id : front) if (part == id) return Front;
    for (int id : tail) if (part == id) return Tail;
    for (int id : belly) if (part == id) return Belly;
    for (int id : head) if (part == id) return Head;
    return Unknown;
}

static WeaponSocket garageSocket(int zoid, int point)
{
    if (!port_cheat_weapons() || zoids_campaign_native_active() ||
        (unsigned)zoid >= 300 || (unsigned)point >= 8) return Unknown;
    const auto &z = Tea_zoiddat[zoid];
    const int joint = z.default_parts[10 + point];
    if ((unsigned)joint >= 28) return Unknown;
    if (joint == 19) return Head;
    // Gravity Wolf's single grenade launcher shares a paired side socket.
    if (z.default_parts[point] == 266) return SidePair;
    if (joint == 26) return Tail;
    // Empty factory slots use the first native weapon for that exact point.
    WeaponSocket kind = weaponSocket(z.default_parts[point]);
    for (int i = 0; i < 10 && kind == Unknown; ++i)
        if (z.weapon_points[i] == point) kind = weaponSocket(z.mount_parts[i]);
    return kind;
}

const char *port_garage_socket_label(void)
{
    switch (garageSocket(IveSave[0].field_15F4, menusetcl[4])) {
    case Dorsal: return "UPPER MOUNT";
    case SidePair: return "PAIRED SIDES";
    case SideSingle: return "SIDE MOUNT";
    case Front: return "FRONT MOUNT";
    case Tail: return "TAIL MOUNT";
    case Belly: return "LOWER MOUNT";
    case Head: return "HEAD MOUNT";
    default: return "";
    }
}

void menuPartsWepSetListZoid(s16 category, s16 zoid, s16 point)
{
    s16 i = 0;
    s16 j = 0;
    s16 found = 0;

    for (i = 0; i < 450; i++)
        IveSave[0].list_parts[i] = IveSave[0].list_flag[i] = -1;
    IveSave[0].list_count = 0;
    const WeaponSocket socket = garageSocket(zoid, point);
    if (socket != Unknown) {
        auto &save = IveSave[0];
        for (i = 1; i < 450; ++i) {
            if (Tea_partsdat[i].category != 1) continue;
            if (weaponSocket(i) != socket && !(socket == SidePair && i == 266)) continue;
            // These three models use extra joints beyond the normal socket.
            if (i == 307 || i == 182 || i == 21) {
                bool native = Tea_zoiddat[zoid].default_parts[point] == i;
                for (j = 0; j < 10; ++j)
                    if (Tea_zoiddat[zoid].weapon_points[j] == point &&
                        Tea_zoiddat[zoid].mount_parts[j] == i) native = true;
                if (!native) continue;
            }
            // -1 denotes a virtual catalog entry. Prefer real copies for swaps.
            for (j = 0; j < save.owned_part_count; ++j)
                if (save.owned_parts[j] == i) { save.list_flag[save.list_count] = j; break; }
            save.list_parts[save.list_count++] = i;
        }
        return;
    }
    for (i = 0; i < IveSave[0].owned_part_count; i++) {
        if (IveSave[0].owned_parts[i] > 0) {
            OSReport("PARTS List %d %d %s\n", i, IveSave[0].owned_parts[i], Tea_partsdat[IveSave[0].owned_parts[i]].name);
            found = 0;
            for (j = 0; j < 10; j++) {
                if (Tea_zoiddat[zoid].mount_parts[j] > 0 && IveSave[0].owned_parts[i] == Tea_zoiddat[zoid].mount_parts[j]
                    && point == Tea_zoiddat[zoid].weapon_points[j]) {
                    OSReport("PARTS WepP=%d pr=%d  %d:%s\n", Tea_zoiddat[zoid].weapon_points[j],
                             Tea_partsdat[IveSave[0].owned_parts[i]].category, Tea_zoiddat[zoid].mount_parts[j],
                             Tea_partsdat[Tea_zoiddat[zoid].mount_parts[j]].name);
                    found = 1;
                }
            }
            if (found) {
                IveSave[0].list_parts[IveSave[0].list_count] = IveSave[0].owned_parts[i];
                IveSave[0].list_flag[IveSave[0].list_count] = i;
                IveSave[0].list_count++;
            }
        }
    }
    OSReport("PARTS SET %d Wep%d max=%d\n", category, point, IveSave[0].list_count);
    if (IveSave[0].list_count == 0) {
        for (i = 0; i < 450; i++) {
        }
    }
}
#undef lit_1046
#define lit_1046 "PARTS List %d %d %s\n"
#undef lit_1047
#define lit_1047 "PARTS WepP=%d pr=%d  %d:%s\n"
#undef lit_1048
#define lit_1048 "PARTS SET %d Wep%d max=%d\n"
void menuPartsShopListZoid(s16 category, s16 zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { menuPartsShopListZoid_vs3(category, zoid); return; }
#endif
    s16 i = 0;
    s16 k = 0;
    s16 ok = 0;

    for (i = 0; i < 450; i++)
        IveSave[0].list_parts[i] = IveSave[0].list_flag[i] = -1;
    IveSave[0].list_count = 0;
    for (i = 0; i < 450; i++) {
        if (IveSave[0].shop_flag[i] && Tea_partsdat[i].category == category && Tea_partsdat[i].price != 0) {
            if (Tea_partsdat[i].zoids[0] == -1) {
                ok = 1;
            } else {
                for (k = 0; k < 12; k++) {
                    if (Tea_partsdat[i].zoids[k] == zoid) {
                        ok = 1;
                        break;
                    }
                }
            }
            if (ok) {
                ok = 0;
                OSReport("PARTSshop %d:n=%3d z=%d %s pr=%d\n", i, IveSave[0].list_count, zoid, Tea_partsdat[i].short_name,
                         category);
                IveSave[0].list_parts[IveSave[0].list_count] = i;
                IveSave[0].list_flag[IveSave[0].list_count] = i;
                IveSave[0].list_count++;
            }
        }
    }
}
#undef lit_1079
#define lit_1079 "PARTSshop %d:n=%3d z=%d %s pr=%d\n"
void menuPartsShopListAttackerCompareZoid(s16 category, s16 zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { menuPartsShopListAttackerCompareZoid_vs3(category, zoid); return; }
#endif
    s16 i = 0;
    s16 k = 0;
    s16 mount = 0;

    for (i = 0; i < 450; i++)
        IveSave[0].list_parts[i] = IveSave[0].list_flag[i] = -1;
    IveSave[0].list_count = 0;
    for (i = 0; i < 450; i++) {
        if (IveSave[0].shop_flag[i] && Tea_partsdat[i].category == category && Tea_partsdat[i].price != 0) {
            for (k = 0; k < 10; k++) {
                mount = Tea_zoiddat[zoid].mount_parts[k];
                if (mount > 0 && i == mount) {
                    IveSave[0].list_parts[IveSave[0].list_count] = i;
                    IveSave[0].list_flag[IveSave[0].list_count] = i;
                    IveSave[0].list_count++;
                    break;
                }
            }
        }
    }
}
void menuPartsHaveListZoid(s16 category, s16 zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { menuPartsHaveListZoid_vs3(category, zoid); return; }
#endif
    s16 i = 0;
    s16 k = 0;
    s16 part = 0;
    s16 ok = 0;

    for (i = 0; i < 450; i++)
        IveSave[0].list_parts[i] = IveSave[0].list_flag[i] = -1;
    IveSave[0].list_count = 0;
    for (i = 0; i < IveSave[0].owned_part_count; i++) {
        part = IveSave[0].owned_parts[i];
        if (part > 0 && Tea_partsdat[part].category == category) {
            if (zoid == -1)
                ok = 1;
            if (Tea_partsdat[part].zoids[0] == -1) {
                ok = 1;
            } else {
                for (k = 0; k < 12; k++) {
                    if (Tea_partsdat[part].zoids[k] == zoid) {
                        ok = 1;
                        break;
                    }
                }
            }
            if (ok) {
                ok = 0;
                OSReport("PARTSshop[%d] %d:n=%3d z=%d %s pr=%d\n", i, part, IveSave[0].list_count, zoid,
                         Tea_partsdat[i].short_name, category);
                IveSave[0].list_parts[IveSave[0].list_count] = part;
                IveSave[0].list_flag[IveSave[0].list_count] = i;
                IveSave[0].list_count++;
            }
        }
    }
}
#undef lit_1136
#define lit_1136 "PARTSshop[%d] %d:n=%3d z=%d %s pr=%d\n"

void menufnczoidmountpointdisp(void)
{
    s16 i = 0;
    s16 mount = 0;
    s16 count = 0;

    for (i = 0; i < 10; i++) {
        if ((s32)menuZoidMountPointDsip[i] == 1) {
            count++;
            mount = ttl_GetMountNo(IveSave[0].field_15F4, i);
            zdDispCursorSet(&Zoid[0], mount, 1);
        }
    }
    if (count == 0) {
        for (i = 0; i < 28; i++)
            zdDispCursorSet(&Zoid[0], i, 0);
    }
}

void menufnczoidmountpointdispset(s8 point)
{
    s16 i = 0;

    for (i = 0; i < 28; i++)
        menuZoidMountPointDsip[i] = 0;
    if (point >= 0) {
        menuZoidMountPointDsip[point] = 1;
        OSReport("MountPointDsip:%d\n", point);
    }
}
#undef lit_1160
#define lit_1160 "MountPointDsip:%d\n"
#pragma force_active on
static const char lit_1195[17] = "ZoidListDisp:Now";
#pragma force_active off

void menuZoidBattleGoPartsOptSet_GameZoid(s16 gz, s16 save, s16 slot, s32 flag)
{
    /* Preserve the legacy offline save normalization exactly. */
    for (int i = 0; i < TTL_BATTLE_PART_SLOTS; i++) {
        if (IveSave[save].zoid_parts[slot][i] == 0)
            IveSave[save].zoid_parts[slot][i] = -1;
    }
    ttl_battle_export_loadout(&IveSave[save], slot, flag != 0, &GameZoid[gz]);
}
#undef lit_1226
#define lit_1226 "\x95\x90\x8a\xed\x83J\x83\x89\x81[\x83Z\x83" "b\x83gGameZoid=%d WepP=%d mt=%d color=%d \n"
void ttl_HaveAddParts(s16 save, s16 part)
{
    s16 i = 0;

    if (part != -1) {
        OSReport("ADD PartsNo=%d p=%d max=%d-----------------------------------\n", part,
                 IveSave[save].owned_part_count, IveSave[save].owned_part_count);
        IveSave[save].owned_parts[IveSave[save].owned_part_count] = part;
        IveSave[save].owned_part_count++;
        for (i = 0; i < IveSave[save].owned_part_count; i++)
            OSReport("Parts p=%d:No=%3d %s \n", i, IveSave[save].owned_parts[i], Tea_partsdat[IveSave[save].owned_parts[i]].name);
    }
}
#undef lit_1897
#define lit_1897 "ADD PartsNo=%d p=%d max=%d-----------------------------------\n"
#undef lit_1898
#define lit_1898 "Parts p=%d:No=%3d %s \n"

void ttl_HaveAddZoid(s16 save, s16 zoid)
{
    if (zoid != -1) {
        IveSave[save].owned_zoids[IveSave[save].owned_zoid_count] = zoid;
        ttl_IveSaveSetZoidDefParts(save, IveSave[save].owned_zoid_count, zoid);
        IveSave[save].owned_zoid_count++;
    }
}

s32 ttl_ZoidChkWepPoint(s16 zoid, s16 point)
{
    s16 i = 0;

    if (garageSocket(zoid, point) != Unknown) return 1;
    for (i = 0; i < 10; i++) {
        if (point == Tea_zoiddat[zoid].weapon_points[i])
            return 1;
    }
    return 0;
}

s32 ttl_ZoidWepPointPermission(s16 zoid, s16 point)
{
    s32 ok = 0;

    if (garageSocket(zoid, point) != Unknown) return 1;
    ok = ttl_ZoidChkWepPoint(zoid, point);
    if (ok == 0)
        return 0;
    if (Tea_zoiddat[zoid].point_flags[point] == 0)
        return 0;
    return 1;
}

s16 ttl_ZoidRemoveContractWep(s16 save, s16 slot, s16 point)
{
    s16 zoid = 0;
    s16 part = 0;

    if (slot >= IveSave[save].owned_zoid_count)
        return -1;
    if (slot < 0)
        return -1;
    zoid = IveSave[save].owned_zoids[slot];
    if (zoid < 0)
        return -1;
    if (point < 0)
        return -1;
    if (point >= 8)
        return -1;
    if (Tea_zoiddat[zoid].point_flags[point] == 0 && garageSocket(zoid, point) == Unknown)
        return -1;
    part = IveSave[save].zoid_parts[slot][point];
    if (part <= 0)
        return -1;
    IveSave[save].zoid_parts[slot][point] = -1;
    OSReport("\x8e\xe6\x8aO\x82\xb5Parts=%d WepPOint=%d \n", part, point);
    return part;
}
#undef lit_1930
#define lit_1930 "\x8e\xe6\x8aO\x82\xb5Parts=%d WepPOint=%d \n"

s16 ttl_ZoidRemoveContractOpt(s16 save, s16 slot)
{
    s16 option = 0;
    s16 zoid = 0;

    zoid = IveSave[save].owned_zoids[slot];
    option = IveSave[save].zoid_field_119E[slot];
    IveSave[save].zoid_field_119E[slot] = -1;
    if (option <= 0)
        return -1;
    return option;
}

s16 ttl_ZoidRemoveContractSub(s16 save, s16 slot, s16 sub)
{
    s16 zoid = 0;
    s16 value;

    zoid = IveSave[save].owned_zoids[slot];
    value = 0;
    if (sub < 0)
        return -1;
    if (sub >= 3)
        return -1;
    value = IveSave[save].zoid_field_11DA[slot][sub];
    IveSave[save].zoid_field_11DA[slot][sub] = -1;
    if (value <= 0)
        return -1;
    return value;
}

void ttl_WeaponAllUnMount(s16 slot)
{
    s16 unused0 = 0;
    s16 unused1 = 0;
    s16 i = 0;
    s16 c = 0;
    s16 d = 0;
    s16 unused4 = 0;

    for (i = 0; i < 10; i++) {
        if (IveSave[0].zoid_parts[slot][i] != -1)
            ttl_GetMountNo(IveSave[0].owned_zoids[slot], i);
        d = 1;
    }
    ZoidWeaponPurge(&Zoid[0]);
    for (i = 0; i < 28; i++) {
        menuwepdispmount[i] = -1;
    }
    menuwepdispnum = 0;
    c = 1;
    d = d;
    d = d;
    d = d;
    d = d;
    slot = 0;
}

void ttl_WeaponAllMount(s16 slot)
{
    s16 unused0 = 0;
    s16 unused1 = 0;
    s16 i = 0;
    s16 zoid = 0;
    s16 mount = 0;
    s32 weapon;

    zoid = IveSave[0].owned_zoids[slot];
    for (i = 0; i < 10; i++) {
        if (IveSave[0].zoid_parts[slot][i] != -1) {
            mount = ttl_GetMountNo(zoid, i);
            sWeaponMount(IveSave[0].zoid_parts[slot][i], &Zoid[0], mount, i);
            OSReport("NowZoid=%s %d wepp=%d parts=%d %d\n", Tea_zoiddat[zoid].name, i, ttl_GetMountNo(zoid, i),
                     Tea_zoiddat[zoid].default_parts[i], IveSave[0].zoid_parts[slot][i]);
            weapon = *(s32 *)((u8 *)&Zoid[0] + mount * 0x10 /* 64-bit sizeof(WeaponSlot); was 12 */ + ZS_185C);
            if (weapon != -1)
                sWeaponColor(weapon, IveSave[0].part_colors[slot][mount], 0);
        }
    }
}
#undef lit_2068
#define lit_2068 "NowZoid=%s %d wepp=%d parts=%d %d\n"

s16 ttl_GetMountNo(s16 zoid, s16 slot)
{
    return Tea_zoiddat[zoid].default_parts[slot + 10];
}

void menu_sDispAllHavePartsList(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { menu_sDispAllHavePartsList_vs3(); return; }
#endif
    s16 tbl[7] = { 0, 1, 3, 4, 0, 0, 0 };
    s32 u7 = 7;
    s32 u1 = 1;
    s16 u0 = 0;
    s32 u2 = 0;
    s32 u3 = 0;
    s32 idx = 22;
    s32 lines = 0;
    s32 k = 0;
    s16 pages = 0;
    s16 rem = 0;
    s16 part = 0;
    s16 off = 0;
    s32 dead = 0;
    HSD_JObj *jobj = 0;
    s16 i = 0;
    s16 count = 0;
    s16 n = 0;
    s32 u4 = 0;
    s16 u5 = 0;
    s16 list[450];

    if (flag_AllHavePartsList != 0) {
        count = 0;
        for (i = 0; i < IveSave[0].owned_part_count; i++) {
            if (IveSave[0].owned_parts[i] > 0) {
                list[i] = IveSave[0].owned_parts[i];
                count++;
            }
        }
        n = count;
        pages = n / 13;
        rem = n % 13;
        if (rem > 13)
            rem = 13;
        if (flag_AllHavePartsList > pages + 1) {
            dead = 0;
        }
        if (flag_AllHavePartsList != 0 && flag_AllHavePartsListanm[1] == 0) {
            flag_AllHavePartsListanm[0] = 1;
            flag_AllHavePartsListanm[1] = 1;
        }
        if (flag_AllHavePartsList > pages + 1 && flag_AllHavePartsListanm[1] != 3) {
            flag_AllHavePartsListanm[0] = 1;
            flag_AllHavePartsListanm[1] = 3;
            flag_AllHavePartsList = 0;
        }
        off = 0;
        lines = lines;
        if (flag_AllHavePartsListanm[1] == 3)
            off = 1;
        if (pages + 1 == flag_AllHavePartsList - off)
            lines = rem;
        else
            lines = 13;
        dead = rem;
        dead = ~-~-n;
        flag_AllHavePartsListanm[0] = 1;
        flag_AllHavePartsListanm[1] = 2;
        SetAnimArc2((MenuArchive *)menu1p, idx, flag_AllHavePartsListanm[1]);
        jobjAnim(((MenuArchive *)menu1p)->joints[idx]);
        sMakeMatrix(((MenuArchive *)menu1p)->joints[idx]);
        if (flag_AllHavePartsList != 0) {
            jobjDispAll(GetChild(((MenuArchive *)menu1p)->joints[idx], 0, -1, -1, -1, -1));
            for (i = 0; i < 13; i++) {
                if (i < lines) {
                    k = i + (flag_AllHavePartsList - 1 - off) * 13;
                    part = list[k];
                } else {
                    part = 0;
                }
                jobj = GetChild(((MenuArchive *)menu1p)->joints[idx], 0, i + 1, -1, -1, -1);
                PutParts(0, part, jobj);
            }
            (void)jobj;
            if (flag_AllHavePartsListanm[1] == 0 && flag_AllHavePartsListanm[0] == 0)
                flag_AllHavePartsList = 0;
        }
    }
}

void menuZoidPartsCopy(s16 src_save, s16 src_slot, s16 dst_save, s16 dst_slot)
{
    s16 unused = 0;
    s16 i = 0;

    IveSave[dst_save].zoid_color[dst_slot] = IveSave[src_save].zoid_color[src_slot];
    IveSave[dst_save].owned_zoids[dst_slot] = IveSave[src_save].owned_zoids[src_slot];
    for (i = 0; i < 28; i++)
        IveSave[dst_save].zoid_parts[dst_slot][i] = IveSave[src_save].zoid_parts[src_slot][i];
    for (i = 0; i < 28; i++)
        IveSave[dst_save].part_colors[dst_slot][i] = IveSave[src_save].part_colors[src_slot][i];
    for (i = 0; i < 3; i++)
        IveSave[dst_save].zoid_field_11DA[dst_slot][i] = IveSave[src_save].zoid_field_11DA[src_slot][i];
    IveSave[dst_save].zoid_field_119E[dst_slot] = IveSave[src_save].zoid_field_119E[src_slot];
}

s16 menuSeartchPartsHave(s16 part)
{
    s16 i = 0;
    s16 count = 0;

    for (i = 0; i < IveSave[0].owned_part_count; i++) {
        if (IveSave[0].owned_parts[i] == part)
            count++;
    }
    return count;
}

s16 menuSeartchPartsZoid(s16 part, s16 slot)
{
    s16 kind = 0;
    s16 i = 0;
    s16 unused = 0;
    s16 count = 0;

    kind = Tea_partsdat[part].category;
    if (kind == 1) {
        for (i = 0; i < 8; i++) {
            if (IveSave[0].zoid_parts[slot][i] == part)
                count++;
        }
    }
    if (kind == 2) {
        if (IveSave[0].zoid_field_119E[slot] == part)
            count++;
    }
    if (kind == 3) {
        for (i = 0; i < 3; i++) {
            if (IveSave[0].zoid_field_11DA[slot][i] == part)
                count++;
        }
    }
    return count;
}

s16 menuSeartchPartsAllZoid(s16 part)
{
    s16 unused = 0;
    s16 i = 0;
    s16 count = 0;
    s16 total = 0;

    for (i = 0; i < IveSave[0].owned_zoid_count; i++) {
        count = menuSeartchPartsZoid(part, i);
        total += count;
    }
    return total;
}

void menuDelPartsHave(s16 part)
{
    s16 i = 0;

    if (IveSave[0].owned_part_count > 0) {
        for (i = 0; i < IveSave[0].owned_part_count; i++) {
            if (IveSave[0].owned_parts[i] == part) {
                IveSave[0].owned_parts[i] = IveSave[0].owned_parts[IveSave[0].owned_part_count - 1];
                IveSave[0].owned_part_count--;
                printf("\x83p\x81[\x83" "c\x8d\xed\x8f\x9cOK pno=%d num=%d %s\n", part, IveSave[0].owned_part_count, Tea_partsdat[part].name);
                return;
            }
        }
        printf("\x83p\x81[\x83" "c\x8d\xed\x8f\x9c\x82\xc8\x82\xb5 pno=%d num=%d %s\n", part, IveSave[0].owned_part_count, Tea_partsdat[part].name);
    }
}
#undef lit_2316
#define lit_2316 "\x83p\x81[\x83" "c\x8d\xed\x8f\x9cOK pno=%d num=%d %s\n"
#undef lit_2317
#define lit_2317 "\x83p\x81[\x83" "c\x8d\xed\x8f\x9c\x82\xc8\x82\xb5 pno=%d num=%d %s\n"

void menuSortPartsHave(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { menuSortPartsHave_vs3(); return; }
#endif
    s16 i = 0;
    s16 j = 0;
    s16 tmp = 0;
    s16 a = 0;
    s16 dead0 = 0;
    s16 dead1 = 0;

    if (IveSave[0].owned_part_count > 1) {
        for (j = 0; j < IveSave[0].owned_part_count - 1; j++) {
            for (i = 0; i < IveSave[0].owned_part_count - 1; i++) {
                tmp = IveSave[0].owned_parts[i];
                if (IveSave[0].owned_parts[i] > IveSave[0].owned_parts[i + 1]) {
                    IveSave[0].owned_parts[i] = IveSave[0].owned_parts[i + 1];
                    IveSave[0].owned_parts[i + 1] = tmp;
                    (void)a;
                }
            }
        }
        for (j = 0; j < IveSave[0].owned_part_count - 1; j++) {
            for (i = 0; i < IveSave[0].owned_part_count - 1; i++) {
                tmp = IveSave[0].owned_parts[i];
                dead0 = Tea_partsdat[tmp].category;
                if (dead0 > (a = Tea_partsdat[(dead1 = IveSave[0].owned_parts[i + 1])].category)) {
                    IveSave[0].owned_parts[i] = IveSave[0].owned_parts[i + 1];
                    IveSave[0].owned_parts[i + 1] = tmp;
                    (void)dead1;
                    (void)a;
                }
            }
        }
    }
}

}
