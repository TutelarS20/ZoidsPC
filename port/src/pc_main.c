/* Entry point of the native port: sets up the host side, then runs the game's main().

   --game bl|vs3 picks the game's data (Zoids Battle Legends or Zoids VS III); other options
   are in config.c's header. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#include <SDL3/SDL.h>
#ifdef __ANDROID__
#include <SDL3/SDL_main.h>
#include <unistd.h>
#include "config_file.h"
#endif

#include "port.h"
#include "localization.h"
#include "port_debug.h"
#include "paint.h"
#include "port_game.h"
#include "port_host.h"
#include "net_internal.h"
#include "net_zoids.h"

extern void zoids_main(void); /* the game's main(), renamed by -Dmain=zoids_main */
extern void port_watchdog_start(void);

PortConfig g_port;
int port_dash_log_enabled;
int port_debug_kill_key_enabled;
int port_debug_kill_seconds = -1;
int port_debug_kill_human = -1; /* 0=Host, 1=Join */
int port_debug_kill_scenario;

static int parse_kill_seconds(const char *text, int *value)
{
    int n = 0;
    if (!*text) return 0;
    for (; *text; ++text) {
        if (*text < '0' || *text > '9') return 0;
        const int digit = *text - '0';
        if (n > (INT_MAX / 60 - digit) / 10) return 0;
        n = n * 10 + digit;
    }
    *value = n;
    return 1;
}

static int parse_mission(const char *text, int *value)
{
    int n = 0;
    if (!text || !*text) return 0;
    for (const char *p = text; *p; ++p) {
        if (*p < '0' || *p > '9') return 0;
        int digit = *p - '0';
        if (n > (21 - digit) / 10) return 0;
        n = n * 10 + digit;
    }
    if (n != 21) return 0;
    *value = n;
    return 1;
}

static int game_thread(void *unused)
{
    (void)unused;
    if (!net_accept()) exit(1);
    port_watchdog_start(); /* watches (and profiles) this thread */
    zoids_main();
    port_log_flush();
    exit(0);
}

extern void port_vs3_loading_frame(void (*capture)(void));
static int prepare_at_boot;
#ifdef _WIN32
static SDL_AtomicInt paint_job; /* 0 idle, 1 preparing, 2 stop requested */

int port_boot_cancel_paint(void)
{
    return SDL_CompareAndSwapAtomicInt(&paint_job, 1, 2) || SDL_GetAtomicInt(&paint_job) == 2;
}

// Pump the game's own loading frames before any Zoid can open a paint pack.
static int prepare_workshop(void)
{
    const char *base = SDL_GetBasePath();
    char tool[2048], ready[2048];
    SDL_PathInfo info;
    if (!base || SDL_getenv("ZOIDS_PAINT_DIR") || !g_port.prepare_paint) return 1;
    if (SDL_snprintf(ready, sizeof ready, "%spaint/.ready-v6", base) >= sizeof ready ||
        SDL_GetPathInfo(ready, &info)) return 1;
    if (SDL_snprintf(tool, sizeof tool, "%sPrepararPintura.exe", base) >= sizeof tool ||
        !SDL_GetPathInfo(tool, &info)) {
        port_log("paint: optional preparation tool not installed\n");
        return 1;
    }
    char stop[2048];
    if (SDL_snprintf(stop, sizeof stop, "%s.paint-stop-%llu", base,
                     (unsigned long long)SDL_GetPerformanceCounter()) >= sizeof stop) return 0;
    const char *args[] = {tool, "--quiet", "--data", g_port.disc_root, "--stop-file", stop, NULL};
    const bool es = !SDL_strcasecmp(port_locale_code(), "es");
    SDL_PropertiesID props = SDL_CreateProperties();
    SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, args);
    SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDOUT_NUMBER, SDL_PROCESS_STDIO_APP);
    SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDERR_NUMBER, SDL_PROCESS_STDIO_NULL);
    SDL_Process *job = SDL_CreateProcessWithProperties(props);
    SDL_DestroyProperties(props);
    if (job) {
        SDL_SetAtomicInt(&paint_job, 1);
        port_boot_progress(PORT_BOOT_PAINT, 0, 0);
    }
    SDL_IOStream *output = job ? SDL_GetProcessOutput(job) : NULL;
    char line[512];
    int pos = 0, done = 0, total = 0, status = -1;
    bool closing = false;
    port_log("paint: checking workshop cache\n");
    while (job) {
        char buf[1024];
        size_t n;
        while (output && (n = SDL_ReadIO(output, buf, sizeof buf)) != 0) {
            for (size_t i = 0; i < n; ++i) {
                if (buf[i] == '\n') {
                    line[pos] = 0;
                    if (sscanf(line, "PROGRESS %d %d", &done, &total) != 2)
                        port_log("paint: %s\n", line);
                    else
                        port_boot_progress(PORT_BOOT_PAINT, done, total);
                    pos = 0;
                } else if (buf[i] != '\r' && pos < (int)sizeof line - 1) line[pos++] = buf[i];
            }
        }
        if (SDL_WaitProcess(job, false, &status)) break;
        if (!closing && SDL_GetAtomicInt(&paint_job) == 2) {
            closing = true;
            SDL_SaveFile(stop, "1", 1);
        }
        port_vs3_loading_frame(NULL);
        SDL_Delay(2);
    }
    if (job) SDL_DestroyProcess(job);
    if (SDL_SetAtomicInt(&paint_job, 0) == 2) closing = true;
    if (closing) SDL_RemovePath(stop);
    port_log("paint: startup finished status=%d\n", status);
    if (status && !closing && !g_port.headless)
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Zoids PC",
            es ? "No se pudo preparar la pintura. Reintenta o desactiva la opcion en el launcher."
               : "Paint preparation failed. Retry or disable preparation in launcher settings.", NULL);
    if (closing) { port_log_flush(); _Exit(0); }
    return !status;
}

#else
/* Android can read existing packs but cannot run the Windows workshop tool. */
int port_boot_cancel_paint(void) { return 0; }
static int prepare_workshop(void) { return 1; }
#endif

void port_boot_prepare_paint(void)
{
    if (prepare_at_boot && !prepare_workshop()) {
        port_log_flush();
        _Exit(1);
    }
    port_boot_progress(PORT_BOOT_DATA, 0, 1);
    port_vs3_loading_frame(NULL);
}

#ifdef __ANDROID__
static int startup_error(const char *message)
{
    port_log("%s\n", message);
    port_log_flush();
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Zoids PC", message, NULL);
    return 1;
}
#endif

int main(int argc, char **argv)
{
#ifdef __ANDROID__
    SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");
    const char *files = SDL_GetAndroidInternalStoragePath();
    const char *external = SDL_GetAndroidExternalStoragePath();
    static char disc[1024], save[1024];
    if (!files || chdir(files) || !freopen("game.log", "w", stderr))
        return startup_error("No se pudo abrir el almacenamiento interno.");
    if (!port_resource_base())
        return startup_error("Faltan los recursos de la aplicacion.");
    if (!external || SDL_snprintf(disc, sizeof disc, "%s/data-vs3", external) >= sizeof disc ||
        port_config_detect_game(disc) != PORT_GAME_VS3)
        return startup_error("Faltan los datos de Zoids VS III. Copia data-vs3 en "
                             "Android/data/org.zoidspc.app/files/ y vuelve a abrir la aplicacion.");
    SDL_snprintf(save, sizeof save, "%s/save-vs3", files);
    g_port.disc_root = disc;
    g_port.save_root = save;
    port_game = PORT_GAME_VS3;
    port_log("Android: %s\n", disc);
#endif
    int direct = 0;
    int role = NET_OFF;
    int coop = 0;
    int mission = 0;
    int solo_debug = 0;
    const char *join_ip = NULL;
    int lobby_debug = NET_OFF;
    const char *lobby_ip = NULL;
    int squad_debug = 0;
    int battle_debug = NET_OFF;
    const char *battle_ip = NULL;
    unsigned battle_arena = 0;
    int debug_port = 0;
    const char *dbg_list = 0, *dvd_path_test = NULL;
    unsigned long reset_code = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--zoids-lobby-debug")) {
            if (lobby_debug || i + 1 >= argc) goto bad_lobby_debug;
            const char *mode = argv[++i];
            if (!strcmp(mode, "host")) {
                lobby_debug = NET_HOST;
            } else if (!strcmp(mode, "join") && i + 1 < argc && argv[i+1][0] != '-') {
                lobby_debug = NET_JOIN;
                lobby_ip = argv[++i];
            } else goto bad_lobby_debug;
        } else if (!strcmp(argv[i], "--zoids-battle-debug") || !strcmp(argv[i], "--squad-test")) {
            squad_debug = !strcmp(argv[i], "--squad-test");
            if (battle_debug || i + 1 >= argc) goto bad_battle_debug;
            const char *mode = argv[++i];
            if (!strcmp(mode, "host")) {
                battle_debug = NET_HOST;
            } else if (!strcmp(mode, "join") && i + 1 < argc &&
                       argv[i + 1][0] != '-') {
                battle_debug = NET_JOIN;
                battle_ip = argv[++i];
            } else goto bad_battle_debug;
        } else if (!strcmp(argv[i], "--arena") && i + 1 < argc) {
            const char *a = argv[++i];
            if (a[0] != 'B' || a[1] < '0' || a[1] > '9' ||
                a[2] < '0' || a[2] > '9' || a[3] < '0' || a[3] > '9' ||
                a[4] != '\0') goto bad_battle_debug;
            battle_arena = (unsigned)((a[1] - '0') * 100 +
                                      (a[2] - '0') * 10 + a[3] - '0');
        } else if (!strcmp(argv[i], "--coop")) {
            coop = 1;
        } else if (!strcmp(argv[i], "--solo-debug")) {
            solo_debug = 1;
        } else if (!strcmp(argv[i], "--coop-story")) {
            net_story_enable();
            coop = 1;
        } else if (!strcmp(argv[i], "--coop-mission")) {
            if (i + 1 >= argc || !parse_mission(argv[i + 1], &mission)) {
                fprintf(stderr, "LAN: --coop-mission currently supports decimal mission 21 only\n");
                return 1;
            }
            ++i;
            coop = 1;
        } else if (!strcmp(argv[i], "--host") || !strcmp(argv[i], "--join")) {
            if (role || (!strcmp(argv[i], "--join") && i + 1 == argc)) {
                fprintf(stderr, "LAN: use --host or --join IPv4\n");
                return 1;
            }
            role = !strcmp(argv[i], "--host") ? NET_HOST : NET_JOIN;
            if (role == NET_JOIN) join_ip = argv[++i];
            direct = 1;
        } else if (!strcmp(argv[i], "--disc") && i + 1 < argc)
            g_port.disc_root = argv[++i];
        else if (!strcmp(argv[i], "--game") && i + 1 < argc) {
            /* which game's data runs in the engine; port_config_paths fills it in from the
               data when the flag is missing */
            if (!strcmp(argv[i + 1], "bl"))
                port_game = PORT_GAME_BL;
            else if (!strcmp(argv[i + 1], "vs3"))
                port_game = PORT_GAME_VS3;
            else
                port_log("config: unknown game '%s' (--game bl|vs3), running Battle Legends\n", argv[i + 1]);
            i++;
        }
        else if (!strcmp(argv[i], "--campaign") && i + 1 < argc) {
            if (!strcmp(argv[i + 1], "bl") || !strcmp(argv[i + 1], "bl_story") || !strcmp(argv[i + 1], "vs2"))
                port_campaign = PORT_CAMPAIGN_BL;
            else if (!strcmp(argv[i + 1], "vs3") || !strcmp(argv[i + 1], "default"))
                port_campaign = PORT_CAMPAIGN_DEFAULT;
            else
                port_log("config: unknown campaign '%s' (--campaign vs3|bl), using default\n", argv[i + 1]);
            i++;
        }
        else if (!strcmp(argv[i], "--save") && i + 1 < argc)
            g_port.save_root = argv[++i];
        else if (!strcmp(argv[i], "--input") && i + 1 < argc)
            g_port.input_script = argv[++i];
        else if (!strcmp(argv[i], "--trace-stubs"))
            g_port.trace_stubs = 1;
        else if (!strcmp(argv[i], "--child"))
            g_port.child = 1;
        else if (!strcmp(argv[i], "--headless"))
            g_port.headless = 1;
        else if (!strcmp(argv[i], "--shots") && i + 1 < argc)
            g_port.shot_dir = argv[++i];
        else if (!strcmp(argv[i], "--shot") && i + 1 < argc) {
            char *end;
            g_port.shot_frame = strtol(argv[++i], &end, 0);
            if (*end == '/')
                g_port.shot_period = strtol(end + 1, NULL, 0);
        } else if (!strcmp(argv[i], "--direct"))
            direct = 1;
        else if (!strcmp(argv[i], "--dvd-path-test") && i + 1 < argc)
            dvd_path_test = argv[++i];
        else if (!strcmp(argv[i], "--debug"))
            port_debug_kill_key_enabled = 1;
        else if (!strcmp(argv[i], "--debug-kill-enemies")) {
            port_debug_kill_key_enabled = 1;
            port_debug_kill_seconds = 5;
        } else if (!strncmp(argv[i], "--debug-kill-enemies=",
                            sizeof "--debug-kill-enemies=" - 1)) {
            if (!parse_kill_seconds(argv[i] + sizeof "--debug-kill-enemies=" - 1,
                                    &port_debug_kill_seconds)) {
                fprintf(stderr, "ZOIDS BATTLE: --debug-kill-enemies=N needs nonnegative whole seconds\n");
                return 1;
            }
            port_debug_kill_key_enabled = 1;
        } else if (!strcmp(argv[i], "--debug-kill-human=host") ||
                   !strcmp(argv[i], "--debug-kill-human=join")) {
            port_debug_kill_human = !strcmp(argv[i], "--debug-kill-human=join");
            port_debug_kill_key_enabled = 1;
            port_debug_kill_seconds = 5;
        } else if (!strcmp(argv[i], "--debug-kill-human-victory")) {
            port_debug_kill_scenario = 1;
            port_debug_kill_key_enabled = 1;
            port_debug_kill_seconds = 5;
        } else if (!strcmp(argv[i], "--debug-kill-both-humans")) {
            port_debug_kill_scenario = 2;
            port_debug_kill_key_enabled = 1;
            port_debug_kill_seconds = 5;
        } else if (!strcmp(argv[i], "--debug-port") && i + 1 < argc)
            debug_port = (int)strtol(argv[++i], NULL, 0);
        else if (!strcmp(argv[i], "--dbg") && i + 1 < argc)
            dbg_list = argv[++i];
        else if (!strcmp(argv[i], "--reset-code") && i + 1 < argc)
            reset_code = strtoul(argv[++i], NULL, 0);
    }
    if (role == NET_JOIN || battle_debug == NET_JOIN) {
        port_debug_kill_key_enabled = 0;
        port_debug_kill_seconds = -1;
        port_debug_kill_human = -1;
        port_debug_kill_scenario = 0;
    }
    /* startup values for the named debug ints: ZOIDS_DBG first, then --dbg (so the
       command line wins); same "name=value,..." list as the `set` command's parts */
    const char *dbg_env = getenv("ZOIDS_DBG");
    if (dbg_env)
        port_dbg_parse(dbg_env);
    if (dbg_list)
        port_dbg_parse(dbg_list);
    port_config_load(argc, argv);
#ifdef __ANDROID__
    g_port.fullscreen = 1;
    setenv("ZOIDS_AUDIO_STATS", "1", 1);
#endif
    port_config_paths();
    if (lobby_debug) {
        if (role || coop || mission || solo_debug || dvd_path_test) goto bad_lobby_debug;
        if (!PORT_IS_VS3 || PORT_IS_BL_CAMPAIGN) {
            fprintf(stderr, "ZOIDS LOBBY: --zoids-lobby-debug requires VS III data and campaign\n");
            return 1;
        }
        return zoids_lobby_debug(lobby_debug == NET_HOST, lobby_ip);
    }
    if (battle_debug) {
        if (role || coop || mission || solo_debug || dvd_path_test ||
            !PORT_IS_VS3 || PORT_IS_BL_CAMPAIGN || !battle_arena) {
            fprintf(stderr, "ZOIDS BATTLE: use VS III, --zoids-battle-debug host|join IPv4 --arena B005\n");
            return 1;
        }
        if (!(squad_debug ? zoids_squad_test_start : zoids_battle_debug_start)(battle_debug == NET_HOST, battle_ip,
                                      battle_arena)) {
            fprintf(stderr, "ZOIDS BATTLE: arena B%03u is unavailable or not in the local catalog\n",
                    battle_arena);
            return 1;
        }
        direct = 1;
    }
    if (mission && !port_bl_available) {
        fprintf(stderr, "LAN: Battle Legends content is missing or incomplete.\n");
        return 1;
    }
    if ((coop || mission) && !role) {
        fprintf(stderr, "LAN: --coop, --coop-story and --coop-mission require --host or --join\n");
        return 1;
    }
    if (solo_debug && (role != NET_HOST || mission != 21)) {
        fprintf(stderr, "LAN: --solo-debug is limited to --host --coop-mission 21\n");
        return 1;
    }
    if (mission && net_story_enabled()) {
        fprintf(stderr, "LAN: choose either --coop-story or --coop-mission 21\n");
        return 1;
    }
    net_set_coop(coop);
    net_set_mission(mission);
    net_set_solo_debug(solo_debug);
    if (role && (!PORT_IS_VS3 || !net_start(role, join_ip))) {
        fprintf(stderr, "LAN: VS III data, a valid IPv4 address and available UDP port required\n");
        return 1;
    }
    if (role) {
        if (net_story_enabled()) port_log("STORY: online Mission Mode requested\n");
        else if (net_mission())
            port_log("LAN: mission coop requested: M%03d (host/join)\n", net_mission());
        else if (net_coop())
            port_log("LAN: coop requested: game_type=5, roster=4 Shield Liger (2 human team 0, 2 AI team 1)\n");
        if (!net_story_enabled()) {
#ifdef _WIN32
            _putenv_s("ZOIDS_MENU_SCENE", "0");
#else
            setenv("ZOIDS_MENU_SCENE", "0", 1);
#endif
        }
        g_port.skip_movies = 1;
    }
    if (battle_debug) g_port.skip_movies = 1;
    if (dvd_path_test) {
        const int entry = port_dvd_entry(dvd_path_test);
        fprintf(stderr, "disc lookup: %s -> %s (%lld bytes)\n", dvd_path_test, port_dvd_entry_path(entry),
                port_dvd_entry_size(entry));
        return entry < 0;
    }
    if (!g_port.child && !direct && port_use_launcher())
        return port_launcher(argc, argv);
    prepare_at_boot = PORT_IS_VS3 && !battle_debug && !role;
    port_config_load_mods();
    port_log("zoids_bl: disc files at %s, memory cards in %s\n", g_port.disc_root, g_port.save_root);
    if (PORT_IS_BL_CAMPAIGN)
        port_log("zoids_bl: Battle Legends story campaign enabled on VS III (save file: %s)\n",
                 port_card_filename("ZOIDSVS2.TEA"));
    if (reset_code)
        port_reset_restore(reset_code);
    const char *dash_log = getenv("ZOIDS_DASH_LOG");
    port_dash_log_enabled = dash_log && !strcmp(dash_log, "1");
    if (!g_port.headless && !port_window_init()) {
#ifdef __ANDROID__
        return startup_error("No se pudo iniciar la ventana o Vulkan 1.3 con las funciones "
                             "requeridas. Consulta game.log para ver el motivo.");
#else
        port_log("no window: running headless\n");
        g_port.headless = 1;
#endif
    }
    /* without a window the renderer still runs when frames are to be captured */
    if (g_port.headless && g_port.shot_frame > 0)
        port_gfx_init_offscreen();
    port_audio_init();
    /* the TCP debug server (--debug-port, or ZOIDS_DEBUG_PORT): after the window, before the
       game starts; not started when neither is given */
    if (debug_port <= 0) {
        const char *env = getenv("ZOIDS_DEBUG_PORT");
        if (env)
            debug_port = (int)strtol(env, NULL, 0);
    }
    if (debug_port > 0)
        port_debug_server_start(debug_port);
    if (!g_port.headless) {
        /* the window stays on the main thread (SDL wants its events and swapchain there) and
           shows pictures at the display's rate; the game gets a thread of its own */
        SDL_PropertiesID props = SDL_CreateProperties();
        SDL_SetPointerProperty(props, SDL_PROP_THREAD_CREATE_ENTRY_FUNCTION_POINTER, (void *)game_thread);
        SDL_SetStringProperty(props, SDL_PROP_THREAD_CREATE_NAME_STRING, "game");
        SDL_SetNumberProperty(props, SDL_PROP_THREAD_CREATE_STACKSIZE_NUMBER, 64 << 20);
        SDL_Thread *t = SDL_CreateThreadWithProperties(props);
        SDL_DestroyProperties(props);
        if (!t)
            port_fatal("could not start the game thread: %s", SDL_GetError());
        SDL_DetachThread(t);
        port_window_loop();
    }
    if (!net_accept()) return 1;
    port_watchdog_start();
    zoids_main();
    return 0;

bad_lobby_debug:
    fprintf(stderr, "ZOIDS LOBBY: use --zoids-lobby-debug host|join IPv4 without legacy LAN flags\n");
    return 1;
bad_battle_debug:
    fprintf(stderr, "ZOIDS BATTLE: use --zoids-battle-debug host|join IPv4 --arena B005\n");
    return 1;
}
