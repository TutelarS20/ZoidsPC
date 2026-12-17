#pragma once

// Four-seat VS uses independent team, equipment and controller selections.
// Both roster builders set all four seats before entering game0.
void battle_set_cpu_seat(unsigned seat, int cpu);

// Native Battle slots, not pad indices. Zero selects normal solo rules.
void battle_set_coop_humans(unsigned slots);
int battle_has_coop_roster(void);
void battle_prioritize_targets(unsigned cpu, int *nearest, int count, unsigned humans);
