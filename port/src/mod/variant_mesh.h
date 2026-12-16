#ifndef PORT_VARIANT_MESH_H
#define PORT_VARIANT_MESH_H
/* Little endian ZVM1/ZVM2. One rigid triangle stream per attachment, relative to an
   existing joint. Child ordinals avoid counting unrelated equipment subtrees. */
enum { VS_MESH_MAX = 12288, VS_MATERIAL_MAX = 32 };
typedef struct {
    unsigned width, height, cmpr;
    unsigned char *tiles;
} VsTexture;
typedef struct {
    unsigned end; /* exclusive vertex index */
    unsigned char rgb[3], metallic, roughness;
    const VsTexture *texture;
} VsMaterial;
typedef struct VsMesh {
    unsigned magic, base, count, depth;
    unsigned char path[32];
    float xyz[VS_MESH_MAX][3];
    float uv[VS_MESH_MAX][2];
    unsigned groups;
    VsMaterial materials[VS_MATERIAL_MAX];
    int salvo_part, salvo_count, replace;
    /* Optional vertical animation, in the attachment bone frame. */
    int vulcan_pod;
    float sockets[8][3];
    int has_pitch;
    float pitch[9]; /* pivot xyz, front centre xyz, half height/width, rest angle */
    unsigned char target[32], target_depth, object;
    struct VsMesh *next; /* runtime only */
} VsMesh;
struct HSD_JObj;
#ifdef __cplusplus
extern "C" {
#endif
void port_vs_pitch_matrix(struct HSD_JObj *bone, float out[3][4]);
void port_vs_display(int id, struct HSD_JObj *root, float view[3][4]);
unsigned long long port_vs_appearance(int id);
void port_mod_clear_vs_meshes(void);
const VsMesh *port_mod_mesh_slot(int index);
const VsMesh *port_vs_mesh(int id);
void port_vs_draw_mesh(int id, struct HSD_JObj *root, float view[3][4]);
#ifdef __cplusplus
}
#endif
#endif
