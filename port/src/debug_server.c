/* A local TCP debug server, so tests can drive the running game without restarting it.
   Started with --debug-port N or ZOIDS_DEBUG_PORT (port/src/pc_main.c), bound to 127.0.0.1
   only, one client at a time. The protocol (one ASCII command line in, one `ok` / `err` line
   out) is in tools/port/README.md.

   Also holds the named debug ints (port_dbg_int / port_dbg_set_int): 32 slots the game and
   the interface read every frame, written here by the `set` command and by port_dbg_parse
   (--dbg / ZOIDS_DBG, port/src/pc_main.c). */
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL.h>

#include "socket_host.h"
#ifdef _WIN32
#include <windows.h>
#endif

#include "port.h"
#include "port_debug.h"
#include "paint.h"
#include "lens.h"
#include "port_game_cmd.h"
#include "port_debug_menu_bridge.h"

/* ---- named debug ints ------------------------------------------------------------------- */
#define DBG_SLOTS 32
#define DBG_NAME_LEN 31
typedef struct {
    char name[DBG_NAME_LEN + 1];
    int value;
} DbgInt;

static DbgInt dbg[DBG_SLOTS];
static SDL_Mutex *dbg_lock;

static SDL_Mutex *dbg_mutex(void)
{
    SDL_Mutex *m = (SDL_Mutex *)SDL_GetAtomicPointer((void **)&dbg_lock);
    if (m)
        return m;
    m = SDL_CreateMutex();
    if (!m)
        return NULL;
    if (!SDL_CompareAndSwapAtomicPointer((void **)&dbg_lock, NULL, m)) {
        SDL_DestroyMutex(m);
        m = (SDL_Mutex *)SDL_GetAtomicPointer((void **)&dbg_lock);
    }
    return m;
}

int port_dbg_int(const char *name)
{
    if (!name)
        return 0;
    int value = 0;
    SDL_Mutex *m = dbg_mutex();
    if (m)
        SDL_LockMutex(m);
    for (int i = 0; i < DBG_SLOTS; i++)
        if (dbg[i].name[0] && !strcmp(dbg[i].name, name)) {
            value = dbg[i].value;
            break;
        }
    if (m)
        SDL_UnlockMutex(m);
    return value;
}

void port_dbg_set_int(const char *name, int value)
{
    if (!name)
        return;
    SDL_Mutex *m = dbg_mutex();
    if (m)
        SDL_LockMutex(m);
    int slot = -1;
    for (int i = 0; i < DBG_SLOTS; i++)
        if (dbg[i].name[0] && !strcmp(dbg[i].name, name)) {
            slot = i;
            break;
        }
    if (slot < 0)
        for (int i = 0; i < DBG_SLOTS; i++)
            if (!dbg[i].name[0]) {
                slot = i;
                break;
            }
    if (slot >= 0) {
        snprintf(dbg[slot].name, sizeof dbg[slot].name, "%s", name);
        dbg[slot].value = value;
    }
    if (m)
        SDL_UnlockMutex(m);
}

/* "name=value,name=value" (value optional, default 1); malformed parts are ignored */
void port_dbg_parse(const char *list)
{
    if (!list)
        return;
    while (*list) {
        char name[DBG_NAME_LEN + 1];
        size_t n = 0;
        while (*list == ' ' || *list == '\t' || *list == ',')
            list++;
        while (*list && *list != '=' && *list != ',' && *list != ' ' && *list != '\t') {
            if (n < DBG_NAME_LEN)
                name[n++] = *list;
            list++;
        }
        if (n > 0) {
            name[n] = 0;
            if (*list == '=') {
                char *end;
                int value = (int)strtol((char *)list + 1, &end, 0);
                if (end != (char *)list + 1) { /* no number after '=': malformed */
                    port_dbg_set_int(name, value);
                    list = end;
                }
            } else {
                port_dbg_set_int(name, 1);
            }
        }
        while (*list && *list != ',')
            list++;
        if (*list == ',')
            list++;
    }
}

/* ---- the server ------------------------------------------------------------------------- */
/* the held input, as set by hold / stick and cleared by release */
static unsigned short held_buttons;
static int held_stick;
static signed char held_x, held_y;

static int send_all(SOCKET s, const char *buf, size_t n)
{
    while (n > 0) {
#ifdef _WIN32
        int r = send(s, buf, (int)n, 0);
#else
        int r = send(s, buf, n, MSG_NOSIGNAL);
        if (r < 0 && errno == EINTR) continue;
#endif
        if (r <= 0)
            return 0;
        buf += r;
        n -= (size_t)r;
    }
    return 1;
}

#define REPLY_MAX 8192
static void reply(SOCKET s, const char *fmt, ...)
{
    char buf[REPLY_MAX];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    if (n < 0)
        return;
    if (n >= (int)sizeof buf)
        n = (int)sizeof buf - 1;
    send_all(s, buf, (size_t)n);
}

/* read one line ending in '\n' (a '\r' right before it is dropped); 0 when the client left */
static int recv_line(SOCKET s, char *line, size_t cap)
{
    size_t n = 0;
    char c;
    for (;;) {
        int r = recv(s, &c, 1, 0);
        if (r <= 0)
            return 0;
        if (c == '\n') {
            if (n > 0 && line[n - 1] == '\r')
                n--;
            line[n] = 0;
            return 1;
        }
        if (n + 1 < cap)
            line[n++] = c;
    }
}

/* "A+B+START" -> the OR of the button bits (port_input_button_bits) */
static unsigned short parse_buttons(const char *s, size_t n)
{
    unsigned short bits = 0;
    size_t i = 0;
    while (i < n) {
        size_t start = i;
        while (i < n && s[i] != '+')
            i++;
        if (i > start)
            bits |= port_input_button_bits(s + start, i - start);
        if (i < n)
            i++;
    }
    return bits;
}

static void cmd_press(SOCKET s, char *arg)
{
    char *end = arg;
    while (*end && *end != ' ' && *end != '\t')
        end++;
    unsigned short bits = parse_buttons(arg, (size_t)(end - arg));
    int frames = 4;
    while (*end == ' ' || *end == '\t')
        end++;
    if (*end)
        frames = (int)strtol(end, NULL, 10);
    port_input_debug_press(bits, frames);
    reply(s, "ok\n");
}

static void cmd_hold(SOCKET s, char *arg)
{
    held_buttons = parse_buttons(arg, strlen(arg));
    port_input_debug_hold(held_buttons, held_stick, held_x, held_y);
    reply(s, "ok\n");
}

static void cmd_release(SOCKET s)
{
    held_buttons = 0;
    held_stick = 0;
    held_x = held_y = 0;
    port_input_debug_hold(0, 0, 0, 0);
    port_input_debug_cstick(0, 0, 0);
    reply(s, "ok\n");
}

static void cmd_stick(SOCKET s, char *arg)
{
    char *end;
    long x = strtol(arg, &end, 10);
    long y = strtol(end, NULL, 10);
    held_stick = 1;
    held_x = (signed char)(x < -128 ? -128 : x > 127 ? 127 : x);
    held_y = (signed char)(y < -128 ? -128 : y > 127 ? 127 : y);
    port_input_debug_hold(held_buttons, held_stick, held_x, held_y);
    reply(s, "ok\n");
}

static void cmd_set(SOCKET s, char *arg)
{
    char *end = arg;
    while (*end && *end != ' ' && *end != '\t')
        end++;
    if (*end)
        *end++ = 0;
    while (*end == ' ' || *end == '\t')
        end++;
    port_dbg_set_int(arg, (int)strtol(end, NULL, 0));
    reply(s, "ok\n");
}

static void cmd_dlss_model(SOCKET s, const char *arg)
{
    if (!port_config_dlss_enabled()) {
        reply(s, "err DLSS SR inactive\n");
        return;
    }
    for (int i = 0; i < PORT_DLSS_COUNT; ++i) {
        if (!SDL_strcasecmp(arg, port_config_dlss_model_name(i))) {
            port_config_set_dlss_model(i);
            reply(s, "ok %s\n", port_config_dlss_model_name(i));
            return;
        }
    }
    reply(s, "err dlss_model <auto|j|k|l|m>\n");
}

static void cmd_glare(SOCKET s, char *arg)
{
    int level;
    char extra;
    if (sscanf(arg, "%d %c", &level, &extra) != 1 ||
        level < PORT_LIGHT_GLARE_OFF || level > PORT_LIGHT_GLARE_SOLAR_ANIME) {
        reply(s, "err glare <0|1|2|3>\n");
        return;
    }
    port_config_debug_set_light_glare(level);
    reply(s, "ok\n");
}

static void cmd_get(SOCKET s, char *arg)
{
    reply(s, "ok %d\n", port_dbg_int(arg));
}

static void cmd_bgm(SOCKET s, char *arg)
{
    int track;
    char extra;
    if (sscanf(arg, "%d %c", &track, &extra) != 1 || track < -1) {
        reply(s, "err bgm <-1|N>\n");
        return;
    }
    PortGameCmd cmd = {0};
    cmd.kind = PORT_GAME_CMD_BGM_PLAY;
    cmd.i0 = track;
    if (!port_game_cmd_push(&cmd)) {
        reply(s, "err command queue full\n");
        return;
    }
    reply(s, "ok\n");
}

static void cmd_state(SOCKET s)
{
    char buf[65536];
    int prefix = snprintf(buf, sizeof buf, "ok {\"reads\":%ld,\"ui\":", port_input_reads());
    int n = port_ui_debug_state(buf + prefix, sizeof buf - prefix - 2);
    if (n < 0) {
        reply(s, "err state too large\n");
        return;
    }
    if (!n) {
        memcpy(buf + prefix, "null", 4);
        n = 4;
    }
    memcpy(buf + prefix + n, "}\n", 2);
    send_all(s, buf, prefix + n + 2);
}

#ifdef _WIN32
/* the game window's client area as an uncompressed 24-bit bottom-up BMP */
static int save_bmp(HDC dc, HBITMAP bmp, int w, int h, const char *path)
{
    int stride = (w * 3 + 3) & ~3;
    size_t data_size = (size_t)stride * (size_t)h;
    unsigned char *bits = malloc(data_size);
    if (!bits)
        return 0;
    BITMAPINFOHEADER bih;
    memset(&bih, 0, sizeof bih);
    bih.biSize = sizeof bih;
    bih.biWidth = w;
    bih.biHeight = h; /* positive: bottom-up */
    bih.biPlanes = 1;
    bih.biBitCount = 24;
    bih.biCompression = BI_RGB;
    bih.biSizeImage = (DWORD)data_size;
    if (!GetDIBits(dc, bmp, 0, h, bits, (BITMAPINFO *)&bih, DIB_RGB_COLORS)) {
        free(bits);
        return 0;
    }
    FILE *f = fopen(path, "wb");
    if (!f) {
        free(bits);
        return 0;
    }
    BITMAPFILEHEADER bfh;
    memset(&bfh, 0, sizeof bfh);
    bfh.bfType = 0x4D42; /* "BM" */
    bfh.bfOffBits = (DWORD)(sizeof bfh + sizeof bih);
    bfh.bfSize = bfh.bfOffBits + (DWORD)data_size;
    int ok = fwrite(&bfh, sizeof bfh, 1, f) == 1 && fwrite(&bih, sizeof bih, 1, f) == 1 &&
             fwrite(bits, 1, data_size, f) == data_size;
    fclose(f);
    free(bits);
    return ok;
}

static int capture_window(HWND hwnd, const char *path, float scale, int *out_w, int *out_h)
{
    RECT rc;
    if (!GetClientRect(hwnd, &rc))
        return 0;
    int w = rc.right - rc.left, h = rc.bottom - rc.top;
    if (w <= 0 || h <= 0)
        return 0;
    int tw = (int)(w * scale + 0.5f), th = (int)(h * scale + 0.5f);
    if (tw < 1)
        tw = 1;
    if (th < 1)
        th = 1;

    HDC win = GetDC(hwnd);
    HDC src_dc = CreateCompatibleDC(win);
    HBITMAP src_bmp = CreateCompatibleBitmap(win, w, h);
    HGDIOBJ src_old = SelectObject(src_dc, src_bmp);
    PrintWindow(hwnd, src_dc, 3 /* PW_CLIENTONLY | PW_RENDERFULLCONTENT */);
    GdiFlush();

    HDC dst_dc;
    HBITMAP dst_bmp;
    HGDIOBJ dst_old;
    if (scale < 1.0f) {
        dst_dc = CreateCompatibleDC(win);
        dst_bmp = CreateCompatibleBitmap(win, tw, th);
        dst_old = SelectObject(dst_dc, dst_bmp);
        SetStretchBltMode(dst_dc, HALFTONE);
        SetBrushOrgEx(dst_dc, 0, 0, NULL);
        StretchBlt(dst_dc, 0, 0, tw, th, src_dc, 0, 0, w, h, SRCCOPY);
        GdiFlush();
    } else {
        dst_dc = src_dc;
        dst_bmp = src_bmp;
        dst_old = src_old;
    }

    int ok = save_bmp(dst_dc, dst_bmp, tw, th, path);

    if (scale < 1.0f) {
        SelectObject(dst_dc, dst_old);
        DeleteObject(dst_bmp);
        DeleteDC(dst_dc);
    }
    SelectObject(src_dc, src_old);
    DeleteObject(src_bmp);
    DeleteDC(src_dc);
    ReleaseDC(hwnd, win);
    if (ok) {
        *out_w = tw;
        *out_h = th;
    }
    return ok;
}

#endif

static void cmd_shot(SOCKET s, char *arg)
{
#ifdef _WIN32
    HWND hwnd = port_config_vk_hidden() ? NULL : (HWND)port_window_hwnd();
    if (!hwnd && !g_port.headless && !port_config_vk_hidden()) {
        reply(s, "err no window\n");
        return;
    }
#endif
    /* the path is the rest of the line, except an optional final token in (0,1] (the scale) */
    size_t len = strlen(arg);
    while (len > 0 && (arg[len - 1] == ' ' || arg[len - 1] == '\t'))
        arg[--len] = 0;
    float scale = 1.0f;
    char *last = NULL;
    for (char *q = arg; *q; q++)
        if (*q == ' ' || *q == '\t')
            last = q;
    if (last) {
        char *tok = last + 1;
        char *e;
        float f = strtof(tok, &e);
        if (e != tok && *e == 0 && f > 0.0f && f <= 1.0f) {
            scale = f;
            *last = 0;
            size_t plen = (size_t)(last - arg);
            while (plen > 0 && (arg[plen - 1] == ' ' || arg[plen - 1] == '\t'))
                arg[--plen] = 0;
        }
    }
    int w, h;
    if (getenv("ZOIDS_LABEL_TRACE")) port_gfx_trace_pictures();
#ifdef _WIN32
    int rc = hwnd ? capture_window(hwnd, arg, scale, &w, &h) : port_gfx_debug_shot(arg, scale, &w, &h);
#else
    int rc = port_gfx_debug_shot(arg, scale, &w, &h);
#endif
    if (rc <= 0) {
        reply(s, rc < 0 ? "err timeout\n" : "err shot failed\n");
        return;
    }
    reply(s, "ok %d %d\n", w, h);
}

/* Apply only on the game/recording thread, never on this server thread. */
static void cmd_paint(SOCKET s, const char *arg)
{
    char spec[2048], option[16] = "1", extra;
    int n = sscanf(arg, "%2047s %15s %c", spec, option, &extra);
    if (n < 1 || n > 2 || (strcmp(option, "0") && strcmp(option, "1"))) {
        reply(s, "err paint <model:preset[;metal=...;rough=...;wear=...]|p1=...,p2=...|off> [0|1]\n");
        return;
    }
    if (!port_paint_request(!strcmp(spec, "off") ? NULL : spec, option[0] == '1')) {
        reply(s, "err invalid paint request\n");
        return;
    }
    reply(s, "ok queued\n");
}

/* paintrule <owner> <model> <spec> | paintrule clear [<owner> <model>]
   owner: 0 = player 1, 1 = player 2, 2 = CPU. model is the archive (b02). */
static void cmd_paintrule(SOCKET s, const char *arg)
{
    while (*arg == ' ' || *arg == '\t') arg++;
    if (!strncmp(arg, "clear", 5) && (!arg[5] || arg[5] == ' ' || arg[5] == '\t')) {
        char model[32];
        int owner, n = sscanf(arg + 5, "%d %31s", &owner, model);
        if (n == 2) {
            if (!port_paint_rule_clear(owner, model)) {
                reply(s, "err invalid paintrule clear\n");
                return;
            }
        } else if (n == 0) {
            port_paint_rule_clear_all();
        } else {
            reply(s, "err paintrule clear [<owner> <model>]\n");
            return;
        }
        reply(s, "ok queued\n");
        return;
    }
    int owner;
    char token[600], rest[512];
    int n = sscanf(arg, "%d %599s %511s", &owner, token, rest);
    if (n < 2)
        goto usage;
    char model[32];
    char spec[512];
    char *colon = strchr(token, ':');
    if (colon) {
        *colon = 0;
        snprintf(model, sizeof model, "%s", token);
        snprintf(spec, sizeof spec, "%s", n >= 3 ? rest : colon + 1);
    } else {
        if (n < 3) goto usage;
        snprintf(model, sizeof model, "%s", token);
        snprintf(spec, sizeof spec, "%s", rest);
    }
    if (!port_paint_rule_set(owner, model, spec)) {
        reply(s, "err invalid paintrule request\n");
        return;
    }
    reply(s, "ok queued\n");
    return;
usage:
    reply(s, "err paintrule <owner 0|1|2> <model b02> <spec> | paintrule clear [<owner> <model>]\n");
}

/* lens <model> <y0> <y1> <t0> <t1> <xa> <xb> <xc> <xd> | lens clear <model> | lens save */
static void cmd_lens(SOCKET s, const char *arg)
{
    while (*arg == ' ' || *arg == '\t') arg++;
    if (!strncmp(arg, "clear", 5) && (!arg[5] || arg[5] == ' ' || arg[5] == '\t')) {
        char model[32];
        if (sscanf(arg + 5, "%31s", model) != 1) {
            reply(s, "err lens clear <model>\n");
            return;
        }
        port_lens_clear(model);
        reply(s, "ok cleared\n");
        return;
    }
    if (!strcmp(arg, "save")) {
        reply(s, port_lens_save() ? "ok saved\n" : "err could not save masks.ini\n");
        return;
    }
    char model[32];
    float v[8];
    if (sscanf(arg, "%31s %f %f %f %f %f %f %f %f", model, &v[0], &v[1], &v[2],
               &v[3], &v[4], &v[5], &v[6], &v[7]) != 9) {
        reply(s, "err lens <model> <y0> <y1> <t0> <t1> <xa> <xb> <xc> <xd> | lens clear <model> | lens save\n");
        return;
    }
    const float uv[2][4] = {{v[0], v[1], v[2], v[3]}, {v[4], v[5], v[6], v[7]}};
    reply(s, port_lens_set(model, uv) ? "ok\n" : "err invalid lens\n");
}

/* ---- env: battle weather / sky / lighting / fog, same knobs as the F3 menu ---- */
static const char *const env_presets[PORT_DBG_SKY_PRESET_COUNT] = {
    "auto", "clear", "sunset", "night", "desert", "volcano", "arctic", "zi", "overcast", "dusk"
};

typedef struct { const char *name; int kind; /* 0 int, 1 float */ } EnvVar;
static const EnvVar env_vars[] = {
    {"enabled", 0}, {"preset", 0}, {"custom_sun", 0}, {"sync_lighting", 0}, {"shadow_mode", 0},
    {"dynamic_weather", 0}, {"sun_elev", 1}, {"sun_azim", 1}, {"cloud_coverage", 1}, {"cloud_speed", 1},
    {"haze", 1}, {"star", 1}, {"fog_blend", 1}, {"light", 1}, {"weather_period", 1},
    {"rain", 1}, {"snow", 1}, {"vfog", 0}, {"fog_density", 1}, {"fog_falloff", 1},
    {"godrays", 0},
};
#define ENV_NVARS ((int)(sizeof env_vars / sizeof env_vars[0]))

static float env_get(const char *n)
{
    PortDbgSkyConfig c;
    port_dbg_menu_get_sky_config(&c);
    if (!strcmp(n, "enabled")) return (float)c.enabled;
    if (!strcmp(n, "preset")) return (float)c.preset;
    if (!strcmp(n, "custom_sun")) return (float)c.custom_sun;
    if (!strcmp(n, "sync_lighting")) return (float)c.sync_lighting;
    if (!strcmp(n, "shadow_mode")) return (float)c.shadow_mode;
    if (!strcmp(n, "dynamic_weather")) return (float)c.dynamic_weather;
    if (!strcmp(n, "sun_elev")) return c.sun_elev_deg;
    if (!strcmp(n, "sun_azim")) return c.sun_azim_deg;
    if (!strcmp(n, "cloud_coverage")) return c.cloud_coverage;
    if (!strcmp(n, "cloud_speed")) return c.cloud_speed;
    if (!strcmp(n, "haze")) return c.haze_strength;
    if (!strcmp(n, "star")) return c.star_strength;
    if (!strcmp(n, "fog_blend")) return c.fog_blend;
    if (!strcmp(n, "light")) return c.light_strength;
    if (!strcmp(n, "weather_period")) return c.weather_period;
    if (!strcmp(n, "rain")) return port_dbg_menu_get_rain_override();
    if (!strcmp(n, "snow")) return port_dbg_menu_get_snow_override();
    if (!strcmp(n, "vfog")) return (float)port_dbg_menu_get_volumetric_fog();
    if (!strcmp(n, "godrays")) return (float)port_config_fog_godrays();
    if (!strcmp(n, "fog_density")) return port_dbg_menu_get_fog_density();
    if (!strcmp(n, "fog_falloff")) return port_dbg_menu_get_fog_height_falloff();
    return 0.f;
}

static void env_set(const char *n, float v)
{
    PortDbgSkyConfig c;
    port_dbg_menu_get_sky_config(&c);
    int sky = 1;
    if (!strcmp(n, "enabled")) c.enabled = v != 0;
    else if (!strcmp(n, "preset")) c.preset = (int)v;
    else if (!strcmp(n, "custom_sun")) c.custom_sun = v != 0;
    else if (!strcmp(n, "sync_lighting")) c.sync_lighting = v != 0;
    else if (!strcmp(n, "shadow_mode")) c.shadow_mode = (int)v;
    else if (!strcmp(n, "dynamic_weather")) c.dynamic_weather = v != 0;
    else if (!strcmp(n, "sun_elev")) { c.sun_elev_deg = v; c.custom_sun = 1; }
    else if (!strcmp(n, "sun_azim")) { c.sun_azim_deg = v; c.custom_sun = 1; }
    else if (!strcmp(n, "cloud_coverage")) c.cloud_coverage = v;
    else if (!strcmp(n, "cloud_speed")) c.cloud_speed = v;
    else if (!strcmp(n, "haze")) c.haze_strength = v;
    else if (!strcmp(n, "star")) c.star_strength = v;
    else if (!strcmp(n, "fog_blend")) c.fog_blend = v;
    else if (!strcmp(n, "light")) c.light_strength = v;
    else if (!strcmp(n, "weather_period")) c.weather_period = v;
    else sky = 0;
    if (sky) {
        /* setting any sky knob implies the procedural sky is on */
        if (strcmp(n, "enabled")) c.enabled = 1;
        port_dbg_menu_set_sky_config(&c);
    }
    else if (!strcmp(n, "rain")) port_dbg_menu_set_rain_override(v);
    else if (!strcmp(n, "snow")) port_dbg_menu_set_snow_override(v);
    else if (!strcmp(n, "vfog")) port_dbg_menu_set_volumetric_fog(v != 0);
    else if (!strcmp(n, "godrays")) port_config_debug_set_fog_godrays(v != 0);
    else if (!strcmp(n, "fog_density")) port_dbg_menu_set_fog_density(v);
    else if (!strcmp(n, "fog_falloff")) port_dbg_menu_set_fog_height_falloff(v);
}

static int env_find(const char *n)
{
    for (int i = 0; i < ENV_NVARS; i++)
        if (!strcmp(env_vars[i].name, n)) return i;
    return -1;
}

static void env_reset(void)
{
    PortDbgSkyConfig c;
    port_dbg_menu_get_sky_config(&c);
    c.preset = PORT_DBG_SKY_AUTO; c.custom_sun = 0; c.sync_lighting = 1;
    c.sun_elev_deg = 28.f; c.sun_azim_deg = 135.f; c.cloud_coverage = -1.f; c.cloud_speed = 1.f;
    c.dynamic_weather = 0; c.weather_period = 120.f; c.haze_strength = .55f; c.star_strength = -1.f;
    c.fog_blend = .30f; c.light_strength = 1.f;
    port_dbg_menu_set_sky_config(&c);
    port_dbg_menu_set_rain_override(-1.f);
    port_dbg_menu_set_snow_override(-1.f);
    port_dbg_menu_set_fog_density(1.f);
}

/* env list | get <name> | set <name> <value> | preset <name|n> | reset | frame */
static void cmd_env(SOCKET s, char *arg)
{
    char sub[16] = "", name[32] = "", val[32] = "";
    int n = sscanf(arg, "%15s %31s %31s", sub, name, val);
    if (n < 1) goto usage;
    if (!strcmp(sub, "list")) {
        char buf[2048];
        int len = snprintf(buf, sizeof buf, "ok");
        for (int i = 0; i < ENV_NVARS && len < (int)sizeof buf - 64; i++)
            len += snprintf(buf + len, sizeof buf - len, " %s=%g", env_vars[i].name, env_get(env_vars[i].name));
        len += snprintf(buf + len, sizeof buf - len, " presets=");
        for (int i = 0; i < PORT_DBG_SKY_PRESET_COUNT; i++)
            len += snprintf(buf + len, sizeof buf - len, "%s%s", i ? "," : "", env_presets[i]);
        snprintf(buf + len, sizeof buf - len, "\n");
        reply(s, "%s", buf);
        return;
    }
    if (!strcmp(sub, "get") && n >= 2) {
        if (env_find(name) < 0) { reply(s, "err unknown env var (env list)\n"); return; }
        reply(s, "ok %g\n", env_get(name));
        return;
    }
    if (!strcmp(sub, "set") && n >= 3) {
        if (env_find(name) < 0) { reply(s, "err unknown env var (env list)\n"); return; }
        char *end;
        float v = strtof(val, &end);
        if (end == val) { reply(s, "err value must be a number\n"); return; }
        env_set(name, v);
        reply(s, "ok %s=%g\n", name, env_get(name));
        return;
    }
    if (!strcmp(sub, "preset") && n >= 2) {
        int p = -1;
        for (int i = 0; i < PORT_DBG_SKY_PRESET_COUNT; i++)
            if (!strcmp(name, env_presets[i])) p = i;
        if (p < 0 && name[0] >= '0' && name[0] <= '9') p = atoi(name);
        if (p < 0 || p >= PORT_DBG_SKY_PRESET_COUNT) { reply(s, "err unknown preset (env list)\n"); return; }
        env_set("preset", (float)p);
        reply(s, "ok preset=%s\n", env_presets[p]);
        return;
    }
    if (!strcmp(sub, "reset")) { env_reset(); reply(s, "ok\n"); return; }
    if (!strcmp(sub, "frame")) {
        PortDbgSkyFrame f;
        if (!port_dbg_menu_read_sky_frame(&f) || !f.active) { reply(s, "ok inactive (not in a 1P battle?)\n"); return; }
        reply(s, "ok stage=%d preset=%s sun=%.2f,%.2f,%.2f intensity=%.2f\n", f.stage_id,
              f.resolved_preset >= 0 && f.resolved_preset < PORT_DBG_SKY_PRESET_COUNT ? env_presets[f.resolved_preset] : "?",
              f.ubo.sun_dir[0], f.ubo.sun_dir[1], f.ubo.sun_dir[2], f.ubo.sun_dir[3]);
        return;
    }
usage:
    reply(s, "err env list | get <n> | set <n> <v> | preset <name|0-9> | reset | frame\n");
}

static void dispatch(SOCKET s, char *line)
{
    if (!strcmp(line, "ping"))
        reply(s, "ok pong\n");
    else if (!strncmp(line, "press ", 6))
        cmd_press(s, line + 6);
    else if (!strncmp(line, "hold ", 5))
        cmd_hold(s, line + 5);
    else if (!strcmp(line, "release"))
        cmd_release(s);
    else if (!strncmp(line, "cstick ", 7)) {
        int x, y;
        char extra;
        if (sscanf(line + 7, "%d %d %c", &x, &y, &extra) != 2)
            reply(s, "err cstick <x> <y>\n");
        else {
            port_input_debug_cstick(1, (signed char)(x < -128 ? -128 : x > 127 ? 127 : x),
                                   (signed char)(y < -128 ? -128 : y > 127 ? 127 : y));
            reply(s, "ok\n");
        }
    }
    else if (!strncmp(line, "stick ", 6))
        cmd_stick(s, line + 6);
    else if (!strncmp(line, "shot ", 5))
        cmd_shot(s, line + 5);
    else if (!strncmp(line, "paint ", 6))
        cmd_paint(s, line + 6);
    else if (!strncmp(line, "paintrule ", 10))
        cmd_paintrule(s, line + 10);
    else if (!strcmp(line, "paintrule"))
        cmd_paintrule(s, "");
    else if (!strcmp(line, "paintsave"))
        reply(s, port_paint_save() ? "ok queued\n" : "err paint queue full\n");
    else if (!strcmp(line, "paintload"))
        reply(s, port_paint_load() ? "ok queued\n" : "err paint queue full\n");
    else if (!strncmp(line, "lens ", 5))
        cmd_lens(s, line + 5);
    else if (!strcmp(line, "lens"))
        cmd_lens(s, "");
    else if (!strncmp(line, "env ", 4))
        cmd_env(s, line + 4);
    else if (!strncmp(line, "set ", 4))
        cmd_set(s, line + 4);
    else if (!strncmp(line, "dlss_model ", 11))
        cmd_dlss_model(s, line + 11);
    else if (!strncmp(line, "glare ", 6))
        cmd_glare(s, line + 6);
    else if (!strcmp(line, "glare"))
        cmd_glare(s, "");
    else if (!strncmp(line, "get ", 4))
        cmd_get(s, line + 4);
    else if (!strncmp(line, "bgm ", 4))
        cmd_bgm(s, line + 4);
    else if (!strcmp(line, "state"))
        cmd_state(s);
    else if (!strcmp(line, "quit")) {
        reply(s, "ok\n");
        port_log_flush();
        _Exit(0);
    } else
        reply(s, "err unknown command\n");
}

static void handle_client(SOCKET s)
{
    char line[4096];
    while (recv_line(s, line, sizeof line))
        dispatch(s, line);
}

static int server_thread(void *arg)
{
    int port = (int)(intptr_t)arg;
    if (!sockets_start()) {
        port_log("debug server: WSAStartup failed\n");
        return 1;
    }
    SOCKET srv = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (srv == INVALID_SOCKET) {
        port_log("debug server: socket failed\n");
        sockets_stop();
        return 1;
    }
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof addr);
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK); /* 127.0.0.1 */
    addr.sin_port = htons((u_short)port);
    if (bind(srv, (struct sockaddr *)&addr, sizeof addr) == SOCKET_ERROR) {
        port_log("debug server: bind 127.0.0.1:%d failed\n", port);
        socket_close(srv);
        sockets_stop();
        return 1;
    }
    if (listen(srv, 1) == SOCKET_ERROR) {
        port_log("debug server: listen failed\n");
        socket_close(srv);
        sockets_stop();
        return 1;
    }
    port_log("debug server: listening on 127.0.0.1:%d\n", port);
    for (;;) {
        SOCKET client = accept(srv, NULL, NULL);
        if (client == INVALID_SOCKET)
            continue;
        handle_client(client);
        socket_close(client);
    }
}

void port_debug_server_start(int port)
{
    if (port <= 0)
        return;
    if (g_port.headless) {
        if (g_port.shot_frame <= 0)
            port_gfx_init_offscreen();
        port_ui_debug_state(NULL, 0); /* enable snapshot publication before the game starts */
    }
    SDL_Thread *t = SDL_CreateThread(server_thread, "debug", (void *)(intptr_t)port);
    if (!t)
        port_log("debug server: could not start its thread: %s\n", SDL_GetError());
    else
        SDL_DetachThread(t);
}
