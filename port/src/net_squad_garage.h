#pragma once
#include "net_zoids.h"
#include "port_main_menu.h"
#include "paint_style.h"
#ifdef __cplusplus
extern "C" {
#endif

struct GameSaveRecord;
int squad_slot(int slot, PortOnlineSaveSlot *info);
int squad_start(int host, const PortOnlineLobbyActions *action);
void squad_stop(void);
int squad_host_from_farm(void);
int squad_native_host(void);
int squad_return_ready(unsigned stage, int new_run);
int squad_entry_available(void);
int squad_entry_begin(struct GameSaveRecord *draft);
int squad_entry_routes(void);
int squad_entry_confirm(unsigned pilot, unsigned route);
void squad_tick(void);
int squad_receive(unsigned sender, int kind, const uint8_t *data, int len);
void squad_sync_build(unsigned seat);
void squad_set_build(unsigned seat, unsigned generation, const ZoidsNetProposal *build);
unsigned squad_ready_mask(void);
void squad_hud_tick(void);
unsigned long long squad_face(unsigned seat, ZoidsNetLoadout *model);
int squad_model_owner(int type);
unsigned long long squad_model_face(int type);
int squad_farm_ready(void);
int squad_farm_refresh(struct GameSaveRecord *save, unsigned *revision);
int squad_farm_request(const struct GameSaveRecord *save, unsigned revision, unsigned action, unsigned item);
int squad_farm_toggle(void);
int squad_farm_save(void);
void squad_farm_painted(void);
int squad_trade_pending(void);
int squad_trade_succeeded(void);
const char *squad_farm_status(void);
void squad_capture_faces(void);
void squad_members(PortSquadMember *members);
void port_squad_hud_publish(const PortSquadMember *members, int count, int local);
#ifdef __cplusplus
}
#endif
