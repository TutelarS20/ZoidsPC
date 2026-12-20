#ifndef ZOIDS_PORT_HOST_H
#define ZOIDS_PORT_HOST_H

/* Interface between the two halves of the port layer:
   - port/game: Dolphin SDK replacements compiled with the game's headers (-nostdinc)
   - port/src:  host side compiled with the host C library / SDL
   Only built-in C types here, so both sides can include it. */

#ifdef __cplusplus
extern "C" {
#endif

typedef struct GameSaveRecord GameSaveRecord;
int port_net_prepare_vs(void);
int port_net_before_step(void);
int port_net_mission_defeat(void);
int net_mission_flow_enabled(void);
typedef enum PortMissionPhase {
    MISSION_WAIT = -1,
    MISSION_INICIO, MISSION_COMBATE, MISSION_RESULTADO,
    MISSION_REINTENTO, MISSION_CIERRE
} PortMissionPhase;
typedef struct PortMissionArena {
    unsigned int attempt; /* 0 until the loaded arena has official Control */
    unsigned int timer;
    PortMissionPhase phase;
    int host_can_step;
} PortMissionArena;
void mission_arena_begin(void);
void mission_arena_ready(void);
PortMissionArena mission_arena_view(void);
int mission_take_arena_exit(void);
int port_net_mission_replica_step(void);
int port_net_spawn_gene(int slot, int gene);
int port_net_gene_for_zoid(int slot);
void port_net_retire_zoid(int slot);
void port_net_revive_zoid(int slot);
int port_net_waiting_for_input(void);
int port_net_replica_step(void);
int port_net_draw_camera(int channel);
void port_net_after_step(void);
unsigned long long port_portrait_hash_slot(const GameSaveRecord *save, int slot);
unsigned long long port_portrait_hash_owned(unsigned long long appearance);
unsigned long long port_portrait_hash_values(int zoid_id, int color, const short parts[28],
                                              const signed char part_colors[28], int option,
                                              const short sub[3]);
unsigned long long port_portrait_hash_default(int zi);
void port_portrait_cache_set_hash(unsigned long long hash);
int port_portrait_cache_exists(unsigned long long hash);
void *port_portrait_cache_texture(unsigned long long hash);
int port_shop_portrait_exists(unsigned long long hash);
void *port_shop_portrait_texture(unsigned long long hash);

/* memory */
void *port_arena_lo(void);                  /* the emulated MEM1 arena */
void *port_arena_hi(void);
void *port_alloc(unsigned long long size);  /* 32-byte aligned, zeroed */
void port_free(void *p);

/* disc files (the extracted files/ tree; paths are case-insensitive, '/'-separated) */
int port_dvd_entry(const char *path);       /* entry number, -1 if missing */
long long port_dvd_entry_size(int entry);
long long port_dvd_read(int entry, void *dst, long long offset, long long length);

/* audio output (port/src/audio.c): the DVD audio stream (DTK) */
void port_audio_init(void);
int port_audio_stream_prepare(int entry, unsigned offset, unsigned length);
void port_audio_stream_play(int on);
void port_audio_stream_stop_at_end(void);
void port_audio_stream_cancel(void);
void port_audio_stream_volume(int channel, unsigned vol); /* 0 left, 1 right; 0-255 */
int port_audio_stream_playing(void);
/* MusyX output: 32 kHz stereo frames */
void port_audio_musyx_push(const short *frames, int count);
int port_audio_musyx_queued(void);
unsigned port_audio_musyx_queued_ms(void);
unsigned long long port_audio_musyx_frames(void);
const char *port_dvd_entry_path(int entry);

/* memory card files on the host (port/src/card_host.c), by slot and card file name */
int port_card_list(int chan, int index, char *name, int name_size, long long *size); /* 0 past the end */
long long port_card_size(int chan, const char *name);  /* -1 if missing */
int port_card_create(int chan, const char *name, long long size);
int port_card_delete(int chan, const char *name);
long long port_card_io(int chan, const char *name, void *buf, long long offset, long long length, int write);
int port_card_meta(int chan, const char *name, void *buf, int length, int write); /* CARDStat bytes */

/* threads (port/src/thread.c), for the OS thread layer (port/game/sdk_thread.c) */
void *port_mutex_new(void);
void port_mutex_lock(void *mutex);
void port_mutex_unlock(void *mutex);
void *port_cond_new(void);
void port_cond_free(void *cond);
void port_cond_wait(void *cond, void *mutex);
void port_cond_signal(void *cond);
int port_thread_start(int (*function)(void *), void *argument, const char *name); /* detached */
void port_thread_exit(void); /* leave the calling port thread from anywhere in it */
int port_is_main_thread(void);

/* time: ticks at the GameCube timer rate (40.5 MHz) */
long long port_ticks(void);
long long port_ticks_since_2000(void);      /* wall clock, for OSTicksToCalendarTime */
/* CPU profiler, off unless `ZOIDS_CPU_PROF=1` (port/src/host.c, port/src/gfx.c) */
int port_cpu_prof_on(void);                 /* cached flag: one test when disabled */
double port_cpu_prof_ns(void);              /* monotonic wall time in nanoseconds */

/* controllers: GameCube button bits (PAD_BUTTON_*: left 0x1, right 0x2, down 0x4, up 0x8,
   Z 0x10, R 0x20, L 0x40, A 0x100, B 0x200, X 0x400, Y 0x800, START 0x1000) */
typedef struct PortPad {
    unsigned short buttons;
    signed char stick_x, stick_y, substick_x, substick_y;
    unsigned char trigger_l, trigger_r;
} PortPad;
int port_pad_read(int chan, PortPad *pad);  /* 0 = no controller on that port */
void port_pad_rumble(int chan, int command);

/* window (port/src/window.c); without a window (--headless) these do nothing */
void port_present_frame(void);              /* once per retrace: show the frame, pump events */
void port_pump_events(void);                /* keep the window responsive during long loads */
void port_gx_set_clear(unsigned char r, unsigned char g, unsigned char b, unsigned char a);
void port_gfx_set_menu_ui(const char *owner);

/* graphics (port/src/gfx.c). The GX layer (port/game/gx_geom.c) decodes the game's
   primitives into these vertices: position already in SDL_GPU clip space (y up, z 0..1) for the 640x480 EFB
   (GX projection, viewport and depth range applied), normal in view space, the two lighting
    channels already lit (GX lights per vertex), and the generated texture coordinates. */
void port_gx_dl_cache_clear(void);
int port_config_garage_fx(void);
/* Single-camera battle projection for post effects when the weather bridge is absent. */
void port_gfx_mark_battle(void);
enum { PORT_STAGE_CREDITS = -2 };
void port_gfx_mark_loading(void);
int port_gfx_blast(const float position[3]);
void port_gfx_set_post_camera(const float projection[7], const float viewport[6]);
/* Production camera snapshot for temporal rendering (GX row-major world-to-view). */
int camera_rt_read_view(const void *cam, float view[3][4]);
int camera_rt_read_basis(const void *cam, float fwd[3], float right[3], float up[3], float *fov_deg);
int camera_rt_read_eye(const void *cam, float eye[3]);
int camera_rt_read_target_y(const void *cam, float *target_y);
void port_gfx_set_focus_distance(float distance);
void port_gfx_set_post_camera_view(const float view[3][4], const float projection[7],
                                   const float viewport[6], int stage_id);
int port_battle_stage_id(void);
typedef struct PortGarageView {
    float projection[7], viewport[6], widen;
    float view[3][4], inv_view[3][4];
    int active, valid, depth_valid; /* depth_valid lo decide el cierre de la lista */
} PortGarageView;
void port_gfx_publish_garage(const PortGarageView *view);
float port_gx_garage_widen(void);
#define PORT_GFX_TEX_MAPS 8    /* GX_TEXMAP0..7 */
#define PORT_GFX_TEX_COORDS 8  /* GX_TEXCOORD0..7 */

typedef struct PortGfxVertex {
    float pos[4];
    float nrm[3];
    float flags;                /* 4: debug view (ZOIDS_GFX_DEBUG) */
    unsigned char color[2][4];  /* rasterized channels COLOR0A0 and COLOR1A1 */
    float eye_z;                /* view-space depth (positive ahead), for fog */
    float tc[PORT_GFX_TEX_COORDS][3]; /* texture coordinates s, t, q (divided per pixel) */
    unsigned long long source;  /* CPU-only: untransformed vertex identity for frame matching */
    float paint_coord[3];       /* model-space position before GX joint transform */
} PortGfxVertex;

typedef struct PortGfxRawVertex {
    float pos[4], nrm[4];
    unsigned color[2];
    float uv[PORT_GFX_TEX_COORDS][4];
    int mtx, texmtx[PORT_GFX_TEX_COORDS];
    unsigned flags[4]; /* normal, color0, color1, tex-coordinate presence bits */
    unsigned long long source; /* CPU-only: preserve decoded vertex identity for frame matching */
} PortGfxRawVertex;

/* Compact, aligned input for the GPU transform/lighting vertex shader. */
typedef struct PortGfxGpuVertex {
    float pos[4];       /* xyz model position; w is the position-matrix index */
    float nrm[4];       /* xyz model normal; w encodes normal/color0/color1 presence bits */
    unsigned color[2];  /* packed RGBA8, identical to PortGfxRawVertex.color */
    unsigned texmtx[2];/* eight signed texmtx bytes; 0xff means use that texgen's row */
    float uv01[4];      /* uv0.xy, uv1.xy */
    float uv23[4];      /* uv2.xy, uv3.xy */
    float uv45[4];      /* uv4.xy, uv5.xy */
    float uv67[4];      /* uv6.xy, uv7.xy */
} PortGfxGpuVertex;

/* Float and integer arrays are vec4-aligned for std140; a shader block mirrors this layout. */
typedef struct PortGfxXform {
    float xf_mem[64][4], nrm_mtx[10][3][4];
    float post_mem[64][4], clip[4][4];
    float light[8][6][4]; /* color, attenuation a, k, position, direction */
    int channel[4][4], chan_count[4];
    float mat_color[2][4], amb_color[2][4];
    int texgen[8][4], used_coords[4]; /* used_coords[1]: GXSetNumTexGens count */
    float wide[4]; /* widescreen divide and clip-space anchor shift */
} PortGfxXform;

/* The TEV state is shared by native draws and ImGui's mirrored draws. */
#include "port_tev.h"

enum { PORT_GFX_LAYER_WORLD = 0, PORT_GFX_LAYER_2D = 1 };
/* what a draw is, for the renderer's own treatment (and replacement) of some kinds */
enum { PORT_GFX_KIND_DEFAULT = 0, PORT_GFX_KIND_PARTICLE = 1, PORT_GFX_KIND_EFFECT = 2,
       PORT_GFX_KIND_MOVIE = 3, PORT_GFX_KIND_STAGE = 4, PORT_GFX_KIND_ZOID = 5, PORT_GFX_KIND_PROJECTILE = 6 };

typedef struct PortGfxState {
    unsigned char cull;             /* GXCullMode: 0 none, 1 front, 2 back, 3 all */
    unsigned char z_compare, z_func, z_update;
    unsigned char blend_mode, blend_src, blend_dst; /* GXBlendMode, GXBlendFactor */
    unsigned char color_update, alpha_update;
    unsigned char layer;            /* PORT_GFX_LAYER_*: orthographic projection = 2D */
    unsigned char kind;             /* PORT_GFX_KIND_*, marked by the game code (port_gx_set_kind) */
    unsigned char wide;             /* widescreen: a full-width perspective view of the world, its x
                                       already divided by port_gfx_widen(); the rest stays 4:3 centered */
    unsigned short scissor[4];      /* left, top, width, height in EFB pixels */
    unsigned tex[PORT_GFX_TEX_MAPS]; /* bindings from port_gfx_texture by map, 0 = none */
    const PortGfxTev *tev;          /* copied by the renderer when it differs from the last */
    const void *owner_root;
    unsigned char perspective, display_list;
    unsigned char interp_cut;     /* a discontinuous world camera: snap the entire view */
    signed char shadow_cascade;  /* 0 normal, otherwise atlas cascade + 1 */
    signed char env_face;        /* 0 normal, otherwise cubemap face + 1 */
    signed char portrait;        /* 1: live garage portrait, 2: background precache portrait */
    /* Texture identity of the particle being drawn (port_gx_set_particle_tex):
       bank 0xFFFF means "not a particle texture". The renderer classifies the
       smoke groups with this, so it does not depend on the binding id or on a
       content hash that HD texture packs can change. */
    unsigned short particle_bank;
    unsigned char particle_group, particle_pose;
    unsigned short particle_seed;
    unsigned char particle_effect;
} PortGfxState;

/* widescreen: picture width over the 4:3 width (1 = original); fixed once the renderer starts */
float port_gfx_widen(void);

/* HUD anchoring: push the following draws that keep 4:3 pixels in the middle toward an edge of
   the wide picture (-1 left, 0 centre, +1 right), by the extra width on that side. Applies in
   decode_prim; reset to 0 in GXCopyDisp. */
void port_gx_set_anchor(int anchor);
int port_gx_exchange_anchor(int anchor);

/* primitive: GXPrimitive (0x80 quads ... 0xB8 points); vertices in GX order */
void port_gfx_draw(int primitive, const PortGfxVertex *v, int count, const PortGfxState *state);
/* Optional per-display-list range in the current frame's packed vertex stream.
   GX owns it and passes it only after validating the list and its input arrays. */
typedef struct PortGfxRawRange {
    unsigned epoch, first;
    int mtx;
} PortGfxRawRange;
unsigned port_gfx_triangle_vertices(int primitive, unsigned count);
void port_gfx_pack_triangles(int primitive, const PortGfxRawVertex *raw, int count, PortGfxGpuVertex *out);
void port_gfx_mesh_reset(void);
int port_gfx_mesh_reserve(unsigned count, unsigned *first);
PortGfxGpuVertex *port_gfx_mesh_vertices(unsigned first, unsigned count);
int port_gfx_draw_mesh(unsigned first, unsigned count, const PortGfxState *state,
                       const PortGfxXform *xform, unsigned long long source, unsigned gen);
void port_gfx_draw_raw(int primitive, const PortGfxRawVertex *v, int count,
                       const PortGfxState *state, const PortGfxXform *xform,
                       unsigned long long source, unsigned gen, PortGfxRawRange *range);
void port_gfx_vtx_cache_scene_reset(void);
int port_menu_capture_primitive(int primitive,const PortGfxVertex *v,int count,const PortGfxState *state);
int port_menu_capture_possible(void);
void port_gx_set_kind(unsigned kind);
unsigned port_gx_get_kind(void);
unsigned port_gx_exchange_kind(unsigned kind);
/* Mark the texture of the particle about to be drawn. bank 0xFFFF clears it. */
void port_gx_set_particle_tex(unsigned bank, unsigned tex_group, unsigned pose, unsigned seed, unsigned effect);
void port_gx_shadow_begin(int cascade, float min_extent_ndc);
void port_gx_shadow_end(void);
int port_gx_shadow_recording(void);
void port_gx_portrait_begin(void);
void port_gx_portrait_end(void);
void port_gx_portrait_precache_begin(void);
void port_gx_portrait_precache_end(void);
void port_gfx_portrait_set(int active);
void port_gfx_portrait_precache_hash(unsigned long long hash);
enum { PORT_ENV_FACES = 6, PORT_ENV_ALL_FACES = (1u << PORT_ENV_FACES) - 1u };
typedef struct PortEnvBasis { float fwd[3], up[3], right[3]; } PortEnvBasis;
extern const PortEnvBasis port_env_basis[PORT_ENV_FACES];
void port_gx_env_set(int face);
void port_gfx_env_set(int face);
void port_gfx_env_publish(unsigned generation);
int port_gfx_env_take_refresh_request(void);
void port_gfx_env_request_refresh(void);
int port_gfx_env_enabled(void);
void port_env_draw(void *camera, void *sky, void *lights, void *fog, int single);
void port_env_draw_credits(void *camera, void *lights, void *fog, void *scenery, void *terrain);
void port_env_draw_garage(void *camera, void *lights, void *root0, void *root1,
                           const float probe_xyz[3], unsigned asset_epoch, int moving, int pose_key);
void port_env_battle_end(void);
void port_garage_portrait_draw(void *camera, void *lights, void *root,
                               void *zoid_state);
void port_garage_portrait_precache_draw(void *camera, void *lights, void *root,
                                        void *zoid_state, unsigned long long hash);
void port_garage_portrait_bounds_begin(void *root, int owned);
void port_garage_portrait_bounds_end(void);
void port_garage_portrait_bounds_camera_end(void *camera);
void port_garage_portrait_bounds_frame_end(void);
void port_garage_portrait_bounds_vertex(void *joint, const float view_pos[3]);
#ifdef ENABLE_DEBUG_MENU
void port_garage_csm_draw(void *camera, void *lights, void *zoid_root,
                          const PortGarageView *view, const float floor_xyz[3],
                          float yaw);
#endif
int port_config_shadow_map_size(void);
float port_config_csm_distance(void);
float port_config_csm_lambda(void);
int port_config_csm_stagger(void);
#ifdef __ANDROID__
#endif
void port_gfx_shadow_set(int cascade);

/* textures (port/src/gfx_tex.c). A loaded GX texture as the texture unit sees it: data and
   palette point into game memory, in GameCube byte order. The host decodes, caches and
   uploads it, and returns a binding (texture + sampler) for PortGfxState.tex, 0 when the
   texture cannot be used (unknown format, no data). */
typedef struct PortGfxTexDesc {
    const void *data;
    unsigned fmt, width, height, levels;        /* GXTexFmt; levels >= 1 */
    const void *tlut;                           /* color-indexed formats */
    unsigned tlut_fmt, n_entries;
    unsigned char wrap_s, wrap_t;               /* GXTexWrapMode */
    unsigned char min_filter, mag_filter;       /* GXTexFilter */
    float min_lod, max_lod, lod_bias;
} PortGfxTexDesc;
unsigned port_gfx_texture(const PortGfxTexDesc *desc);
/* Marks the primitive being decoded as a world 3D draw at the upscaler's internal
   resolution (0 for 2D/HUD/menus, captures and render targets). Only mipmapped textures
   of world draws get the upscaler's negative LOD bias added to the game's bias. */
void port_gfx_tex_world(int world);
void port_gfx_textures_invalidate(void);        /* GXInvalidateTexAll: texel data may have changed */
void port_gfx_copy_disp(int clear);   /* the EFB becomes the displayed frame */
void port_vi_retrace(long long ticks); /* the retrace (port_ticks) the game's current frame started at */
unsigned port_vi_finish_step(unsigned start, int rendered);
/* GXCopyTex: the EFB region src (x, y, w, h in EFB pixels) as a texture of format fmt
   (GXTexFmt, copy formats included), halved by a box filter when box is set. The texels are
   not written back to dest: the copy stays on the GPU, and a texture loaded from dest (size
   bytes, which the caller has already filled) samples it while those bytes are unchanged. */
typedef struct PortGfxCopy {
    void *dest;
    unsigned size;
    unsigned short src[4];
    unsigned fmt;
    int box, clear;
} PortGfxCopy;
void port_gfx_copy_tex(const PortGfxCopy *copy);

/* the rectangle the displayed frame occupies in a w x h window (fitted to the picture's shape,
   centred, as the present functions draw it) */
void port_gfx_picture_rect(unsigned w, unsigned h, int *x, int *y, int *pw, int *ph);

/* output */
void port_vlog(const char *fmt, __builtin_va_list ap);
void port_log(const char *fmt, ...);
void port_stub_hit(const char *name);
_Noreturn void port_fatal(const char *fmt, ...);

#ifdef __cplusplus
}
#endif

#endif
