#ifndef TTL_INTERNAL_H
#define TTL_INTERNAL_H

/*
 * Private declarations shared by ttl_main.cpp and ttl_rt.cpp.
 * The game code keeps C linkage even though these translation units are C++.
 */

#include "types.h"
#include "game_save.h"

#ifdef __cplusplus
extern "C" {
#endif

/* GameZoid[] record (moved here from ttl_main.cpp so both units see one type). */
typedef struct GameZoidEntry {
    s16 type;
    s16 mounts[28];
    s8 color;
    s8 mount_colors[28];
    u8 field_57;
    s16 field_58;
    s16 field_5A;
    s16 field_5E;
    s16 field_60[3];
    s8 mount_8;
    s8 mount_9;
} GameZoidEntry;

/* Zoid data table entry (moved here from ttl_main.cpp). */
typedef struct ZoidDataEntry {
    char name[0x34];
    u8 us_pad_0034[0x14];
    char file[8];
    s32 field_50;
    u8 field_54[4];
    s32 field_58;
    s32 field_5C;
    u8 field_60[6];
    s16 field_66;
    s16 armor;
    s16 speed;
    u8 field_6C[8];
    s16 default_parts[20];
    u8 field_9C[0x10];
    s16 point_flags[12];
    u8 field_C4[0x6DA];
    s16 turn;
    u8 field_7A0[2];
    s16 default_color;
    s16 radar_range, search_range;
    s16 sort_key;
    s16 weapon_points[10];
    s16 mount_parts[10];
    u8 fly;
    u8 part_colors[10];
    u8 field_07DD[0x1F];
} ZoidDataEntry;

/* Globals defined in ttl_main.cpp and used by ttl_rt.cpp. */
extern GameZoidEntry GameZoid[16];
extern GameSaveRecord IveSave[9];
extern ZoidDataEntry Tea_zoiddat[300];

/* ttl_main.cpp helpers used by ttl_rt.cpp. */
s16 ttl_GetMountNo(s16 zoid, s16 slot);
void ttl_IveSaveSetZoidDefParts(s16 save, s16 slot, s16 zoid);
void ttl_GameZoidSetZoidDefParts(s16 gz, s16 zoid);

#ifdef __cplusplus
}
#endif

#endif /* TTL_INTERNAL_H */
