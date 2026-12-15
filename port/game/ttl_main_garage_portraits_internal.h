#ifndef ZOIDS_TTL_MAIN_GARAGE_PORTRAITS_INTERNAL_H
#define ZOIDS_TTL_MAIN_GARAGE_PORTRAITS_INTERNAL_H

#ifdef ZOIDS_PORT64
extern "C" {
#include "../src/paint_style.h"
extern "C" void port_garage_portrait_draw(void *camera, void *lights, void *root,
                                           void *zoid_state);
extern "C" void port_garage_portrait_precache_draw(void *camera, void *lights, void *root,
                                                     void *zoid_state, unsigned long long hash);
extern "C" void port_garage_portrait_bounds_begin(void *root, int owned);
extern "C" void port_garage_portrait_bounds_end(void);
extern "C" unsigned long long port_portrait_hash_slot(const GameSaveRecord *save, int slot);
extern "C" unsigned long long port_portrait_hash_owned(unsigned long long appearance);
extern void port_precache_portraits(const GameSaveRecord *save);
void port_precache_farm_faces(const GameSaveRecord *save);
void port_queue_painted_portraits(void);
void port_refresh_painted_portraits(MenuArchive *back, const GameSaveRecord *save);
extern "C" ZoidState *zoid_rt_at(s32 index);
extern "C" unsigned long long port_portrait_hash_values(int zi, int color, const short parts[28], const signed char colors[28], int option, const short sub[3]);
extern "C" int port_portrait_cache_exists(unsigned long long hash);
extern "C" int port_shop_portrait_exists(unsigned long long hash);
extern "C" void port_portrait_cache_set_hash(unsigned long long hash);
extern "C" void port_gx_portrait_precache_begin(void);
extern "C" void port_gx_portrait_precache_end(void);
extern "C" void sWeaponDispZoid(ZoidState *zoid);
extern "C" void port_portrait_cache_set_hash(unsigned long long hash);
unsigned long long port_face_portrait_hash(const GameSaveRecord *save, int slot);
void port_garage_portrait_finish(void *camera, void *lights, void *root,
                                        unsigned long long hash, int owner, bool face = false);
void garage_capture_portrait(MenuArchive *back, int slot, int owner, bool face, unsigned long long hash);
void mount_owned_portrait(ZoidState *zoid, const GameSaveRecord &save, int slot);
unsigned long long port_portrait_hash_default(int zi);
}
#endif

#endif
