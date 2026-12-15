/* Battle Legends <-> unified (VS III) save record conversion.
   BL's record is the same struct with smaller arrays (71 pilots, 150 zoids); VS III's
   (GameSaveRecord) is the superset. These pack/unpack at the memory card boundary so
   existing BL saves keep loading. Compiled with the game's headers (like game_data.c). */
#include "types.h"
#include "game_save.h"

extern void *memcpy(void *dst, const void *src, u32 n);
extern void *memset(void *dst, s32 val, u32 n);

void save_rec_from_bl(GameSaveRecord *dst, const void *bl)
{
    const u8 *s = (const u8 *)bl;
    u8 *d = (u8 *)dst;

    memset(d, 0, SAVE_REC_SIZE);

    memcpy(d + 0x0000, s + 0x0000, 0x1610);      /* everything up to person_got */
    memcpy(d + 0x1610, s + 0x1610, 71);          /* person_got [71] */
    memcpy(d + 0x1688, s + 0x1657, 2);           /* field_1688, field_1689 */
    memcpy(d + 0x168A, s + 0x165A, 150 * 2);     /* zoid_list [150] */
    memcpy(d + 0x18E2, s + 0x1786, 1);           /* zoid_list_count */
    memcpy(d + 0x18E3, s + 0x1787, 150);         /* zoid_got [150] */
    memcpy(d + 0x1A0F, s + 0x181D, 2);           /* field_1A0F, field_1A10 */
    memcpy(d + 0x1A11, s + 0x181F, 71);          /* persons [71] */
    memcpy(d + 0x1A89, s + 0x1866, 1);           /* person_count */
    memcpy(d + 0x1A8A, s + 0x1867, 450);         /* shop_flag [450] */
    memcpy(d + 0x1C4C, s + 0x1A2A, 2);           /* shop_count */
    memcpy(d + 0x1C4E, s + 0x1A2C, 0x32);        /* system_flags */
    memcpy(d + 0x1C80, s + 0x1A60, 0x30);        /* money .. end */
}

void save_rec_to_bl(void *bl, const GameSaveRecord *src)
{
    const u8 *s = (const u8 *)src;
    u8 *d = (u8 *)bl;

    memset(d, 0, SAVE_REC_SIZE_BL);

    memcpy(d + 0x0000, s + 0x0000, 0x1610);      /* everything up to person_got */
    memcpy(d + 0x1610, s + 0x1610, 71);          /* person_got [71] */
    memcpy(d + 0x1657, s + 0x1688, 2);           /* field_1688, field_1689 */
    memcpy(d + 0x165A, s + 0x168A, 150 * 2);     /* zoid_list [150] */
    memcpy(d + 0x1786, s + 0x18E2, 1);           /* zoid_list_count */
    memcpy(d + 0x1787, s + 0x18E3, 150);         /* zoid_got [150] */
    memcpy(d + 0x181D, s + 0x1A0F, 2);           /* field_1A0F, field_1A10 */
    memcpy(d + 0x181F, s + 0x1A11, 71);          /* persons [71] */
    memcpy(d + 0x1866, s + 0x1A89, 1);           /* person_count */
    memcpy(d + 0x1867, s + 0x1A8A, 450);         /* shop_flag [450] */
    memcpy(d + 0x1A2A, s + 0x1C4C, 2);           /* shop_count */
    memcpy(d + 0x1A2C, s + 0x1C4E, 0x32);        /* system_flags */
    memcpy(d + 0x1A60, s + 0x1C80, 0x30);        /* money .. end */
}
