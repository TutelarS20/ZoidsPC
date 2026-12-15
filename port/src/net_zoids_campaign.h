#pragma once
#include "net_zoids.h"
#include "../../include/game_difficulty.h"
#include "../../include/game_save.h"

#ifdef __cplusplus
extern "C" {
#endif

enum { ZOIDS_ONLINE_SLOTS = 4 };
typedef enum ZoidsGarageAction {
    ZOIDS_GARAGE_ZOID = 2,
    ZOIDS_GARAGE_EQUIP, ZOIDS_GARAGE_BUY_PART, ZOIDS_GARAGE_BUY_ZOID,
    ZOIDS_GARAGE_SELL_PART, ZOIDS_GARAGE_SELL_ZOID,
    ZOIDS_GARAGE_COLOR, ZOIDS_GARAGE_STRIP,
    ZOIDS_GARAGE_SAVE_REQUEST = 10
} ZoidsGarageAction;

void zoids_campaign_stop(void);
void zoids_campaign_tick(void);
/* Native menu bridge. The returned record is an in-memory draft owned by the
 * campaign session; callers must not persist it or use it as a card record. */
GameSaveRecord *zoids_campaign_native_records(void);
int zoids_campaign_entry_open(void);
int zoids_campaign_native_open(void);
void zoids_campaign_native_close(void);
int zoids_campaign_native_refresh(void);
int zoids_campaign_native_active(void);
int zoids_campaign_other_player(int type);
int zoids_campaign_owned(int type);
int zoids_campaign_request(unsigned action, unsigned item);
#ifdef __cplusplus
}
#endif
