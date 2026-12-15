extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "s_weapon_internal.h"
#pragma force_active on
WeaponState3 sWeapon[100];
#ifdef PORT_GAME_API
u8 mod_first_fire[100];
extern void port_log(const char *fmt, ...);
#endif
Lsr2 sLsr[11];
Lsr1_3 sLsr1[400];
#pragma force_active off
void sWeaponPrologue(void)
{
    ZeroMemory(sWeapon, sizeof(sWeapon));
#ifdef PORT_GAME_API
    ZeroMemory(mod_first_fire, sizeof(mod_first_fire));
#endif
}
void sWeaponPurgeD(ModelArchive *archive)
{
    WeaponState3 *weapon;
    s32 index;

    for (index = 0; index < 100; index++) {
        weapon = &sWeapon[index];
        if (weapon->active != 0 && weapon->model != 0 && weapon->archive == archive) {
            sWeaponPurge(index);
        }
    }
}
void sWeaponPurge(s32 index)
{
    WeaponState3 *weapon;
    ZoidState *zoid;
    WeaponMount *mount;
    s32 selected;
    s32 component;

    if (index >= 0 && index < 100) {
        weapon = &sWeapon[index];
        if (weapon->active == 0) {
            return;
        }
        stCopyMatReset(weapon->archive->models[weapon->model], weapon->pose);
        stStJobjUnref(weapon->pose);
        weapon->pose = 0;
        if (weapon->model == 0) {
            sWeaponPurgeD(weapon->archive);
            PurgeArc2(weapon->archive);
        }
        weapon->archive = 0;
        zoid = weapon->owner;
        if (zoid != 0) {
            s32 slot;

            for (slot = 0; slot < 30; slot++) {
                if (zoid->weapon_slots[slot].weapon == index) {
                    zoid->weapon_slots[slot].weapon = -1;
                    for (selected = 0; selected < 20; selected++) {
                        mount = &zoid->weapon_mounts[selected];
                        if (mount->active != 0) {
                            for (component = 0; component < 4; component++) {
                                WeaponMountEntry *entry = &mount->entries[component];

                                if (entry->active != 0 && entry->slot == slot) {
                                    entry->slot = -1;
                                    entry->active = 0;
                                }
                            }
                        }
                    }
                }
            }
            weapon->owner = 0;
        }
        weapon->active = 0;
#ifdef PORT_GAME_API
        mod_first_fire[index] = 0;
#endif
        ZeroMemory(weapon, sizeof(*weapon));
    }
}
s32 sWeaponSetN(ModelArchive *archive, s32 type, s32 model, ZoidState *zoid, s32 slot, s32 ammo)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return sWeaponSetN_vs3(archive, type, model, zoid, slot, ammo);
#endif
    char name[256];
    WeaponState3 *weapon;
    s32 bullet;
    HSD_JObj *joint;
    HSD_JObj *link;
    HSD_JObj *target;
    s32 i;
    s32 j;
    s32 index;

    if (zoid == (void *)0)
        return -1;
    if (archive == 0)
        return -1;
    if (slot >= 30)
        return -1;
    if (slot < 0)
        return -1;
    joint = zoid->weapon_slots[slot].joint;
    if (joint == (void *)0)
        return -1;
    if (zoid->weapon_slots[slot].weapon != -1)
        return -2;
    for (i = 0; i < 100; i++) {
        weapon = &sWeapon[i];
        if (weapon->active == 0)
            break;
    }
    if (i == 100)
        return -1;
    index = i;
    if (weapon->active != 0)
        return -1;
    weapon->archive = archive;
    weapon->model = model;
    weapon->owner = zoid;
    weapon->type = type;
    weapon->mount_joint = joint;
    weapon->target_joint = searchArcJoint2(weapon->archive, model, "target_joint");
    if (weapon->target_joint == (void *)0)
        weapon->target_joint = searchArcJoint2(weapon->archive, model, "target1_joint");
    weapon->scope_joint = searchArcJoint2(weapon->archive, model, "scope_joint");
    for (i = 0; i < 12; i++) {
        sprintf(name, "pa_%02d_joint", i);
        weapon->barrels[i] = searchArcJoint2(weapon->archive, model, name);
    }
    for (i = 0; i < 13; i++) {
        sprintf(name, "te_%02d_joint", i);
        weapon->trace_joints[i] = searchArcJoint2(weapon->archive, model, name);
        for (j = 0; j < 3; j++)
            weapon->trace_positions[i][j] = zoid->position[j];
    }
    link = searchArcJoint2(weapon->archive, model, "link_joint");
    if (link != 0 && slot < 29) {
        target = zoid->weapon_slots[slot + 1].joint;
        if (target != 0) {
            weapon->link_joint = link;
            weapon->link_target = target;
        }
    }
    link = searchArcJoint2(weapon->archive, model, "pre_link_joint");
    if (link != 0 && slot > 0) {
        target = zoid->weapon_slots[slot - 1].joint;
        if (target != 0) {
            weapon->pre_link_joint = link;
            weapon->pre_link_target = target;
        }
    }
    for (i = 0; i < 12; i++) {
        sprintf(name, "a_%x_joint", i);
        weapon->inverses[i].joint = searchArcJoint2(weapon->archive, model, name);
    }
    weapon->pose = makeJobj();
    stCopyObj(archive->models[model], weapon->pose);
    stCopyMatMobj(archive->models[model], weapon->pose);
    weapon->active = 1;
    weapon->ammo = ammo;
    weapon->animation = 0;
    weapon->marker_count = Tea_partsdat[type].marker_count;
    if (weapon->marker_count > 20)
        weapon->marker_count = 20;
    weapon->bullet_kind = 0;
    bullet = Tea_partsdat[type].bullets[0];
    if (bullet > 0)
        weapon->bullet_kind = Tea_bulletdat[bullet].trace;
    weapon->range = Tea_partsdat[type].range;
    weapon->rate = 0.01 * Tea_partsdat[type].rate;
    weapon->drain = Tea_partsdat[type].flags & 0x37;
    zoid->weapon_slots[slot].weapon = index;
    sWeaponSetAnim(index, 4);
    return index;
}
#undef lit_486
#define lit_486 "target_joint"
#undef lit_487
#define lit_487 "target1_joint"
#undef lit_488
#define lit_488 "scope_joint"
#undef lit_489
#define lit_489 "pa_%02d_joint"
#undef lit_490
#define lit_490 "te_%02d_joint"
#undef lit_491
#define lit_491 "link_joint"
#undef lit_492
#define lit_492 "pre_link_joint"
#undef lit_493
#define lit_493 "a_%x_joint"
s32 sWeaponSetU(s32 part, ZoidState *zoid, s32 slot, WeaponMount *mount, s32 usb)
{
    char name[100];
    ModelArchive *archive;
    s32 model;
    s32 i;
    s32 current;
    s32 ammo;
    s32 entry;
    s32 result;

    if (zoid == (void *)0)
        return -1;
    if (zoid->joint == (void *)0)
        return -1;
    if (slot < 0)
        return -1;
    if (slot > 27)
        return -1;
    if (zoid->weapon_slots[slot].joint == (void *)0)
        return -1;
    if (zoid->weapon_slots[slot].weapon != -1)
        return -1;
    if (part <= 0)
        return -1;
    if (part >= 450)
        return -1;
    sprintf(name, "weapon/%s.dat", Tea_partsdat[part].model_name);
    if (usb != 0)
        archive = LoadArc2USB(name);
    else
        archive = LoadArc2(name);
    if (archive == (void *)0)
        return -1;
    if (archive->model_data == (void *)0)
        return -1;
    ammo = Tea_partsdat[part].ammo;
    current = slot;
    result = 0;
    entry = 0;
    for (model = 0; model < archive->model_count; model++, current++) {
        for (; entry < 4; entry++) {
            if (mount->entries[entry].active == 0)
                break;
        }
        if (entry == 4)
            break;
        if (current >= 27)
            break;
        result = sWeaponSetN(archive, part, model, zoid, current, ammo);
        if (result == -1)
            break;
        if (result != -2) {
            mount->active = 1;
            mount->entries[entry].active = 1;
            mount->entries[entry].slot = current;
            mount->entries[entry].field_08 = 0;
        }
    }
    if (result == -1) {
        for (i = 0; i < model; i++)
            sWeaponPurge(zoid->weapon_slots[slot + i].weapon);
        return -1;
    }
    return archive->model_count;
}
#undef lit_549
#define lit_549 "weapon/%s.dat"
void sWeaponMountU(s32 weapon, ZoidState *zoid, s32 slot, s32 mount, s32 flag)
{
    WeaponMount *entry;
    s32 result;

    OSReport("mount wp    zoid=%d mt=%d act=%d wp=%d\n", zoid != 0 ? zoid->type : -1, slot, mount, weapon);
    if (zoid != (void *)0 && zoid->joint != (void *)0 && weapon > 0 && mount >= 0) {
        entry = &zoid->weapon_mounts[mount];
        result = sWeaponSetU(weapon, zoid, slot, entry, flag);
        if (result != -1) {
            zoid->mount_has_weapon[mount] = 1;
        }
    }
}
#undef lit_562
#define lit_562 "mount wp    zoid=%d mt=%d act=%d wp=%d\n"
#pragma force_active on
static const char lit_1491[12] = "start_joint";
static const char lit_1492[10] = "end_joint";
#pragma force_active off
void sWeaponUnMount(ZoidState *zoid, s32 slot)
{
    s32 weapon;

    if (zoid != (void *)0 && zoid->joint != (void *)0 && slot >= 0 && slot < 30) {
        weapon = zoid->weapon_slots[slot].weapon;
        sWeaponPurge(weapon);
    }
}
#ifdef PORT_GAME_API

void log_mod_weapon_fire(WeaponState3 *weapon)
{
    int index = (int)(weapon - sWeapon);
    if (mod_first_fire[index]) {
        mod_first_fire[index] = 0;
        port_log("mods: fighter %d fired loadout part %d (ammo %d)\n",
                 zoid_rt_index_of(weapon->owner), weapon->type, weapon->ammo);
    }
}
#endif
s32 sWeaponGetBullet(s32 index)
{
    WeaponState3 *weapon;

    if (index < 0) {
        return 0;
    }
    if (index >= 100) {
        return 0;
    }
    weapon = &sWeapon[index];
    if (weapon->active == 0) {
        return 0;
    }
    return weapon->ammo;
}
s32 sWeaponGetMountBullet(ZoidState *zoid, s32 index)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return sWeaponGetMountBullet_vs3(zoid, index);
#endif
    WeaponMount *mount;
    s32 total;
    s32 i;
    s32 found;
    s32 slot;
    s32 weapon;

    if (zoid == (void *)0) {
        return 0;
    }
    if (zoid->joint == (void *)0) {
        return 0;
    }
    if (index == -1) {
        return 0;
    }
    mount = &zoid->weapon_mounts[index];
    if (mount->active == 0) {
        return 0;
    }
    total = 0;
    found = 0;
    for (i = 0; i < 4; i++) {
        if (mount->entries[i].active != 0) {
            slot = mount->entries[i].slot;
            if (slot == -1) {
                mount->entries[i].active = 0;
            } else {
                weapon = zoid->weapon_slots[slot].weapon;
                if (weapon == -1) {
                    mount->entries[i].active = 0;
                    mount->entries[i].slot = -1;
                } else {
                    found++;
                    total += sWeaponGetBullet(weapon);
                }
            }
        }
    }
    if (found == 0) {
        mount->active = 0;
    }
    return total;
}
s32 sWeaponGetNumber(ZoidState *zoid, s32 selected)
{
    WeaponMount *mount;
    s32 index;
    s32 slot;
    s32 weapon;

    if (zoid == (void *)0) {
        return -1;
    }
    if (zoid->joint == (void *)0) {
        return -1;
    }
    if (selected == -1) {
        return -1;
    }
    mount = &zoid->weapon_mounts[selected];
    if (mount->active == 0) {
        return -1;
    }
    {
        s32 found = 0;

        for (index = 0; index < 4; index++) {
            if (mount->entries[index].active != 0) {
                slot = mount->entries[index].slot;
                if (slot != -1) {
                    weapon = zoid->weapon_slots[slot].weapon;
                    if (weapon != -1) {
                        return sWeapon[weapon].type;
                    }
                }
            }
        }
    }
    return -1;
}
/* Resolve the live sWeapon[] index of a mounted weapon. zdAI_WeaponGetID
   returns the weapon type, which is not an index into sWeapon[100]. */
s32 sWeaponGetMountIndex(ZoidState *zoid, s32 selected)
{
    WeaponMount *mount;
    s32 index;
    s32 slot;
    s32 weapon;

    if (zoid == (void *)0) {
        return -1;
    }
    if (zoid->joint == (void *)0) {
        return -1;
    }
    if (selected < 0 || selected >= 20) {
        return -1;
    }
    mount = &zoid->weapon_mounts[selected];
    if (mount->active == 0) {
        return -1;
    }
    for (index = 0; index < 4; index++) {
        if (mount->entries[index].active != 0) {
            slot = mount->entries[index].slot;
            if (slot < 0 || slot >= 30) {
                continue;
            }
            weapon = zoid->weapon_slots[slot].weapon;
            if (weapon >= 0 && weapon < 100) {
                return weapon;
            }
        }
    }
    return -1;
}
void sWeaponSetAnimWp(WeaponState3 *weapon, s32 animation)
{
    s32 index;
    HSD_JObj *joint;
    s32 model;
    PartData3 *part;
    s32 type;
    s16 cam_a;

    if (weapon == 0) {
        return;
    }
    if (weapon->active == 0) {
        return;
    }
    if (weapon->archive->models[weapon->model] == (void *)0) {
        return;
    }
    model = weapon->model;
    SetAnimArc2(weapon->archive, model, animation);
    joint = weapon->archive->models[model];
    if (joint != 0) {
        setAnimRate(joint, 1.0f);
        jobjAnim(joint);
        sMakeMatrix(joint);
    }
    weapon->animation = animation;
    weapon->state_flags &= ~0x10;
    type = weapon->type;
    part = &Tea_partsdat[type];
    index = -1;
    if (animation == 0) {
        index = 0;
    }
    if (animation == 2) {
        index = 1;
    }
    if (animation == 3) {
        index = 2;
    }
    if (index == -1) {
        return;
    }
    cam_a = part->cam_a[index];
    camSeTmJobj(camTmp, cam_a, weapon->mount_joint, part->cam_b[index]);
}
void sWeaponSetAnim(s32 index, s32 animation)
{
    WeaponState3 *weapon;

    if (index < 0) {
        return;
    }
    if (index >= 100) {
        return;
    }
    weapon = &sWeapon[index];
    sWeaponSetAnimWp(weapon, animation);
}
#pragma force_active on
namespace { __declspec(section ".sdata2") extern const f32 lit_753[1] = { 0.0f }; }
namespace { __declspec(section ".sdata2") extern const f64 lit_754[1] = { 0.2 }; }
namespace { __declspec(section ".sdata2") extern const f64 lit_755[1] = { 0.5 }; }
namespace { __declspec(section ".sdata2") extern const f64 lit_756[1] = { 3.0 }; }
static const f64 lit_757[1] = { 0.1 };
static const f64 lit_758[1] = { 0.025 };
#pragma force_active off
#undef lit_794
#define lit_794 "F\x1c@"
#pragma dont_inline off
void sWeaponAnim(WeaponState3 *weapon)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { sWeaponAnim_vs3(weapon); return; }
#endif
    HSD_JObj *mount;
    HSD_JObj *joint;
    HSD_JObj *target_joint;
    void *aobj;
    ZoidState *owner;
    ZoidState *target;
    s32 model;
    s32 type;
    u32 part_flags;

    if (weapon == 0)
        return;
    mount = weapon->mount_joint;
    model = weapon->model;
    if (mount == (void *)0)
        return;
    joint = weapon->archive->models[model];
    if (joint == (void *)0)
        return;
    if (weapon->flags & 4)
        return;
    type = weapon->type;
    if (type <= 0)
        return;
    part_flags = Tea_partsdat[type].flags;
    owner = weapon->owner;
    target = 0;
    target_joint = 0;
    if (owner != 0) {
        if (owner->target_pending != 0) {
            target = &Zoid[owner->target_slot];
            if (target->joint == (void *)0)
                target = 0;
        }
        if (owner->death_started != 0)
            target = 0;
    }
    if (target != 0 && target->joint == (void *)0)
        target = 0;
    if (target != 0) {
        target_joint = target->joint;
        if ((HSD_JObj *)target->camera_joint != 0)
            target_joint = (HSD_JObj *)target->camera_joint;
    }
    aobj = getAnimAobj(joint);
    if (!(weapon->state_flags & 0x10)) {
        HSD_JObjAnimAll(joint);
        weapon->state_flags |= 8;
        if (HSD_AObjGetFlags(aobj) & 0x04000000) {
            weapon->state_flags &= ~8;
            if (weapon->flags & 8)
                weapon->state_flags |= 0x10;
        }
        sMakeMatrix(joint);
    }
    if (part_flags & 0x100)
        sWeaponTargetColli(weapon);
    else
        sWeaponTarget(weapon, target_joint);
    HSD_JObjSetMtxDirty(joint);
    sMakeMatrix(joint);
}
#pragma dont_inline on
#pragma dont_inline off
void sWeaponMove(WeaponState3 *weapon)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { sWeaponMove_vs3(weapon); return; }
#endif
    s32 type;
    HSD_JObj *target_joint;
    HSD_JObj *joint;
    HSD_JObj *mount;
    s32 model;
    ZoidState *target;
    ZoidState *owner;
    s32 j;
    HSD_JObj *a;
    s32 i;
    HSD_JObj *c;
    u32 part_flags;

    if (weapon == 0)
        return;
    mount = weapon->mount_joint;
    model = weapon->model;
    if (mount == (void *)0)
        return;
    joint = weapon->archive->models[model];
    if (joint == (void *)0)
        return;
    if (weapon->flags & 4)
        return;
    type = weapon->type;
    if (type <= 0)
        return;
    owner = weapon->owner;
    part_flags = Tea_partsdat[type].flags;
    target = 0;
    target_joint = 0;
    if (owner != 0) {
        if (owner->target_pending != 0) {
            target = &Zoid[owner->target_slot];
            if (target->joint == (void *)0)
                target = 0;
        }
        if (owner->death_started != 0)
            target = 0;
    }
    if (target != 0 && target->joint == (void *)0)
        target = 0;
    if (target != 0) {
        target_joint = target->joint;
        if ((HSD_JObj *)target->camera_joint != 0)
            target_joint = (HSD_JObj *)target->camera_joint;
    }
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 4; j++) {
            joint->matrix[i][j] = mount->matrix[i][j];
        }
    }
    sGlobal2Local(joint);
    if (weapon->link_joint != 0 && weapon->link_target != 0) {
        a = weapon->link_joint;
        a ? (void)0 : __assert(lit_689, 952, lit_690);
        a->translation.x = 1.0f;
        if (!(a->flags & 0x02000000))
            HSD_JObjSetMtxDirty(a);
        for (i = 0; i < 3; i++) {
            for (j = 0; j < 4; j++) {
                weapon->link_joint->matrix[i][j] = weapon->link_target->matrix[i][j];
            }
        }
        sGlobal2Local(weapon->link_joint);
    }
    if (weapon->pre_link_joint != 0 && weapon->pre_link_target != 0) {
        c = weapon->pre_link_joint;
        c ? (void)0 : __assert(lit_689, 952, lit_690);
        c->translation.x = 1.0f;
        if (!(c->flags & 0x02000000))
            HSD_JObjSetMtxDirty(c);
        for (i = 0; i < 3; i++) {
            for (j = 0; j < 4; j++) {
                weapon->pre_link_joint->matrix[i][j] = weapon->pre_link_target->matrix[i][j];
            }
        }
        sGlobal2Local(weapon->pre_link_joint);
    }
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 4; j++) {
            joint->matrix[i][j] = mount->matrix[i][j];
        }
    }
    if (part_flags & 0x100)
        sWeaponTargetColli(weapon);
    else
        sWeaponTarget(weapon, target_joint);
    sWeaponSight(weapon);
    sWeaponTrace(weapon);
    HSD_JObjSetMtxDirty(joint);
    sMakeMatrix(joint);
    sWeaponFire(weapon);
    for (i = 0; i < 12; i++) {
        if (weapon->inverses[i].joint != 0)
            PSMTXInverse(weapon->inverses[i].joint->matrix, weapon->inverses[i].inverse);
    }
}
#pragma dont_inline on
void sWeaponAnimAll(void)
{
    WeaponState3 *weapon;
    s32 index;

    for (index = 0; index < 100; index++) {
        weapon = &sWeapon[index];
        if (weapon->active != 0) {
            sWeaponAnim(weapon);
        }
    }
}
void sWeaponMoveAll(void)
{
    WeaponState3 *weapon;
    s32 index;

    for (index = 0; index < 100; index++) {
        weapon = &sWeapon[index];
        if (weapon->active != 0) {
            sWeaponMove(weapon);
        }
    }
}
void sWeaponLoopOFF(s32 index)
{
    WeaponState3 *weapon;

    if (index >= 0 && index < 100) {
        weapon = &sWeapon[index];
        if (weapon->active != 0) {
            weapon->flags |= 8;
        }
    }
}
void sWeaponLoopON(s32 index)
{
    WeaponState3 *weapon;

    if (index >= 0 && index < 100) {
        weapon = &sWeapon[index];
        if (weapon->active != 0) {
            weapon->flags &= ~8;
        }
    }
}
void sWeaponStopOFF(s32 index)
{
    WeaponState3 *weapon;

    if (index >= 0 && index < 100) {
        weapon = &sWeapon[index];
        if (weapon->active != 0) {
            weapon->state_flags &= ~0x10;
        }
    }
}
s32 sWeaponStopF(s32 index)
{
    WeaponState3 *weapon;

    if (index < 0) {
        return 1;
    }
    if (index >= 100) {
        return 1;
    }
    weapon = &sWeapon[index];
    if (weapon->active == 0) {
        return 1;
    }
    return weapon->state_flags & 0x10;
}
#ifdef ZOIDS_PORT64
void sWeaponPosePortrait(ZoidState *zoid)
{
    for (WeaponState3 &weapon : sWeapon) {
        if (!weapon.active || weapon.owner != zoid || !weapon.mount_joint || !weapon.archive)
            continue;
        HSD_JObj *joint = weapon.archive->models[weapon.model];
        if (!joint)
            continue;
        sWeaponAnim(&weapon);
        PSMTXCopy(weapon.mount_joint->matrix, joint->matrix);
        sGlobal2Local(joint);
        HSD_JObjSetMtxDirty(joint);
        sMakeMatrix(joint);

        HSD_JObj *links[2] = {weapon.link_joint, weapon.pre_link_joint};
        HSD_JObj *targets[2] = {weapon.link_target, weapon.pre_link_target};
        for (int i = 0; i < 2; ++i) {
            if (!links[i] || !targets[i])
                continue;
            PSMTXCopy(targets[i]->matrix, links[i]->matrix);
            sGlobal2Local(links[i]);
            HSD_JObjSetMtxDirty(links[i]);
        }
        sMakeMatrix(joint);
    }
}

void sWeaponDispZoid(struct ZoidState *zoid)
{
    if (!zoid || !PORT_IS_VS3)
        return;
    for (s32 i = 0; i < 28; ++i) {
        s32 index = zoid->weapon_slots[i].weapon;
        if (index >= 0 && index < 100 && sWeapon[index].active != 0)
            sWeaponDisp(&sWeapon[index]);
    }
}
#endif
s32 sWeaponGetAnim(s32 index)
{
    WeaponState3 *weapon;

    if (index < 0) {
        return -1;
    }
    if (index >= 100) {
        return -1;
    }
    weapon = &sWeapon[index];
    if (weapon->active == 0) {
        return -1;
    }
    return weapon->animation;
}
s32 sWeaponEndF(s32 index)
{
    WeaponState3 *weapon;

    if (index < 0) {
        return 0;
    }
    if (index >= 100) {
        return 0;
    }
    weapon = &sWeapon[index];
    if (weapon->active == 0) {
        return 0;
    }
    if ((weapon->state_flags & 0x10) != 0) {
        return 1;
    }
    return getEndF(weapon->archive->models[weapon->model]);
}
void sWeaponSetPer00(s32 index, f32 opacity)
{
    WeaponState3 *weapon;

    if (index >= 0 && index < 100) {
        weapon = &sWeapon[index];
        if (weapon->active != 0) {
            stSetFlag(weapon->archive->models[weapon->model], weapon->pose, opacity);
        }
    }
}
void sWeaponSetPer(ZoidState *zoid, f32 opacity)
{
    s32 slot;
    s32 index;

    if (zoid != (void *)0 && zoid->joint != (void *)0) {
        for (slot = 0; slot < 30; slot++) {
            index = zoid->weapon_slots[slot].weapon;
            if (index != -1) {
                sWeaponSetPer00(index, opacity);
            }
        }
    }
}
#undef lit_1574
#define lit_1574 "mtx"
s32 WeaponColor(WeaponState3 *weapon, s32 color, s32 usb)
{
    register ImageDesc3 *desc;
    TObj3 *tobj;
    void *data;
    void *image;
    s32 size;
    HSD_JObj *model;
    char name[256];

    if (color < 0)
        return 0;
    if (weapon == (void *)0)
        return 0;
    if (weapon->archive == (void *)0)
        return 0;
    if (weapon->color == color)
        return 1;
    model = weapon->archive->models[weapon->model];
    if (model == (void *)0) {
        putErr("wpColor : Weapon.jobj not found.");
        return 0;
    }
    tobj = searchTObj(model);
    if (tobj == (void *)0) {
        putErr("zoidColor : tobj not found.");
        return 0;
    }
    desc = tobj->imagedesc;
    if (desc == (void *)0) {
        putErr("wpColor : imagedesc(tobj) not found.");
        return 0;
    }
    size = calc_doltexture_size(desc->format, desc->width, desc->height);
    image = desc->image;
    sprintf(name, "weapon/all_tex/%s_%c.tpl", weapon->archive, color + 0x41);
    data = sReadFileU(name, usb);
    if (data != 0 && SetTex2(data, image, size) != 0) {
        weapon->color = color;
        free(data);
        OSReport("tex2\n");
        return 1;
    }
    if (data == (void *)0) {
        putErr("wpColor : file not found.");
        return 0;
    }
    OSReport("tex set. error   wp-tex (%d,%d,[%d])\n", desc->width, desc->height, desc->format);
    if (desc->format != 14) {
        putErr("wpColor : set Tex  error    wp-tex not CMPR");
        OSReport("wp -tex   not CMPR\n");
    }
    free(data);
    return 0;
}
#undef lit_1606
#define lit_1606 "wpColor : Weapon.jobj not found."
#undef lit_1607
#define lit_1607 "zoidColor : tobj not found."
#undef lit_1608
#define lit_1608 "wpColor : imagedesc(tobj) not found."
#undef lit_1609
#define lit_1609 "weapon/all_tex/%s_%c.tpl"
#undef lit_1610
#define lit_1610 "tex2\n"
#undef lit_1611
#define lit_1611 "wpColor : file not found."
#undef lit_1612
#define lit_1612 "tex set. error   wp-tex (%d,%d,[%d])\n"
#undef lit_1613
#define lit_1613 "wpColor : set Tex  error    wp-tex not CMPR"
#undef lit_1614
#define lit_1614 "wp -tex   not CMPR\n"
s32 sWeaponColor(s32 index, s32 a, s32 b)
{
    WeaponState3 *weapon;

    if (index < 0) {
        return 0;
    }
    if (index >= 100) {
        return 0;
    }
    weapon = &sWeapon[index];
    return WeaponColor(weapon, a, b);
}
#pragma readonly_strings off
}
