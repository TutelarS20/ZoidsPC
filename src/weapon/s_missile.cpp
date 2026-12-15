extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "s_missile_internal.h"
#pragma force_active on
ModelArchive *missileFile[130];
Missile3 missileStart[200];
#pragma force_active off
ModelArchive *sMissileLoad(s32 index, BulletDat *name)
{
    void *data;
    s32 size;
    ModelArchive *result;
    data = binB2(missBinB2, index, &size);
    if (data == 0) {
        return 0;
    }
    result = LoadArc2B(data, size, name);
    return result;
}
void sMissilePrologueU(s32 usb)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { sMissilePrologueU_vs3(usb); return; }
#endif
    s32 i;

    if (usbForce != 0) {
        usb = 1;
    }
    missBinB2 = sReadFileU("missile/am.b", usb);
    if (missBinB2 != 0) {
        ZeroMemory(missileStart, sizeof(missileStart));
        ZeroMemory(missileFile, sizeof(missileFile));
        for (i = 0; i < 130; i++) {
            missileFile[i] = sMissileLoad(i, &Tea_bulletdat[i]);
        }
    }
}
#undef lit_385
#define lit_385 "missile/am.b"

void sMissilePrologue(void)
{
    sMissilePrologueU(0);
}

void sMissileEpilogue(void)
{
    s32 i;

    for (i = 0; i < 130; i++) {
        if (missileFile[i] != 0) {
            PurgeArc2(missileFile[i]);
        }
        missileFile[i] = 0;
    }
    if (missBinB2 != 0) {
        free(missBinB2);
    }
    missBinB2 = 0;
}
#pragma dont_inline off
#pragma push
#pragma auto_inline off
static inline f32 HSD_AObjGetCurrFrame(HSD_AObj *aobj)
{
    aobj ? (void)0 : __assert("aobj.h", 149, "aobj");
    return aobj->current_frame;
}

s32 sAObjAnimeAll(HSD_JObj *joint)
{
    HSD_AObj *aobj;
    f32 frame;
    u32 flags;

    if (joint == (void *)0)
        return 0;
    aobj = getAnimAobj(joint);
    if (aobj == (void *)0)
        return 0;
    frame = HSD_AObjGetCurrFrame(aobj);
    HSD_JObjAnimAll(joint);
    flags = HSD_AObjGetFlags(aobj);
    if (!(flags & AOBJ_REWINDED))
        return 0;
    setAnimFrame(joint, frame);
    setAnimRate(joint, 0.0f);
    return 1;
}
#pragma pop
#pragma dont_inline on
#undef lit_662
#define lit_662 "aobj.h"
#undef lit_663
#define lit_663 "aobj"
void sMissileSetAnim(Missile3 *missile, s32 selected)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { sMissileSetAnim_vs3(missile, selected); return; }
#endif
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
}
#pragma force_active on
void *missBinB2;
s32 misALL;
s32 nowMJ;
#pragma force_active off
#pragma dont_inline off
#pragma auto_inline off
void sMissileSet(MisZoid3 *owner, MisZoid3 *target_zoid, Missile3 *target_missile, s32 lock, MisMtx mtx, s32 bullet, s32 extra_damage)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { sMissileSet_vs3(owner, target_zoid, target_missile, lock, mtx, bullet, extra_damage); return; }
#endif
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
    missile->hit_ground = 0;
    missile->bullet = bullet;
    missile->kind = Tea_bulletdat[bullet].kind;
    missile->zoid_hit = Tea_bulletdat[bullet].zoid_hit;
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
    PSMTXRotRad(rot, 'X', 3.1415926 * (2.0f * HSD_Randf()));
    PSMTXConcat(missile->matrix, rot, missile->matrix);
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
        s32 procs[6] = { 6, 4, 7, 8, 9, 4 };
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
    sEffectSet(Tea_bulletdat[missile->bullet].fire_effect, 1, 0, missile->joint, 0);
    {
        s32 se_index = Tea_bulletdat[bullet].se;
        se = -1;
        if (se_index >= 0)
            se = SE_TableList[se_index];
    }
    missile->se = se;
    if (sLightMis != 0) {
        missile->light = LoadArc2Light(sEfctLight, cc + 1);
        cc++;
        if (cc >= 3)
            cc = 0;
    }
}
#pragma dont_inline on
#undef lit_790
#define lit_790 "beem_joint"
#undef lit_791
#define lit_791 "to_beem_joint"
#undef lit_792
#define lit_792 "to_to_beem_joint"
#undef lit_793
#define lit_793 "to_to_to_beem_joint"
#undef lit_794
#define lit_794 "to_to_to_to_beem_joint"
#undef lit_795
#define lit_795 "to_to_to_to_to_beem_joint"
#undef lit_796
#define lit_796 "to_to_to_to_to_to_beem_joint"
#undef lit_797
#define lit_797 "a_1_joint"
#undef lit_799
#define lit_799 "jobj.h"
#undef lit_800
#define lit_800 "jobj"
#pragma dont_inline off
static inline f32 sqrt3(f32 x, volatile f32 *y)
{
    f64 guess;
    if (x > 0.0f) {
        guess = __frsqrte(x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        *y = x * guess;
        return *y;
    }
    return x;
}

void sMissileFire(MisZoid3 *owner, MisZoid3 *target_zoid, Missile3 *target_missile, s32 lock, MisMtx matrix, s32 bullet, s32 extra_damage)
{
    f32 copy[3][4];
    s32 i;
    s32 j;
    f32 length;
    volatile f32 root;

    for (i = 0; i < 3; i++) {
        for (j = 0; j < 4; j++)
            copy[i][j] = matrix[i][j];
    }
    length = sqrt3(matrix[1][0] * matrix[1][0] + matrix[0][0] * matrix[0][0] + matrix[2][0] * matrix[2][0], &root);
    for (i = 0; i < 3; i++)
        copy[i][0] = matrix[i][0] / length;
    sMissileSet(owner, target_zoid, target_missile, lock, copy, bullet, extra_damage);
}
#pragma dont_inline on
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

void sMissilePurge(Missile3 *missile)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { sMissilePurge_vs3(missile); return; }
#endif
    HSD_Obj *obj;

    if (missile != (void *)0 && missile->flags != 0) {
        misALL--;
        if (missile->joint != 0) {
            setAnimRate(missile->joint, 0.0f);
            HSD_JObjRemoveAnimAll(missile->joint);
            jobjUnrefAll(missile->joint);
            missile->joint = 0;
        }
        if (missile->se_playing != 0) {
            missile->se_playing = 0;
        }
        if (missile->light != 0) {
            obj = (HSD_Obj *)missile->light;
            if (obj != 0) {
                if (ref_DEC(obj)) {
                    if (obj != 0) {
                        ((HSD_Class *)obj)->class_info->release((HSD_Class *)obj);
                        ((HSD_Class *)obj)->class_info->destroy((HSD_Class *)obj);
                    }
                }
            }
        }
        missile->light = 0;
        missile->flags = 0;
    }
}
#pragma dont_inline on

void sMissilePurgeAll(void)
{
    s32 i;
    Missile3 *missile = missileStart;
    for (i = 0; i < 200; i++, missile++) {
        sMissilePurge(missile);
    }
}

#undef lit_1047
#define lit_1047 "F\x1c@"

void sMissileMove(void)
{
    s32 i;
    Missile3 *missile = missileStart;

    for (i = 0; i < 200; i++, missile++) {
        if (missile->flags & 1) {
            sMove(missile);
            sHitOn(missile);
            sAtack(missile);
        }
    }
    missile = missileStart;
    for (i = 0; i < 200; i++, missile++) {
        if ((missile->flags & 1) && missile->purge_timer != 0) {
            missile->purge_timer++;
            if (missile->purge_timer > 5) {
                sMissilePurge(missile);
            }
        }
    }
}
void sMissileDisp(void)
{
    Missile3 *missile;
    s32 i;

    nowMX = 0;
    missile = missileStart;
    for (i = 0; i < 200; i++, missile++) {
        if ((missile->flags & 1) && missile->purge_timer == 0 && missile->joint != (void *)0) {
            nowMX++;
            HSD_JObjDispAll(missile->joint, 0, 7, 0);
        }
    }
    if (nowMX > misMAX) {
        misMAX = nowMX;
    }
}
#pragma dont_inline off
f32 sMisZdAng(MisZoid3 *zoid, f32 *angle)
{
    Missile3 *missile;
    Missile3 *best;
    MisZoid3 *target;
    f32 nearest;
    f32 length;
    f32 delta;
    f32 sum;
    f32 result;
    s32 i;
    s32 k;
    Vec3 point;
    volatile f32 root;

    nearest = -1.0f;
    best = 0;
    if (zoid == (void *)0)
        return nearest;
    if (zoid->joint == (void *)0)
        return nearest;
    missile = missileStart;
    for (i = 0; i < 200; i++, missile++) {
        if (!(missile->flags & 1))
            continue;
        if (missile->purge_timer != 0)
            continue;
        if (missile->zoid_hit != 6 && missile->hit != 0)
            continue;
        if (missile->joint == (void *)0)
            continue;
        if (missile->field_3C != (void *)0)
            continue;
        target = missile->target_zoid;
        if (missile->zoid_hit != 6) {
            if (target == (void *)0)
                continue;
            if (target->joint == (void *)0)
                continue;
            if (target != zoid)
                continue;
        }
        sum = 0.0f;
        for (k = 0; k < 3; k++) {
            delta = zoid->position[k] - missile->matrix[k][3];
            sum += delta * delta;
        }
        length = sqrt4(sum, &root);
        if (nearest > length || -1.0f == nearest) {
            nearest = length;
            best = missile;
        }
    }
    if (angle == (void *)0 || best == (void *)0 || -1.0f == nearest)
        return nearest;
    for (k = 0; k < 3; k++)
        (&point.x)[k] = best->joint->matrix[k][3];
    result = ZoidCalcAngle(zoid, &point);
    *angle = result;
    return nearest;
}
#pragma dont_inline on
f32 sMisZd(MisZoid3 *zoid)
{
    return sMisZdAng(zoid, 0);
}
void sMissileLight(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { sMissileLight_vs3(); return; }
#endif
    s32 hidden = 0;
    s32 i;
    s32 count;
    Missile3 *missile = missileStart;
    s32 show;

    i = 0;
    count = 0;
    for (; i < 200; missile++, i++) {
        if (missile == (void *)0) {
            return;
        }
        if (missile->purge_timer == 0 && missile->joint != (void *)0) {
            show = 1;
            if (missile->kind == 4 && missile->hit == 0) {
                show = 0;
            }
            if (missile->kind == 3) {
                show = 0;
            }
            if (hidden != 0) {
                show = 0;
            } else {
                count++;
            }
            if (count >= 3) {
                show = 0;
            }
            if (show != 0) {
                HSD_LObjAddCurrent(missile->light);
            }
        }
    }
}
#pragma force_active on
s32 misMAX;
s32 nowMX;
s32 sLightMis = 1;
#pragma force_active off
}
