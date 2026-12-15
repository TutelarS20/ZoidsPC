"""Exercise the renderer's actual CPU matcher without SDL or game data.

Usage: python port/tests/interp_test.py --cc <host clang>
The C types and matching functions are extracted from production sources, not reimplemented.
"""
import argparse
from pathlib import Path
import subprocess
import sys
import tempfile

repo = Path(__file__).resolve().parents[2]
gfx = (repo / "port/src/gfx.c").read_text()
host = (repo / "port/include/port_host.h").read_text()
geom = (repo / "port/game/gx_geom.c").read_text()


def section(text, begin, end):
    return text[text.index(begin):text.index(end, text.index(begin))]


code = r"""
#include <assert.h>
#include <math.h>
#include <float.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define PORT_GFX_TEX_MAPS 8
#define PORT_GFX_TEX_COORDS 8
#define PORT_GFX_LAYER_WORLD 0
#define PORT_GFX_KIND_DEFAULT 0
"""
code += section(host, "typedef struct PortGfxVertex", "/* The TEV")
code += section(gfx, "typedef struct Batch", "/* the frame's TEV")
code += r"""
static PortGfxVertex vertices[12], *verts = vertices;
static Batch batches[4];
static unsigned nverts, nbatches;
static long frames;
static struct { int interpolate; } g_port = {1};
#define port_log(...) ((void)0)
static void *grow(void *p, unsigned *cap, unsigned n, size_t size) {
    if (n > *cap) { *cap = n; p = realloc(p, n * size); assert(p); }
    return p;
}
"""
code += section(gfx, "typedef struct LastBatch", "/* frame pacing:")
code += r"""
typedef unsigned u32;
typedef unsigned char u8;
typedef float f32;
typedef struct { float view_mtx[3][4]; } HSD_CObj;
static HSD_CObj *test_camera;
static HSD_CObj *HSD_CObjGetCurrent(void) { return test_camera; }
static float proj[4][4];
"""
code += section(geom, "static u32 camera_frame;", "/* inline data or an array element")
code += r"""
static void reset(unsigned n) {
    memset(vertices, 0, sizeof vertices);
    memset(batches, 0, sizeof batches);
    nbatches = n;
    nverts = n * 3;
    last_nb = 0;
    for (unsigned i = 0; i < n; i++) {
        batches[i].first = 3 * i;
        batches[i].count = 3;
        batches[i].geometry = i + 1;
        for (unsigned j = 0; j < 3; j++) {
            vertices[3*i+j].pos[0] = 10*i + j;
            vertices[3*i+j].pos[1] = j & 1;
            vertices[3*i+j].pos[2] = 0.5f;
            vertices[3*i+j].pos[3] = 10;
        }
    }
}
static int current(unsigned b) {
    for (unsigned j = batches[b].first; j < batches[b].first + batches[b].count; j++)
        if (memcmp(prevpos[j], vertices[j].pos, sizeof prevpos[j])) return 0;
    return 1;
}
static void move(float dx) {
    for (unsigned i = 0; i < nverts; i++) vertices[i].pos[0] += dx;
}
static void test_cameras(void) {
    HSD_CObj a = {{{1,0,0,0},{0,1,0,0},{0,0,1,0}}}, b = a;
    memset(camera_history, 0, sizeof camera_history);
    camera_frame = 100;
    proj[0][0] = proj[1][1] = 1;
    test_camera = &a;
    assert(camera_cut()); /* first view */
    camera_frame++; a.view_mtx[0][3] = 0.5f;
    assert(!camera_cut()); /* ordinary camera movement */
    assert(!camera_cut()); /* repeated primitives within the same view */
    a.view_mtx[0][3] += 0.1f;
    assert(camera_cut()); /* same camera reused for a different view in-frame */
    camera_frame++;
    assert(!camera_cut()); /* normal movement resumes */
    camera_frame++; a.view_mtx[0][3] += 100;
    assert(camera_cut()); /* translation cut */
    camera_frame++;
    a.view_mtx[0][0] = a.view_mtx[2][2] = 0;
    a.view_mtx[0][2] = 1; a.view_mtx[2][0] = -1;
    assert(camera_cut()); /* rotation cut */
    camera_frame++; proj[0][0] = proj[1][1] = 1.5f;
    assert(camera_cut()); /* lens cut */
    camera_frame++;
    assert(!camera_cut()); /* unchanged lens/pose */
    camera_frame++; test_camera = &b;
    assert(camera_cut()); /* another camera, even at the same viewport */
    test_camera = NULL;
    assert(camera_cut()); /* unknown camera must not interpolate a mixed view */
}
int main(void) {
    reset(1); match_previous(); move(0.1f); match_previous();
    assert(!current(0)); /* stable mesh interpolates */

    reset(1); match_previous(); move(0.1f);
    batches[0].geometry = 2; match_previous();
    assert(current(0)); /* same state/count, different mesh */

    reset(2); batches[1].geometry = batches[0].geometry;
    match_previous(); move(0.1f); match_previous();
    assert(current(0) && current(1)); /* ambiguous repeated instances */

    reset(1); batches[0].count = nverts = 6;
    for (unsigned i = 3; i < 6; i++) vertices[i] = vertices[i-3];
    match_previous(); move(0.1f);
    vertices[1].pos[0] += 100; match_previous();
    assert(current(0)); /* bad vertex missed by old first/middle/last sampling */

    reset(1);
    vertices[0].pos[3] = -0.1f;
    match_previous();
    vertices[0].pos[3] = 0.1f; move(0.01f); match_previous();
    assert(!current(0)); /* eye-plane crossing is valid in homogeneous space */

    reset(2);
    vertices[3] = vertices[0]; /* neighbouring triangles share an edge */
    vertices[4] = vertices[1];
    match_previous(); move(0.1f);
    batches[1].geometry = 99; match_previous();
    assert(current(0) && current(1)); /* unmatched neighbour: whole component falls back */

    reset(2);
    vertices[3] = vertices[0]; vertices[4] = vertices[1];
    match_previous(); move(0.1f); match_previous();
    assert(!current(0) && !current(1));
    assert(!memcmp(prevpos[0], prevpos[3], sizeof prevpos[0]));

    reset(1); batches[0].geometry = 0;
    match_previous(); move(0.1f); match_previous();
    assert(current(0)); /* transient immediate geometry has no reliable identity */

    reset(1); vertices[1].pos[0] = NAN;
    match_previous(); vertices[1].pos[0] = 1; move(0.1f); match_previous();
    assert(current(0)); /* nonfinite history must not reach mix() */

    reset(1); vertices[0].pos[3] = 0; vertices[2].pos[3] = 1000;
    match_previous(); move(5); match_previous();
    assert(!current(0)); /* large terrain spanning the eye plane uses a batch-wide bound */

    reset(2); match_previous();
    for (unsigned j = 0; j < 3; j++) {
        PortGfxVertex v = vertices[j];
        vertices[j] = vertices[3+j]; vertices[3+j] = v;
    }
    batches[0].geometry = 2; batches[1].geometry = 1;
    move(0.1f); match_previous();
    assert(!current(0) && !current(1));
    assert(prevpos[0][0] == 10 && prevpos[3][0] == 0); /* draw order is irrelevant */
    reset(1); match_previous(); move(0.1f); batches[0].scissor[0] = 5;
    match_previous(); assert(current(0)); /* another viewport is not the same draw */
    reset(2); batches[1].geometry = batches[0].geometry; match_previous();
    nbatches = 1; nverts = 3; move(0.1f); match_previous();
    assert(current(0)); /* an instance disappearing must not shift ordinal matches */
    reset(2); vertices[3] = vertices[0]; vertices[4] = vertices[1];
    vertices[3].pos[0] = 1e-7f; match_previous(); move(0.1f);
    vertices[3].pos[0] = vertices[0].pos[0]; match_previous();
    assert(!current(0) && !current(1));
    assert(!memcmp(prevpos[0], prevpos[3], sizeof prevpos[0]));
    reset(2); match_previous(); move(0.1f); batches[1].interp_cut = 1;
    match_previous(); assert(current(0) && current(1)); /* camera cuts are view-wide */
    test_cameras();
    puts("interpolation: 15 matcher + 11 camera regression cases passed");
    return 0;
}
"""

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--cc", default="clang")
args = parser.parse_args()
temp_root = Path(tempfile.gettempdir()) / "opencode"
with tempfile.TemporaryDirectory(prefix="zoids-interptest-", dir=temp_root if temp_root.is_dir() else None) as tmp:
    source = Path(tmp) / "interp.c"
    exe = Path(tmp) / "interp.exe"
    source.write_text(code)
    command = [args.cc, "-std=c11", "-O2", str(source), "-o", str(exe)]
    if sys.platform.startswith("linux"):
        command.append("-lm")
    subprocess.run(command, check=True)
    subprocess.run([str(exe)], check=True)
