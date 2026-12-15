#ifndef ZOIDS_GAME_SAVE_H
#define ZOIDS_GAME_SAVE_H

#include "types.h"

/* One game save record. VS III's record (the superset) is the single in-memory layout for
   both games: bigger arrays (121 pilots, 300 zoids). Battle Legends saves are converted
   to/from it at the memory card boundary (save_rec_from_bl / save_rec_to_bl in
   port/game/save_layout.c). Field names encode their unified (VS III) offsets. */
typedef struct GameSaveRecord {
    s32 has_data;              /* 0x0000 */
    s16 owned_zoids[30];       /* 0x0004 */
    u8 owned_zoid_count;       /* 0x0040 */
    u8 field_0041;             /* 0x0041 */
    s16 owned_parts[450];      /* 0x0042 */
    s16 owned_part_count;      /* 0x03C6 */
    s16 list_parts[450];       /* 0x03C8 */
    s16 list_flag[450];        /* 0x0750 */
    s16 list_count;            /* 0x0AD0 */
    s16 zoid_field_0AD2[30];   /* 0x0AD2 */
    s16 zoid_parts[30][28];    /* 0x0B0E */
    s16 zoid_field_119E[30];   /* 0x119E */
    s16 zoid_field_11DA[30][3];/* 0x11DA */
    s8 zoid_color[30];         /* 0x128E */
    s8 part_colors[30][28];    /* 0x12AC */
    s16 field_15F4;            /* 0x15F4 */
    s16 zoid_slot;             /* 0x15F6 */
    s16 field_15F8;            /* 0x15F8 */
    s16 field_15FA;            /* 0x15FA */
    s16 partner_slot;          /* 0x15FC */
    s16 field_15FE;            /* 0x15FE */
    s16 field_1600;            /* 0x1600 */
    s16 field_1602;            /* 0x1602 */
    s16 field_1604;            /* 0x1604 */
    s16 field_1606;            /* 0x1606 */
    u8 field_1608[8];          /* 0x1608 */
    s8 person_got[120];        /* 0x1610 */
    s8 field_1688;             /* 0x1688 */
    u8 field_1689;             /* 0x1689 */
    s16 zoid_list[300];        /* 0x168A */
    s8 zoid_list_count;        /* 0x18E2 */
    s8 zoid_got[300];          /* 0x18E3 */
    u8 field_1A0F;             /* 0x1A0F */
    u8 field_1A10;             /* 0x1A10 */
    s8 persons[120];           /* 0x1A11 */
    s8 person_count;           /* 0x1A89 */
    s8 shop_flag[450];         /* 0x1A8A */
    s16 shop_count;            /* 0x1C4C */
    s8 system_flags[0x32];     /* 0x1C4E */
    s32 money;                 /* 0x1C80 */
    s16 map_no;                /* 0x1C84 */
    u8 single_team;            /* 0x1C86 */
    s8 field_1C87;             /* 0x1C87 */
    s8 stage;                  /* 0x1C88 */
    s8 field_1C89;             /* 0x1C89 */
    s8 next_stage;             /* 0x1C8A */
    s8 field_1C8B;             /* 0x1C8B */
    s8 field_1C8C;             /* 0x1C8C */
    s8 field_1C8D;             /* 0x1C8D */
    u8 country;                /* 0x1C8E */
    s8 mount_8;                /* 0x1C8F */
    s8 mount_9;                /* 0x1C90 */
    u8 field_1C91;             /* 0x1C91 */
    s16 save_year;             /* 0x1C92 */
    s8 save_month;             /* 0x1C94 */
    s8 save_day;               /* 0x1C95 */
    u8 field_1C96[6];          /* 0x1C96 */
    s32 play_time;             /* 0x1C9C */
    u8 field_1CA0[2];          /* 0x1CA0 */
    u8 cfg_bgm;                /* 0x1CA2 */
    u8 cfg_se;                 /* 0x1CA3 */
    u8 cfg_voice;              /* 0x1CA4 */
    u8 cfg_rumble;             /* 0x1CA5 */
    u8 cfg_vstime;             /* 0x1CA6 */
    u8 cfg_vsmode;             /* 0x1CA7 */
    s8 cfg_bplimit;            /* 0x1CA8 */
    u8 field_1CA9;             /* 0x1CA9 */
    u8 checksum;               /* 0x1CAA: sum of the record's first size-10 bytes */
    char sig[5];               /* 0x1CAB: "Tears" */
} GameSaveRecord;

#define SAVE_REC_SIZE 0x1CB0
#define SAVE_REC_SIZE_BL 0x1A90

/* compile-time size / offset checks (C89 / C++ compatible static assert) */
typedef char GameSaveRecordSizeCheck[(sizeof(GameSaveRecord) == SAVE_REC_SIZE) ? 1 : -1];
typedef char GameSaveRecordOffPersonGot[(__builtin_offsetof(GameSaveRecord, person_got) == 0x1610) ? 1 : -1];
typedef char GameSaveRecordOffZoidList[(__builtin_offsetof(GameSaveRecord, zoid_list) == 0x168A) ? 1 : -1];
typedef char GameSaveRecordOffZoidGot[(__builtin_offsetof(GameSaveRecord, zoid_got) == 0x18E3) ? 1 : -1];
typedef char GameSaveRecordOffPersons[(__builtin_offsetof(GameSaveRecord, persons) == 0x1A11) ? 1 : -1];
typedef char GameSaveRecordOffShopFlag[(__builtin_offsetof(GameSaveRecord, shop_flag) == 0x1A8A) ? 1 : -1];
typedef char GameSaveRecordOffShopCount[(__builtin_offsetof(GameSaveRecord, shop_count) == 0x1C4C) ? 1 : -1];
typedef char GameSaveRecordOffSystemFlags[(__builtin_offsetof(GameSaveRecord, system_flags) == 0x1C4E) ? 1 : -1];
typedef char GameSaveRecordOffMoney[(__builtin_offsetof(GameSaveRecord, money) == 0x1C80) ? 1 : -1];
typedef char GameSaveRecordOffPlayTime[(__builtin_offsetof(GameSaveRecord, play_time) == 0x1C9C) ? 1 : -1];
typedef char GameSaveRecordOffCfgBgm[(__builtin_offsetof(GameSaveRecord, cfg_bgm) == 0x1CA2) ? 1 : -1];

#ifdef __cplusplus
extern "C" {
#endif
void save_rec_from_bl(GameSaveRecord *dst, const void *bl);
void save_rec_to_bl(void *bl, const GameSaveRecord *src);
#ifdef __cplusplus
}
#endif

#endif
