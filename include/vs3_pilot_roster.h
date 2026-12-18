#pragma once
#include "game_save.h"

// Compact once before sorting. Invalid entries may also be at the end of the list.
static inline void vs3_compact_pilots(GameSaveRecord *save)
{
    const int capacity = sizeof save->persons / sizeof save->persons[0];
    int count = save->person_count;
    if (count > capacity) count = capacity;
    int kept = 0;
    for (int i = 0; i < count; ++i) {
        int id = save->persons[i];
        if (id >= 0 && id < capacity)
            save->persons[kept++] = (s8)id;
    }
    save->person_count = (s8)kept;
    while (kept < count) save->persons[kept++] = -1;
}
