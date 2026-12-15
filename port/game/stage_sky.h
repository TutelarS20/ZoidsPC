#ifndef PORT_STAGE_SKY_H
#define PORT_STAGE_SKY_H

/* VS III physical skymapNN.dat families, including VS I imports at 110.
 * Match the sky texture, not mission names or lighting shared by other maps.
 * NATIVE archives have no dome texture. Leave their backdrop to the game. */
enum SkyFamily {
    SKY_UNKNOWN, SKY_NATIVE, SKY_BLUE, SKY_DUST, SKY_DUNES, SKY_DUSK, SKY_GOLD,
    SKY_RED, SKY_GRAY, SKY_SNOW, SKY_NIGHT, SKY_TEAL, SKY_DEEP
};

typedef struct StageSky {
    int preset;
    float zenith[3], horizon[3], cloud[3], coverage;
} StageSky;

/* Render-space fits to the upper sky, distant haze and lit clouds. The
 * original blue domes differ mainly along the bottom of the texture. */
static const StageSky stage_skies[] = {
    [SKY_BLUE]  = {PORT_DBG_SKY_CLEAR_DAY, {0.065f,0.115f,0.64f}, {0.68f,0.82f,0.91f}, {0.96f,0.99f,1.0f}, 0.40f},
    [SKY_DUST]  = {PORT_DBG_SKY_CLEAR_DAY, {0.065f,0.115f,0.64f}, {0.68f,0.69f,0.65f}, {0.98f,0.99f,1.0f}, 0.39f},
    [SKY_DUNES] = {PORT_DBG_SKY_DESERT, {0.065f,0.115f,0.64f}, {0.815f,0.61f,0.395f}, {1.0f,1.0f,1.0f}, 0.385f},
    [SKY_DUSK]  = {PORT_DBG_SKY_DESERT_DUSK, {0.20f,0.095f,0.24f}, {1.0f,0.89f,0.74f}, {1.0f,0.93f,0.94f}, 0.49f},
    [SKY_GOLD]  = {PORT_DBG_SKY_SUNSET, {0.46f,0.14f,0.075f}, {0.96f,0.78f,0.39f}, {1.0f,0.91f,0.55f}, 0.43f},
    [SKY_RED]   = {PORT_DBG_SKY_SUNSET, {0.055f,0.02f,0.09f}, {0.69f,0.45f,0.36f}, {0.83f,0.63f,0.59f}, 0.45f},
    [SKY_GRAY]  = {PORT_DBG_SKY_OVERCAST, {0.21f,0.24f,0.29f}, {0.73f,0.73f,0.73f}, {0.81f,0.81f,0.83f}, 0.78f},
    [SKY_SNOW]  = {PORT_DBG_SKY_ARCTIC, {0.21f,0.24f,0.29f}, {0.73f,0.73f,0.73f}, {0.81f,0.81f,0.83f}, 0.78f},
    [SKY_NIGHT] = {PORT_DBG_SKY_NIGHT, {0.005f,0.006f,0.018f}, {0.065f,0.087f,0.115f}, {0.19f,0.24f,0.30f}, 0.32f},
    [SKY_TEAL]  = {PORT_DBG_SKY_NIGHT, {0.005f,0.018f,0.035f}, {0.065f,0.10f,0.125f}, {0.12f,0.33f,0.43f}, 0.45f},
    [SKY_DEEP]  = {PORT_DBG_SKY_NIGHT, {0.043f,0.07f,0.13f}, {0.10f,0.19f,0.29f}, {0.44f,0.68f,0.93f}, 0.28f}
};

static int stage_sky_family(int stage, int preset)
{
    static const unsigned char families[] = {
        /*   0 */ SKY_BLUE, SKY_NIGHT, SKY_DUST, SKY_BLUE, SKY_BLUE, SKY_DUSK, SKY_BLUE, SKY_GOLD, SKY_DUST, SKY_DUSK,
        /*  10 */ SKY_BLUE, SKY_GOLD, SKY_BLUE, SKY_TEAL, SKY_BLUE, SKY_NIGHT, SKY_GRAY, SKY_NIGHT, SKY_RED, SKY_DUSK,
        /*  20 */ SKY_GOLD, SKY_GOLD, SKY_BLUE, SKY_DUSK, SKY_NIGHT, SKY_DUST, SKY_DUNES, SKY_GOLD, SKY_GOLD, SKY_DUST,
        /*  30 */ SKY_NATIVE, SKY_NATIVE, SKY_GOLD, SKY_NATIVE, SKY_NATIVE, SKY_NIGHT, SKY_DUST, SKY_NATIVE, SKY_BLUE, SKY_BLUE,
        /*  40 */ SKY_NATIVE, SKY_NATIVE, SKY_NATIVE, SKY_NATIVE, SKY_NATIVE, SKY_NATIVE, SKY_NATIVE, SKY_NATIVE, SKY_NATIVE, SKY_NATIVE,
        /*  50 */ SKY_DUST, SKY_DUSK, SKY_BLUE, SKY_DUSK, SKY_NATIVE, SKY_NIGHT, SKY_DUNES, SKY_NATIVE, SKY_DUST, SKY_DUSK,
        /*  60 */ SKY_NATIVE, SKY_DEEP, SKY_DUST, SKY_DUST, SKY_GRAY, SKY_DUST, SKY_NATIVE, SKY_NATIVE, SKY_DUST, SKY_DEEP,
        /*  70 */ SKY_NATIVE, SKY_SNOW, SKY_NIGHT, SKY_DUST, SKY_DUST, SKY_DUST, SKY_DUSK, SKY_NATIVE, SKY_NIGHT, SKY_DEEP,
        /*  80 */ SKY_NATIVE, SKY_NATIVE, SKY_NATIVE, SKY_NATIVE, SKY_NATIVE, SKY_UNKNOWN, SKY_UNKNOWN, SKY_UNKNOWN, SKY_UNKNOWN, SKY_UNKNOWN,
        /*  90 */ SKY_DUST, SKY_DUST, SKY_NATIVE, SKY_NATIVE, SKY_DUST, SKY_DUST, SKY_BLUE, SKY_DUSK, SKY_BLUE, SKY_DUSK,
        /* 100 */ SKY_UNKNOWN, SKY_UNKNOWN, SKY_UNKNOWN, SKY_UNKNOWN, SKY_UNKNOWN, SKY_UNKNOWN, SKY_UNKNOWN, SKY_UNKNOWN, SKY_UNKNOWN, SKY_UNKNOWN,
        /* 110 */ SKY_BLUE, SKY_NIGHT, SKY_DUST, SKY_BLUE, SKY_BLUE, SKY_DUSK, SKY_BLUE, SKY_GOLD, SKY_DUST, SKY_DUSK,
        /* 120 */ SKY_BLUE, SKY_GOLD, SKY_BLUE, SKY_TEAL, SKY_BLUE, SKY_NIGHT, SKY_GRAY, SKY_TEAL, SKY_RED, SKY_BLUE,
        /* 130 */ SKY_BLUE,
    };
    if (!PORT_IS_VS3 || preset != PORT_DBG_SKY_AUTO || (unsigned)stage >= sizeof families)
        return SKY_UNKNOWN;
    return families[stage];
}

#endif
