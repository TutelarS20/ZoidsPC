#include "../../port/src/port_menu_scope.h"
extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "s_disp_internal.h"
#include "../game/battle_control.h"
#ifdef ZOIDS_PORT64
#include "../../port/game/net_zoids_visual.h"
#endif
void s1pRaderMapZoid(ZoidState *zoid, s32 kind, HSD_JObj *joint)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { s1pRaderMapZoid_vs3(zoid, kind, joint); return; }
#endif
    HSD_JObj *point;
    f32 scale;
    f32 x;
    f32 z;
    HSD_JObj *child;

    if (zoid == (void *)0)
        return;
    if (zoid->joint == (void *)0)
        return;
    if (zoid->death_started != 0)
        return;
    if (zoid->option_active == 2)
        return;
    if (dspRader == NULL)
        return;
    child = GetChild(dspRader->models[0], 0, 1, -1, -1, -1);
    scale = HSD_JObjGetScaleX(joint);
    point = GetChild(dspPoint->models[0], 0, kind, -1, -1, -1);
    jobjCopyPos(child, point);
    x = zoid->position[0];
    z = zoid->position[2];
    if (point == NULL)
        return;
    HSD_JObjAddTranslationX(point, scale * (12.8 * (x / radarLen[nowStage])));
    HSD_JObjAddTranslationY(point, scale * (12.8 * (-z / radarLen[nowStage])));
    HSD_JObjSetRotationZ(point, 3.1415926 + zoid->heading);
    HSD_JObjDisp(point, 0, 7, 0);
}
#pragma dont_inline on
#undef lit_668
#define lit_668 "!(jobj->flags & JOBJ_USE_QUATERNION)"
#pragma dont_inline off
static inline void raderAddTranslationX(HSD_JObj *jobj, f32 scale, f32 v, f32 range)
{
    jobj ? (void)0 : __assert(lit_544, 1109, lit_545);
    jobj->translation.x += (f32)(scale * (12.8 * (v / range / 2.0f)));
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT))
        HSD_JObjSetMtxDirty(jobj);
}

static inline void raderAddTranslationY(HSD_JObj *jobj, f32 scale, f32 v, f32 range)
{
    jobj ? (void)0 : __assert(lit_544, 1120, lit_545);
    jobj->translation.y += (f32)(scale * (12.8 * (v / range / 2.0f)));
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT))
        HSD_JObjSetMtxDirty(jobj);
}


void s1pRaderBattleZoid(RaderCamera *camera, ZoidState *zoid, s32 kind, HSD_JObj *base)
{
    ZoidState *target;
    HSD_JObj *child;
    HSD_JObj *point;
    HSD_JObj *joint;
    Vec3 rel;
    Vec3 pos;
    f32 scale;
    f32 len;
    f32 range;
    f32 x;
    volatile f32 root;
    f32 z;
    f32 angle;
    s32 i;

    if (zoid == (void *)0)
        return;
    if (zoid->joint == (void *)0)
        return;
#ifdef ZOIDS_PORT64
    const ZbHud *hud = zb_join_hud();
    if (hud) {
        if (!(hud->radar_visible & (1u << (zoid - Zoid)))) return;
    } else
#endif
    if (zoid->death_started != 0 || (kind != 0 && zoid->option_active == 2))
        return;
    target = camera->zoid;
    if (target == (void *)0)
        return;
    if (target->joint == (void *)0)
        return;
    if (dspPoint == 0)
        return;
    if (dspRader == 0)
        return;
    child = GetChild(dspRader->models[0], 0, 1, -1, -1, -1);
    point = GetChild(dspPoint->models[0], 0, kind, -1, -1, -1);
    scale = HSD_JObjGetScaleX(base);
    jobjCopyPos(child, point);
    sMakeMatrix(point);
    joint = zoid->head_joint;
    if (joint == NULL)
        joint = zoid->bust_joint;
    if (joint == NULL)
        joint = zoid->neck_joint;
    if (joint == NULL)
        joint = zoid->hip_joint;
    if (joint == NULL)
        joint = zoid->buckle_joint;
    if (joint == NULL)
        joint = zoid->joint;
    for (i = 0; i < 3; i++) {
        (&pos.x)[i] = joint->matrix[i][3];
    }
    sCameraRela(camera, &pos, &rel);
    z = rel.z;
    x = rel.x;
    len = sqrtf(x * x + z * z, &root);
    range = target->search_range;
#ifdef ZOIDS_PORT64
    if (hud) {
        range = hud->radar_range;
        if (range <= 0) return;
    }
#endif
    if (range < len)
        return;
    if (point == NULL)
        return;
    raderAddTranslationX(point, scale, x, range);
    raderAddTranslationY(point, scale, z, range);
    angle = zoid->heading - camera->yaw;
    HSD_JObjSetRotationZ(point, angle);
    HSD_JObjDisp(point, 0, 7, 0);
}
#pragma dont_inline on
#pragma dont_inline off

void s1pRaderMap(ZoidState *zoid, HSD_JObj *joint, HSD_JObj *base)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { s1pRaderMap_vs3(zoid, joint, base); return; }
#endif
    s32 kind;
    s32 i;
    ZoidState *other;
    HSD_JObj *child;
    struct HSD_TObj *tobj;
    f32 range;
    f32 stg;
    f32 unit;
    f32 factor;
    f32 base_scale;
    f32 x;
    f32 y;
    s32 index;
    Mtx matrix;

    if (dspRader == 0)
        return;
    range = zoid->field_1EF8;
    jobjCopyPosS(joint, dspRader->models[0]);
    child = GetChild(dspRader->models[0], 0, 1, -1, -1, -1);
    index = 0;
    tobj = searchTObjN(child, &index);
    PSMTXTrans(matrix, 0.0f, 0.0f, 0.0f);
    texScrollMtx(tobj, matrix);
    jobjDisp(child);
    child = GetChild(dspRader->models[0], 0, 0, 1, 0, 0);
    stg = radarLen[nowStage];
    if (child != 0 && stg) {
        unit = 2.0 * (range / stg);
        base_scale = HSD_JObjGetScaleX(base);
        factor = 12.8 * base_scale / stg;
        if (GameMode.game_type == 2)
            factor = 2.0 * (12.8 * base_scale / stg);
        HSD_JObjSetScaleX(child, 1.0f);
        HSD_JObjSetScaleY(child, 1.0f);
        x = zoid->position[0] * factor;
        HSD_JObjSetTranslateX(child, x);
        y = -zoid->position[2] * factor;
        HSD_JObjSetTranslateY(child, y);
        HSD_JObjSetScaleX(child, unit);
        HSD_JObjSetScaleY(child, unit);
        sMakeMatrix(child);
        jobjDisp(child);
    }
    s1pRaderMapZoid(zoid, 0, base);
    for (i = 0; i < 16; i++) {
        other = &Zoid[i];
        if (zoid == other)
            continue;
        if (other->joint == (void *)0)
            continue;
        kind = zoid->slot == other->slot ? 3 : 1;
        if (zoid->distances[i] > range)
            continue;
        s1pRaderMapZoid(other, kind, base);
    }
}
#pragma dont_inline on
#pragma dont_inline off
void s1pRaderBattle(RaderCamera *camera, ZoidState *zoid, HSD_JObj *joint, HSD_JObj *base)
{
    HSD_JObj *jobjCopyPosS_target;

    ZoidState *other;
    HSD_JObj *child;
    f32 value;
    s32 i;
    s32 kind;

    if (dspRader == 0)
        return;
    {
        jobjCopyPosS_target = dspRader->models[0];
        jobjCopyPosS(joint, jobjCopyPosS_target);
    }
    sMakeMatrix(dspRader->models[0]);
    child = GetChild(dspRader->models[0], 0, 0, -1, -1, -1);
    HSD_JObjDisp(child, 0, 7, 0);
    child = GetChild(dspRader->models[0], 0, 0, 0, -1, -1);
    value = 3.1415926 + -camera->yaw;
    HSD_JObjSetRotationZ(child, value);
    HSD_JObjDisp(child, 0, 7, 0);
    s1pRaderBattleZoid(camera, zoid, 0, base);
    for (i = 0; i < 16; i++) {
        other = &Zoid[i];
        if (zoid != other && other->joint != (void *)0) {
            if (zoid->slot == other->slot)
                kind = 3;
            else
                kind = 1;
            s1pRaderBattleZoid(camera, other, kind, base);
        }
    }
}
#pragma dont_inline on

#pragma dont_inline off

void s1pSearch(SearchCamera *camera, ZoidState *zoid, HSD_JObj *joint)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { s1pSearch_vs3(camera, zoid, joint); return; }
#endif
    u16 material;
    s32 kind;
    HSD_JObj *search;
    s32 mode;
    HSD_JObj *child;
    f32 angle;
    s32 state;
    u16 polygon;
    Vec3 pos;
    GroundMask *mask;

    state = 0;
    if (dspSearch == 0)
        return;
    search = dspSearch->models[0];
    if (search == 0)
        return;
    if (zoid == 0)
        return;
    if (zoid->joint == 0)
        return;
    mode = GameMode.game_type;
    if (mode == 9)
        return;
    if (mode == 1 || mode == 4) {
        kind = mgP->kind;
        if (kind == 3 || kind == 7) {
            pos.x = (f32) * (s16 *)((u8 *)mgP + 0x3082);
            pos.z = (f32) * (s16 *)((u8 *)mgP + 0x3084);
            state = 1;
            if (*(s8 *)((u8 *)mgP + 0x321A) != 0)
                state = 0;
        }
    }
    polygon = zoid->ground_polygon;
    if (polygon != GROUND_POLYGON_NONE) {
        material = grdcPolygon[polygon].material;
        mask = &grdcMat[material];
        if ((mask->bits[0] & 6) != 0) {
            pos.x = 0.0f;
            pos.y = 0.0f;
            pos.z = 0.0f;
            state = 2;
        }
    }
    if (state == 0)
        return;
    {
        HSD_JObj *GetChild_joint = joint;
        child = GetChild(GetChild_joint, 0, state == 1 ? 9 : 13, -1, -1, -1);
    }
    if (child == 0)
        return;
    jobjCopyPosS(child, search);
    sMakeMatrix(search);
    angle = calcAng(&pos, &camera->eye);
    if (100.0f == angle)
        return;
    angle -= camera->yaw;
    child = GetChild(search, 0, 0, -1, -1, -1);
    if (child != 0)
        HSD_JObjSetRotationY(child, angle);
    jobjDispAll(search);
}
#pragma dont_inline on
void s1pRader(DispCamera *camera, ZoidState *zoid, HSD_JObj *joint)
{
    ZoidState *other;
    s32 found;
    s32 i;
    HSD_JObj *base;

    found = 0;
    base = GetChild(joint, 0, 5, -1, -1, -1);
#ifdef ZOIDS_PORT64
    if (const ZbHud *hud = zb_join_hud()) {
        if (!dspRader || !base) return;
        if (hud->radar_battle) s1pRaderBattle((RaderCamera *)camera, zoid, base, base);
        else s1pRaderMap(zoid, base, base);
        return;
    }
#endif
    s1pSearch((SearchCamera *)camera, zoid, joint);
    if (dspRader == (void *)0)
        return;
    for (i = 0; i < 16; i++) {
        other = &Zoid[i];
        if (other == zoid)
            continue;
        if (other->joint == (void *)0)
            continue;
        if (other->death_started != 0)
            continue;
        if (zoid->slot == other->slot)
            continue;
        if (zoid->distances[i] <= zoid->search_range) {
            found = 1;
            break;
        }
    }
    if (camera->half + 1 == pause && camera->pad != 0 && ((s8 *)camera->pad)[78] == 0)
        found = 0;
    if (found != 0)
        s1pRaderBattle((RaderCamera *)camera, zoid, base, base);
    else
        s1pRaderMap(zoid, base, base);
}
void s1pWeapon(WeaponCamera *camera, ZoidState *zoid, HSD_JObj *joint)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { s1pWeapon_vs3(camera, zoid, joint); return; }
#endif
    s32 idx;
    s32 num;
    s32 num2;
    s32 sel;
    HSD_JObj *frame;
    char *name;
    HSD_JObj *dst;
    s32 i;
    s32 digits[3];
    s16 icon;
    HSD_JObj *head;
    HSD_JObj *pos;
    s32 count;
    s32 k;
    s32 bullet;
    s32 icon2;

    if (dsp1p == 0)
        return;
    if (zoid->weapon_mount_count <= 0)
        return;
    sel = zoid->selected_weapon_mount;
    if (sel != -1 && zoid->weapon_mounts[sel].active == 0)
        return;
    if (sel == 19)
        sel = -1;
    if (sel == -1) {
        for (i = 0, sel = 0; i < 10; i++, sel++) {
            if (zoid->weapon_mounts[sel].active != 0)
                break;
        }
        if (i == 10)
            return;
    }
    if (joint == 0)
        return;
    head = GetChild(joint, 0, 3, -1, -1, -1);
    if (head == 0)
        return;
    frame = dsp1p->models[9];
    if (sCamNN == 2 && sCamNS == 1 && camera->half == 0)
        frame = dsp1p->models[10];
    if (frame == 0)
        return;
    jobjCopyPos(head, frame);
    sMakeMatrix(frame);
    HSD_JObjDisp(GetChild(frame, 0, -1, -1, -1, -1), 0, 7, 0);
    if (sel != -1) {
        num = sWeaponGetNumber(zoid, sel);
        count = camera->target_marker_count;
        pos = GetChild(frame, 0, 0, -1, -1, -1);
        HSD_JObjDisp(pos, 0, 7, 0);
        jobjDispAll(pos);
        pos = GetChild(frame, 0, 0, 0, -1, -1);
        dst = GetChild(dsp1p->models[12], 0, 0, count / 10 % 10, -1, -1);
        jobjCopyPos(pos, dst);
#ifdef ZOIDS_PORT64
        if (port_hud_out == 0 && !port_text_model_digit(dst,
                GetChild(dsp1p->models[12],0,0,0,-1,-1),count/10%10))
#endif
            HSD_JObjDisp(dst, 0, 7, 0);
        pos = GetChild(frame, 0, 0, 1, -1, -1);
        dst = GetChild(dsp1p->models[12], 0, 0, count % 10, -1, -1);
        jobjCopyPos(pos, dst);
#ifdef ZOIDS_PORT64
        if (port_hud_out == 0 && !port_text_model_digit(dst,
                GetChild(dsp1p->models[12],0,0,0,-1,-1),count%10))
#endif
            HSD_JObjDisp(dst, 0, 7, 0);
        pos = GetChild(frame, 0, 2, -1, -1, -1);
        icon = -1;
        if (num != -1)
            icon = Tea_partsdat[num].icon;
        if (icon >= 15 || icon < 0)
            icon = 0;
        if (icon >= 0) {
            dst = GetChild(dsp1p->models[11], 0, icon, -1, -1, -1);
            jobjCopyPos(pos, dst);
            if (zoid->weapon_mount != -1 || (vsyncN & 8))
                HSD_JObjDisp(dst, 0, 7, 0);
        }
        bullet = sWeaponGetMountBullet(zoid, sel);
        if (bullet >= 999)
            bullet = 999;
        digits[0] = bullet / 100 % 10;
        digits[1] = bullet / 10 % 10;
        digits[2] = bullet % 10;
        for (i = 0; i < 3; i++) {
            pos = GetChild(frame, 0, 4, i, -1, -1);
            dst = GetChild(dsp1p->models[12], 0, 1, digits[i], -1, -1);
            jobjCopyPos(pos, dst);
#ifdef ZOIDS_PORT64
            if (port_hud_out == 0 && !port_text_model_digit(dst,
                    GetChild(dsp1p->models[12],0,1,0,-1,-1),digits[i]))
#endif
                HSD_JObjDisp(dst, 0, 7, 0);
        }
        pos = GetChild(frame, 0, 3, -1, -1, -1);
        if (pos != 0) {
            name = 0;
            if (num != -1)
                name = Tea_partsdat[num].english_name;
#ifdef ZOIDS_PORT64
            if (port_hud_out != 0) { /* the port's interface draws the name and the digits */
                s32 n;
                port_hud_out->weapon = 1;
                port_hud_out->lock = count < 0 ? 0 : count > 99 ? 99 : count;
                port_hud_out->ammo = bullet < 0 ? 0 : bullet;
                for (n = 0; name != 0 && name[n] != 0 && n < (s32)sizeof port_hud_out->weapon_name - 1; n++)
                    port_hud_out->weapon_name[n] = name[n];
                port_hud_out->weapon_name[n] = 0;
            } else
#endif
            if (name != 0) {
                if (sCamNN == 2 && sCamNS == 1 && camera->half == 0)
                    putAscJobjLR_sp(pos, 2, name, 0, 0.0f);
                else
                    putAscJobjLR_sp(pos, 2, name, 1, 0.0f);
            }
        }
    }
    if (zoid->weapon_mount_count > 1) {
        idx = sel + 1;
        k = 0;
        for (i = 0; i < 10; i++, idx++) {
            if (idx >= 10)
                idx -= 10;
            if (idx == sel)
                return;
            if (zoid->weapon_mounts[idx].active == 0)
                continue;
            num2 = sWeaponGetNumber(zoid, idx);
            if (num2 == -1)
                continue;
            icon2 = Tea_partsdat[num2].icon;
            if (icon2 >= 15 || icon2 < 0)
                icon2 = 0;
            pos = GetChild(frame, 0, 2, k, -1, -1);
            dst = GetChild(dsp1p->models[11], 0, icon2, 0, -1, -1);
            jobjCopyPos(pos, dst);
            HSD_JObjDisp(dst, 0, 7, 0);
            k++;
        }
    }
}
#pragma dont_inline off
void s1pTarget(CameraState2 *camera, ZoidState *zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { s1pTarget_vs3(camera, zoid); return; }
#endif
    s32 j;
    HSD_JObj *digit;
    HSD_JObj *bar;
    HSD_JObj *lock0;
    HSD_JObj *lock1;
    HSD_JObj *lock2;
    s32 flags;
    ZoidState *other;
    HSD_JObj *joint;
    s32 i;
    s32 health;
    s32 visible;
    s32 slot;
    s32 pt[2];
    f32 pos[3];
    char buf[12];
    f32 x;
    f32 y;
    f32 ratio;

    if (dsp1p == NULL)
        return;
    slot = zoid->slot;
    lock0 = GetChild(dsp1p->models[14], 0, 0, -1, -1, -1);
    lock1 = GetChild(dsp1p->models[14], 0, 1, -1, -1, -1);
    lock2 = GetChild(dsp1p->models[14], 0, 2, -1, -1, -1);
    bar = dsp1p->models[16];
    for (i = 0; i < 16; i++) {
        other = &Zoid[i];
        if (other->joint == (void *)0)
            continue;
        if (other == zoid)
            continue;
        if (slot == other->slot)
            continue;
        joint = other->camera_joint;
        flags = 0;
        for (j = 0; j < 3; j++)
            pos[j] = joint->matrix[j][3];
        visible = sCameraPt2d(camera, (Vec3 *)pos, pt);
        if (visible == 0)
            continue;
        if (zoid->attack_in_range[i] == 1)
            flags |= 4;
        if (other->field_1E50 != 0)
            flags = 0;
        x = (pt[0] - 320) / 10.0;
        y = (240 - pt[1]) / 10.0;
        if (other->stel_state == 2)
            flags = 0;
        if (flags != 0) {
            HSD_JObjSetTranslateX(lock0, x);
            HSD_JObjSetTranslateY(lock0, y);
            HSD_JObjSetTranslateX(lock1, x);
            HSD_JObjSetTranslateY(lock1, y);
            HSD_JObjSetTranslateX(lock2, x);
            HSD_JObjSetTranslateY(lock2, y);
            if (flags & 1)
                jobjDisp(lock0);
            if (flags & 2)
                jobjDisp(lock1);
            if (flags & 4)
                jobjDisp(lock2);
        }
        health = other->health;
        if (other->health_bar_timer != 0) {
            HSD_JObj *child;
            HSD_JObjSetTranslateX(bar, 2.0f + x);
            HSD_JObjSetTranslateY(bar, y - 2.0f);
            ratio = (f32)health / (f32)other->max_health;
            child = GetChild(bar, 0, 1, -1, -1, -1);
            HSD_JObjSetScaleX(child, ratio);
            sMakeMatrix(bar);
            jobjDispAll(bar);
            if (health > 9999)
                health = 9999;
            sprintf(buf, "%04d", health);
            for (j = 0; j < 4; j++) {
                digit = GetChild(dsp1p->models[12], 0, 0, buf[j] - '0', -1, -1);
                jobjCopyPos(GetChild(bar, 0, 0, j, -1, -1), digit);
#ifdef ZOIDS_PORT64
                if (port_text_model_digit(digit,GetChild(dsp1p->models[12],0,0,0,-1,-1),buf[j]-'0'))
                    continue;
#endif
                jobjDispAll(digit);
            }
            putAscJobj(GetChild(bar, 0, 0, 4, -1, -1), 0, (digit = bar, digit = dsp1p->models[12], (char *)&Tea_zoiddat[other->type]));
        }
    }
}
#pragma dont_inline on
#undef lit_1054
#define lit_1054 "%04d"

#pragma dont_inline off

void s1pWp1TgtStraight(WeaponCamera *camera, StraightWeapon *weapon, f32 distance)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { s1pWp1TgtStraight_vs3(camera, weapon, distance); return; }
#endif
    s32 i;
    HSD_JObj *jobj;
    HSD_JObj *target_joint;
    HSD_JObj *normal;
    HSD_JObj *lock;
    ZoidState *target;
    ZoidState *owner;
    f32 x;
    f32 y;
    s32 b;
    s32 a;
    Vec3 position;
    s32 pt[2];
    s32 slot;
    f32 diff;

    if (dsp1p == 0)
        return;
    if (weapon == (void *)0)
        return;
    if (weapon->active == 0)
        return;
    owner = weapon->owner;
    target_joint = 0;
    target = 0;
    b = weapon->field_14;
    a = weapon->field_0C;
    if (owner->target_pending != 0)
        target = &Zoid[owner->target_slot];
    if (target != 0)
        target_joint = target->camera_joint;
    slot = *(s32 *)((u8 *)weapon->archive + (weapon->field_14 << 2) + 0x3c);
    if (sWeaponGetBarrel(weapon, &position, distance) == 0)
        return;
    if (sCameraPt2d((CameraState2 *)camera, &position, pt) == 0)
        return;
    normal = GetChild(dsp1p->models[14], 0, 3, -1, -1, -1);
    lock = GetChild(dsp1p->models[14], 0, 1, -1, -1, -1);
    x = (pt[0] - 320) / 10.0;
    y = (240 - pt[1]) / 10.0;
    jobj = normal;
    if (target_joint != 0) {
        for (i = 0; i < 3; i++) {
            diff = target_joint->matrix[i][3] - (&position.x)[i];
            if (fabsf(&diff) > 5.0f)
                break;
        }
        if (i == 3)
            jobj = lock;
    }
    if (weapon->range < distance)
        jobj = normal;
    if (jobj == lock)
        camera->target_marker_count++;
    HSD_JObjSetTranslateX(jobj, x);
    HSD_JObjSetTranslateY(jobj, y);
    jobjDisp(jobj);
}
#pragma dont_inline on
#pragma dont_inline off
void s1pWp1TgtParabola(WeaponCamera *camera, ParabolaWeapon *weapon, f32 distance)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { s1pWp1TgtParabola_vs3(camera, weapon, distance); return; }
#endif
    register s32 i;
    HSD_JObj *jobj;
    HSD_JObj *target_joint;
    ZoidState *owner;
    HSD_JObj *normal;
    HSD_JObj *lock;
    ZoidState *target;
    f32 x;
    f32 y;
    s32 b;
    s32 a;
    Vec3 position;
    f32 tpos[3];
    s32 pt[2];
    s32 slot;
    volatile f32 root;
    f32 diff;

    if (dsp1p == 0)
        return;
    if (weapon == (void *)0)
        return;
    if (weapon->active == 0)
        return;
    owner = weapon->owner;
    target_joint = 0;
    target = 0;
    b = weapon->field_14;
    a = weapon->field_0C;
    if (owner != 0) {
        if (owner->target_pending != 0)
            target = &Zoid[owner->target_slot];
    }
    if (target != 0)
        target_joint = target->camera_joint;
    if (target_joint != 0) {
        for (i = 0; i < 3; i++)
            tpos[i] = target_joint->matrix[i][3];
        x = tpos[0] - weapon->archive->models[0]->matrix[0][3];
        y = tpos[2] - weapon->archive->models[0]->matrix[2][3];
        distance = sqrtf(x * x + y * y, &root);
    }
    slot = *(s32 *)((u8 *)weapon->archive + (weapon->field_14 << 2) + 0x3c);
    if (sWeaponGetBarrelParabola(weapon, &position, distance) == 0)
        return;
    if (sCameraPt2d((CameraState2 *)camera, &position, pt) == 0)
        return;
    normal = GetChild(dsp1p->models[14], 0, 3, -1, -1, -1);
    lock = GetChild(dsp1p->models[14], 0, 1, -1, -1, -1);
    x = (pt[0] - 320) / 10.0;
    y = (240 - pt[1]) / 10.0;
    jobj = normal;
    if (target_joint != 0) {
        for (i = 0; i < 3; i++) {
            diff = target_joint->matrix[i][3] - (&position.x)[i];
            if (fabsf(&diff) > 5.0f)
                break;
        }
        if (i == 3)
            jobj = lock;
    }
    if (jobj == lock)
        camera->target_marker_count++;
    HSD_JObjSetTranslateX(jobj, x);
    HSD_JObjSetTranslateY(jobj, y);
    jobjDisp(jobj);
}
#pragma dont_inline on

#pragma dont_inline off
void s1pWp1TgtHome(WeaponCamera *camera, HomeWeapon *weapon)
{
    // Drawing a subset of cooperative views must not change missile targets.
    const bool clear_markers = !zb_capturing_sights() && !battle_has_coop_roster();
    HSD_JObj *normal;
    HSD_JObj *lock;
    HSD_JObj *jobj;
    HomeMarker *marker;
    ZoidState *target;
    void *source;
    s32 i;
    s32 b;
    s32 a;
    s32 pt[2];
    f32 x;
    f32 y;

    if (dsp1p == 0)
        return;
    if (weapon == (void *)0)
        return;
    if (weapon->active == 0)
        return;
    b = weapon->field_14;
    a = weapon->field_0C;
    normal = GetChild(dsp1p->models[14], 0, 0, -1, -1, -1);
    lock = GetChild(dsp1p->models[14], 0, 1, -1, -1, -1);
    for (i = 0; i < weapon->marker_count; i++) {
        marker = &weapon->markers[i];
        if (marker->joint == (void *)0)
            continue;
        target = marker->target;
        source = marker->source;
        if (target == 0 && source == 0 && marker->field_20 == -1)
            continue;
        if (target != 0 && target->joint != 0 && target->stel_state == 2) {
            if (clear_markers) marker->joint = 0;
            continue;
        }
        if (target != 0 && target->joint != 0 && weapon->owner != 0 && weapon->owner->distances[target->index] > weapon->range) {
            if (clear_markers) marker->joint = 0;
            continue;
        }
        if (sCameraPt2d((CameraState2 *)camera, (Vec3 *)marker, pt) == 0) {
            if (marker->locked && clear_markers) marker->joint = 0;
            continue;
        }
        if (zb_record_sight(pt[0], pt[1], marker->locked ? 1 : 0)) continue;
        jobj = normal;
        if (marker->locked != 0) {
            camera->target_marker_count++;
            jobj = lock;
        }
        x = (pt[0] - 320) / 10.0;
        y = (240 - pt[1]) / 10.0;
        HSD_JObjSetTranslateX(jobj, x);
        HSD_JObjSetTranslateY(jobj, y);
        jobjDisp(jobj);
    }
}
#pragma dont_inline on

void s1pWpTgt_(WeaponCamera *disp, ZoidState *zoid, s32 mount)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { s1pWpTgt__vs3(disp, zoid, mount); return; }
#endif
    u8 target_slot;
    s32 i;
    TgtWeapon *weapon;
    f32 distance;
    s32 slot;
    s32 index;

    WeaponMount *wm = &zoid->weapon_mounts[mount];
    if (wm->active == 0)
        return;
    distance = 0.0f;
    target_slot = zoid->target_slot;
    target_slot = target_slot;
    if (zoid->target_slot == -1)
        zoid->target_pending = 0;
    if (zoid->target_pending != 0)
        distance = zoid->distances[zoid->target_slot];
    for (i = 0; i < 4; i++) {
        if (wm->entries[i].active == 0)
            continue;
        slot = wm->entries[i].slot;
        if (slot == -1)
            continue;
        index = zoid->weapon_slots[slot].weapon;
        if (index == -1)
            continue;
        weapon = &sWeapon[index];
        if (weapon->kind == 0)
            s1pWp1TgtStraight(disp, (StraightWeapon *)weapon, distance);
        if (weapon->kind == 1)
            s1pWp1TgtHome(disp, (HomeWeapon *)weapon);
        if (weapon->kind == 2)
            s1pWp1TgtParabola(disp, (ParabolaWeapon *)weapon, distance);
    }
}
void s1pWpTgt(DispCamera *camera, ZoidState *zoid)
{
    s32 i;

    ((WeaponCamera *)camera)->target_marker_count = 0;
    if (zoid == (void *)0)
        return;
    if (zoid->joint == (void *)0)
        return;
    if (zoid->death_started != 0)
        return;
#ifdef ZOIDS_PORT64
    // The joining player's local simulation does not drive weapon selection.
    if (PORT_IS_VS3) {
        if (const ZbHud *hud = zb_join_hud()) {
            if (!dsp1p || !dsp1p->models[14]) return;
            for (int j = 0; j < hud->sight_count; ++j) {
                const ZbSight &sight = hud->sights[j];
                HSD_JObj *ring = GetChild(dsp1p->models[14], 0, sight.model, -1, -1, -1);
                if (!ring) continue;
                if (sight.model == 1) ++((WeaponCamera *)camera)->target_marker_count;
                HSD_JObjSetTranslateX(ring, (sight.x - 320) / 10.f);
                HSD_JObjSetTranslateY(ring, (240 - sight.y) / 10.f);
                jobjDisp(ring);
            }
            return;
        }
    }
#endif
    if (zoid->weapon_mount == -1)
        return;
    if (zoid->selected_weapon_mount == -1)
        return;
    if (zoid->selected_weapon_mount != zoid->weapon_mount)
        return;
    if (zoid->selected_weapon_mount == WEAPON_MOUNT_SUPER_ATTACK && zoid->field_12F0 == 0) {
        for (i = 0; i < 10; i++)
            s1pWpTgt_((WeaponCamera *)camera, zoid, i);
    } else {
        s1pWpTgt_((WeaponCamera *)camera, zoid, zoid->selected_weapon_mount);
    }
}

#ifdef ZOIDS_PORT64
// The host runs the same HUD pass for each remote camera on the game thread.
// Collect projected markers instead of drawing into the host viewport.
static ZbHud *sight_output;
bool zb_capturing_sights(void) { return sight_output != nullptr; }

bool zb_record_sight(int x, int y, int model)
{
    if (!sight_output) return false;
    if (sight_output->sight_count < 80 && x >= -32768 && x <= 32767 && y >= -32768 && y <= 32767)
        sight_output->sights[sight_output->sight_count++] = {(short)x, (short)y, (short)model};
    return true;
}

void zb_capture_sights(int slot, void *camera, ZbHud *out)
{
    if (!camera || (unsigned)slot >= 16) return;
    auto *cam = (WeaponCamera *)camera;
    const int saved = cam->target_marker_count;
    sight_output = out;
    s1pWpTgt((DispCamera *)camera, &Zoid[slot]);
    sight_output = nullptr;
    for (int i = 0; i < out->sight_count; ++i)
        if (out->sights[i].model == 1) ++out->lock_count;
    cam->target_marker_count = saved;
}
#endif

void s1pTimer(HSD_JObj *joint)
{
    HSD_JObj *child;
    s32 time;
    HSD_JObj *from;
    HSD_JObj *timer;
    HSD_JObj *to;
    s32 i;
    s32 digit[4];

    s32 ticks = gameTime;
#ifdef ZOIDS_PORT64
    if (const ZbHud *hud = zb_join_hud()) ticks = hud->timer;
#endif
    if (ticks <= 0)
        return;
    if (dsp1p == 0)
        return;
    if (joint == 0)
        return;
    child = GetChild(joint, 0, 8, -1, -1, -1);
    if (child == 0)
        return;
    timer = dsp1p->models[13];
    if (timer == 0)
        return;
    jobjCopyPos(child, timer);
    time = ticks / 60;
    digit[3] = time % 10;
    time = time / 10;
    digit[2] = time % 6;
    time = time / 6;
    digit[1] = time % 10;
    time = time / 10;
    digit[0] = time % 6;
    time = time / 6;
    if (ticks == 1800) {
        onTime = 1;
        if (ticks != 0)
            SetAnimArc2(dsp1p, 13, 1);
    }
    if (ticks <= 1800 && onTime == 0) {
        onTime = 1;
        if (ticks != 0)
            SetAnimArc2(dsp1p, 13, 1);
    }
    jobjAnim(timer);
    HSD_JObjDisp(GetChild(timer, 0, -1, -1, -1, -1), 0, 7, 0);
    for (i = 0; i < 4; i++) {
        from = GetChild(timer, 0, 13 - i, -1, -1, -1);
        to = GetChild(timer, 0, digit[i], -1, -1, -1);
        jobjCopyPos(from, to);
#ifdef ZOIDS_PORT64
        if (!PORT_IS_VS3 && port_text_model_digit(to,GetChild(timer,0,0,-1,-1,-1),digit[i]))
            continue;
#endif
        HSD_JObjDisp(to, 0, 7, 0);
    }
}
#pragma dont_inline off
}
