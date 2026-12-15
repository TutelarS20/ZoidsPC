#pragma once
#include "../../include/game_save.h"

int zoids_pilot_allowed(const GameSaveRecord *catalog, int id);
int zoids_pilot_for_seat(unsigned seat);
int zoids_pilot_cycle(const GameSaveRecord *catalog, int id, int step);
