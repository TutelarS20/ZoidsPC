#ifndef PORT_PAINT_STYLE_H
#define PORT_PAINT_STYLE_H

/* Only visual values cross the network. Archive names, GPU pack indices,
   masks and preset names are local to each installation. */
enum { PAINT_OWNER_REMOTE = 3, PAINT_OWNER_COPY = 8, PAINT_MAX_COPIES = 30 };
struct GameSaveRecord;
int port_paint_hangar_owner(const struct GameSaveRecord *save, int slot);
int port_paint_battle_owner(int pilot);
/* 1 applied, 0 use native texture cycling, -1 could not save. */
void port_paint_cycle_label(const char *model, int owner, char label[48], unsigned char rgb[8][3]);
int port_paint_cycle_owned(const char *model, int variant, int owner);
unsigned long long port_paint_owner_hash(unsigned long long hash, const char *model, int owner);
typedef struct PaintStyle {
    unsigned char enabled;
    unsigned char color[8][4], rough[8], wear, logo;
    unsigned char visor[3], visor_mode; /* default, tint, off */
} PaintStyle;

const char *port_paint_model_for_type(int type);
unsigned long long port_paint_personal_hash(unsigned long long hash, const char *model);
void port_paint_base(const char *model, int variant, PaintStyle *style);
void port_paint_export(const char *model, PaintStyle *style);
void port_paint_seat(unsigned seat, const char *model, const PaintStyle *style);
void port_paint_remote(const char *model, const PaintStyle *style);

#endif
