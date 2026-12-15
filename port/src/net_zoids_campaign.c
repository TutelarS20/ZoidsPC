#include "net_zoids_campaign.h"
#include "net_squad_garage.h"
#include <string.h>

extern GameSaveRecord IveSave[9];

// Native menus edit a private projection. Record 4 is the snapshot against
// which a request was made, even while the player is previewing a change.
static struct {
    int open;
    unsigned revision;
    GameSaveRecord records[9];
} farm;

int zoids_campaign_native_active(void) { return farm.open; }

GameSaveRecord *zoids_campaign_native_records(void)
{
    return farm.open ? farm.records : IveSave;
}

int zoids_campaign_native_refresh(void)
{
    if (!farm.open || !squad_farm_refresh(farm.records, &farm.revision)) return 0;
    farm.records[4] = farm.records[0];
    return 1;
}

int zoids_campaign_entry_open(void)
{
    if (!squad_entry_begin(farm.records)) return 0;
    farm.open = 1;
    farm.revision = 0;
    return 1;
}

int zoids_campaign_native_open(void)
{
    if (!squad_farm_ready()) return 0;
    farm.open = 1;
    farm.revision = 0;
    farm.open = zoids_campaign_native_refresh();
    return farm.open;
}

void zoids_campaign_native_close(void) { farm.open = 0; }

void zoids_campaign_stop(void)
{
    zoids_lobby_cancel();
    zoids_lobby_stop();
    memset(&farm, 0, sizeof farm);
}

void zoids_campaign_tick(void)
{
    if (farm.open && squad_campaign_active()) zoids_lobby_tick();
}

int zoids_campaign_owned(int type)
{
    if (!farm.open) return 0;
    const GameSaveRecord *snapshot = &farm.records[4];
    for (unsigned i = 0; i < snapshot->owned_zoid_count; ++i)
        if (snapshot->owned_zoids[i] == type) return 1;
    return 0;
}

int zoids_campaign_other_player(int type)
{
    const int owner = farm.open ? squad_model_owner(type) : -1;
    return owner >= 0 && owner != zoids_lobby_player() ? owner + 1 : 0;
}

int zoids_campaign_request(unsigned action, unsigned item)
{
    return farm.open && squad_farm_request(&farm.records[4], farm.revision, action, item);
}
