/* Offline synthetic fixture: no game, SDL, disc data, config or save access.
 * Compile with the game's headers/pc_compat.h, zoid_dump.c and game/mtx.c. */
#include "joint.h"
#include "dobj.h"
#include "gx_geometry.h"
#include "../game/zoid_dump.h"

extern int _putenv_s(const char *, const char *);
extern int puts(const char *);
extern void PSMTXIdentity(Mtx);
extern void PSMTXConcat(Mtx, Mtx, Mtx);
char vec_alloc_data[256], mtx_alloc_data[256];
void *HSD_ObjAlloc(void *data) { (void)data; return 0; }
void HSD_ObjFree(void *data, void *object) { (void)data; (void)object; }
void HSD_ObjAllocInit(void *data, unsigned size, unsigned alignment)
{ (void)data; (void)size; (void)alignment; }
void __assert(const char *file, unsigned line, const char *message)
{ (void)file; (void)line; (void)message; }
static int main_view = 1;
int port_gx_zoid_dump_view(void) { return main_view; }
void port_gx_flush(void) {}
void OSReport(const char *format, ...)
{
    (void)format;
}

static void triangle(unsigned slot)
{
    const float p[3][3] = {{1,0,0},{0,1,0},{0,0,1}};
    const float n[3] = {0.70710678f,0.70710678f,0};
    const float uv[3][2] = {{0,0},{1,0},{0,1}};
    int i;
    port_zoid_dump_primitive(GX_TRIANGLES);
    for (i = 0; i < 3; ++i) port_zoid_dump_vertex(p[i], n, uv[i], slot);
}

int main(int argc, char **argv)
{
    HSD_JObj root = {0}, child = {0}, sibling = {0}, outsider = {0};
    HSD_DObj d0 = {0}, d1 = {0};
    HSD_PObj rigid = {0}, shared = {0}, envelope = {0}, shape = {0};
    HSD_Envelope e0 = {0}, e1 = {0};
    HSD_SList list = {0};
    Mtx inverse_bind, a, b, world;
    const float p[3] = {1,0,0}, n[3] = {0,0,1}, uv[2] = {0.25f,0.75f};
    int i, r, c;
    if (argc != 2) return 2;
    _putenv_s("ZOIDS_DUMP_ZOID", argv[1]);
    root.child = &child;
    child.next = &sibling;
    child.parent = sibling.parent = &root;
    root.display_object = &d0;
    child.display_object = &d1;
    d0.pobj = &rigid;
    rigid.next = &shared;
    shared.u.jobj = &sibling;
    d1.pobj = &envelope;
    envelope.next = &shape;
    envelope.flags = 0x2000;
    shape.flags = 0x1000;
    envelope.u.envelope_list = &list;
    list.data = &e0;
    e0.next = &e1;
    e0.jobj = &child; e0.weight = 0.25f;
    e1.jobj = &sibling; e1.weight = 0.75f;
    PSMTXIdentity(root.matrix);
    root.matrix[0][0] = 2; root.matrix[1][1] = 3; root.matrix[0][3] = 10;
    PSMTXIdentity(child.matrix);
    child.matrix[1][3] = 20;
    PSMTXIdentity(sibling.matrix);
    sibling.matrix[2][3] = 30;
    for (i = 0; i < 4; ++i) port_zoid_dump_tick(&root, 34);
    port_zoid_dump_begin(&root, &d0, &rigid, 0);
    if (port_zoid_dump_active()) return 3;
    port_zoid_dump_tick(&root, 34);
    main_view = 0;
    port_zoid_dump_begin(&root, &d0, &rigid, 0);
    if (port_zoid_dump_active()) return 4;
    main_view = 1;
    port_zoid_dump_begin(&root, &d0, &rigid, 1u << 26);
    if (port_zoid_dump_active()) return 5;
    port_zoid_dump_begin(&outsider, &d0, &rigid, 0);
    if (port_zoid_dump_active()) return 6;
    port_zoid_dump_begin(&root, &d0, &rigid, 0);
    triangle(0);
    port_zoid_dump_end();
    port_zoid_dump_begin(&root, &d0, &rigid, 0);
    if (port_zoid_dump_active()) return 7;
    port_zoid_dump_begin(&root, &d0, &shared, 0);
    triangle(1);
    port_zoid_dump_end();
    /* Feed the weighted world palette exactly as the HSD envelope hook does. */
    PSMTXIdentity(inverse_bind);
    inverse_bind[0][3] = -4;
    PSMTXConcat(child.matrix, inverse_bind, a);
    PSMTXConcat(sibling.matrix, inverse_bind, b);
    for (r = 0; r < 3; ++r)
        for (c = 0; c < 4; ++c) world[r][c] = a[r][c]*0.25f + b[r][c]*0.75f;
    port_zoid_dump_begin(&child, &d1, &envelope, 0);
    port_zoid_dump_matrix(0, world);
    triangle(0);
    port_zoid_dump_end();
    port_zoid_dump_begin(&child, &d1, &shape, 0);
    port_zoid_dump_primitive(GX_QUADS);
    for (i = 0; i < 4; ++i) port_zoid_dump_vertex(p, n, uv, 0);
    port_zoid_dump_primitive(GX_TRIANGLESTRIP);
    for (i = 0; i < 4; ++i) port_zoid_dump_vertex(p, n, uv, 0);
    port_zoid_dump_primitive(GX_TRIANGLEFAN);
    for (i = 0; i < 4; ++i) port_zoid_dump_vertex(p, n, uv, 0);
    port_zoid_dump_end();
    port_zoid_dump_finish();
    port_zoid_dump_finish(); /* Idempotent; no double-close. */
    puts("synthetic export complete");
    return 0;
}
