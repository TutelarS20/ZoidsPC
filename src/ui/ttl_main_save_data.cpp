#include "../../port/src/port_menu_scope.h"
extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "types.h"
#ifndef MODELARCHIVE_MODELS_OFS /* port64: include/port64/static_desc.h */
#define MODELARCHIVE_MODELS_OFS 0x3C
#endif

#define NULL ((void *)0)

#include "ttl_main_vs3_internal.h"
#include "game_save.h"
#include "ttl_internal.h"
#include "../../port/src/port_vanilla_config.h"
#ifdef ZOIDS_PORT64
#include "joint.h"
#include "dvd_file.h"
#define TTL_JOBJ_FLAGS(j) ((j)->flags)
#define TTL_JOBJ_ROT_Y(j) ((j)->rotation[1])
#define TTL_JOBJ_SCALE_X(j) ((j)->scale.x)
#define TTL_JOBJ_TRANS_X(j) ((j)->translation.x)
#define TTL_JOBJ_TRANS_Y(j) ((j)->translation.y)
#else
#define TTL_JOBJ_FLAGS(j) (((u32 *)(j))[5])
#define TTL_JOBJ_ROT_Y(j) (((f32 *)(j))[8])
#define TTL_JOBJ_SCALE_X(j) (((f32 *)(j))[11])
#define TTL_JOBJ_TRANS_X(j) (((f32 *)(j))[14])
#define TTL_JOBJ_TRANS_Y(j) (((f32 *)(j))[15])
#endif
#ifdef ZOIDS_PORT64
#include "../../port/src/port_ui_game.h"
#include "../../port/src/port_game.h"
#include "../../port/src/port_main_menu.h"
#include "../../port/src/port_debug.h"
#include "../zoid/zoid_vs3.h"
#endif

#include "ttl_main_internal.h"

#pragma force_active on
static u32 addStgFlagZ[555] = {
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x00000019, 
    0x0000001A, 0x00000027, 0x0000003A, 0x0000003E, 0x00000043, 0x00000048, 0x0000004C, 0x00000055, 
    0x00000069, 0x0000006A, 0x0000006B, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x00000005, 0x00000007, 
    0x00000016, 0x00000029, 0x00000051, 0x0000006C, 0x00000071, 0x00000074, 0x00000075, 0x00000076, 
    0x0000007C, 0x0000007D, 0x0000007F, 0x00000080, 0xFFFFFFFF, 0x00000011, 0x00000026, 0x0000002A, 
    0x00000052, 0x00000059, 0x0000008C, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x00000000, 
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 
    0x00000000, 0x00000000, 0x00000000, 
};
static u32 addStgFlagM[592] = {
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0x00000003, 0x00000004, 0x00000005, 0x00000006, 0x00000007, 0x00000008, 0x00000009, 0x0000000A, 
    0x0000000B, 0x0000000C, 0x0000000D, 0x0000000E, 0x0000003E, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0x0000001B, 0x0000001C, 0x0000001D, 0x0000001E, 0x0000001F, 0x00000020, 0x00000021, 0x00000022, 
    0x00000023, 0x00000024, 0x00000025, 0x00000026, 0x00000027, 0x00000028, 0x00000042, 0x00000043, 
    0x00000012, 0x00000013, 0x00000014, 0x00000015, 0x00000016, 0x00000018, 0x00000019, 0x0000001A, 
    0x0000002F, 0x0000003B, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 
    0xFFFFFFFF, 0xFFFFFFFF, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 
};
static u32 addManVs33[14] = {
    0x00000003, 0x00000004, 0x00000005, 0x00000006, 0x00000007, 0x00000008, 0x00000009, 0x0000000A, 
    0x0000000B, 0x0000000C, 0x0000000D, 0x0000000E, 0x0000003E, 0xFFFFFFFF, 
};
static u32 addManVs34[17] = {
    0x0000001B, 0x0000001C, 0x0000001D, 0x0000001E, 0x0000001F, 0x00000020, 0x00000021, 0x00000022, 
    0x00000023, 0x00000024, 0x00000025, 0x00000026, 0x00000027, 0x00000028, 0x00000042, 0x00000043, 
    0xFFFFFFFF, 
};
static u32 addManVs35[11] = {
    0x00000012, 0x00000013, 0x00000014, 0x00000015, 0x00000016, 0x00000018, 0x00000019, 0x0000001A, 
    0x0000002F, 0x0000003B, 0xFFFFFFFF, 
};
#pragma force_active off

void ttl_HaveSortHuman(s16 save)
{
    s16 i = 0;
    s16 j = 0;
    s16 tmp = 0;

    for (i = 0; i < IveSave[save].person_count; i++) {
        if (IveSave[save].persons[i] < 0 || IveSave[save].persons[i] > 71) {
            IveSave[save].persons[i] = IveSave[save].persons[IveSave[save].person_count - 1];
            IveSave[save].persons[IveSave[save].person_count - 1] = -1;
            IveSave[save].person_count--;
        }
    }
    for (j = 0; j < IveSave[save].person_count; j++) {
        for (i = 0; i < IveSave[save].person_count - 1; i++) {
            if (IveSave[save].persons[i] > IveSave[save].persons[i + 1]) {
                tmp = IveSave[save].persons[i];
                IveSave[save].persons[i] = IveSave[save].persons[i + 1];
                IveSave[save].persons[i + 1] = tmp;
            }
        }
    }
}
void ttl_HaveAddHuman(s16 save, s16 person)
{
    s16 i = 0;

    if (person >= 0 && person < 71 && IveSave[save].person_count < 71
        && IveSave[save].person_got[person] == 0) {
        IveSave[save].person_got[person] = 1;
        for (i = 0; i < IveSave[save].person_count; i++) {
            if (person == IveSave[save].persons[i])
                return;
        }
        IveSave[save].field_1688++;
        IveSave[save].field_1689++;
        IveSave[save].persons[IveSave[save].person_count] = person;
        IveSave[save].person_count++;
        OSReport("add man %d ---------------------------------\n", person);
    }
}
#undef lit_1380
#define lit_1380 "add man %d ---------------------------------\n"
void infoAddZoid(s32 zoid)
{
    char text[516];
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) {
        sprintf(text, "New Zoid\r\n%s\r\nis in the shop.\r\n ", Tea_zoiddat[zoid].name);
        infoStrMsg(text);
        return;
    }
#endif
    sprintf(text, "%s", Tea_zoiddat[zoid].name);
    infoStrMsg(text);
}

void addZoids(s32 save, s32 zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { addZoids_vs3(save, zoid); return; }
#endif
    s32 i;

    OSReport("req ADD-ZOIDS dno=%d , z=%d \n", save, zoid);
    if (zoid >= 150 || zoid < 0) {
        OSReport("error add-zoid %d\n", zoid);
    } else {
        for (i = 0; i < (u8)IveSave[save].zoid_list_count; i++) {
            if (IveSave[save].zoid_got[i] && zoid == IveSave[save].zoid_list[i])
                return;
        }
        if (i < 150) {
            IveSave[save].zoid_list[i] = (s16)zoid;
            IveSave[save].zoid_got[i] = 1;
            IveSave[save].zoid_list_count++;
            IveSave[save].field_1A0F++;
            OSReport("add-zoid %d ----------------------------\n", zoid);
        }
    }
}
#undef lit_1396
#define lit_1396 "req ADD-ZOIDS dno=%d , z=%d \n"
#undef lit_1397
#define lit_1397 "error add-zoid %d\n"
#undef lit_1398
#define lit_1398 "add-zoid %d ----------------------------\n"
void ttl_SortZoid(s16 kind)
{
    s16 save = kind;
    s16 i = 0;
    s16 j = 0;
    s16 tmp = 0;

    if ((u8)IveSave[save].zoid_list_count > 3) {
        printf("ZOID SORT  MAX=%d HAVE=%d \n", 150, (u8)IveSave[save].zoid_list_count);
        for (j = 0; j < (u8)IveSave[save].zoid_list_count; j++) {
            for (i = 0; i < (u8)IveSave[save].zoid_list_count - 1; i++) {
                if (IveSave[save].zoid_got[i] && IveSave[save].zoid_got[i + 1]
                    && (s32)IveSave[save].zoid_list[i] > IveSave[save].zoid_list[i + 1]) {
                    tmp = IveSave[save].zoid_list[i];
                    IveSave[save].zoid_list[i] = IveSave[save].zoid_list[i + 1];
                    IveSave[save].zoid_list[i + 1] = tmp;
                }
            }
        }
        printf("ZOID SORT  MAX=%d HAVE=%d \n", 150, (u8)IveSave[save].zoid_list_count);
    }
}
#undef lit_1418
#define lit_1418 "ZOID SORT  MAX=%d HAVE=%d \n"
void clearFlagThink(s32 save, s32 mode)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { clearFlagThink_vs3(save, mode); return; }
#endif
    s32 i;
    s32 v;
    s16 man = 0;
    s32 stage;
    s32 idx;
    s32 bit;

    for (stage = 0; stage < 36; stage++) {
        idx = stage / 8 + 10;
        bit = stage % 8;
        if (IveSaveFlag.system_flags[idx] & bitTBL[bit]) {
            if (mode == 1) {
                for (i = 0; i < 15; i++) {
                    v = ((s32 (*)[15])addStgFlagZ)[stage][i];
                    if (v != -1)
                        addZoids(save, v);
                }
            }
            if (mode == 1 || mode == 2 || mode == 3) {
                for (i = 0; i < 16; i++) {
                    v = ((s32 (*)[16])addStgFlagM)[stage][i];
                    man = v;
                    if (man != -1)
                        ttl_HaveAddHuman(save, man);
                }
            }
        }
    }
}

void clearFlagThinkG(s32 save)
{
    clearFlagThink(save, 8);
}

void iveClear(s32 save)
{
    GameSaveRecord *record = &IveSave[save];
    s32 i = 0;
    s32 j;

    for (; i < 30; i++) {
        record->zoid_color[i] = 0;
        for (j = 0; j < 28; j++)
            record->part_colors[i][j] = 0;
    }
}

void menuZoidBattle_NonSaveData_InitData(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { menuZoidBattle_NonSaveData_InitData_vs3(); return; }
#endif
    s16 zoids_init[32] = { 2, 6, 12, 9, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };
    s16 no_zoid[51] = { 138, 139, 5, 7, 17, 22, 25, 26, 38, 39, 41, 42, 45, 49, 51, 58, 62, 67, 72, 76, 81, 82, 85, 89, 105, 106, 107, 108, 113, 116, 117, 118, 119, 121, 122, 123, 124, 125, 127, 128, 140, 129, 130, 131, 132, 133, 134, 135, 136, 137, -1 };
    s16 persons_init[60] = { 0, 1, 2, 61, 16, 17, 23, 60, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };
    char text[80];
    s16 unused = 0;
    s32 size = sizeof(GameSaveRecord);
    s16 slot = 0;
    s16 save = 0;
    s16 i;
    s16 j;
    s16 count;
    s32 found;

    OSReport("menuZoidBattle_NonSaveData_InitData\n");
    sprintf(text, "ZOIDS1B%01d.TEA", slot);
    OSReport(lit_1341, text);
    iveClear(save);
    IveSave[save].money = 30000;
    IveSave[save].zoid_list_count = 0;
    IveSave[save].field_1A0F = 0;
    IveSave[save].has_data = 0;
    for (i = 0; i < 150; i++) {
        IveSave[save].zoid_list[i] = -1;
        IveSave[save].zoid_got[i] = 0;
    }
    count = 0;
    for (i = 0; i < 150; i++) {
        found = 0;
        for (j = 0; j < 50; j++) {
            if (no_zoid[j] == -1)
                break;
            found = 0;
            if (i == no_zoid[j]) {
                found = 1;
                break;
            }
        }
        if (found != 1 && Tea_zoiddat[i].field_50 != 0) {
            IveSave[save].zoid_list[count] = i;
            IveSave[save].zoid_got[count] = 1;
            IveSave[save].zoid_list_count++;
            count++;
            IveSave[save].field_1A0F++;
        }
    }
    for (i = 0; i < 50; i++)
        IveSave[save].system_flags[i] = 0;
    for (i = 0; i < 30; i++)
        IveSave[save].owned_zoids[i] = -1;
    for (i = 0; i < 30; i++) {
        IveSave[save].zoid_field_0AD2[i] = 0;
        IveSave[save].owned_zoids[i] = zoids_init[i];
    }
    for (i = 0; i < 30; i++) {
        IveSave[save].zoid_color[i] = 0;
        for (j = 0; j < 28; j++)
            IveSave[save].zoid_parts[i][j] = -1;
    }
    IveSave[save].person_count = 0;
    IveSave[save].field_1688 = IveSave[save].field_1689 = 0;
    for (i = 0; i < 71; i++) {
        IveSave[save].person_got[i] = 0;
        IveSave[save].persons[i] = -1;
        for (j = 0; j < 57; j++) {
            if (persons_init[j] != -1 && i == persons_init[j]) {
                IveSave[save].person_got[i] = 1;
                IveSave[save].field_1688++;
                IveSave[save].field_1689++;
                IveSave[save].persons[IveSave[save].person_count] = i;
                IveSave[save].person_count++;
            }
        }
    }
    menuZoidBattle_SaveData_AddData();
    if (IveSaveFlag.system_flags[0x31]) {
        if (IveSave[save].money <= 100000)
            IveSave[save].money = 100000;
        addZoids(save, 0x2D);
        OSReport("add-zoid-45\n");
    }
    IveSave[save].owned_zoid_count = 0;
    for (i = 0; i < 30; i++) {
        j = IveSave[save].owned_zoids[i];
        if (j != -1) {
            sprintf(text, lit_1342, Tea_zoiddat[j].file);
            if (fexist(text) == 1)
                IveSave[save].owned_zoid_count++;
            else
                IveSave[save].owned_zoids[i] = -1;
        }
    }
    for (i = 0; i < IveSave[save].owned_zoid_count; i++)
        ttl_IveSaveSetZoidDefParts(0, i, IveSave[save].owned_zoids[i]);
    clearFlagThink(save, 1);
    IveSave[save].field_15F4 = IveSave[save].owned_zoids[0];
    IveSave[save].zoid_slot = 0;
    IveSave[save].field_15FA = IveSave[save].owned_zoids[1];
    IveSave[save].partner_slot = 1;
    IveSave[save].field_1600 = 0;
    IveSave[save].field_1602 = 1;
    IveSave[save].owned_part_count = 0;
    for (i = 0; i < 450; i++)
        IveSave[save].owned_parts[i] = -1;
    IveSave[save].shop_count = 0;
    for (i = 0; i < 450; i++) {
        IveSave[save].shop_flag[i] = 1;
        IveSave[save].shop_count++;
    }
    OSReport("MemCard_NonSaveDataInit_06\n");
}
#undef lit_1553
#define lit_1553 "menuZoidBattle_NonSaveData_InitData\n"
#undef lit_1554
#define lit_1554 "ZOIDS1B%01d.TEA"
#undef lit_1555
#define lit_1555 "add-zoid-45\n"
#undef lit_1556
#define lit_1556 "MemCard_NonSaveDataInit_06\n"
void menuZoidBattle_SaveData_AddData(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { menuZoidBattle_SaveData_AddData_vs3(); return; }
#endif
    s16 unused0 = 0;
    s16 unused1 = 0;
    s16 unused2 = 0;
    s16 unused3 = 0;
    s32 unused5 = 0;
    s32 size = sizeof(GameSaveRecord);
    s16 save = 0;
    s16 i = 0;

    for (i = 0; i < 4; i++) {
        if (IveSaveFlag.system_flags[i + 4]) {
            addZoids(save, i + 35);
            OSReport("add-zoid-4 diab =====================================================================================================================================================\n");
        }
    }
    if (IveSaveFlag.system_flags[0])
        OSReport("battle all clear\n");
    if (IveSaveFlag.system_flags[1]) {
        OSReport("mission-k all clear\n");
        addZoids(save, 49);
        OSReport("add-zoid-49\n");
    }
    if (IveSaveFlag.system_flags[2]) {
        OSReport("mission-t all clear\n");
        addZoids(save, 51);
        OSReport("add-zoid-51\n");
    }
    if (IveSaveFlag.system_flags[3]) {
        OSReport("all clear\n");
        addZoids(save, 119);
        addZoids(save, 121);
        addZoids(save, 122);
        addZoids(save, 123);
        OSReport("add-zoid-119 121 122 123\n");
    }
    if (IveSaveFlag.system_flags[5]) {
        addZoids(save, 138);
        OSReport("add-zoid-138\n");
    }
    if (IveSaveFlag.system_flags[6]) {
        addZoids(save, 139);
        OSReport("add-zoid-139\n");
    }
    clearFlagThink(save, 1);
    if (IveSaveFlag.system_flags[1]) {
        ttl_HaveAddHuman(0, 63);
        ttl_HaveAddHuman(0, 43);
        ttl_HaveAddHuman(0, 44);
        ttl_HaveAddHuman(0, 42);
        OSReport("add-chara-63 43 44 42\n");
    }
    if (IveSaveFlag.system_flags[2]) {
        ttl_HaveAddHuman(0, 64);
        ttl_HaveAddHuman(0, 45);
        ttl_HaveAddHuman(0, 46);
        ttl_HaveAddHuman(0, 41);
        OSReport("add-chara-64 45 46 41\n");
    }
    if (IveSaveFlag.system_flags[3]) {
        ttl_HaveAddHuman(0, 65);
        OSReport("add-chara-65\n");
    }
    clearFlagThink(save, 1);
}
#undef lit_1587
#define lit_1587 "add-zoid-4 diab =====================================================================================================================================================\n"
#undef lit_1588
#define lit_1588 "battle all clear\n"
#undef lit_1589
#define lit_1589 "mission-k all clear\n"
#undef lit_1590
#define lit_1590 "add-zoid-49\n"
#undef lit_1591
#define lit_1591 "mission-t all clear\n"
#undef lit_1592
#define lit_1592 "add-zoid-51\n"
#undef lit_1593
#define lit_1593 "all clear\n"
#undef lit_1594
#define lit_1594 "add-zoid-119 121 122 123\n"
#undef lit_1595
#define lit_1595 "add-zoid-138\n"
#undef lit_1596
#define lit_1596 "add-zoid-139\n"
#undef lit_1597
#define lit_1597 "add-chara-63 43 44 42\n"
#undef lit_1598
#define lit_1598 "add-chara-64 45 46 41\n"
#undef lit_1599
#define lit_1599 "add-chara-65\n"

void menuZoidMission_NonSaveData_InitData(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { menuZoidMission_NonSaveData_InitData_vs3(); return; }
#endif
    s16 zoids_a[32] = { 12, 2, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };
    s16 zoids_b[32] = { 11, 6, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };
    s16 persons_init[15] = { 63, -1, -1, 64, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };
    char text[80];
    s16 unused = 0;
    s32 size = sizeof(GameSaveRecord);
    s16 slot = 0;
    s16 save = 0;
    s16 i = 0;
    s16 j = 0;
    s16 k = 0;

    sprintf(text, "ZOIDS1M%01d.TEA", slot);
    OSReport(lit_1341, text);
    iveClear(save);
    IveSave[save].money = 30000;
    IveSave[save].zoid_list_count = 0;
    IveSave[save].field_1A0F = 0;
    IveSave[save].has_data = 0;
    for (i = 0; i < 150; i++) {
        IveSave[save].zoid_list[i] = i;
        IveSave[save].zoid_got[i] = 1;
        IveSave[save].zoid_list_count++;
        IveSave[save].field_1A0F++;
        for (j = 0; j < 30; j++) {
        }
    }
    for (i = 0; i < 50; i++)
        IveSave[save].system_flags[i] = 0;
    for (i = 0; i < 30; i++)
        IveSave[save].owned_zoids[i] = -1;
    for (i = 0; i < 30; i++) {
        IveSave[save].zoid_field_0AD2[i] = 0;
        if (GameMode.field_2C == 1)
            IveSave[save].owned_zoids[i] = zoids_a[i];
        else
            IveSave[save].owned_zoids[i] = zoids_b[i];
    }
    for (i = 0; i < 30; i++) {
        IveSave[save].zoid_color[i] = 0;
        for (j = 0; j < 28; j++)
            IveSave[save].zoid_parts[i][j] = -1;
    }
    IveSave[save].owned_zoid_count = 0;
    for (i = 0; i < 30; i++) {
        j = IveSave[save].owned_zoids[i];
        if (j != -1) {
            sprintf(text, lit_1342, Tea_zoiddat[j].file);
            if (fexist(text) == 1)
                IveSave[save].owned_zoid_count++;
            else
                IveSave[save].owned_zoids[i] = -1;
        }
    }
    for (i = 0; i < IveSave[save].owned_zoid_count; i++)
        ttl_IveSaveSetZoidDefParts(save, i, IveSave[save].owned_zoids[i]);
    IveSave[save].person_count = 0;
    IveSave[save].field_1688 = IveSave[save].field_1689 = 0;
    for (i = 0; i < 71; i++) {
        IveSave[save].person_got[i] = 0;
        IveSave[save].persons[i] = -1;
        for (j = 0; j < 3; j++) {
            k = j + (GameMode.field_2C - 1) * 3;
            if (k != -1 && i == persons_init[k]) {
                IveSave[save].person_got[IveSave[save].field_1688] = 1;
                IveSave[save].field_1688++;
                IveSave[save].field_1689++;
                IveSave[save].persons[IveSave[save].person_count] = i;
                IveSave[save].person_count++;
            }
        }
    }
    IveSave[save].field_15F4 = IveSave[save].owned_zoids[0];
    IveSave[save].zoid_slot = 0;
    IveSave[save].field_15FA = IveSave[save].owned_zoids[1];
    IveSave[save].partner_slot = 1;
    IveSave[save].field_1600 = IveSave[save].persons[0];
    IveSave[save].field_1602 = IveSave[save].persons[1];
    IveSave[save].owned_part_count = 0;
    for (i = 0; i < 450; i++)
        IveSave[save].owned_parts[i] = -1;
    IveSave[save].shop_count = 0;
    for (i = 0; i < 450; i++) {
        IveSave[save].shop_flag[i] = 1;
        IveSave[save].shop_count++;
    }
    OSReport("MemCard_NonSaveDataInit_06 Mission\n");
}
#undef lit_1681
#define lit_1681 "ZOIDS1M%01d.TEA"
#undef lit_1682
#define lit_1682 "MemCard_NonSaveDataInit_06 Mission\n"

void menuZoidMission_EndSaveData_start(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { menuZoidMission_EndSaveData_start_vs3(); return; }
#endif
    s16 persons_init[15] = { 31, 32, 33, 34, 35, 36, -1, -1, -1, -1, -1, -1, -1, -1, -1 };
    s16 unused0 = 0;
    s16 unused1 = 0;
    s32 size = sizeof(GameSaveRecord);
    s16 i = 0;
    s16 j = 0;
    s16 k = 0;
    s16 save = 0;

    OSReport("menuZoidMission_EndSaveData_start\n");
    IveSave[save].has_data = 0;
    IveSave[save].person_count = 0;
    IveSave[save].field_1688 = IveSave[save].field_1689 = 0;
    for (i = 0; i < 71; i++) {
        IveSave[save].person_got[i] = 0;
        IveSave[save].persons[i] = -1;
        for (j = 0; j < 3; j++) {
            k = j + (GameMode.field_2C - 1) * 3;
            if (i == persons_init[k]) {
                IveSave[save].person_got[IveSave[save].field_1688] = 1;
                IveSave[save].field_1688++;
                IveSave[save].field_1689++;
                IveSave[save].persons[IveSave[save].person_count] = i;
                IveSave[save].person_count++;
            }
        }
    }
    IveSave[save].field_1600 = IveSave[save].persons[0];
    IveSave[save].field_1602 = IveSave[save].persons[1];
    OSReport("MemCard_EndSaveDataInit_Start\n");
}
#undef lit_1697
#define lit_1697 "menuZoidMission_EndSaveData_start\n"
#undef lit_1698
#define lit_1698 "MemCard_EndSaveDataInit_Start\n"
s32 chkBattleClear(s32 n)
{
    s32 idx = n / 8 + 10;
    s32 bit = n % 8;

    return IveSaveFlag.system_flags[idx] & bitTBL[bit];
}
s32 chkBattleClear(s32 n);

void addManBattleClear(s32 save, s32 flag, s32 *list)
{
    if (chkBattleClear(flag) != 0 && list != 0) {
        while (*list != -1) {
            ttl_HaveAddHuman(save, *list);
            list++;
        }
    }
}
void addManBattleClear(s32 save, s32 flag, s32 *list);

void addVS_FIST(s32 save)
{
    addManBattleClear(save, 33, (s32 *)addManVs33);
    addManBattleClear(save, 34, (s32 *)addManVs34);
    addManBattleClear(save, 35, (s32 *)addManVs35);
}
void addZoidsCustm(s32 save, s32 zoid)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { addZoidsCustm_vs3(save, zoid); return; }
#endif
    s32 i;

    OSReport("add-zoidsC %d ", zoid);
    for (i = 0; i < 30; i++) {
        if (IveSave[save].owned_zoids[i] == -1)
            break;
    }
    if (i == 30) {
        OSReport("error\n");
    } else {
        IveSave[save].zoid_field_0AD2[i] = 0;
        IveSave[save].owned_zoids[i] = (s16)zoid;
        OSReport("OK\n");
    }
}
#undef lit_1721
#define lit_1721 "add-zoidsC %d "
#undef lit_1722
#define lit_1722 "error\n"
#undef lit_1723
#define lit_1723 "OK\n"

void menuZoidVS_NonSaveData_InitData(s16 side)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) {
        menuZoidVS_NonSaveData_InitData_vs3(side);
        return;
    }
#endif
    char text[84];
    s16 unused = 0;
    s32 size = sizeof(GameSaveRecord);
    s16 slot = 0;
    s16 i = 0;
    s16 j = 0;

    sprintf(text, "ZOIDS1V%01d.TEA", slot);
    OSReport(lit_1341, text);
    IveSave[side].money = 30000;
    IveSave[side].zoid_list_count = 0;
    IveSave[side].field_1A0F = 0;
    IveSave[side].has_data = 0;
    for (i = 0; i < 150; i++) {
        IveSave[side].zoid_list[i] = i;
        IveSave[side].zoid_got[i] = 1;
        IveSave[side].zoid_list_count++;
        IveSave[side].field_1A0F++;
    }
    for (i = 0; i < 30; i++)
        IveSave[side].owned_zoids[i] = -1;
    for (i = 0; i < 30; i++) {
        if (custmVs[i] != -1) {
            IveSave[side].zoid_field_0AD2[i] = 0;
            IveSave[side].owned_zoids[i] = custmVs[i];
        }
    }
    if (IveSaveFlag.system_flags[0]) {
        addZoidsCustm(side, 0x81);
        addZoidsCustm(side, 0x84);
    }
    if (IveSaveFlag.system_flags[1]) {
        addZoidsCustm(side, 0x85);
        addZoidsCustm(side, 0x83);
    }
    if (IveSaveFlag.system_flags[2]) {
        addZoidsCustm(side, 0x86);
        addZoidsCustm(side, 0x88);
    }
    if (IveSaveFlag.system_flags[3])
        addZoidsCustm(side, 0x87);
    if (IveSaveFlag.system_flags[4])
        addZoidsCustm(side, 0x89);
    for (i = 0; i < 30; i++) {
        IveSave[side].zoid_color[i] = 0;
        for (j = 0; j < 28; j++)
            IveSave[side].zoid_parts[i][j] = -1;
    }
    IveSave[side].owned_zoid_count = 0;
    for (i = 0; i < 30; i++) {
        j = IveSave[side].owned_zoids[i];
        if (j != -1) {
            sprintf(text, lit_1342, Tea_zoiddat[j].file);
            if (fexist(text) == 1)
                IveSave[side].owned_zoid_count++;
            else
                IveSave[side].owned_zoids[i] = -1;
        }
    }
    for (i = 0; i < IveSave[side].owned_zoid_count; i++)
        ttl_IveSaveSetZoidDefParts(side, i, IveSave[side].owned_zoids[i]);
    IveSave[side].person_count = 0;
    IveSave[side].field_1688 = IveSave[side].field_1689 = 0;
    for (i = 0; i < 70; i++) {
        IveSave[side].person_got[i] = 0;
        IveSave[side].persons[i] = -1;
        for (j = 0; j < 57; j++) {
            if (humanVs[j] != -1 && i == humanVs[j]) {
                IveSave[side].person_got[i] = 1;
                IveSave[side].field_1688++;
                IveSave[side].field_1689++;
                IveSave[side].persons[IveSave[side].person_count] = i;
                IveSave[side].person_count++;
            }
        }
    }
    if (IveSaveFlag.system_flags[1]) {
        ttl_HaveAddHuman(side, 0x3F);
        ttl_HaveAddHuman(side, 0x2B);
        ttl_HaveAddHuman(side, 0x2C);
        ttl_HaveAddHuman(side, 0x2A);
        OSReport("add-c63.43.44.42\n");
    }
    if (IveSaveFlag.system_flags[2]) {
        ttl_HaveAddHuman(side, 0x40);
        ttl_HaveAddHuman(side, 0x2D);
        ttl_HaveAddHuman(side, 0x2E);
        ttl_HaveAddHuman(side, 0x29);
        OSReport("add-chara-64.45.46.41\n");
    }
    if (IveSaveFlag.system_flags[3]) {
        ttl_HaveAddHuman(side, 0x41);
        OSReport("add-chara-65 \n");
    }
    addVS_FIST(side);
    IveSave[side].field_15F4 = IveSave[side].owned_zoids[0];
    IveSave[side].zoid_slot = 0;
    IveSave[side].field_15FA = IveSave[side].owned_zoids[1];
    IveSave[side].partner_slot = 1;
    IveSave[side].field_1600 = 0;
    IveSave[side].field_1602 = 1;
    IveSave[side].owned_part_count = 0;
    for (i = 0; i < 450; i++)
        IveSave[side].owned_parts[i] = -1;
    IveSave[side].shop_count = 0;
    for (i = 0; i < 450; i++) {
        IveSave[side].shop_flag[i] = 1;
        IveSave[side].shop_count++;
    }
    OSReport("MemCard_NonSaveDataInit_VS\n");
}
#undef lit_1809
#define lit_1809 "ZOIDS1V%01d.TEA"
#undef lit_1810
#define lit_1810 "add-c63.43.44.42\n"
#undef lit_1811
#define lit_1811 "add-chara-64.45.46.41\n"
#undef lit_1812
#define lit_1812 "add-chara-65 \n"
#undef lit_1813
#define lit_1813 "MemCard_NonSaveDataInit_VS\n"

void menuZoidFist_NonSaveData_InitData(s16 side)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { menuZoidFist_NonSaveData_InitData_vs3(side); return; }
#endif
    char text[84];
    s16 unused = 0;
    s32 size = sizeof(GameSaveRecord);
    s16 slot = 0;
    s16 i = 0;
    s16 j = 0;

    sprintf(text, lit_1809, slot);
    OSReport(lit_1341, text);
    IveSave[side].money = 30000;
    IveSave[side].zoid_list_count = 0;
    IveSave[side].field_1A0F = 0;
    IveSave[side].has_data = 0;
    for (i = 0; i < 150; i++) {
        IveSave[side].zoid_list[i] = i;
        IveSave[side].zoid_got[i] = 1;
        IveSave[side].zoid_list_count++;
        IveSave[side].field_1A0F++;
    }
    for (i = 0; i < 30; i++)
        IveSave[side].owned_zoids[i] = -1;
    for (i = 0; i < 30; i++) {
        IveSave[side].zoid_field_0AD2[i] = 0;
        IveSave[side].owned_zoids[i] = custmFist[i];
    }
    for (i = 0; i < 30; i++) {
        IveSave[side].zoid_color[i] = 0;
        for (j = 0; j < 28; j++)
            IveSave[side].zoid_parts[i][j] = -1;
    }
    IveSave[side].owned_zoid_count = 0;
    for (i = 0; i < 30; i++) {
        j = IveSave[side].owned_zoids[i];
        if (j != -1) {
            sprintf(text, lit_1342, Tea_zoiddat[j].file);
            if (fexist(text) == 1)
                IveSave[side].owned_zoid_count++;
            else
                IveSave[side].owned_zoids[i] = -1;
        }
    }
    for (i = 0; i < IveSave[side].owned_zoid_count; i++)
        ttl_IveSaveSetZoidDefParts(side, i, IveSave[side].owned_zoids[i]);
    IveSave[side].person_count = 0;
    IveSave[side].field_1688 = IveSave[side].field_1689 = 0;
    for (i = 0; i < 70; i++) {
        IveSave[side].person_got[i] = 0;
        IveSave[side].persons[i] = -1;
        for (j = 0; j < 57; j++) {
            if (humanFist[j] != -1 && i == humanFist[j]) {
                IveSave[side].person_got[i] = 1;
                IveSave[side].field_1688++;
                IveSave[side].field_1689++;
                IveSave[side].persons[IveSave[side].person_count] = i;
                IveSave[side].person_count++;
            }
        }
    }
    if (IveSaveFlag.system_flags[1]) {
        ttl_HaveAddHuman(side, 0x3F);
        ttl_HaveAddHuman(side, 0x2B);
        ttl_HaveAddHuman(side, 0x2C);
        ttl_HaveAddHuman(side, 0x2A);
        OSReport("add-chara-63.43.44.42\n");
    }
    if (IveSaveFlag.system_flags[2]) {
        ttl_HaveAddHuman(side, 0x40);
        ttl_HaveAddHuman(side, 0x2D);
        ttl_HaveAddHuman(side, 0x2E);
        ttl_HaveAddHuman(side, 0x29);
        OSReport("add-chara-64.45.46.41\n");
    }
    if (IveSaveFlag.system_flags[3]) {
        ttl_HaveAddHuman(side, 0x41);
        OSReport(lit_1599);
    }
    addVS_FIST(side);
    IveSave[side].field_15F4 = IveSave[side].owned_zoids[0];
    IveSave[side].zoid_slot = 0;
    IveSave[side].field_15FA = IveSave[side].owned_zoids[1];
    IveSave[side].partner_slot = 1;
    IveSave[side].field_1600 = 0;
    IveSave[side].field_1602 = 1;
    IveSave[side].owned_part_count = 0;
    for (i = 0; i < 450; i++)
        IveSave[side].owned_parts[i] = -1;
    IveSave[side].shop_count = 0;
    for (i = 0; i < 450; i++) {
        IveSave[side].shop_flag[i] = 1;
        IveSave[side].shop_count++;
    }
    OSReport(lit_1813);
}
#undef lit_1887
#define lit_1887 "add-chara-63.43.44.42\n"

}
