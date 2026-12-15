extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "types.h"
#ifdef ZOIDS_PORT64
#include "../../port/src/port_game.h"
#endif

#pragma force_active on
#if defined(ENABLE_DEBUG_MENU) || defined(PORT_GAME_API)
#include "../../port/include/port_debug_menu_bridge.h"

typedef struct TeaSoundEnt {
    u16 a;
    u16 b;
    char name[40];
} TeaSoundEnt;
extern u32 TeaSound[539];
#ifdef ZOIDS_PORT64
extern const TeaSoundEnt vs3_TeaSound[70];
#define TEA_BGM_BL_COUNT ((int)(sizeof(TeaSound) / sizeof(TeaSound[0]) / 11))
#define TEA_BGM_VS3_COUNT ((int)(sizeof(vs3_TeaSound) / sizeof(vs3_TeaSound[0])))
#endif
extern s16 TEA_BGMNO;
void TeaBgm(s16 no);
void TeaSoundToHost(void);
const TeaSoundEnt *tea_bgm_table_for(int no, const char **label);

static int audio_rt_bgm_count_internal(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_BL_CAMPAIGN) {
        const int bl = TEA_BGM_BL_COUNT;
        const int vs3 = TEA_BGM_VS3_COUNT;
        return bl > vs3 ? bl : vs3;
    }
    if (PORT_IS_VS3)
        return TEA_BGM_VS3_COUNT;
#endif
    return (int)(sizeof(TeaSound) / sizeof(TeaSound[0]) / 11);
}

void audio_rt_fill_debug(PortDbgSnapshot *snap)
{
    int count;
    int cur;
    const TeaSoundEnt *sound;
    int i;
    if (!snap)
        return;
#ifdef ZOIDS_PORT64
    TeaSoundToHost();
#endif
    count = audio_rt_bgm_count_internal();
    cur = (int)TEA_BGMNO;
    snap->bgm_no = cur;
    snap->bgm_count = count;
    snap->bgm_name[0] = '\0';
    if (cur >= 0 && cur < count) {
        sound = (const TeaSoundEnt *)TeaSound;
#ifdef ZOIDS_PORT64
        {
            const TeaSoundEnt *table = tea_bgm_table_for(cur, 0);
            if (table)
                sound = table;
        }
#endif
        for (i = 0; i < PORT_DBG_NAME_LEN - 1 && sound[cur].name[i] != '\0'; i++) {
            unsigned char c = (unsigned char)sound[cur].name[i];
            if (c < 0x20 || c > 0x7E)
                break;
            snap->bgm_name[i] = (char)c;
        }
        snap->bgm_name[i] = '\0';
    }
}

void audio_rt_play_bgm(int track_id)
{
    int count = audio_rt_bgm_count_internal();
    if (track_id < 0) {
        TeaBgm(-1);
        return;
    }
    if (track_id >= count)
        return;
    if ((int)TEA_BGMNO == track_id)
        TeaBgm(-1);
    TeaBgm((s16)track_id);
}
#endif
#pragma force_active off
}
