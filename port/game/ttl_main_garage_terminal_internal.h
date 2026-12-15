#ifndef ZOIDS_TTL_MAIN_GARAGE_TERMINAL_INTERNAL_H
#define ZOIDS_TTL_MAIN_GARAGE_TERMINAL_INTERNAL_H

#ifdef ZOIDS_PORT64
extern "C" {
extern bool port_shop_terminal_active();
extern bool port_shop_terminal_available();
void port_shop_publish_menu();
bool port_save_terminal_ready();
void port_publish_save_terminal();
HSD_JObj *flPictureSelect(char *name);
}
#endif

#endif
