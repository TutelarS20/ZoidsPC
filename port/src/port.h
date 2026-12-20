#ifndef ZOIDS_PORT_H
#define ZOIDS_PORT_H

/* Shared declarations of the port layer (host side; compiled with the host C library,
   not with the decomp's headers). */
#include <stddef.h>
#include "gfx_gpu.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct PortConfig {
    const char *disc_root; /* directory with the disc's files/ tree */
    const char *save_root; /* memory card directories (card_a, card_b) */
    const char *input_script; /* --input: scripted controller-1 presses (port/src/input.c) */
    int trace_stubs;     /* log every call of a not-yet-implemented SDK function */
    int child;           /* --child: started by the launcher (port/src/reset.c) */
    int headless;        /* --headless: no window (automated runs; input from --input only) */
    const char *shot_dir;  /* --shots DIR: frame captures (port/src/gfx.c) */
    long shot_frame, shot_period; /* --shot N[/P]: capture displayed frame N (and every P after) */
    volatile int capture_request; /* F12: dump the next frame's batches to the log and save it */
    /* PC options (port/src/config.c: zoids_pc.ini, then the command line) */
    float render_scale;  /* the world at N times 640x480; 0 = the monitor's height */
    float aspect;        /* picture width / height; 0 = the monitor's */
    int fullscreen;
    int window_w, window_h; /* 0: from the aspect */
    int desktop;          /* --desktop: 1-based Windows virtual desktop, 0 = current */
    int interpolate;     /* frames shown between the game's frames at the display's rate */
    int vsync;           /* 0: as fast as the display takes them, up to max_fps */
    int max_fps;         /* without vsync; 0: the display's refresh rate */
    int mute;            /* --mute: silence the final audio mix */
    int prepare_paint;
    int skip_movies;     /* --skip-movies: end THP movies immediately */
    int hd_textures;     /* use replacement textures from texture_pack */
    int rain_mode;       /* 0 vanilla, 1 replaced, 2 off */
} PortConfig;

extern PortConfig g_port;

void port_config_load(int argc, char **argv);
int port_renderer_vulkan(void);
int port_config_vk_validation(void);
int port_config_vk_fsr(void);
int port_config_apply_vk_fsr(void);
int port_config_take_upscaler(void);
void port_config_apply_upscaler(int mode);
enum { PORT_UPSCALE_OFF, PORT_UPSCALE_FSR, PORT_UPSCALE_XESS, PORT_UPSCALE_DLSS, PORT_UPSCALE_FXAA };
enum { PORT_UPSCALE_PRESET_CUSTOM, PORT_UPSCALE_PRESET_NATIVE, PORT_UPSCALE_PRESET_QUALITY,
       PORT_UPSCALE_PRESET_BALANCED, PORT_UPSCALE_PRESET_PERFORMANCE, PORT_UPSCALE_PRESET_ULTRA };
int port_config_upscaler(void);
static inline int port_upscale_temporal(int mode)
{
    return mode == PORT_UPSCALE_FSR || mode == PORT_UPSCALE_XESS || mode == PORT_UPSCALE_DLSS;
}
enum { PORT_DLSS_AUTO, PORT_DLSS_J, PORT_DLSS_K, PORT_DLSS_L, PORT_DLSS_M, PORT_DLSS_COUNT };
int port_config_dlss_model(void);
int port_config_upscale_preset(void);
const char *port_config_upscale_preset_name(void);
float port_config_fsr_sharpness(void);
int port_config_anisotropy(void);
int port_config_vk_hidden(void);
int port_config_vk_clear_only(void);
int port_config_gpu_tl(void);
int port_config_post_fx(void);
int port_config_bloom(void);
int port_config_emissive_glow(void); /* 0 off, 1 low, 2 medium, 3 high */
enum { PORT_LIGHT_GLARE_OFF, PORT_LIGHT_GLARE_LOW, PORT_LIGHT_GLARE_HIGH, PORT_LIGHT_GLARE_SOLAR_ANIME };
int port_config_light_glare(void);
void port_config_debug_set_light_glare(int level);
int port_config_glare_streaks(void); /* 2..8 */
float port_config_glare_rotation(void); /* degrees */
float port_config_glare_intensity(void); /* 0..2 */
int port_config_fog_godrays(void);
void port_config_debug_set_fog_godrays(int enabled);
int port_config_volumetric_fog(void);
int port_config_volfog_steps(void);
int port_config_volfog_temporal_steps(void);
int port_config_volfog_temporal(void);
int port_config_volfog_divisor(void);
int port_config_gtao(void);
int port_config_ssgi(void);
int port_config_temporal_ssgi(void);
int port_config_local_lights(void);
int port_config_env_cubemap(void);
int port_config_env_cubemap_size(void);
int port_config_procedural_sky(void);
int port_config_cloud_quality(void);
float port_config_shadow_bias(void);
float port_config_shadow_slope_bias(void);
const char *port_config_ini_path(void);
void port_gfx_vk_clear(float rgba[4]);
int port_config_skip_movies(void);
const char *port_config_texture_pack(void);
float port_config_aspect(void);
/* the PC section of the OPTION screen (config.c) */
int port_pc_option_rows(void);
int port_pc_menu_option(int row);
int port_pc_option_change(int row, int dir);
int port_config_interpolate(void);
int port_pc_option_can(int row, int dir);
const char *port_pc_option_value(int row, int *restart);
void port_config_save(void); /* resolves auto; never narrower than 4:3 */
#ifdef __ANDROID__
int port_config_android_profile(void);
#endif
float port_config_render_scale(void); /* resolves auto; 1..8 */
void port_config_paths(void);  /* disc_root / save_root when the command line gives none */
void port_config_load_mods(void);
int port_config_voice_jp(void); /* Battle Legends only */

void port_log(const char *fmt, ...);
void net_join_overlay(char *line, size_t size);
void port_log_flush(void); /* write out the queued log now (crash reports) */
void port_stub_hit(const char *name);
void port_print_stack(void);
int port_walk_stack(void *context, unsigned long long *out, int max); /* Windows CONTEXT */
_Noreturn void port_fatal(const char *fmt, ...);

/* window and input (port/src/window.c, input.c) */
int port_window_init(void);     /* 0 on failure (the game then runs headless) */
void port_window_present(void);
void port_window_shutdown(void);
void port_pump_events_throttled(void); /* from file reads (long loads) */

/* renderer (port/src/gfx.c) on the window's graphics device */
int port_gfx_init(struct GfxDevice *gpu);
void port_gfx_init_offscreen(void);
void port_gfx_init_debug_capture(void);     /* no window: a device only (frame captures) */
int port_gfx_debug_shot(const char *path, float scale, int *w, int *h);
void port_gfx_trace_pictures(void);
/* draws the last displayed frame into the swapchain texture, letterboxed 4:3 */
void port_gfx_present(struct GfxCmd *cmd, struct GfxTexture *target, unsigned w, unsigned h);
/* the window on its own thread: draws the frame for this moment (interpolated), then presents;
   port_gfx_present_done after submitting */
void port_gfx_set_threaded(int on);
void port_gfx_ui_mark(void);
void port_gfx_disp_size(unsigned *w, unsigned *h, unsigned *shown_h);
void port_gfx_picture_rect(unsigned w, unsigned h, int *x, int *y, int *pw, int *ph);
void port_gfx_present_frame(struct GfxCmd *cmd, struct GfxTexture *target, unsigned w, unsigned h);
int port_gfx_ui_shot_record(struct GfxCmd *cmd, struct GfxTexture *target, unsigned w, unsigned h,
                            int bgra);
void port_gfx_ui_shot_finish(void);
void port_gfx_present_done(int submitted);
void port_window_loop(void);    /* main thread: events and pictures until the game ends */
int port_window_threaded(void); /* the game runs on its own thread and the window on the main one */
void *port_window_hwnd(void);   /* the window's HWND (NULL without one), for the debug server */
int port_pad_recent(void);
void port_input_event(const void *sdl_event); /* SDL_Event from the window's event pump */

/* debug-server input (port/src/input.c, driven by port/src/debug_server.c) */
void port_input_debug_press(unsigned short buttons, int frames);
void port_input_debug_hold(unsigned short buttons, int has_stick, signed char x, signed char y);
void port_input_debug_cstick(int active, signed char x, signed char y);
unsigned short port_input_button_bits(const char *name, size_t n);
long port_input_reads(void);

/* configurable bindings and button icons (port/src/input.c; zoids_pc.ini [controls]) */
#define PORT_PAD_LT 100  /* the analog left trigger, as a pad binding */
#define PORT_PAD_RT 101  /* the analog right trigger */
#define PORT_INPUT_CONFIG_KEYS 17 /* [controls]: icons + 8 pad + 8 key bindings */
void port_input_listen(int action);   /* capture: the next press binds the action */
int port_input_listening(void);       /* the action being bound, -1 none */
void port_input_reset_bindings(void); /* the defaults back */
int port_input_icons(void);           /* 0 auto, 1 xbox, 2 playstation, 3 switch, 4 gamecube, 5 keyboard */
void port_input_set_icons(int style);
const char *port_input_icons_name(int style);
int port_input_icon_style_resolved(void); /* auto resolved from the controller in use */
/* the action's icon for the style: 1 = *label is a picture path in the ui folder, 0 = text */
int port_input_glyph(int action, char *label, int size);
/* the same for one style (1 xbox .. 5 keyboard) instead of the resolved one */
int port_input_glyph_style(int action, int style, char *label, int size);
/* the action's pad (pad 1) or key (pad 0) binding in upper case; 1 when bound */
int port_input_binding_text(int action, int pad, char *out, int size);
/* the [controls] keys of zoids_pc.ini (config.c): 1 when the key is one of these */
int port_input_config_set(const char *key, const char *value);
int port_input_config_count(void);
void port_input_config_get(int i, char *key, int ksize, char *value, int vsize);

/* the port's own interface (port/ui/ui.cpp, Dear ImGui), on the main thread */
struct SDL_Window;
union SDL_Event;
int port_ui_init(GfxDevice *gpu, GfxTextureFormat format, struct SDL_Window *window);
int port_ui_set_target_format(GfxTextureFormat format);
int port_ui_event(union SDL_Event *ev); /* 1: taken by the interface */
/* the OPTION screen's state from the game's thread (ttl_main.cpp), drawn by the interface:
   shown, cursor (0-5 the game's sections, 6 PC, 7 CONTROLS, 8 EXIT), open section (-1 none),
   row in it, and the game's values (BGM volume, BGM test, voice volume, voice test, SE
   volume, rumble, VS time, VS mode) */
void port_ui_options(int shown, int cursor, int open, int row, const int *values);
/* the title screen's menus (ttl_main.cpp): called every frame one is up with its labels and
   cursor; the message line and PRESS START likewise */
void port_ui_title_menu(int cursor, int count, const char *const *labels);
void port_ui_title_message(const char *message);
void port_ui_title_press_start(void);
/* the title screens' legal lines: called each frame they are up (ttl_main.cpp menu_sDispStart) */
void port_ui_title_footer(void);
/* the title screens' logo, the port's own picture: called each frame it is up */
void port_ui_title_logo(void);
void port_ui_render(GfxCmd *cmd, GfxTexture *target, unsigned w, unsigned h);
struct PortTextRect;
void port_ui_ordered_text(GfxCmd *, GfxTexture *, unsigned, unsigned, unsigned,
                          const struct PortTextRect *, unsigned);
void port_ui_build(unsigned w, unsigned h);
struct PortGfxTexDesc;
GfxTexture *port_gfx_texture_handle(const struct PortGfxTexDesc *desc);
void port_ui_build_capture(void);
typedef struct PortUiTarget {
    GfxTexture *texture;
    unsigned width, height;
    unsigned x, y, picture_width, picture_height, visible_height;
} PortUiTarget;
void port_ui_underlay(GfxCmd *cmd, const PortUiTarget *target);
/* The offscreen ImGui backend is ready and full UI captures are enabled. */
int port_ui_offscreen_ready(void);

/* launcher and legacy reset fixtures (port/src/reset.c) */
int port_use_launcher(void);
int port_launcher(int argc, char **argv);
int port_launch_report(unsigned long error);
void port_reset_restore(unsigned long code);
unsigned long port_reset_code(void);

#ifdef __cplusplus
}
#endif

#endif
