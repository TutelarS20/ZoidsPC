extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "zoid_internal.h"
#include "game_mode.h"
#include "ground_collision.h"
#define Zoid ((ZoidState *)Zoid)

void zdLoadSuperAtackWp(ZoidState *zoid)
{
    s32 index = 0;
    s32 type = zoid->type;
    s32 part;
    s32 slot;
    s32 w;
    slot = Tea_zoiddat[type].default_parts[index * 2 + 20];
    part = Tea_zoiddat[type].default_parts[index * 2 + 21];

    if (part > 0 && slot >= 0) {
        sWeaponMount(part, zoid, slot, 0x13);
        w = zoid->weapon_slots[slot].weapon;
        OSReport("mount [%s] -- ", zoid);
    }
}
#undef Zoid
#undef lit_960
#define lit_960 "mount [%s] -- "

void zdLoadOption1(ZoidState *zoid, s32 part)
{
    s32 type = zoid->type;
    s32 slot = Tea_zoiddat[type].option_one;

    if (slot <= 27) {
        zoid->option_type = ZOID_OPTION_SHIELD;
        zoid->option_energy_max = 2000;
        zoid->option_energy = 0;
        zoid->option_start_cost = 500;
        zoid->option_hold_cost = 2;
        zoid->option_recharge = 3;
        sWeaponMount(part, zoid, slot, WEAPON_MOUNT_SHIELD);
    }
}
void zdLoadOption2(ZoidState *zoid, s32 part)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { zdLoadOption2_vs3(zoid, part); return; }
#endif
    s32 slot;
    s32 type;

    type = zoid->type;
    slot = Tea_zoiddat[type].option_two;
    if (slot <= 27) {
        zoid->option_type = 2;
        zoid->option_energy_max = 2000;
        zoid->option_energy = 0;
        zoid->option_start_cost = 500;
        zoid->option_hold_cost = 2;
        zoid->option_recharge = 6;
        sWeaponMount(part, zoid, slot, 11);
    }
}

void zdLoadOption3(ZoidState *zoid)
{
    zoid->option_type = ZOID_OPTION_CAMOUFLAGE;
    zoid->option_energy_max = 2000;
    zoid->option_energy = 0;
    zoid->option_start_cost = 500;
    zoid->option_hold_cost = 1;
    zoid->option_recharge = 3;
}

void zdLoadOption4(ZoidState *zoid)
{
    zoid->option_type = ZOID_OPTION_SMOKE;
    zoid->option_energy_max = 300;
    zoid->option_energy = 0;
    zoid->option_start_cost = 60;
    zoid->option_hold_cost = 3;
    zoid->option_recharge = 1;
    sWeaponMount(277, zoid, 11, WEAPON_MOUNT_SMOKE_MINE);
}

void zdLoadOption5(ZoidState *zoid)
{
    zoid->option_type = ZOID_OPTION_MINE;
    zoid->option_energy_max = 500;
    zoid->option_energy = 0;
    zoid->option_start_cost = 500;
    zoid->option_hold_cost = 10;
    zoid->option_recharge = 1;
    sWeaponMount(399, zoid, 11, WEAPON_MOUNT_SMOKE_MINE);
}
extern void zdLoadOption2(ZoidState *zoid, s32 part);

void zdLoadOption(ZoidState *zoid, s32 part)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { zdLoadOption_vs3(zoid, part); return; }
#endif
    u32 flags;
    s32 type;

    if (part != -1 && zoid != (void *)0 && zoid->joint != (void *)0) {
        zoid->field_1EA0 = part;
        flags = *(u32 *)((u8 *)&Tea_partsdat[part] + 0x64);
        zoid->booster_on = 0;
        type = ZOID_OPTION_NONE;
        if (flags & 1)
            type = ZOID_OPTION_CAMOUFLAGE;
        if (flags & 2)
            type = ZOID_OPTION_BOOSTER;
        if (flags & 4)
            type = ZOID_OPTION_SHIELD;
        if (flags & 0x10)
            type = ZOID_OPTION_MINE;
        if (flags & 0x20)
            type = ZOID_OPTION_SMOKE;
        zoid->option_type = type;
        if (zoid->option_type == ZOID_OPTION_SHIELD)
            zdLoadOption1(zoid, part);
        if (zoid->option_type == ZOID_OPTION_BOOSTER)
            zdLoadOption2(zoid, part);
        if (zoid->option_type == ZOID_OPTION_CAMOUFLAGE)
            zdLoadOption3(zoid);
        if (zoid->option_type == ZOID_OPTION_SMOKE)
            zdLoadOption4(zoid);
        if (zoid->option_type == ZOID_OPTION_MINE)
            zdLoadOption5(zoid);
        OSReport("option set!------ [no.%d] ---------\n", type);
    }
}
#undef lit_997
#define lit_997 "option set!------ [no.%d] ---------\n"
extern GameZoidV2 GameZoid[16];

void GameZoidInit(void)
{
    s32 i;
    for (i = 0; i < 16; i++) {
        GameZoid[i].type = -1;
    }
}
typedef struct ZoidInfoV2 {
    s32 type;
    s16 additional_parts[3];
    s16 health_bonus;
    u8 reserved_0C[0xC];
    s16 weapon_slots[10];
    s16 weapon_parts[10];
    u8 reserved_40[0xF];
    s8 color;
    s8 person;
} ZoidInfoV2;

s32 infoLoadZoid0(ZoidState *zoid, void *info)
{
    if (zoid == (void *)0) {
        return 0;
    }
    if (info == (void *)0) {
        return 0;
    }
    ZoidInit_(zoid, ((ZoidInfoV2 *)info)->type, 0);
    zoid->max_health += ((ZoidInfoV2 *)info)->health_bonus;
    zoid->health += ((ZoidInfoV2 *)info)->health_bonus;
    zoid->person = ((ZoidInfoV2 *)info)->person;
    ZoidColor(zoid, ((ZoidInfoV2 *)info)->color, 0);
    return 1;
}
typedef struct ZoidInfo1 {
    s32 type;
    s16 additional_parts[3];
    u8 reserved_0A[0xE];
    s16 weapon_slots[10];
    s16 weapon_parts[10];
    s8 weapon_colors[10];
    s16 option;
    u8 code_hi;
    u8 reserved_4D;
    u8 code_lo;
} ZoidInfo1;

extern void sWeaponMount(s32 part, ZoidState *zoid, s32 slot, s32 mount);
extern s32 zdWeaponColor(ZoidState *zoid, s32 slot, s32 color);

#define info ((ZoidInfo1 *)data)
s32 infoLoadZoid1(ZoidState *zoid, void *data)
{
    s32 i;
    s32 slot;
    s32 part;

    if (zoid == (void *)0) {
        return 0;
    }
    if (info == (void *)0) {
        return 0;
    }
    zoid->field_20A0 = info->code_lo + (info->code_hi << 8);
    for (i = 0; i < 10; i++) {
        slot = info->weapon_slots[i];
        part = info->weapon_parts[i];
        if (slot != 27 && slot != -1 && part > 0) {
            sWeaponMount(part, zoid, slot, i);
            zdWeaponColor(zoid, slot, info->weapon_colors[i]);
        }
    }
    zdLoadOption(zoid, info->option);
    for (i = 0; i < 3; i++) {
        zoid->additional_parts[i] = info->additional_parts[i];
    }
    return 1;
}
#undef info
typedef struct ZoidInfo {
    s32 type;
    s16 additional_parts[3];
    s16 health_bonus;
    u8 reserved_0C[0xC];
    s16 weapon_slots[10];
    s16 weapon_parts[10];
    s8 weapon_colors[10];
    u8 reserved_4A[0x2];
    u8 code_hi;
    u8 reserved_4D;
    u8 code_lo;
    s8 color;
    s8 person;
} ZoidInfo;

extern void sWeaponMount(s32 part, ZoidState *zoid, s32 slot, s32 mount);
extern s32 zdWeaponColor(ZoidState *zoid, s32 slot, s32 color);

#define info ((ZoidInfo *)data)
s32 infoLoadZoid(ZoidState *zoid, void *data)
{
    s32 i;
    s32 slot;
    s32 part;

    if (zoid == (void *)0)
        return 0;
    if (info == (void *)0)
        return 0;
    ZoidInit_(zoid, info->type, 0);
    zoid->max_health += info->health_bonus;
    zoid->health += info->health_bonus;
    zoid->person = info->person;
    zoid->field_20A0 = info->code_lo + (info->code_hi << 8);
    ZoidColor(zoid, info->color, 0);
    for (i = 0; i < 10; i++) {
        slot = info->weapon_slots[i];
        part = info->weapon_parts[i];
        if (slot != 27 && slot != -1 && part > 0) {
            sWeaponMount(part, zoid, slot, i);
            zdWeaponColor(zoid, slot, info->weapon_colors[i]);
        }
    }
    for (i = 0; i < 3; i++)
        zoid->additional_parts[i] = info->additional_parts[i];
    return 1;
}
#undef info
extern GameZoidV2 GameZoid[16];
extern void sWeaponMount(s32 part, ZoidState *zoid, s32 slot, s32 mount);
extern s32 zdWeaponColor(ZoidState *zoid, s32 slot, s32 color);
extern void zdLoadSuperAtackWp(ZoidState *zoid);
extern void zdLoadOption(ZoidState *zoid, s32 option);

#ifdef ZOIDS_PORT64
extern s32 sWeaponGetBullet(s32 weapon);
void port_net_log_mission_weapons(int index, const char *source)
{
    ZoidState *zoid;
    int count = 0;
    if (index < 0 || index >= 16) return;
    zoid = &((ZoidState *)(void *)Zoid)[index];
    for (int i = 0; i < 30; ++i)
        if (zoid->weapon_slots[i].weapon >= 0) ++count;
    OSReport("LAN: mission weapons Zoid[%d] source=%s count=%d "
             "slots0..5=%d/%d/%d/%d/%d/%d "
             "ammo0..5=%d/%d/%d/%d/%d/%d\n",
             index, source, count,
             zoid->weapon_slots[0].weapon, zoid->weapon_slots[1].weapon,
             zoid->weapon_slots[2].weapon, zoid->weapon_slots[3].weapon,
             zoid->weapon_slots[4].weapon, zoid->weapon_slots[5].weapon,
             zoid->weapon_slots[0].weapon >= 0 ? sWeaponGetBullet(zoid->weapon_slots[0].weapon) : -1,
             zoid->weapon_slots[1].weapon >= 0 ? sWeaponGetBullet(zoid->weapon_slots[1].weapon) : -1,
             zoid->weapon_slots[2].weapon >= 0 ? sWeaponGetBullet(zoid->weapon_slots[2].weapon) : -1,
             zoid->weapon_slots[3].weapon >= 0 ? sWeaponGetBullet(zoid->weapon_slots[3].weapon) : -1,
             zoid->weapon_slots[4].weapon >= 0 ? sWeaponGetBullet(zoid->weapon_slots[4].weapon) : -1,
             zoid->weapon_slots[5].weapon >= 0 ? sWeaponGetBullet(zoid->weapon_slots[5].weapon) : -1);
}
#endif

void ZoidInit1(ZoidState *zoid, s32 index, s32 slot)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidInit1_vs3(zoid, index, slot); return; }
#endif
    s32 i;
    s32 type;
    s32 mount;
    s32 color;
    s32 part;
#ifdef ENABLE_DEBUG_MENU
    u8 reserved_groups[10];
#endif

    if (zoid == 0)
        return;
    type = GameZoid[index].type;
    if (type == -1)
        return;
    ZoidInit(zoid, type);
    zoid->slot = slot;
    zoid->person = GameZoid[index].person;
    color = GameZoid[index].color;
    if (color != 0)
        ZoidColor(zoid, color, 0);
#ifdef ENABLE_DEBUG_MENU
    zoid_rt_scan_native_groups(zoid, index, type, reserved_groups);
#endif
    for (i = 0; i < 28; i++) {
        if (zoid->weapon_slots[i].joint != 0) {
            part = GameZoid[index].weapons[i];
            if (part >= 0) {
                color = GameZoid[index].weapon_colors[i];
#ifdef ENABLE_DEBUG_MENU
                mount = zoid_rt_pick_weapon_group(zoid, type, part, reserved_groups);
#else
                for (mount = 0; mount < 10; mount++) {
                    if (part == Tea_zoiddat[type].mount_parts[mount])
                        break;
                }
                if (mount == 10)
                    mount = 9;
#endif
                sWeaponMount(part, zoid, i, mount);
                zdWeaponColor(zoid, i, color);
                OSReport("GameZoid %d WpColor=%d\n", type, color);
            }
        }
    }
    zdLoadSuperAtackWp(zoid);
    zdLoadOption(zoid, GameZoid[index].option);
    for (i = 0; i < 3; i++)
        zoid->additional_parts[i] = GameZoid[index].additional_parts[i];
}
#undef lit_1081
#define lit_1081 "GameZoid %d WpColor=%d\n"

extern GameZoidV2 GameZoid[16];
extern void ZoidInit1(ZoidState *zoid, s32 index, s32 team);
extern s32 infoLoadZoid0(ZoidState *zoid, void *info);
extern s32 infoLoadZoid1(ZoidState *zoid, void *info);
extern s32 infoLoadZoid(ZoidState *zoid, void *info);
#define Zoid ((ZoidState *)Zoid)

#ifdef ZOIDS_PORT64
/* 09h visual lifecycle. Keep the wire identity layout in sync with
   port/game/net_mission_state.cpp; ownership here is replica-local. */
enum MissionVisualSource {
    MISSION_VISUAL_EMPTY = 0,
    MISSION_VISUAL_HUMAN = 1,
    MISSION_VISUAL_MAP_UNIT = 2,
    MISSION_VISUAL_GENE = 3
};
enum MissionVisualState {
    MISSION_VISUAL_WIRE_EMPTY = 0,
    MISSION_VISUAL_WIRE_ALIVE = 1,
    MISSION_VISUAL_WIRE_DEAD = 2
};
struct MissionVisualIdentity {
    u8 source;
    u32 source_id, generation;
};
extern int net_mission(void);
extern int net_role(void);
extern void ZoidPurge(ZoidState *zoid);
extern s32 infoLoadZoid(ZoidState *zoid, void *info);
extern f32 zdColPosY(f32 *point, u16 *selector);
extern void ZoidSetAnim(ZoidState *zoid, s32 anim);
extern void sMakeMatrix(HSD_JObj *joint);
extern void port_net_retire_zoid(int slot);

static MissionVisualIdentity mission_visual_identity[16];
static u8 mission_visual_known[16];
static u8 mission_visual_owned_gene[16];
static u8 mission_visual_retired[16];

bool mission_sync_visual(int slot, MissionVisualIdentity identity, int state)
{
    if (net_mission() != 21 || net_role() != 2 ||
        GameMode.game_type != 4 || GameMode.map != 21)
        return false;
    if (slot < 0 || slot >= 16 || state < MISSION_VISUAL_WIRE_EMPTY ||
        state > MISSION_VISUAL_WIRE_DEAD || identity.generation == 0)
        return false;

    ZoidState *zoid = &Zoid[slot];
    const bool same = mission_visual_known[slot] &&
        mission_visual_identity[slot].source == identity.source &&
        mission_visual_identity[slot].source_id == identity.source_id;

    if (state == MISSION_VISUAL_WIRE_EMPTY ||
        (mission_visual_known[slot] && !same)) {
        /* Only odd replica gene slots are proven dynamically owned here.
           Human/camera slots are deliberately never purged. */
        if (mission_visual_owned_gene[slot]) {
            ZoidPurge(zoid);
            mission_visual_owned_gene[slot] = 0;
        }
        mission_visual_known[slot] = 0;
        mission_visual_retired[slot] = 0;
        if (state == MISSION_VISUAL_WIRE_EMPTY) return true;
    }

    if (identity.source == MISSION_VISUAL_EMPTY ||
        identity.source_id == 0xffffffffu) return false;

    if (state == MISSION_VISUAL_WIRE_DEAD) {
        if (!same || !zoid->joint) return false;
        if (!mission_visual_retired[slot]) {
            port_net_retire_zoid(slot);
            mission_visual_retired[slot] = 1;
        }
        return true;
    }

    if (identity.source == MISSION_VISUAL_GENE) {
        if (identity.source_id >= 10 || !(slot & 1)) return false;
        const bool new_generation = !same ||
            mission_visual_identity[slot].generation != identity.generation;
        if (!zoid->joint || !same) {
            MapGeneV2 *gene = &mgI.genes[identity.source_id];
            if (!gene->active || gene->count <= 0 ||
                !infoLoadZoid(zoid, &gene->info) || !zoid->joint) {
                OSReport("LAN: visual gene spawn rejected slot=%d gene=%u\n",
                         slot, identity.source_id);
                return false;
            }
            mission_visual_owned_gene[slot] = 1;
            zoid->slot = 1;
            zoid->gene_x = gene->x;
            zoid->gene_z = gene->z;
            zoid->position[0] = gene->x;
            zoid->position[2] = gene->z;
            zoid->position[1] = 1.0f + zdColPosY(zoid->position, 0);
        }
        if (new_generation) {
            zoid->action = 0;
            zoid->requested_action = 0;
            zoid->death_pending = 0;
            zoid->death_started = 0;
            ZoidSetAnim(zoid, 1);
            jobjAnim(zoid->joint);
            sMakeMatrix(zoid->joint);
            mission_visual_retired[slot] = 0;
        }
    } else if (!same || !zoid->joint) {
        OSReport("LAN: visual origin not preloaded slot=%d source=%u id=%u\n",
                 slot, identity.source, identity.source_id);
        return false;
    }

    mission_visual_identity[slot] = identity;
    mission_visual_known[slot] = 1;
    return true;
}
#endif

int port_net_spawn_gene(int slot, int gene_index)
{
    MapGeneV2 *gene;
    ZoidState *zoid;
    if (slot < 1 || slot >= 16 || !(slot & 1) || gene_index < 0 || gene_index >= 10)
        return 0;
    zoid = &Zoid[slot];
    gene = &mgI.genes[gene_index];
    if (zoid->joint || !gene->active || gene->count <= 0) return 0;
    if (!infoLoadZoid(zoid, &gene->info))
        return 0;
    zoid->gene_x = gene->x;
    zoid->gene_z = gene->z;
    zoid->position[0] = gene->x;
    zoid->position[2] = gene->z;
    zoid->position[1] = 100.0f;
    zoid->position[1] = 1.0f + zdColPosY(zoid->position, 0);
    zoid->field_20BC = gene->count - 1;
    zoid->field_20B4 = gene->frames * 60;
    zoid->field_20B8 = zoid->field_20B4;
    return zoid->joint != 0;
}

int port_net_gene_for_zoid(int slot)
{
    ZoidState *zoid;
    if (slot < 1 || slot >= 16 || !(slot & 1)) return 255;
    zoid = &Zoid[slot];
    for (int i = 0; i < 10; ++i) {
        MapGeneV2 *gene = &mgI.genes[i];
        if (gene->active && gene->count > 0 &&
            zoid->gene_x == gene->x && zoid->gene_z == gene->z)
            return i;
    }
    return 255;
}

void port_net_retire_zoid(int slot)
{
    ZoidState *zoid;
    if (slot < 0 || slot >= 16) return;
    zoid = &Zoid[slot];
    if (!zoid->joint) return;
    /* Preserve joint and allocations; replica clients do not execute death simulation. */
    zoid->health = 0;
    zoid->death_pending = 1;
    zoid->death_started = 1;
}

void port_net_revive_zoid(int slot)
{
    if (slot < 0 || slot >= 16) return;
    Zoid[slot].death_pending = 0;
    Zoid[slot].death_started = 0;
}

void ZoidInitAll(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ZoidInitAll_vs3(); return; }
#endif
    ZoidState *zoid;
    ZoidState *zoid2;
    ZoidState *zoid3;
    s32 cnt;
    s32 slots[17];
    s32 start;
    s32 n;
    s32 team;
    MapUnitV2 *unit2;
    MapGeneV2 *gene;
    s32 type;
    s32 human;
    MapUnitV2 *unit;
    s32 result;
    s32 i;

#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) zoid_vs3_reset();
#endif
    cnt = 0;
    for (i = 0; i < 17; i++) {
        slots[i] = -1;
    }
    if (GameMode.game_type == 9) {
        for (i = 0; i < 16; i++) {
            GameZoid[i].type = -1;
        }
    }
    for (i = 0; i < 16; i++) {
        type = GameZoid[i].type;
        if (type == -1) {
            continue;
        }
        if (i < 5) {
            team = 0;
        } else {
            team = 1;
        }
        if (team == 1 && (GameMode.game_type == 1 || GameMode.game_type == 4)) {
            continue;
        }
        n = (i % 5) * 2 + team;
        ZoidInit1(&Zoid[n], i, team);
    }
    for (i = 0; i < 17; i++) {
        unit = &mgI.units[i];
        switch (unit->kind) {
        case 0:
        case 2:
            break;
        case 1:
        case 3:
        case 4:
            zoid = 0;
            if (unit->kind == 1) {
                zoid = 0;
                if (unit->enabled != 0) {
                    human = unit->field_111;
                    start = human + 1;
                    if (GameMode.game_type == 9) {
                        start &= 1;
                    }
                    for (n = start; n < 16; n += 2) {
                        if (n < 0 || n >= 16) {
                            break;
                        }
                        if (Zoid[n].joint == (void *)0) {
                            break;
                        }
                    }
                    if (n < 0 || n >= 16) {
                        continue;
                    }
                    if (Zoid[n].joint != 0) {
                        continue;
                    }
                    zoid = &Zoid[n];
                    result = infoLoadZoid0(zoid, &unit->info);
                    if (result == 0) {
                        slots[i] = -1;
                        continue;
                    }
                    zoid->field_20A0 = unit->f10E + unit->f10C * 256;
                    slots[i] = n;
                    zoid->slot = (human + 1) & 1;
                    OSReport("zd=%d grp=%d\n", n, zoid->slot);
                }
            }
            if (unit->kind == 3) {
                if (cnt < 0 || cnt >= 16) {
                    continue;
                }
                zoid = &Zoid[cnt];
                cnt++;
            }
            if (unit->kind == 4) {
                zoid = &Zoid[2];
                Zoid[2].field_20A0 = unit->f10E + unit->f10C * 256;
            }
            if (zoid != 0) {
#ifdef ZOIDS_PORT64
                if (PORT_IS_VS3) {
                    ZoidStartPos_vs3(zoid, unit);
                } else
#endif
                {
                zoid->position[0] = unit->x;
                zoid->position[2] = unit->z;
                zoid->position[1] = 100.0f;
                zoid->position[1] = 1.0f + zdColPosY(zoid->position, 0);
                zoid->heading = 2 * (3.1415926 * (f32)unit->heading) / 360.0;
                }
            }
            break;
        }
    }
    for (i = 0; i < 17; i++) {
        unit2 = &mgI.units[i];
        switch (unit2->kind) {
        case 0:
            break;
        case 1:
            if (unit2->kind == 1 && unit2->enabled != 0) {
                n = slots[i];
                if (n != -1 && Zoid[n].joint != 0) {
                    zoid2 = &Zoid[n];
                    infoLoadZoid1(zoid2, &unit2->info);
                }
            }
            break;
        case 2:
            break;
        }
    }
    for (i = 0; i < 10; i++) {
        gene = &mgI.genes[i];
        if (gene->active == 0) {
            continue;
        }
        if (gene->count <= 0) {
            continue;
        }
        for (n = 1; n < 16; n += 2) {
            zoid3 = &Zoid[n];
            if (zoid3->joint == 0) {
                break;
            }
        }
        if (n >= 16) {
            break;
        }
        team = mgI.units[0].kind;
        port_net_spawn_gene(n, i);
    }
    if (GameMode.game_type == 3) {
        if (GameMode.win == 0) {
            Zoid[1].field_20A0 = Zoid[1].person + 120;
        } else {
            Zoid[1].field_20A0 = Zoid[1].person + 260;
        }
    }
    zoid2 = zoid2;
    zoid2 = zoid2;
    zoid2 = zoid2;
    zoid2 = zoid2;
    zoid = zoid;
    zoid = zoid;
    zoid = zoid;
}
#undef Zoid
#undef lit_1187
#define lit_1187 "zd=%d grp=%d\n"

}
