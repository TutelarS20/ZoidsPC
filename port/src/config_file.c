/* Host-only INI and data folder handling shared by the game and launcher. */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL.h>

#include "config_file.h"
#include "port_game.h"

static const char default_ini[] =
    "; Zoids: Battle Legends PC port options. Read at startup; the command line overrides them.\n"
    "\n"
    "[files]\n"
    "; the game data made by zoids_extract, and where the memory cards are saved. Relative paths\n"
    "; start at the executable's folder. Empty: data-pc, or data-vs3 with --game vs3, found next to the\n"
    "; exe or up to two folders above it, and the cards in a 'save' ('save-vs3' for VS III) folder\n"
    "; beside it.\n"
    "data_dir =\n"
    "; optional Vs. I stage content folder (default: data-vs1 beside the game data)\n"
    "vs1_data_dir =\n"
    "save_dir =\n"
    "; empty = mods next to the executable. Toggle individual folders in [mods].\n"
    "mods_dir =\n"
    "\n"
    "[video]\n"
    "; resolution of the 3D world and the interface: times the GameCube's 640x480 (1 = original,\n"
    "; 2 = 960 lines, up to 8, decimals allowed), or lines like 1080p / 1440p / 2160p,\n"
    "; or auto = the monitor's height (pixel for pixel in fullscreen)\n"
    "render_scale = 2\n"
    "\n"
    "; picture shape: 4:3 (original), 16:9, 16:10, 21:9, any W:H, or auto (the monitor's shape).\n"
    "; Wider than 4:3 shows more of the battle at the sides; menus adapted to wide pictures\n"
    "; spread their panels to the edges, the rest stays 4:3 in the middle.\n"
    "aspect = auto\n"
    "\n"
    "; rain: 0 = vanilla, 1 = replaced, 2 = off\n"
    "rain_mode = 1\n"
    "\n"
    "; start in fullscreen (F11 or Alt+Enter toggles it while playing)\n"
    "fullscreen = 0\n"
    "\n"
    "; window size at startup; 0 = 720 lines high in the chosen shape\n"
    "window_width = 0\n"
    "window_height = 0\n"
    "\n"
    "; smooth motion above 60 Hz (120, 144 Hz...): the game still runs 60 frames a second and the\n"
    "; pictures in between are blended from the last two (about one frame of extra delay)\n"
    "; renderer = sdlgpu or vulkan (restart required)\n"
    "renderer = vulkan\n"
    "vk_validation = 0\n"
    "; FSR 3.1 Frame Generation 2x, can be toggled in game on Vulkan\n"
    "fsr_frame_generation = 0\n"
    "upscaler = off\n"
    "; temporal reconstruction quality: custom (render_scale), native, quality, balanced,\n"
    "; performance, or ultra; DLSS SR is NVIDIA-only; ignored while upscaler = off\n"
    "upscale_preset = custom\n"
    "; FSR 3.1 RCAS sharpening after reconstruction, 0.0 (off) to 1.0; other upscalers ignore it\n"
    "fsr_sharpness = 0.3\n"
    "; anisotropic filtering for linear-filtered mipmapped or wrapping textures: 1 (off), 2, 4, 8, 16\n"
    "anisotropy = 1\n"
    "; Vulkan diagnostic: show only the frame clear instead of replaying geometry\n"
    "vk_clear_only = 0\n"
    "frame_interpolation = 0\n"
    "; GPU GX transform/lighting; gpu_tl = 0 uses the CPU fallback (restart not required)\n"
    "gpu_tl = 1\n"
    "; enable the fullscreen post-processing pass (required for future effects)\n"
    "post_fx = 1\n"
    "; dual-Kawase bloom on bright areas of the scene (0 = off)\n"
    "bloom = 1\n"
    "; independent soft halo around emissive Zoid details: off, low, medium, high\n"
    "emissive_glow = medium\n"
    "; light glare: off, low, high, solar_anime (golden sun rays)\n"
    "light_glare = solar_anime\n"
    "; advanced glare tuning (INI only): streaks 2-8, rotation in degrees, intensity 0-2\n"
    ";glare_streaks = 4\n"
    ";glare_rotation = 15\n"
    ";glare_intensity = 1\n"
    "; screen-space sun shafts through clouds and terrain (0 = off)\n"
    "fog_godrays = 1\n"
    "; Planet Zi skies and moons in supported outdoor scenes\n"
    "zi_sky = 1\n"
    "; replace GX world fog with analytic height fog in the post pass\n"
    "volumetric_fog = 1\n"
    "; temporal fog uses picture-rate history; 12 steps falls back to 24 when disabled\n"
    "volfog_temporal = 1\n"
    "; 2 = half, 4 = quarter resolution fog\n"
    "volfog_resolution = 4\n"
    "volfog_steps = 12\n"
    "gtao = 1\n"
    "; 0 = off, 1 = spatial, 2 = temporal indirect lighting\n"
    "ssgi = 0\n"
    "volumetric_lights = 0\n"
    "env_cubemap = 1\n"
    "env_cubemap_size = 128\n"
    "; start VS III on the 3D sunset main menu (0 = original title menu)\n"
    "menu_scene = 1\n"
    "; use the vector battle HUD (0 = existing ImGui HUD)\n"
    "hud_vector = 1\n"
    "; interface colors: default or battle_legends\n"
    "hud_palette = default\n"
    "; interface language: auto, ja, en, es\n"
    "ui_language = auto\n"
    "; cascade reach (world units) and split blend (0 = uniform, 1 = logarithmic)\n"
    "csm_distance = 1500\n"
    "csm_lambda = 0.9\n"
    "; cache far CSM tiles across game frames (0 = redraw all four)\n"
    "csm_stagger = 1\n"
    "\n"
    "; wait for the display's refresh (no tearing); 0 = as fast as max_fps\n"
    "vsync = 1\n"
    "\n"
    "; pictures per second without vsync; 0 = the display's refresh rate\n"
    "max_fps = 0\n"
    "\n"
    "; end THP logo, intro, and attract movies immediately\n"
    "skip_movies = 0\n"
    "prepare_paint = 1\n"
    "\n"
    "; replacement textures (HD portraits...): PNGs named like Dolphin's dumps (tex1_...)\n"
    "; under this folder, relative to the executable's folder. 0 below = use the game's own textures\n"
    "hd_textures = 1\n"
    "texture_pack = textures\n"
    "\n"
    "[audio]\n"
    "; keep the game's audio running but silence the final output\n"
    "mute = 0\n"
    "; Battle Legends pilot voices: en (original) or jp (needs voice-jp data)\n"
    "voice_lang = en\n"
    "\n"
    "[launcher]\n"
    "; saved automatically when DolphinTool is found for disc conversion\n"
    "dolphin_tool =\n"
    "\n"
    "[controls]\n"
    "; the bindings of the OPTION screen's CONTROLS section, and the button icons' style:\n"
    "; auto (the controller in use), xbox, playstation, switch, gamecube, keyboard\n"
    "icons = auto\n"
    "\n"
    "; the gamepad buttons, in SDL's names (a = bottom, b = right, x = left, y = top),\n"
    "; lefttrigger / righttrigger for the analog triggers, or none\n"
    "pad_a = a\n"
    "pad_b = b\n"
    "pad_x = x\n"
    "pad_y = y\n"
    "pad_z = rightshoulder\n"
    "pad_l = lefttrigger\n"
    "pad_r = righttrigger\n"
    "pad_start = start\n"
    "\n"
    "; the keyboard keys, in SDL's names (physical positions, like space or left shift), or none\n"
    "key_a = space\n"
    "key_b = left shift\n"
    "key_x = r\n"
    "key_y = t\n"
    "key_z = f\n"
    "key_l = q\n"
    "key_r = e\n"
    "key_start = return\n"
    "\n"
    "[mods]\n"
    "; set to 1 to allow memory card saves while gameplay-changing mods are active\n"
    "allow_saves = 0\n";

typedef struct { const char *begin, *end; } Span;
typedef struct { Span text, header, key, value, invalid; } IniLine;

static Span trim(Span s)
{
    while (s.begin < s.end && isspace((unsigned char)*s.begin))
        s.begin++;
    while (s.begin < s.end && isspace((unsigned char)s.end[-1]))
        s.end--;
    return s;
}

static int matches(Span s, const char *text)
{
    return s.begin && strlen(text) == (size_t)(s.end - s.begin) &&
           !SDL_strncasecmp(s.begin, text, (size_t)(s.end - s.begin));
}

static IniLine next_line(const char *p, const char *end)
{
    const char *nl = memchr(p, '\n', (size_t)(end - p));
    IniLine line = {.text = {p, nl ? nl + 1 : end}};
    Span s = trim(line.text);
    if (s.end - s.begin >= 3 && !memcmp(s.begin, "\xef\xbb\xbf", 3))
        s = trim((Span){s.begin + 3, s.end});
    if (s.begin == s.end || *s.begin == ';' || *s.begin == '#')
        return line;
    if (*s.begin == '[') {
        const char *close = memchr(s.begin, ']', (size_t)(s.end - s.begin));
        line.header = (Span){s.begin, close ? close + 1 : s.end};
        return line;
    }
    const char *eq = s.begin;
    while (eq < s.end && *eq != '=' && *eq != ';' && *eq != '#')
        eq++;
    if (eq == s.end || *eq != '=') {
        line.invalid = trim((Span){s.begin, eq});
        return line;
    }
    line.key = trim((Span){s.begin, eq});
    const char *value_end = eq + 1;
    /* A stored Dolphin path can contain literal INI comment characters. */
    if (matches(line.key, "dolphin_tool"))
        value_end = s.end;
    else
        while (value_end < s.end && *value_end != ';' && *value_end != '#')
            value_end++;
    line.value = trim((Span){eq + 1, value_end});
    if (line.value.begin == line.value.end)
        line.value = (Span){eq + 1, eq + 1}; /* leave any spaces before the comment intact */
    return line;
}

static void read_keys(const char *ini, size_t size, const char *section, PortIniReadKey read_key,
                      void *user, PortConfigLog log)
{
    int active = !section;
    for (const char *p = ini, *end = ini + size; p < end;) {
        IniLine line = next_line(p, end);
        p = line.text.end;
        if (line.header.begin)
            active = section ? matches(line.header, section) : !matches(line.header, "[mods]");
        if (active && line.key.begin) {
            char *key = SDL_strndup(line.key.begin, (size_t)(line.key.end - line.key.begin));
            char *value = SDL_strndup(line.value.begin, (size_t)(line.value.end - line.value.begin));
            if (key && value)
                read_key(key, value, user);
            SDL_free(value);
            SDL_free(key);
        } else if (active && log && line.invalid.begin) {
            log("config: ignoring '%.*s'\n", (int)(line.invalid.end - line.invalid.begin), line.invalid.begin);
        }
    }
}

static int missing_file(const char *path)
{
    return !SDL_GetPathInfo(path, NULL);
}

void port_ini_load(const char *path, PortIniReadKey read_key, void *user, PortConfigLog log)
{
    size_t size;
    char *ini = SDL_LoadFile(path, &size);
    if (ini) {
        read_keys(ini, size, NULL, read_key, user, log);
        SDL_free(ini);
        log("config: read %s\n", path);
    } else if (missing_file(path) && SDL_SaveFile(path, default_ini, sizeof default_ini - 1)) {
        log("config: wrote the defaults to %s\n", path);
    } else {
        log("config: cannot read %s\n", path);
    }
}

void port_ini_defaults(const char *section, PortIniReadKey read_key, void *user)
{
    read_keys(default_ini, sizeof default_ini - 1, section, read_key, user, NULL);
}

void port_ini_load_section(const char *path, const char *section, PortIniReadKey read_key, void *user)
{
    size_t size;
    char *ini = SDL_LoadFile(path, &size);
    if (ini)
        read_keys(ini, size, section, read_key, user, NULL);
    SDL_free(ini);
}

int port_ini_visit(const char *path, PortIniVisitKey visit, void *user)
{
    size_t size;
    char *ini = SDL_LoadFile(path, &size), *section = NULL;
    if (!ini)
        return 0;
    int ok = 1;
    for (const char *p = ini, *end = ini + size; ok && p < end;) {
        IniLine line = next_line(p, end);
        p = line.text.end;
        if (line.header.begin) {
            SDL_free(section);
            Span name = line.header;
            if (name.end[-1] == ']')
                name = trim((Span){name.begin + 1, name.end - 1});
            else
                name.end = name.begin;
            section = SDL_strndup(name.begin, (size_t)(name.end - name.begin));
            ok = section != NULL;
        } else if (line.key.begin) {
            char *key = SDL_strndup(line.key.begin, (size_t)(line.key.end - line.key.begin));
            char *value = SDL_strndup(line.value.begin, (size_t)(line.value.end - line.value.begin));
            ok = key && value;
            if (ok)
                visit(section ? section : "", key, value, user);
            SDL_free(key);
            SDL_free(value);
        }
    }
    SDL_free(section);
    SDL_free(ini);
    return ok;
}

char *port_ini_section_text(const char *path, const char *section)
{
    size_t size, used = 0;
    char *ini = SDL_LoadFile(path, &size);
    if (!ini)
        return NULL;
    int active = 0;
    /* Compact in place; this also handles multiple instances of a section. */
    for (const char *p = ini, *end = ini + size; p < end;) {
        IniLine line = next_line(p, end);
        p = line.text.end;
        if (line.header.begin)
            active = matches(line.header, section);
        if (active) {
            size_t length = (size_t)(p - line.text.begin);
            memmove(ini + used, line.text.begin, length);
            used += length;
        }
    }
    if (used) {
        ini[used] = 0;
        return ini;
    }
    SDL_free(ini);
    return NULL;
}

static const PortIniEntry *find_entry(Span key, const PortIniGroup *groups, size_t count, size_t *idx)
{
    *idx = 0;
    for (size_t g = 0; g < count; g++)
        for (size_t i = 0; i < groups[g].count; i++, (*idx)++)
            if (matches(key, groups[g].entries[i].key))
                return &groups[g].entries[i];
    return NULL;
}

static int write_text(SDL_IOStream *out, const char *text)
{
    size_t size = strlen(text);
    return SDL_WriteIO(out, text, size) == size;
}

static int insert_keys(SDL_IOStream *out, const PortIniGroup *groups, size_t count,
                       const unsigned char *found, const char **insert, const char *pos,
                       const char *ini, const char *eol)
{
    size_t idx = 0;
    int needs_eol = pos && pos > ini && pos[-1] != '\n';
    for (size_t g = 0; g < count; g++) {
        int header = !pos && groups[g].header;
        for (size_t i = 0; i < groups[g].count; i++, idx++) {
            if (found[idx] || insert[g] != pos)
                continue;
            if (needs_eol && !write_text(out, eol))
                return 0;
            needs_eol = 0;
            if (header && (!write_text(out, eol) || !write_text(out, groups[g].header) || !write_text(out, eol)))
                return 0;
            header = 0;
            const PortIniEntry *entry = &groups[g].entries[i];
            if (!write_text(out, entry->key) || !write_text(out, " = ") ||
                !write_text(out, entry->value) || !write_text(out, eol))
                return 0;
        }
    }
    return 1;
}

/* The game traditionally reads keys regardless of their section. Keep updating existing
   matches (including duplicates), except in [mods], which this writer treats as opaque.
   Insert missing keys at the end of their own section, not whatever happens to be last. */
int port_ini_save(const char *path, const PortIniGroup *groups, size_t count, PortConfigLog log)
{
    size_t size, entries = 0;
    char *loaded = SDL_LoadFile(path, &size), *temp = NULL;
    int ok = 0;
    const char *ini = loaded ? loaded : default_ini;
    if (!loaded)
        size = sizeof default_ini - 1;
    const char *end = ini + size;
    for (size_t g = 0; g < count; g++)
        entries += groups[g].count;
    const char **insert = SDL_calloc(count, sizeof *insert);
    unsigned char *found = SDL_calloc(entries, 1);
    if ((!loaded && !missing_file(path)) || !insert || !found)
        goto done;

    Span section = {0};
    const char *eol = "\n";
    const char *first_nl = memchr(ini, '\n', size);
    if (first_nl && first_nl > ini && first_nl[-1] == '\r')
        eol = "\r\n";
    for (const char *p = ini;;) {
        IniLine line = p < end ? next_line(p, end) : (IniLine){0};
        if (line.header.begin || p == end) {
            for (size_t g = 0; g < count; g++)
                if (groups[g].header ? matches(section, groups[g].header) : !section.begin)
                    insert[g] = p;
            section = line.header;
        }
        if (p == end)
            break;
        size_t idx;
        if (!matches(section, "[mods]") && find_entry(line.key, groups, count, &idx))
            found[idx] = 1;
        p = line.text.end;
    }

    if (SDL_asprintf(&temp, "%s.%llu.tmp", path, (unsigned long long)SDL_GetPerformanceCounter()) < 0)
        goto done;
    SDL_IOStream *out = SDL_IOFromFile(temp, "wb");
    if (!out)
        goto done;
    section = (Span){0};
    ok = 1;
    for (const char *p = ini; ok;) {
        ok = insert_keys(out, groups, count, found, insert, p, ini, eol);
        if (!ok || p == end)
            break;
        IniLine line = next_line(p, end);
        if (line.header.begin)
            section = line.header;
        size_t idx, length = (size_t)(line.text.end - p);
        const PortIniEntry *entry = matches(section, "[mods]") ? NULL : find_entry(line.key, groups, count, &idx);
        if (entry) {
            const size_t prefix = (size_t)(line.value.begin - p);
            const size_t suffix = (size_t)(line.text.end - line.value.end);
            ok = SDL_WriteIO(out, p, prefix) == prefix &&
                 (line.value.begin[-1] != '=' || !*entry->value || write_text(out, " ")) &&
                 write_text(out, entry->value) &&
                 SDL_WriteIO(out, line.value.end, suffix) == suffix;
        } else {
            ok = SDL_WriteIO(out, p, length) == length;
        }
        p = line.text.end;
    }
    if (ok) {
        /* Ensure a separator before a missing section even if the source has no final newline. */
        ok = insert_keys(out, groups, count, found, insert, NULL, ini, eol);
    }
    if (!SDL_CloseIO(out))
        ok = 0;
    if (ok)
        ok = SDL_RenamePath(temp, path);
    if (!ok)
        SDL_RemovePath(temp);
done:
    log(ok ? "config: saved %s\n" : "config: cannot write %s\n", path);
    SDL_free(temp);
    SDL_free(found);
    SDL_free(insert);
    SDL_free(loaded);
    return ok;
}

int port_ini_save_section(const char *path, const char *section_name, const PortIniEntry *entries,
                          size_t count, PortConfigLog log)
{
    size_t size;
    char *loaded = SDL_LoadFile(path, &size), *temp = NULL;
    int ok = 0;
    const char *ini = loaded ? loaded : default_ini;
    if (!loaded)
        size = sizeof default_ini - 1;
    const char *end = ini + size;
    unsigned char *found = count ? SDL_calloc(count, 1) : NULL;
    if ((!loaded && !missing_file(path)) || (count && !found) || !section_name || !*section_name)
        goto done;

    const char *insert = NULL;
    Span section = {0};
    const char *eol = "\n";
    const char *first_nl = memchr(ini, '\n', size);
    if (first_nl && first_nl > ini && first_nl[-1] == '\r')
        eol = "\r\n";

    PortIniGroup group = {entries, count, section_name};
    for (const char *p = ini;;) {
        IniLine line = p < end ? next_line(p, end) : (IniLine){0};
        if (line.header.begin || p == end) {
            if (matches(section, section_name))
                insert = p;
            section = line.header;
        }
        if (p == end)
            break;
        size_t idx;
        if (matches(section, section_name) && find_entry(line.key, &group, 1, &idx))
            found[idx] = 1;
        p = line.text.end;
    }

    if (SDL_asprintf(&temp, "%s.%llu.tmp", path, (unsigned long long)SDL_GetPerformanceCounter()) < 0)
        goto done;
    SDL_IOStream *out = SDL_IOFromFile(temp, "wb");
    if (!out)
        goto done;

    section = (Span){0};
    ok = 1;
    for (const char *p = ini; ok;) {
        if (insert == p)
            ok = insert_keys(out, &group, 1, found, &insert, p, ini, eol);
        if (!ok || p == end)
            break;
        IniLine line = next_line(p, end);
        if (line.header.begin)
            section = line.header;
        size_t idx, length = (size_t)(line.text.end - p);
        const PortIniEntry *entry = matches(section, section_name) ? find_entry(line.key, &group, 1, &idx) : NULL;
        if (entry) {
            const size_t prefix = (size_t)(line.value.begin - p);
            const size_t suffix = (size_t)(line.text.end - line.value.end);
            ok = SDL_WriteIO(out, p, prefix) == prefix &&
                 (line.value.begin[-1] != '=' || !*entry->value || write_text(out, " ")) &&
                 write_text(out, entry->value) &&
                 SDL_WriteIO(out, line.value.end, suffix) == suffix;
        } else {
            ok = SDL_WriteIO(out, p, length) == length;
        }
        p = line.text.end;
    }
    if (ok && !insert)
        ok = insert_keys(out, &group, 1, found, &insert, NULL, ini, eol);
    if (!SDL_CloseIO(out))
        ok = 0;
    if (ok)
        ok = SDL_RenamePath(temp, path);
    if (!ok)
        SDL_RemovePath(temp);
done:
    if (log)
        log(ok ? "config: saved %s\n" : "config: cannot write %s\n", path);
    SDL_free(temp);
    SDL_free(found);
    SDL_free(loaded);
    return ok;
}

/* "16:9", "1.777", "auto" (0 = the monitor's) */
int port_config_parse_aspect(const char *s, float *out)
{
    float a, b;
    char *end;
    if (!SDL_strcasecmp(s, "auto")) {
        *out = 0;
        return 1;
    }
    a = strtof(s, &end);
    if (end == s || a <= 0)
        return 0;
    if (*end == ':' || *end == '/' || *end == 'x') {
        b = strtof(end + 1, NULL);
        if (b <= 0)
            return 0;
        a /= b;
    }
    if (a < 1.0f || a > 4.0f) /* narrower than 4:3 is clamped later */
        return 0;
    *out = a;
    return 1;
}

/* "2", "2.25", "1080p" (lines: 1080 / 480), "auto" (0 = the monitor's height) */
int port_config_parse_scale(const char *v, float *out)
{
    char *end;
    if (!SDL_strcasecmp(v, "auto")) {
        *out = 0;
        return 1;
    }
    float scale = strtof(v, &end);
    if (*end == 'p' || *end == 'P')
        scale /= 480.0f;
    if (end == v || !(scale >= 1 && scale <= 8))
        return 0;
    *out = scale;
    return 1;
}

int port_config_is_absolute(const char *p)
{
    return p[0] == '/' || p[0] == '\\' || (p[0] && p[1] == ':');
}

int port_config_is_dir(const char *p)
{
    SDL_PathInfo info;
    return SDL_GetPathInfo(p, &info) && info.type == SDL_PATHTYPE_DIRECTORY;
}

/* VS III's n_Zoid.dat is longer (300 records of 0x7FC bytes vs. BL's 151). Missing file: BL. */
int port_config_detect_game(const char *data)
{
    char path[1100];
    snprintf(path, sizeof path, "%s/etc/n_Zoid.dat", data);
    FILE *f = fopen(path, "rb");
    if (!f)
        return PORT_GAME_BL;
    fseek(f, 0, SEEK_END);
    long len = ftell(f);
    fclose(f);
    return len >= (long)(300 * 0x7FC) ? PORT_GAME_VS3 : PORT_GAME_BL;
}

void port_config_resolve_data(char *data, size_t size, const char *base, const char *configured, int *game)
{
    if (*configured) {
        snprintf(data, size, "%s%s", port_config_is_absolute(configured) ? "" : base, configured);
        if (*game < 0)
            *game = port_config_detect_game(data);
        return;
    }

    /* Look for extracted data (with its menu folder). Without --game, try VS III first. */
    static const struct { const char *dir; int game; } tries[] = {
        {"data-vs3", PORT_GAME_VS3},       {"../data-vs3", PORT_GAME_VS3},    {"../../data-vs3", PORT_GAME_VS3},
        {"data-pc", PORT_GAME_BL},         {"../data-pc", PORT_GAME_BL},      {"../../data-pc", PORT_GAME_BL},
        {"disc/files", PORT_GAME_BL},      {"../disc/files", PORT_GAME_BL},
    };
    for (size_t i = 0; i < sizeof tries / sizeof tries[0]; i++) {
        char menu[1100];
        if (*game >= 0 && tries[i].game != *game)
            continue;
        snprintf(data, size, "%s%s", base, tries[i].dir);
        snprintf(menu, sizeof menu, "%s/menu", data);
        if (port_config_is_dir(menu)) {
            if (*game < 0)
                *game = tries[i].game;
            return;
        }
    }
    snprintf(data, size, "%s%s", base, *game == PORT_GAME_VS3 ? "data-vs3" : "data-pc");
    if (*game < 0)
        *game = PORT_GAME_BL;
}

/* Read-only files extracted by the activity before SDL_main. */
const char *port_resource_base(void)
{
#ifdef __ANDROID__
    return getenv("ZOIDS_RESOURCE_BASE");
#else
    return SDL_GetBasePath();
#endif
}
