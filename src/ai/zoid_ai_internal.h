#ifndef ZOIDS_ZOID_AI_INTERNAL_H
#define ZOIDS_ZOID_AI_INTERNAL_H

/* Private prologue for the Battle Legends split of zoid_ai.cpp.
   Include inside the AI units' C linkage block. */

#include "types.h"
#include "ai_trace.h"
#include "joint.h"
#include "ground_collision.h"

#ifdef ZOIDS_PORT64
#include "../../port/src/port_game.h"
#include "../zoid/zoid_vs3.h"
/* named debug ints from the port (port/src/debug_server.c), like in s_disp.cpp */
extern "C" int port_dbg_int(const char *name);
#endif
#ifdef ENABLE_DEBUG_MENU
extern int port_dbg_menu_ai_disabled(void);
#endif

#include "zoid_ai_vs3_internal.h"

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

#endif
