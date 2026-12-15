#ifdef ZOIDS_PORT64
extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "types.h"
#include "joint.h"
#include "model_archive.h"
#include "../../port/game/net_zoids_visual.h"
#ifdef ZOIDS_PORT64
#include "../../port/src/port_game.h"
#include "../zoid/zoid_vs3.h"
extern void port_garage_portrait_bounds_add_weapon(void *root);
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
extern ZoidState Zoid[];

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
typedef struct BulletData3 {
    u8 pad_00[0xC];
    s16 speed;
    u8 pad_0E[4];
    s16 trace;
    u8 pad_14[0x1E - 0x14];
    s16 fire_effect;
    u8 pad_20[0x4C - 0x20];
} BulletData3;
typedef struct Lsr2 {
    HSD_JObj *source;
    f32 start[3][4];
    f32 end[3][4];
    void *archive;
} Lsr2;
typedef struct Lsr1_3 {
    f32 start[3][4];
    f32 end[3][4];
    HSD_JObj *joint;
    HSD_JObj *start_joint;
    HSD_JObj *end_joint;
} Lsr1_3;

typedef struct Missile2 {
    u8 pad_00[0x20];
    HSD_JObj *joint;
    u8 pad_20[0xD4];
    s32 purge_timer;
    s32 hit;
    u8 pad_E4[0xD4];
} Missile2;

extern WeaponState3 sWeapon[100];
extern Missile2 missileStart[200];
extern s32 vsyncN;
extern Lsr2 sLsr[11];
extern Lsr1_3 sLsr1[400];
extern PartData3 Tea_partsdat[];
extern BulletData3 Tea_bulletdat[];
extern void __assert(const char *file, s32 line, const char *expr);
extern void HSD_JObjSetMtxDirtySub(HSD_JObj *joint);
extern void sGlobal2Local(HSD_JObj *joint);
extern void sMakeMatrix(HSD_JObj *joint);
extern void PSMTXInverse(f32 src[3][4], f32 inv[3][4]);
extern void PSMTXCopy(f32 src[3][4], f32 dst[3][4]);
extern s32 sprintf(char *buffer, const char *format, ...);
extern void OSReport(const char *format, ...);
extern HSD_JObj *searchArcJoint2(ModelArchive *archive, s32 model, char *name);
extern HSD_JObj *makeJobj(void);
extern void stCopyObj(HSD_JObj *source, void *pose);
extern void stCopyMatMobj(HSD_JObj *source, void *pose);
extern void HSD_JObjAnimAll(HSD_JObj *joint);
extern s32 getEndF(HSD_JObj *joint);
extern void sLsr1Set(Lsr2 *lsr);
extern void sLsr1Purge(Lsr1_3 *beam);
extern void sEffectSet(s32 type, s32 mode, f32 *position, HSD_JObj *source, ZoidState *zoid);
extern void *getAnimAobj(HSD_JObj *joint);
extern u32 HSD_AObjGetFlags(void *aobj);
extern void HSD_JObjDispAll(HSD_JObj *joint, void *matrix, u32 passes, u32 flags);
extern s32 grdObjAliveN(s32 index);
extern s32 grdObjGetMax(void);
extern s32 grdObjGetGrp(s32 index);
extern HSD_JObj *grdObjGetJObj(s32 index);
extern s32 sCameraPt2d(void *camera, Vec3 *position, s32 *screen_point);
extern s32 sCameraJobjPt2d(void *camera, HSD_JObj *joint, s32 *screen_point);
extern void sMissileFire(ZoidState *owner, ZoidState *target_zoid, void *target_missile, s32 lock, f32 matrix[3][4], s32 bullet, s32 extra_damage);
#pragma dont_inline off
static inline s32 HSD_JObjMtxIsDirty(HSD_JObj *jobj)
{
    jobj ? (void)0 : __assert("jobj.h", 605, "jobj");
    return !(jobj->flags & 0x800000) && (jobj->flags & 0x40);
}
#define HSD_JObjSetMtxDirty(jobj) \
    do { \
        if ((jobj) != 0 && !HSD_JObjMtxIsDirty(jobj)) \
            HSD_JObjSetMtxDirtySub(jobj); \
    } while (0)
#pragma dont_inline on

void sWeaponPurge(s32 weapon);
s32 sWeaponGetBullet(s32 weapon);
s32 sWeaponSetN(ModelArchive *archive, s32 type, s32 model, ZoidState *zoid, s32 slot, s32 ammo);
void sWeaponTarget(WeaponState3 *weapon, HSD_JObj *target);
void sWeaponTargetColli(WeaponState3 *weapon);
void sWeaponSight(WeaponState3 *weapon);
void sWeaponTrace(WeaponState3 *weapon);
void sWeaponFire(WeaponState3 *weapon);
void sWeaponSetAnim(s32 weapon, s32 animation);
s32 sWpSearchSight1z(WeaponState3 *weapon, ZoidState *zoid, ZoidState *target);
s32 sWpSearchSight1g(WeaponState3 *weapon, ZoidState *zoid, s32 index);

#define lit_689 "jobj.h"
#undef lit_690
#define lit_690 "jobj"

#pragma dont_inline off
static inline f32 HSD_JObjGetScaleX(HSD_JObj *jobj)
{
    f32 scale;

    jobj ? (void)0 : __assert(lit_689, 899, lit_690);
    scale = jobj->scale.x;
    return scale;
}

#pragma dont_inline off
static inline void HSD_JObjCopyMtx(HSD_JObj *jobj, f32 mtx[3][4])
{
    jobj ? (void)0 : __assert(lit_689, 1173, lit_690);
    mtx ? (void)0 : __assert(lit_689, 1174, "mtx");
    PSMTXCopy(mtx, jobj->matrix);
    jobj->flags |= 0x03800000;
    HSD_JObjSetMtxDirty(jobj);
}

#pragma dont_inline on

#include "s_weapon_vs3_internal.h"

typedef struct LsrEffectDat {
    char name[8];
    s16 kind, trace_rate;
    u8 rest[14];
} LsrEffectDat;
extern LsrEffectDat Tea_effectdat[];
static s32 lsr_vs3_lifetime[11];

#ifdef ZOIDS_PORT64
// VS3: unsure: the separately owned counter helper must use this table
// rather than the BL-layout link_joint; it currently reads link_joint.
HSD_JObj *sWeaponCounterJoints_vs3[100];
s32 sWeaponSetN_vs3(ModelArchive *archive, s32 type, s32 model, ZoidState *zoid, s32 slot, s32 ammo)
{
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
    sWeaponCounterJoints_vs3[index] = searchArcJoint2(weapon->archive, model, "counter_joint");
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
#endif

#ifdef ZOIDS_PORT64
extern "C++" void sWeaponSetCounter_vs3(s32 index);
s32 sWeaponGetMountBullet_vs3(ZoidState *zoid, s32 index)
{
    if (!zoid || !zoid->joint || index == -1)
        return 0;
    WeaponMount *mount = &zoid->weapon_mounts[index];
    if (!mount->active)
        return 0;
    s32 total = 0, found = 0;
    for (s32 i = 0; i < 4; ++i) {
        WeaponMountEntry *entry = &mount->entries[i];
        if (!entry->active)
            continue;
        if (entry->slot == -1) {
            entry->active = 0;
            continue;
        }
        s32 weapon = zoid->weapon_slots[entry->slot].weapon;
        if (weapon == -1) {
            entry->active = 0;
            entry->slot = -1;
        } else {
            ++found;
            total += sWeaponGetBullet(weapon);
            sWeaponSetCounter_vs3(weapon);
        }
    }
    if (!found)
        mount->active = 0;
    return total;
}
#endif

#ifdef ZOIDS_PORT64
void sWeaponFire_vs3(WeaponState3 *weapon)
{
    if (!weapon || !weapon->active || weapon->type <= 0)
        return;
    s32 bullets[2] = { Tea_partsdat[weapon->type].bullets[0],
                       Tea_partsdat[weapon->type].bullets[1] };
    if (bullets[0] <= 0)
        return;
    if (bullets[1] <= 0)
        bullets[1] = bullets[0];
    if (!weapon->archive->models[weapon->model] || (weapon->flags & 4) ||
        (weapon->state_flags & 0x10))
        return;
    if (weapon->owner->death_started) {
        weapon->flags |= 8;
        return;
    }
    s32 damage = Tea_partsdat[weapon->type].power + weapon->owner->bullet_power_bonus;
    for (s32 i = 0; i < 12; ++i) {
        HSD_JObj *joint = weapon->barrels[i];
        if (!joint || HSD_JObjGetScaleX(joint) < 1.0 || !weapon->ammo)
            continue;
        --weapon->ammo;
#ifdef PORT_GAME_API
        log_mod_weapon_fire(weapon);
#endif
        s32 bullet = bullets[i & 1];
        if (Tea_bulletdat[bullet].fire_effect > 0)
            sEffectSet(Tea_bulletdat[bullet].fire_effect, 1, 0, joint, 0);
        if (weapon->bullet_kind == 6) {
            sMissileFire(weapon->owner, weapon->markers[0].target, 0, -1,
                         joint->matrix, bullet, damage);
        } else if (weapon->bullet_kind == 1) {
            s32 k;
            WeaponMarker3 *marker = 0;
            for (k = 0; k < 20; ++k) {
                if (++weapon->marker_cursor >= weapon->marker_count)
                    weapon->marker_cursor = 0;
                marker = &weapon->markers[weapon->marker_cursor];
                if (marker->joint)
                    break;
            }
            if (k == 20)
                sMissileFire(weapon->owner, 0, 0, -1, joint->matrix, bullet, damage);
            else
                sMissileFire(weapon->owner, marker->target, marker->source,
                             marker->object_index, joint->matrix, bullet, damage);
        } else {
            ZoidState *owner = weapon->owner;
            s32 object = zoid_vs3(owner)->b_1e87 ? zoid_vs3(owner)->object_index_1e89 : -1;
            sMissileFire(owner, owner->target_pending ? &Zoid[owner->target_slot] : 0,
                         0, object, joint->matrix, bullet, damage);
        }
    }
}
#endif

#ifdef ZOIDS_PORT64
s32 sWeaponGetBarrelParabola_vs3(WeaponState3 *weapon, Vec3 *out, f32 distance)
{
    if (weapon && weapon->active && distance == 0.0f)
        distance = (f32)Tea_partsdat[weapon->type].range;
    return sWeaponGetBarrelParabola_impl(weapon, out, distance);
}
#endif

#ifdef ZOIDS_PORT64
void sWeaponAnim_vs3(WeaponState3 *weapon)
{
    HSD_JObj *joint, *target_joint = 0;
    ZoidState *owner, *target;
    void *aobj;
    u32 part_flags;
    if (!weapon || !weapon->mount_joint) return;
    joint = weapon->archive->models[weapon->model];
    if (!joint || (weapon->flags & 4) || weapon->type <= 0) return;
    part_flags = Tea_partsdat[weapon->type].flags;
    owner = weapon->owner;
    if (owner) {
        if (owner->target_pending) {
            target = &Zoid[owner->target_slot];
            if (target->joint && !owner->death_started)
                target_joint = target->camera_joint ?
                    (HSD_JObj *)target->camera_joint : target->joint;
        }
        if (zoid_vs3(owner)->b_1e87)
            target_joint = grdObjGetJObj(zoid_vs3(owner)->object_index_1e89);
    }
    aobj = getAnimAobj(joint);
    if (!(weapon->state_flags & 0x10)) {
        HSD_JObjAnimAll(joint);
        weapon->state_flags |= 8;
        if (HSD_AObjGetFlags(aobj) & 0x04000000) {
            weapon->state_flags &= ~8;
            if (weapon->flags & 8) weapon->state_flags |= 0x10;
        }
        sMakeMatrix(joint);
    }
    if (part_flags & 0x100) sWeaponTargetColli(weapon);
    else sWeaponTarget(weapon, target_joint);
    HSD_JObjSetMtxDirty(joint);
    sMakeMatrix(joint);
}
#endif

#ifdef ZOIDS_PORT64
extern "C++" void sWeaponSightCom_vs3(WeaponState3 *weapon);
extern float sqrtf(float);
extern s32 sWeaponGetBarrel(WeaponState3 *weapon, Vec3 *out, f32 distance);
extern s32 sWeaponGetBarrelParabola(WeaponState3 *weapon, Vec3 *out, f32 distance);
static void weapon_follow_mount(WeaponState3 *weapon, HSD_JObj *joint)
{
    PSMTXCopy(weapon->mount_joint->matrix, joint->matrix);
    sGlobal2Local(joint);
    HSD_JObjSetMtxDirty(joint);
    HSD_JObj *links[2] = { weapon->link_joint, weapon->pre_link_joint };
    HSD_JObj *targets[2] = { weapon->link_target, weapon->pre_link_target };
    for (s32 i = 0; i < 2; ++i) {
        if (!links[i] || !targets[i])
            continue;
        links[i]->translation.x = 1.0f;
        if (!(links[i]->flags & 0x02000000))
            HSD_JObjSetMtxDirty(links[i]);
        PSMTXCopy(targets[i]->matrix, links[i]->matrix);
        sGlobal2Local(links[i]);
        HSD_JObjSetMtxDirty(links[i]);
    }
    PSMTXCopy(weapon->mount_joint->matrix, joint->matrix);
}

static HSD_JObj *replica_weapon_model(const WeaponState3 &weapon)
{
    if (!weapon.active || !weapon.mount_joint || !weapon.archive ||
        (weapon.flags & 4) || weapon.type <= 0 ||
        weapon.model < 0 || weapon.model >= weapon.archive->model_count)
        return 0;
    return weapon.archive->models[weapon.model];
}

void zb_present_weapon_mounts(void)
{
    for (auto &weapon : sWeapon) {
        HSD_JObj *joint = replica_weapon_model(weapon);
        if (!joint) continue;
        weapon_follow_mount(&weapon, joint);
        sMakeMatrix(joint);
    }
}

static float weapon_distance_sq(const HSD_JObj *a, const HSD_JObj *b)
{
    float d = 0;
    for (int k = 0; k < 3; ++k) {
        const float delta = a->matrix[k][3] - b->matrix[k][3];
        d += delta * delta;
    }
    return d;
}

int zb_weapon_distances(int slot, float *body_to_model, float *mount_to_model)
{
    const ZoidState &z = Zoid[slot];
    int count = 0;
    float body = 0, mount = 0;
    for (const auto &weapon : sWeapon) {
        if (weapon.owner != &z || !z.joint) continue;
        HSD_JObj *model = replica_weapon_model(weapon);
        if (!model) continue;
        ++count;
        const float b = weapon_distance_sq(z.joint, model);
        const float m = weapon_distance_sq(weapon.mount_joint, model);
        if (!(b <= body)) body = b;
        if (!(m <= mount)) mount = m;
    }
    *body_to_model = sqrtf(body);
    *mount_to_model = sqrtf(mount);
    return count;
}

bool zb_manual_reticle(int slot, int mount)
{
    if (slot < 0 || slot >= 16 || mount < 0 || mount >= 20) return false;
    const auto &z = Zoid[slot];
    if (!z.weapon_mounts[mount].active) return false;
    for (const auto &entry : z.weapon_mounts[mount].entries) {
        if (!entry.active || entry.slot < 0 || entry.slot >= 30) continue;
        const int pool = z.weapon_slots[entry.slot].weapon;
        if (pool < 0 || pool >= 100) continue;
        const auto &w = sWeapon[pool];
        if (w.active && w.owner == &z &&
            (w.bullet_kind == 0 || w.bullet_kind == 2 || w.bullet_kind == 6))
            return true;
    }
    return false;
}

void zb_capture_weapon_hud(int slot, ZbHud *out)
{
    const ZoidState &z = Zoid[slot];
    const int selected = out->selected;
    if (selected < 0 || selected >= 20 || !z.weapon_mounts[selected].active) return;
    for (int mount = 0; mount < 20; ++mount) {
        if (!z.weapon_mounts[mount].active) continue;
        int total = 0, valid = 0;
        for (const auto &entry : z.weapon_mounts[mount].entries) {
            if (!entry.active || entry.slot < 0 || entry.slot >= 30) continue;
            const int pool = z.weapon_slots[entry.slot].weapon;
            if (pool < 0 || pool >= 100) continue;
            WeaponState3 &weapon = sWeapon[pool];
            if (!weapon.active || weapon.owner != &z ||
                weapon.ammo < -1 || weapon.ammo > 9999) continue;
            if (weapon.ammo == -1) { total = -1; valid = 1; break; }
            total += weapon.ammo;
            valid = 1;
        }
        if (valid) out->mount_ammo[mount] = total;
    }
    const int total = out->mount_ammo[selected];
    out->ammo = total < 0 ? 0 : total > 999 ? 999 : total;
    for (const auto &entry : z.weapon_mounts[selected].entries) {
        if (!entry.active || entry.slot < 0 || entry.slot >= 30) continue;
        const int pool = z.weapon_slots[entry.slot].weapon;
        if (pool < 0 || pool >= 100) continue;
        WeaponState3 &weapon = sWeapon[pool];
        if (!weapon.active || weapon.owner != &z) continue;
        if (selected != out->engaged || z.death_started) continue;
        if (weapon.bullet_kind != 1) {
            /* Same screen-space tolerance as the VS III straight/parabola
               HUD. Evaluate it on the host using the P2 camera and barrels;
               these barrel queries are read-only. */
            if (!z.camera || out->target < 0 || out->target >= 16) continue;
            HSD_JObj *model = replica_weapon_model(weapon);
            HSD_JObj *target = (HSD_JObj *)Zoid[out->target].camera_joint;
            if (!model || !target) continue;
            float distance = z.distances[out->target];
            Vec3 aim = {};
            int have_aim = 0;
            if (weapon.bullet_kind == 2) {
                float x = target->matrix[0][3] - model->matrix[0][3];
                float dz = target->matrix[2][3] - model->matrix[2][3];
                distance = sqrtf(x * x + dz * dz);
                have_aim = sWeaponGetBarrelParabola(&weapon, &aim, distance);
            } else if ((weapon.bullet_kind == 0 || weapon.bullet_kind == 6) &&
                       distance <= weapon.range) {
                have_aim = sWeaponGetBarrel(&weapon, &aim, distance);
            }
            float xyz[] = { target->matrix[0][3], target->matrix[1][3], target->matrix[2][3] };
            const float barrel[] = { aim.x, aim.y, aim.z };
            if (have_aim && zb_camera_lock_match(z.camera, barrel, xyz)) {
                out->locked |= 1u << out->target;
                ++out->lock_count;
            }
            continue;
        }
        for (int j = 0; j < weapon.marker_count && j < 20; ++j) {
            const WeaponMarker3 &marker = weapon.markers[j];
            if (!marker.locked || !marker.joint || !marker.target) continue;
            for (int i = 0; i < 16; ++i) {
                const ZoidState &target = Zoid[i];
                if (marker.target != &target || i == slot || !target.joint ||
                    target.death_started || target.stel_state == 2 ||
                    z.distances[i] > weapon.range) continue;
                out->locked |= 1u << i;
                ++out->lock_count;
                break;
            }
        }
    }
}

void sWeaponMove_vs3(WeaponState3 *weapon)
{
    if (!weapon || !weapon->mount_joint)
        return;
    HSD_JObj *joint = weapon->archive->models[weapon->model];
    if (!joint || (weapon->flags & 4) || weapon->type <= 0)
        return;
    HSD_JObj *target_joint = 0;
    ZoidState *owner = weapon->owner;
    if (owner && owner->target_pending && !owner->death_started) {
        ZoidState *target = &Zoid[owner->target_slot];
        if (target->joint)
            target_joint = target->camera_joint ? (HSD_JObj *)target->camera_joint : target->joint;
    }
    weapon_follow_mount(weapon, joint);
    if (Tea_partsdat[weapon->type].flags & 0x100)
        sWeaponTargetColli(weapon);
    else
        sWeaponTarget(weapon, target_joint);
    sWeaponSight(weapon);
    sWeaponSightCom_vs3(weapon);
    sWeaponTrace(weapon);
    HSD_JObjSetMtxDirty(joint);
    sMakeMatrix(joint);
    sWeaponFire(weapon);
    for (s32 i = 0; i < 12; ++i)
        if (weapon->inverses[i].joint)
            PSMTXInverse(weapon->inverses[i].joint->matrix, weapon->inverses[i].inverse);
}
#endif

#ifdef ZOIDS_PORT64
void sWeaponDisp_vs3(WeaponState3 *weapon)
{
    if (weapon && !(weapon->flags & 1)) {
        HSD_JObj *joint = weapon->archive->models[weapon->model];
        if (joint) {
            port_garage_portrait_bounds_add_weapon(joint);
            HSD_JObjDispAll(joint, 0, 1, 0);
            HSD_JObjDispAll(joint, 0, 2, 0);
            HSD_JObjDispAll(joint, 0, 4, 0);
        }
    }
}
#endif

#ifdef ZOIDS_PORT64
void sWeaponSearchSightCam_vs3(WeaponState3 *weapon, ZoidState *zoid)
{
    s32 pt[2];
    for (s32 i = 0; i < 20; ++i) {
        WeaponMarker3 *marker = &weapon->markers[i];
        if (!marker->joint)
            continue;
        ZoidState *target = marker->target;
        Missile2 *missile = (Missile2 *)marker->source;
        if (!marker->locked) {
            if (!(vsyncN & 0x3e0))
                marker->joint = 0;
        } else if (target && !target->death_started) {
            if (!(vsyncN & 0x1e0) &&
                (!zoid->camera || !sCameraPt2d(zoid->camera, (Vec3 *)target->position, pt)))
                marker->joint = 0;
        } else if (marker->object_index && grdObjAliveN(marker->object_index)) {
            if (!(vsyncN & 0x1e0) &&
                (!zoid->camera || !sCameraJobjPt2d(zoid->camera,
                    grdObjGetJObj(marker->object_index), pt)))
                marker->joint = 0;
        } else if (!missile || missile->purge_timer) {
            marker->joint = 0;
        }
    }
    s32 index = zoid->target_pending ? zoid->target_slot : 0;
    for (s32 i = 0; i < 16; ++i, ++index) {
        if (index < 0 || index >= 16)
            index = 0;
        ZoidState *target = &Zoid[index];
        if (target != zoid && target->joint && !target->death_started &&
            zoid->slot != target->slot && sWpSearchSight1z(weapon, zoid, target))
            return;
    }
    s32 max = grdObjGetMax();
    index = zoid_vs3(zoid)->b_1e87 ? zoid_vs3(zoid)->object_index_1e89 : 0;
    for (s32 i = 0; i < max; ++i, ++index) {
        if (index >= max)
            index = 0;
        if (sWpSearchSight1g(weapon, zoid, index))
            return;
    }
    // The original's final missile traversal has no observable side effects.
}
#endif

#ifdef ZOIDS_PORT64
void sLsrSet_vs3(HSD_JObj *source, ModelArchive *archive)
{
    s32 i, r, c, type, n;
    if (!source || !archive) return;
    for (i = 0; i < 11; ++i) {
        Lsr2 *lsr = &sLsr[i];
        if (lsr->archive) continue;
        lsr->source = source;
        for (r = 0; r < 3; ++r)
            for (c = 0; c < 4; ++c)
                lsr->start[r][c] = lsr->end[r][c] = source->matrix[r][c];
        lsr->archive = archive;
        /* VS3: unsure: BL's caller omits the effect index. Match the name
           supplied to LoadArc2B; duplicate names cannot be distinguished. */
        for (type = 1; type < 136; ++type) {
            for (n = 0; n < 8; ++n) {
                if (archive->name[n] != Tea_effectdat[type].name[n]) break;
                if (!archive->name[n]) break;
            }
            if (n == 8 || (archive->name[n] == 0 &&
                           Tea_effectdat[type].name[n] == 0)) break;
        }
        lsr_vs3_lifetime[i] = type < 136 ? Tea_effectdat[type].trace_rate : 1;
        return;
    }
}

void zb_detach_beams(HSD_JObj *source)
{
    for (Lsr2 &lsr : sLsr)
        if (lsr.archive && lsr.source == source) lsr = {};
}

void zb_clear_beams(void)
{
    // These entries borrow the archives owned by sEffectEpilogue().
    for (Lsr2 &lsr : sLsr) lsr = {};
    for (Lsr1_3 &beam : sLsr1)
        if (beam.joint) sLsr1Purge(&beam);
}
#endif

#ifdef ZOIDS_PORT64
void sLsrMove_vs3(void)
{
    s32 i, r, c;
    for (i = 0; i < 11; ++i) {
        Lsr2 *lsr = &sLsr[i];
        if (!lsr->archive) continue;
        if (!lsr_vs3_lifetime[i]) {
            lsr->archive = 0;
            continue;
        }
        --lsr_vs3_lifetime[i];
        for (r = 0; r < 3; ++r)
            for (c = 0; c < 4; ++c) {
                lsr->end[r][c] = lsr->start[r][c];
                lsr->start[r][c] = lsr->source->matrix[r][c];
            }
        sLsr1Set(lsr);
    }
    for (i = 0; i < 400; ++i) {
        Lsr1_3 *beam = &sLsr1[i];
        if (!beam->joint) continue;
        HSD_JObjAnimAll(beam->joint);
        if (getEndF(beam->joint))
            sLsr1Purge(beam);
        else {
            HSD_JObjCopyMtx(beam->joint, beam->start);
            HSD_JObjCopyMtx(beam->start_joint, beam->start);
            HSD_JObjCopyMtx(beam->end_joint, beam->end);
        }
    }
}
#endif

}
#endif /* ZOIDS_PORT64 */
