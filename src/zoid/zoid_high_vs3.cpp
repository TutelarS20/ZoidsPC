#include "../../port/src/mod/mod_api.h"
#include "zoid_high_vs3.h"
extern "C" {
#include "ground_collision.h"
}
#include "game_save.h"
#include "game_mode.h"

extern "C" {
#include "zoid_vs3.h"

extern u8 Zoid[];
extern void *mgP;
extern u8 mgI[];
extern f32 HSD_Randf(void);
extern f32 cosf(f32);
extern s32 snprintf(char *, unsigned long, const char *, ...);
extern void sLinear1D(f32 *value, f32 target, f32 step);
extern void zdSetXYZ(ZoidState *);
extern void sMakeMatrix(HSD_JObj *);
extern void sGlobal2Local(HSD_JObj *);
extern void setAnimRate(HSD_JObj *, f32);
extern void sEffectSet(s32, s32, f32 *, HSD_JObj *, ZoidState *);
extern f32 sLenPoint3dR(f32 *);
extern s32 sReadLenPtr(char *, void *, s32, s32);
extern u8 IveSave[];
}

void limitHigh_vs3(f32 *position)
{
    const s32 *bounds = reinterpret_cast<const s32 *>(mgI + 0x3248);
    const f32 high = (f32)bounds[0], low = (f32)bounds[1];
    if (low <= high) {
        f32 target = position[1];
        if (target > high) target = high;
        if (target < low) target = low;
        sLinear1D(&position[1], target, target == high ? 10.0f : 1.0f);
    }
}

void limitHigh2_vs3(f32 *position)
{
    const f32 high = (f32)*reinterpret_cast<const s32 *>(mgI + 0x3248);
    if (position[1] > high)
        sLinear1D(&position[1], high, 10.0f);
}

// This is the live port layout used by src/ai/zoid_ai.cpp, not the
// larger documentary layout in zoid3.h.
struct HighZoidView {
    u8 pad_0000[0x58];
    void *joint;
    u8 pad_0044[0x538];
    void *head_hit;
    u8 pad_0514[0xA0];
    void *neck_hit;
    u8 pad_05B0[0xE50];
    s32 field_1360;
    u8 pad_12F8[4];
    s32 weapon_mount;
    u8 pad_1300[0x93C];
    f32 position[3];
    u8 pad_1B74[0x2C];
    f32 step_heading;
    f32 field_1C54;
    f32 field_1C58;
    u8 pad_1BAC[8];
    f32 stick_angle;
    u8 pad_1BB8[8];
    f32 heading;
    f32 high_angle;
    u8 pad_after_high[0xF4];
    s32 requested_action;
    s32 action;
    u8 pad_after_action[0xC5];
    u8 slot;
    u8 target_pending;
    u8 target_slot;
    u8 pad_after_target[0x1C4];
    void *anim_data;
};

struct HighAIView {
    s32 nearest_enemies[16];
    s32 mode;
    u32 flags;
    s32 target_index;
};

static HighZoidView *highView(ZoidState *zoid)
{
    return reinterpret_cast<HighZoidView *>(zoid);
}

void limitHighAng_vs3(ZoidState *zoid)
{
    HighZoidView *z = highView(zoid);
    const f32 high_distance = limitHighH_vs3() - z->position[1];
    const f32 low_distance = limitHighL_vs3() - z->position[1];
    f32 angle = z->high_angle;
    if (angle < 0.0f) {
        const f32 limit = high_distance >= 0.0f ? -limitHighB_vs3(high_distance) : 0.0f;
        if (angle < limit) angle = limit;
    }
    if (angle > 0.0f) {
        const f32 limit = low_distance <= 0.0f ? limitHighB_vs3(low_distance) : 0.0f;
        if (angle > limit) angle = limit;
    }
    z->high_angle = angle;
}

f32 limitHighB_vs3(f32 distance)
{
    if (distance < 0.0f) distance = -distance;
    if (distance > 30.0f) distance = 30.0f;
    f32 result = (f32)(1.5707963 * (cosf((f32)(3.1415926 * distance / 30.0)) - 1.0) * 0.5);
    return result < 0.0f ? -result : result;
}

f32 limitHighH_vs3()
{
    return (f32)*reinterpret_cast<const s32 *>(mgI + 0x3248);
}

f32 limitHighL_vs3()
{
    return (f32)*reinterpret_cast<const s32 *>(mgI + 0x324C);
}

void zdLimitHigh_vs3(ZoidState *zoid)
{
    if (!zoid) return;
    HighZoidView *z = highView(zoid);
    if (!z->joint || !z->anim_data) return;
    if ((z->action > 0x21 && z->action < 0x2c) ||
        (z->action >= 0x31 && z->action < 0x34)) return;
    if (!zoid_vs3(zoid)->flight_mode_170) {
        limitHigh2_vs3(z->position);
    } else {
        limitHigh_vs3(z->position);
        limitHighAng_vs3(zoid);
    }
}

void resetCoDmg_vs3(void *head_coobj)
{
    u8 *head = static_cast<u8 *>(head_coobj);
    // The collision slots are 0xA8 bytes in the live 64-bit port.
    setCoDmgR_vs3(head, head + 0xA8);
    setCoDmgR_vs3(head + 2 * 0xA8, head + 3 * 0xA8);
    setCoDmgR_vs3(head + 12 * 0xA8, head + 13 * 0xA8);
    setCoDmgR_vs3(head + 14 * 0xA8, head + 15 * 0xA8);
    setCoDmgR_vs3(head + 16 * 0xA8, head + 17 * 0xA8);
    setCoDmgR_vs3(head + 18 * 0xA8, head + 19 * 0xA8);
}

void setCoDmgR_vs3(void *first, void *second)
{
    u8 *a = static_cast<u8 *>(first);
    u8 *b = static_cast<u8 *>(second);
    *reinterpret_cast<u32 *>(a + P64SZ(0x68, 0x70)) = *reinterpret_cast<u32 *>(a + P64SZ(0x6C, 0x74));
    *reinterpret_cast<u32 *>(b + P64SZ(0x68, 0x70)) = *reinterpret_cast<u32 *>(b + P64SZ(0x6C, 0x74));
}

static HighZoidView *highTarget(s32 index, u8 slot)
{
    if (index < 0 || index >= 16)
        return 0;
    HighZoidView *target = reinterpret_cast<HighZoidView *>(Zoid + index * 0x2230);
    return target->joint && target->slot != slot ? target : 0;
}

void calcHigh_vs3(ZoidState *zoid, void *ai)
{
    HighZoidView *z = highView(zoid);
    ZoidVs3Ext *ext = zoid_vs3(zoid);
    if (!ext->flight_mode_170)
        return;
    if (ext->ai_high_mode_98 < 1 || ext->ai_high_mode_98 > 2) {
        ext->ai_high_mode_98 = 1;
        ext->ai_high_status_ac = -1;
        return;
    }
    const f32 y = z->position[1];
    if (ext->ai_high_mode_98 == 1) {
        if (!mgP) {
            ext->ai_high_mode_98 = 1;
            ext->ai_high_status_ac = -1;
        } else {
            // VS3: unsure: these are the extended map image's VS III bounds.
            const s32 *bounds = reinterpret_cast<const s32 *>(static_cast<const u8 *>(mgP) + 0x3250);
            if (y > (f32)bounds[0] || y < (f32)bounds[1]) {
                ext->ai_high_target_9c = (f32)(bounds[0] - bounds[1]) * HSD_Randf() + (f32)bounds[1];
                ext->ai_high_status_ac = 0;
            } else {
                ext->ai_high_status_ac = 1;
            }
        }
    } else {
        HighZoidView *target = highTarget(static_cast<HighAIView *>(ai)->target_index, z->slot);
        if (!target)
            target = highTarget(z->target_slot, z->slot);
        if (!target) {
            ext->ai_high_status_ac = -1;
        } else {
            const f32 target_y = target->position[1];
            ext->ai_high_target_9c = target_y + 5.0f;
            ext->ai_high_status_ac = (y > target_y + 1.0f || y < target_y - 1.0f) ? 0 : 2;
        }
    }
}

void moveHigh_vs3(ZoidState *zoid, void *ai)
{
    (void)ai;
    HighZoidView *z = highView(zoid);
    ZoidVs3Ext *ext = zoid_vs3(zoid);
    if (!ext->flight_mode_170 || ext->ai_high_mode_98 < 1 || ext->ai_high_mode_98 > 2)
        return;
    const f32 y = z->position[1];
    const f32 target = ext->ai_high_target_9c;
    const f32 difference = y < target ? target - y : y - target;
    f32 amount = 0.0f;
    if (difference > 1.0f) amount = 1.0f;
    if (difference > 5.0f) amount = 3.0f;
    if (difference > 10.0f) amount = 7.0f;
    if (difference > 20.0f) amount = 15.0f;
    if (difference > 40.0f) amount = 30.0f;
    const f32 angle = (f32)(2.0 * 3.1415926 * amount / 360.0);
    if (y < target) {
        sLinear1D(&z->high_angle, -angle, 0.02617993764579296f);
        if (difference > 1.0f) z->position[1] = (f32)(z->position[1] + 0.1);
    } else if (target < y) {
        sLinear1D(&z->high_angle, angle, 0.02617993764579296f);
        if (difference > 1.0f) z->position[1] = (f32)(z->position[1] - 0.1);
    }
}

static void zdLinearAnimAllBak1_vs3(HSD_JObj *joint, JointPose *pose)
{
    if (!joint || !pose) return;
    for (s32 r = 0; r < 3; ++r)
        for (s32 c = 0; c < 4; ++c)
            joint->matrix[r][c] = pose->matrix[r][c];
    joint->translation = pose->translation;
    joint->scale = pose->scale;
    for (s32 i = 0; i < 3; ++i) joint->rotation[i] = pose->rotation[i];
    sGlobal2Local(joint);
    joint->translation = pose->translation;
    joint->scale = pose->scale;
    for (s32 i = 0; i < 3; ++i) joint->rotation[i] = pose->rotation[i];
    HSD_JObj *child = joint->child;
    for (JointPose *p = pose->child; child && p; p = p->next, child = child->next)
        zdLinearAnimAllBak1_vs3(child, p);
}

void zdChgAction_vs3(ZoidState *zoid)
{
    if (!zoid || !highView(zoid)->joint) return;
    HSD_JObj *joint = static_cast<HSD_JObj *>(highView(zoid)->joint);
    // VS3: the BL pose pointer follows the root joint in the live layout.
    JointPose *pose = *reinterpret_cast<JointPose **>(reinterpret_cast<u8 *>(zoid) + 0x60);
    zdSetXYZ(zoid);
    sMakeMatrix(joint);
    if (pose) zdLinearAnimAllBak1_vs3(joint->child, pose->child);
}

void zdAnimRate_vs3(f32 rate, ZoidState *zoid)
{
    if (zoid && highView(zoid)->joint) {
        zoid_vs3(zoid)->anim_rate_1de8 = rate;
        setAnimRate(static_cast<HSD_JObj *>(highView(zoid)->joint), rate);
    }
}

s32 zdCoFlag_vs3(ZoidState *zoid, u32 flags)
{
    static_assert(__builtin_offsetof(HighZoidView, head_hit) == 0x598, "head_hit offset");
    static_assert(__builtin_offsetof(HighZoidView, neck_hit) == 0x640, "neck_hit offset");
    // HighZoidView::head_hit (0x598) is already head_coobj (0x578) + CO_OFF(0x18).
    // head/neck/bust/hip CoObj slots are 0xA8 bytes apart; ground_contact is a 4-byte u32.
    const u8 *head_contact = reinterpret_cast<const u8 *>(&highView(zoid)->head_hit);
    for (s32 i = 0; i < 4; ++i)
        if ((flags & (1u << i)) &&
            *reinterpret_cast<const u32 *>(head_contact + i * 0xA8) != 0)
            return 1;
    const u8 *z = reinterpret_cast<const u8 *>(zoid);
    // Live 64-bit ZoidState offsets: field_1C48 (VS3 0x1c48) = 0x1e10,
    // ground_normal_count (VS3 0x1bd4) = 0x1d9c.
    if ((flags & 0x80) && *reinterpret_cast<const s32 *>(z + 0x1e10) &&
        *reinterpret_cast<const s32 *>(z + 0x1d9c))
        return 1;
    return 0;
}

void zdSmokeForce_vs3(void *foot)
{
    if (!foot) return;
    u8 *p = static_cast<u8 *>(foot);
    HSD_JObj *joint = *reinterpret_cast<HSD_JObj **>(p);
    if (joint && (*reinterpret_cast<u32 *>(p + P64SZ(0x24, 0x28)) & 1))
        sEffectSet(0x39, 1, 0, joint, 0);
}

s32 chkSusumu_vs3(HSD_JObj *joint, f32 *direction)
{
    if (!joint) return 0;
    f32 from[3], to[3];
    for (s32 i = 0; i < 3; ++i) {
        from[i] = joint->matrix[i][3] - 2.0f * direction[i];
        to[i] = joint->matrix[i][3] + 5.0f * direction[i];
    }
    to[1] = (f32)(to[1] + 5.0 * sLenPoint3dR(direction));
    GroundMask mask = {{0x1f, 0, 0, 0}};
    return sColPt(reinterpret_cast<Vec3 *>(from), reinterpret_cast<Vec3 *>(to), &mask) != 10000.0f;
}

static s32 prmTblIds_vs3[4] = {-1, -1, -1, -1};
/* One spare byte per record for sReadLenPtr's terminator. */
static u8 prmTblRecords_vs3[4][0x751];

static s32 prmTblSearch_vs3(s32 id)
{
    for (s32 i = 0; i < 4; ++i)
        if (prmTblIds_vs3[i] == id) return i;
    return -1;
}

static void prmTblSet_vs3(s32 slot, s32 id)
{
    char path[256];
    snprintf(path, sizeof(path), "zoid/idp/zoid_%03d.prm", id);
    sReadLenPtr(path, prmTblRecords_vs3[slot], 0, 0x750);
    prmTblIds_vs3[slot] = id;
}

static u8 *prmTblGet_vs3(s32 id)
{
    static s32 next;
    if (id < 0 || id >= 300) return 0;
    id = port_vs_base_id(id);
    s32 slot = prmTblSearch_vs3(id);
    if (slot == -1) {
        next = (next + 1) % 4;
        slot = next;
        prmTblSet_vs3(slot, id);
    }
    return prmTblRecords_vs3[slot];
}

s32 chkMapFly_vs3(s32 slot)
{
    if (!mgP || !static_cast<u8 *>(mgP)[0x321d] || slot < 0 || slot >= 9) return 0;
    const auto &save = reinterpret_cast<const GameSaveRecord *>(IveSave)[slot];
    if (GameMode.game_type == 5) {
        if (save.field_15F4 < 0 || save.field_15F4 >= 300) return 0;
        u8 *param = prmTblGet_vs3(save.field_15F4);
        return param && *reinterpret_cast<s32 *>(param + 0xf8) == 3;
    }
    // In other modes zoid_slot indexes the owned list.
    if (save.zoid_slot < 0 || save.zoid_slot >= 30) return 0;
    const s32 id = save.owned_zoids[save.zoid_slot];
    if (id < 0 || id >= 300) return 0;
    u8 *param = prmTblGet_vs3(id);
    return param && *reinterpret_cast<s32 *>(param + 0xf8) == 3;
}

void ftSlide_vs3(ZoidState *zoid)
{
    u8 *z = reinterpret_cast<u8 *>(zoid);
    // VS3 1bc8 and 1bd4 -> BL 1b20 and 1b2c.
    f32 *sum = reinterpret_cast<f32 *>(z + 0x1d90);
    s32 count = *reinterpret_cast<s32 *>(z + 0x1d9c);
    if (!count) return;
    f32 movement[3];
    for (s32 i = 0; i < 3; ++i) {
        f32 v = sum[i] / (f32)count;
        if (v > 0.0f && (v = v - 0.3f) < 0.0f) v = 0.0f;
        if (v < 0.0f && (v = v + 0.3f) > 0.0f) v = 0.0f;
        movement[i] = (f32)(0.1 * v);
    }
    highView(zoid)->position[0] += movement[0];
    highView(zoid)->position[2] += movement[2];
}
