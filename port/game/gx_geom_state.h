/* Shared state of the GX geometry port, split between gx_geom.c (pipe, decoding,
   emitting) and gx_api.c (the GX API entry points). Private to those two files. */
#ifndef PORT_GAME_GX_GEOM_STATE_H
#define PORT_GAME_GX_GEOM_STATE_H

typedef struct AttrFmt {
    u8 cnt, type, frac;
} AttrFmt;

typedef struct DlPrim {
    u32 offset, count, prim, fmt, source_offset;
    PortGfxRawRange range;
} DlPrim;
typedef struct DlEntry {
    const u8 *list;
    u32 nbytes, prim_count, arena_offset;
    u32 packed_offset, packed_count;
    int packed_matrix;
    u8 packed_ready;
    u64 key_hash, list_hash, fmt_hash;
    f32 mins[3], maxs[3];
    struct {
        const u8 *base;
        u32 offset, size;
        u64 hash;
    } arrays[26];
    u8 valid, used_fmt, uses_current_mtx;
} DlEntry;

typedef struct TexGen {
    u8 func, src, mtx, normalize, post;
} TexGen;

typedef struct Chan {
    u8 enable, amb_src, mat_src, diff_fn, attn_fn, light_mask;
} Chan;

typedef struct Light {
    f32 color[4]; /* 0..1 */
    f32 a[3], k[3], pos[3], dir[3];
} Light;

typedef struct Reader {
    const u8 *p, *end; /* bytes */
    u32 cell;          /* pipe cell, when p == 0 */
    s32 bad;
} Reader;

typedef struct GxPending {
    s32 active;
    u8 prim, fmt;
    u16 count;
    u32 start, end;   /* cells [start, end) */
} GxPending;

typedef struct GxIndexTrack {
    u32 min, max, size;
    u8 seen;
} GxIndexTrack;

#define PORT_GX_CELLS (1u << 20)
#define DL_CACHE_MAX_PRIMS 2048

extern unsigned long long gxt_xxh64(const void *data, unsigned long long len, unsigned long long seed);

extern u8 vcd[26];                 /* GXAttrType by GXAttr (0..25) */
extern AttrFmt vat[8][26];         /* by vertex format and attribute */
extern const u8 *arrays[26];
extern u8 strides[26];

extern u8 *dl_arena;
extern u32 dl_arena_used;
extern u32 dl_cache_entries, dl_cache_hits, dl_cache_misses, dl_cache_rebuilds;
extern DlEntry dl_build;
extern DlPrim dl_build_prims[DL_CACHE_MAX_PRIMS];
extern int dl_building, dl_build_valid;
extern GxIndexTrack *dl_index_track;

extern f32 xf_mem[64][4];
extern f32 post_mem[64][4];
extern f32 nrm_mtx[10][3][3];
extern TexGen texgen[8];
extern u8 num_texgens;
extern u32 cur_mtx;                /* matrix index 0..9 */
extern f32 proj[4][4];
extern u32 proj_type;
extern u8 layer_2d; /* port_gx_set_layer: the game marks its views of the world */
extern s8 shadow_cascade;
extern s8 env_face;
extern s8 portrait_capture;
extern u8 frame_has_world; /* this frame marked a view of the world (battles) */
extern u8 vn_layout;
extern u8 hud_full_width;
extern u8 edge_fill; /* perspective menu scenes: edge draws fill to the picture's sides */
extern u8 vn_bl_backdrop;
extern s32 anchor; /* port_gx_set_anchor: push 4:3-pixel draws to an edge (-1 left, 0 centre, +1 right) */

extern u8 line_width, point_size, line_tex_offset, point_tex_offset;
extern u8 line_offset_coords, point_offset_coords;
extern f32 proj_params[6];
extern f32 viewport[6];

extern PortGfxState pstate;
extern u8 gx_z_compare, gx_z_update;
extern struct PortTextRect *text_probe;

extern Chan chans[4];
extern u8 num_chans;
extern u8 amb_color[2][4];
extern u8 mat_color[2][4];
extern Light lights[8];

extern u32 cell_pos;
extern GxPending pending;

extern PortGfxRawVertex dl_raw_scratch[];
extern const u8 *dl_current_list;
extern int xform_dirty;
extern s32 warned_fmt;
extern u32 camera_frame;

void flush(void);
u32 rd(Reader *r, u32 size);
u32 vertex_cells(u32 fmt);
int capture_view(void);
void mark_xform_dirty(void);
void dl_raw_widen_rule(f32 *widen_out, f32 *shift_out, int *full_out);
int dl_arrays_match(const DlEntry *e);
u64 dl_format_hash(u8 mask);
u64 dl_hash(const void *data, u32 size, u64 seed);
void dl_cache_reset(void);
u64 dl_key_hash(void);
DlPrim *dl_prims(const DlEntry *e);
int dl_replay_mesh(DlEntry *entry, f32 widen, f32 shift);
DlEntry *dl_find(const u8 *list, u32 nbytes, u64 key);
void dl_cache_insert(const DlEntry *entry);
int prim_setup(Reader *r, u32 prim);
int prim_gpu_route(u32 prim, PortGfxRawVertex *raw, u32 count,
                  f32 raw_widen, f32 raw_shift, int raw_full, int preflight, PortGfxRawRange *range);
s32 decode_prim(Reader *r, u32 prim, u32 fmt, u32 count);

#endif
