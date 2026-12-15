/* Standalone collision regression; link the production queries to a synthetic grid. */
#include <assert.h>
#include <math.h>
#include <stdio.h>

#include "ground_collision.h"
#include "joint.h"
#include "../src/port_game.h"

static u16 wall_cell[] = {0, GROUND_POLYGON_NONE};
static u16 floor_cell[] = {1, 2, 3, GROUND_POLYGON_NONE};
static u16 *cell = wall_cell;
static int wall_in_middle_cell;
static Vec3 vertices[] = {
    {3, 0, -8}, {3, 8, -8}, {3, 8, 8}, {3, 0, 8},
    {-8, 0, -8}, {8, 0, -8}, {8, 0, 8}, {-8, 0, 8},
};
static GroundPolygon polygons[] = {
    {4, 0, 0, 0, {0, 1, 2, 3}, {1, 0, 0}, -3},
    {4, 0, 1, 0, {4, 5, 6, 7}, {0, 1, 0}, 0},
    {4, 0, 1, 0, {4, 5, 6, 7}, {0, 1, 0}, -10},
    {4, 1, 1, 0, {4, 5, 6, 7}, {0, 1, 0}, -8},
};
static GroundMask materials[] = {{{1, 0, 0, 0}}, {{0, 1, 0, 0}}};
static GroundColHeader header;
static Vec3 normals[] = {{1, 0, 0}, {0, 1, 0}};
Vec3 *grdcVtx = vertices;
GroundPolygon *grdcPolygon = polygons;
GroundMask *grdcMat = materials;
GroundColHeader *grdcCol = &header;
Vec3 *grdcNormal = normals;
int offShadow;
int port_game = PORT_GAME_BL;

extern f32 sColPtAll(Vec3 *start, Vec3 *end, GroundMask *mask);
extern f32 sColRealPt(Vec3 *start, Vec3 *end, GroundMask *mask);
extern s32 sLineSurface00(f32 edge_x, f32 edge_y, f32 offset_x, f32 offset_y);
extern f32 sLiner(f32 target, f32 current, f32 fraction);

f32 sColPt01n_vs3(Vec3 *start, Vec3 *end, u16 *indices, GroundMask *mask, u16 *polygon)
{
    (void)start;
    (void)end;
    (void)indices;
    (void)mask;
    (void)polygon;
    assert(!"Battle Legends must not dispatch to the VS III ray");
    return GROUND_NO_HIT;
}

u16 *sColPosTBL(Vec3 *point)
{
    if (wall_in_middle_cell)
        return point->x >= 2 && point->x < 4 ? wall_cell : NULL;
    return cell;
}

f64 __frsqrte(f64 value)
{
    return 1.0 / sqrt(value);
}

int main(void)
{
    HSD_JObj a = {0}, b = {0};
    GroundMask mask = {{3, 0, 0, 0}};
    Vec3 start = {-5, 4, 0};
    Vec3 end = {11, 4, 0};
    assert(sColPt(&start, &end, &mask) == 0.5f);
    assert(sColPtAll(&start, &end, &mask) == 0.5f);
    assert(sColRealPt(&start, &end, &mask) == 0.5f);
    GroundMask reversed = {{0, 0, 0, 0x1f}};
    assert(sColPtAll(&start, &end, &reversed) == GROUND_NO_HIT);
    assert(sColRealPt(&start, &end, &reversed) == GROUND_NO_HIT);

    /* Model the AI's forward and escape probes. The wall is in neither
       endpoint's cell; only the sampled ray should detect the obstruction. */
    wall_in_middle_cell = 1;
    GroundMask ai_mask = {{0x1f, 0, 0, 0}};
    Vec3 ahead = {11, 6, 0};
    Vec3 escape = {-5, 6, 16};
    assert(sColPt(&start, &ahead, &ai_mask) == GROUND_NO_HIT);
    assert(sColPtAll(&start, &ahead, &ai_mask) == 0.5f);
    assert(sColPtAll(&start, &escape, &ai_mask) == GROUND_NO_HIT);
    assert(sColRealPt(&start, &end, &ai_mask) == 0.5f);
    escape.y = start.y;
    assert(sColRealPt(&start, &escape, &ai_mask) == GROUND_NO_HIT);
    wall_in_middle_cell = 0;

    /* Both endpoints are on the same side. Rounding nz*z before adding x
       loses the start's positive distance and reports a hit at t=0. */
    GroundPolygon angled = polygons[0];
    angled.normal.z = 0x1.000002p0f;
    angled.plane_offset = 0;
    Vec3 near = {-0x1.000004p0f, 4, 0x1.000002p0f};
    Vec3 far = {0, 4, 2};
    assert(sColPt00(&near, &far, &angled, &mask) == GROUND_NO_HIT);

    /* Products that round to 1.0f but land on opposite sides of the edge. */
    assert(sLineSurface00(0x1.fffffep-1f, 1, 1, 0x1.000002p0f) == 1);
    assert(sLineSurface00(0x1.fffffcp-1f, 1, 1, 0x1.000002p0f) == 0);
    assert(sLiner(0x1p-23f, -1.0f, 0x1.fffffep-1f) == 0x1.fffffcp-25f);

    /* The joint layout differs on PC, but the ray must have the same endpoints. */
    a.matrix[0][3] = -5;
    a.matrix[1][3] = 4;
    b.matrix[0][3] = 11;
    b.matrix[1][3] = 4;
    assert(sColPtJobj(&a, &b, &mask) == 0.5f);
    assert(sColPtJobj(&b, &a, &mask) == 0.5f);
    b.matrix[0][3] = -2;
    assert(sColPtJobj(&a, &b, &mask) == GROUND_NO_HIT);
    assert(sColPtJobj(&a, 0, &mask) == GROUND_NO_HIT);

    /* Use the closest matching floor, retaining the first polygon on a tie. */
    cell = floor_cell;
    u16 polygon;
    Vec3 point = {0, 8, 0};
    assert(sColPosAndY(&point, &polygon, &mask) == 10 && polygon == 2);
    point.y = 5;
    assert(sColPosAndY(&point, &polygon, &mask) == 0 && polygon == 1);
    point.x = 10;
    assert(sColPosAndY(&point, &polygon, &mask) == 5 && polygon == GROUND_POLYGON_NONE);

    polygons[1].normal.x = 0x1.000002p0f;
    polygons[1].normal.z = -1.0f;
    Vec3 on_slope = {0x1.000002p0f, 0, 0x1.000004p0f};
    assert(sColGetPolyY(1, &on_slope) == -0x1p-46f);

    /* Just outside the first edge in XZ; rounding both products hides it. */
    polygons[1].vertex_count = 3;
    vertices[4] = (Vec3){0, 0, 0};
    vertices[5] = (Vec3){1, 0, 0x1.000002p0f};
    vertices[6] = (Vec3){0, 0, 2};
    Vec3 outside = {0x1.fffffep-1f, 0, 1};
    assert(sColPosPolygonON(&outside, 1) == 0);

    puts("collision query regressions passed");
    return 0;
}
