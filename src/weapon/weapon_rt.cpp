extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "types.h"
#include "joint.h"
#include "model_archive.h"
#ifdef ZOIDS_PORT64
#include "../../port/src/port_game.h"
#include "../zoid/zoid_vs3.h"
#if defined(ENABLE_DEBUG_MENU) || defined(PORT_GAME_API)
#include "../../port/include/port_debug_menu_bridge.h"
#endif
#endif

typedef struct WeaponSlot {
    s32 weapon;
    s32 field_04;
    HSD_JObj *joint;
} WeaponSlot;
typedef struct WeaponMountEntry {
    s32 active;
    s32 slot;
    s32 field_08;
} WeaponMountEntry;
typedef struct WeaponMount {
    s32 active;
    s32 state;
    WeaponMountEntry entries[4];
} WeaponMount;
typedef struct ZoidState {
    char name[0x20];
    s32 type;
    s32 person;
    void *field_0028;
    void *camera;
    u8 pad_0030[0x20];
    HSD_JObj *joint;
    u8 pad_0044[0x13E8];
    s32 mount_has_weapon[0x14];
    u8 pad_12F4[8];
    s32 weapon_mount;
    u8 pad_1300[0xC];
    WeaponMount weapon_mounts[0x14];
    u8 pad_176C[0xF0];
    WeaponSlot weapon_slots[0x1E];
    __INTPTR_TYPE__ camera_joint;
    u8 pad_19C8[0x1F8];
    f32 position[3];
    u8 pad_1B74[0xB8];
    u8 us_pad_1C2C[0xC];
    u8 pad_1B74_us[0x11A];
    u16 enemy_smoke_timer;
    u8 pad_1D48[0x1C];
    s32 death_started;
    u8 pad_1D68[0x14];
    u8 index;
    u8 slot;
    u8 target_pending;
    u8 target_slot;
    u8 pad_1D80[0x38];
    s32 stel_state;
    u8 pad_1DB0[0x30];
    f32 distances[0x10];
    u8 pad_1E20[0x164];
    s32 bullet_power_bonus;
    u8 pad_1F74[0x18];
} ZoidState;

typedef struct WeaponInverse3 {
    HSD_JObj *joint;
    f32 inverse[3][4];
    u8 pad_34[4];
    u8 zp_gap_end[0x4];
} WeaponInverse3;
typedef struct WeaponMarker3 {
    f32 position[3];
    s32 locked;
    s32 field_10;
    u8 zp_gap_0014[0x4];
    ZoidState *target;
    void *source;
    HSD_JObj *joint;
    s32 object_index;
    u8 zp_gap_end[0x4];
} WeaponMarker3;
typedef struct WeaponState3 {
    s32 active;
    u32 flags;
    u32 state_flags;
    s32 type;
    ModelArchive *archive;
    s32 model;
    u8 zp_gap_0018[0x4];
    void *pose;
    HSD_JObj *mount_joint;
    HSD_JObj *link_joint;
    HSD_JObj *link_target;
    HSD_JObj *pre_link_joint;
    HSD_JObj *pre_link_target;
    HSD_JObj *target_joint;
    HSD_JObj *scope_joint;
    ZoidState *owner;
    u8 pad_3C[8];
    HSD_JObj *barrels[0xC];
    HSD_JObj *trace_joints[0xD];
    f32 trace_positions[0xD][3];
    u8 zp_gap_0144[0x4];
    WeaponInverse3 inverses[0xC];
    s32 animation;
    s32 ammo;
    f32 range;
    f32 rate;
    s32 color;
    s32 bullet_kind;
    s32 marker_count;
    s32 marker_cursor;
    s16 drain;
    u8 pad_406[2];
    u8 zp_gap_0408[0x4];
    WeaponMarker3 markers[0x14];
} WeaponState3;
typedef struct PartData3 {
    u8 pad_00[0x48];
    char model_name[8];
    u8 pad_50[0x5C - 0x50];
    s32 bullets[2];
    u32 flags;
    u8 pad_68[4];
    s16 power;
    s16 range;
    s16 ammo;
    u8 pad_72[2];
    s16 marker_count;
    s16 rate;
    u8 pad_78[0xEE - 0x78];
    s16 cam_a[3];
    s16 cam_b[3];
    u8 pad_FA[0x124 - 0xFA];
} PartData3;

extern WeaponState3 sWeapon[100];
extern PartData3 Tea_partsdat[];
#ifdef PORT_GAME_API
extern u8 mod_first_fire[100];
extern s32 sprintf(char *buffer, const char *format, ...);
void sWeaponPurge(s32 weapon);
s32 sWeaponSetN(ModelArchive *archive, s32 type, s32 model, ZoidState *zoid, s32 slot, s32 ammo);
void sWeaponUnMount(ZoidState *zoid, s32 slot);
#endif

#ifdef PORT_GAME_API
int weapon_rt_replace_battle_part(void *owner, int slot, int part)
{
    ZoidState *z = (ZoidState *)owner;
    if (slot < 0 || slot >= 27 || !z->weapon_slots[slot].joint)
        return 0;

    int old_index = z->weapon_slots[slot].weapon;
    ModelArchive *old_archive = 0;
    int group = -1;
    if (old_index >= 0) {
        if (old_index >= 100 || !sWeapon[old_index].active || sWeapon[old_index].model != 0)
            return 0; // Do not replace only a secondary piece of another weapon.
        old_archive = sWeapon[old_index].archive;
        for (int i = 0; i < 10 && group < 0; ++i)
            for (int j = 0; j < 4; ++j)
                if (z->weapon_mounts[i].entries[j].active && z->weapon_mounts[i].entries[j].slot == slot) {
                    group = i;
                    break;
                }
        if (group < 0 || !old_archive)
            return 0; // Options and super weapons are not normal loadout slots.
        if (sWeapon[old_index].type == part)
            return 1;
    }

    char model[12], path[32];
    if (!part_rt_copy_model(part, model, sizeof model))
        return 0;
    sprintf(path, "weapon/%s.dat", model);
    ModelArchive *archive = LoadArc2(path);
    if (!archive)
        return 0;
    const int count = archive->model_count;
    int available = 0;
    for (int i = 0; i < 100; ++i)
        if (!sWeapon[i].active || (old_archive && sWeapon[i].archive == old_archive &&
                                  sWeapon[i].owner == z))
            ++available;
    if (count <= 0 || count > 4 || slot + count > 27 || count > available) {
        PurgeArc2(archive);
        return 0;
    }
    // Verify every component fits before taking off any of the original weapon.
    for (int i = 0; i < count; ++i) {
        int wp = z->weapon_slots[slot + i].weapon;
        if (!archive->models[i] || !z->weapon_slots[slot + i].joint ||
            (wp != -1 && (!old_archive || wp < 0 || wp >= 100 || sWeapon[wp].archive != old_archive))) {
            PurgeArc2(archive);
            return 0;
        }
    }
    if (group < 0) {
        // Higher groups use ordinary fire controls and do not need a Zoid animation.
        for (int i = 9; i >= 4 && group < 0; --i)
            if (!z->weapon_mounts[i].active)
                group = i;
        if (group < 0)
            group = 9;
    }
    WeaponMount *mount = &z->weapon_mounts[group];
    int entries = 0;
    for (int j = 0; j < 4; ++j) {
        WeaponMountEntry *entry = &mount->entries[j];
        if (!entry->active) {
            ++entries;
        } else if (old_archive && entry->slot >= 0 && entry->slot < 30) {
            int wp = z->weapon_slots[entry->slot].weapon;
            if (wp >= 0 && wp < 100 && sWeapon[wp].archive == old_archive)
                ++entries;
        }
    }
    if (entries < count) {
        PurgeArc2(archive);
        return 0;
    }

    if (old_index >= 0)
        sWeaponPurge(old_index);
    for (int i = 0; i < count; ++i) {
        int wp = sWeaponSetN(archive, part, i, z, slot + i, Tea_partsdat[part].ammo);
        if (wp < 0) {
            if (i == 0)
                PurgeArc2(archive);
            else
                sWeaponUnMount(z, slot);
            return 0;
        }
        int j = 0;
        while (mount->entries[j].active)
            ++j;
        mount->entries[j].slot = slot + i;
        mount->entries[j].field_08 = 0;
        mount->entries[j].active = 1;
        mod_first_fire[wp] = 1;
    }
    z->mount_has_weapon[group] = mount->active = 1;
    return 1;
}
#endif

#if defined(ENABLE_DEBUG_MENU) || defined(PORT_GAME_API)
void weapon_rt_fill_debug_weapons(PortDbgSnapshot *snap)
{
    s32 i;
    s32 z;
    s32 m;
    s32 e;
    s32 count = 0;

    if (!snap)
        return;

    for (i = 0; i < 100; i++) {
        const WeaponState3 *w = &sWeapon[i];
        if (w->active == 0)
            continue;
        if (count < PORT_DBG_MAX_WEAPONS) {
            PortDbgWeaponSnap *dst = &snap->weapons[count++];
            dst->slot_index = i;
            dst->type = w->type;
            dst->owner_zoid = w->owner ? zoid_rt_index_of((const void *)w->owner) : -1;
            dst->ammo = w->ammo;
            dst->animation = w->animation;
            dst->bullet_kind = w->bullet_kind;
            dst->marker_count = w->marker_count;
            dst->flags = w->flags;
            dst->state_flags = w->state_flags;
            dst->range = w->range;
            dst->rate = w->rate;
            part_rt_copy_name(w->type, dst->name, PORT_DBG_NAME_LEN);
        }
    }
    snap->active_weapon_count = count;

    /* Resolve mounted weapon type/ammo/name from sWeapon[] for each active zoid */
    for (z = 0; z < PORT_DBG_MAX_ZOIDS; z++) {
        PortDbgZoidSnap *zs = &snap->zoids[z];
        if (!zs->active)
            continue;
        for (m = 0; m < zs->mounted_count && m < PORT_DBG_MAX_MOUNTED_WEAPONS; m++) {
            PortDbgMountedWeapon *mw = &zs->mounted[m];
            s32 total_ammo = 0;
            s32 first_type = -1;
            for (e = 0; e < mw->sub_count && e < 4; e++) {
                s32 widx = mw->weapon_indices[e];
                if (widx >= 0 && widx < 100 && sWeapon[widx].active != 0) {
                    if (first_type < 0)
                        first_type = sWeapon[widx].type;
                    total_ammo += sWeapon[widx].ammo;
                }
            }
            mw->weapon_type = first_type;
            mw->ammo = total_ammo;
            if (first_type >= 0)
                part_rt_copy_name(first_type, mw->name, PORT_DBG_NAME_LEN);
        }
    }
}

extern void HSD_ShadowAddObject(void *shadow, HSD_JObj *jobj);

void weapon_rt_add_hd_shadow_objects(void *shadow, const void *owner_zoid)
{
    s32 i;
    if (!shadow || !owner_zoid)
        return;
    for (i = 0; i < 100; i++) {
        WeaponState3 *w = &sWeapon[i];
        if (w->active != 0 && (const void *)w->owner == owner_zoid &&
            (w->flags & 1) == 0 && w->archive != 0 &&
            w->model >= 0 && w->model < w->archive->model_count) {
            HSD_JObj *j = w->archive->models[w->model];
            if (j != 0)
                HSD_ShadowAddObject(shadow, j);
        }
    }
}
#endif
#pragma readonly_strings off
}
