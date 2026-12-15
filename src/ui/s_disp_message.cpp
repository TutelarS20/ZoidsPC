#include "../../port/src/port_menu_scope.h"
extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "s_disp_internal.h"
void sDispMessageMe(MessageCamera *camera)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { sDispMessageMe_vs3(camera); return; }
#endif
    s32 tblA[4] = { 2, 0, 2, 1 };
    s32 tblB[4] = { 8, 7, 8, 8 };
    HSD_JObj *joint;
    HSD_JObj *target;
    HSD_JObj *child;
    s32 pick;
    s32 value;
    static s8 bJa;

    if (gameEndF >= 4) {
        if (gameEndF == 4)
            sDispLoadPartsMessage();
        if (dspMessage != 0) {
            joint = dspMessage->models[5];
            if (joint != (void *)0) {
                if (gameEndF <= 11) {
                    target = 0;
                    if (dspPos00 != 0) {
                        if (sCamNN == 2)
                            target = GetChild(dspPos00->models[sCamNS + 1], 0, camera->half, 10, -1, -1);
                    }
                    if (target != 0)
                        jobjCopyPos(target, joint);
                    if (camera == (MessageCamera *)sCamera)
                        jobjAnim(joint);
                    if (gameEndF == 4) {
                        bJa = 0;
                        return;
                    }
                    if (winF != 0) {
                        switch (bJa) {
                        case 0:
                            Zoid[0].rumble_timer = 0;
                            Zoid[1].rumble_timer = 0;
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
                            bJa = 1;
                            return;
                        case 1:
                            if (getEndF(joint) != 0) {
                                SetAnimArc2(dspMessage, 5, 1);
                                bJa = 2;
                            }
                            break;
                        case 2:
                            if (gameEndF == 6)
                                bJa = 3;
                            else
                                getEndF(joint);
                            break;
                        case 3:
                            SetAnimArc2(dspMessage, 5, 2);
                            bJa = 4;
                            break;
                        case 4:
                            if (getEndF(joint) != 0) {
                                SetAnimArc2(dspMessage, 5, 3);
                                bJa = 5;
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
#ifdef ZOIDS_PORT64
                         /* the port's interface draws the dark band and the words (port/ui
                            result.rml); split screens (pick 3/4) and game type 4 keep the 3D. */
                         const bool port_result=port_ui_game_ready() && !port_ui_panels_off() &&
                                                sCamNN==1 && pick>=0 && pick<=2;
                         if (port_result) {
                            struct PortResult r;
                            r.pick = pick;
                            r.phase = bJa;
                            port_ui_result(&r);
                         }
                         if (!port_result || port_dbg_int("native_text"))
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
extern s32 gameContinueTm;
extern void SetAnimArc2(ModelArchive *archive, s32 model, s32 selected);

void sDispContinue(void *enable)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { sDispContinue_vs3(enable); return; }
#endif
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
    for (i = 0; i < 4; i++) {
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
#ifdef ZOIDS_PORT64
    // The continue counter is a bank of individually animated digit models.
    if (time>=0 && time<10) {
        HSD_JObj *d=GetChild(count,0,time,-1,-1,-1);
        if (port_text_model_digit(d,d,time)) {
            jobjDisp(count);
            return;
        }
    }
#endif
    jobjDispAll(count);
}
void sDispMessage(DispCamera *camera)
{
    sDispMessageMe((MessageCamera *)camera);
    sDispContinue(camera);
}

void PartnerFaceV(s32 message, s32 duration, s32 mode, s32 value)
{
    dspPartnerMsg = message;
    dspPartnerMsgTm = duration;
    dspPartnerMsgM = mode;
    dspPartnerMsgV = value;
}

void PartnerFace(s32 message, s32 duration)
{
    PartnerFaceV(message, duration, -1, -1);
}
#ifdef ZOIDS_PORT64
extern u8 sPad[9][0x88];
#endif
extern void sPutFontRectC(char *text, HSD_JObj *top_left, HSD_JObj *bottom_right, GXColor color, GXColor shadow, s32 alpha, s32 flags);

#ifdef ZOIDS_PORT64
static bool use_port_pause()
{
    return port_ui_game_ready() && !port_ui_panels_off() && sCamNN == 1 &&
           GameMode.game_type != 2 && GameMode.game_type != 4;
}
#endif

void sDispPause(PauseCamera *camera)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { sDispPause_vs3(camera); return; }
#endif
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
    if (camera->pad == pad)
        mine = 1;
    else
        mine = 0;
    sDispGameFilter(2, (pause == 0 || PAD_START(pad) != 0) ? 0 : 1);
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
        HiddenParts(GetChild(root, 0, 2, -1, -1, -1), GameMode.game_type != 2 || pause != 1);
        HiddenParts(GetChild(root, 0, 3, -1, -1, -1), GameMode.game_type != 2 || pause != 2);
        if (mine != 0) {
            if (jobjAnim(root) != 0) {
                SetAnimArc2(dspPause, 0, 1);
                jobjAnim(root);
            }
        }
#ifdef ZOIDS_PORT64
        if (!port_pause || port_dbg_int("native_text"))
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
            if (!port_pause || port_dbg_int("native_text"))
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
            child = GetChild(info, 0, 1, -1, -1, -1);
            end = GetChild(info, 0, 1, 0, -1, -1);
            sPutFontRectC(mgI.victory_text, child, end, (GXColor){ 255, 255, 255, 255 }, (GXColor){ 0, 0, 0, 0 }, 0, 2);
        }
    }
}

extern void SeOn(s32 id);

void sDispPauseProc(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { sDispPauseProc_vs3(); return; }
#endif
    HSD_JObj *root;
    HSD_JObj *cursor;
    HSD_JObj *select;
    HSD_JObj *extra;
    PausePad *pad;
    s32 index;

    if (dspPause != 0) {
        root = dspPause->models[0];
        cursor = dspPause->models[7];
        select = dspPause->models[8];
        extra = dspPause->models[9];
        if (root != 0) {
            if (pBak != pause) {
                SetAnimArc2(dspPause, 0, 0);
                if (cursor != 0)
                    SetAnimArc2(dspPause, 7, 0);
                if (select != 0)
                    SetAnimArc2(dspPause, 8, 0);
                jobjAnim(root);
                pBak = pause;
                menuRet = 0;
            }
            pad = (PausePad *)sPad1;
            if (pause == 2)
                pad = (PausePad *)sPad2;
            if (pad->field_4E == 0) {
                if (pad->field_58 != 0 || pad->field_57 != 0) {
#ifdef ZOIDS_PORT64
                    menuRet = port_pause_move(menuRet, pad->field_57, use_port_pause());
#else
                    menuRet = 1 - menuRet;
#endif
                    SeOn(0x71);
                }
                if (pad->field_48 != 0 && pad->field_42 == 0) {
#ifdef ZOIDS_PORT64
                    if (menuRet == PORT_PAUSE_REPORT) {
                        port_pause_report();
                        return;
                    }
#endif
                    index = -1;
                    if (menuRet == 1) {
                        if (GameMode.game_type == 2) {
                            if (pause != 0)
                                index = pause - 1;
                        } else {
                            index = 0;
                        }
                        gameTime = 0;
                        if (index != -1) {
                            Zoid[index].health = 0;
                            Zoid[index].knockback[0] = 3.0f;
                            Zoid[index].knockback[1] = 0.0f;
                            Zoid[index].knockback[2] = 0.0f;
                            Zoid[index].requested_action = 0x22;
                        }
                    }
                    pause = 0;
                    pad->pressed_a = 0;
                    SeOn(0x10);
                }
                if (pad->pressed_b != 0 && pause != 0) {
                    pause = 0;
                    SeOn(0x6c);
                }
            }
        }
    }
}
extern s32 bpTm;
extern s32 bp[12];

void sDispBP(void *enable)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { sDispBP_vs3(enable); return; }
#endif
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
            HiddenParts(GetChild(root, 0, 9, i, -1, -1), ((s32 *)&GameMode)[14] - 1 != i);
    }
    jobjDispAll(root);
    sMakeMatrix(root);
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
#undef lit_1819
#define lit_1819 "%06d"
void sDispNext(DispCamera *enable)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { sDispNext_vs3(enable); return; }
#endif
    HSD_JObj *joint;
    HSD_JObj *child;
    s32 index;

    if (enable == 0)
        return;
    if (dspMessage == 0)
        return;
    joint = dspMessage->models[5];
    if (gameEndF != 13)
        return;
    if (*(s32 *)((u8 *)&GameMode + 0x18) == 11)
        index = 6;
    else
        index = 5;
    child = GetChild(joint, 0, index, -1, -1, -1);
    if (jobjAnim(joint) != 0)
        SetAnimArc2(dspMessage, 5, 1);
    sMakeMatrix(joint);
    jobjDispAll(child);
}
extern "C" int port_menu_scene_active(void);
void sDispDemoPress(DispCamera *enable)
{
    if (enable == 0)
        return;
    if (dspDemoPress == 0)
        return;
    if (GameMode.game_type != 9)
        return;
    if (port_menu_scene_active())
        return;
    if ((vsyncN & 0x10) == 0)
        return;
    BL_MENU_CAMERA("demo_prompt");
    jobjDispAll(dspDemoPress->models[0]);
}
}
