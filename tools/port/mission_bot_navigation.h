// Included only in the isolated live campaign test.
#include "ground_collision.h"

struct MissionNavigator {
    static constexpr int width = 384, count = width * width;
    unsigned char wall[count];
    int parent[count], queue[count];
    float step, goalX, goalZ;
    int nextPlan, previousTarget;

    int axis(float v) const {
        int i = int(v / step);
        return i < 1 ? 1 : i > width - 2 ? width - 2 : i;
    }
    int cell(float x, float z) const { return axis(x - grdcStartX) + width * axis(z - grdcStartZ); }
    void reset() {
        nextPlan = 0;
        step = 6;
        const float extents[] = {grdcEndX - grdcStartX, grdcEndZ - grdcStartZ};
        for (float extent : extents)
            if (extent > step * (width - 2))
                step = extent / (width - 2);
        for (int i = 0; i < count; ++i)
            wall[i] = i < width || i >= count - width || i % width == 0 || i % width == width - 1;
        for (int i = 0; i < grdcPn; ++i) {
            const GroundPolygon &face = grdcPolygon[i];
            const Vec3 &n = face.normal;
            if (!grdcMat[face.material].bits[0] || n.y * n.y > n.x * n.x + n.z * n.z)
                continue;
            float lo = 1e9f, hi = -1e9f;
            for (int j = 0; j < face.vertex_count; ++j) {
                float y = grdcVtx[face.vertices[j]].y;
                if (y < lo)
                    lo = y;
                if (y > hi)
                    hi = y;
            }
            if (hi - lo < 6)
                continue;
            for (int j = 0; j < face.vertex_count; ++j) {
                const Vec3 &a = grdcVtx[face.vertices[j]];
                const Vec3 &b = grdcVtx[face.vertices[(j + 1) % face.vertex_count]];
                float dx = b.x - a.x, dz = b.z - a.z;
                int steps = 1 + int(2 * sqrtf(dx * dx + dz * dz) / step);
                for (int k = 0; k <= steps; ++k)
                    wall[cell(a.x + dx * k / steps, a.z + dz * k / steps)] = 1;
            }
        }
    }
    // Flood from the player, retaining the nearest reachable point for solid targets.
    void plan(int start, int end) {
        for (int i = 0; i < count; ++i)
            parent[i] = -1;
        int best = start, score = count * 2, tail = 1;
        parent[start] = start;
        queue[0] = start;
        const int offsets[] = {1, -1, width, -width, width + 1, width - 1, -width + 1, -width - 1};
        for (int head = 0; head < tail; ++head) {
            int i = queue[head], x = i % width - end % width, z = i / width - end / width;
            if (x * x + z * z < score) {
                score = x * x + z * z;
                best = i;
            }
            if (!score)
                break;
            for (int d : offsets) {
                int j = i + d;
                if (wall[j] || parent[j] != -1)
                    continue;
                // Diagonal steps must clear both faces of the corner.
                if (d != 1 && d != -1 && d != width && d != -width) {
                    const int row = d > 0 ? width : -width;
                    if (wall[i + row] || wall[j - row])
                        continue;
                }
                parent[j] = i;
                queue[tail++] = j;
            }
        }
        int length = 0;
        for (int i = best; i != start; i = parent[i])
            queue[length++] = i;
        int wp = length ? queue[length > 6 ? length - 6 : 0] : start;
        goalX = grdcStartX + (wp % width + .5f) * step;
        goalZ = grdcStartZ + (wp / width + .5f) * step;
    }
    void steer(int tick, int id, float x, float z, float &dx, float &dz) {
        if (tick >= nextPlan || previousTarget != id) {
            plan(cell(x, z), cell(x + dx, z + dz));
            nextPlan = tick + 28;
            previousTarget = id;
        }
        float a = goalX - x, b = goalZ - z;
        if (a * a + b * b > step * step) {
            dx = a;
            dz = b;
        } else
            nextPlan = 0;
    }
};
