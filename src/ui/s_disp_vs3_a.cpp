#ifdef ZOIDS_PORT64
#include "../../port/src/port_menu_scope.h"
extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "types.h"
#include "s_disp_vs3_internal.h"
#include "../../port/src/net_internal.h"
#include "../../port/src/net_zoids.h"
#include "../../port/game/net_zoids_visual.h"

extern void SetAnimArc2(ModelArchive *archive, s32 model, s32 selected);
extern s32 usbForce;
extern void port_zoid_name(char *dst, int capacity, int id);
extern ModelArchive *LoadArc2_(char *name, s32 flag);
extern HSD_JObj *CopyJoint2(ModelArchive *archive, s32 model);
extern void sDispLoadPartsOrder(void);
extern void sDispLoadPartsWarn(void);
extern void sDispLoadPartsPause(void);
extern void jobjUnrefAll(HSD_JObj *joint);
extern HSD_JObj *GetChild(HSD_JObj *joint, s32 first, s32 second, s32 third, s32 fourth, s32 fifth);
extern void HSD_JObjDisp(HSD_JObj *joint, void *a, s32 b, s32 c);
extern void HiddenPartsAll(HSD_JObj *joint, s32 hidden);
extern u64 dspFileA[8];
extern u64 dspFileGrid[8];
void sDispPurgePartsWarn(void);
void sDispPurgePartsOrder(void);
void s1pWp1TgtStraight(WeaponCamera *camera, StraightWeapon *weapon, f32 distance);
void s1pWp1TgtHome(WeaponCamera *camera, HomeWeapon *weapon);
void s1pWp1TgtParabola(WeaponCamera *camera, ParabolaWeapon *weapon, f32 distance);

#ifdef ZOIDS_PORT64
void sDispLoadParts_vs3(s32 mode, s32 flag)
{
    char radar[104];
    char partner[256];

    dspRader = 0;
    dsp1p = 0;
    onTime = 0;
    dspPos00 = 0;
    dspJobjEx3[0] = 0;
    dspJobjEx3[1] = 0;
    dspJobjEx3[2] = 0;
    dspJobjEx3[3] = 0;
    anmFilter[0] = -1;
    anmFilter[1] = -1;
    anmFilter[2] = -1;
    anmFilter[3] = -1;
    anmFilter[4] = -1;
    dspPartnerMsg = -1;
    dspPartnerMsgV = -1;
    dspPartnerMsgM = -1;
    dspPartnerMsgB = -1;
    dspPartnerMsgA = 0;
    dspPartnerMsgF = 0;
    dspPartnerMsgTm2 = 0;
    if (usbForce != 0)
        flag = 1;
    if (mode == 1 && Zoid[2].joint != 0 && Zoid[0].slot == Zoid[2].slot) {
        sprintf(partner, "chara/bp/bp%03d.dat", Zoid[2].person);
        dspPartner = LoadArc2_(partner, flag);
        SetAnimArc2(dspPartner, 0, 0);
        sDispLoadPartsOrder();
    }
    dspPos00 = LoadArc2_("disp/position00.dat", flag);
    if (sCamNN == 1)
        dspScope = LoadArc2_("disp/scope.dat", flag);
    if (sCamNN == 2) {
        if (sCamNS == 0)
            dspScope = LoadArc2_("disp/scope_01.dat", flag);
        else
            dspScope = LoadArc2_("disp/scope_02.dat", flag);
    }
    dspPoint = LoadArc2_("disp/point.dat", flag);
    if (dspPos00 != 0) {
        dsp1p = LoadArc2_("disp/interface.dat", flag);
        onTime = 0;
    }
    sprintf(radar, "disp/radar%02d.dat", nowStage);
    dspRader = LoadArc2_(radar, flag);
    dspSearch = LoadArc2_("disp/search.dat", flag);
    for (s32 i = 0; i < 4; ++i) {
        dspAnmEx3n[i] = -1;
        dspAnmEx3[i] = sCamNN == 4 ? 20 : (i == 1 && sCamNN == 2 && sCamNS == 1 ? 4 : 3);
        dspJobjEx3[i] = CopyJoint2(dsp1p, dspAnmEx3[i]);
    }
    menuRet = 0;
    PSMTXTrans(dspMtx, 0.0f, 0.0f, 0.0f);
    sDispLoadPartsWarn();
    sDispLoadPartsPause();
    if (GameMode.game_type == 9 && dspDemoPress == 0)
        dspDemoPress = LoadArc2("disp/demo_press.dat");
}
#endif

#ifdef ZOIDS_PORT64
void sDispPurgePartsGame_vs3(void)
{
    // VS3: unsure: the decompiler's last two null checks reference adjacent
    // entries; check the actual joint being released to avoid leaking it.
    for (s32 i = 0; i < 4; ++i) {
        if (dspJobjEx3[i] != 0) jobjUnrefAll(dspJobjEx3[i]);
        dspJobjEx3[i] = 0;
    }
    if (dspSearch != 0) PurgeArc2(dspSearch);
    dspSearch = 0;
    if (dspRader != 0) PurgeArc2(dspRader);
    dspRader = 0;
    if (dsp1p != 0) PurgeArc2(dsp1p);
    dsp1p = 0;
    if (dspPartner != 0) PurgeArc2(dspPartner);
    dspPartner = 0;
    if (dspPoint != 0) PurgeArc2(dspPoint);
    dspPoint = 0;
    if (dspScope != 0) PurgeArc2(dspScope);
    dspScope = 0;
    sDispPurgePartsWarn();
    sDispPurgePartsPause();
    sDispPurgePartsOrder();
}
#endif

#ifdef ZOIDS_PORT64
void s1pZdHP_vs3(DispCamera *camera, ZoidState *zoid, ModelArchive *display, HSD_JObj *parent)
{
    HSD_JObj *child;
    HSD_JObj *bar;
    HSD_JObj *target;
    f32 ratio;
    s32 danger;

    if (parent != 0) {
        child = GetChild(parent, 0, 1, -1, -1, -1);
        if (child != 0) {
            target = display->models[1];
            if (sCamNN == 2 && sCamNS == 1 && camera->half == 1) {
                target = display->models[2];
            }
            if (sCamNN == 4)
                target = display->models[19];
            if (target != 0) {
                jobjCopyPosS(child, target);
                if (const ZbHud *hud = zb_join_hud()) {
                    ratio = (f32)hud->hp / hud->max_hp;
                } else {
                    if (zoid->max_health <= 0) zoid->max_health = 100;
                    ratio = (f32)zoid->health / (f32)zoid->max_health;
                }
                if (ratio < 0.3) {
                    danger = 1;
                } else {
                    danger = 0;
                }
                HSD_JObjDisp(GetChild(target, 0, danger, -1, -1, -1), 0, 7, 0);
                bar = GetChild(target, 0, danger, 0, -1, -1);
                HSD_JObjSetScaleX(bar, ratio);
                HSD_JObjDisp(bar, 0, 7, 0);
                HSD_JObjDisp(GetChild(target, 0, danger, 1, -1, -1), 0, 7, 0);
            }
        }
    }
}
#endif

#ifdef ZOIDS_PORT64
void s1pRaderMapZoid_vs3(ZoidState *zoid, s32 kind, HSD_JObj *joint)
{
    HSD_JObj *point;
    f32 scale;
    f32 x;
    f32 z;
    HSD_JObj *child;

    if (zoid == (void *)0)
        return;
    if (zoid->joint == (void *)0)
        return;
    if (const ZbHud *hud = zb_join_hud()) {
        if (!(hud->map_visible & (1u << (zoid - Zoid)))) return;
    } else if (zoid->death_started != 0 || zoid->option_active == 2) {
        return;
    }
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
    HSD_JObjAddTranslationX(point, scale * (12.8 * (x / Stg.radius)));
    HSD_JObjAddTranslationY(point, scale * (12.8 * (-z / Stg.radius)));
    HSD_JObjSetRotationZ(point, 3.1415926 + zoid->heading);
    HSD_JObjDisp(point, 0, 7, 0);
}
#endif

#ifdef ZOIDS_PORT64
void s1pRaderMap_vs3(ZoidState *zoid, HSD_JObj *joint, HSD_JObj *base)
{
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
    const ZbHud *hud = zb_join_hud();
    range = hud ? hud->map_range : zoid->field_1EF8;
    jobjCopyPosS(joint, dspRader->models[0]);
    child = GetChild(dspRader->models[0], 0, 1, -1, -1, -1);
    index = 0;
    tobj = searchTObjN(child, &index);
    PSMTXTrans(matrix, 0.0f, 0.0f, 0.0f);
    texScrollMtx(tobj, matrix);
    jobjDisp(child);
    child = GetChild(dspRader->models[0], 0, 0, 1, 0, 0);
    stg = Stg.radius;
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
        if (hud ? !(hud->map_visible & (1u << i)) : !(zoid->distances[i] <= range))
            continue;
        s1pRaderMapZoid(other, kind, base);
    }
}
#endif

#ifdef ZOIDS_PORT64
extern s32 gameStartF;
extern void getWarn(f32 *position, f32 *out);
void s1pSearch_vs3(SearchCamera *camera, ZoidState *zoid, HSD_JObj *joint)
{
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
    if (mode == 9 || gameStartF != 0)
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
            getWarn(zoid->position, &pos.x);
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
#endif

#ifdef ZOIDS_PORT64
void s1pWeapon_vs3(WeaponCamera *camera, ZoidState *zoid, HSD_JObj *joint)
{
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
    if (zoid == 0)
        return;
    const ZbHud *hud = zb_join_hud();
    if ((hud ? hud->mount_count : zoid->weapon_mount_count) <= 0)
        return;
    sel = hud ? hud->selected : zoid->selected_weapon_mount;
    if (hud && (sel < 0 || sel >= 20 || !zoid->weapon_mounts[sel].active))
        return;
#ifdef ZOIDS_PORT64
    if (net_mission() == 21 && net_role() != NET_OFF &&
        GameMode.game_type == 4) {
        /* Fail closed until the official per-role HUD view is wired (10f). */
        if (sel < -1 || sel >= 20)
            return;
        if (sel >= 0 && !zoid->weapon_mounts[sel].active)
            return;
    } else
#endif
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
    if (GameMode.game_type == 5)
        frame = dsp1p->models[17];
    if (sCamNN == 2 && sCamNS == 1 && camera->half == 0)
        frame = dsp1p->models[10];
    if (frame == 0)
        return;
    jobjCopyPos(head, frame);
    sMakeMatrix(frame);
#ifdef ZOIDS_PORT64
    if (port_hud_out == 0 || !port_hud_out->vector)
#endif
    HSD_JObjDisp(GetChild(frame, 0, -1, -1, -1, -1), 0, 7, 0);
    if (sel != -1) {
        num = sWeaponGetNumber(zoid, sel);
        count = hud ? hud->lock_count : camera->target_marker_count;
        pos = GetChild(frame, 0, 0, -1, -1, -1);
#ifdef ZOIDS_PORT64
        if (port_hud_out == 0 || !port_hud_out->vector) {
#endif
        HSD_JObjDisp(pos, 0, 7, 0);
        jobjDispAll(pos);
#ifdef ZOIDS_PORT64
        }
#endif
        pos = GetChild(frame, 0, 0, 0, -1, -1);
        dst = GetChild(dsp1p->models[12], 0, 0, count / 10 % 10, -1, -1);
        jobjCopyPos(pos, dst);
#ifdef ZOIDS_PORT64
        if (port_hud_out == 0) /* the port's interface draws the lock count */
#endif
            HSD_JObjDisp(dst, 0, 7, 0);
        pos = GetChild(frame, 0, 0, 1, -1, -1);
        dst = GetChild(dsp1p->models[12], 0, 0, count % 10, -1, -1);
        jobjCopyPos(pos, dst);
#ifdef ZOIDS_PORT64
        if (port_hud_out == 0)
#endif
            HSD_JObjDisp(dst, 0, 7, 0);
#ifdef ZOIDS_PORT64
        if (hud) bullet = hud->ammo;
        else if (net_mission() == 21 && net_role() != NET_OFF &&
            GameMode.game_type == 4 &&
            net_role() == NET_JOIN)
            bullet = 0; /* Unknown until the official HUD view is available. */
        else
#endif
            bullet = sWeaponGetMountBullet(zoid, sel);
        if (bullet >= 999)
            bullet = 999;
        pos = GetChild(frame, 0, 2, -1, -1, -1);
        icon = -1;
        if (num != -1)
            icon = Tea_partsdat[num].icon;
        if (icon >= 20 || icon < 0)
            icon = 0;
        if (icon >= 0) {
            dst = GetChild(dsp1p->models[11], 0, icon, bullet == 0 ? 0 : -1, -1, -1);
            jobjCopyPos(pos, dst);
            if ((hud ? hud->engaged : zoid->weapon_mount) != -1 || (vsyncN & 8))
#ifdef ZOIDS_PORT64
                if (port_hud_out == 0 || !port_hud_out->vector)
#endif
                HSD_JObjDisp(dst, 0, 7, 0);
        }
#ifdef ZOIDS_PORT64
        if (hud) bullet = hud->ammo;
        else if (net_mission() == 21 && net_role() != NET_OFF &&
            GameMode.game_type == 4 &&
            net_role() == NET_JOIN)
            bullet = 0;
        else
#endif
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
            if (port_hud_out == 0) /* the port's interface draws the bullets */
#endif
                HSD_JObjDisp(dst, 0, 7, 0);
        }
        if (hud && !port_hud_out)
            zb_report_hud_drawn(hud->hp, hud->max_hp, bullet, count);
        pos = GetChild(frame, 0, 3, -1, -1, -1);
        if (pos != 0) {
            name = 0;
            if (num != -1)
                name = Tea_partsdat[num].english_name;
#ifdef ZOIDS_PORT64
            if (port_hud_out != 0) { /* the port's interface draws the name and the digits */
                s32 n;
                port_hud_out->weapon = 1;
                port_hud_out->lock =
#ifdef ZOIDS_PORT64
                    (net_mission() == 21 && net_role() != NET_OFF &&
                     GameMode.game_type == 4 &&
                     net_role() == NET_JOIN) ? 0 :
#endif
                    count < 0 ? 0 : count > 99 ? 99 : count;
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
    if ((hud ? hud->mount_count : zoid->weapon_mount_count) > 1) {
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
            if (icon2 >= 20 || icon2 < 0)
                icon2 = 0;
            pos = GetChild(frame, 0, 2, k, -1, -1);
            dst = GetChild(dsp1p->models[11], 0, icon2, 0, -1, -1);
            jobjCopyPos(pos, dst);
#ifdef ZOIDS_PORT64
            if (port_hud_out == 0 || !port_hud_out->vector)
#endif
            HSD_JObjDisp(dst, 0, 7, 0);
            k++;
        }
    }
}
#endif

#ifdef ZOIDS_PORT64
void s1pTarget_vs3(CameraState2 *camera, ZoidState *zoid)
{
    s32 j;
    HSD_JObj *digit;
    HSD_JObj *bar;
    HSD_JObj *lock0;
    HSD_JObj *lock1;
    HSD_JObj *lock2;
    HSD_JObj *selected;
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
    const ZbHud *hud = zb_join_hud();
    slot = zoid->slot;
    lock0 = GetChild(dsp1p->models[14], 0, 0, -1, -1, -1);
    lock1 = GetChild(dsp1p->models[14], 0, 1, -1, -1, -1);
    lock2 = GetChild(dsp1p->models[14], 0, 2, -1, -1, -1);
    selected = GetChild(dsp1p->models[14], 0, 4, -1, -1, -1);
    bar = dsp1p->models[16];
    if (bar == 0)
        return;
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
        if (joint == 0)
            continue;
        for (j = 0; j < 3; j++)
            pos[j] = joint->matrix[j][3];
        visible = sCameraPt2d(camera, (Vec3 *)pos, pt);
        if (visible == 0)
            continue;
        if (hud) {
            if (other->health <= 0) continue;
            if (hud->in_range & (1u << i)) flags |= 4;
            if (hud->locked & (1u << i)) flags |= 2;
            if (hud->target == i) flags |= 16;
        } else {
            if (zoid->attack_in_range[i] == 1)
                flags |= 4;
            if (other->field_1E50 != 0)
                flags = 0;
            if (zoid->target_pending && zoid->target_slot == i)
                flags |= 16;
        }
        x = (pt[0] - 320) / 10.0;
        y = (240 - pt[1]) / 10.0;
        if (!hud && other->stel_state == 2)
            flags = 0;
        if (!lock0 || !lock1 || !lock2 || !selected)
            flags = 0;
        if (flags != 0) {
            HSD_JObjSetTranslateX(lock0, x);
            HSD_JObjSetTranslateY(lock0, y);
            HSD_JObjSetTranslateX(lock1, x);
            HSD_JObjSetTranslateY(lock1, y);
            HSD_JObjSetTranslateX(lock2, x);
            HSD_JObjSetTranslateY(lock2, y);
            HSD_JObjSetTranslateX(selected, x);
            HSD_JObjSetTranslateY(selected, y);
            if (flags & 16)
                jobjDispAll(selected);
            if (flags & 1)
                jobjDisp(lock0);
            if (flags & 2)
                jobjDisp(lock1);
            if (flags & 4)
                jobjDisp(lock2);
        }
        health = other->health;
        const bool show_hp = hud ? zb_join_health_bar(i) : other->health_bar_timer != 0;
        if (show_hp && health > 0 && other->max_health > 0) {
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
                jobjDispAll(digit);
            }
            if (other->type >= 0 && other->type < 300) {
                char name[64];
                port_zoid_name(name, sizeof name, other->type);
                putAscJobj(GetChild(bar, 0, 0, 4, -1, -1), 0, name);
            }
        }
        if (GameMode.game_type == 5 && i < 4 && other->stel_state == 0 &&
            dsp1p->model_count > 18 && dsp1p->models[18] != 0) {
            HSD_JObj *marker = GetChild(dsp1p->models[18], 0, i, -1, -1, -1);
            if (marker != 0) {
                HSD_JObjSetTranslateX(marker, 2.0f + x);
                HSD_JObjSetTranslateY(marker, y - 2.0f);
                sMakeMatrix(marker);
                jobjDispAll(marker);
            }
        }
    }
}
#endif

#ifdef ZOIDS_PORT64
struct MissionIdentity {
    u8 source;
    u32 source_id;
    u32 generation;
};
extern MissionIdentity mission_identity(int slot);

static HSD_JObj *mission_target_joint(ZoidState *owner)
{
    if (!owner || !owner->target_pending || owner->target_slot >= 16)
        return 0;
    ZoidState *target = &Zoid[owner->target_slot];
    MissionIdentity identity = mission_identity(owner->target_slot);
    if (identity.source == 0 || identity.source_id == 0xffffffffu ||
        identity.generation == 0 || !target->joint ||
        !target->camera_joint || target->death_started || target->health <= 0)
        return 0;
    return target->camera_joint;
}

void s1pWp1TgtStraight_vs3(WeaponCamera *camera, StraightWeapon *weapon, f32 distance)
{
    if (!dsp1p || !weapon || !weapon->active)
        return;
    ZoidState *owner = weapon->owner;
    ZoidState *target = 0;
    HSD_JObj *target_joint = 0;
    if (net_mission() == 21 && net_role() != NET_OFF &&
        GameMode.game_type == 4) {
        target_joint = mission_target_joint(owner);
    } else if (owner && owner->target_pending) {
        target = &Zoid[owner->target_slot];
        target_joint = target->camera_joint;
    }
    if (!(net_mission() == 21 && net_role() != NET_OFF &&
          GameMode.game_type == 4) &&
        owner && zoid_vs3(owner)->b_1e87)
        target_joint = grdObjGetJObj(zoid_vs3(owner)->object_index_1e89);
    // VS3: unsure: weapon's VS III-only locked-Zoid pointer has no shared port field.
    Vec3 position;
    s32 pt[2], target_pt[2];
    if (!sWeaponGetBarrel(weapon, &position, distance) ||
        !sCameraPt2d((CameraState2 *)camera, &position, pt))
        return;
    HSD_JObj *normal = GetChild(dsp1p->models[14], 0, 3, -1, -1, -1);
    HSD_JObj *lock = GetChild(dsp1p->models[14], 0, 1, -1, -1, -1);
    f32 x = (pt[0] - 320) / 10.0;
    f32 y = (240 - pt[1]) / 10.0;
    HSD_JObj *jobj = normal;
    if (target_joint) {
        if (!sCameraJobjPt2d((CameraState2 *)camera, target_joint, target_pt))
            return;
        f32 dx = x - (target_pt[0] - 320) / 10.0;
        f32 dy = y - (240 - target_pt[1]) / 10.0;
        jobj = (fabsf(&dx) <= 1.0f && fabsf(&dy) <= 1.0f) ? lock : normal;
    }
    if (weapon->range < distance)
        jobj = normal;
    if (jobj == lock)
        camera->target_marker_count++;
    HSD_JObjSetTranslateX(jobj, x);
    HSD_JObjSetTranslateY(jobj, y);
    jobjDisp(jobj);
}
#endif

#ifdef ZOIDS_PORT64
void s1pWp1TgtParabola_vs3(WeaponCamera *camera, ParabolaWeapon *weapon, f32 distance)
{
    if (dsp1p == 0 || weapon == 0 || weapon->active == 0)
        return;
    HSD_JObj *target_joint = 0;
    ZoidState *owner = weapon->owner;
    if (net_mission() == 21 && net_role() != NET_OFF &&
        GameMode.game_type == 4) {
        target_joint = mission_target_joint(owner);
    } else if (owner != 0) {
        if (owner->target_pending && owner->target_slot < 16)
            target_joint = Zoid[owner->target_slot].camera_joint;
        if (zoid_vs3(owner)->b_1e87)
            target_joint = grdObjGetJObj(zoid_vs3(owner)->object_index_1e89);
    }
    if (!(net_mission() == 21 && net_role() != NET_OFF &&
          GameMode.game_type == 4) && target_joint != 0) {
        f32 x = target_joint->matrix[0][3] - weapon->archive->models[0]->matrix[0][3];
        f32 z = target_joint->matrix[2][3] - weapon->archive->models[0]->matrix[2][3];
        volatile f32 root;
        distance = sqrtf(x * x + z * z, &root);
    }
    Vec3 position;
    s32 pt[2], target_pt[2];
    if (!sWeaponGetBarrelParabola(weapon, &position, distance) ||
        !sCameraPt2d((CameraState2 *)camera, &position, pt))
        return;
    HSD_JObj *normal = GetChild(dsp1p->models[14], 0, 3, -1, -1, -1);
    HSD_JObj *lock = GetChild(dsp1p->models[14], 0, 1, -1, -1, -1);
    f32 x = (pt[0] - 320) / 10.0;
    f32 y = (240 - pt[1]) / 10.0;
    HSD_JObj *jobj = normal;
    if (target_joint != 0) {
        if (!sCameraJobjPt2d((CameraState2 *)camera, target_joint, target_pt))
            return;
        f32 dx = x - (target_pt[0] - 320) / 10.0;
        f32 dy = y - (240 - target_pt[1]) / 10.0;
        jobj = (fabsf(&dx) <= 1.0f && fabsf(&dy) <= 1.0f) ? lock : normal;
    }
    if (jobj == lock)
        camera->target_marker_count++;
    HSD_JObjSetTranslateX(jobj, x);
    HSD_JObjSetTranslateY(jobj, y);
    jobjDisp(jobj);
}
#endif

#ifdef ZOIDS_PORT64
void s1pWpTgt__vs3(WeaponCamera *disp, ZoidState *zoid, s32 mount)
{
    if (net_zoids_arena_active() ||
        (net_mission() == 21 && net_role() != NET_OFF && GameMode.game_type == 4)) {
        if (!disp || !zoid || !dsp1p || !dsp1p->models[14]) return;
        // Guests already draw replicated locks in s1pTarget_vs3.
        if (!zb_join_visual_active() && net_role() != NET_JOIN) {
            ZbSight sights[4 * 20];
            int count = zb_homing_sights(zoid - Zoid, mount, sights, 4 * 20);
            for (int i = 0; i < count; ++i) {
                const auto &s = sights[i];
                Vec3 pos = {s.position[0], s.position[1], s.position[2]};
                s32 xy[2];
                if (!sCameraPt2d((CameraState2 *)disp, &pos, xy)) continue;
                HSD_JObj *ring = GetChild(dsp1p->models[14], 0, s.locked ? 1 : 0, -1, -1, -1);
                if (!ring) continue;
                if (s.locked) ++disp->target_marker_count;
                HSD_JObjSetTranslateX(ring, (xy[0] - 320) / 10.f);
                HSD_JObjSetTranslateY(ring, (240 - xy[1]) / 10.f);
                jobjDisp(ring);
            }
        }
        float aim[3];
        if (!zb_manual_reticle(zoid - Zoid, mount, aim)) return;
        Vec3 position = {aim[0], aim[1], aim[2]};
        s32 pt[2];
        if (!sCameraPt2d((CameraState2 *)disp, &position, pt)) return;
        HSD_JObj *marker = GetChild(dsp1p->models[14], 0, 3, -1, -1, -1);
        if (!marker) return;
        HSD_JObjSetTranslateX(marker, (pt[0] - 320) / 10.f);
        HSD_JObjSetTranslateY(marker, (240 - pt[1]) / 10.f);
        jobjDisp(marker);
        return;
    }
    WeaponMount *wm = &zoid->weapon_mounts[mount];
    if (!wm->active)
        return;
    f32 distance = 0.0f;
    if (zoid->target_slot == 0xff)
        zoid->target_pending = 0;
    if (zoid->target_pending)
        distance = zoid->distances[zoid->target_slot];
    if (zoid_vs3(zoid)->b_1e87)
        distance = zoid_vs3(zoid)->object_distance_1e8c;
    for (s32 i = 0; i < 4; i++) {
        s32 slot = wm->entries[i].slot;
        if (!wm->entries[i].active || slot == -1)
            continue;
        s32 index = zoid->weapon_slots[slot].weapon;
        if (index == -1)
            continue;
        TgtWeapon *weapon = &sWeapon[index];
        // VS3: unsure: the adjacent BL-layout weapon word maps VS III's enabled flag.
        if (!*((s32 *)&weapon->kind + 1))
            continue;
        if (weapon->kind == 0 || weapon->kind == 6)
            s1pWp1TgtStraight(disp, (StraightWeapon *)weapon, distance);
        else if (weapon->kind == 1)
            s1pWp1TgtHome(disp, (HomeWeapon *)weapon);
        else if (weapon->kind == 2)
            s1pWp1TgtParabola(disp, (ParabolaWeapon *)weapon, distance);
    }
}
#endif

#ifdef ZOIDS_PORT64
void sDispArea_vs3(DispCamera *camera, HSD_JObj *joint)
{
    register s32 GetChild_first;

    GroundMask *mask;

    u16 polygon;
    s32 material;
    register HSD_JObj *area;
    HSD_JObj *GetChild_joint;
    ZoidState *zoid;
    HSD_JObj *source;

    if (camera == (void *)0)
        return;
    zoid = camera->zoid;
    if (zoid == (void *)0)
        return;
    if (zoid->joint == (void *)0)
        return;
    {
        GetChild_joint = joint;
        {
            GetChild_first = 0;
            source = GetChild(GetChild_joint, GetChild_first, 11, -1, -1, -1);
        }
    }
    if (gameStartF != 0) return;
    if (dspWarn == (void *)0)
        return;
    area = dspWarn->models[6];
    jobjCopyPos(source, area);
    sMakeMatrix(area);
    HiddenPartsAll(GetChild(area, 0, 1, -1, -1, -1), 1);
    HiddenPartsAll(GetChild(area, 0, 2, -1, -1, -1), 1);
    HiddenPartsAll(GetChild(area, 0, 0, -1, -1, -1), 0);
    polygon = zoid->ground_polygon;
    if (polygon == GROUND_POLYGON_NONE)
        return;
    material = grdcPolygon[polygon].material;
    mask = &grdcMat[material];
    if ((mask->bits[0] & 6) == 0)
        return;
    if (pause == 0 && jobjAnim(area) != 0)
        SetAnimArc2(dspWarn, 6, 1);
    sMakeMatrix(area);
    if (0.0f != HSD_JObjGetScaleY(area))
        jobjDispAll(area);
}
#endif

#ifdef ZOIDS_PORT64
void sDispScope_vs3(ScopeCamera *camera, HSD_JObj *joint)
{
    HSD_JObj *GetChild_joint;
    HSD_JObj *root;
    HSD_JObj *child;
    ZoidState *zoid;
    f32 ang;

    if (dspScope == 0)
        return;
    if (gameEndF > 3)
        return;
    if (camera == (void *)0)
        return;
    if (camera->scope_on_vs3 == 0)
        return;
    zoid = camera->zoid;
    root = dspScope->models[0];
    if (sCamNN == 2) {
        {
            GetChild_joint = joint;
            child = GetChild(GetChild_joint, 0, -1, -1, -1, -1);
        }
        jobjCopyPosS(child, root);
        sMakeMatrix(root);
    }
    if (root == 0)
        return;
    child = GetChild(root, 0, 1, -1, -1, -1);
    HSD_JObjSetRotationZ(child, camera->fov / 6.0);
    sMakeMatrix(child);
    jobjDisp(child);
    const bool fullscreen = sCamNN == 1;
    if (fullscreen)
        port_gx_set_hud_full_width(1);
    if (zoid != 0) {
        ang = 2.0 * (32.0f * zoid->heading / 3.1415926);
        if (ang > 32.0)
            ang -= 32.0;
        if (ang < -32.0)
            ang += 32.0;
        if (ang > 32.0)
            ang -= 32.0;
        if (ang < -32.0)
            ang += 32.0;
        child = GetChild(root, 0, 3, -1, -1, -1);
        HSD_JObjSetTranslateX(child, ang);
        sMakeMatrix(child);
        jobjDisp(child);
        ang = 2.0 * (32.0f * zoid->high_angle / 3.1415926);
        if (ang > 32.0)
            ang -= 32.0;
        if (ang < -32.0)
            ang += 32.0;
        if (ang > 32.0)
            ang -= 32.0;
        if (ang < -32.0)
            ang += 32.0;
        child = GetChild(root, 0, 2, -1, -1, -1);
        HSD_JObjSetTranslateY(child, ang);
        sMakeMatrix(child);
        jobjDisp(child);
    }
    child = GetChild(root, 0, 0, -1, -1, -1);
    sMakeMatrix(child);
    jobjDisp(child);
    child = GetChild(root, 0, 4, -1, -1, -1);
    sMakeMatrix(child);
    jobjDisp(child);
    if (fullscreen)
        port_gx_set_hud_full_width(0);
}
#endif
}
#endif
