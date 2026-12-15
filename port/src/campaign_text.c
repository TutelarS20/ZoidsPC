// Resolve only the game's known text buffers. The original bytes still drive
// scene timing, branching, native layout and the game's fallback renderer.
#include "localization.h"
#include "port_game.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

extern short menudemomsg, menudemoselmsg[2];
extern char menudispwinstr[400], menudemoselstr1[80], menudemoselstr2[80];
static uintptr_t map_base;
static int mission;
static char help_source[sizeof menudispwinstr];

// The native mission and garage share menudispwinstr. Keep the original
// encoding for layout and distinguish the help box from a story line.
char *port_garage_help(void) {
    memcpy(help_source, menudispwinstr, sizeof help_source);
    help_source[sizeof help_source - 1] = 0;
    return help_source;
}

int port_is_story_line(const char *src) {
    return src == menudispwinstr;
}

// Translate after model glyph measurement, keeping the native panel width.
const char *port_model_label(const char *text, char *out, int capacity) {
    if (!PORT_IS_VS3 || !text || !*text)
        return text;
    char key[80];
    size_t len = strlen(text);
    while (len && text[len-1] == ' ')
        --len;
    if (len > sizeof key - sizeof "model.")
        return text;
    if (!strncmp(text, "MISSION-", 8)) {
        snprintf(out, capacity, "%s%s", port_tr("MISSION"), text + 7);
        return out;
    }
    snprintf(key, sizeof key, "model.%.*s", (int)len, text);
    const char *value = port_tr(key);
    return value == key ? text : value;
}

void port_locale_map(const void *base, int mode, int number) {
    map_base = mode == 1 ? (uintptr_t)base : 0;
    mission = number;
}

const char *port_campaign_text(const char *src) {
    if (!src)
        return NULL;
    if (src == help_source) {
        static char help[320];
        port_menu_text(help, sizeof help, src);
        return help;
    }
    char key[64];
    const char *game = !PORT_IS_VS3 || PORT_IS_BL_CAMPAIGN ? "bl" : "vs3";
    if (src == menudispwinstr) {
        snprintf(key, sizeof key, "%s.demo.%d", game, menudemomsg);
    } else if (src == menudemoselstr1 || src == menudemoselstr2) {
        snprintf(key, sizeof key, "%s.demo.%d.%d", game, menudemoselmsg[0], src == menudemoselstr2);
    } else {
        uintptr_t offset = (uintptr_t)src - map_base;
        if (!map_base || offset >= 0x2a84)
            return NULL;
        const char *field = offset == 0x28   ? "title"
                            : offset == 0x8c ? "win"
                            : offset == 0xdc ? "loss"
                                             : NULL;
        if (field) {
            snprintf(key, sizeof key, "%s.M%03d.%s", game, mission, field);
        } else {
            if (offset < 0x240)
                return NULL;
            unsigned slot = (unsigned)(offset - 0x240) / 0x24c, part = (offset - 0x240) % 0x24c;
            if (slot >= 18 || (part != 0 && part != 50))
                return NULL;
            snprintf(key, sizeof key, "%s.M%03d.%s%u", game, mission, part ? "info" : "name", slot);
        }
    }
    return port_translation(key);
}
