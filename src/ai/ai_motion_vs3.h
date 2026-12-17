#pragma once
#include "types.h"

// Motion fields checked against Jumar Macato's Zoids VS. III decompilation (zdExecAI):
// https://github.com/jmacato/ZoidsVSThree/blob/8d298a8/src/ai/zdExecAI.c
// Runtime scalars in host byte order. There are no pointers or disc records in this block.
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
    u8 pad_84[0x1C];
    f32 goal_distance;
    f32 horizontal_goal_distance;
    u8 pad_A8[8];
    f32 move_speed;
    u32 run_timer;
} AI3;
static_assert(__builtin_offsetof(AI3, goal_distance) == 0xA0);
static_assert(__builtin_offsetof(AI3, horizontal_goal_distance) == 0xA4);
static_assert(__builtin_offsetof(AI3, move_speed) == 0xB0);
static_assert(__builtin_offsetof(AI3, run_timer) == 0xB4);
static_assert(sizeof(AI3) == 0xB8);
