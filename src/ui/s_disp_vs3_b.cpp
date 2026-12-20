#ifdef ZOIDS_PORT64
#include "../../port/src/port_menu_scope.h"
#include "../../port/src/localization.h"
#ifdef __ANDROID__
#include "../../port/src/port_ui_game.h"
#endif
extern "C" {
#include "../../port/src/net_internal.h"
#include "../../port/src/net_zoids.h"
#include "../../port/src/port_online_result.h"
#include "../../port/game/net_zoids_visual.h"
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "types.h"
#include "s_disp_vs3_internal.h"

extern void SetAnimArc2(ModelArchive *archive, s32 model, s32 selected);
extern HSD_JObj *GetChild(HSD_JObj *joint, s32 first, s32 second, s32 third, s32 fourth, s32 fifth);
extern void HSD_JObjDisp(HSD_JObj *joint, void *a, s32 b, s32 c);
extern void LoadArcAnimModel2(ModelArchive *archive, HSD_JObj *joint, s32 animation, s32 state);
extern void sDispOrder(DispCamera *camera);
extern void sDispPartner(DispCamera *camera);
extern void s1pZdHP(DispCamera *camera, ZoidState *zoid, ModelArchive *archive, HSD_JObj *joint);
extern void s1pEX(DispCamera *camera, ZoidState *zoid, HSD_JObj *joint);
extern void s1pZdDmg1(ZoidState *zoid, ModelArchive *archive, HSD_JObj *joint);
extern void s1pRader(DispCamera *camera, ZoidState *zoid, HSD_JObj *joint);
extern void s1pWpTgt(DispCamera *camera, ZoidState *zoid);
extern void sDispArea(DispCamera *camera, HSD_JObj *joint);
extern MessageCamera sCamera[];
extern s32 winF;
struct MissionResultView { u32 attempt, result_tick; u8 result, reason; };
extern int mission_result_view(struct MissionResultView *view);
extern int port_net_mission_player_zoid(int role);
extern s32 bp4pNm[10];
extern void sDispLoadPartsMessage(void);
extern s32 getEndF(HSD_JObj *joint);
extern s32 HSD_Randi(s32 maximum);
extern s32 gameContinueTm;
extern u8 sPad[9][0x88];
extern void sPutFontRectC(char *text, HSD_JObj *top_left, HSD_JObj *bottom_right, GXColor color, GXColor shadow, s32 alpha, s32 flags);
extern void SeOn(s32 id);
extern s32 bpTm;
extern s32 bp[12];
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
extern void sDispLoadPartsContinue(void);
extern void sDispLoadPartsBP(void);
extern void sDispNext(DispCamera *camera);
extern u32 dspOrderTm;
extern s32 grdObjAliveN(s32 index);
void sDisp1pA(DispCamera *camera);
void sDispScope(ScopeCamera *camera, HSD_JObj *joint);
void sDispFilterG(void);
void sDispBP(void *enable);
void s1pWeapon(WeaponCamera *camera, ZoidState *zoid, HSD_JObj *joint);
void s1pOption(WeaponCamera *camera, ZoidState *zoid, HSD_JObj *parent);
void s1pTarget(CameraState2 *camera, ZoidState *zoid);
void s1pTimer(HSD_JObj *joint);

#ifdef ZOIDS_PORT64
void sDispOrderAnim_vs3(void *arg)
{
    s32 order[5] = {-1, 0, 3, 1, 2};
    ZoidState *zoid;
    OrderData *data;
    s32 ai;
    s32 current;
    s32 previous;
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
        // VS3: unsure: the VS III AI previous-order field may have a different port layout.
        previous = order[*(s32 *)((u8 *)data + 0x90)];
        root = dspOrder->models[0];
        if (root != 0) {
            for (i = 0; i < 4; i++) {
                child = GetChild(root, 0, i, -1, -1, -1);
                HiddenParts(child, current != i);
                child = GetChild(root, 0, i, 0, -1, -1);
                HiddenParts(child, current == i);
                child = GetChild(root, 0, i, 0, 0, -1);
                HiddenParts(child, dspPartnerMsgF == 0 || current == i || previous == i);
            }
        }
    }
}
#endif

#ifdef ZOIDS_PORT64
static int mission_object_lock_valid(ZoidState *zoid)
{
    if (!zoid || !zoid->joint || zoid->death_started ||
        !zoid_vs3(zoid)->b_1e87)
        return 0;
    s32 object = zoid_vs3(zoid)->object_index_1e89;
    return object < 50 && grdObjAliveN(object);
}

static void sDispFrame_vs3(DispCamera *camera, HSD_JObj *joint)
{
    if (sCamNN == 1) return;
    // VS3: unsure: unsupported camera counts use the two-player layout.
    s32 index = camera->half + (sCamNN == 4 ? 4 : sCamNS * 2);
    HSD_JObj *frame = GetChild(dsp1p->models[15], 0, index, -1, -1, -1);
    if (frame) { jobjCopyPos(joint, frame); jobjDispAll(frame); }
}
static void s1pTargetObj_vs3(CameraState2 *camera, ZoidState *zoid)
{
    if (net_mission_active() &&
        !mission_object_lock_valid(zoid))
        return;
    if (!dsp1p || !zoid_vs3(zoid)->b_1e87) return;
    HSD_JObj *target = grdObjGetJObj(zoid_vs3(zoid)->object_index_1e89);
    if (!target) return;
    Vec3 position = { target->matrix[0][3], target->matrix[1][3], target->matrix[2][3] };
    s32 pt[2];
    if (!sCameraPt2d(camera, &position, pt)) return;
    HSD_JObj *marker = GetChild(dsp1p->models[14], 0, 4, -1, -1, -1);
    HSD_JObjSetTranslateX(marker, (pt[0] - 320) / 10.0);
    HSD_JObjSetTranslateY(marker, (240 - pt[1]) / 10.0);
    jobjDisp(marker);
}
void sDisp1pA_vs3(DispCamera *camera)
{
    if (port_menu_scene_active()) return;
    ZoidState *zoid;
    HSD_JObj *joint;
    HSD_JObj *target;

    if (!camera) return;
    zoid = camera->zoid;
    const ZbHud *official = zb_join_hud();
    if (zb_join_visual_active() && !net_mission_active()) {
        const int slot = zoids_roster_slot_for_identity(zoids_lobby_player());
        if (!official || slot < 0 || zoid != &Zoid[slot]) return;
    }
    if (net_mission_active()) {
        s32 local_slot = port_net_mission_player_zoid(net_role());
        if (local_slot < 0 || local_slot >= 16 ||
            camera->zoid != &Zoid[local_slot])
            return;
        zoid = &Zoid[local_slot];
    }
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
            } else if (sCamNN == 4) {
                joint = GetChild(dspPos00->models[3], 0, camera->half, -1, -1, -1);
            } else {
                joint = GetChild(dspPos00->models[1 + sCamNS], 0, camera->half, -1, -1, -1);
            }
        }
        if (joint != (void *)0) {
            sDispFrame_vs3(camera, joint);
            if (gameEndF >= 3) return;
#ifdef ZOIDS_PORT64
#ifdef __ANDROID__
            if (!pause && !gameEndF && !zoids_lobby_paused() && !port_zoids_result_active())
                port_android_mark_hud();
#endif
            s32 port_hud = port_ui_game_ready() && !port_ui_panels_off() && sCamNN == 1;
            struct PortHud h = {}; /* lives to the block's end; s1pWeapon fills its part */
            port_hud_out = port_hud ? &h : 0;
            h.vector = port_hud && port_config_hud_vector();
            s1pAnchor(0); /* centre: the scope's overlays stay centred */
#endif
            sDispScope((ScopeCamera *)camera, joint);
#ifdef ZOIDS_PORT64
            s1pAnchor(-1); /* left: the order / partner panels and HP gauges */
#endif
            sDispOrder(camera);
            sDispPartner(camera);
#ifdef ZOIDS_PORT64
            if (port_hud && official) {
                h.hp = official->hp;
                h.hp_max = official->max_hp;
                h.timer = official->timer > 0 ? official->timer / 60 : -1;
                h.warn = official->timer <= 1800;
                for (int i = 0; i < 6; ++i) {
                    h.part_hp[i] = official->part_hp[i];
                    h.part_hp_max[i] = official->part_max[i];
                }
                h.option_type = official->option_type;
                h.option_energy = official->energy;
                h.option_energy_max = official->max_energy;
                h.option_ready = official->option_ready;
                h.weapon_count = official->mount_count;
                h.weapon_index = official->selected;
            } else if (port_hud) {
                /* the port's interface draws the HP bar (the game draws no 3D bar here) */
                if (!net_mission_active() &&
                    zoid->max_health <= 0) /* as s1pZdHP did */
                    zoid->max_health = 100;
                h.hp = zoid->health;
                h.hp_max = zoid->max_health;
                h.timer = gameTime > 0 ? gameTime / 60 : -1;
                h.warn = gameTime <= 1800;
                h.paused = pause != 0;
                {
                    s32 n;
                    for (n = 0; n < 6; ++n) {
                        h.part_hp[n] = zoid->damages[n].health;
                        h.part_hp_max[n] = zoid->damages[n].maximum_health;
                    }
                    h.option_type = zoid->option_type;
                    h.option_energy = zoid->option_energy;
                    h.option_energy_max = zoid->option_energy_max;
                    h.option_ready = zoid->option_energy_max == zoid->option_energy ||
                                     (s8)zoid->option_use_state != 0;
                    h.weapon_count = zoid->weapon_mount_count;
                    h.weapon_index = zoid->selected_weapon_mount;
                }
            } else if (!net_mission_active())
#endif
            s1pZdHP(camera, zoid, dsp1p, joint);
            s1pEX(camera, zoid, joint);
#ifdef ZOIDS_PORT64
            s1pAnchor(1); /* right: the option window */
#endif
            if (!port_hud || !port_config_hud_vector()) s1pOption((WeaponCamera *)camera, zoid, joint);
#ifdef ZOIDS_PORT64
            s1pAnchor(-1); /* left: the damage display */
#endif
            if (!port_hud || !port_config_hud_vector()) s1pZdDmg1(zoid, dsp1p, joint);
#ifdef ZOIDS_PORT64
            s1pAnchor(1); /* right: the weapon list and radar */
#endif
            s1pWeapon((WeaponCamera *)camera, zoid, joint);
            s1pRader(camera, zoid, joint);
#ifdef ZOIDS_PORT64
            s1pAnchor(0); /* centre: the timer, targets and area; leaves it at
                             0 so what follows (pause, messages) stays centred */
            if (!port_hud && !zoids_lobby_paused() && !port_zoids_result_active())
#endif
            s1pTimer(joint);
            s1pTarget((CameraState2 *)camera, zoid);
            if (!official)
                s1pTargetObj_vs3((CameraState2 *)camera, zoid);
            if (!official || official->hp > 0)
                s1pWpTgt(camera, zoid);
            sDispArea(camera, joint);
#ifdef ZOIDS_PORT64
            if (port_hud) { /* publish: the weapon panel's part is filled too */
                port_ui_hud(&h);
                if (official) zb_report_hud_drawn(h.hp, h.hp_max, h.ammo, h.lock);
                port_hud_out = 0;
            }
#endif
        }
    }
}
#endif

#ifdef ZOIDS_PORT64
void sDispGameFilter_vs3(s32 index, s32 mode)
{
    s32 next;

    if (index < 0)
        return;
    if (index > 4)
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
#endif

#ifdef ZOIDS_PORT64
// Phase 4 can be skipped by rendering or omitted by the replica.
static s8 result_message_phase;

void sDispMessageMe_vs3(MessageCamera *camera)
{
    s32 tblA[4] = { 2, 0, 2, 1 };
    s32 tblB[4] = { 8, 7, 8, 8 };
    HSD_JObj *joint;
    HSD_JObj *target;
    HSD_JObj *child;
    s32 pick;
    s32 value;


    if (gameEndF >= 4) {
        if (gameEndF == 4)
            sDispLoadPartsMessage();
        if (dspMessage != 0) {
            joint = dspMessage->models[5];
            if (joint != (void *)0) {
                if (gameEndF <= 11) {
                    target = 0;
                    if (dspPos00 != 0) {
                        if (sCamNN == 4)
                            target = GetChild(dspPos00->models[3], 0, camera->half, 10, -1, -1);
                        if (sCamNN == 2)
                            target = GetChild(dspPos00->models[sCamNS + 1], 0, camera->half, 10, -1, -1);
                    }
                    if (target != 0)
                        jobjCopyPos(target, joint);
                    if (camera == (MessageCamera *)sCamera)
                        jobjAnim(joint);
                    if (gameEndF == 4) {
                        result_message_phase = 0;
                        return;
                    }
                    if (winF != 0) {
                        switch (result_message_phase) {
                        case 0:
                            Zoid[0].rumble_timer = 0;
                            Zoid[1].rumble_timer = 0;
                            Zoid[2].rumble_timer = 0;
                            Zoid[3].rumble_timer = 0;
                            if (GameMode.game_type == 1 && camera->zoid == 0 && winF == 1) {
                                value = HSD_Randi(4) + 7;
                                if (value < 7)
                                    value = 7;
                                if (value > 10) {
                                    (void)value;
                                    (void)value;
                                }
                            }
                            SetAnimArc2(dspMessage, 5, 0);
                            result_message_phase = 1;
                            return;
                        case 1:
                            if (getEndF(joint) != 0) {
                                SetAnimArc2(dspMessage, 5, 1);
                                result_message_phase = 2;
                            }
                            break;
                        case 2:
                            if (gameEndF == 6)
                                result_message_phase = 3;
                            else
                                getEndF(joint);
                            break;
                        case 3:
                            SetAnimArc2(dspMessage, 5, 2);
                            result_message_phase = 4;
                            break;
                        case 4:
                            if (getEndF(joint) != 0) {
                                SetAnimArc2(dspMessage, 5, 3);
                                result_message_phase = 5;
                                return;
                            }
                            break;
                        case 5:
                            return;
                        }
                        pick = tblA[winF];
                        if (sCamNN == 2) {
                            if (pick == 0) {
                                if (camera->half == 0)
                                    pick = 3;
                                else
                                    pick = 4;
                            }
                            if (pick == 1) {
                                if (camera->half == 0)
                                    pick = 4;
                                else
                                    pick = 3;
                            }
                        }
                        if (GameMode.game_type == 4)
                            pick = tblB[winF];
                        if (GameMode.game_type == 5) {
                            s32 winner = *(s32 *)((u8 *)&GameMode + 0x4c);
                            // VS3: unsure: a draw assumes the camera has a zoid, as in the original.
                            if (winner == -1)
                                pick = camera->zoid && bp4pNm[camera->zoid->slot] == 1 ? 2 : 4;
                            else
                                pick = camera->zoid && winner == camera->zoid->slot ? 3 : 4;
                        }
#ifdef ZOIDS_PORT64
                        /* the port's interface draws the dark band and the words (port/ui
                           result.rml); split screens (pick 3/4) and game type 4 keep the 3D. */
                        if (port_ui_game_ready() && !port_ui_panels_off() && sCamNN == 1 &&
                            pick >= 0 && pick <= 2) {
                            struct PortResult r;
                            r.pick = pick;
                            r.phase = result_message_phase;
                            port_ui_result(&r);
                        } else
#endif
                        {
                            child = GetChild(joint, 0, 9, -1, -1, -1);
                            HiddenParts(child, 0);
                            jobjDisp(child);
                            child = GetChild(joint, 0, pick, -1, -1, -1);
                            HiddenParts(child, 0);
                            jobjDisp(child);
                        }
                    }
                }
            }
        }
    }
}
#endif

#ifdef ZOIDS_PORT64
void sDispContinue_vs3(void *enable)
{
    s32 time;
    HSD_JObj *yes;
    HSD_JObj *count;
    static s32 cont;
    s32 i;
    HSD_JObj *base;
    s32 dead;
    HSD_JObj *no;

    if (gameEndF < 9) {
        cont = 0;
        return;
    }
    if (dspContinue == 0)
        return;
    if (enable == (void *)0)
        return;
    if (gameEndF >= 11)
        return;
    if (GameMode.game_type != 1)
        return;
    base = dspContinue->models[0];
    yes = dspContinue->models[1];
    no = dspContinue->models[2];
    count = dspContinue->models[3];
    if (base == (void *)0)
        return;
    if (yes == (void *)0)
        return;
    if (no == (void *)0)
        return;
    if (count == (void *)0)
        return;
    if (jobjAnim(yes) != 0)
        SetAnimArc2(dspContinue, 1, GameMode.win == 3 ? 2 : 1);
    if (jobjAnim(no) != 0)
        SetAnimArc2(dspContinue, 2, GameMode.win == 0 ? 2 : 1);
    jobjAnim(count);
    switch (cont) {
    case 0:
        SetAnimArc2(dspContinue, 0, 1);
        SetAnimArc2(dspContinue, 3, 1);
        cont = 1;
        break;
    case 1:
        jobjAnim(base);
        if (gameEndF == 10) {
            SetAnimArc2(dspContinue, 0, 2);
            SetAnimArc2(dspContinue, 3, 2);
            cont = 2;
        }
        break;
    case 2:
        if (jobjAnim(base) != 0) {
            gameEndF = 12;
            return;
        }
        break;
    }
    for (i = 0; i < 6; i++) {
        HiddenParts(GetChild(base, 0, i, -1, -1, -1), i != 0);
        dead = 1;
    }
    jobjDispAll(base);
    if (gameContinueTm > 0) {
        jobjDispAll(yes);
        jobjDispAll(no);
    } else if (GameMode.win == 3) {
        jobjDispAll(yes);
    } else {
        jobjDispAll(no);
    }
    time = gameContinueTm / 60;
    if (time >= 0 && time < 10) {
        for (i = 0; i < 10; i++) {
            HiddenParts(GetChild(count, 0, i, -1, -1, -1), time != i);
            dead = 1;
        }
    }
    if (GameMode.win == 3 && gameEndF == 10)
        return;
    jobjDispAll(count);
}
#endif

#ifdef ZOIDS_PORT64
static bool use_port_pause()
{
    return port_ui_game_ready() && !port_ui_dialogs_off() && sCamNN == 1 &&
           GameMode.game_type != 2 && GameMode.game_type != 4 && GameMode.game_type != 5;
}

void sDispPause_vs3(PauseCamera *camera)
{
    HSD_JObj *child;
    HSD_JObj *root;
    HSD_JObj *info;
    HSD_JObj *select;
    s32 mine;
    HSD_JObj *cursor;
    PadState *pad;
    HSD_JObj *end;

    if (camera == (void *)0)
        return;
    if (dspPause == 0)
        return;
    root = dspPause->models[0];
    select = dspPause->models[7];
    info = dspPause->models[8];
    cursor = dspPause->models[9];
    if (root == 0)
        return;
    pad = sPad1;
    if (pause == 2)
        pad = sPad2;
    if (pause != 0)
        pad = (PadState *)&sPad[ pause - 1 ];
    if (camera->pad == pad)
        mine = 1;
    else
        mine = 0;
    sDispGameFilter(4, (pause == 0 || PAD_START(pad) != 0) ? 0 : 1);
    if (pause == 0)
        return;
#ifdef ZOIDS_PORT64
    const bool port_pause = use_port_pause();
#endif
    if (pause == 0 || PAD_START(pad) == 0) {
#ifdef ZOIDS_PORT64
        if (port_pause) {
            struct PortPause p = {};
            p.sel = menuRet;
            port_ui_pause(&p);
        }
#endif
        HiddenParts(GetChild(root, 0, 0, -1, -1, -1), 1);
        HiddenParts(GetChild(root, 0, 1, -1, -1, -1), 0);
        for (s32 i = 0; i < 4; ++i)
            HiddenParts(GetChild(root, 0, i + 2, -1, -1, -1),
                        (GameMode.game_type != 2 && GameMode.game_type != 5) || pause != i + 1);
        if (mine != 0) {
            if (jobjAnim(root) != 0) {
                SetAnimArc2(dspPause, 0, 1);
                jobjAnim(root);
            }
        }
#ifdef ZOIDS_PORT64
        if (!port_pause)
#endif
            jobjDispAll(root);
        (void)mine;
        if (select != 0 && cursor != 0) {
            if (mine != 0) {
                child = GetChild(select, 0, 0, -1, -1, -1);
                if (jobjAnim(child) != 0) {
                    sSetAnim1(dspPause, 7, child, menuRet == 0 ? 2 : 1);
                    jobjAnim(child);
                }
                child = GetChild(select, 0, 1, -1, -1, -1);
                if (jobjAnim(child) != 0) {
                    sSetAnim1(dspPause, 7, child, menuRet == 1 ? 2 : 1);
                    jobjAnim(child);
                }
            }
#ifdef ZOIDS_PORT64
            if (!port_pause)
#endif
                jobjDispAll(select);
            if (GameMode.game_type == 2) {
                child = GetChild(select, 0, menuRet, pause, -1, -1);
                jobjCopyPos(child, cursor);
                sMakeMatrix(cursor);
                jobjDispAll(GetChild(cursor, 0, 2 - pause, -1, -1, -1));
            }
        }
        if (GameMode.game_type == 4 && info != 0) {
            if (jobjAnim(info) != 0) {
                SetAnimArc2(dspPause, 8, 1);
                jobjAnim(info);
            }
            jobjDispAll(info);
            sMakeMatrix(info);
            child = GetChild(info, 0, 0, -1, -1, -1);
            end = GetChild(info, 0, 0, 0, -1, -1);
            // VS3: unsure: this Shift-JIS label is supplied by the original archive's font.
            sPutFontRect((char *)"\x8f\x9f\x97\x98\x8f\xf0\x8c\x8f", child, end,
                         (GXColor){ 0, 255, 0, 255 }, (GXColor){ 0, 0, 0, 0 }, 0, 2);
            child = GetChild(info, 0, 1, -1, -1, -1);
            end = GetChild(info, 0, 1, 0, -1, -1);
            sPutFontRectC(mgI.victory_text, child, end, (GXColor){ 255, 255, 255, 255 }, (GXColor){ 0, 0, 0, 0 }, 0, 2);
        }
    }
}
#endif

#ifdef ZOIDS_PORT64
void sDispPauseProc_vs3(void)
{
    if (!dspPause || !dspPause->models[0])
        return;
    HSD_JObj *root = dspPause->models[0];
    if (pBak != pause) {
        SetAnimArc2(dspPause, 0, 0);
        if (dspPause->models[7]) SetAnimArc2(dspPause, 7, 0);
        if (dspPause->models[8]) SetAnimArc2(dspPause, 8, 0);
        jobjAnim(root);
        menuRet = 0;
        pBak = pause;
    }
    PausePad *pad = (PausePad *)(pause == 2 ? sPad2 : sPad1);
    if (pause != 0)
        pad = (PausePad *)sPad[pause - 1];
    if (pad->field_4E)
        return;
    if (pad->field_58 || pad->field_57) {
        menuRet = port_pause_move(menuRet, pad->field_57, use_port_pause());
        SeOn(0x71);
    }
    if (pad->field_48 && !pad->field_42) {
        if (menuRet == PORT_PAUSE_REPORT) {
            port_pause_report();
            return;
        }
        s32 index = -1;
        if (menuRet == 1) {
            if (GameMode.game_type == 2) {
                if (pause != 0) index = pause - 1;
            } else index = 0;
            if (pause != 0) index = pause - 1;
            gameTime = 0;
            if (index != -1) {
                GameMode.win = index;
                zoid_vs3(&Zoid[index])->init_field_148 = 1;
                Zoid[index].health = 0;
                Zoid[index].knockback[0] = 3.0f;
                Zoid[index].knockback[1] = 0.0f;
                Zoid[index].knockback[2] = 0.0f;
                Zoid[index].requested_action = 0x22;
                if (sCamNN == 4) {
                    u8 slot = Zoid[index].slot;
                    for (s32 i = 0; i < 16; ++i) {
                        if (Zoid[i].joint && Zoid[i].slot == slot &&
                            !Zoid[i].death_started && Zoid[i].health != 0) {
                            Zoid[i].health = 0;
                            Zoid[i].knockback[0] = 3.0f;
                            Zoid[i].knockback[1] = 0.0f;
                            Zoid[i].knockback[2] = 0.0f;
                            Zoid[i].requested_action = 0x22;
                        }
                    }
                }
            }
        }
        pause = 0;
        pad->pressed_a = 0;
        SeOn(0x10);
    }
    if (pad->pressed_b && pause != 0) {
        pause = 0;
        SeOn(0x6c);
    }
}
#endif

#ifdef ZOIDS_PORT64
void sDispBP_vs3(void *enable)
{
    char text[20];
    HSD_JObj *root;
    HSD_JObj *child;
    s32 total;
    s32 i;

    if (dspBP == 0)
        return;
    root = dspBP->models[0];
    if (enable == 0)
        return;
    if (((s32 *)&GameMode)[1] != 1)
        return;
    if (((s32 *)&GameMode)[3] != 2)
        return;
    if (gameEndF != 11)
        return;
    if (bpTm == 0) {
        SetAnimArc2(dspBP, 0, 0);
        bpTm = 1;
    }
    if (jobjAnim(root) != 0)
        SetAnimArc2(dspBP, 0, 1);
    if (root != 0) {
        for (i = 0; i < 5; i++)
            HiddenParts(GetChild(root, 0, 9, i, -1, -1), 5 - ((s32 *)&GameMode)[14] != i);
    }
    HiddenParts(GetChild(root, 0, 10, -1, -1, -1), 1);
    HiddenParts(GetChild(root, 0, 11, -1, -1, -1), 1);
    HiddenParts(GetChild(root, 0, 12, -1, -1, -1), 1);
    HSD_JObjSetMtxDirty(root);
    sMakeMatrix(root);
    jobjDispAll(root);
    for (i = 0, total = 0; i < 6; i++) {
        s32 index[6] = { 0, 1, 3, 4, 5, 6 };
        child = GetChild(root, 0, index[i], 0, -1, -1);
        if (i == 5)
            sprintf(text, "%06d", (&bp[6])[i]);
        else
            sprintf(text, "%04d", (&bp[6])[i]);
        if (i != 5)
            total += (&bp[6])[i];
        bp[11] = total;
        putAscJobj(child, 3, text);
    }
}
#endif

#ifdef ZOIDS_PORT64
void sDispNext_vs3(DispCamera *enable)
{
    HSD_JObj *joint;
    HSD_JObj *child;
    s32 index;

    if (enable == 0)
        return;
    if (dspMessage == 0)
        return;
    joint = dspMessage->models[5];
    if (GameMode.game_type != 1 || gameEndF != 13)
        return;
    if (*(s32 *)((u8 *)&GameMode + 0x18) == 9)
        index = 6;
    else
        index = 5;
    child = GetChild(joint, 0, index, -1, -1, -1);
    if (jobjAnim(joint) != 0)
        SetAnimArc2(dspMessage, 5, 1);
    sMakeMatrix(joint);
    jobjDispAll(child);
}
#endif

#ifdef ZOIDS_PORT64
static void jobjDispPos_vs3(HSD_JObj *joint, HSD_JObj *position)
{
    if (joint) {
        jobjCopyPos(position, joint);
        HSD_JObjDisp(joint, 0, 7, 0);
    }
}
// VS3: unsure: the help state is private to vs3_misc.cpp; its owner must
// expose this accessor with the current data, page, frame and page archive.
extern "C++" void getMsgHelpDisplayState_vs3(u8 **data, s32 *page,
                                             ModelArchive **frame, ModelArchive **picture);
extern "C++" s32 isMsgHelpPage_vs3(s32 page);
static void dispMsgHelpPage_vs3(void)
{
    u8 *data;
    s32 page;
    ModelArchive *frame, *picture;
    getMsgHelpDisplayState_vs3(&data, &page, &frame, &picture);
    if (!data || !frame || !frame->models[0]) return;
    HSD_JObj *root = frame->models[0];
    HSD_JObj *top = GetChild(root, 0, 1, -1, -1, -1);
    HSD_JObj *bottom = GetChild(root, 0, 1, 0, -1, -1);
    if (!isMsgHelpPage_vs3(page)) return;
    jobjAnim(root);
    jobjDispAll(root);
    GXColor white = {255, 255, 255, 255};
    GXColor clear = {0, 0, 0, 0};
    char *message = (char *)(data + page * 0x110 + 0x10);
    char translated[256];
    if (const char *line = port_tutorial_text(page)) {
        unsigned i = 0;
        // DrawFontChar00 uses CR for a new line, the catalogs use LF.
        while (i + 1 < sizeof translated && line[i]) {
            translated[i] = line[i] == '\n' ? '\r' : line[i];
            ++i;
        }
        translated[i] = 0;
        message = translated;
    }
    sPutFontRect(message, top, bottom, white, clear, 0, 2);
    // Page validation may have replaced the picture archive.
    getMsgHelpDisplayState_vs3(&data, &page, &frame, &picture);
    if (picture) {
        jobjAnim(picture->models[0]);
        jobjDispAll(picture->models[0]);
    }
}
static void sDispMissionBP_vs3(DispCamera *camera)
{
    if (!dspBP || !camera || GameMode.game_type != 4 || GameMode.win != 2 || gameEndF != 11) return;
    HSD_JObj *root = dspBP->models[0];
    if (bpTm == 0) { SetAnimArc2(dspBP, 0, 0); bpTm = 1; }
    if (!root) return;
    if (jobjAnim(root)) SetAnimArc2(dspBP, 0, 1);
    HSD_JObjSetMtxDirty(root);
    sMakeMatrix(root);
    HSD_JObj *marker = GetChild(root, 0, 10, -1, -1, -1);
    for (s32 i = 0; i < 5; ++i) {
        HSD_JObj *child = GetChild(root, 0, 9, i, -1, -1);
        if (child) HiddenParts(child, 0);
    }
    jobjDispAll(marker);
    // VS3: unsure: BL's rank field maps VS III GameMode +0x40.
    HSD_JObj *rank = GetChild(root, 0, 9, 5 - ((s32 *)&GameMode)[14], -1, -1);
    jobjDispPos_vs3(rank, marker);
}
void sDisp_vs3(DispCamera *camera)
{
    u16 scissor[6];
    s32 filtered;
    struct HSD_CObj *cobj;

    if (gameEndF < 4) result_message_phase = 0;
    if (camera == (void *)0)
        return;
    cobj = camera->cobj;
    if (cobj == (void *)0)
        return;
#ifdef ZOIDS_PORT64
    if (net_mission_active() &&
        net_mission_flow_enabled()) {
        MissionResultView view;
        if (mission_result_view(&view)) {
            if (port_ui_game_ready() && !port_ui_panels_off() &&
                sCamNN == 1) {
                struct PortResult result = {};
                result.pick = view.result == 1 ? 0 : view.result == 2 ? 1 : 2;
                result.phase = 1;
                port_ui_result(&result);
            }
            /* Terminal LAN presentation is read-only: do not run legacy
               filters, result callbacks, campaign panels, or pause logic. */
            return;
        }
    }
#endif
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
        sDisp1pA(camera);
        sDispPause((PauseCamera *)camera);
        sDispDemoPress(camera);
        HSD_CObjEndCurrent();
    }
    if (gameEndF >= 4)
        sDispPurgePartsGame();
    if (gameEndF >= 4)
        sDispLoadPartsMessage();
    if (gameEndF >= 9)
        sDispLoadPartsContinue();
    if (gameEndF == 11 && (GameMode.game_type == 1 || GameMode.game_type == 4))
        sDispLoadPartsBP();
    dispMsgHelpPage_vs3();
    if (dspMessage != 0 && HSD_CObjSetCurrent(dspMessage->camera) != 0) {
        HSD_LObjSetCurrentAll(camera->lights);
        HSD_LObjSetupInit(dspMessage->camera);
        GXSetCullMode(0);
        if (filtered == 0)
            sDispFilterG();
        if (gameEndF >= 4)
            sDispMessage(camera);
        if (GameMode.game_type == 1) sDispBP(camera);
        if (GameMode.game_type == 4) sDispMissionBP_vs3(camera);
        sDispNext(camera);
        HSD_CObjEndCurrent();
        GXSetCullMode(2);
    }
    HSD_SetZSortMode(1, 1);
}
#endif
}
#endif
