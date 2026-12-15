#ifndef ZOIDS_PORT_GAME_ZOID_DUMP_H
#define ZOIDS_PORT_GAME_ZOID_DUMP_H

struct HSD_JObj;
struct HSD_DObj;
struct HSD_PObj;
void port_zoid_dump_tick(struct HSD_JObj *root, int type);
void port_zoid_dump_begin(struct HSD_JObj *joint, struct HSD_DObj *dobj,
                          struct HSD_PObj *pobj, unsigned render_mode);
void port_zoid_dump_end(void);
int port_zoid_dump_active(void);
void port_zoid_dump_matrix(int slot, const float matrix[3][4]);
void port_zoid_dump_primitive(unsigned primitive);
void port_zoid_dump_vertex(const float pos[3], const float normal[3],
                           const float uv[2], unsigned slot);
void port_zoid_dump_finish(void);
/* GX-side gate: exclude shadow maps, environment probes and 2D draws. */
int port_gx_zoid_dump_view(void);

#endif
