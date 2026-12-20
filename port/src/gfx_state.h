/* Private shared renderer state for gfx.c and gfx_compare.c. */
#ifndef ZOIDS_GFX_STATE_H
#define ZOIDS_GFX_STATE_H

#include "gfx_internal.h"
#include "port.h"
#include "port_debug.h"
#include "port_host.h"
#include "port_game.h"
#include "port_drift.h"
#include "port_ui_game.h"
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
#include "port_debug_menu_bridge.h"
#endif

/* Shared frame data used by gfx.c and the opt-in A/B diagnostics. */
enum {
    BLAST_LIMIT = 4,
    POST_BLAST = 212,
    POST_WRECKS = POST_BLAST + 4 * BLAST_LIMIT,
    POST_LOCAL_LIGHTS = POST_WRECKS + 4 * PORT_ZOID_GROUND_MAX,
    POST_FLOATS = POST_LOCAL_LIGHTS + 4,
    POST_VIEW = 4,
    POST_FOG_GATHER = 6,
    POST_FOG_RESOLVE = 7,
    POST_PROJECTION = 32,
    POST_VIEWPORT = 40,
    POST_FOG_DENSITY = 115,
    POST_FOG_GRID = 124,
    POST_FOG_TEMPORAL = 126,
    POST_PICTURE = 131,
    POST_AO_STRENGTH = 140,
    POST_AO_RADIUS = 141,
    POST_SCENE_SHADOW = 144,
    /* Froxel fog grid and slice range, stored in shader-side reserved fields
       of existing vec4 slots (see froxel_grid() in post.frag). */
    POST_FROXEL_X = 39,      /* projection1.w (reserved) */
    POST_FROXEL_Y = 120,     /* fog_eye_ground.x (reserved) */
    POST_FROXEL_Z = 121,     /* fog_eye_ground.y (reserved) */
    POST_FROXEL_TILES = 127, /* fog_grid.w (reserved) */
    POST_FROXEL_ZNEAR = 142, /* gtao.z (reserved) */
    POST_FROXEL_ZFAR = 143,  /* gtao.w (reserved) */
    /* Split A/B flag for ZOIDS_VOLFOG_FROXEL=split: sun_color.a, the only float
       of the post block that gfx.c never writes (the sun colour memcpy covers
       .rgb) and no shader reads; post.frag resolve_volfog() consults it. */
    POST_FROXEL_SPLIT = 139,
    /* Froxel segment history (post.frag froxel_prev_* / froxel_temporal). */
    POST_FROXEL_PREV = 148,          /* vec4[3]: world -> previous inject view */
    POST_FROXEL_PREV_PROJ0 = 160,
    POST_FROXEL_PREV_PROJ1 = 164,
    POST_FROXEL_PREV_VP0 = 168,
    POST_FROXEL_PREV_VP1 = 172,
    POST_FROXEL_PREV_SRC_RECT = 176,
    POST_FROXEL_TEMPORAL = 180,      /* jitter, history valid, prev zn, prev zf */
    /* Sky volumetric cloud shadow in the fog (post.frag fog_cloud_layer/cloud). */
    POST_FOG_CLOUD_LAYER = 184,      /* base height, top height, coverage, scale */
    POST_FOG_CLOUD = 188,            /* wind offset x/z, enabled, shell radius */
    /* Per-map ground dust: a second medium added to the froxel inject
       (post.frag dust_medium/dust_density/dust_scatter). */
    POST_DUST_COLOR = 192,           /* rgb, density (0 = off) */
    POST_DUST_SHAPE = 196,           /* ground y, height, wind speed, noise scale */
    POST_DUST_SIM = 200,             /* sim window min x, min z, 1/size, enabled */
    /* Kicked dust peak density, independent of the ambient term above
       (post.frag dust_density). 0 = no kicked dust. */
    POST_DUST_KICK = 204,            /* kicked density, kick ground y, y-valid flag,
                                        particle fog switch (ZOIDS_PARTICLE_FOG) */
    POST_SKY_STYLE = 208,            /* Golden Sunset blend */
    POST_SSGI = 209,
    POST_HEAT_HAZE = 210,
    POST_CLOUD_SHADE = 211
};
#define TEXT_CAP 512
#define PIC_CAP 2048

typedef struct FogHistoryKey {
    unsigned epoch, generation;
    int scene, stage, interpolate, source;
    long serial;
} FogHistoryKey;

typedef struct FogHistory {
    float uniform[POST_FLOATS];
    FogHistoryKey key;
    int valid, index;
} FogHistory;


/* EFB-to-texture copies of the frame, in order; each comes after batches [0, at) */
typedef struct Copy {
    unsigned at, text_at;
    GfxTexture *dst;
    float rect[4];          /* u0, v0, u1, v1 in the EFB */
    unsigned fmt, w, h;
    int box, clear, current_positions;
} Copy;

typedef struct Batch {
    PortPaintParams paint;
    int paint_pack;
    GfxTextureSamplerBinding paint_layers[PAINT_LAYERS];
    unsigned long long geometry;
    unsigned key;
    unsigned short scissor[4];
    unsigned first, count;
    unsigned tex[PORT_GFX_TEX_MAPS];
    unsigned tev; /* index in tevs */
    unsigned char layer, kind, wide, interp_cut;
    signed char shadow_cascade, env_face, portrait;
    unsigned char perspective;
    unsigned char explicit_menu_ui;
    unsigned char raw;
    unsigned char cached;
    /* Texture identity of the particle this batch came from
       (port_gx_set_particle_tex); bank 0xFFFF is not a particle. Compared by
       batch_same_draw so two smoke groups never merge into the last one. */
    unsigned short particle_bank;
    unsigned char particle_group, particle_pose;
    unsigned short particle_seed;
    unsigned char particle_effect;
    unsigned cache_offset; /* vertex index in the cache buffer (bound at offset 0), not bytes */
    /* Culled particles the game recorded with port_gfx_particle_ghost, kept in
       draw order so the half-resolution run grouping is the same as without
       the cull. ghost_head: eligible ghosts right after the batch above, up to
       the first ineligible one; ghost_break: an ineligible ghost occurred
       after the batch above; ghost_run: eligible ghosts right before this
       batch, after the last ineligible one. Ghosts draw nothing. */
    unsigned ghost_head, ghost_run;
    unsigned char ghost_break;
    unsigned xform;
    unsigned long long source;
    unsigned occurrence;
    unsigned prev_xform;
    char owner[64];
    int frame_side;
    float frame_clip[4];
} Batch;


typedef struct EnvCapture {
    unsigned generation, mask;
    struct { unsigned first, end; } face[PORT_ENV_FACES];
} EnvCapture;

typedef struct Frame {
    int scene_fade_generation;
    unsigned fog_history_epoch;
    float post_camera_view[3][4], post_camera_view_prev[3][4];
    float post_projection[7], post_viewport[6];
    float focus_distance;
    int post_camera_stage, post_camera_valid, has_post_camera_prev;
    float fog_inv_view[3][4];
    struct PortPicture pictures[PIC_CAP];
    struct PortShopBuy shop_buy;
    struct PortSaveTerminal save_terminal;
    struct PortEntryHud entry_hud;
    struct PortSettingZoids setting_zoids;
    struct PortDetailHud detail_hud;
    int npictures, generic_background;
    struct PortPictureDebug picture_debug;
    Batch *batches;
    unsigned nbatches, cap_batches;
    PortGfxXform *xforms;
    unsigned nxforms, cap_xforms;
    PortGfxXform *prev_xforms;
    unsigned nprev_xforms, cap_prev_xforms;
    PortGfxTev *tevs;
    unsigned ntevs, cap_tevs;
    GfxTextureSamplerBinding *binds; /* per batch, per map */
    unsigned cap_binds;
    Copy copies[64];
    unsigned ncopies, nverts, split;
    unsigned ghost_tail_head; /* eligible culled particles right after the last batch */
    EnvCapture env;
    unsigned portrait_first, portrait_end;
    int portrait_valid;
    unsigned long long portrait_hash;
    unsigned portrait_precache_first, portrait_precache_end;
    int portrait_precache_valid;
    unsigned long long portrait_precache_hash;
    int battle_scene;
#ifdef __ANDROID__
    int native_battle_hud;
#endif
    int loading_screen;
    PortBootProgress boot;
    PortGarageView garage;
    int ui_mark;
    struct PortTextRect ordered_text[TEXT_CAP];
    unsigned text_at[TEXT_CAP], ntext, ui_text_mark;
    GfxBuffer *vbuf, *pbuf, *raw_vbuf; /* vertices; previous positions; raw GPU-TL vertices */
    GfxTransfer *vt, *pt, *raw_vt;
    unsigned vcap, raw_vcap;
    int efb_clear;
    float clear_rgba[4];
    float fog[4]; /* start, end, near, far */
    unsigned fog_misc[4]; /* type and packed RGBA */
    float visor_emission;
    float fog_sun_dir[3], fog_sun_color[3], fog_wind_time;
    float volfog_density;
    int fog_camera_valid;
    float blasts[BLAST_LIMIT][4]; /* position, elapsed seconds */
    float fog_inv_view_prev[3][4];
    int has_fog_prev;
    PortZoidGroundFrame zoid_ground; /* active Zoid positions for the dust sim */
    PortZoidFootstepFrame zoid_footsteps; /* footstep dust events for the dust sim */
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    PortDbgRainFrame rain;
    DriftFrame drift;
    int rain_valid;
#endif
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    PortDbgSkyFrame sky;
    PortDbgSkyFrame sky_prev;
#endif
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    PortCsmFrame csm, csm_prev;
    int has_csm_prev;
#endif
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
    int has_sky_prev;
#endif
    long long t, t_prev;                /* port ticks of this frame's retrace and the previous frame's */
    long serial;                        /* 0: not ready (empty or being written) */
    int busy;                           /* being drawn by the window */
    unsigned vtx_cache_epoch;
} Frame;



/* gfx_compare.c / gfx.c: opt-in A/B replay diagnostics and their shared state. */
extern GfxDevice *gpu;
extern GfxTexture *disp;
extern _Atomic unsigned DISP_W, DISP_SHOWN_H;
extern long frames;
extern FogHistory fog_history, fog_pending;
extern int fog_pending_ready, fog_picture_has_history, fog_recording_picture;
extern unsigned env_valid_mask, env_generation;
extern long last_env_serial;
extern int env_ready;
extern int portrait_precache_rendered;
extern unsigned particle_half_frame, particle_half_runs, particle_half_batches;
extern int tev_spec_enabled;
extern unsigned long long tev_spec_batches, tev_general_batches;
extern int draw_merge_enabled;
extern unsigned long long draw_merge_batches, draw_merge_draws;
extern unsigned draw_merge_frame_count;
extern unsigned vtx_cache_replay_off;
extern int vtx_cache_enabled, vtx_cache_compare_enabled;
extern GfxBuffer *vtx_cache_buffer;
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
extern long last_shadow_serial;
extern unsigned atlas_valid_mask, atlas_generation;
extern float atlas_tile_clip[PORT_CSM_CASCADES][4][4];
extern unsigned atlas_tile_tick[PORT_CSM_CASCADES];
#endif
int draw_merge_blocked(void);
unsigned char *read_texture_rgba(GfxTexture *tex, unsigned w, unsigned h);
void save_texture(GfxTexture *tex, unsigned w, unsigned h, const char *suffix);
void vtx_cache_upload_raw_snapshot(Frame *f);
int farm_compare_enabled(void);
int farm_render_flags(void);
int farm_cache_matches(const Frame *f, int render_flags);
void render_frame(Frame *f, float alpha, GfxCmd *cmd);
void render_reused_frame(Frame *f, GfxCmd *cmd);
void tev_compare_capture(Frame *f);
void merge_compare_capture(Frame *f);
void vtx_compare_capture(Frame *f);
void farm_compare_capture(Frame *f);

/* gfx_capture.c: debug frame capture (BMP readback, --shot and debug-shot requests). */
extern _Atomic unsigned EFB_W, EFB_H, EFB_SHOWN_H;
extern GfxTexture *debug_velocity_tex;
extern unsigned debug_velocity_w, debug_velocity_h;
extern GfxTexture *debug_reactive_tex;
extern unsigned debug_reactive_w, debug_reactive_h;
int debug_velocity_enabled(void);
int debug_reactive_enabled(void);
extern SDL_Mutex *shot_lock;
extern Uint64 shot_generation;
extern int shot_pending, shot_result, requested_w, requested_h;
extern long ui_shot_frame;
extern Uint64 ui_shot_serial;
extern int ui_shot_pending, ui_shot_render;
extern GfxTexture *shot_copies[8];
extern unsigned shot_copy_size[8][2], nshot_copies;
void service_debug_shot(Uint64 rendered_generation);
void save_shot(void);

/* gfx_portrait.c: portrait PNG cache. */
extern GfxTexture *portrait_texture, *portrait_depth;
extern unsigned long long requested_portrait_hash;
int write_portrait_png_from(unsigned long long hash, GfxTexture *source);
int write_portrait_png(unsigned long long hash);

/* gfx_sky.c: procedural sky, cloud cache and its progressive bake. */
extern _Atomic float widen;
extern unsigned env_size;
extern long fogcloud_serial;
extern float fogcloud_base_h, fogcloud_top_h, fogcloud_coverage, fogcloud_scale, fogcloud_radius;
extern float fogcloud_wind_x, fogcloud_wind_z;
extern GfxTexture *fog_noise;
extern GfxSampler *fog_noise_sampler;
void norm3f(float v[3]);
typedef struct SunFrame SunFrame;
#if defined(ENABLE_DEBUG_MENU) || defined(ENABLE_ENHANCED_SKY)
extern GfxShader *sky_vs, *sky_fs;
extern GfxPipeline *sky_pipe, *sky_cube_pipe;
extern GfxPipeline *sky_bake_pipe, *sky_cached_pipe;
extern GfxPipeline *sky_cache_resolve_pipe;
extern GfxTexture *sky_cache[2];
extern int sky_cache_index;
extern GfxTexture *sky_phase_tex;
extern GfxSampler *sky_cache_sampler;
extern GfxSampler *sky_phase_sampler;
extern int sky_cache_has_content;
extern int sky_cache_ready;
GfxTextureCreateInfo sky_cache_info(void);
int sky_resize_cache(int quality);
void prepare_sky_cache(GfxCmd *cmd, const Frame *f);
void draw_procedural_sky(GfxCmd *cmd, GfxPass *pass,
                         const Frame *f, float alpha, int face, SunFrame *solar);
#endif


#endif /* ZOIDS_GFX_STATE_H */
