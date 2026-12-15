#ifndef ZOIDS_TTL_MAIN_PORT_BOOT_INTERNAL_H
#define ZOIDS_TTL_MAIN_PORT_BOOT_INTERNAL_H

#ifdef ZOIDS_PORT64
extern "C" s32 sReadTable(char *name, void *dest, s32 size);
extern "C" void vs3_prepare_zoid_catalog(void);
#endif

#endif
