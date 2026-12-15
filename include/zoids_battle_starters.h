#pragma once

// VS III Zoid Battle. Slots are in the order used by the native new-game save.
enum {
    VS3_CANNON_TORTOISE = 2,
    VS3_MOLGA = 6,
    VS3_COMMAND_WOLF = 12,
    VS3_HELCAT = 9,
    VS3_STARTING_BP = 30000
};
#define VS3_STARTING_PILOTS 0, 1, 2, 3, 16, 17, 47, 59, 60, 61
#define VS3_STARTING_ZOIDS VS3_CANNON_TORTOISE, VS3_MOLGA, VS3_COMMAND_WOLF, VS3_HELCAT
