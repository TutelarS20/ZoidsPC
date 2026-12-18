#pragma once
#ifdef __cplusplus
extern "C" {
#endif
enum { PORT_VOICE_CHEATS = 3 };
int port_voice_cheat_mask(void);
enum { PORT_CHEAT_SHOP = PORT_VOICE_CHEATS, PORT_CHEAT_ALL, PORT_CHEAT_WEAPONS, PORT_CHEAT_COUNT };
int port_cheat_count(void);
int port_cheat_all(void);
int port_cheat_shop(void);
int port_cheat_weapons(void);
const char *port_garage_socket_label(void);
int port_voice_cheat_unlock(int row);
const char *port_voice_cheat_label(int row);
const char *port_voice_cheat_detail(int row);
int port_vcfg_count(void);
const char *port_vcfg_label(int i);
int port_vcfg_value_count(int i);          /* number of choices */
const char *port_vcfg_value_label(int i, int v);
int port_vcfg_get(int i);
void port_vcfg_set(int i, int v);          /* in-memory + live mixer, via configSet; no disk I/O */
void port_vcfg_save(void);                 /* same write path vanilla uses when leaving CONFIG */
#ifdef __cplusplus
}
#endif
