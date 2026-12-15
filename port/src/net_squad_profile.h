#pragma once
#include "net_squad_garage.h"
#include "net_zoids_wire.h"
typedef struct SquadProfile {
    unsigned generation;
    uint16_t model;
    uint8_t finish, pilot;
    uint8_t colors[SQUAD_COLOR_POINTS]; // 0 = factory, 1..26 = A..Z
    char name[SQUAD_NAME_BYTES];
    PaintStyle style;
    ZoidsNetProposal build;
} SquadProfile;
int squad_profile_receive(SquadProfile *profile, unsigned seat, const uint8_t *wire);
void squad_profile_send(const SquadProfile *profile, unsigned seat);
void squad_profile_refresh_paint(SquadProfile *p, unsigned seat);
typedef enum { SQUAD_INITIALIZE, SQUAD_WORKSHOP, SQUAD_SELECT, SQUAD_COLOR, SQUAD_PILOT } SquadEdit;
int squad_profile_edit(SquadProfile *p, unsigned seat, SquadEdit edit, unsigned item);
unsigned squad_legacy_model(unsigned index);
const struct GameSaveRecord *squad_catalog(void);
int squad_available(unsigned index);
const char *squad_finish(unsigned index);
