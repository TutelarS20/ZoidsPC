// Standalone localization check. Run from a directory containing ui/i18n.
#include "localization.h"
#include "port_game.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int port_game = PORT_GAME_VS3, port_campaign;
short menudemomsg = 101, menudemoselmsg[2] = {1, -1};
char menudispwinstr[400], menudemoselstr1[80], menudemoselstr2[80];
#ifdef __ANDROID__
// Relative SDL paths use the Java asset manager, absent in adb shell.
#include <unistd.h>
const char *port_resource_base(void) {
    static char path[1024];
    if (!getcwd(path, sizeof path - 1)) return "./";
    return strcat(path, "/");
}
#else
const char *port_resource_base(void) { return "./"; }
#endif

int main(void) {
    char map[0x3300] = {0}, out[320];
    unsigned offsets[1] = {0};
    unsigned char japanese[] = {0x83, 0x5d, 0};
    unsigned char patched[] = "Custom translation";
    port_locale_init();
    port_locale_menu(offsets, 1, japanese, sizeof japanese);
    port_menu_text(out, sizeof out, (char *)japanese);
    assert(strstr(out, "Zoid Battles"));
    assert(!strcmp(port_name_translation("pilot", 0, (char *)japanese, NULL), "BIT"));
    assert(!port_name_translation("pilot", 0, "CUSTOM", NULL));
    assert(strstr(port_detail_translation(6, 0), "Blitz Team"));
    assert(strstr(port_campaign_text(menudispwinstr), "Planet Zi"));
    assert(!strcmp(port_campaign_text(menudemoselstr1), "Take the tutorial"));
    assert(!strcmp(port_campaign_text(menudemoselstr2), "Skip the tutorial"));
    port_locale_map(map, 0, 0);
    assert(!strcmp(port_campaign_text(map+0x28), "Blitz Team"));
    port_locale_map(map, 1, 1);
    assert(!strcmp(port_campaign_text(map+0x8c), "Destroy all enemies"));
    assert(strstr(port_campaign_text(map+0x272), "Development Lab"));
    assert(!port_campaign_text(map+0x273));
    port_locale_map(map, 1, 71);
    assert(strstr(port_tutorial_text(0), "operations check"));
    port_campaign = PORT_CAMPAIGN_BL;
    assert(!port_campaign_text(menudispwinstr));
    assert(!port_tutorial_text(0));
    port_campaign = PORT_CAMPAIGN_DEFAULT;
    port_locale_set("ja");
    assert(!port_campaign_text(menudispwinstr));
    assert(!port_detail_translation(6, 0));
    port_locale_set("es");
    assert(!strcmp(port_name_translation("pilot", 16, (char *)japanese, NULL), "VAN Y FIONA"));
    assert(strstr(port_campaign_text(menudispwinstr), "Planet Zi"));
    port_locale_set("en");
    port_locale_menu(offsets, 1, patched, sizeof patched);
    assert(!port_campaign_text(menudispwinstr));
    port_menu_text(out, sizeof out, (char *)patched);
    assert(!strcmp(out, (char *)patched));
    assert(strstr(port_detail_translation(6, 0), "Blitz Team"));
    puts("PASS: VS III, choices, names, details, maps, tutorials, JP, ES, BL, patch");
}
