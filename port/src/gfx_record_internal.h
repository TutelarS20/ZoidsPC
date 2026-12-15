#ifndef ZOIDS_GFX_RECORD_INTERNAL_H
#define ZOIDS_GFX_RECORD_INTERNAL_H

#include "gfx_state.h"

struct RawOccurrence { unsigned long long source; unsigned count; };
extern int efb_valid;
extern float clear_rgba[4];
extern Copy copies[64];
extern unsigned ncopies;
int batch_is_capture(const Batch *b);
extern PortGfxTev *tevs;
extern unsigned ntevs;
extern PortGfxVertex *verts;
extern unsigned nverts;
extern PortGfxGpuVertex *raw_verts;
extern unsigned nraw_verts;
extern unsigned raw_range_epoch;
void gfx_begin_raw_frame(void);
extern PortGfxXform *xforms;
extern unsigned nxforms, cap_xforms;
extern unsigned last_xform_gen;
extern struct RawOccurrence *raw_occurrence_table;
extern unsigned cap_raw_occurrence_table, nraw_occurrences;
extern Batch *batches;
extern unsigned nbatches;
extern unsigned ghost_head, ghost_run;
extern int ghost_break;
extern int ui_mark;
extern struct PortTextRect ordered_text[TEXT_CAP];
extern unsigned text_at[TEXT_CAP], ntext, ui_text_mark;
extern const char *menu_ui_owner;
extern int generic_on, generic_group, generic_sequence;
int batch_is_2d_ui(const Batch *b, unsigned i, unsigned split);
extern struct PortPicture pictures[PIC_CAP];
extern int npictures;
extern struct PortShopBuy recorded_shop_buy;
extern struct PortSaveTerminal recorded_save_terminal;
extern struct PortEntryHud recorded_entry_hud;
extern struct PortSettingZoids recorded_setting_zoids;
extern struct PortDetailHud recorded_detail_hud;
extern struct PortPictureDebug picture_debug;
extern int have_frame;
extern int pictures_occluded;
GfxTextureSamplerBinding sdl_tex_binding(unsigned binding);
void *grow(void *p, unsigned *cap, unsigned need, size_t size);

#endif
