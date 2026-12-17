#ifdef ZOIDS_PORT64
extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "types.h"
#include "joint.h"
#include "aobj.h"
#include "model_archive.h"
#include "object.h"
#include "ground_collision.h"
#ifdef ZOIDS_PORT64
#include "zoid_collision.h"
#endif
#ifdef ZOIDS_PORT64
#include "../../port/src/port_game.h"
#include "../../port/src/port_debug.h"
#ifdef ENABLE_DEBUG_MENU
#include "../../port/include/port_debug_menu_bridge.h"
#endif
#endif

typedef struct BulletDat {
    u8 pad_00[8];
    s32 damage;
    s16 speed;
    u8 pad_0E[4];
    s16 kind;
    u8 pad_14[2];
    s16 trace_rate;
    u8 pad_18[2];
    s16 zoid_hit;
    s16 hit_effect;
    s16 fire_effect;
    s16 se;
    u8 pad_22[6];
    s16 turn_angle;
    u8 pad_2A[0x22];
} BulletDat;
typedef f32 MisMtx[3][4];
typedef struct MisAi3 {
    u8 pad_00[0x84];
    s32 missile_hit;
} MisAi3;
typedef struct MisZoid3 {
    u8 pad_0000[0x58];
    HSD_JObj *joint;
    u8 pad_0044[0x134];
    s32 health;
    s32 max_health;
    s16 option_type;
    u8 option_use_state;
    u8 option_use_previous;
    s16 option_energy_max;
    s16 option_energy;
    u8 pad_015C[0x32C];
    u8 body_coobj[0xA8];
    u8 head_coobj[0xA8];
    u8 neck_coobj[0xA8];
    u8 bust_coobj[0xA8];
    u8 hip_coobj[0xA8];
    u8 tail_coobjs[8][0xA8];
    u8 l_arm1_coobj[0xA8];
    u8 l_arm2_coobj[0xA8];
    u8 r_arm1_coobj[0xA8];
    u8 r_arm2_coobj[0xA8];
    u8 l_leg1_coobj[0xA8];
    u8 l_leg2_coobj[0xA8];
    u8 r_leg1_coobj[0xA8];
    u8 r_leg2_coobj[0xA8];
    u8 pad_1128[0x208];
    s32 weapon_mount;
    u8 pad_1300[0x73C];
    HSD_JObj *camera_joint;
    u8 pad_19C8[0x1F8];
    f32 position[3];
    u8 pad_1B74[0xB8];
    u8 us_pad_1C2C[0xC];
    f32 knockback[3];
    u8 pad_1C38[0x10C];
    s16 ally_smoke_timer;
    s16 enemy_smoke_timer;
    s32 field_1E50;
    u8 pad_1D4C[4];
    s32 health_bar_timer;
    u8 pad_1D54[0x24];
    s32 rumble_timer;
    u8 index;
    u8 slot;
    u8 pad_1D7E[0x4A];
    s32 interpolation_remaining;
    s32 interpolation_duration;
    s32 kills;
    s32 field_1EF0;
    s32 field_1EF4;
    u8 pad_1DD0[8];
    s32 armor;
    u8 pad_1DDC[0x164];
    MisAi3 *ai;
    u8 pad_1F34[0x1C];
    s32 field_20C0;
    u8 pad_1F54[0x38];
} MisZoid3;
typedef struct Missile3 {
    s32 flags;
    s32 bullet;
    s32 kind;
    s32 zoid_hit;
    s32 hit_ground;
    s32 animation;
    ModelArchive *archive;
    HSD_JObj *joint;
    MisZoid3 *owner;
    s32 owner_weapon_mount;
    u8 zp_gap_0028[0x4];
    MisZoid3 *target_zoid;
    struct Missile3 *target_missile;
    s32 lock;
    u8 zp_gap_0034[0x4];
    void *field_3C;
    f32 speed;
    f32 turn_rate;
    f32 matrix[3][4];
    f32 previous[3][4];
    f32 step_length;
    f32 inverse[3][4];
    s32 update_count;
    s32 damage;
    s32 purge_timer;
    s32 hit;
    f32 max_speed;
    f32 accel;
    u8 pad_EC[4];
    s32 proc;
    s32 proc_delay;
    HSD_JObj *beam_joints[7];
    f32 beam_positions[7][3];
    u8 zp_gap_0168[0x4];
    HSD_JObj *a1_joint;
    struct HSD_LObj *light;
    s8 hit_zoids[0x10];
    s32 se;
    s32 se_playing;
    u32 se_voice;
    u8 zp_gap_end[0x4];
} Missile3;

typedef struct WeaponInverse3 {
    HSD_JObj *joint;
    f32 inverse[3][4];
    u8 pad_34[4];
    u8 zp_gap_end[0x4];
} WeaponInverse3;
typedef struct WeaponState3 {
    s32 active;
    u8 pad_04[0x5C];
    MisZoid3 *owner;
    u8 pad_3C[0x170];
    WeaponInverse3 inverses[0xC];
    u8 pad_3E4[0x20];
    s16 drain;
    u8 pad_406[0x466];
} WeaponState3;

extern WeaponState3 sWeapon[100];
extern ModelArchive *missileFile[130];
extern Missile3 missileStart[200];
extern void *missBinB2;
extern s32 misALL;
extern s32 nowMJ;
extern s32 sLightMis;
extern s32 misMAX;
extern s32 nowMX;
extern BulletDat Tea_bulletdat[];
extern s32 SE_TableList[];
extern ModelArchive *sEfctLight;
extern void ZeroMemory(void *ptr, u32 size);
extern HSD_JObj *CopyJoint2(void *archive, s32 model);
extern HSD_JObj *searchJobjJoint(void *archive, HSD_JObj *joint, char *name);
extern void PSMTXRotRad(MisMtx m, char axis, f32 rad);
extern void PSMTXConcat(MisMtx a, MisMtx b, MisMtx ab);
extern void sGlobal2Local(HSD_JObj *joint);
extern void sMakeMatrix(HSD_JObj *joint);
extern struct HSD_LObj *LoadArc2Light(void *archive, s32 index);
extern void HSD_JObjSetMtxDirtySub(HSD_JObj *joint);
extern void __assert(const char *file, s32 line, const char *expr);
extern f32 HSD_Randf(void);
extern void sMissileSetAnim(Missile3 *missile, s32 animation);
extern void sEffectSet(s32 type, s32 mode, f32 *position, HSD_JObj *source, void *zoid);
#ifdef ZOIDS_PORT64
extern void sEffectSetProjectile_vs3(s32 type, HSD_JObj *source, unsigned int rgb);
extern unsigned int sEffectProjectileColor_vs3(s32 type);
extern void port_log(const char *fmt, ...);
#endif
extern void PSMTXMultVec(MisMtx m, Vec3 *src, Vec3 *dst);
extern s32 HSD_Randi(s32 maximum);
extern void HSD_JObjRemoveAnimAll(HSD_JObj *joint);
extern void HSD_JObjAddAnimAll(HSD_JObj *joint, struct HSD_AnimJoint *anim, struct HSD_MatAnimJoint *mat, struct HSD_ShapeAnimJoint *shape);
extern void HSD_JObjReqAnimAll(HSD_JObj *joint, f32 frame);
extern void setAnimRate(HSD_JObj *joint, f32 rate);
extern void jobjUnrefAll(HSD_JObj *joint);
extern void HSD_LObjAddCurrent(struct HSD_LObj *lobj);
extern HSD_AObj *getAnimAobj(HSD_JObj *joint);
extern void HSD_JObjAnimAll(HSD_JObj *joint);
extern u32 HSD_AObjGetFlags(HSD_AObj *aobj);
extern void setAnimFrame(HSD_JObj *joint, f32 frame);
extern s32 usbForce;
extern void *sReadFileU(char *name, s32 mode);
extern ModelArchive *sMissileLoad(s32 index, BulletDat *dat);
extern void *binB2(void *pack, s32 index, s32 *size);
extern ModelArchive *LoadArc2B(void *data, s32 size, BulletDat *name);
extern void HSD_JObjDispAll(HSD_JObj *joint, void *cobj, u32 flags, u32 rendermode);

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
static inline f32 HSD_JObjGetScaleX(HSD_JObj *jobj)
{
    jobj ? (void)0 : __assert("jobj.h", 899, "jobj");
    return jobj->scale.x;
}
static inline void HSD_JObjSetScaleX(HSD_JObj *jobj, f32 value)
{
    jobj ? (void)0 : __assert("jobj.h", 805, "jobj");
    jobj->scale.x = value;
    if (!(jobj->flags & 0x02000000))
        HSD_JObjSetMtxDirty(jobj);
}
static inline void HSD_JObjSetTranslateX(HSD_JObj *jobj, f32 value)
{
    jobj ? (void)0 : __assert("jobj.h", 952, "jobj");
    jobj->translation.x = value;
    if (!(jobj->flags & 0x02000000))
        HSD_JObjSetMtxDirty(jobj);
}
static inline void HSD_JObjSetTranslateY(HSD_JObj *jobj, f32 value)
{
    jobj ? (void)0 : __assert("jobj.h", 966, "jobj");
    jobj->translation.y = value;
    if (!(jobj->flags & 0x02000000))
        HSD_JObjSetMtxDirty(jobj);
}
static inline void HSD_JObjSetTranslateZ(HSD_JObj *jobj, f32 value)
{
    jobj ? (void)0 : __assert("jobj.h", 980, "jobj");
    jobj->translation.z = value;
    if (!(jobj->flags & 0x02000000))
        HSD_JObjSetMtxDirty(jobj);
}
#pragma dont_inline on
extern f32 sLiner(f32 a, f32 b, f32 t);
extern void free(void *memory);
extern void sAtack(Missile3 *missile);
extern void sHitOn(Missile3 *missile);
extern void sMissilePrologueU(s32 usb);
extern void sMissilePurge(Missile3 *missile);
extern void sMove(Missile3 *missile);
extern f32 sMissileZoid1a(Missile3 *missile, MisZoid3 *zoid, void *object, s32 push);
extern void ZoidCopyAnim(MisZoid3 *zoid);
extern s32 hitCalc2(MisZoid3 *attacker, s32 damage, MisZoid3 *zoid);
extern void zdVoiceSc(MisZoid3 *zoid, s32 voice);
extern MisZoid3 Zoid[];
extern s32 chk12(u8 *object, HSD_JObj *target, f32 range);
extern f32 sColPosY(Vec3 *point, u16 *selector);
extern f32 sLenPoint3dR(Vec3 *point);
extern void HSD_LObjSetPosition(struct HSD_LObj *lobj, Vec3 *position);
extern u32 PSMTXInverse(MisMtx src, MisMtx inv);
extern void misProc(Missile3 *missile);
extern void msFlyTrace(Missile3 *missile);
extern s32 sAObjAnimeAll(HSD_JObj *joint);
extern s32 sDivLineVn(Vec3 *start, Vec3 *end, s32 axis, f32 value, Vec3 *out);
extern f32 sLenJobj(HSD_JObj *first, HSD_JObj *second);
extern f32 atan2f(f32 y, f32 x);
extern void sMissileZoid1Smoke(Missile3 *missile, MisZoid3 *zoid);
extern s32 sMissileAtk(Missile3 *missile, WeaponInverse3 *target);
extern f32 sLenPoint3d(Vec3 *first, Vec3 *second);
extern void sLinier3d(Vec3 *first, Vec3 *second, f32 distance);
extern void LoadArcAnimModel2(ModelArchive *archive, HSD_JObj *joint, s32 model, s32 animation);
extern f32 ZoidCalcAngle(MisZoid3 *zoid, Vec3 *point);
typedef struct MisCoObj {
    HSD_JObj *joint;
    u8 pad_04[P64SZ(0x34, 0x3C) - sizeof(HSD_JObj *)]; /* port64: inverse sits after the 8-byte-wider head */
    f32 inverse[3][4];
} MisCoObj;
extern f32 sColCube4LineConnect(Vec3 *first, Vec3 *second);
extern void ZoidCoObjMove(void *object, Vec3 *move, f32 ratio);
extern HSD_JObj *grdObjGetJObj(s32 index);
extern void misProc00(Missile3 *missile, Vec3 *target);
extern void misProc01(Missile3 *missile, Vec3 *target);
extern void misProc02(Missile3 *missile, Vec3 *target);
extern void misProcAT20(Missile3 *missile, Vec3 *target);
extern void misProcAT50(Missile3 *missile, Vec3 *target);
extern void misProc03(Missile3 *missile, Vec3 *target);
extern void misProcStraight(Missile3 *missile);
extern void misProcParabola(Missile3 *missile);
extern void misProcFloat(Missile3 *missile);
extern void misProcGround(Missile3 *missile);
extern s32 sMissileZoid1(Missile3 *missile, MisZoid3 *zoid);
extern void sMissileMis1(Missile3 *missile, Missile3 *other);
extern void sMissileZoid1Mine(Missile3 *missile, MisZoid3 *zoid);

#pragma dont_inline off
static inline f32 absf(f32 value)
{
    *(u32 *)&value &= 0x7FFFFFFF;
    return value;
}

#pragma dont_inline off
static inline f32 sqrt4(f32 x, volatile f32 *y)
{
    f64 guess;
    if (x > 0.0f) {
        guess = __frsqrte(x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        *y = x * guess;
        return *y;
    }
    return x;
}

#pragma dont_inline off
static inline s32 ref_DEC(HSD_Obj *o)
{
    s32 ret;

    ret = (u64)(o->reference_count == (u16)0xFFFF);
    if (ret != 0) {
        return ret;
    }
    ret = (o->reference_count == (u16)0);
    o->reference_count--;
    return ret;
}

#pragma dont_inline on

#include "s_missile_vs3_internal.h"

#ifdef ZOIDS_PORT64
/* Zero means unseen. The high byte marks cached, including a failed lookup. */
static unsigned int projectile_colors_vs3[130];

void sMissilePrologueU_vs3(s32 usb)
{
    s32 i;

    if (usbForce != 0) {
        usb = 1;
    }
    missBinB2 = sReadFileU("missile/am.b", usb);
    if (missBinB2 != 0) {
        ZeroMemory(missileStart, sizeof(missileStart));
        ZeroMemory(missileFile, sizeof(missileFile));
        ZeroMemory(projectile_colors_vs3, sizeof(projectile_colors_vs3));
        for (i = 0; i < 130; i++) {
            missileFile[i] = sMissileLoad(i, &Tea_bulletdat[i]);
        }
    }
}
#endif

#ifdef ZOIDS_PORT64
void misProcParabola_vs3(Missile3 *missile)
{
    MisMtx rot;
    Vec3 velocity;
    volatile f32 root;
    f32 angle;
    f32 previous;
    f32 current;
    f32 length;
    f32 offset;
    s32 i;

    if (missile->matrix[1][1] < 0.0f) {
        PSMTXRotRad(rot, 'X', 3.1415925f);
        PSMTXConcat(missile->matrix, rot, missile->matrix);
    } else if (0.0f != missile->matrix[1][2]) {
        angle = 0.5235988f;
        if (missile->matrix[1][2] < 0.0f)
            angle = -angle;
        while (angle && missile->matrix[1][2]) {
            if (missile->matrix[1][2] < 0.0f) {
                while (missile->matrix[1][2] < 0.0f) {
                    PSMTXRotRad(rot, 'X', angle);
                    PSMTXConcat(missile->matrix, rot, missile->matrix);
                }
                if (missile->matrix[1][2] > 0.0f)
                    angle = -(angle / 2.0f);
            } else if (missile->matrix[1][2] > 0.0f) {
                while (missile->matrix[1][2] > 0.0f) {
                    PSMTXRotRad(rot, 'X', angle);
                    PSMTXConcat(missile->matrix, rot, missile->matrix);
                }
                if (missile->matrix[1][2] < 0.0f)
                    angle = -(angle / 2.0f);
            }
        }
    }
    for (i = 0; i < 3; i++) {
        (&velocity.x)[i] = missile->matrix[i][0] * missile->speed;
    }
    previous = velocity.y;
    velocity.y = previous - 0.025;
    current = velocity.y;
    missile->speed = sLenPoint3dR(&velocity);
    if (missile->speed > 0.1) {
        length = sqrt4(velocity.x * velocity.x + velocity.z * velocity.z, &root);
        if (length > 0.1) {
            offset = atan2f(length, current);
            angle = atan2f(length, previous) - offset;
            if (!angle) angle = -0.034906585f;
            PSMTXRotRad(rot, 'Z', angle);
            PSMTXConcat(missile->matrix, rot, missile->matrix);
        } else {
            PSMTXRotRad(rot, 'Z', -0.034906585f);
            PSMTXConcat(missile->matrix, rot, missile->matrix);
        }
    } else {
        PSMTXRotRad(rot, 'Z', -0.034906585f);
        PSMTXConcat(missile->matrix, rot, missile->matrix);
    }
}
#endif

#ifdef ZOIDS_PORT64
static u16 mis_vs3_polygon[200];
void misProcGround_vs3(Missile3 *missile)
{
    Vec3 position, local;
    u16 polygon;
    Vec3 *normal;
    MisMtx rot;
    f32 angle;
    int i;
    if (!missile->hit_ground) {
        misProcParabola(missile);
        return;
    }
    missile->speed = 0.0f;
    for (i = 0; i < 3; ++i)
        (&position.x)[i] = missile->matrix[i][3];
    polygon = mis_vs3_polygon[missile - missileStart];
    if (polygon == GROUND_POLYGON_NONE)
        sColPosY(&position, &polygon);
    if (polygon == GROUND_POLYGON_NONE)
        return;
    normal = &grdcNormal[grdcPolygon[polygon].normal_index];
    for (i = 0; i < 3; ++i)
        (&position.x)[i] -= (&normal->x)[i];
    PSMTXMultVec(missile->inverse, &position, &local);
    angle = 0.0f;
    if (local.z > 0.1736481714) angle = -0.1745329201f;
    if (local.z < -0.1736481714) angle = 0.1745329201f;
    if (angle) {
        PSMTXRotRad(rot, 'Y', angle);
        PSMTXConcat(missile->matrix, rot, missile->matrix);
    }
    angle = 0.0f;
    if (local.y > 0.1736481714) angle = 0.1745329201f;
    if (local.y < -0.1736481714) angle = -0.1745329201f;
    if (angle) {
        PSMTXRotRad(rot, 'Z', angle);
        PSMTXConcat(missile->matrix, rot, missile->matrix);
    }
}
#endif

#ifdef ZOIDS_PORT64
struct MisHBState {
    f32 velocity[3];
    f32 heading;
    f32 turn;
    s32 initialized;
};
static MisHBState mis_hb_state[200];

static void misProcHB_vs3(Missile3 *missile, Vec3 *target)
{
    MisHBState *state = &mis_hb_state[missile - missileStart];
    Vec3 position, local;
    MisMtx rot;
    f32 ground;
    int i;
    /* VS3: unsure: these VS III-only missile fields are initialized by its
       firing path, which is not yet ported; initialize on the first update. */
    if (!state->initialized) {
        for (i = 0; i < 3; ++i)
            state->velocity[i] = missile->matrix[i][0] * missile->speed;
        state->heading = 0.0f;
        state->turn = missile->turn_rate;
        state->initialized = 1;
    }
    for (i = 0; i < 3; ++i)
        (&position.x)[i] = missile->matrix[i][3];
    if (missile->matrix[1][0] > 0.0f) {
        PSMTXRotRad(rot, 'Z', -0.0523598753f);
        PSMTXConcat(missile->matrix, rot, missile->matrix);
    }
    if (missile->matrix[1][0] < 0.0f) {
        PSMTXRotRad(rot, 'Z', 0.0523598753f);
        PSMTXConcat(missile->matrix, rot, missile->matrix);
    }
    ground = sColPosY(&position, 0);
    if (position.y <= ground + 1.0f) {
        position.y = ground + 1.0f;
        state->velocity[1] = 0.0f;
        PSMTXMultVec(missile->inverse, target, &local);
        if (local.z < 0.0f) {
            state->heading += state->turn;
            PSMTXRotRad(rot, 'Y', state->turn);
            PSMTXConcat(missile->matrix, rot, missile->matrix);
        }
        if (local.z > 0.0f) {
            state->heading -= state->turn;
            PSMTXRotRad(rot, 'Y', -state->turn);
            PSMTXConcat(missile->matrix, rot, missile->matrix);
        }
        if (missile->speed > 0.0f) {
            state->velocity[0] = missile->matrix[0][0] * missile->speed;
            state->velocity[2] = missile->matrix[2][0] * missile->speed;
            for (i = 0; i < 3; ++i)
                (&position.x)[i] += state->velocity[i];
            ground = sColPosY(&position, 0);
            (void)atan2f(ground - missile->matrix[1][3], missile->speed);
            position.y = missile->matrix[1][3];
            position.y = sColPosY(&position, 0) + 0.1;
            for (i = 0; i < 3; ++i)
                missile->matrix[i][3] = (&position.x)[i];
        }
    } else {
        state->velocity[1] -= 0.025;
        for (i = 0; i < 3; ++i)
            (&position.x)[i] += state->velocity[i];
        ground = sColPosY(&position, 0);
        if (position.y <= ground + 0.07) {
            for (i = 0; i < 3; ++i)
                state->velocity[i] *= 0.5f;
            state->velocity[1] = 0.0f;
            missile->matrix[1][3] = ground + 1.0f;
        } else {
            for (i = 0; i < 3; ++i)
                missile->matrix[i][3] = (&position.x)[i];
        }
    }
}

void misProc_vs3(Missile3 *missile)
{
    HSD_JObj *jobj = 0;
    Vec3 target;
    int i;
    switch (missile->proc) {
    case 6: misProcStraight(missile); return;
    case 7: misProcParabola(missile); return;
    case 8: misProcFloat(missile); return;
    case 9: misProcGround(missile); return;
    }
    if (missile->target_zoid)
        jobj = missile->target_zoid->camera_joint;
    else if (missile->target_missile)
        jobj = missile->target_missile->joint;
    if (!jobj)
        jobj = grdObjGetJObj(missile->lock);
    for (i = 0; i < 3; ++i)
        (&target.x)[i] = jobj ? jobj->matrix[i][3] : 10.0f * missile->matrix[i][0];
    if (missile->proc == 10)
        misProcHB_vs3(missile, &target);
    if (!jobj)
        return;
    switch (missile->proc) {
    case 0: misProc00(missile, &target); break;
    case 1: misProc01(missile, &target); break;
    case 2: misProc02(missile, &target); break;
    case 3: misProc03(missile, &target); break;
    case 4: misProcAT20(missile, &target); break;
    case 5: misProcAT50(missile, &target); break;
    }
}
#endif

#ifdef ZOIDS_PORT64
static void set_missile_clip(Missile3 *missile, s32 selected, bool emit)
{
    ModelAnimationTable *table;

    if (missile == (void *)0)
        return;
    if (missile->joint == (void *)0)
        return;
    table = missile->archive->animations;
    if (table->models == (void *)0)
        return;
    if (table->models[0]->joint_animations == (void *)0)
        return;
    HSD_JObjRemoveAnimAll(missile->joint);
    HSD_JObjAddAnimAll(missile->joint,
        table->models[0]->joint_animations != 0 ? table->models[0]->joint_animations[selected] : 0,
        table->models[0]->material_animations != 0 ? table->models[0]->material_animations[selected] : 0,
        table->models[0]->shape_animations != 0 ? table->models[0]->shape_animations[selected] : 0);
    HSD_JObjReqAnimAll(missile->joint, 0.0f);
    missile->animation = selected;
    setAnimRate(missile->joint, 1.0f);
    if (emit && selected == 1)
        sEffectSet(Tea_bulletdat[missile->bullet].hit_effect, 1, 0, missile->joint, 0);
}

void sMissileSetAnim_vs3(Missile3 *missile, s32 selected)
{
    set_missile_clip(missile, selected, true);
}

void zb_missile_clip(Missile3 *missile, int selected)
{
    // World effects are already sent by the host.
    if (missile->archive->animations && missile->animation != selected)
        set_missile_clip(missile, selected, false);
}
#endif

#ifdef ZOIDS_PORT64
/* VS III missile +0x18; retained per slot for the additional missile state. */
static s32 mis_vs3_kind_flag[200];
void sMissileSet_vs3(MisZoid3 *owner, MisZoid3 *target_zoid, Missile3 *target_missile, s32 lock, MisMtx mtx, s32 bullet, s32 extra_damage)
{
    static s32 cc;
    Missile3 *missile;
    ModelArchive *archive;
    s32 i;
    s32 j;
    s32 k;
    s32 l;
    s32 m;
    s32 se;
    MisMtx rot;

    if (bullet <= 0)
        return;
    if (bullet >= 130)
        return;
    archive = missileFile[bullet];
    if (archive == (void *)0)
        return;
    if (archive->model_data == (void *)0)
        return;
    if (archive->models == (void *)0)
        return;
    nowMJ++;
    for (i = 0; i < 200; i++) {
        if (nowMJ >= 200)
            nowMJ = 0;
        missile = &missileStart[nowMJ];
        if (!(missile->flags & 1))
            break;
        nowMJ++;
    }
    if (i == 200)
        return;
    if (missile->flags & 1)
        return;
    misALL++;
    ZeroMemory(missile, sizeof(Missile3));
    mis_vs3_polygon[missile - missileStart] = 0xffff;
    mis_vs3_kind_flag[missile - missileStart] = 0;
    missile->hit_ground = 0;
    missile->bullet = bullet;
    missile->kind = Tea_bulletdat[bullet].kind;
    if (missile->kind == 1 || missile->kind == 6)
        mis_vs3_kind_flag[missile - missileStart] = 1;
    missile->zoid_hit = Tea_bulletdat[bullet].zoid_hit;
#ifdef ZOIDS_PORT64
    if (port_dbg_int("sim_trace") >= 3)
        port_log("SIM launch %d %d %d\n", missile->kind, missile->zoid_hit, bullet);
#endif
    missile->archive = archive;
    missile->joint = CopyJoint2(archive, 0);
    missile->beam_joints[0] = searchJobjJoint(archive, missile->joint, "beem_joint");
    if (missile->beam_joints[0] != 0) {
        missile->beam_joints[1] = searchJobjJoint(archive, missile->joint, "to_beem_joint");
        missile->beam_joints[2] = searchJobjJoint(archive, missile->joint, "to_to_beem_joint");
        missile->beam_joints[3] = searchJobjJoint(archive, missile->joint, "to_to_to_beem_joint");
        missile->beam_joints[4] = searchJobjJoint(archive, missile->joint, "to_to_to_to_beem_joint");
        missile->beam_joints[5] = searchJobjJoint(archive, missile->joint, "to_to_to_to_to_beem_joint");
        missile->beam_joints[6] = searchJobjJoint(archive, missile->joint, "to_to_to_to_to_to_beem_joint");
    }
    missile->a1_joint = searchJobjJoint(archive, missile->joint, "a_1_joint");
    missile->owner = owner;
    if (owner != 0)
        missile->owner_weapon_mount = owner->weapon_mount;
    missile->target_zoid = target_zoid;
    missile->target_missile = target_missile;
    missile->lock = lock;
    missile->speed = 0.0f;
    missile->update_count = 0;
    missile->purge_timer = 0;
    missile->hit = 0;
    missile->flags = 1;
    for (j = 0; j < 3; j++) {
        for (k = 0; k < 4; k++)
            missile->matrix[j][k] = mtx[j][k];
    }
    if (missile->kind != 5) {
        PSMTXRotRad(rot, 'X', 3.1415926 * (2.0f * HSD_Randf()));
        PSMTXConcat(missile->matrix, rot, missile->matrix);
    }
    for (l = 0; l < 3; l++) {
        for (m = 0; m < 4; m++)
            missile->joint->matrix[l][m] = missile->matrix[l][m];
    }
    sGlobal2Local(missile->joint);
    HSD_JObjSetTranslateX(missile->joint, mtx[0][3]);
    HSD_JObjSetTranslateY(missile->joint, mtx[1][3]);
    HSD_JObjSetTranslateZ(missile->joint, mtx[2][3]);
    sMakeMatrix(missile->joint);
    for (i = 0; i < 7; i++) {
        if (missile->beam_joints[i] != 0) {
            for (j = 0; j < 3; j++) {
                for (k = 0; k < 3; k++)
                    missile->beam_joints[i]->matrix[j][k] = mtx[j][k];
                missile->beam_joints[i]->matrix[j][3] = 0.1 * i + mtx[j][3];
                missile->beam_positions[i][j] = 0.1 * i + mtx[j][3];
            }
        }
    }
    for (i = 0; i < 7; i++) {
        if (missile->beam_joints[i] != 0) {
            HSD_JObjSetScaleX(missile->beam_joints[i], 1.0f);
            sGlobal2Local(missile->beam_joints[i]);
        }
    }
    sMakeMatrix(missile->joint);
    missile->accel = 1.0f;
    missile->turn_rate = (f32)((f32)Tea_bulletdat[bullet].turn_angle / 60.0) * 3.1415926 * 2.0 / 360.0;
    missile->max_speed = 0.1 * Tea_bulletdat[bullet].speed;
    {
        s32 procs[8] = { 6, 4, 7, 8, 9, 10, 4, 4 };
        missile->proc = procs[Tea_bulletdat[bullet].kind];
    }
    missile->proc_delay = 60;
    if (missile->proc == 7) {
        missile->speed = missile->max_speed;
        missile->proc_delay = 0;
    }
    if (missile->kind == 4) {
        missile->speed = missile->max_speed;
        missile->proc_delay = 0;
        if (missile->speed < 1.0f)
            missile->speed = 1.0f;
    }
    if (owner != 0 && owner->ai != 0)
        owner->ai->missile_hit = 0;
    missile->damage = extra_damage + Tea_bulletdat[bullet].damage;
    sMissileSetAnim(missile, 0);
    if (!projectile_colors_vs3[bullet]) {
        unsigned int rgb = port_game_projectile_rgb(missile->beam_joints[0]);
        if (!rgb)
            rgb = port_game_projectile_rgb(missile->joint);
        if (!rgb)
            rgb = sEffectProjectileColor_vs3(Tea_bulletdat[bullet].fire_effect);
        /* A shot without a usable model or flash color gets neutral light. */
        if (!rgb)
            rgb = 0xffffffu;
        projectile_colors_vs3[bullet] = rgb | 0x01000000u;
        if (port_dbg_int("projectile_light_log"))
            port_log("projectile light: bullet %d source #%02X%02X%02X\n", bullet,
                     rgb & 255u, (rgb >> 8) & 255u, (rgb >> 16) & 255u);
    }
    sEffectSetProjectile_vs3(Tea_bulletdat[bullet].fire_effect, missile->joint,
                            projectile_colors_vs3[bullet] & 0xffffffu);
    {
        s32 se_index = Tea_bulletdat[bullet].se;
        se = -1;
        if (se_index >= 0)
            se = SE_TableList[se_index];
    }
    missile->se = se;
    if (sLightMis != 0) {
        missile->light = LoadArc2Light(sEfctLight, cc + 1);
        if (missile->light) {
            Vec3 position = {missile->matrix[0][3], missile->matrix[1][3], missile->matrix[2][3]};
            HSD_LObjSetPosition(missile->light, &position);
        }
        cc++;
        if (cc >= 3)
            cc = 0;
    }
}
#endif

#ifdef ZOIDS_PORT64
void sMissilePurge_vs3(Missile3 *missile)
{
    if (!missile || !missile->flags)
        return;
    misALL--;
    if (missile->joint) {
        setAnimRate(missile->joint, 0.0f);
        HSD_JObjRemoveAnimAll(missile->joint);
        jobjUnrefAll(missile->joint);
        missile->joint = 0;
    }
    missile->se_playing = 0;
    if (missile->light) {
        HSD_Obj *obj = (HSD_Obj *)missile->light;
        if (ref_DEC(obj)) {
            ((HSD_Class *)obj)->class_info->release((HSD_Class *)obj);
            ((HSD_Class *)obj)->class_info->destroy((HSD_Class *)obj);
        }
    }
    missile->light = 0;
    missile->flags = 0;
    // VS3: the original missile owns these fields; the port keeps them per slot.
    mis_hb_state[missile - missileStart].initialized = 0;
    mis_vs3_kind_flag[missile - missileStart] = 0;
    mis_vs3_polygon[missile - missileStart] = 0xffff;
}
#endif

#ifdef ZOIDS_PORT64
#ifdef ENABLE_DEBUG_MENU
// Controlled launches only. The normal movement, collision and damage passes
// decide whether the crossing shots intercept and whether the shield blocks.
void zb_debug_pressure(unsigned tick)
{
    if (tick != 400 || !Zoid[0].joint) return;
    // Parallel paths clear of B005 terrain and combatants. Stop at pool capacity.
    for (int i = 0; i < 200; ++i) {
        MisMtx path = {{1,0,0,-250.f},{0,1,0,100.f + 5 * (i / 20)},{0,0,1,-100.f + 10 * (i % 20)}};
        sMissileSet_vs3(&Zoid[0], nullptr, nullptr, -1, path, i % 2 ? 5 : 73, 0);
    }
}

void zb_debug_defense(unsigned tick)
{
    if (!Zoid[0].joint || !Zoid[3].joint) return;
    if (tick == 431 || tick == 609) {
        MisMtx path = {{1,0,0,150},{0,1,0,80},{0,0,1,30}};
        sMissileSet_vs3(&Zoid[0], nullptr, nullptr, -1, path, 73, 0);
        path[0][3] += 10.6f; // Opposing shots meet after four movement steps.
        path[0][0] = path[2][2] = -1;
        sMissileSet_vs3(&Zoid[3], nullptr, nullptr, -1, path, 5, 0);
    }
    if (tick == 500 || tick == 618) {
        MisMtx path = {{1,0,0,100},{0,1,0,80},{0,0,1,30}};
        sMissileSet_vs3(&Zoid[0], nullptr, nullptr, -1, path, 5, 0);
        path[2][3] += 20;
        sMissileSet_vs3(&Zoid[0], nullptr, nullptr, -1, path, 73, 0);
    }
    // Repeat the same incoming trajectory without the shield as a control.
    static MisMtx unguarded;
    static bool recorded;
    if (tick == 302) recorded = false;
    if (tick == 905 && recorded && !Zoid[0].option_use_state)
        sMissileSet_vs3(&Zoid[3], nullptr, nullptr, -1, unguarded, 5, 0);
    if ((tick == 755 || tick == 785) && Zoid[0].option_use_state) {
        for (auto &w : sWeapon) {
            if (!w.active || w.owner != &Zoid[0] || !w.drain) continue;
            for (auto &volume : w.inverses) {
                if (!volume.joint || HSD_JObjGetScaleX(volume.joint) < .8f) continue;
                MisMtx world;
                if (!PSMTXInverse(volume.inverse, world)) continue;
                MisMtx path = {{1,0,0,world[0][3] - 30.f},{0,1,0,world[1][3]},{0,0,1,world[2][3]}};
                __builtin_memcpy(unguarded, path, sizeof path);
                recorded = true;
                sMissileSet_vs3(&Zoid[3], nullptr, nullptr, -1, path, 5, 0);
                return;
            }
        }
    }
}
#endif

void sMove_vs3(Missile3 *missile)
{
    Vec3 position;
    s32 i, j;
    if (!missile) return;
    ++missile->update_count;
    if (missile->purge_timer || missile->hit) return;
    for (i = 0; i < 3; ++i)
        for (j = 0; j < 4; ++j)
            missile->previous[i][j] = missile->matrix[i][j];
    if (sAObjAnimeAll(missile->joint)) {
        if (!missile->animation) {
            sMissileSetAnim(missile, 1);
            missile->hit = 1;
        } else {
            missile->purge_timer = 1;
            sMissileSetAnim(missile, 2);
        }
    }
    if (missile->kind != 4 && missile->hit_ground)
        missile->speed = 0.0f;
    if (missile->kind != 5)
        for (i = 0; i < 3; ++i)
            missile->matrix[i][3] += missile->matrix[i][0] * missile->speed;
    if (missile->proc != 7 && missile->kind != 4) {
        missile->speed += missile->accel;
        if (missile->speed > missile->max_speed)
            missile->speed = missile->max_speed;
    }
    PSMTXInverse(missile->matrix, missile->inverse);
    if (missile->proc_delay < missile->update_count)
        misProc(missile);
    HSD_JObjSetTranslateX(missile->joint, missile->matrix[0][3]);
    HSD_JObjSetTranslateY(missile->joint, missile->matrix[1][3]);
    HSD_JObjSetTranslateZ(missile->joint, missile->matrix[2][3]);
    sMakeMatrix(missile->joint);
    for (i = 0; i < 3; ++i)
        for (j = 0; j < 4; ++j)
            missile->joint->matrix[i][j] = missile->matrix[i][j];
    sGlobal2Local(missile->joint);
    if (missile->beam_joints[0]) {
        for (i = 0; i < 3; ++i) {
            missile->beam_positions[0][i] = missile->matrix[i][3];
            for (j = 0; j < 4; ++j)
                missile->beam_joints[0]->matrix[i][j] = missile->joint->matrix[i][j];
        }
        sGlobal2Local(missile->beam_joints[0]);
        msFlyTrace(missile);
    }
    if (missile->light) {
        position.x = missile->matrix[0][3];
        position.y = missile->matrix[1][3];
        position.z = missile->matrix[2][3];
        HSD_LObjSetPosition(missile->light, &position);
    }
}
#endif

#ifdef ZOIDS_PORT64
static f32 sColPt01n_vs3(Vec3 *start, Vec3 *end, u16 *indices,
                         GroundMask *mask, u16 *polygon)
{
    *polygon = GROUND_POLYGON_NONE;
    if (indices) {
        while (*indices != GROUND_POLYGON_NONE) {
            GroundMask copy = *mask;
            f32 distance = sColPt00(start, end, &grdcPolygon[*indices], &copy);
            if (distance != GROUND_NO_HIT) {
                *polygon = *indices;
                return distance;
            }
            ++indices;
        }
    }
    return GROUND_NO_HIT;
}

static f32 sColPtN_vs3(Vec3 *start, Vec3 *end, GroundMask *mask, u16 *polygon)
{
    u16 *first = sColPosTBL(start);
    u16 *last = sColPosTBL(end);
    f32 result = sColPt01n_vs3(start, end, first, mask, polygon);
    if (result == GROUND_NO_HIT && first != last)
        result = sColPt01n_vs3(start, end, last, mask, polygon);
    return result;
}

void sAtack_vs3(Missile3 *missile)
{
    Vec3 current, previous;
    // BL story runs on VS III, but its cover uses the original sAtack material mask.
    GroundMask mask = PORT_IS_BL_CAMPAIGN ? GroundMask{{255, 0, 0, 0}}
                                          : GroundMask{{0, 0, 1, 0}};
    u16 polygon;
    f32 distance;
    int i;
    if (!missile) return;
    ++missile->update_count;
    if (missile->update_count == 1) {
        mis_vs3_polygon[missile - missileStart] = GROUND_POLYGON_NONE;
        mis_hb_state[missile - missileStart].initialized = 0;
    }
    if (missile->purge_timer || missile->hit ||
        (missile->kind == 4 && missile->update_count < 3))
        return;
    for (i = 0; i < 3; ++i) {
        (&current.x)[i] = missile->matrix[i][3];
        (&previous.x)[i] = missile->previous[i][3];
    }
    missile->step_length = sLenPoint3d(&current, &previous);
    distance = sColPtN_vs3(&previous, &current, &mask, &polygon);
    if (distance == GROUND_NO_HIT) return;
    missile->hit_ground = 1;
    if (polygon != GROUND_POLYGON_NONE &&
        mis_vs3_polygon[missile - missileStart] == GROUND_POLYGON_NONE)
        mis_vs3_polygon[missile - missileStart] = polygon;
    if (missile->kind != 4) missile->hit = 1;
    sLinier3d(&previous, &current, distance);
    for (i = 0; i < 3; ++i) {
        missile->matrix[i][3] = (&previous.x)[i];
        missile->joint->matrix[i][3] = (&previous.x)[i];
    }
    HSD_JObjSetScaleX(missile->joint, 1.0f);
    sGlobal2Local(missile->joint);
    sMakeMatrix(missile->joint);
    if (missile->kind == 4)
        missile->speed = 0.0f;
    else {
        sMissileSetAnim(missile, 1);
        LoadArcAnimModel2(missile->archive, missile->joint, 0, 1);
    }
}
#endif

#ifdef ZOIDS_PORT64
s32 sMissileAtk_vs3(Missile3 *missile, WeaponInverse3 *target)
{
    Vec3 end;
    Vec3 start;
    f32 t;
    f32 delta;
    f32 (*inverse)[4];
    s32 i;

    if (target == (void *)0)
        return 0;
    if (target->joint == (void *)0)
        return 0;
    inverse = target->inverse;
    for (i = 0; i < 3; i++) {
        (&end.x)[i] = missile->matrix[i][3];
        (&start.x)[i] = missile->previous[i][3];
    }
    PSMTXMultVec(inverse, &end, &end);
    PSMTXMultVec(inverse, &start, &start);
    t = sColCube4LineConnect(&start, &end);
    if (-1.0f == t)
        return 0;
    for (i = 0; i < 3; i++) {
        delta = missile->matrix[i][3] - missile->previous[i][3];
        missile->matrix[i][3] = delta * t + missile->previous[i][3];
    }

    if (missile->hit == 0) {
        missile->hit = 1;
        sMissileSetAnim(missile, 1);
    }
    return 1;
}
#endif

#ifdef ZOIDS_PORT64
static void trace_missile_damage(const Missile3 *missile, const MisZoid3 *zoid, s32 before)
{
    if (port_dbg_int("sim_trace") >= 2)
        port_log("SIM impact %d %d %d %d %d %.9g %.9g %.9g\n",
                 (int)(missile - missileStart), missile->bullet, zoid->index, before, zoid->health,
                 missile->matrix[0][3], missile->matrix[1][3], missile->matrix[2][3]);
}

static void charge_shield(Missile3 *missile, MisZoid3 *owner)
{
    const int before = owner->option_energy;
    owner->option_energy = before > 200 ? before - 200 : 0;
    if (port_dbg_int("sim_trace") >= 4)
        port_log("SIM shield %d %d %d %d %d\n", owner->index, (int)(missile - missileStart),
                 before, owner->option_energy, owner->health);
}

// The segment ends at the body contact, not at the projectile's proposed
// destination. A shield behind the body must not cancel an earlier hit.
static bool shield_before_body(Missile3 *missile, MisZoid3 *zoid)
{
    if (zoid->option_type != 1 || !zoid->option_use_state || missile->owner == zoid)
        return false;
    for (auto &w : sWeapon) {
        if (!w.active || w.owner != zoid || !w.drain) continue;
        for (auto &volume : w.inverses) {
            if (!volume.joint || HSD_JObjGetScaleX(volume.joint) < .8f) continue;
            if (!sMissileAtk(missile, &volume)) continue;
            charge_shield(missile, zoid);
            return true;
        }
    }
    return false;
}

s32 sMissileZoid1_vs3(Missile3 *missile, MisZoid3 *zoid)
{
    f32 t;
    f32 delta;
    f32 rate;
    s32 damage;
    s32 health;
    s32 i;
    MisZoid3 *owner;

    if (zoid == (void *)0)
        return 0;
    if (zoid->joint == (void *)0)
        return 0;
    if (missile == (void *)0)
        return 0;
    if (missile->update_count < 2)
        return 0;
    if (zoid == missile->owner && missile->update_count < 180)
        return 0;
    t = sMissileZoid1a(missile, zoid, zoid->body_coobj, 0);
    if (-1.0f == t)
        return 0;
    t = sMissileZoid1a(missile, zoid, zoid->bust_coobj, 1);
    if (-1.0f == t)
        t = sMissileZoid1a(missile, zoid, zoid->bust_coobj, 1);
    if (-1.0f == t)
        t = sMissileZoid1a(missile, zoid, zoid->neck_coobj, 1);
    if (-1.0f == t)
        t = sMissileZoid1a(missile, zoid, zoid->hip_coobj, 1);
    if (-1.0f == t)
        t = sMissileZoid1a(missile, zoid, zoid->tail_coobjs[0], 1);
    if (-1.0f == t)
        t = sMissileZoid1a(missile, zoid, zoid->tail_coobjs[1], 1);
    if (-1.0f == t)
        t = sMissileZoid1a(missile, zoid, zoid->tail_coobjs[2], 1);
    if (-1.0f == t)
        t = sMissileZoid1a(missile, zoid, zoid->head_coobj, 1);
    if (-1.0f == t)
        t = sMissileZoid1a(missile, zoid, zoid->l_arm1_coobj, 1);
    if (-1.0f == t)
        t = sMissileZoid1a(missile, zoid, zoid->r_arm1_coobj, 1);
    if (-1.0f == t)
        t = sMissileZoid1a(missile, zoid, zoid->l_arm2_coobj, 1);
    if (-1.0f == t)
        t = sMissileZoid1a(missile, zoid, zoid->r_arm2_coobj, 1);
    if (-1.0f == t)
        t = sMissileZoid1a(missile, zoid, zoid->l_leg1_coobj, 1);
    if (-1.0f == t)
        t = sMissileZoid1a(missile, zoid, zoid->r_leg1_coobj, 1);
    if (-1.0f == t)
        t = sMissileZoid1a(missile, zoid, zoid->l_leg2_coobj, 1);
    if (-1.0f == t)
        t = sMissileZoid1a(missile, zoid, zoid->r_leg2_coobj, 1);
    if (-1.0f == t)
        return 0;
    for (i = 0; i < 3; i++) {
        delta = missile->matrix[i][3] - missile->previous[i][3];
        missile->matrix[i][3] = delta * t + missile->previous[i][3];
    }
    if (!missile->hit && shield_before_body(missile, zoid)) return 1;
    if (missile->hit == 0) {
        missile->hit = 1;
        sMissileSetAnim(missile, 1);
    }
    if (missile->owner != 0 && missile->owner->ai != 0) {
        missile->owner->ai->missile_hit = missile->owner->slot == zoid->slot ? 3 : 1;
    }
    if (missile->owner != 0 && missile->owner != zoid && (u8)zoid->slot == missile->owner->slot && (u8)zoid->slot == Zoid[0].slot && zoid->health != 0)
        zdVoiceSc(zoid, 14);
    if (zoid->field_1E50 == 0) {
        ZoidCopyAnim(zoid);
        health = zoid->health;
        damage = missile->damage;
        damage = hitCalc2(missile->owner, damage, zoid);
        zoid->interpolation_remaining = 13;
        zoid->interpolation_duration = 15;
        for (i = 0; i < 3; i++) {
            zoid->knockback[i] += missile->matrix[i][0] * damage / 300.0f;
        }
#ifdef ENABLE_DEBUG_MENU
        if (zoid_rt_is_invincible(zoid)) damage = 0;
#endif
        zoid->health -= damage;
        rate = (f32)damage / 100.0;
        if (rate > 1.0f)
            rate = 1.0f;
        if (zoid->field_20C0 != 0)
            rate = 46.0f * rate / zoid->field_20C0;
        if (rate > 1.0f)
            rate = 1.0f;
        zoid->position[0] += missile->matrix[0][0] * rate;
        zoid->position[2] += missile->matrix[2][0] * rate;
        if (damage > 0)
            zoid->health_bar_timer = 60;
        if (zoid->health < 0)
            zoid->health = 0;
        trace_missile_damage(missile, zoid, health);
        if (health != 0 && zoid->health == 0) {
            owner = missile->owner;
            if (owner != 0 && zoid->slot != owner->slot) {
                owner->kills++;
                owner->field_1EF0 += zoid->max_health;
                if (missile->owner_weapon_mount == 19)
                    owner->field_1EF4 += zoid->max_health;
            }
        }
        zoid->rumble_timer = 15;
    }
    return 1;
}

#endif

#ifdef ZOIDS_PORT64
void sMissileMis1_vs3(Missile3 *missile, Missile3 *other)
{
    Vec3 end;
    Vec3 start;
    f32 radius;
    f32 dist;
    f32 (*inverse)[4];
    s32 i;

    if (missile == (void *)0 || other == (void *)0)
        return;
    if (other->joint == (void *)0)
        return;
    if (other->purge_timer != 0)
        return;
    if (missile->owner == other->owner)
        return;
    radius = missile->step_length;
    inverse = missile->inverse;
    dist = sLenJobj(missile->joint, other->joint);
    if (dist > radius + other->step_length)
        return;
    for (i = 0; i < 3; i++) {
        (&end.x)[i] = other->matrix[i][3];
        (&start.x)[i] = other->previous[i][3];
    }
    PSMTXMultVec(inverse, &end, &end);
    PSMTXMultVec(inverse, &start, &start);
    if (start.x < -(0.5 + radius) && end.x < -(0.5 + radius))
        return;
    if (start.x > 0.5&& end.x > 0.5)
        return;
    if (start.x < -(0.5 + radius) && sDivLineVn(&start, &end, 0, -(0.5 + radius), &start) == 0)
        return;
    if (end.x < -(0.5 + radius) && sDivLineVn(&start, &end, 0, -(0.5 + radius), &end) == 0)
        return;
    if (start.x > 0.5&& sDivLineVn(&start, &end, 0, 0.5f, &start) == 0)
        return;
    if (end.x > 0.5&& sDivLineVn(&start, &end, 0, 0.5f, &end) == 0)
        return;
    if (start.z < -0.5 && end.z < -0.5)
        return;
    if (start.z > 0.5&& end.z > 0.5)
        return;
    if (start.z < -0.5 && sDivLineVn(&start, &end, 2, -0.5f, &start) == 0)
        return;
    if (end.z < -0.5 && sDivLineVn(&start, &end, 2, -0.5f, &end) == 0)
        return;
    if (start.z > 0.5&& sDivLineVn(&start, &end, 2, 0.5f, &start) == 0)
        return;
    if (end.z > 0.5&& sDivLineVn(&start, &end, 2, 0.5f, &end) == 0)
        return;
    if (start.x < -(0.5 + radius) && end.x < -(0.5 + radius))
        return;
    if (start.x > 0.5&& end.x > 0.5)
        return;
    if (start.y < -0.5 && end.y < -0.5)
        return;
    if (start.y > 0.5&& end.y > 0.5)
        return;
    if (start.z < -0.5 && end.z < -0.5)
        return;
    if (start.z > 0.5&& end.z > 0.5)
        return;
    if (missile->hit == 0) {
        missile->hit = 1;
        sMissileSetAnim(missile, 1);
    }
    if (other->hit == 0) {
        if (port_dbg_int("sim_trace") >= 4)
            port_log("SIM intercept %d %d %d %d\n", (int)(missile - missileStart),
                     (int)(other - missileStart), missile->bullet, other->bullet);
        other->hit = 1;
        sMissileSetAnim(other, 1);
    }
}
#endif

#ifdef ZOIDS_PORT64
void sMissileZoid1Mine_vs3(Missile3 *missile, MisZoid3 *zoid)
{
    MisZoid3 *owner;
    HSD_JObj *a1_joint;
    HSD_JObj *camera_joint;
    s32 hit_anim;
    s32 health;
    f32 range;
    register f32 dist;
    register f32 delta;
    Vec3 position;
    MisZoid3 *killer;
    s32 i;

    if (zoid == (void *)0)
        return;
    if (zoid->joint == (void *)0)
        return;
    camera_joint = zoid->camera_joint;
    if (camera_joint == 0)
        return;
    if (missile == (void *)0)
        return;
    a1_joint = missile->a1_joint;
    owner = missile->owner;
    if (a1_joint == (void *)0)
        return;
    if (owner) {
        (void)0;
    }
    if (missile->update_count < 6)
        return;
    if ((s32)missile->hit_zoids[zoid->index] == 1)
        return;
    range = HSD_JObjGetScaleX(a1_joint);
    if (range < 0.2)
        return;
    for (i = 0; i < 3; i++) {
        (&position.x)[i] = camera_joint->matrix[i][3];
    }
    position.y = sColPosY(&position, 0);
    dist = 0.0f;
    for (i = 0; i < 3; i++) {
        delta = (&position.x)[i] - a1_joint->matrix[i][3];
        dist += delta * delta;
    }
    range *= 0.5f;
    {
        s32 hit_parts = 0;
        if (chk12(zoid->l_arm2_coobj, a1_joint, range))
            hit_parts |= 1;
        if (chk12(zoid->l_arm1_coobj, a1_joint, range))
            hit_parts |= 2;
        if (chk12(zoid->r_arm2_coobj, a1_joint, range))
            hit_parts |= 4;
        if (chk12(zoid->r_arm1_coobj, a1_joint, range))
            hit_parts |= 8;
        if (chk12(zoid->l_leg2_coobj, a1_joint, range))
            hit_parts |= 16;
        if (chk12(zoid->l_leg1_coobj, a1_joint, range))
            hit_parts |= 32;
        if (chk12(zoid->r_leg2_coobj, a1_joint, range))
            hit_parts |= 64;
        if (chk12(zoid->r_leg1_coobj, a1_joint, range))
            hit_parts |= 128;
        if (chk12(zoid->hip_coobj, a1_joint, range))
            hit_parts |= 128;
        if (hit_parts == 0 || (zoid == owner && missile->update_count < 180))
            return;
        missile->hit_zoids[zoid->index] = 1;
        if (missile->hit == 0) {
            missile->hit = 1;
            {
                hit_anim = 1;
                sMissileSetAnim(missile, hit_anim);
            }
        }
        if (zoid->field_1E50 == 0) {
            ZoidCopyAnim(zoid);
            zoid->interpolation_remaining = 13;
            zoid->interpolation_duration = 15;
            for (i = 0; i < 3; i++) {
                (&zoid->knockback[0])[i] = camera_joint->matrix[i][3] - missile->matrix[i][0];
            }
            dist = sLenPoint3dR((Vec3 *)&zoid->knockback[0]);
            if (dist > 0.2) {
                for (i = 0; i < 3; i++) {
                }
            }
            health = zoid->health;
#ifdef ENABLE_DEBUG_MENU
            if (!zoid_rt_is_invincible(zoid))
#endif
            zoid->health -= missile->damage;
            if (zoid->health < 0)
                zoid->health = 0;
            trace_missile_damage(missile, zoid, health);
            if (health != 0 && zoid->health == 0) {
                killer = missile->owner;
                if (killer != 0 && zoid->slot != killer->slot) {
                    killer->kills++;
                    killer->field_1EF0 += zoid->max_health;
                }
            }
            zoid->health_bar_timer = 60;
            zoid->rumble_timer = 15;
        }
    }
}
#endif

#ifdef ZOIDS_PORT64
void sMissileZoid_vs3(void)
{
    Missile3 *missile = missileStart;
    s32 i;
    s32 j;
    s32 k;
    WeaponState3 *weapon;
    MisZoid3 *owner;
    HSD_JObj *joint;
    Missile3 *other;
    s32 m;

    for (i = 0; i < 200; i++, missile++) {
        if (missile == (void *)0)
            return;
        if (!(missile->flags & 1))
            continue;
        if (missile->purge_timer != 0)
            continue;
        if (missile->zoid_hit != 6 && !mis_vs3_kind_flag[i] && missile->hit > 1)
            continue;
        if (missile->joint == (void *)0)
            continue;
        if (missile->field_3C != (void *)0)
            continue;
        switch (missile->zoid_hit) {
        case 5:
            for (j = 0; j < 16; j++) {
                sMissileZoid1Smoke(missile, &Zoid[j]);
            }
            break;
        case 6:
            for (j = 0; j < 16; j++) {
                sMissileZoid1Mine(missile, &Zoid[j]);
            }
            break;
        default:
            if (mis_vs3_kind_flag[i]) {
                for (j = 0; j < 16; j++)
                    sMissileZoid1Mine(missile, &Zoid[j]);
            }
            if (missile->hit > 1)
                continue;
            for (j = 0; j < 16; j++) {
                if (sMissileZoid1(missile, &Zoid[j]) != 0)
                    break;
            }
            // A resolved direct hit must not debit another defensive volume.
            for (j = 0; !missile->hit && j < 100; j++) {
                weapon = &sWeapon[j];
                owner = weapon->owner;
                if (weapon->active == 0)
                    continue;
                for (k = 0; k < 12; k++) {
                    joint = weapon->inverses[k].joint;
                    if (joint == (void *)0)
                        continue;
                    if (HSD_JObjGetScaleX(joint) < 0.8)
                        continue;
                    if (sMissileAtk(missile, &weapon->inverses[k]) == 0)
                        continue;
                    if (weapon->drain && owner && owner->option_type == 1)
                        charge_shield(missile, owner);
                    break;
                }
            }
            break;
        }
        if (missile->target_missile != 0)
            sMissileMis1(missile, missile->target_missile);
        other = missileStart;
        for (m = 0; m < 200; m++, other++) {
            if (other == missile)
                continue;
            if (other == (void *)0)
                break;
            if (!(other->flags & 1))
                continue;
            if (other->joint == (void *)0)
                continue;
            if (other->purge_timer != 0)
                continue;
            if (other->field_3C != (void *)0)
                continue;
            sMissileMis1(missile, other);
        }
    }
}
#endif

#ifdef ZOIDS_PORT64
void sMissileLight_vs3(void)
{
    s32 count = 0;
    for (s32 i = 0; i < 200; ++i) {
        Missile3 *missile = &missileStart[i];
        if (missile->purge_timer == 0 && missile->joint != 0) {
            s32 show = !((missile->kind == 4 && missile->hit == 0) ||
                         missile->kind == 3);
            if (++count >= 3)
                show = 0;
            if (show && missile->light != 0)
                port_game_add_projectile_light(missile->light, 1,
                                               projectile_colors_vs3[missile->bullet] & 0xffffffu);
        }
    }
}
#endif

}
#endif /* ZOIDS_PORT64 */
