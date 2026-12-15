#pragma once
#ifdef __cplusplus
extern "C" {
#endif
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
