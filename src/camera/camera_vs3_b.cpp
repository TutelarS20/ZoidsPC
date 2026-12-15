#ifdef ZOIDS_PORT64
extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "types.h"
#define ZoidState ZoidStateV3
#define ZoidStateSizeCheck ZoidStateSizeCheckV3
#define FootJoint FootJointV3
#define FootJointSizeCheck FootJointSizeCheckV3
#define Zoid ZoidV3
#define CoObj CoObjV3
#define CoObjSizeCheck CoObjSizeCheckV3
#include "zoid3.h"
#undef ZoidState
#undef ZoidStateSizeCheck
#undef FootJoint
#undef FootJointSizeCheck
#undef Zoid
#undef CoObj
#undef CoObjSizeCheck
#include "math_support.h"
#include "angle.h"
#include "lobj.h"

#ifdef ZOIDS_PORT64
/* port64: which game the engine runs picks the voice-file naming scheme (VS3 vs Battle Legends) */
#include "../../port/src/port_game.h"
#include "../../port/src/port_debug.h"
#include "../zoid/zoid_vs3.h"
#include "../../port/include/port_debug_menu_bridge.h"
#endif

#include "camera_internal.h"

#include "camera_vs3_internal.h"

typedef struct AiState2 {
    u8 pad_00[0x40];
    s32 field_40;
    u8 pad_44[0x8C - 0x44];
    s32 previous_command;
    s32 command;
} AiState2;

typedef struct PersonData2 {
    u8 pad_00[0x38];
    s16 field_38;
    u8 pad_3A[0x68 - 0x3A];
} PersonData2;
typedef struct GroundMask {
    u8 bits[4];
} GroundMask;

extern ZoidState Zoid[16];
extern s32 sCamMuteki;
extern s32 gameTime;
extern s32 padBy;
extern s32 rumble;
extern s32 nowStage;
extern u32 vsyncN;
extern s32 dspPartnerMsgTm;
extern s32 dspPartnerMsgTm2;
extern s32 dspPartnerMsgF;
extern s32 dspOrderAI;
extern s32 dspOrderTm;
extern s8 mgI[];
extern PersonData2 Tea_persondat[];
extern void sCameraTargetZoid(CameraState2 *camera, ZoidState *zoid);
extern void sEffectSet(s32 type, s32 mode, f32 *position, void *source, ZoidState *zoid);
extern s32 zdSatkOk(ZoidState *zoid);
extern void zdWeaponChg(ZoidState *zoid);
extern void zdWeaponFireON(ZoidState *zoid);
extern void zdWeaponFireOFF(ZoidState *zoid);
extern void zdAtack1(ZoidState *zoid);
extern void zdStep0f(ZoidState *zoid, f32 angle);
extern void *zdWeaponScope(ZoidState *zoid, s32 mount, HSD_JObj **barrel = nullptr);
extern void PartnerFaceV(s32 face, s32 frames, s32 person, s32 voice);
extern s32 HSD_Randi(s32 maximum);
extern void zdSuperAtackAng(ZoidState *zoid, CameraState2 *camera);
extern f32 atan2f(f32 y, f32 x);
extern void angLimit(f32 *angle);
extern f32 sinf(f32 x);
extern f32 cosf(f32 x);
extern f32 sColPosAndY(Vec3 *point, u16 *selector, GroundMask *mask);
extern f32 HSD_CObjGetFov(void *cobj);
extern void HSD_CObjSetFov(void *cobj, f32 fov);
extern void HSD_CObjSetInterest(void *cobj, Vec3 *interest);
extern void HSD_CObjSetEyePosition(void *cobj, Vec3 *position);
extern void sCameraCalc(CameraState2 *camera);
extern void OSReport(const char *format, ...);
extern f32 sLenPoint3dR(Vec3 *point);
extern s32 GameMode[];
extern PadState2 sPad[];
extern f32 sColPt(Vec3 *start, Vec3 *end, GroundMask *mask);
extern s32 gameStartTm;

#pragma dont_inline off
static inline f32 absf(f32 value)
{
    *(u32 *)&value &= 0x7FFFFFFF;
    return value;
}

static inline f32 camSqrt(f32 value)
{
    if (value > lit_377[0]) {
        f64 estimate = __frsqrte(value);
        volatile f32 result;

        estimate = lit_489[0] * estimate * (lit_490[0] - estimate * estimate * value);
        estimate = lit_489[0] * estimate * (lit_490[0] - estimate * estimate * value);
        estimate = lit_489[0] * estimate * (lit_490[0] - estimate * estimate * value);
        estimate = lit_489[0] * estimate * (lit_490[0] - estimate * estimate * value);
        result = value * estimate;
        return result;
    }
    return value;
}

typedef struct StartEntry {
    s32 index;
    s32 field_04;
    s32 radius;
    s32 height;
} StartEntry;

#pragma dont_inline off
static inline GroundMask startMaskA(void)
{
    return (GroundMask){{3, 0, 0, 0}};
}

static inline GroundMask startMaskB(void)
{
    return (GroundMask){{0, 255, 0, 0}};
}

static inline f32 startPt(f32 *eye, f32 *interest)
{
    GroundMask maskB;
    maskB = startMaskB();
    return sColPt((Vec3 *)eye, (Vec3 *)interest, &maskB);
}

#ifdef ZOIDS_PORT64
extern s32 grdObjGetMax(void);
extern s32 grdObjGetGrp(s32 index);
extern f32 *grdObjGetPt_vs3(s32 index);
extern s32 grdObjSearch_vs3(s32 index);
extern "C++" { s32 searchZoid1_vs3(ZoidState *zoid, s32 index); }
extern void zdWeaponSightClearAll(ZoidState *zoid);
extern void sLinear1D(f32 *value, f32 target, f32 step);

static s32 searchObj1_vs3(ZoidState *zoid, s32 index)
{
    if (!zoid || !zoid->joint) return 0;
    f32 *point = grdObjGetPt_vs3(index);
    if (!point || zoid->slot == grdObjGetGrp(index) || !grdObjSearch_vs3(index))
        return 0;
    Vec3 delta = { zoid->position[0] - point[0],
                   zoid->position[1] - point[1],
                   zoid->position[2] - point[2] };
    // VS3: unsure: ann-vs3 tests the byte at Zoid+0x1e85 against the object group;
    // the current 64-bit port uses ZoidState::slot for this same team/group test.
    return sLenPoint3dR(&delta) <= zoid->search_range;
}

static void ZoidSearchNextTargetObj_vs3(ZoidState *zoid)
{
    if (!zoid || !zoid->joint || zoid->death_started) return;
    ZoidVs3Ext *ext = zoid_vs3(zoid);
    s32 max = grdObjGetMax();
    s32 index = zoid->target_pending ? zoid->target_slot : 0;
    if (ext->b_1e87) index = (s32)ext->object_index_1e89 - max;
    for (s32 i = 0; i < max + 16; ++i) {
        if (++index > 15 || index < -max) index = -max;
        if (index < 0) {
            s32 obj = index + max;
            if (!searchObj1_vs3(zoid, obj)) continue;
            ext->object_index_1e89 = obj;
            ext->b_1e87 = 1;
            zoid->target_pending = 0;
        } else {
            if (!searchZoid1_vs3(zoid, index)) continue;
            zoid->target_slot = index;
            zoid->target_pending = 1;
            ext->b_1e87 = 0;
        }
        zdWeaponSightClearAll(zoid);
        return;
    }
    zoid->target_pending = ext->b_1e87 = 0;
}

static void calcPadR_vs3(CameraState2 *camera)
{
    ZoidState *zoid = camera->zoid;
    if (!zoid) return;
    ZoidVs3Ext *ext = zoid_vs3(zoid);
    f32 x = camera->pad->substick_x, y = camera->pad->substick_y;
    ext->pad_length_sq_1c6c = x * x + y * y;
    ext->pad_length_1c70 = camSqrt(ext->pad_length_sq_1c6c);
    ext->pad_angle_1c68 = 0.0f;
    if (ext->pad_length_sq_1c6c >= 0.1) {
        ext->pad_angle_1c68 = atan2f(-x, y) + camera->yaw - zoid->heading;
        angLimit(&ext->pad_angle_1c68);
    }
}

void sCameraCtrl_vs3(CameraState2 *camera)
{
    s32 i;
    s32 old;
    AiState2 *ai;
    u8 *control;
    s32 command;
    ZoidState *zoid;
    s32 index;
    s32 roll;
    s32 saved;
    s8 held;
    f32 angle;
    s8 started;
    s32 mode;
    s32 old_scope;
    f32 delta;
    s32 person;
    void *scope;
    s32 mount;
    PadState2 *pad;
    ZoidState *partner;
    f32 scale;
    f32 x;
    f32 y;
    f32 length;
    f32 yaw;
    f32 previous;
    f32 magnitude;
    f32 sx;
    f32 sy;

    /* sCameraInit runs before type 9 is chosen. Isolate at the actual
       pad-to-Zoid boundary instead: all movement/boost/fire/weapon paths,
       including calcPadR_vs3, see neutral input. Never erase live menu pads.
       Restore on every exit so ordinary battles keep their assigned pads. */
    PadState2 neutral = {};
    struct RestorePad {
        CameraState2 *camera;
        PadState2 *saved;
        ~RestorePad() { if (camera) camera->pad = saved; }
    } restore = {camera, camera ? camera->pad : (PadState2 *)0};
    if (camera && port_menu_scene_active()) camera->pad = &neutral;

    if (camera != (void *)0 && camera->cobj != (void *)0 && (pad = camera->pad) != (void *)0) {
        zoid = camera->zoid;
        control = 0;
        if (zoid != 0) {
            control = (u8 *)zoid->anim_data;
        }
        if (!zoid || !control) return;
        if (port_menu_scene_active() && port_dbg_int("scene_input_log") && vsyncN % 120 == 0) {
            OSReport("scene input: tick=%d live=%04x neutral=%d stick=%.2f,%.2f fire=%d boost=%d pos=%.4f,%.4f,%.4f heading=%.4f\n",
                     vsyncN, *(u32 *)((u8 *)&sPad[0] + 4), pad != &sPad[0],
                     pad->stick_x, pad->stick_y, pad->held_42, zoid->booster_on,
                     zoid->position[0], zoid->position[1], zoid->position[2], zoid->heading);
        }
        ZoidVs3Ext *ext = zoid_vs3(zoid);
        if (sCamMuteki != 0) {
            zoid->health = zoid->max_health;
            gameTime = -1;
        }
        if (sCamMuteki == 2) {
            for (i = 0; i < 16; i++) {
                if (Zoid[i].joint != (void *)0) {
                    Zoid[i].health = Zoid[i].max_health;
                }
            }
        }
        scale = (f32)padBy / 100.0;
        if (zoid->booster_on != 0) {
            scale = 4.0 * ((f32)padBy / 100.0);
        }
        index = camera->target_index;
        saved = camera->field_1B4;
        sCameraTargetZoid(camera, &Zoid[index]);
        if (zoid != 0) {
            pad->rumble = zoid->rumble_timer != 0;
        } else {
            pad->rumble = 0;
        }
        if (rumble == 0 || zoid->ai_active) {
            pad->rumble = 0;
        }
        if (zoid->ai && zoid->ai_active) {
            pad->substick_x = pad->substick_y = 0;
            pad->pressed_60 = pad->pressed_61 = pad->pressed_5d = 0;
            pad->held_42 = pad->held_47 = pad->pressed_5e = 0;
        }
        /* Vanilla rain spawn sites: see port/WEATHER-RAIN-NOTES.md. */
        if (port_config_rain_mode() == 0 && nowStage == 16 && vsyncN % 30 == 0) {
            sEffectSet(0x6A, 1, 0, zoid->joint, zoid);
        }
        camera->field_1B4 = saved;
        zoid->super_attack_input = pad->held_42 != 0 && pad->held_45 != 0;
        if ((s8)zoid->option_use_state != 0) {
            zoid->super_attack_input = 0;
        }
        if (zoid->death_started != 0) {
            zoid->super_attack_input = 0;
        }
        // The weapon loop decrements the cooldown before checking whether EX can start.
        const bool ex_available = zoid->weapon_mount == 19 || zoid->selected_weapon_mount == 19 ||
            (zoid->super_attack_enabled && zoid->super_attack_cooldown <= 1);
        if (!ex_available || ext->melee_input_frames || ext->melee_over_fire || zdSatkOk(zoid) == 0) {
            zoid->super_attack_input = 0;
        }
        if (pad->pressed_5e != 0 && !ext->flight_mode_170) {
            camera->zoid->requested_action = 2;
        }
        if (pad->pressed_61 != 0) {
            zdWeaponChg(zoid);
        }
        if (camera->scope_on_vs3)
            ext->melee_input_frames = 0;
        if (zoid->super_attack_input == 0) {
            const bool melee_in_progress = zoid->action >= 13 && zoid->action <= 22;
            const bool queue_melee = pad->pressed_60 && pad->held_42 && !melee_in_progress &&
                !ext->flight_mode_170 && !camera->scope_on_vs3 && !zoid->death_started;
            // Keep the button press while the current burst and its recovery finish.
            constexpr s32 melee_input_window = 60;
            if (queue_melee)
                ext->melee_input_frames = melee_input_window;
            if (pad->held_42 != 0 && !ext->melee_input_frames && !ext->melee_over_fire && zoid->field_1DA0 == -1 &&
                zoid->weapon_mount == zoid->selected_weapon_mount) {
                zdWeaponFireON(zoid);
            } else {
                zdWeaponFireOFF(zoid);
            }
            if (pad->pressed_60 != 0 && !queue_melee) {
                if (!ext->flight_mode_170) zdAtack1(zoid);
                else zoid->requested_action = 0x34;
            }
        }
        if (camera->scope_on_vs3 != 0) {
            if (pad->held_40 != 0) {
                camera->fov += 0.3;
            }
            if (pad->held_41 != 0) {
                camera->fov -= 0.3;
            }
            zoid->target_pending = 0;
            ext->b_1e87 = 0;
            zoid->requested_action = 0;
        } else {
            if (pad->pressed_5c != 0) {
                ZoidSearchNextTargetObj_vs3(zoid);
            }
            if (pad->pressed_5b != 0 && camera->zoid != 0) {
                camera->zoid->target_pending = 0;
                ext->b_1e87 = 0;
            }
        }
        if (!camera->scope_on_vs3 && pad->held_40 && ext->flight_mode_170)
            sLinear1D(&zoid->high_angle, 0.0f, 0.1f);
        if (camera->fov > 45.0f) {
            camera->fov = 45.0f;
        }
        if (camera->fov < lit_491[0]) {
            camera->fov = lit_491[0];
        }
        zoid->option_use_state = pad->held_47;
        if (zoid->death_started != 0) {
            zoid->option_use_state = 0;
        }
        if (!zoid->option_type || zoid->super_attack_input || zoid->weapon_mount == 19)
            zoid->option_use_state = 0;
        sy = pad->substick_y;
        sx = pad->substick_x;
        calcPadR_vs3(camera);
        magnitude = ext->pad_length_sq_1c6c;
        held = camera->substick_held;
        if (magnitude < 0.1) {
            held = 0;
        }
        if (magnitude > 0.3) {
            held = 1;
        }
        started = held != 0 && camera->substick_held == 0;
        camera->substick_held = held;
        angle = ext->pad_angle_1c68;
        if (started && (!ext->flight_mode_170 ||
            (!ext->option6_16c && absf(angle) > 0.78539815 && absf(angle) < 2.35619445)))
            zdStep0f(zoid, angle);
        if (ext->flight_mode_170) {
            f32 sub_length = ext->pad_length_1c70;
            if (magnitude > 0.1) {
                if (absf(angle) < 0.78539815) zoid->high_angle += 0.03 * sub_length;
                if (absf(angle) > 2.35619445) zoid->high_angle -= 0.03 * sub_length;
            }
            if (zoid->high_angle > 1.0471975333333332) zoid->high_angle = 1.0471975803375244f;
            if (zoid->high_angle < -1.0471975333333332) zoid->high_angle = -1.0471975803375244f;
        }
        if (zoid != 0 && zoid->index == 0 && Zoid[2].joint != 0 && zoid->slot == Zoid[2].slot && GameMode[1] != 5) {
            partner = &Zoid[2];
            ai = (AiState2 *)partner->ai;
            if (partner->death_started != 0) {
                ai = 0;
            }
            if (ai != 0 && mgI[0x3218] == 0) {
                old = ai->previous_command;
                dspPartnerMsgTm2++;
                if (dspPartnerMsgF == 0) {
                    ai->previous_command = 0;
                }
                if (dspPartnerMsgTm == 0) {
                    ai->command = 0;
                    command = -1;
                    if (pad->pressed_51 != 0) {
                        command = 3;
                    }
                    if (pad->pressed_52 != 0) {
                        command = 4;
                    }
                    if (pad->pressed_51 != 0) {
                        ai->command = 3;
                    }
                    if (pad->pressed_52 != 0) {
                        ai->command = 4;
                    }
                    if (pad->pressed_4f != 0) {
                        if (zoid->target_pending != 0) {
                            command = 1;
                        }
                        if (zoid->target_pending != 0) {
                            ai->command = 1;
                        }
                    }
                    if (ai->command == 1 && zoid->target_pending == 0) {
                        command = 0;
                    }
                    if (ai->command == 1 && zoid->target_pending == 0) {
                        ai->command = 0;
                    }
                    if (pad->pressed_50 != 0) {
                        command = 2;
                    }
                    if (pad->pressed_50 != 0) {
                        ai->command = 2;
                    }
                    if (zoid->death_started != 0) {
                        ai->command = old;
                    }
                    if (old != ai->command && ai->command != 0) {
                        person = partner->person;
                        if (dspPartnerMsgF == 0) {
                            roll = HSD_Randi(0x65);
                            if (roll <= Tea_persondat[person].field_38) {
                                dspPartnerMsgTm2 = 0;
                                PartnerFaceV(5, 60, person, 11);
                            } else {
                                ai->command = old;
                                PartnerFaceV(4, 60, person, 10);
                            }
                            dspPartnerMsgF = 0x258;
                        } else {
                            ai->command = old;
                            PartnerFaceV(4, 60, person, 10);
                        }
                    }
                    if (ai->command != 0) {
                        ai->previous_command = ai->command;
                    }
                    if (command != -1) {
                        dspOrderAI = command;
                        dspOrderTm = 0x78;
                    }
                    if (dspPartnerMsgTm2 > 0x258 && ai->command == 0 && dspOrderAI > 0) {
                        dspPartnerMsgTm2 = 0;
                        ai->command = dspOrderAI;
                        if (ai->command == 1 && zoid->target_pending == 0) {
                            ai->command = 0;
                        }
                    }
                }
            }
        }
        if (control != 0) {
            mount = zoid->weapon_mount;
            old_scope = camera->scope_on_vs3;
            mode = *(s32 *)(control + 0x140 + mount * 4);
            camera->scope_on_vs3 = zoid->animation_frame == 2;
            scope = zdWeaponScope(zoid, mount);
            if (scope == 0) {
                scope = zoid->field_1BEC;
            }
            if (scope == 0) {
                camera->scope_on_vs3 = 0;
            }
            if (zoid->field_1364 != 0) {
                camera->scope_on_vs3 = 0;
            }
            if (mount != zoid->selected_weapon_mount) {
                camera->scope_on_vs3 = 0;
            } else if (zoid->weapon_mounts[mount].state <= 1) {
                camera->scope_on_vs3 = 0;
            }
            camera->scope = scope;
            if (camera->scope_on_vs3 != 0 && old_scope == 0) {
                camera->fov = 45.0f;
            }
        }
        y = pad->stick_y * scale;
        x = pad->stick_x * scale;
        length = camSqrt(x * x + y * y);
        if (length < 0.16) {
            zdSuperAtackAng(zoid, camera);
            if (zoid->ai && zoid->ai_active && ((AiState2 *)zoid->ai)->field_40 != 0) {
                return;
            }
            zoid->field_1C54 = lit_377[0];
            zoid->field_1C74 = lit_377[0];
            zoid->field_1C78 = lit_377[0];
            return;
        }
        zoid->field_1C54 = length;
        angle = atan2f(-x, y);
        previous = zoid->stick_angle;
        angLimit(&angle);
        yaw = camera->yaw;
        zoid->step_heading = angle + yaw;
        zoid->stick_angle = angle;
        zoid->field_1C74 = x;
        zoid->field_1C78 = y;
        angLimit(&zoid->step_heading);
        delta = angle - previous;
        angLimit(&delta);
        if (lit_377[0] == length) {
            zoid->stick_frames = lit_377[0];
        } else {
            zoid->stick_frames += lit_491[0];
        }
        if (lit_377[0] == length) {
            zoid->stick_steady_frames = lit_377[0];
        } else if (absf(delta) > DEG2RAD_D(10.0)) {
            zoid->stick_steady_frames = lit_377[0];
        } else {
            zoid->stick_steady_frames += lit_491[0];
        }
        zdSuperAtackAng(zoid, camera);
    }
}
#endif

#ifdef ZOIDS_PORT64
void camOnStart_vs3(CameraState2 *camera)
{
    s32 idx;
    s32 i;
    s32 moved;
    StartEntry *entry;
    HSD_JObj *joint;
    StartEntry *table;
    s32 index;
    s32 radius;
    s32 height;
    f32 (*m)[4];
    f32 angle;
    void *data;
    f32 floor_y;
    GroundMask maskA;
    f32 sine_angle;
    f32 cosine_angle;
    ZoidState *zoid = camera->zoid;

    idx = 0;
    if (camera != 0 && camera->cobj != 0 && zoid != 0 && zoid->joint != 0
        && zoid->anim_data != 0
        && (table = (StartEntry *)zoid->field_2090, data = zoid->anim_data, table != 0)) {
        if (zoid->action != 50) {
            zoid->requested_action = 50;
            zoid->action = 50;
        }
        entry = &table[idx];
        index = entry->index;
        radius = entry->radius;
        height = entry->height - 30;
        joint = index == -1 ? zoid->field_1ACC : zoid->weapon_slots[index].joint;
        if (joint == (void *)0)
            joint = zoid->joint;
#ifdef ZOIDS_PORT64
        m = joint->matrix; /* the world matrix (offset 0x44 only in the 32-bit layout) */
#else
        m = (f32 (*)[4])((u8 *)joint + 0x44);
#endif
        angle = 3.1415926 + zoid->heading;
        angle += 2.0 * (3.1415926 * (f32)(360.0 * gameStartTm / 300.0)) / 360.0;
        angLimit(&angle);
        for (i = 0; i < 3; i++) {
            camera->eye[i] = m[i][3];
            camera->interest[i] = m[i][3];
        }
        sine_angle = angle;
        camera->eye[0] += radius * sinf(sine_angle);
        cosine_angle = angle;
        camera->eye[2] += radius * cosf(cosine_angle);
        camera->eye[1] += height;
        maskA = startMaskA();
        floor_y = 5.0f + sColPosAndY((Vec3 *)camera->eye, 0, &maskA);
        if (camera->eye[1] < floor_y)
            camera->eye[1] = floor_y;
        moved = 0;
        i = 0;
        while (10000.0f != startPt(camera->eye, camera->interest)) {
            camera->eye[1] += lit_491[0];
            i++;
            moved = 1;
            if (i > 10)
                break;
        }
        if (moved != 0)
            camera->eye[1] += 0.2;
        if (60.0f != HSD_CObjGetFov(camera->cobj))
            HSD_CObjSetFov(camera->cobj, 60.0f);
        HSD_CObjSetInterest(camera->cobj, (Vec3 *)camera->interest);
        HSD_CObjSetEyePosition(camera->cobj, (Vec3 *)camera->eye);
        sCameraCalc(camera);
    }
}
#endif

#pragma dont_inline on
#ifdef ZOIDS_PORT64
void camOnWin00_vs3(void *camera_arg, void *zoid_arg)
{
    CameraState2 *camera = (CameraState2 *)camera_arg;
    s32 idx;
    s32 i;
    StartEntry *entry;
    HSD_JObj *joint;
    StartEntry *table;
    s32 index;
    s32 radius;
    s32 height;
    f32 (*m)[4];
    f32 angle;
    void *data;
    f32 sine_angle;
    f32 cosine_angle;
    ZoidState *zoid;

    idx = 0;
    zoid = (ZoidState *)zoid_arg;
    if (camera != 0 && camera->cobj != 0 && zoid != 0 && zoid->joint != 0
        && zoid->anim_data != 0
        && (table = (StartEntry *)zoid->field_2090, table != 0)) {
        data = zoid->anim_data;
        entry = &table[idx];
        index = entry->index;
        radius = entry->radius;
        height = entry->height - 30;
        joint = index == -1 ? zoid->field_1ACC : zoid->weapon_slots[index].joint;
        if (joint == (void *)0)
            joint = zoid->joint;
#ifdef ZOIDS_PORT64
        m = joint->matrix; /* the world matrix (offset 0x44 only in the 32-bit layout) */
#else
        m = (f32 (*)[4])((u8 *)joint + 0x44);
#endif
        angle = (f32)(f64)zoid->heading;
        angle = angle + 2.0 * (3.1415926 * (f32)(360.0 * vsyncN / 300.0)) / 360.0;
        angLimit(&angle);
        for (i = 0; i < 3; i++) {
            camera->eye[i] = m[i][3];
            camera->interest[i] = m[i][3];
        }
        sine_angle = angle;
        camera->eye[0] += radius * sinf(sine_angle);
        cosine_angle = angle;
        camera->eye[2] += radius * cosf(cosine_angle);
        camera->eye[1] += height;
        if (60.0f != HSD_CObjGetFov(camera->cobj))
            HSD_CObjSetFov(camera->cobj, 60.0f);
        HSD_CObjSetInterest(camera->cobj, (Vec3 *)camera->interest);
        HSD_CObjSetEyePosition(camera->cobj, (Vec3 *)camera->eye);
        sCameraCalc(camera);
    }
}

void camOnWin_vs3(CameraState2 *camera)
{
    if (camera) camOnWin00_vs3(camera, camera->zoid);
}
#endif
}
#endif
