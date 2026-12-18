#pragma once
#ifdef __cplusplus
extern "C" {
#endif
enum {
    PORT_CONFIG_AUDIO, PORT_CONFIG_GAMEPLAY, PORT_CONFIG_DISPLAY, PORT_CONFIG_RENDERING,
    PORT_CONFIG_GRAPHICS, PORT_CONFIG_CONTROLS, PORT_CONFIG_MODS, PORT_CONFIG_MAIN_COUNT,
    PORT_CONFIG_SHADOWS = PORT_CONFIG_MAIN_COUNT, PORT_CONFIG_LIGHTING,
    PORT_CONFIG_POST, PORT_CONFIG_WEATHER, PORT_CONFIG_CHEATS, PORT_CONFIG_TAB_COUNT
};
enum { PORT_SETTING_TOGGLE, PORT_SETTING_CHOICE, PORT_SETTING_SLIDER,
       PORT_SETTING_BINDING, PORT_SETTING_ACTION, PORT_SETTING_DISABLED };
enum { PORT_HUD_PALETTE_DEFAULT, PORT_HUD_PALETTE_BATTLE_LEGENDS, PORT_HUD_PALETTE_COUNT };
int port_config_hud_palette(void);
void port_config_set_upscaler_support(int xess, int dlss);
typedef struct PortMenuSetting {
    const char *label, *description;
    int kind, restart, palette_preview;
    float fraction;
    char value[64];
} PortMenuSetting;
int port_menu_setting_count(int tab);
int port_menu_setting_is_rain(int tab, int row);
void port_menu_setting_get(int tab, int row, PortMenuSetting *out);
/* May run under the scene-menu mutex. Publish owner-thread work only;
   never wait for presentation, acquire gfx_lock, or pump frames here. */
int port_menu_setting_change(int tab, int row, int dir, int confirm);
#ifdef __cplusplus
}
#endif
