// Resolve only the game's known text buffers. The original bytes still drive
// scene timing, branching, native layout and the game's fallback renderer.
#include "localization.h"
#include "port_game.h"
#include <SDL3/SDL_stdinc.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

extern short menudemomsg, menudemoselmsg[2];
extern char menudispwinstr[400], menudemoselstr1[80], menudemoselstr2[80];
static uintptr_t map_base;
static int mission;
static char map_prefix;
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

// Both portraits are drawn before the message. Only a visible plate can
// replace a speaker line (a voice off screen may have no portrait at all).
static const char *plates[2];

void port_story_nameplate(int side, const char *name) {
    if ((unsigned)side < 2)
        plates[side] = name;
}

static int matches_plate(const char *speaker, const char *plate) {
    if (!SDL_strcasecmp(speaker, plate))
        return 1;
    // The BL scripts and the pilot table use different names for these roles.
    if (!strcmp(plate, "OPERATOR (REPUBLIC)"))
        return !SDL_strcasecmp(speaker, "Republic operator");
    if (!strcmp(plate, "OPERATOR(EMPIRE)"))
        return !SDL_strcasecmp(speaker, "Empire operator") ||
               !SDL_strcasecmp(speaker, "Imperial operator") ||
               !SDL_strcasecmp(speaker, "Operador del Imperio");
    return 0;
}

const char *port_story_body(const char *line) {
    const char *end = strchr(line, '\n');
    if (!end || !end[1])
        return line;
    const char *body = end + 1;
    // Disc lines are space-padded. BL adds a colon, VS III usually does not.
    while (end > line && (end[-1] == ' ' || end[-1] == ':')) --end;
    const char *start = line;
    while (start < end && *start == ' ') ++start;
    char speaker[96];
    if (end == start || (size_t)(end - start) >= sizeof speaker)
        return line;
    memcpy(speaker, start, end - start);
    speaker[end - start] = 0;
    for (int i = 0; i < 2; ++i) {
        if (!plates[i]) continue;
        char name[96], label[96];
        SDL_strlcpy(name, plates[i], sizeof name);
        size_t n = strlen(name);
        while (n && name[n-1] == ' ') name[--n] = 0;
        if (matches_plate(speaker, name) ||
            !SDL_strcasecmp(speaker, port_model_label(name, label, sizeof label)))
            return body;
    }
    return line;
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
    // Same order as rdMapStr in s_file_unit.cpp. BL only uses mission data.
    map_prefix = (unsigned)mode < 6 ? "BMDVFQ"[mode] : 0;
    map_base = map_prefix && (mode == 1 || (PORT_IS_VS3 && !PORT_IS_BL_CAMPAIGN))
        ? (uintptr_t)base : 0;
    mission = number;
}

const char *port_tutorial_text(int page) {
    if (!PORT_IS_VS3 || PORT_IS_BL_CAMPAIGN || map_prefix != 'M' || page < 0)
        return NULL;
    char key[48];
    snprintf(key, sizeof key, "vs3.M%03d.help%d", mission, page);
    return port_translation(key);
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
            snprintf(key, sizeof key, "%s.%c%03d.%s", game, map_prefix, mission, field);
        } else {
            if (offset < 0x12c)
                return NULL;
            unsigned slot = (unsigned)(offset - 0x12c) / 0x24c;
            switch ((offset - 0x12c) % 0x24c) {
                case 0: field = "unit"; break;
                case 0x4c: field = "text"; break;
                case 0x114: field = "name"; break;
                case 0x146: field = "info"; break;
                default: return NULL;
            }
            if (slot >= 18) return NULL;
            snprintf(key, sizeof key, "%s.%c%03d.%s%u", game, map_prefix, mission, field, slot);
        }
    }
    return port_translation(key);
}
