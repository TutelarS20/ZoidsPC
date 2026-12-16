#ifndef PORT_PAINT_H
#define PORT_PAINT_H
#include <stddef.h>
#include <stdint.h>
#define PAINT_MAX_PACKS 96 /* the installed catalog exceeds 32, packs still load on demand */
#define PAINT_LAYERS 5
#define PAINT_PACK_AUTO (-3)
#define PAINT_PACK_EQUIPMENT (-4)
void port_paint_equipment_begin(int slot, const char *model, int owner, int mount);
void port_paint_equipment_end(void);
/* std140, copied into each recorded draw: no presentation-thread state lookup. */
typedef struct PortPaintParams {
    float color[8][4]; /* RGB normalized, metallic */
    float rough[2][4];
    float control[4]; /* wear, logo, texture-map bit mask, raw normals available */
    float visor[4]; /* RGB tint, mode: -1 off, 0 unset, 1 tint, 2 original colour */
    /* Lens UV geometry from the per-model table in paint.c, in reference
       atlas texels: (y_min, y_max, t_min, t_max), (x_min0, x_min1, x_max0,
       x_max1). A model without a verified lens keeps visor[3] = 0 and these
       at zero, so the shader never treats guessed UVs as a lens. */
    float visor_uv[2][4];
    float visor_mask_valid; /* 1.0 when paint_base.a holds a baked UV visor mask; 0.0 uses visor_uv fallback */
    float palette_row, palette_mode, reserved; /* v8 table offset and 0 legacy, 1 full, 2 tones, 3 flat */
} PortPaintParams;
void port_paint_set_gpu(int enabled);
int port_paint_gpu(void);
/* Per-draw identity context. owner: 0 = player 1, 1 = player 2, 2 = CPU.
   model is the zoid archive name ZoidColor loads (b02, a03, ...). */
void port_paint_set_instance_ex(int id, const char *model, int owner, float hp_ratio);
void port_paint_set_instance(int id, float hp_ratio); /* legacy: slot only */
void port_paint_clear_instance(void);
void port_paint_snapshot(PortPaintParams *params, int *pack);
int port_paint_apply_auto_visor(int pack, PortPaintParams *params);
/* Owner + model rules. spec is the same grammar as after "b02:" in ZOIDS_PAINT
   (preset/hex, metal, rough, wear, logo). Thread-safe latest-wins queue; the
   render thread applies it at the frame boundary (port_paint_update). Returns
   1 when queued, not when the pack has been validated. */
int port_paint_rule_set(int owner, const char *model, const char *spec);
int port_paint_rule_clear(int owner, const char *model);
void port_paint_rule_clear_all(void);
/* Effective owner/model rules, including environment overrides. Indices can
   change across updates. Returns a copy protected against concurrent edits. */
typedef struct PortPaintRuleInfo {
    int owner;
    char model[32];
    char spec[512];
} PortPaintRuleInfo;
unsigned port_paint_rules_count(void);
int port_paint_rules_get(unsigned index, PortPaintRuleInfo *info);
int port_paint_rule_set_persist(int owner, const char *model, const char *spec);
/* Queue file I/O on the paint update boundary. Results are logged there. */
int port_paint_save(void);
int port_paint_load(void);
/* Workshop functions run on the game thread. Only an explicit save edits rules. */
int port_paint_preview_select(const char *model, int variant, const char *preset, float rgb[8][3]);
void port_paint_preview_colors(const float rgb[8][3]);
int port_paint_preview_get_visor(float rgba[4]);
void port_paint_preview_set_visor(const float rgba[4]);
void port_paint_preview_scope(int enabled);
int port_paint_preview_owned(const char *model, int variant, const char *preset, float rgb[8][3], int owner);
void port_paint_preview_gear(unsigned colors[30], int write);
int port_paint_preview_save(const char *name);
/* Mask tuner support (workshop preview and debug menu). */
int port_paint_preview_set_lens(int enabled, const float rgb[3]);
int port_paint_preview_model(char *out, size_t cap);
int port_paint_preview_pack(void);
int port_paint_loaded_pack(const char *model); /* no load: -1 when not cached */
int port_paint_pack_visor_mask(int pack);
int port_paint_lens_builtin(const char *model, float uv[2][4]);
int port_paint_preset_name(unsigned index, char name[32]);
int port_paint_match(const void *cmpr, unsigned fmt, unsigned w, unsigned h, int *variant);
int port_paint_variant_colors(int pack, int variant, float out[8][3]);
const uint8_t *port_paint_layer(int pack, int layer);
const uint8_t *port_paint_palette_layer(int pack, int layer);
/* Optional source-skin decal layer. Caller owns the returned RGBA pixels. */
uint8_t *port_paint_variant_decal(int pack, int variant);
/* Game/recording-thread API. Set at a frame boundary; NULL/empty restores vanilla.
   CPU fallback observes generation and lazily reuploads composed textures.
   Native Vulkan keeps immutable pack textures; palette edits only change uniforms. */
int port_paint_set(const char *spec, int logo);
/* Thread-safe latest-wins request (e.g. debug server / future paint shop).
   The renderer applies it at end-frame; success here means queued, not loaded. */
int port_paint_request(const char *spec, int logo);
void port_paint_update(void);
unsigned port_paint_generation(void);
/* Match the original CMPR bytes, not a transient GX image pointer. */
const uint8_t *port_paint_texture(const void *cmpr, unsigned fmt, unsigned w, unsigned h);
void port_paint_shutdown(void);
#endif
