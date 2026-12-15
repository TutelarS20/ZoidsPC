#include "types.h"
#include "joint.h"
#include "dobj.h"
#include "gx_geometry.h"
#include "zoid_dump.h"
#include "zoid_affine.h"

/* zoids_game remaps free to the game's heap; these are host allocations. */
#undef free

extern char *getenv(const char *name);
extern void *fopen(const char *path, const char *mode);
extern int fprintf(void *file, const char *format, ...);
extern int fclose(void *file);
extern int ferror(void *file);
extern void *malloc(__SIZE_TYPE__ size);
extern void *realloc(void *ptr, __SIZE_TYPE__ size);
extern void free(void *ptr);
extern __SIZE_TYPE__ strlen(const char *text);
extern int strcmp(const char *a, const char *b);
extern int snprintf(char *dst, __SIZE_TYPE__ size, const char *format, ...);
extern u32 PSMTXInvXpose(Mtx source, Mtx destination);
extern void port_gx_flush(void);
extern void OSReport(const char *format, ...);
extern void PSMTXConcat(Mtx a, Mtx b, Mtx destination);
extern void HSD_MtxSRT(Mtx, Vec3 *, Vec3 *, Vec3 *, Vec3 *);
extern void HSD_MtxSRTQuat(Mtx, Vec3 *, Quaternion *, Vec3 *, Vec3 *);

static void *dump_file;
static int dump_index;
static HSD_JObj *dump_root;
static HSD_JObj **joints;
static int joint_count, zoid_type, armed, capturing, failed;
static void *obj_file, *skin_file;
static char *dump_path;
static unsigned vertex_count, face_count, group_count;
static int skin_first;
static HSD_PObj *current_pobj;
static int current_joint;
static unsigned primitive, primitive_vertices, primitive_base;
static f32 matrices[10][3][4], normal_matrices[10][3][4];
static unsigned matrix_mask;

typedef struct CapturedPart {
    HSD_JObj *joint;
    HSD_DObj *dobj;
    HSD_PObj *pobj;
} CapturedPart;
static CapturedPart *parts;
static int part_count;

enum { DUMP_POBJ_TYPE = 0x3000, DUMP_POBJ_ENVELOPE = 0x2000 };

static int joint_index(HSD_JObj *joint)
{
    int i;
    for (i = 0; i < joint_count; ++i)
        if (joints[i] == joint) return i;
    return -1;
}

static void collect_joints(HSD_JObj *joint)
{
    for (; joint; joint = joint->next) {
        joints[dump_index++] = joint;
        collect_joints(joint->child);
    }
}

static int count_joints(HSD_JObj *joint)
{
    int count = 0;
    while (joint) {
        ++count;
        count += count_joints(joint->child);
        joint = joint->next;
    }
    return count;
}

static void write_joints(HSD_JObj *joint, int parent, int *first)
{
    while (joint) {
        int index = dump_index++;
        int row, column;
        Mtx channels, expected;
        double local[3][4], inverse[3][4], parent_world[3][4], world[3][4];
        float error = 0;
        for (row=0; row<3; ++row) for (column=0; column<4; ++column) {
            world[row][column]=joint->matrix[row][column];
            if(joint->parent) parent_world[row][column]=joint->parent->matrix[row][column];
        }
        if (joint->parent) {
            if (!zoid_affine_inverse(parent_world, inverse)) {
                failed = 1;
                return;
            }
            zoid_affine_concat(inverse, world, local);
        } else {
            for (row=0; row<3; ++row)
                for (column=0; column<4; ++column)
                    local[row][column]=joint->matrix[row][column];
        }
        if (joint->flags & (1u << 17))
            HSD_MtxSRTQuat(channels, &joint->scale, (Quaternion *)joint->rotation,
                          &joint->translation, joint->parent ? joint->parent->scale_pointer : 0);
        else
            HSD_MtxSRT(channels, &joint->scale, (Vec3 *)joint->rotation,
                       &joint->translation, joint->parent ? joint->parent->scale_pointer : 0);
        if (joint->parent) PSMTXConcat(joint->parent->matrix, channels, expected);
        else for (row=0; row<3; ++row)
            for (column=0; column<4; ++column) expected[row][column]=channels[row][column];
        for (row=0; row<3; ++row) for (column=0; column<4; ++column) {
            float d=expected[row][column]-joint->matrix[row][column];
            if (d<0) d=-d;
            if (d>error) error=d;
        }
        if (!*first) fprintf(dump_file, ",\n");
        *first = 0;
        fprintf(dump_file,
                "{\"index\":%d,\"parent\":%d,\"name\":null,"
                "\"flags\":\"0x%08x\",\"rotation\":[%.9g,%.9g,%.9g],"
                "\"scale\":[%.9g,%.9g,%.9g],\"translation\":[%.9g,%.9g,%.9g],"
                "\"world_matrix\":[",
                index, parent, (unsigned)joint->flags,
                (double)joint->rotation[0], (double)joint->rotation[1],
                (double)joint->rotation[2],
                (double)joint->scale.x, (double)joint->scale.y, (double)joint->scale.z,
                (double)joint->translation.x, (double)joint->translation.y,
                (double)joint->translation.z);
        for (row = 0; row < 3; ++row) {
            if (row) fprintf(dump_file, ",");
            fprintf(dump_file, "[");
            for (column = 0; column < 4; ++column) {
                if (column) fprintf(dump_file, ",");
                fprintf(dump_file, "%.9g", (double)joint->matrix[row][column]);
            }
            fprintf(dump_file, "]");
        }
        fprintf(dump_file, "],\"procedural_matrix\":%s,\"world_overridden\":%s,\"channel_world_error\":%.9g,"
                "\"rotation_w\":%.9g,\"local_matrix\":[",
                (joint->flags & ((3u<<21) | (1u<<23))) || error > 0.0001f ? "true" : "false",
                error > 0.0001f ? "true" : "false", (double)error,
                (double)joint->rotation[3]);
        for (row=0; row<3; ++row) {
            fprintf(dump_file, "%s[", row ? "," : "");
            for (column=0; column<4; ++column)
                fprintf(dump_file, "%s%.17g", column ? "," : "", local[row][column]);
            fprintf(dump_file, "]");
        }
        fprintf(dump_file, "]}");
        write_joints(joint->child, index, first);
        joint = joint->next;
    }
}

void port_zoid_dump_tick(HSD_JObj *root, int type)
{
    static int checked;
    static int delay;
    static int done;
    if (done) return;
    if (!checked) {
        dump_path = getenv("ZOIDS_DUMP_ZOID");
        checked = 1;
        if (!dump_path || !*dump_path) {
            done = 1;
            return;
        }
    }
    if (!root) return;
    if (++delay < 5) return;
    done = 1;
    dump_root = root;
    zoid_type = type;
    joint_count = count_joints(root);
    joints = malloc((__SIZE_TYPE__)joint_count * sizeof(*joints));
    if (!joints) {
        OSReport("zoid dump: joint allocation failed\n");
        return;
    }
    dump_index = 0;
    collect_joints(root);
    armed = 1;
}

static void open_outputs(void)
{
    __SIZE_TYPE__ length = strlen(dump_path), stem = length;
    char *name = malloc(length + 16);
    if (!name) { failed = 1; return; }
    if (length >= 5 && !strcmp(dump_path + length - 5, ".json")) stem -= 5;
    snprintf(name, length + 16, "%.*s.obj", (int)stem, dump_path);
    obj_file = fopen(name, "wb");
    snprintf(name, length + 16, "%.*s.skin.json", (int)stem, dump_path);
    skin_file = fopen(name, "wb");
    free(name);
    dump_file = fopen(dump_path, "wb");
    if (!obj_file || !skin_file || !dump_file) {
        failed = 1;
        OSReport("zoid dump: could not open output set for %s\n", dump_path);
        return;
    }
    fprintf(obj_file, "# Zoid posed world-space mesh; game axes/units, no camera or axis conversion\n");
    fprintf(skin_file, "{\"space\":\"world\",\"vertex_index_base\":1,"
            "\"joint_index_base\":0,\"vertices\":[\n");
    skin_first = 1;
}

void port_zoid_dump_begin(HSD_JObj *joint, HSD_DObj *dobj,
                          HSD_PObj *pobj, unsigned render_mode)
{
    HSD_DObj *d;
    HSD_PObj *p;
    CapturedPart *grown;
    int i, di = 0, pi = 0, ji;
    capturing = 0;
    /* RENDER_SHADOW is defined locally by HSD's dobj.c as bit 26. */
    if (!armed || failed || (render_mode & (1u << 26)) || !port_gx_zoid_dump_view()) return;
    ji = joint_index(joint);
    if (ji < 0) return;
    for (d = joint->display_object; d && d != dobj; d = d->next) ++di;
    if (!d) return;
    for (p = d->pobj; p && p != pobj; p = p->next) ++pi;
    if (!p) return;
    for (i = 0; i < part_count; ++i)
        if (parts[i].joint == joint && parts[i].dobj == dobj && parts[i].pobj == pobj)
            return; /* Do not duplicate material/shadow/z-sort replay. */
    /* A preceding non-captured FIFO draw must not inherit the new PObj owner. */
    port_gx_flush();
    if (!obj_file) open_outputs();
    if (failed) return;
    grown = realloc(parts, (__SIZE_TYPE__)(part_count + 1) * sizeof(*parts));
    if (!grown) { failed = 1; return; }
    parts = grown;
    parts[part_count].joint = joint;
    parts[part_count].dobj = dobj;
    parts[part_count++].pobj = pobj;
    current_pobj = pobj;
    current_joint = ji;
    matrix_mask = 0;
    capturing = 1;
    ++group_count;
    fprintf(obj_file, "o j%d_d%d_p%d%s\ng j%d_d%d_p%d%s\n",
            ji, di, pi, (pobj->flags & DUMP_POBJ_TYPE) == DUMP_POBJ_ENVELOPE ? "_env" : "",
            ji, di, pi, (pobj->flags & DUMP_POBJ_TYPE) == DUMP_POBJ_ENVELOPE ? "_env" : "");
    if ((pobj->flags & DUMP_POBJ_TYPE) != DUMP_POBJ_ENVELOPE) {
        port_zoid_dump_matrix(0, joint->matrix);
        /* Type 0 can use a second rigid joint (GX position slot 1). */
        if (!(pobj->flags & DUMP_POBJ_TYPE) && pobj->u.jobj)
            port_zoid_dump_matrix(1, pobj->u.jobj->matrix);
    }
}

int port_zoid_dump_active(void) { return capturing; }

void port_zoid_dump_matrix(int slot, const float matrix[3][4])
{
    int r, c;
    if (!capturing || slot < 0 || slot >= 10) return;
    for (r = 0; r < 3; ++r)
        for (c = 0; c < 4; ++c) matrices[slot][r][c] = matrix[r][c];
    if (!PSMTXInvXpose(matrices[slot], normal_matrices[slot])) {
        failed = 1;
        OSReport("zoid dump: singular world matrix on joint %d slot %d\n", current_joint, slot);
    }
    matrix_mask |= 1u << slot;
}

void port_zoid_dump_primitive(unsigned prim)
{
    primitive = prim;
    primitive_vertices = 0;
    primitive_base = vertex_count + 1;
}

static void face(unsigned a, unsigned b, unsigned c)
{
    fprintf(obj_file, "f %u/%u/%u %u/%u/%u %u/%u/%u\n", a,a,a,b,b,b,c,c,c);
    ++face_count;
}

static void write_weights(unsigned slot)
{
    HSD_Envelope *env = 0;
    HSD_SList *list;
    int first = 1, index = current_joint;
    if ((current_pobj->flags & DUMP_POBJ_TYPE) == DUMP_POBJ_ENVELOPE) {
        unsigned i;
        for (i = 0, list = current_pobj->u.envelope_list; list && i < slot; ++i)
            list = list->next;
        if (list) env = list->data;
    } else if (!(current_pobj->flags & DUMP_POBJ_TYPE) && slot == 1 && current_pobj->u.jobj) {
        index = joint_index(current_pobj->u.jobj);
    }
    if (!skin_first) fprintf(skin_file, ",\n");
    skin_first = 0;
    fprintf(skin_file, "{\"vertex\":%u,\"owner\":%d,\"matrix_slot\":%u,\"joints\":[",
            vertex_count, current_joint, slot);
    if (env) {
        HSD_Envelope *e;
        for (e = env; e; e = e->next) {
            index = joint_index(e->jobj);
            if (index < 0) failed = 1;
            fprintf(skin_file, "%s%d", first ? "" : ",", index);
            first = 0;
            /* Match HSD's single-influence fast path. */
            if (env->weight >= 1.0f) break;
        }
    } else {
        if (index < 0) failed = 1;
        fprintf(skin_file, "%d", index);
    }
    fprintf(skin_file, "],\"weights\":[");
    first = 1;
    if (env) {
        HSD_Envelope *e;
        for (e = env; e; e = e->next) {
            fprintf(skin_file, "%s%.9g", first ? "" : ",",
                    env->weight >= 1.0f ? 1.0 : (double)e->weight);
            first = 0;
            if (env->weight >= 1.0f) break;
        }
    } else fprintf(skin_file, "1");
    fprintf(skin_file, "]}");
}

void port_zoid_dump_vertex(const float pos[3], const float normal[3],
                           const float uv[2], unsigned slot)
{
    f32 world[3], n[3], length;
    unsigned i, v;
    if (!capturing || failed) return;
    if (primitive != GX_TRIANGLES && primitive != GX_TRIANGLESTRIP &&
        primitive != GX_TRIANGLEFAN && primitive != GX_QUADS) return;
    if (slot >= 10 || !(matrix_mask & (1u << slot))) {
        OSReport("zoid dump: missing world matrix on joint %d slot %u\n", current_joint, slot);
        failed = 1;
        return;
    }
    for (i = 0; i < 3; ++i) {
        world[i] = matrices[slot][i][0]*pos[0] + matrices[slot][i][1]*pos[1] +
                   matrices[slot][i][2]*pos[2] + matrices[slot][i][3];
        n[i] = normal_matrices[slot][i][0]*normal[0] + normal_matrices[slot][i][1]*normal[1] +
               normal_matrices[slot][i][2]*normal[2];
    }
    length = __builtin_sqrtf(n[0]*n[0] + n[1]*n[1] + n[2]*n[2]);
    if (!(length > 0)) failed = 1;
    if (length > 0) for (i = 0; i < 3; ++i) n[i] /= length;
    for (i = 0; i < 3; ++i)
        if (!__builtin_isfinite(world[i]) || !__builtin_isfinite(n[i])) failed = 1;
    if (!__builtin_isfinite(uv[0]) || !__builtin_isfinite(uv[1])) failed = 1;
    if (failed) return;
    v = ++vertex_count;
    /* OBJ keeps corner vertices separate: no welding across UV/normal/skin seams. */
    fprintf(obj_file, "v %.9g %.9g %.9g\nvt %.9g %.9g\nvn %.9g %.9g %.9g\n",
            (double)world[0], (double)world[1], (double)world[2],
            (double)uv[0], (double)uv[1], (double)n[0], (double)n[1], (double)n[2]);
    write_weights(slot);
    ++primitive_vertices;
    if (primitive == GX_TRIANGLES && primitive_vertices % 3 == 0) face(v-2, v-1, v);
    if (primitive == GX_QUADS && primitive_vertices % 4 == 0) {
        face(v-3, v-2, v-1);
        face(v-3, v-1, v);
    }
    if (primitive_vertices >= 3) {
        if (primitive == GX_TRIANGLEFAN) face(primitive_base, v-1, v);
        if (primitive == GX_TRIANGLESTRIP) {
            if (primitive_vertices & 1) face(v-2, v-1, v);
            else face(v-1, v-2, v);
        }
    }
}

void port_zoid_dump_end(void)
{
    /* Shape animation uses deferred FIFO primitives; drain before changing owner. */
    if (capturing) port_gx_flush();
    capturing = 0;
}

void port_zoid_dump_finish(void)
{
    int first = 1, io_error = 0;
    if (!armed) return;
    armed = 0;
    capturing = 0;
    if (!dump_file && !failed) open_outputs();
    if (dump_file) {
        fprintf(dump_file, "{\"zoid_type\":%d,\"count\":%d,\"scene_motion\":\"%s\",\"joints\":[\n",
                zoid_type, joint_count, getenv("ZOIDS_SCENE_MOTION") ?
                getenv("ZOIDS_SCENE_MOTION") : "");
        dump_index = 0;
        write_joints(dump_root, -1, &first);
        fprintf(dump_file, "\n]}\n");
        io_error |= ferror(dump_file);
        io_error |= fclose(dump_file) != 0;
    }
    if (skin_file) {
        fprintf(skin_file, "\n],\"vertex_count\":%u,\"complete\":%s}\n", vertex_count,
                !failed && !io_error && face_count && !ferror(obj_file) &&
                !ferror(skin_file) ? "true" : "false");
        io_error |= ferror(skin_file);
        io_error |= fclose(skin_file) != 0;
    }
    if (obj_file) {
        io_error |= ferror(obj_file);
        io_error |= fclose(obj_file) != 0;
    }
    dump_file = 0;
    obj_file = skin_file = 0;
    free(joints);
    free(parts);
    joints = 0;
    parts = 0;
    OSReport("zoid dump: %s %d joints, %u groups, %u vertices, %u triangles: %s\n",
             failed || io_error || !face_count ? "FAILED (outputs may be partial):" : "wrote",
             joint_count, group_count, vertex_count, face_count, dump_path);
}
