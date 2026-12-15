#ifdef ZOIDS_PORT64
struct ZoidState;
#ifdef ZOIDS_PORT64
void calcHigh_vs3(ZoidState *, void *);
void moveHigh_vs3(ZoidState *, void *);
struct Vec3;
float sLenPoint3dR2_vs3(Vec3 *);
#endif
extern "C" {
#pragma readonly_strings on
#pragma bool off
#include "types.h"
#include "ai_trace.h"
#include "joint.h"
#include "ground_collision.h"

#ifdef ZOIDS_PORT64
#include "../../port/src/port_game.h"
#include "../../port/src/net_zoids.h"
#include "../../port/src/net_internal.h"
#include "../zoid/zoid_vs3.h"
/* named debug ints from the port (port/src/debug_server.c), like in s_disp.cpp */
extern "C" int port_dbg_int(const char *name);
#endif
#ifdef ENABLE_DEBUG_MENU
extern int port_dbg_menu_ai_disabled(void);
#endif

typedef struct ZoidState {
    u8 pad_0000[0x58];
    struct HSD_JObj *joint;
    u8 pad_0044[0x538];
    s32 head_hit;
    u8 pad_0514[0xA4];
    s32 neck_hit;
    u8 pad_05B0[0xE54];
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
    u8 pad_1BC4[0x10];
    f32 field_1C90[3];
    u8 pad_1BE0[0x4C];
    u8 us_pad_1C2C[0xC];
    u8 pad_1BE0_us[0x84];
    s32 requested_action;
    s32 action;
    u8 pad_1CB8[8];
    s32 action_phase;
    u8 pad_1CC4[8];
    s32 jump_phase;
    u8 pad_1CD0[0x78];
    s32 field_1E50;
    u8 pad_1D58[0x18];
    s32 death_started;
    u8 pad_1D68[8];
    s32 field_1E78;
    u8 pad_1D74[9];
    u8 slot;
    u8 target_pending;
    u8 target_slot;
    u8 pad_1D80[0x16];
    u16 contact_mask;
    u8 pad_contact[2];
    u16 ground_polygon;
    u8 pad_1D9C[0x50];
    f32 distances[0x10];
    u8 pad_1E20[0x10];
    u8 attack_in_range[0x10];
    u8 target_visibility[0x10];
    f32 target_angles[0x10];
    u8 pad_1E90[0x64];
    f32 field_205C;
    s32 field_2060;
    u8 zp_gap_1F08[0x4];
    u8 pad_1EFC[0x38];
    void *anim_data;
    void *ai;
    s32 ai_active;
    u8 pad_1F38[0x54];
} ZoidState;

typedef char ZoidStateSizeCheck[sizeof(ZoidState) == 0x2230 ? 1 : -1];
#ifdef ZOIDS_PORT64
static_assert(__builtin_offsetof(ZoidState, head_hit) == 0x598, "head ground contact offset");
static_assert(__builtin_offsetof(ZoidState, neck_hit) == 0x640, "neck ground contact offset");
static_assert(__builtin_offsetof(ZoidState, field_1E50) == 0x1fcc, "attack status offset");
static_assert(sizeof(((ZoidState *)0)->head_hit) == 4, "ground contact width");
static_assert(__builtin_offsetof(HSD_JObj, matrix) == 0x60, "joint matrix offset");
static_assert(sizeof(GroundPolygon) == 0x20 && __builtin_offsetof(GroundPolygon, material) == 2,
              "ground polygon layout");
static_assert(sizeof(GroundMask) == 4, "ground material layout");
#endif

extern ZoidState Zoid[16];

typedef struct AI3 {
    s32 nearest_enemies[16];
    s32 mode;
    s32 flags;
    s32 target_index;
    f32 destination[3];
    f32 field_58[3];
    f32 target_distance;
    f32 field_68;
    f32 target_angle;
    s32 turn_speed;
    u8 pad_74[4];
    f32 goal[3];
    u8 pad_84[0x10];
    s32 field_94;
    f32 field_A0;
} AI3;

extern f64 __frsqrte(f64);
extern f32 atan2f(f32 y, f32 x);
extern f32 sinf(f32 x);
extern f32 cosf(f32 x);
extern void angLimit(f32 *angle);
extern f32 sLenPoint3dR(f32 *point);
extern void zdChgNormal(ZoidState *zoid);
extern void zdFreeAng(ZoidState *zoid, f32 angle);
extern void ai(s32 index);
extern f32 zdColPosY(f32 *pos, u16 *mode);
extern s32 sCamNN;
#ifdef ZOIDS_PORT64
extern int net_mission(void);
extern int port_net_mission_player_zoid(int role);
#endif

typedef struct GameModeZA {
    u8 pad_00[0x3C];
    s32 field_3C;
    u8 pad_40[0x8];
} GameModeZA;

extern GameModeZA GameMode;

static inline f32 sqrtf(f32 x, volatile f32 *y)
{
    static const f64 _half = 0.5;
    static const f64 _three = 3.0;

    if (x > 0.0f) {
        f64 guess = __frsqrte((f64)x);
        guess = _half * guess * (_three - guess * guess * x);
        guess = _half * guess * (_three - guess * guess * x);
        guess = _half * guess * (_three - guess * guess * x);
        guess = _half * guess * (_three - guess * guess * x);
        *y = (f32)(x * guess);
        return *y;
    }
    return x;
}

static inline f32 absf(f32 *value)
{
    *(u32 *)value &= 0x7FFFFFFF;
    return *value;
}

static inline f32 absv(f32 value)
{
    *(u32 *)&value &= 0x7FFFFFFF;
    return value;
}

static inline f32 angleY(f32 x, f32 z)
{
    return atan2f(x, z);
}

static inline f32 wsinf(f32 x)
{
    return sinf(x);
}

static inline f32 wcosf(f32 x)
{
    return cosf(x);
}

extern s32 zdFaceAtk(ZoidState *zoid, f32 distance, f32 degrees);
extern f32 sMisZdAng(ZoidState *zoid, f32 *angle);
extern f32 zdGoY(ZoidState *zoid, f32 angle, f32 distance);
extern void zdMotion(ZoidState *zoid, s32 motion);
extern f32 sMisZd(ZoidState *zoid);
extern s32 sWeaponGetNumber(ZoidState *zoid, s32 mount);
extern void ZoidTargetSet(ZoidState *zoid, s32 index);
extern void zdStep1(ZoidState *zoid, s32 degrees);
extern s32 sWeaponGetMountBullet(ZoidState *zoid, s32 index);
extern void zdWeaponChgSlot(ZoidState *zoid, s32 slot);
extern void zdWeaponChg(ZoidState *zoid);
extern void zdWeaponFire1(ZoidState *zoid);
extern void zdWeaponFireON(ZoidState *zoid);
extern void zdWeaponFireOFF(ZoidState *zoid);
extern void zdAtack1(ZoidState *zoid);
extern void zdAI_Atack1(s32 index);
extern s32 zdAI_IsAtack(s32 index);

#include "zoid_ai_vs3_internal.h"

#ifdef ZOIDS_PORT64
static u32 vs3_run_timer[16];
unsigned long long ai_log_frame;
extern void ai_log_summary(s32 index);
extern void ai_log_range_details(s32 index);
static void *vs3_run_timer_owner[16];
static void vs3_sync_run_timer(s32 index)
{
    if (vs3_run_timer_owner[index] != Zoid[index].ai) {
        vs3_run_timer_owner[index] = Zoid[index].ai;
        vs3_run_timer[index] = 60;
    }
}
#endif

#ifdef ZOIDS_PORT64
void zdExecAI_vs3(ZoidState *zoid)
{
    f32 base;
    f32 d[3];
    f32 angle;
    f32 turn;
    s32 pad0;
    f32 abs0;
    f32 pad1;
    f32 pad2;
    volatile f32 root;
    f32 abs1;
    f32 abs2;
    AI3 *ai;
    ZoidState *target;
    f32 *dest;
    s32 index;
    f32 dist;
    f32 len;
    f32 sum;
    f32 t;
    s32 i;
    f32 measured_distance;
    f32 desired_distance;

    if (zoid == (void *)0)
        return;
    if (zoid->joint == (void *)0)
        return;
    ai = (AI3 *)zoid->ai;
    if (ai == (void *)0)
        return;
    s32 slot = (s32)(zoid - Zoid);
    if (slot >= 0 && slot < 16) {
        vs3_sync_run_timer(slot);
        ++vs3_run_timer[slot];
    }
    if (zoid->field_1360 != 0) {
        if (zoid->requested_action == 2)
            zoid->requested_action = 0;
        zoid->field_1C54 = 0.0f;
        return;
    }
    calcHigh_vs3(zoid, ai);
    moveHigh_vs3(zoid, ai);
    index = ai->target_index;
    if (index != -1) {
        (void)0;
    }
    if (index == -1)
        target = 0;
    else
        target = &Zoid[index];
    if (target != (void *)0 && target->joint == (void *)0)
        target = 0;
    desired_distance = ai->target_distance;
    dist = desired_distance;
    switch (ai->mode) {
    case 0:
        return;
    case 1:
        dest = ai->destination;
        base = 0.0f;
        break;
    case 2:
        if (target == (void *)0)
            return;
        base = target->heading;
        dest = target->position;
        break;
    case 3:
        zoid->step_heading = zoid->heading + 2.0 * (3.1415926 * (f32)ai->turn_speed) / 360.0;
        zoid->field_1C54 = 1.0f;
        angLimit(&zoid->step_heading);
        return;
    case 16:
        zoid->step_heading = ai->field_68;
        zoid->field_1C54 = 1.0f;
        zoid->stick_angle = 0.0f;
        return;
    case 4:
        zoid->step_heading = zoid->heading + 2.0 * (3.1415926 * (f32)ai->turn_speed) / 360.0;
        angLimit(&zoid->step_heading);
        ai->field_68 = zoid->step_heading;
        zoid->field_1C54 = 1.0f;
        ai->mode = 16;
        zoid->stick_angle = 0.0f;
        return;
    case 5:
    case 6:
        angLimit(&ai->target_angle);
        base = ai->target_angle - zoid->heading;
        angLimit(&base);
        if (0.0f == base) {
            zdChgNormal(zoid);
            zoid->step_heading = zoid->heading;
            if (ai->mode == 5) {
                ai->mode = 999;
                return;
            }
        }
        abs0 = base;
        if (absf(&abs0) < 0.05235987666666667 && ai->mode == 6) {
            zoid->heading = ai->target_angle;
            zoid->step_heading = zoid->heading;
            zoid->field_1C54 = 1.0f;
            ai->mode = 999;
            return;
        }
        if (zoid->field_1C90[2] > 0.01) {
            zoid->field_1C54 = 0.0f;
            return;
        }
        zoid->field_1C58 = ai->target_angle;
        if (base > 0.0f) {
            if (zoid->action == 6) ai->target_angle = zoid->heading;
            zoid->requested_action = 7;
        } else {
            if (zoid->action == 7) ai->target_angle = zoid->heading;
            zoid->requested_action = 6;
        }
        if (ai->target_angle == zoid->heading) zdChgNormal(zoid);
        return;
    case 999:
    default:
        return;
    }
    if (ai->flags == 0) {
        zoid->field_1C54 = 0.0f;
        return;
    }
    if (ai->flags & 0x100) {
        if (dist < 1.0f)
            dist = 1.0f;
        sum = 0.0f;
        for (i = 0; i < 3; i++) {
            t = dest[i] - ai->field_58[i];
            d[i] = t;
            sum += t * t;
        }
        sum = sqrtf(sum, &root);
        if (0.0f == sum) {
            for (i = 0; i < 3; i++)
                ai->goal[i] = ai->field_58[i];
        } else {
            for (i = 0; i < 3; i++)
                ai->goal[i] = ai->field_58[i] - dist * d[i] / sum;
        }
    } else {
        for (i = 0; i < 3; i++)
            d[i] = zoid->position[i] - dest[i];
        angle = angleY(d[0], d[2]);
        turn = angle;
        len = sLenPoint3dR(d);
        pad0 = 0;
        ai->field_A0 = len;
        len = sLenPoint3dR2_vs3((Vec3 *)d);
        measured_distance = len;
        (void)measured_distance;
        switch (ai->flags & 0xF) {
        case 1:
            len = dist;
            break;
        case 2:
            if (len >= dist)
                len = dist - 0.2;
            break;
        case 3:
            if (len <= dist)
                len = 0.2 + dist;
            break;
        }
        switch (ai->flags & 0xF0) {
        case 0x10:
            turn = base + ai->target_angle - angle;
            angLimit(&turn);
            if (turn > 2.0 * (3.1415926 * 30) / 360.0)
                turn = 2.0 * (3.1415926 * 30) / 360.0;
            if (turn < -(2.0 * (3.1415926 * 30) / 360.0))
                turn = -(2.0 * (3.1415926 * 30) / 360.0);
            angle = turn + angle;
            break;
        case 0x20:
            angle += 2.0 * (3.1415926 * (f32)ai->turn_speed) / 360.0;
            break;
        }
        angLimit(&angle);
        if (len < 0.0f)
            len = 0.0f;
        ai->goal[0] = len * wsinf(angle) + dest[0];
        ai->goal[2] = len * wcosf(angle) + dest[2];
        ai->goal[1] = dest[1];
    }
    for (i = 0; i < 3; i++)
        d[i] = ai->goal[i] - zoid->position[i];
    angle = angleY(d[0], d[2]);
    base = angle - zoid->heading;
    angLimit(&base);
    abs1 = base;
    if (absf(&abs1) > 1.3962633777777778) {
        if (!zoid->ai || ai->mode == 0) {
            zoid->requested_action = base > 0.0f ? 7 : 6;
            zoid->field_1C58 = angle;
            zoid->field_1C54 = 0.0f;
            return;
        }
        zoid->field_1C54 = 1.0f;
    }
    if (zoid->action >= 3 && zoid->action <= 11)
        return;
    zoid->step_heading = angle;
    zoid->field_1C54 = 0.2f;
    dist = sLenPoint3dR2_vs3((Vec3 *)d);
    if (dist > 3.0f) zoid->field_1C54 = 1.0f;
    if (dist <= 0.1) zoid->field_1C54 = 0.0f;
    if (!ai || ai->mode == 0) {
        if (dist <= 3.0f && absv(base) > 0.34906584444444444) {
            zoid->requested_action = base > 0.0f ? 7 : 6;
            zoid->field_1C54 = 0.0f;
            zoid->field_1C58 = angle;
        }
    } else {
        // VS3: unsure: AI +0xb0 defaults to 1; zdAI_setSpeed is not ported yet.
        zoid->field_1C54 = 1.0f;
    }
}
#endif

#ifdef ZOIDS_PORT64
typedef struct GameZoidAIEntry {
    u8 pad_00[0x5a];
    s16 control;
    u8 pad_5c[8];
} GameZoidAIEntry;
extern GameZoidAIEntry GameZoid[16];

static void chkTargetZoid_vs3(ZoidState *zoid)
{
    if (!zoid || !zoid->joint || !zoid->ai)
        return;
    AI3 *data = (AI3 *)zoid->ai;
    s32 target = data->target_index;
    if (target >= 0 && target < 16 &&
        (Zoid[target].death_started != 0 || !Zoid[target].joint)) {
        data->target_index = -1;
        zoid->target_slot = 0xff;
        zoid->target_pending = 0;
    }
}

void ZoidAI_vs3(void)
{
#ifdef ZOIDS_PORT64
    if (net_zoids_arena_active()) {
        /* Use accepted controller ownership, not camera or pad heuristics. */
        const int host = zoids_lobby_player() == 0;
        for (s32 i = 0; i < 16; ++i) {
            const int controller = zoids_roster_controller_for_slot((unsigned)i);
            Zoid[i].ai_active = host && controller == ZOIDS_CPU && Zoid[i].joint &&
                !Zoid[i].death_started && Zoid[i].ai;
        }
        if (host) {
            for (s32 i = 0; i < 16; ++i)
                if (Zoid[i].ai_active) {
                    chkTargetZoid_vs3(&Zoid[i]);
                    ai(i);
                    chkTargetZoid_vs3(&Zoid[i]);
                    zdExecAI(&Zoid[i]);
                }
        } else {
            for (s32 i = 0; i < 16; ++i)
                if (Zoid[i].ai)
                    ((AI3 *)Zoid[i].ai)->mode = 0;
        }
        return;
    }
#endif
    const int logging = port_ai_log_enabled();
    if (logging) {
        if (++ai_log_frame == 1)
            port_ai_log("callers ai_vs3->aiGrapAtck aiFlightProc_vs3->aiGrapAtck aiGrapAtck_vs3->zdAI_IsAtack,zdAI_Atack1 zdAI_Atack1->zdAtack1 range_flags=zdAtk_vs3\n");
    }
#ifdef ENABLE_DEBUG_MENU
    if (port_dbg_menu_ai_disabled() != 0) {
        for (s32 i = 0; i < 16; ++i) {
            Zoid[i].ai_active = 0;
            if (Zoid[i].joint && Zoid[i].ai)
                ((AI3 *)Zoid[i].ai)->mode = 0;
        }
        return;
    }
#endif
    s32 first = sCamNN == 1 ? 1 : 2;
    bool mission_players = false;
    if (sCamNN == 4)
        first = 4;
#ifdef ZOIDS_PORT64
    if (net_mission() == 21) {
        const s32 host = port_net_mission_player_zoid(1);
        const s32 join = port_net_mission_player_zoid(2);
        for (s32 i = 0; i < 16; ++i) {
            const bool human = i == host || i == join;
            Zoid[i].ai_active = Zoid[i].joint && !Zoid[i].death_started &&
                !human && Zoid[i].ai;
        }
        first = 0;
        mission_players = true;
    }
#endif
    if (GameMode.field_3C != 0)
        first = 0;
    if (port_dbg_int("ai_off") != 0)
        first = 16;
    Zoid[0].ai_active = Zoid[1].ai_active = 0;
    if (((s32 *)&GameMode)[1] == 5) {
        Zoid[2].ai_active = Zoid[3].ai_active = 0;
        first = 4;
        for (s32 i = 0; i < 4; ++i) {
            Zoid[i].ai_active = GameZoid[i].control;
        }
    }
    if (!mission_players)
        for (s32 i = first; i < 16; ++i)
            if (Zoid[i].joint && Zoid[i].death_started == 0) {
                Zoid[i].ai_active = 1;
            }
    if (((s32 *)&GameMode)[1] == 5)
        first = 0;
    for (s32 i = first; i < 16; ++i)
        if (Zoid[i].joint && Zoid[i].death_started == 0 &&
            Zoid[i].ai_active && Zoid[i].ai)
        {
            if (logging) ai_log_summary(i);
            ai(i);
        }
    for (s32 i = 0; i < first; ++i)
        if (Zoid[i].joint && Zoid[i].ai && !Zoid[i].ai_active)
            ((AI3 *)Zoid[i].ai)->mode = 0;
    for (s32 i = first; i < 16; ++i)
        if (!Zoid[i].death_started && Zoid[i].ai_active && Zoid[i].ai) {
            chkTargetZoid_vs3(&Zoid[i]);
            zdExecAI(&Zoid[i]);
        }
}
#endif

#ifdef ZOIDS_PORT64
s32 zdAI_WeaponBullet_vs3(s32 index)
{
    if (index < 0 || index >= 16)
        return 0;
    ZoidState *zoid = &Zoid[index];
    // VS3: unsure: mounts 20-27 have no storage in the BL-layout port.
    if (zoid->weapon_mount < 0 || zoid->weapon_mount >= 20)
        return 0;
    return sWeaponGetMountBullet(zoid, zoid->weapon_mount);
}
#endif

#ifdef ZOIDS_PORT64
s32 zdAI_SearchEnemy_vs3(s32 index)
{
    if (index < 0 || index >= 16 || !Zoid[index].joint || !Zoid[index].ai)
        return -1;
    ZoidState *zoid = &Zoid[index];
    s32 *list = ((AI3 *)zoid->ai)->nearest_enemies;
    const bool online_arena = net_zoids_arena_active();
    for (s32 i = 0; i < 16; ++i)
        list[i] = -1;
    s32 count = 0;
    for (s32 i = 0; i < 16; ++i)
        if (Zoid[i].joint && zoid != &Zoid[i] &&
            zoid->slot != Zoid[i].slot &&
            (!online_arena || !Zoid[i].death_started) &&
            zoid->target_visibility[i])
            list[count++] = i;
    for (s32 i = 0; i < 16; ++i) {
        s32 a = list[i];
        if (a != -1)
            for (s32 j = i; j < 16; ++j) {
                s32 b = list[j];
                if (b != -1 && j != i && zoid->distances[b] <= zoid->distances[a]) {
                    list[i] = b;
                    list[j] = a;
                    a = b;
                }
            }
    }
    if (online_arena && count > 1)
        zoids_prioritize_targets(index, list, count);
    return list[0];
}
#endif

#ifdef ZOIDS_PORT64
void zdAI_SetZoid0_vs3(s32 index, s32 target)
{
    if (index < 0 || index >= 16)
        return;
    ZoidState *zoid = &Zoid[index];
    if (!zoid->joint || !zoid->ai)
        return;
    AI3 *ai = (AI3 *)zoid->ai;
    if (target == -1) {
        ai->target_index = -1;
        ai->mode = 2;
        ai->flags = 0;
    } else if (Zoid[target].joint) {
        goFrom(zoid);
        ai->target_index = target;
        ai->mode = 2;
        ai->flags = 0;
    }
}
#endif

#ifdef ZOIDS_PORT64
s32 zdAI_IsTurn_vs3(s32 index)
{
    if (index < 0 || index >= 16 || !Zoid[index].joint || !Zoid[index].ai)
        return 0;
    s32 mode = ((AI3 *)Zoid[index].ai)->mode;
    return mode >= 4 && mode <= 6;
}
#endif

#ifdef ZOIDS_PORT64
void zdAI_Run_vs3(s32 index, s32 degrees)
{
    if (index < 0 || index >= 16 || !Zoid[index].joint || !Zoid[index].ai)
        return;
    vs3_sync_run_timer(index);
    if ((s32)vs3_run_timer[index] <= 14)
        return;
    vs3_run_timer[index] = 0;
    ZoidState *zoid = &Zoid[index];
    AI3 *ai = (AI3 *)zoid->ai;
    goFrom(zoid);
    ai->mode = 3;
    ai->flags = 0;
    ai->turn_speed = degrees;
    ai->target_distance = 0.0f;
}
#endif

#ifdef ZOIDS_PORT64
void zdAI_RunAng_vs3(s32 index, s32 degrees)
{
    if (index < 0 || index >= 16 || !Zoid[index].joint || !Zoid[index].ai)
        return;
    ZoidState *zoid = &Zoid[index];
    AI3 *ai = (AI3 *)zoid->ai;
    goFrom(zoid);
    ai->mode = 4;
    ai->flags = 0;
    ai->turn_speed = degrees;
    ai->target_distance = 0.0f;
}
#endif

#ifdef ZOIDS_PORT64
void zdAI_StopAngRun_vs3(s32 index, s32 degrees)
{
    if (index < 0 || index >= 16 || !Zoid[index].joint || !Zoid[index].ai)
        return;
    ZoidState *zoid = &Zoid[index];
    AI3 *ai = (AI3 *)zoid->ai;
    if (ai->mode == 6)
        return;
    goFrom(zoid);
    ai->mode = 6;
    ai->flags = 0;
    ai->target_angle = zoid->heading + (2.0 * 3.1415926 * (f32)degrees) / 360.0;
}
#endif

#ifdef ZOIDS_PORT64
void zdAI_SetLen1_vs3(s32 index, f32 distance, u32 radius_mode)
{
    if (index >= 0 && index < 16) {
        ZoidState *zoid = &Zoid[index];
        AI3 *ai = (AI3 *)zoid->ai;
        if (zoid->joint != 0 && ai != 0) {
            ai->target_distance = distance;
            ai->flags = (ai->flags & ~0xF) | radius_mode;
        }
    }
}
#endif

#ifdef ZOIDS_PORT64
void zdAI_SetAngle_vs3(s32 index, s32 angle_mode, s32 degrees, s32 speed)
{
    if (index >= 0 && index < 16) {
        ZoidState *zoid = &Zoid[index];
        AI3 *ai = (AI3 *)zoid->ai;
        if (zoid->joint != 0 && ai != 0) {
            goFrom(zoid);
            ai->mode = 2;
            ai->flags = (ai->flags & ~0xF0) | (angle_mode << 4);
            ai->target_angle = 2.0 * (3.1415926 * (f32)degrees) / 360.0;
            ai->turn_speed = speed;
        }
    }
}
#endif

#ifdef ZOIDS_PORT64
s32 zdAI_IsAtack_vs3(s32 index)
{
    if (index < 0 || index >= 16 || Zoid[index].joint == 0) {
        if (port_ai_log_enabled())
            port_ai_log("frame=%llu slot=%d decision=zdAI_IsAtack result=0 reject=invalid_or_no_joint\n", ai_log_frame, index);
        return 0;
    }
    for (s32 i = 0; i < 16; i++) {
        if (Zoid[i].joint != 0 && Zoid[i].field_1E50 == 0 &&
            Zoid[index].attack_in_range[i] == 1) {
            if (port_ai_log_enabled())
                port_ai_log("frame=%llu slot=%d decision=zdAI_IsAtack result=1 matched=%d\n", ai_log_frame, index, i);
            return 1;
        }
    }
    if (port_ai_log_enabled()) {
        s32 t = Zoid[index].target_slot;
        port_ai_log("frame=%llu slot=%d decision=zdAI_IsAtack result=0 reject=no_eligible_in_range target=%d target_joint=%d target_status=%d target_range_flag=%d\n",
                    ai_log_frame, index, t, t < 16 && Zoid[t].joint != 0,
                    t < 16 ? Zoid[t].field_1E50 : -1,
                    t < 16 ? Zoid[index].attack_in_range[t] : -1);
        ai_log_range_details(index);
    }
    return 0;
}
#endif

#ifdef ZOIDS_PORT64
extern void *mgP;
extern f32 ZoidCalcAngle(ZoidState *zoid, Vec3 *point);

void zdAI_Step_vs3(s32 index, s32 degrees)
{
    if (index < 0 || index >= 16 || !Zoid[index].joint)
        return;
    ZoidState *zoid = &Zoid[index];
    u16 polygon = zoid->ground_polygon;
    // VS3: unsure: reconstruct cached material +0x1ec8 from its ground polygon.
    if (polygon != 0xffff && (grdcMat[grdcPolygon[polygon].material].bits[0] & 0x10)) {
        f32 point[3] = {0.0f, 0.0f, 0.0f};
        if (mgP && *(s32 *)((u8 *)mgP + 0x322c)) {
            s32 *bounds = (s32 *)((u8 *)mgP + 0x322c);
            for (s32 i = 0; i < 3; ++i)
                point[i] = zoid->position[i];
            if (bounds[0] & 1)
                point[2] = (f32)bounds[2];
            else
                point[0] = (f32)bounds[1];
        }
        f32 angle = ZoidCalcAngle(zoid, (Vec3 *)point);
        angLimit(&angle);
        degrees = (s32)(360.0 * ((double)angle / 6.2831852));
    }
    zdStep1(zoid, degrees);
}
#endif

#ifdef ZOIDS_PORT64
s32 zdAI_Look_vs3(s32 index)
{
    if (index < 0 || index >= 16)
        return 0;
    ZoidState *zoid = &Zoid[index];
    if (!zoid->joint || !zoid->target_pending)
        return 0;
    s32 slot = zoid->target_slot;
    if (slot >= 16 || !Zoid[slot].joint || zoid == &Zoid[slot])
        return 0;
    if (zoid->field_1C54 > 1.0f) {
        zoid->field_1C54 = 0.0f;
        return 0;
    }
    if (zoid->field_1C90[0] > 1.0f) {
        zoid->field_1C90[0] -= 0.1;
        if (zoid->field_1C90[0] < 0.0f)
            zoid->field_1C90[0] = 0.0f;
        return 0;
    }
    f32 angle = zoid->target_angles[slot];
    if ((double)absv(angle) < 0.17453292222222222)
        return 1;
    zoid->requested_action = angle > 0.0f ? 11 : 10;
    zoid->field_1C54 = 1.0f;
    return 0;
}
#endif

#ifdef ZOIDS_PORT64
static s32 chkBossArea_vs3(ZoidState *zoid);

f32 zdAI_goY_vs3(s32 index, s32 degrees, f32 distance)
{
    if (index < 0 || index >= 16 || !Zoid[index].joint)
        return 0.0f;
    ZoidState *zoid = &Zoid[index];
    if (chkBossArea_vs3(zoid))
        return 100.0f;
    return zdGoY(zoid, (f32)((2.0 * 3.1415926 * (f64)(f32)degrees) / 360.0), distance);
}
#endif

#ifdef ZOIDS_PORT64
static s32 chkBossArea_vs3(ZoidState *zoid)
{
    // VS3: unsure: VS III's new contact mask is approximated by BL's collision mask.
    for (s32 i = 0; i < 16; ++i) {
        ZoidState *other = &Zoid[i];
        if ((zoid->contact_mask & (1u << i)) && other->joint && other->anim_data &&
            *(s32 *)((u8 *)other->anim_data + 0x100) != 0 &&
            absv(zoid->target_angles[i]) <= 1.5707963) {
            return 1;
        }
    }
    return 0;
}

s32 zdAI_goWall_vs3(s32 index, s32 distance, s32 degrees)
{
    if (index < 0 || index >= 16 || !Zoid[index].joint)
        return 0;
    ZoidState *zoid = &Zoid[index];
    if (chkBossArea_vs3(zoid))
        return 1;
    return zdFaceAtk(zoid, (f32)distance, (f32)(2.0 * (3.1415926 * (f32)degrees) / 360.0));
}
#endif

#ifdef ZOIDS_PORT64
s32 zdAI_AngZoidME2_vs3(s32 index, s32 target)
{
    if (index < 0 || index >= 16 || !Zoid[index].joint ||
        target < 0 || target >= 16 || !Zoid[target].joint)
        return -1;
    return (s32)(180.0 * (double)Zoid[index].target_angles[target] / 3.1415926);
}
#endif

#ifdef ZOIDS_PORT64
s32 zdAI_AngZoidEM_vs3(s32 index)
{
    if (index < 0 || index >= 16 || !Zoid[index].joint)
        return -1;
    s32 target = Zoid[index].target_slot;
    if (target >= 16 || !Zoid[target].joint)
        return -1;
    return (s32)(180.0 * (double)Zoid[target].target_angles[index] / 3.1415926);
}
#endif

#ifdef ZOIDS_PORT64
void zdAI_stopNow_vs3(s32 index)
{
    if (index < 0 || index >= 16)
        return;
    ZoidState *zoid = &Zoid[index];
    if (!zoid->joint || !zoid->ai)
        return;
    zoid->field_1C90[0] = 0.0f;
    zoid->field_1C90[2] = 0.0f;
    zoid->field_1C90[1] = 0.0f;
    zoid->field_1C54 = 0.0f;
    ((AI3 *)zoid->ai)->mode = 999;
}
#endif

#ifdef ZOIDS_PORT64
s32 zdAI_freeAng_vs3(s32 index, s32 angle)
{
    ZoidState *zoid;
    AI3 *ai;
    f32 base;
    f32 turn;
    s32 action;

    if (index < 0) {
        return 1;
    }
    if (index >= 16) {
        return 1;
    }
    zoid = &Zoid[index];
    if (zoid->joint == 0) {
        return 1;
    }
    if (zoid->field_1360 != 0) {
        return 0;
    }
    ai = (AI3 *)zoid->ai;
    if (ai == 0) {
        return 1;
    }
    ai->mode = 999;
    action = zoid->action;
    if (zoid->field_2060 == -1) {
        base = zoid->field_205C;
        turn = base - zoid->heading;
        angLimit(&turn);
        if (action >= 3 && action <= 11) {
            zoid->field_1C54 = 1.0f;
            if (absv(turn) < 2.0 * (3.1415926 * 5) / 180.0) {
                zoid->field_1C54 = 0.0f;
                zoid->heading = zoid->field_205C;
                zdChgNormal(zoid);
                return 1;
            }
            return 0;
        }
        if (turn == 0.0f) {
            return 1;
        }
        if (absv(turn) < 2.0 * (3.1415926 * 5) / 180.0) {
            zoid->field_1C54 = 0.0f;
            zoid->heading = base;
            zdChgNormal(zoid);
            return 1;
        }
        if (turn > 0.0f) {
            zoid->requested_action = 5;
        } else {
            zoid->requested_action = 4;
        }
        if (action == 0) {
            zoid->action = zoid->requested_action;
            zoid->action_phase = 0;
        }
        zoid->field_1C54 = 1.0f;
        return 0;
    }
    zoid->field_1C90[0] = 0.0f;
    zdFreeAng(zoid, (f32)angle);
    return 0;
}
#endif

}
#endif /* ZOIDS_PORT64 */
