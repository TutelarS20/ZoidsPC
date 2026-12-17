#include "../../port/src/port_menu_scope.h"
extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "types.h"
#include "s_disp_internal.h"
#ifdef ZOIDS_PORT64
#include "../../port/src/net_internal.h"
#include "../../port/game/net_zoids_visual.h"
extern int port_net_mission_player_zoid(int role);
#endif
#ifdef ZOIDS_PORT64
struct PortHud *port_hud_out;
#endif
#pragma force_active on
Mtx dspMtx;
s32 anmFilter[5];
static u32 str_1478[64];
HSD_JObj *jobjFilter[5];
u64 dspFileA[8];
u64 dspFileGrid[8];
#pragma force_active off
void sDispLoadPartsOrder(void)
{
    dspOrderAI = 0;
    if (dspOrder == 0)
        dspOrder = LoadArc2("disp/order.dat");
}
#undef lit_374
#define lit_374 "disp/order.dat"

void sDispPurgePartsOrder(void)
{
    if (dspOrder != 0) {
        PurgeArc2(dspOrder);
        dspOrder = 0;
    }
}
void sDispLoadPartsMessage(void)
{
    if (dspMessage == 0)
        dspMessage = LoadArc2("disp/div/message.dat");
}
#undef lit_381
#define lit_381 "disp/div/message.dat"
extern void SetAnimArc2(ModelArchive *archive, s32 model, s32 selected);

void sDispLoadPartsContinue(void)
{
    if (dspContinue == 0) {
        dspContinue = LoadArc2("disp/div/continue.dat");
        if (dspContinue != 0)
            SetAnimArc2(dspContinue, 0, 0);
    }
}
#undef lit_387
#define lit_387 "disp/div/continue.dat"
void sDispLoadPartsWarn(void)
{
    if (dspWarn == 0) {
        dspWarn = LoadArc2("disp/div/warning.dat");
        if (dspWarn != 0)
            SetAnimArc2(dspWarn, 6, 1);
    }
}
#undef lit_393
#define lit_393 "disp/div/warning.dat"
void sDispLoadPartsBP(void)
{
    if (dspBP == 0) {
        dspBP = LoadArc2("disp/div/bp.dat");
    }
}
#undef lit_397
#define lit_397 "disp/div/bp.dat"
void sDispLoadPartsPause(void)
{
    if (dspPause == 0) {
        dspPause = LoadArc2("disp/div/pause.dat");
    }
}
#undef lit_401
#define lit_401 "disp/div/pause.dat"

void sDispPurgePartsMessage(void)
{
    if (dspMessage != 0) {
        PurgeArc2(dspMessage);
        dspMessage = 0;
    }
}
void sDispPurgePartsContinue(void)
{
    if (dspContinue != 0) {
        PurgeArc2(dspContinue);
        dspContinue = 0;
    }
}

void sDispPurgePartsPause(void)
{
    if (dspPause != 0) {
        PurgeArc2(dspPause);
        dspPause = 0;
    }
}

void sDispPurgePartsWarn(void)
{
    if (dspWarn != 0) {
        PurgeArc2(dspWarn);
        dspWarn = 0;
    }
}

void sDispPurgePartsBP(void)
{
    if (dspBP != 0) {
        PurgeArc2(dspBP);
        dspBP = 0;
    }
}
extern s32 usbForce;
extern ModelArchive *LoadArc2_(char *name, s32 flag);
extern HSD_JObj *CopyJoint2(ModelArchive *archive, s32 model);
extern void sDispLoadPartsOrder(void);
extern void sDispLoadPartsWarn(void);
extern void sDispLoadPartsPause(void);
extern void SetAnimArc2(ModelArchive *archive, s32 model, s32 selected);

void sDispLoadParts(s32 mode, s32 flag)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { sDispLoadParts_vs3(mode, flag); return; }
#endif
    char radar[104];
    char partner[256];

    dspRader = 0;
    dsp1p = 0;
    onTime = 0;
    dspPos00 = 0;
    dspJobjEx3[0] = 0;
    dspJobjEx3[1] = 0;
    anmFilter[0] = -1;
    anmFilter[1] = -1;
    anmFilter[2] = -1;
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { anmFilter[3] = -1; anmFilter[4] = -1; }
#endif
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
        sprintf(partner, "chara/bp/bp%02d.dat", Zoid[2].person);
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
    dspJobjEx3[0] = CopyJoint2(dsp1p, 3);
    dspAnmEx3[0] = 3;
    dspAnmEx3n[0] = -1;
    dspAnmEx3n[1] = -1;
    if (sCamNN == 2 && sCamNS == 1)
        dspAnmEx3[1] = 4;
    else
        dspAnmEx3[1] = 3;
    dspJobjEx3[1] = CopyJoint2(dsp1p, dspAnmEx3[1]);
    menuRet = 0;
    PSMTXTrans(dspMtx, 0.0f, 0.0f, 0.0f);
    sDispLoadPartsWarn();
    sDispLoadPartsPause();
    if (GameMode.game_type == 9 && dspDemoPress == 0)
        dspDemoPress = LoadArc2("disp/demo_press.dat");
}
#undef lit_442
#define lit_442 "chara/bp/bp%02d.dat"
#undef lit_443
#define lit_443 "disp/position00.dat"
#undef lit_444
#define lit_444 "disp/scope.dat"
#undef lit_445
#define lit_445 "disp/scope_01.dat"
#undef lit_446
#define lit_446 "disp/scope_02.dat"
#undef lit_447
#define lit_447 "disp/point.dat"
#undef lit_448
#define lit_448 "disp/interface.dat"
#undef lit_449
#define lit_449 "disp/radar%02d.dat"
#undef lit_450
#define lit_450 "disp/search.dat"
#undef lit_452
#define lit_452 "disp/demo_press.dat"
extern void jobjUnrefAll(HSD_JObj *joint);

void sDispPurgePartsGame(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { sDispPurgePartsGame_vs3(); return; }
#endif
    if (dspJobjEx3[0] != 0)
        jobjUnrefAll(dspJobjEx3[0]);
    if (dspJobjEx3[1] != 0)
        jobjUnrefAll(dspJobjEx3[1]);
    dspJobjEx3[0] = 0;
    dspJobjEx3[1] = 0;
    if (dspSearch != 0)
        PurgeArc2(dspSearch);
    dspSearch = 0;
    if (dspRader != 0)
        PurgeArc2(dspRader);
    dspRader = 0;
    if (dsp1p != 0)
        PurgeArc2(dsp1p);
    dsp1p = 0;
    if (dspPartner != 0)
        PurgeArc2(dspPartner);
    dspPartner = 0;
    if (dspPoint != 0)
        PurgeArc2(dspPoint);
    dspPoint = 0;
    if (dspScope != 0)
        PurgeArc2(dspScope);
    dspScope = 0;
    sDispPurgePartsWarn();
    sDispPurgePartsPause();
    sDispPurgePartsOrder();
}

void sDispPurgeParts(void)
{
    sDispPurgePartsGame();
    if (dspPos00 != 0)
        PurgeArc2(dspPos00);
    dspPos00 = 0;
    if (dspDemoPress != 0)
        PurgeArc2(dspDemoPress);
    dspDemoPress = 0;
    sDispPurgePartsBP();
    sDispPurgePartsContinue();
    sDispPurgePartsPause();
    sDispPurgePartsMessage();
    sDispPurgePartsPause();
}
extern HSD_JObj *GetChild(HSD_JObj *joint, s32 first, s32 second, s32 third, s32 fourth, s32 fifth);
extern void HSD_JObjDisp(HSD_JObj *joint, void *a, s32 b, s32 c);

void d1ZoidDmg0(HSD_JObj *joint, s32 index, CoDamage *damage)
{
    f32 ratio;
    s32 level;
    HSD_JObj *child;
    s32 health;

    if (joint != (void *)0 && damage != (void *)0) {
        health = damage->health;
        if (damage->maximum_health != 0) {
            ratio = 100.0 * health / damage->maximum_health;
        } else {
            return;
        }
        level = 0;
        if (ratio < 50.0f) {
            level = 1;
        }
        if (ratio < 1.0f) {
            level = 2;
        }
        if (level == 0) {
            child = GetChild(joint, 0, index, -1, -1, -1);
        }
        if (level == 1) {
            child = GetChild(joint, 0, index, 0, -1, -1);
        }
        if (level == 2) {
            child = GetChild(joint, 0, index, 0, 0, -1);
        }
        if (child != (void *)0) {
            HSD_JObjDisp(child, 0, 7, 0);
        }
    }
}
void s1pZdDmg1(ZoidState *zoid, ModelArchive *archive, HSD_JObj *joint)
{
    HSD_JObj *child;

    if (archive->models[0] != (void *)0 && joint != (void *)0) {
        child = GetChild(joint, 0, 0, -1, -1, -1);
        if (child != (void *)0) {
            jobjCopyPos(child, archive->models[0]);
            HSD_JObjDisp(archive->models[0], 0, 7, 0);
#ifdef ZOIDS_PORT64
            if (const ZbHud *hud = zb_join_hud()) {
                const int order[] = { 0, 1, 3, 2, 5, 4 };
                for (int i = 0; i < 6; ++i) {
                    CoDamage damage = {};
                    damage.health = hud->part_hp[order[i]];
                    damage.maximum_health = hud->part_max[order[i]];
                    d1ZoidDmg0(archive->models[0], i, &damage);
                }
                return;
            }
#endif
            d1ZoidDmg0(archive->models[0], 0, &zoid->damages[0]);
            d1ZoidDmg0(archive->models[0], 1, &zoid->damages[1]);
            d1ZoidDmg0(archive->models[0], 2, &zoid->damages[3]);
            d1ZoidDmg0(archive->models[0], 3, &zoid->damages[2]);
            d1ZoidDmg0(archive->models[0], 4, &zoid->damages[5]);
            d1ZoidDmg0(archive->models[0], 5, &zoid->damages[4]);
        }
    }
}
#pragma dont_inline off
#pragma auto_inline off

void s1pZdHP(DispCamera *camera, ZoidState *zoid, ModelArchive *display, HSD_JObj *parent)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { s1pZdHP_vs3(camera, zoid, display, parent); return; }
#endif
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
            if (target != 0) {
                jobjCopyPosS(child, target);
                if (zoid->max_health <= 0) {
                    zoid->max_health = 100;
                }
                ratio = (f32)zoid->health / (f32)zoid->max_health;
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
#pragma dont_inline on
#pragma dont_inline off
extern void LoadArcAnimModel2(ModelArchive *archive, HSD_JObj *joint, s32 animation, s32 state);

void s1pEX(DispCamera *camera, ZoidState *zoid, HSD_JObj *joint)
{
    HSD_JObj *child;
    HSD_JObj *gauge;
    HSD_JObj *bar;
    s32 state;
    f32 ratio;

    if (joint != 0 && zoid != (void *)0 && zoid->joint != (void *)0 && zoid->super_attack_enabled != 0) {
        child = GetChild(joint, 0, 2, -1, -1, -1);
        if (child != 0) {
            gauge = dspJobjEx3[camera->half];
            if (gauge != (void *)0) {
                jobjCopyPos(child, gauge);
                ratio = 0.5f;
                state = 0;
                ratio = (600.0f - (f32)zoid->super_attack_cooldown) / 600.0f;
                bar = GetChild(gauge, 0, 1, -1, -1, -1);
                HSD_JObjSetScaleX(bar, ratio);
                if (zoid->super_attack_cooldown != 0)
                    state = 1;
                if (state != dspAnmEx3n[camera->half]) {
                    LoadArcAnimModel2(dsp1p, gauge, dspAnmEx3[camera->half], state);
                    dspAnmEx3n[camera->half] = state;
                }
                if (pause == 0)
                    jobjAnim(gauge);
                jobjDispAll(gauge);
            }
        }
    }
}
#pragma dont_inline on
#pragma dont_inline off
void s1pOption(WeaponCamera *camera, ZoidState *zoid, HSD_JObj *parent)
{
    HSD_JObj *gauge;
    HSD_JObj *child;
    HSD_JObj *icon;
    HSD_JObj *bar;
    HSD_JObj *fill;
    s32 ready;
    f32 ratio;

    if (!parent || !zoid || !zoid->joint) return;
    s32 type = zoid->option_type;
    s32 energy = zoid->option_energy;
    s32 max_energy = zoid->option_energy_max;
    ready = (max_energy == energy || (s8)zoid->option_use_state != 0);
#ifdef ZOIDS_PORT64
    if (const ZbHud *hud = zb_join_hud()) {
        type = hud->option_type;
        energy = hud->energy;
        max_energy = hud->max_energy;
        ready = hud->option_ready != 0;
        if (type < 0 || max_energy <= 0) return;
    }
#endif
    if (type != 0 && max_energy != 0) {
        child = GetChild(parent, 0, 4, -1, -1, -1);
        if (child != 0) {
            gauge = dsp1p->models[5];
            icon = dsp1p->models[7];
            if (sCamNN == 2 && sCamNS == 1 && camera->half == 0) {
                gauge = dsp1p->models[6];
            }
            if (gauge != (void *)0) {
                jobjCopyPos(child, gauge);
                jobjCopyPos(child, icon);
                (void)child;
                bar = GetChild(gauge, 0, ready ? 0 : 1, -1, -1, -1);
                ratio = (f32)energy / (f32)max_energy;
                fill = GetChild(bar, 0, 0, -1, -1, -1);
                HSD_JObjSetScaleX(fill, ratio);
                jobjDispAll(bar);
                bar = GetChild(icon, 0, type - 1, -1, -1, -1);
                HiddenParts(bar, !ready);
                HiddenParts(GetChild(bar, 0, 0, -1, -1, -1), ready);
                jobjDispAll(bar);
            }
        }
    }
}
#pragma dont_inline on
#pragma dont_inline off

extern void HiddenPartsAll(HSD_JObj *joint, s32 hidden);
extern void SetAnimArc2(ModelArchive *archive, s32 model, s32 selected);


void sDispArea(DispCamera *camera, HSD_JObj *joint)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { sDispArea_vs3(camera, joint); return; }
#endif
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
#pragma dont_inline on
#pragma dont_inline off
void sDispScope(ScopeCamera *camera, HSD_JObj *joint)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { sDispScope_vs3(camera, joint); return; }
#endif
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
    if (camera->scope_on == 0)
        return;
    zoid = camera->zoid;
    root = dspScope->models[0];
    if (sCamNN == 2) {
        {
            GetChild_joint = joint;
            child = GetChild(GetChild_joint, 0, -1, -1, -1, -1);
        }
        jobjCopyPos(child, root);
        sMakeMatrix(root);
    }
    if (root == 0)
        return;
    child = GetChild(root, 0, 1, -1, -1, -1);
    HSD_JObjSetRotationZ(child, camera->fov / 6.0);
    sMakeMatrix(child);
    jobjDisp(child);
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
}
#pragma dont_inline on

void sDispOrderAnim(void *arg)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { sDispOrderAnim_vs3(arg); return; }
#endif
    s32 order[5] = {-1, 0, 3, 1, 2};
    ZoidState *zoid;
    OrderData *data;
    s32 ai;
    s32 current;
    HSD_JObj *root;
    HSD_JObj *child;
    s32 i;

    if (sCamNN == 1 && dspOrder != 0 && gameEndF <= 3 && dspOrderAI >= 0
        && *(s8 *)((u8 *)&mgI + 0x3218) == 0 && arg != (void *)0
        && (zoid = ((DispCamera *)arg)->zoid, zoid != 0)
        && (data = *(OrderData **)((u8 *)&Zoid[2] + ZS_1F3C), data != 0)) {
        if (dspPartnerMsgTm == 0 && data->field_8C != 0) {
            dspOrderAI = data->field_8C;
        }
        ai = dspOrderAI;
        current = order[ai];
        root = dspOrder->models[0];
        if (root != 0) {
            for (i = 0; i < 4; i++) {
                child = GetChild(root, 0, i, -1, -1, -1);
                HiddenParts(child, current != i);
                child = GetChild(root, 0, i, 0, -1, -1);
                HiddenParts(child, current == i);
            }
        }
    }
}
void sDispOrder(DispCamera *camera)
{
    s32 order[5] = {-1, 0, 3, 1, 2};
    HSD_JObj *root;

    if (sCamNN == 1 && *(s32 *)((u8 *)&GameMode + 0x3C) == 0 && dspOrder != 0
        && *(s8 *)((u8 *)&mgI + 0x3218) == 0 && camera->zoid != 0 && camera->zoid == &Zoid[0]
        && Zoid[2].joint != 0 && Zoid[0].slot == Zoid[2].slot && gameEndF <= 3
        && dspOrderAI >= 0 && camera != (void *)0 && Zoid[2].death_started == 0) {
        root = dspOrder->models[0];
        if (root != 0) {
#ifdef ZOIDS_PORT64
            PortMenuCamera order_art(port_text_enabled() ? "hud.order" : port_menu_ui_owner());
#endif
            jobjDispAll(root);
        }
    }
}
#pragma dont_inline off
void sDispPartnerAnim(void *arg)
{
    s32 GetChild_first;

    register s32 i;
    HSD_JObj *bar;
    HSD_JObj *root;
    ZoidState *partner;
    s32 anim;
    f32 max;
    f32 ratio;

    if (*(s32 *)((u8 *)&GameMode + 0x3C) != 0)
        return;
    if (sCamNN != 1)
        return;
    if (dspPartner == 0)
        return;
    if (gameEndF > 3)
        return;
#ifdef ZOIDS_PORT64
    if (net_mission_active()) {
        const s32 local_role = net_role();
        const s32 local_slot = port_net_mission_player_zoid(local_role);
        const s32 partner_slot =
            port_net_mission_player_zoid(local_role == NET_HOST ? NET_JOIN : NET_HOST);
        if ((local_role != NET_HOST && local_role != NET_JOIN) ||
            local_slot < 0 || local_slot >= 16 || partner_slot < 0 ||
            partner_slot >= 16 || local_slot == partner_slot ||
            Zoid[local_slot].joint == (void *)0 ||
            Zoid[partner_slot].joint == (void *)0 ||
            Zoid[local_slot].slot != Zoid[partner_slot].slot)
            return;
        partner = &Zoid[partner_slot];
    } else
#endif
        partner = &Zoid[2];
    if (partner->joint == (void *)0)
        return;
    if (arg == (void *)0)
        return;
    root = dspPartner->models[0];
    if (root == 0)
        return;
    if (dspPartnerMsgF != 0)
        dspPartnerMsgF--;
    if (dspPartnerMsgTm != 0)
        dspPartnerMsgTm--;
    else
        dspPartnerMsg = -1;
    if (dspPartnerMsg >= 8)
        dspPartnerMsg = -1;
    for (i = 0; i < 8; i++) {
        {
            GetChild_first = 0;
            HiddenParts(GetChild(root, GetChild_first, 0, i < 4 ? 0 : 1, i & 3, -1), dspPartnerMsgB != i);
        }
    }
    GetChild(root, 0, -1, 0, 0, -1);
    switch (dspPartnerMsgA) {
    case 0:
        if (dspPartnerMsg != dspPartnerMsgB) {
            if (dspPartnerMsg != -1) {
                SetAnimArc2(dspPartner, 0, dspPartnerMsg < 4 ? 1 : 4);
                dspPartnerMsgB = dspPartnerMsg;
                dspPartnerMsgA = 1;
            } else {
                dspPartnerMsgB = -1;
            }
        }
        break;
    case 2:
        if (dspPartnerMsg != dspPartnerMsgB) {
            SetAnimArc2(dspPartner, 0, dspPartnerMsgB < 4 ? 3 : 6);
            dspPartnerMsgA = 3;
        }
        break;
    }
    anim = -1;
    if (jobjAnim(root) != 0) {
        switch (dspPartnerMsgA) {
        case 1:
#ifdef ZOIDS_PORT64
            if (!net_mission_active() &&
                dspPartnerMsgV != -1 && dspPartnerMsgM != -1) {
#else
            if (dspPartnerMsgV != -1 && dspPartnerMsgM != -1) {
#endif
                zdVoiceScG(&Zoid[2], dspPartnerMsgV);
            }
            if (dspPartnerMsgB < 4)
                anim = 2;
            else
                anim = 5;
            dspPartnerMsgA = 2;
            break;
        case 3:
            dspPartnerMsgA = 0;
            anim = 0;
            break;
        }
        if (anim != -1) {
            SetAnimArc2(dspPartner, 0, anim);
            jobjAnim(root);
        }
    }
    if ((bar = GetChild(root, 0, 1, 0, -1, -1)) != 0) {
        max = (f32)(partner->max_health > 0 ? partner->max_health : 100);
        ratio = (f32)partner->health / max;
        HSD_JObjSetScaleX(bar, ratio);
    }
}
#pragma dont_inline on

void sDispPartner(DispCamera *enable)
{
    HSD_JObj *root;
    s32 u1;
    s32 u2;
    s32 u3;
    s32 u4;
    s32 u5;
    HSD_JObj *child;
    ZoidState *partner;
    char *name;

    if (*(s32 *)((u8 *)&GameMode + 0x3C) != 0)
        return;
    if (sCamNN != 1)
        return;
    if (dspPartner == 0)
        return;
    if (gameEndF > 3)
        return;
#ifdef ZOIDS_PORT64
    if (net_mission_active()) {
        const s32 local_role = net_role();
        const s32 local_slot = port_net_mission_player_zoid(local_role);
        const s32 partner_slot =
            port_net_mission_player_zoid(local_role == NET_HOST ? NET_JOIN : NET_HOST);
        if ((local_role != NET_HOST && local_role != NET_JOIN) ||
            local_slot < 0 || local_slot >= 16 || partner_slot < 0 ||
            partner_slot >= 16 || local_slot == partner_slot ||
            Zoid[local_slot].joint == (void *)0 ||
            Zoid[partner_slot].joint == (void *)0 ||
            Zoid[local_slot].slot != Zoid[partner_slot].slot)
            return;
        partner = &Zoid[partner_slot];
    } else
#endif
        partner = &Zoid[2];
    if (partner->joint == (void *)0)
        return;
    if (enable == (void *)0)
        return;
    root = dspPartner->models[0];
    if (root == 0)
        return;
    jobjDispAll(root);
    sMakeMatrix(root);
    child = GetChild(root, 0, 2, 0, -1, -1);
    name = Tea_persondat[partner->person].name;
    putAscJobj(child, 0, name);
}
extern void sDispOrder(DispCamera *camera);
extern void sDispPartner(DispCamera *camera);
extern void s1pZdHP(DispCamera *camera, ZoidState *zoid, ModelArchive *archive, HSD_JObj *joint);
extern void s1pEX(DispCamera *camera, ZoidState *zoid, HSD_JObj *joint);
extern void s1pZdDmg1(ZoidState *zoid, ModelArchive *archive, HSD_JObj *joint);
extern void s1pRader(DispCamera *camera, ZoidState *zoid, HSD_JObj *joint);
extern void s1pWpTgt(DispCamera *camera, ZoidState *zoid);
extern void sDispArea(DispCamera *camera, HSD_JObj *joint);

void sDisp1pA(DispCamera *camera)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { sDisp1pA_vs3(camera); return; }
#endif
    ZoidState *zoid;
    HSD_JObj *joint;
    HSD_JObj *target;

    zoid = camera->zoid;
    if (zoid != (void *)0 && zoid->joint != (void *)0 && dspPos00 != 0 && dsp1p != 0) {
        joint = GetChild(dspPos00->models[1], 0, 0, 8, -1, -1);
        target = GetChild(dspPos00->models[1], 0, 1, 8, -1, -1);
        jobjCopyPos(joint, target);
        joint = GetChild(dspPos00->models[2], 0, 0, 8, -1, -1);
        target = GetChild(dspPos00->models[2], 0, 1, 8, -1, -1);
        jobjCopyPos(joint, target);
        joint = 0;
        if (dspPos00 != 0) {
            if (sCamNN == 1) {
                joint = GetChild(dspPos00->models[0], 0, -1, -1, -1, -1);
            } else {
                joint = GetChild(dspPos00->models[1 + sCamNS], 0, camera->half, -1, -1, -1);
            }
        }
        if (joint != (void *)0) {
#ifdef ZOIDS_PORT64
            s32 port_hud = port_ui_game_ready() && !port_ui_panels_off() && sCamNN == 1;
            const bool bitmap_hud = port_dbg_int("native_text") != 0;
            struct PortHud h = {}; /* lives to the block's end; s1pWeapon fills its part */
            port_hud_out = port_hud && !bitmap_hud ? &h : 0;
            s1pAnchor(0); /* centre: the scope's overlays stay centred */
#endif
            sDispScope((ScopeCamera *)camera, joint);
#ifdef ZOIDS_PORT64
            s1pAnchor(-1); /* left: the order / partner panels and HP gauges */
#endif
            sDispOrder(camera);
            sDispPartner(camera);
#ifdef ZOIDS_PORT64
            if (port_hud) {
                /* the port's interface draws the HP bar (the game draws no 3D bar here) */
                if (zoid->max_health <= 0) /* as s1pZdHP did */
                    zoid->max_health = 100;
                h.hp = zoid->health;
                h.hp_max = zoid->max_health;
                h.timer = gameTime > 0 ? gameTime / 60 : -1;
                h.warn = gameTime <= 1800;
                h.paused = pause != 0;
            }
            if (!port_hud || bitmap_hud)
#endif
            s1pZdHP(camera, zoid, dsp1p, joint);
            s1pEX(camera, zoid, joint);
#ifdef ZOIDS_PORT64
            s1pAnchor(1); /* right: the option window */
#endif
            s1pOption((WeaponCamera *)camera, zoid, joint);
#ifdef ZOIDS_PORT64
            s1pAnchor(-1); /* left: the damage display */
#endif
            s1pZdDmg1(zoid, dsp1p, joint);
#ifdef ZOIDS_PORT64
            s1pAnchor(1); /* right: the weapon list and radar */
#endif
            s1pWeapon((WeaponCamera *)camera, zoid, joint);
            s1pRader(camera, zoid, joint);
#ifdef ZOIDS_PORT64
            s1pAnchor(0); /* centre: the timer, targets and area; leaves it at
                             0 so what follows (pause, messages) stays centred */
            if (!port_hud || bitmap_hud)
#endif
            s1pTimer(joint);
            s1pTarget((CameraState2 *)camera, zoid);
            s1pWpTgt(camera, zoid);
            sDispArea(camera, joint);
#ifdef ZOIDS_PORT64
            if (port_hud) { /* publish: the weapon panel's part is filled too */
                port_ui_hud(&h);
                port_hud_out = 0;
            }
#endif
        }
    }
}

void sDispGameFilter(s32 index, s32 mode)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { sDispGameFilter_vs3(index, mode); return; }
#endif
    s32 next;

    if (index < 0)
        return;
    if (index > 2)
        return;
    if (jobjFilter[index] == (void *)0)
        return;
    if (dspFilter == 0)
        return;
    if (anmFilter[index] == -1) {
        if (mode == 0)
            return;
        if (mode == 1)
            next = 0;
        else
            next = 3;
        LoadArcAnimModel2(dspFilter, jobjFilter[index], 0, next);
        anmFilter[index] = next;
        return;
    }
    if (jobjAnim(jobjFilter[index]) != 0) {
        next = anmFilter[index];
        switch (next) {
        case 0:
            next = 1;
            break;
        case 1:
            if (mode != 1)
                next = 2;
            break;
        case 2:
            next = -1;
            break;
        case 3:
            next = 4;
            break;
        case 4:
            if (mode != 2)
                next = 5;
            break;
        case 5:
            next = -1;
            break;
        default:
            return;
        }
        if (next != anmFilter[index]) {
            if (next != -1) {
                LoadArcAnimModel2(dspFilter, jobjFilter[index], 0, next);
                jobjAnim(jobjFilter[index]);
            }
            anmFilter[index] = next;
        }
        if (next == -1)
            return;
    }
    jobjDispAll(jobjFilter[index]);
}
void sDispFilter(DispCamera *camera, ZoidState *zoid)
{
    s32 index;
    s32 hit;
    s32 mode;

    if (zoid == (void *)0)
        return;
    index = camera->half;
    if (sCamNN == 1)
        index = 0;
    hit = 0;
    mode = 0;
    if (zoid->ally_smoke_timer != 0 || zoid->enemy_smoke_timer != 0)
        hit = 1;
    if (hit != 0)
        mode = 1;
    sDispGameFilter(index, mode);
}

// VS III advances the visual animation once per step, even when a draw
// is skipped. A replica can first see the fade halfway through a round end.
void sDispResultStep_vs3(int previous, int phase, int rate)
{
    if (phase < 2 || phase > 6 || !dspFilter || !dspFilter->models[0]) return;
    if (phase < 4 && previous < 2) {
        SetAnimArc2(dspFilter, 0, 0);
        --rate;
    } else if (phase >= 4 && previous < 4) {
        SetAnimArc2(dspFilter, 0, 1);
    }
    while (rate-- > 0) jobjAnim(dspFilter->models[0]);
}

void sDispFilterG(void)
{
    if (dspFilter == (void *)0)
        return;
    if (dspFilter->models[0] == (void *)0)
        return;
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) {
        if (gameEndF >= 2) jobjDispAll(dspFilter->models[0]);
        return;
    }
#endif
    switch (gameEndF) {
    case 0:
    case 1:
        return;
    case 2:
        SetAnimArc2(dspFilter, 0, 0);
        gameEndF = 3;
        break;
    case 3:
        if (jobjAnim(dspFilter->models[0]) != 0) {
            gameEndF = 4;
            SetAnimArc2(dspFilter, 0, 1);
            jobjAnim(dspFilter->models[0]);
        }
        break;
    case 4:
    case 5:
    case 6:
        jobjAnim(dspFilter->models[0]);
        break;
    }
    jobjDispAll(dspFilter->models[0]);
}

void sDispFilterB(void)
{
    if (dspFilter == (void *)0)
        return;
    if (dspFilter->models[0] == (void *)0)
        return;
    if (gameEndF == 7)
        gameEndF = 8;
    if (gameEndF == 6)
        gameEndF = 7;
}
#pragma force_active on
s32 onTime;
ModelArchive *dspSearch;
ModelArchive *dspScope;
ModelArchive *dspOrder;
ModelArchive *dspMessage;
ModelArchive *dspWarn;
ModelArchive *dspBP;
ModelArchive *dspPause;
ModelArchive *dspContinue;
ModelArchive *dspDemoPress;
HSD_JObj *dspJobjEx3[4];
s32 dspAnmEx3[4];
s32 dspAnmEx3n[4];
ModelArchive *dspRader;
ModelArchive *dspPartner;
s32 dspPartnerMsgV;
s32 dspPartnerMsgM;
s32 dspPartnerMsgB;
s32 dspPartnerMsgA;
ModelArchive *dspPoint;
ModelArchive *dspPos00;
s32 menuRet;
#pragma force_active off

extern MessageCamera sCamera[];
extern s32 winF;
#ifdef ZOIDS_PORT64
extern s32 bp4pNm[10];
#endif
extern void sDispLoadPartsMessage(void);
extern s32 getEndF(HSD_JObj *joint);
extern s32 HSD_Randi(s32 maximum);

extern void HSD_CObjGetScissor(struct HSD_CObj *cobj, u16 *scissor);
extern void HSD_CObjSetScissor(struct HSD_CObj *cobj, u16 *scissor);
extern s32 HSD_CObjSetCurrent(struct HSD_CObj *cobj);
extern void HSD_CObjEndCurrent(void);
extern void HSD_LObjSetupInit(struct HSD_CObj *cobj);
extern void HSD_LObjSetCurrentAll(struct HSD_LObj *lobj);
extern void GXSetCullMode(s32 mode);
extern void HSD_SetZSortMode(s32 a, s32 b);
extern void sDispFilter(DispCamera *camera, ZoidState *zoid);
extern void sDispDemoPress(DispCamera *camera);
extern void sDispLoadPartsMessage(void);
extern void sDispLoadPartsContinue(void);
extern void sDispLoadPartsBP(void);
extern void sDispMessage(DispCamera *camera);
extern void sDispNext(DispCamera *camera);

void sDisp(DispCamera *camera)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { sDisp_vs3(camera); return; }
#endif
    u16 scissor[6];
    s32 filtered;
    struct HSD_CObj *cobj;

    if (camera == (void *)0)
        return;
    cobj = camera->cobj;
    if (cobj == (void *)0)
        return;
    filtered = 0;
    HSD_CObjGetScissor(camera->cobj, scissor);
    if (dsp1p != 0)
        HSD_CObjSetScissor(dsp1p->camera, scissor);
    if (dspMessage != 0)
        HSD_CObjSetScissor(dspMessage->camera, scissor);
    HSD_SetZSortMode(0, 0);
    if (dsp1p != 0 && HSD_CObjSetCurrent(dsp1p->camera) != 0) {
        HSD_LObjSetCurrentAll(camera->lights);
        HSD_LObjSetupInit(dsp1p->camera);
        GXSetCullMode(0);
        sDispFilter(camera, camera->zoid);
        filtered = 1;
        sDispFilterG();
        if (gameEndF < 3)
            sDisp1pA(camera);
        {
            BL_MENU_CAMERA(pause ? "pause" : 0);
            sDispPause((PauseCamera *)camera);
        }
        sDispDemoPress(camera);
        HSD_CObjEndCurrent();
    }
    if (gameEndF >= 4)
        sDispPurgePartsGame();
    if (gameEndF >= 4)
        sDispLoadPartsMessage();
    if (gameEndF >= 9)
        sDispLoadPartsContinue();
    if (gameEndF == 11 && GameMode.game_type == 1)
        sDispLoadPartsBP();
    if (dspMessage != 0 && HSD_CObjSetCurrent(dspMessage->camera) != 0) {
        BL_MENU_CAMERA(gameEndF >= 4 ? "results" : 0);
        HSD_LObjSetCurrentAll(camera->lights);
        HSD_LObjSetupInit(dspMessage->camera);
        GXSetCullMode(0);
        if (filtered == 0)
            sDispFilterG();
        if (gameEndF >= 4)
            sDispMessage(camera);
        sDispFilterB();
        sDispBP(camera);
        sDispNext(camera);
        HSD_CObjEndCurrent();
        GXSetCullMode(2);
    }
    HSD_SetZSortMode(1, 1);
}

void dispAnim(void *arg)
{
    sDispPartnerAnim(arg);
    sDispOrderAnim(arg);
}
extern void *camTmp;

void sDispAnim(void)
{
    void *camera;
    s32 i;

    if (dsp1p != 0)
        jobjAnim(dsp1p->models[14]);
    for (i = 0; i < 4; i++) {
        camera = (u8 *)sCamera + i * 0x5B0; /* 64-bit sizeof(CameraState2/Cam3); was 0x590 */
        camTmp = camera;
        if (*(void **)((u8 *)camTmp + P64SZ(0x244, 0x258)) != 0) /* CameraState2.cobj */
            dispAnim(camera);
    }
    camTmp = sCamera;
}
#pragma force_active on
ModelArchive *dspFilter;
s32 dspPartnerMsgF;
s32 dspPartnerMsgTm2;
s32 dspPartnerMsgTm;
s32 dspPartnerMsg;
ModelArchive *dsp1p;
s32 dspOrderAI;
u32 dspOrderTm;
s32 gameTime;
u16 dlgzoidno;
u16 dlgpartsno;
u16 dlgpersonno;
s32 pBak = -1;
#pragma force_active off
}
