#pragma once
#include "../../include/game_save.h"
#include "net_zoids.h"

#ifdef __cplusplus
extern "C" {
#endif

int zoids_store_price(unsigned id, int selling);
int zoids_model_price(unsigned model, int selling);
int zoids_part_price(unsigned model, unsigned point, unsigned id);
int zoids_native_apply_kit(GameSaveRecord *save, const uint16_t *parts, const uint8_t *colors);
int zoids_custom_loadout(unsigned model, unsigned pilot, const uint16_t *parts, const uint8_t *colors,
                         ZoidsNetLoadout *out);
int zoids_factory_loadout(unsigned model, unsigned pilot, ZoidsNetLoadout *out);
void zoids_native_initial_flags(s8 *flags);
const GameSaveRecord *zoids_native_catalog(const s8 *flags);
void zoids_native_init_unit(GameSaveRecord *record, s16 slot, s16 model);
void zoids_native_default_parts(GameSaveRecord *save, s16 slot, s16 zoid);
int zoids_native_variant(s16 pilot);
int zoids_native_loadout(const GameSaveRecord *save, unsigned player, ZoidsNetLoadout *loadout);
int zoids_native_valid_build(const GameSaveRecord *save, unsigned slot);
int zoids_native_color(GameSaveRecord *save, unsigned player, unsigned point, unsigned color);
int zoids_native_equip(GameSaveRecord *save, unsigned player, unsigned mount, int part);

#ifdef __cplusplus
}
#endif
