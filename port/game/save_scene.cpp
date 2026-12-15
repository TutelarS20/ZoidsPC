extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "../../src/save/sub_unit_internal.h"

#ifdef ZOIDS_PORT64
/* Read-only scene availability check. Use the same sector layout, signature,
   occupied marker and checksum as TEA_mcLoadFile0_vs3, without mounting a card,
   touching IveSave or publishing a native save/load screen. */
extern "C" long long port_card_io(int, const char *, void *, long long, long long, int);
extern "C" int port_scene_save_sector(int campaign, int battle)
{
    const char *name = campaign ? "ZOIDSBL3.TEA" : "ZOIDSVS2.TEA";
    GameSaveRecord data;
    for (int i = 0; i < 4; ++i) {
        int sector = (battle ? 6 : 2) + i;
        if (port_card_io(0, name, &data, sector * 0x2000, SAVE_REC_SIZE, 0) != SAVE_REC_SIZE)
            continue;
        const u8 *bytes = (const u8 *)&data;
        u8 sum = 0;
        int signature = 1;
        for (int j = 0; j < 5; ++j) if (data.sig[j] != "Tears"[j]) signature = 0;
        for (int j = 0; j < SAVE_REC_SIZE - 10; ++j) sum += bytes[j];
        if (data.has_data && signature &&
            bytes[SAVE_REC_SIZE - 6] == sum)
            return sector;
    }
    return -1;
}
extern "C" unsigned port_scene_save_mask(int campaign, int battle)
{
    const char *name = campaign ? "ZOIDSBL3.TEA" : "ZOIDSVS2.TEA";
    unsigned mask = 0;
    for (int i = 0; i < 4; ++i) {
        GameSaveRecord data;
        int sector = (battle ? 6 : 2) + i;
        if (port_card_io(0, name, &data, sector * 0x2000, SAVE_REC_SIZE, 0) != SAVE_REC_SIZE)
            continue;
        const u8 *bytes = (const u8 *)&data;
        u8 sum = 0;
        int signature = 1;
        for (int j = 0; j < 5; ++j) if (data.sig[j] != "Tears"[j]) signature = 0;
        for (int j = 0; j < SAVE_REC_SIZE - 10; ++j) sum += bytes[j];
        if (data.has_data && signature && bytes[SAVE_REC_SIZE - 6] == sum)
            mask |= 1u << i;
    }
    return mask;
}
extern "C" int port_scene_save_info(int campaign, int battle, int slot,
                                     PortMainMenuSave *info)
{
    if (!info || slot < 0 || slot >= 4) return 0;
    memset(info, 0, sizeof(*info));
    const char *name = campaign ? "ZOIDSBL3.TEA" : "ZOIDSVS2.TEA";
    GameSaveRecord data;
    int sector = (battle ? 6 : 2) + slot;
    if (port_card_io(0, name, &data, sector * 0x2000, SAVE_REC_SIZE, 0) != SAVE_REC_SIZE)
        return 0;
    const u8 *bytes = (const u8 *)&data;
    u8 sum = 0;
    for (int j = 0; j < SAVE_REC_SIZE - 10; ++j) sum += bytes[j];
    int signature = 1;
    for (int j = 0; j < 5; ++j) if (data.sig[j] != "Tears"[j]) signature = 0;
    if (!data.has_data || !signature || bytes[SAVE_REC_SIZE - 6] != sum) return 0;
    info->occupied = 1;
    info->stage = data.stage;
    info->zoids = data.owned_zoid_count;
    info->money = data.money;
    info->play_time = data.play_time;
    info->year = data.save_year;
    info->month = data.save_month;
    info->day = data.save_day;
    return 1;
}

#endif

#ifdef PORT_GAME_API
extern "C" {
int port_mod_save_protected(void);
void port_mod_notify_save_skipped(void);
}
#endif

#ifdef PORT_GAME_API
int port_save_should_skip(void)
{
    if (port_mod_save_protected()) {
        port_mod_notify_save_skipped();
        return 1;
    }
    return 0;
}
#endif
#pragma readonly_strings off
}
