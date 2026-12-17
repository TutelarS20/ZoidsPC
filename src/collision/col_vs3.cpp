#include "col_vs3.h"
#include "port64/zoidstate_offsets.h"
extern "C" {
#include "../zoid/zoid_vs3.h"
#include "game_mode.h"
#include "../../port/src/port_game.h"
#include "../../port/src/net_zoids_campaign.h"
#include "../../port/src/zoids_battle_spec.h"
extern GameSaveRecord IveSave[9];
extern void angLimit(f32 *);
extern f32 sqrtf(f32);
extern f32 sinf(f32);
extern f32 cosf(f32);
extern f32 atan2f(f32, f32);
extern f32 fabsf(f32);
extern void sGlobal2Local(HSD_JObj *);
extern void sMakeMatrix(HSD_JObj *);
extern void HSD_JObjSetMtxDirtySub(HSD_JObj *);
}

// This view matches s_weapon.cpp's host-sized weapon and marker layouts.
struct ColWeaponInverse {
    HSD_JObj *joint;
    f32 inverse[3][4];
    u8 gap[8];
};
struct ColWeaponMarker {
    f32 position[3];
    s32 locked, field_10;
    u8 gap[4];
    ZoidState *target;
    void *source;
    HSD_JObj *joint;
    s32 object_index;
    u8 end[4];
};
struct WeaponState3 {
    s32 active;
    u32 flags, state_flags;
    s32 type;
    ModelArchive *archive;
    s32 model;
    u8 gap[4];
    void *pose;
    HSD_JObj *mount_joint, *link_joint, *link_target, *pre_link_joint, *pre_link_target;
    HSD_JObj *target_joint, *scope_joint;
    ZoidState *owner;
    u8 pad[8];
    HSD_JObj *barrels[12], *trace_joints[13];
    f32 trace_positions[13][3];
    u8 gap2[4];
    ColWeaponInverse inverses[12];
    s32 animation, ammo;
    f32 range, rate;
    s32 color, bullet_kind, marker_count, marker_cursor;
    s16 drain;
    u8 pad2[2], gap3[4];
    ColWeaponMarker markers[20];
};
extern "C" WeaponState3 sWeapon[100];
extern "C" s32 sWeaponGetBullet(s32);
extern "C" s32 sWeaponGetBarrel(WeaponState3 *, Vec3 *, f32);
extern "C" s32 sWeaponGetBarrelParabola(WeaponState3 *, Vec3 *, f32);

void sWeaponSetCounter_vs3(s32 index)
{
    if (index < 0 || index >= 100 || !sWeapon[index].active) return;
    HSD_JObj *joint = sWeapon[index].link_joint;
    if (!joint) return;
    joint->translation.x = (f32)sWeaponGetBullet(index);
    if (!(joint->flags & 0x02000000) &&
        ((joint->flags & 0x800000) || !(joint->flags & 0x40)))
        HSD_JObjSetMtxDirtySub(joint);
}

void sWeaponSightCom_vs3(WeaponState3 *weapon)
{
    if (!weapon || !weapon->active || weapon->bullet_kind == 1 || !weapon->owner)
        return;
    u8 *owner = (u8 *)weapon->owner;
    if (*(void **)(owner + P64SZ(0x2c, 0x30))) return;
    // VS3: unsure: weapon+0x40 is a VS III-only target pointer; the BL
    // weapon layout has no such member, so use the owner's selected target.
    ZoidState *target = 0;
    if (owner[ZS_1D88 + 2] && owner[ZS_1D88 + 3] < 16)
        target = (ZoidState *)((u8 *)&Zoid[0] + owner[ZS_1D88 + 3] * 0x2230);
    u8 *t = (u8 *)target;
    if (t && (!*(HSD_JObj **)(t + ZS_0040) ||
              *(s32 *)(t + ZS_1DC0 - 8) == 2 ||
              *(s32 *)(t + ZS_1D50 + 0x20)))
        target = 0;
    HSD_JObj *aim = target ? *(HSD_JObj **)(t + P64SZ(0x19c4, 0x1be0)) : 0;
    Vec3 barrel;
    bool valid = target && aim;
    if (valid) {
        f32 distance = ((f32 *)(owner + ZS_1DE8 + 0x44))[t[ZS_1D88]];
        valid = weapon->bullet_kind == 0
            ? sWeaponGetBarrel(weapon, &barrel, distance) != 0
            : sWeaponGetBarrelParabola(weapon, &barrel, distance) != 0;
    }
    if (valid) {
        HSD_JObj *root = *(HSD_JObj **)(owner + ZS_0040);
        if (!root) valid = false;
        else {
            f32 x = aim->matrix[0][3] - root->matrix[0][3];
            f32 y = aim->matrix[1][3] - root->matrix[1][3];
            f32 z = aim->matrix[2][3] - root->matrix[2][3];
            if (sqrtf(x*x + y*y + z*z) > weapon->range) valid = false;
        }
        f32 x = aim->matrix[0][3] - barrel.x;
        f32 y = aim->matrix[1][3] - barrel.y;
        f32 z = aim->matrix[2][3] - barrel.z;
        if (sqrtf(x*x + y*y + z*z) > 2.0f) valid = false;
    }
    for (int i = 0; i < 20; ++i) {
        ColWeaponMarker *marker = &weapon->markers[i];
        marker->target = valid ? target : 0;
        marker->joint = valid ? aim : 0;
        if (!valid) {
            marker->source = 0;
            marker->object_index = -1;
        }
    }
}

extern "C" void zdGetDeadPoly_vs3(void *zoid, f32 *position)
{
    u8 *z = (u8 *)zoid;
    GroundMask mask = {{8, 0, 0, 0}};
    u16 polygon = GROUND_POLYGON_NONE;
    f32 height = sColPosAndY((Vec3 *)(z + ZS_1B50 + 0x18), &polygon, &mask);
    if (polygon != GROUND_POLYGON_NONE && position[1] <= height &&
        (grdcMat[grdcPolygon[polygon].material].bits[0] & 8)) {
        *(s32 *)(z + ZS_0148 + 4) = 0;
        Vec3 *velocity = (Vec3 *)(z + ZS_1B50 + 0xe8);
        velocity->x = 0.0f;
        velocity->y = 3.0f;
        velocity->z = 0.0f;
    }
}

void zdGrBallMovePoly_vs3(ZoidState *zoid, u16 polygon, Vec3 *movement, s32 *count, s32 mode)
{
    if (!zoid || polygon == GROUND_POLYGON_NONE) return;
    u8 *z = (u8 *)zoid;
    HSD_JObj *root = *(HSD_JObj **)(z + ZS_0040);
    if (!root || !*(void **)(z + ZS_1F3C - sizeof(void *))) return;
    f32 radius = zoid_vs3(zoid)->flight_mode_170 ? 5.0f : 2.0f;
    Vec3 start = *(Vec3 *)(z + ZS_1B50 + 0x18);
    if (!mode && root->child) {
        start.x = root->child->matrix[0][3];
        start.y = root->child->matrix[1][3];
        start.z = root->child->matrix[2][3];
    }
    HSD_JObj *look = *(HSD_JObj **)(z + P64SZ(0x19e8, 0x1c08));
    if (look) start.y = look->matrix[1][3];
    f32 heading = *(f32 *)(z + ZS_1B50 + 0x70);
    Vec3 direction = {radius * sinf(heading), 0.0f, radius * cosf(heading)};
    Vec3 end = {start.x - direction.x, start.y - direction.y, start.z - direction.z};
    start.x = (f32)(start.x + 0.5 * direction.x);
    start.z = (f32)(start.z + 0.5 * direction.z);
    // VS III raises the rear endpoint, not the forward start of the probe.
    end.y = (f32)(end.y + 0.7);
    GroundMask mask = {{0x1f, 0, 0, 0}};
    GroundPolygon *poly = &grdcPolygon[polygon];
    if (sColPt00(&start, &end, poly, &mask) != 10000.0f) {
        Vec3 *normal = &grdcNormal[poly->normal_index];
        movement->x += 0.2f * normal->x;
        movement->y += 0.1f * normal->y;
        movement->z += 0.2f * normal->z;
        zoid_vs3(zoid)->ground_flags_1eac |= 1;
        ++*count;
    }
}

u16 *zdColPosTBL_vs3(HSD_JObj *joint)
{
    if (!joint) return 0;
    Vec3 point = {joint->matrix[0][3], joint->matrix[1][3], joint->matrix[2][3]};
    return sColPosTBL(&point);
}

struct HSD_LObj;
extern "C" u8 sEffect[];
extern "C" {
unsigned int sEffectProjectileColors_vs3[100] = {};
}
// VS3: unsure: effect+0x424 has no counterpart in BL's Effect. Effect
// creation/purge must maintain this side table for VS III lights.
HSD_LObj *sEffectLights_vs3[100] = {};

void sEffectLight_vs3(void)
{
    for (int i = 0; i < 100; ++i) {
        HSD_JObj *root = *(HSD_JObj **)(sEffect + i * P64SZ(0x3e0, 0x4d0));
        if (root && sEffectLights_vs3[i])
            port_game_add_projectile_light(sEffectLights_vs3[i], 0, sEffectProjectileColors_vs3[i]);
    }
}

extern "C" HSD_JObj *grdObjGetJObj(s32 index);
extern "C" void sHitOn(Missile3 *missile);
extern "C" u8 *mgP;

s32 hitCalcEasy_vs3(ZoidState *zoid, s32 damage)
{
    if (!zoid || (GameMode.game_type != 1 && GameMode.game_type != 4)) return damage;
    int difficulty = IveSave[0].system_flags[ZOIDS_BATTLE_DIFFICULTY_FLAG] != 0;
    if (GameMode.game_type == 1) difficulty = zoids_battle_difficulty(difficulty);
    const bool friendly = *((u8 *)&Zoid[0] + ZS_1D88 + 1) == *((u8 *)zoid + ZS_1D88 + 1);
    return zoids_battle_native_damage(difficulty, friendly, damage);
}

f32 sColPtN_vs3(Vec3 *start, Vec3 *end, GroundMask *mask, u16 *polygon)
{
    u16 *first = sColPosTBL(start);
    u16 *last = sColPosTBL(end);
    GroundMask copy = *mask;
    f32 result = sColPt01n_vs3(start, end, first, &copy, polygon);
    if (result == GROUND_NO_HIT && first != last) {
        copy = *mask;
        result = sColPt01n_vs3(start, end, last, &copy, polygon);
    }
    return result;
}

extern "C" f32 sColPt01n_vs3(Vec3 *start, Vec3 *end, u16 *indices, GroundMask *mask, u16 *polygon)
{
    if (polygon) *polygon = GROUND_POLYGON_NONE;
    if (indices) {
        for (; *indices != GROUND_POLYGON_NONE; ++indices) {
            GroundMask copy = *mask;
            f32 result = sColPt00(start, end, &grdcPolygon[*indices], &copy);
            if (result != GROUND_NO_HIT) {
                if (polygon) *polygon = *indices;
                return result;
            }
        }
    }
    return GROUND_NO_HIT;
}

extern "C" void sColPosGetXZ_vs3(s32 *column, s32 *row, f32 x, f32 z)
{
    s32 cx = x < grdcStartX ? 0 : x > grdcEndX ? grdcDivX - 1 :
        (s32)((x - grdcStartX) / grdcDiffX);
    s32 cz = z < grdcStartZ ? 0 : z > grdcEndZ ? grdcDivZ - 1 :
        (s32)((z - grdcStartZ) / grdcDiffZ);
    if (cx >= grdcDivX) cx = grdcDivX - 1;
    if (cz >= grdcDivZ) cz = grdcDivZ - 1;
    if (column) *column = cx;
    if (row) *row = cz;
}

f32 sColPosLessAndY_vs3(Vec3 *point, u16 *polygon, GroundMask *mask, f32 maximum)
{
    u16 selected = GROUND_POLYGON_NONE;
    f32 height = point->y, distance = 0.0f;
    u16 *indices = sColPosTBL(point);
    if (polygon) *polygon = GROUND_POLYGON_NONE;
    if (indices) for (; *indices != GROUND_POLYGON_NONE; ++indices) {
        GroundPolygon *p = &grdcPolygon[*indices];
        GroundMask *m = &grdcMat[p->material];
        if (!sColPosPolygonON(point, *indices) || grdcNormal[p->normal_index].y < 0.0f ||
            !((m->bits[0] & mask->bits[0]) || (m->bits[1] & mask->bits[1]) ||
              (m->bits[2] & mask->bits[2]))) continue;
        f32 y = sColGetPolyY(*indices, point);
        f32 d = fabsf(y - point->y);
        if (y <= maximum && (selected == GROUND_POLYGON_NONE || d < distance)) {
            selected = *indices;
            height = y;
            distance = d;
        }
    }
    if (polygon) *polygon = selected;
    return height;
}

f32 sAngPoint3dR_vs3(Vec3 *a, Vec3 *b)
{
    f32 lengths = sqrtf(a->x*a->x + a->y*a->y + a->z*a->z) *
                  sqrtf(b->x*b->x + b->y*b->y + b->z*b->z);
    return lengths == 0.0f ? 0.0f : sAngPoint3dRb_vs3(a, b) / lengths;
}

f32 sAngPoint3dRb_vs3(Vec3 *a, Vec3 *b)
{
    return a->z*b->z + a->x*b->x + a->y*b->y;
}

f32 sLenPoint3dR2_vs3(Vec3 *point)
{
    return sqrtf(point->x*point->x + point->z*point->z);
}

f32 sRotLinear_vs3(f32 target, f32 current, f32 amount)
{
    f32 delta = target - current;
    angLimit(&delta);
    f32 result = delta * amount + current;
    angLimit(&result);
    return result;
}

void sSetRxRzFt_vs3(ZoidState *zoid, FootJoint *front, FootJoint *back, f32 *rx, f32 *rz)
{
    if (!front->joint || !back->joint) return;
    f32 angle = atan2f(*(f32 *)((u8 *)zoid + ZS_1B50 + 0x1c) -
                           (front->ground + back->ground) * 0.5f,
                       (front->joint->translation.z + back->joint->translation.z) * 0.5f);
    *rx = (f32)(0.25 * (angle - *rx) + *rx);
    angle = atan2f(front->ground - back->ground,
                   front->joint->translation.x - back->joint->translation.x);
    *rz = (f32)(0.25 * (angle - *rz) + *rz);
}

void ik3dF_vs3(ZoidState *zoid, FootJoint *foot)
{
    if (!zoid || !foot || !foot->joint || !foot->no_contact_frames) return;
    HSD_JObj *joint = foot->joint;
    joint->matrix[1][3] = foot->offset + foot->ground;
    sGlobal2Local(joint);
    if ((joint->flags & 0x800000) || !(joint->flags & 0x40))
        HSD_JObjSetMtxDirtySub(joint);
    sMakeMatrix(joint);
    if ((f32)((joint->matrix[1][3] - foot->offset) - 0.1) <= foot->ground)
        foot->flags |= 3;
}

// The shared zoid3.h view has a different stride from the live zoid array.
static u8 *col_zoid(s32 index)
{
    return (u8 *)&Zoid[0] + index * 0x2230;
}

s32 searchZoid1_vs3(ZoidState *zoid, s32 index)
{
    if (!zoid || index < 0 || index >= 16) return 0;
    u8 *self = (u8 *)zoid;
    u8 *other = col_zoid(index);
    if (!*(HSD_JObj **)(other + ZS_0040) ||
        self[ZS_1D88 + 1] == other[ZS_1D88 + 1] ||
        *(s32 *)(other + ZS_1D50 + 0x20) ||
        *(s32 *)(other + ZS_1DC0 - 8) == 2)
        return 0;
    // The live distance array is followed by contact and attack-in-range
    // bytes, then target_visibility (VS III offset 0x1fa8).
    return self[ZS_1DE8 + 4 + 0x60 + index] &&
        ((f32 *)(self + ZS_1DE8 + 4))[index] <= *(f32 *)(self + ZS_1DE0);
}

void chkTargetZoid_vs3(ZoidState *zoid)
{
    if (!zoid) return;
    u8 *self = (u8 *)zoid;
    if (!*(HSD_JObj **)(self + ZS_0040)) return;
    ZoidAIState *ai = *(ZoidAIState **)(self + ZS_1F3C);
    if (!ai) return;
    s32 index = ai->target_index;
    if (index >= 0 && index < 16) {
        u8 *target = col_zoid(index);
        if (*(s32 *)(target + ZS_1D50 + 0x20) ||
            !*(HSD_JObj **)(target + ZS_0040)) {
            ai->target_index = -1;
            self[ZS_1D88 + 3] = 0xff;
            self[ZS_1D88 + 2] = 0;
        }
    }
}

void sZoidTarget_vs3(ZoidState *zoid)
{
    if (!zoid) return;
    u8 *self = (u8 *)zoid;
    if (!*(HSD_JObj **)(self + ZS_0040) ||
        *(s32 *)(self + ZS_1D50 + 0x20)) return;
    HSD_JObj *target = 0;
    u8 *other = 0;
    if (self[ZS_1D88 + 2]) {
        u8 index = self[ZS_1D88 + 3];
        if (index == 0xff || index >= 16) return;
        other = col_zoid(index);
        target = *(HSD_JObj **)(other + ZS_0040);
        if (!target || *(s32 *)(other + ZS_1D50 + 0x20)) return;
    }
    ZoidVs3Ext *ext = zoid_vs3(zoid);
    if (ext->b_1e87)
        target = grdObjGetJObj(ext->object_index_1e89);
    if (!target) return;
    // VS3: unsure: the decompiler reads an uninitialized zoid for object-only targets.
    if (other) {
        HSD_JObj *aim = *(HSD_JObj **)(other + P64SZ(0x19c4, 0x1be0));
        if (aim) target = aim;
    }
    HSD_JObj *joint = (HSD_JObj *)ext->target_joint_1ae4;
    if (!joint) return;
    for (int i = 0; i < 3; ++i) joint->matrix[i][3] = target->matrix[i][3];
    sGlobal2Local(joint);
    if ((joint->flags & 0x800000) || !(joint->flags & 0x40))
        HSD_JObjSetMtxDirtySub(joint);
}

f32 calcAng1_vs3(f32 *point)
{
    return point[0] == 0.0f && point[2] == 0.0f
        ? 100.0f : atan2f(point[0], point[2]);
}

extern "C" f32 calcAng1(f32 *point)
{
    return calcAng1_vs3(point);
}

void sMissileHitOn_vs3(Missile3 *missile)
{
    sHitOn(missile);
}

void getWarn_vs3(f32 *position, f32 *out)
{
    // The original initializes only out[0] when no warning is active.
    out[0] = 0.0f;
    if (mgP && *(s32 *)(mgP + 0x322c)) {
        for (int i = 0; i < 3; ++i) out[i] = position[i];
        u32 flags = *(u32 *)(mgP + 0x322c);
        if (flags & 1) out[2] = (f32)*(s32 *)(mgP + 0x3234);
        if (!(flags & 1)) out[0] = (f32)*(s32 *)(mgP + 0x3230);
    }
}

extern "C" void getWarn(f32 *position, f32 *out)
{
    getWarn_vs3(position, out);
}
