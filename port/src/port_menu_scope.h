/* Lexical ownership for game camera passes. Nested dialogs restore their caller. */
#pragma once
#ifdef ZOIDS_PORT64
#include "port_game.h"
#include "port_ui_game.h"
#ifdef __cplusplus
struct PortMenuCamera {
    const char *previous;
    bool changed;
    explicit PortMenuCamera(const char *owner, bool force = false)
        : previous(nullptr), changed(force || !PORT_IS_VS3) {
        if (changed) {
            previous=port_menu_ui_owner();
            port_gfx_set_menu_ui(owner);
        }
    }
    ~PortMenuCamera() { if (changed) port_gfx_set_menu_ui(previous); }
};
#define BL_MENU_CAMERA(owner) PortMenuCamera port_menu_camera(owner)
#endif
#else
#define BL_MENU_CAMERA(owner) ((void)0)
#endif
