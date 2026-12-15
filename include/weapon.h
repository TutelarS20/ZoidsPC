#ifndef ZOIDS_WEAPON_H
#define ZOIDS_WEAPON_H

#include "model_archive.h"

struct Missile;

typedef struct WeaponMarker {
    Vec3 position;
    s32 locked;
    struct ZoidState *target;
    struct Missile *source;
    HSD_JObj *joint; /* target camera_joint the marker follows; 0 when free */
} WeaponMarker;

typedef struct WeaponInverse {
    HSD_JObj *joint;
    f32 inverse[3][4];
    u8 reserved_34[4];
} WeaponInverse;

#define WEAPON_FLAG_LOOP_OFF 8
#define WEAPON_STATE_STOPPED 0x10

typedef struct WeaponState {
    s32 active;
    u32 flags;
    u32 state_flags;
    s32 type;
    ModelArchive *archive;
    s32 model;
    u8 zp_gap_0018[0x4];
    JointPose *pose;
    HSD_JObj *mount_joint;
    HSD_JObj *target_joint;
    struct ZoidState *owner;
    u8 reserved_28[0x10];
    u8 barrels[0x58]; /* port64: was 'HSD_JObj *[12]', does not fit the real layout */
    HSD_JObj *trace_joints[0xD];
    u8 trace_positions[0xB0]; /* port64: was 'Vec3[13]', does not fit the real layout */
    u8 inverses[0x300]; /* port64: was 'WeaponInverse[12]', does not fit the real layout */
    s32 animation;
    s32 ammo;
    f32 range;
    f32 rate;
    u8 reserved_3E0[4];
    u8 zp_gap_03E4[0x4];
    s32 bullet_kind;
    s32 marker_count;
    s32 marker_cursor;
    s16 drain;
    u8 reserved_3F2[2];
    u8 markers[0x360]; /* port64: was 'WeaponMarker[20]', does not fit the real layout */
} WeaponState;

typedef char WeaponStateSizeCheck[sizeof(WeaponState) == 0x848 ? 1 : -1];

extern WeaponState sWeapon[100];

typedef struct Lsr {
    HSD_JObj *source;
    f32 start[3][4];
    f32 end[3][4];
    ModelArchive *archive;
} Lsr;

typedef char LsrSizeCheck[sizeof(Lsr) == 0x70 ? 1 : -1];

typedef struct Lsr1 {
    f32 start[3][4];
    f32 end[3][4];
    HSD_JObj *joint;
    HSD_JObj *start_joint;
    HSD_JObj *end_joint;
} Lsr1;

typedef char Lsr1SizeCheck[sizeof(Lsr1) == 0x78 ? 1 : -1];

extern Lsr sLsr[11];
extern Lsr1 sLsr1[400];

#endif
