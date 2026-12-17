#pragma once
#include "../src/net_zoids.h"
#include "../src/port_online_farm_state.h"

// Native Mission Farm owns the UI. Only the host advances the campaign.
void story_farm_open(void);
bool story_farm_tick(void);
bool story_farm_set_ready(bool ready);
bool story_farm_peer_ready(void);
void story_farm_publish(bool ready);
void story_farm_view(PortOnlineFarmState *view);
int story_guest_country(void);
bool story_farm_receive(const unsigned char *data, int length);
void story_farm_ready(void);
bool story_farm_accept(const unsigned char *data, int length, ZoidsNetLoadout *partner);
void story_farm_close(void);
void story_farm_reset(void);
