#include "game_save.h"
#include "../src/mod/mod_api.h"
#include "../src/paint_style.h"

// Inventory order is independent of the player/partner assignment. Preserve
// existing player1 rules for the first copy, then address repeats separately.
int port_paint_hangar_owner(const GameSaveRecord *save, int slot)
{
    if (!save || slot < 0 || slot >= save->owned_zoid_count || slot >= PAINT_MAX_COPIES) return 0;
    int previous = 0;
    for (int i = 0; i < slot; ++i)
        if (save->owned_zoids[i] == save->owned_zoids[slot]) ++previous;
    return previous ? PAINT_OWNER_COPY + previous - 1 : 0;
}

static unsigned long long portrait_hash_byte(unsigned long long hash, unsigned char value)
{
    return (hash ^ value) * 1099511628211ULL;
}

static unsigned long long portrait_hash_u16(unsigned long long hash, unsigned short value)
{
    hash = portrait_hash_byte(hash, (unsigned char)value);
    return portrait_hash_byte(hash, (unsigned char)(value >> 8));
}

unsigned long long port_portrait_hash_values(int zoid_id, int color,
                                              const short parts[28],
                                              const signed char part_colors[28],
                                              int option, const short sub[3])
{
    unsigned long long hash = 14695981039346656037ULL;
    static const unsigned char version[] = {
        'p', 'o', 'r', 't', 'r', 'a', 'i', 't', '-', 's', 'l', 'o', 't', '-', 'v', '1'
    };
    int i;

    if (!parts || !part_colors || !sub)
        return 0;

    for (i = 0; i < (int)sizeof(version); ++i)
        hash = portrait_hash_byte(hash, version[i]);

    /* Stable field order and little-endian integer encoding, independent of host layout. */
    hash = portrait_hash_u16(hash, (unsigned short)zoid_id);
    hash = portrait_hash_byte(hash, (unsigned char)color);
    for (i = 0; i < 28; ++i)
        hash = portrait_hash_u16(hash, (unsigned short)parts[i]);
    for (i = 0; i < 28; ++i)
        hash = portrait_hash_byte(hash, (unsigned char)part_colors[i]);
    hash = portrait_hash_u16(hash, (unsigned short)option);
    for (i = 0; i < 3; ++i)
        hash = portrait_hash_u16(hash, (unsigned short)sub[i]);

    return hash;
}

/* Keep the catalogue keys stable. The old slot images stay on disk while
   the model-relative angle is generated under a different cache key. */
unsigned long long port_portrait_hash_owned(unsigned long long appearance)
{
    static const unsigned char version[] = "owned-thumbnail-equipment-v4";
    if (!appearance)
        return 0;
    for (unsigned i = 0; i + 1 < sizeof(version); ++i)
        appearance = portrait_hash_byte(appearance, version[i]);
    return appearance;
}

unsigned long long port_portrait_hash_slot(const GameSaveRecord *save, int slot)
{
    if (!save || slot < 0 || slot >= 30)
        return 0;
    unsigned long long hash = port_portrait_hash_owned(
        port_portrait_hash_values(save->owned_zoids[slot], save->zoid_color[slot],
                                  save->zoid_parts[slot], save->part_colors[slot],
                                  save->zoid_field_119E[slot], save->zoid_field_11DA[slot]));
    unsigned long long visual = port_variant_visual_key(save->owned_zoids[slot]);
    if (visual) hash = (hash ^ visual) * 1099511628211ULL;
    return port_paint_owner_hash(hash, port_paint_model_for_type(save->owned_zoids[slot]),
                                 port_paint_hangar_owner(save, slot));
}
