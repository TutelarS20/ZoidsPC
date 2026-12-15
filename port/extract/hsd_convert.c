/* HSD archive converter, driven by the schema generated from the decomp's HSD headers
   (hsd_schema.inc, see port/tools/gen_hsd_schema.py).

   Starting from the public roots, every object is converted once (memoized by source
   offset and type) into a new data section: struct fields byte-swapped and pointers
   widened to 8 bytes. Buffers behind non-struct pointers (vertices, display lists,
   pixels, keyframes, strings) are copied, byte-swapped by element size when the CPU reads
   them as numbers. Their extent is "up to the next pointer target", which is all the
   archive format records.

   Validation: the archive's relocation table lists every pointer slot in the source
   data. Each must be consumed exactly once by a schema pointer field; leftovers are
   reported with the struct type and offset they sit in, which pinpoints fields the
   schema does not describe. Null pointers are slots *not* in the relocation table (a
   relocated value of 0 is a pointer to offset 0). */
#include "hsd_convert.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct HsdField {
    const char *name;
    uint16_t off32, off64;
    uint8_t kind, elem;
    uint16_t count;
    int16_t type;
} HsdField;

typedef struct HsdType {
    const char *name;
    uint16_t size32, size64;
    uint8_t align64, is_union;
    uint16_t first, nfields;
} HsdType;

enum { F_SCALAR, F_STRUCT, F_PTR, F_PTRPTR, F_BLOB };

#include "hsd_schema.inc"

#define TAG_BLOB 0xFFFFu
#define TAG_PTRARRAY 0xFFFEu
#define COVER_BLOB (-1)
#define COVER_PTRARRAY (-2)

typedef struct Work { uint32_t src, dst; int type; uint32_t count; } Work;
typedef struct Cover { uint32_t src, len; int type; const char *owner, *field; } Cover; /* owner.field: who referenced it */
typedef struct Memo { uint64_t key; uint32_t dst; } Memo;

typedef struct Conv {
    const uint8_t *d;
    uint32_t dsize;
    uint8_t *slot;          /* per source word: 0 data, 1 pointer slot, 2 consumed */
    uint32_t *bounds;
    size_t nbounds;
    uint8_t *o;
    size_t olen, ocap;
    uint32_t *rel;
    size_t nrel, caprel;
    Memo *memo;
    size_t memocap, memon;
    Work *q;
    size_t qn, qcap;
    Cover *cov;
    size_t ncov, capcov;
    HsdResult *res;
} Conv;

/* ---- helpers ---------------------------------------------------------------------- */

static void *xrealloc(void *p, size_t n)
{
    void *r = realloc(p, n ? n : 1);
    if (!r) {
        fprintf(stderr, "out of memory\n");
        exit(2);
    }
    return r;
}

static void issue(Conv *c, const char *key, const char *fmt, ...)
{
    HsdResult *r = c->res;
    HsdIssue *is;
    va_list ap;
    if (r->nb_issues >= 4096)
        return;
    r->issues = xrealloc(r->issues, (r->nb_issues + 1) * sizeof *r->issues);
    is = &r->issues[r->nb_issues++];
    snprintf(is->key, sizeof is->key, "%s", key);
    va_start(ap, fmt);
    vsnprintf(is->detail, sizeof is->detail, fmt, ap);
    va_end(ap);
}

static uint32_t be32(Conv *c, uint32_t off)
{
    const uint8_t *p;
    if (off > c->dsize || c->dsize - off < 4) {
        issue(c, "read past end of data", "read32 at 0x%X (data 0x%X)", off, c->dsize);
        return 0;
    }
    p = c->d + off;
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

static uint16_t be16(Conv *c, uint32_t off)
{
    if (off > c->dsize || c->dsize - off < 2) {
        issue(c, "read past end of data", "read16 at 0x%X (data 0x%X)", off, c->dsize);
        return 0;
    }
    return (uint16_t)(c->d[off] << 8 | c->d[off + 1]);
}

static int is_slot(Conv *c, uint32_t off) { return (off & 3) == 0 && off < c->dsize && c->slot[off / 4] != 0; }

static void consume(Conv *c, uint32_t off, const char *what)
{
    if (c->slot[off / 4] == 2)
        issue(c, "pointer slot read twice", "slot 0x%X again as %s", off, what);
    c->slot[off / 4] = 2;
}

static uint32_t out_alloc(Conv *c, size_t size, size_t align)
{
    size_t at = (c->olen + align - 1) & ~(align - 1);
    if (at + size > c->ocap) {
        size_t cap = c->ocap ? c->ocap : 4096;
        while (cap < at + size)
            cap *= 2;
        c->o = xrealloc(c->o, cap);
        memset(c->o + c->ocap, 0, cap - c->ocap);
        c->ocap = cap;
    }
    c->olen = at + size;
    return (uint32_t)at;
}

static void out_ptr(Conv *c, uint32_t dst_slot, uint32_t target)
{
    uint64_t v = target;
    memcpy(c->o + dst_slot, &v, 8);
    if (c->nrel == c->caprel) {
        c->caprel = c->caprel ? c->caprel * 2 : 256;
        c->rel = xrealloc(c->rel, c->caprel * sizeof *c->rel);
    }
    c->rel[c->nrel++] = dst_slot;
}

static void copy_swapped(Conv *c, uint32_t dst, uint32_t src, size_t len, unsigned elem)
{
    uint8_t *o = c->o + dst;
    const uint8_t *s = c->d + src;
    size_t i, k;
    if (elem <= 1) {
        memcpy(o, s, len);
        return;
    }
    for (i = 0; i + elem <= len; i += elem)
        for (k = 0; k < elem; k++)
            o[i + k] = s[i + elem - 1 - k];
    memcpy(o + i, s + i, len - i); /* tail shorter than an element */
}

static size_t memo_slot(Conv *c, uint64_t key)
{
    size_t h = (size_t)((key * 0x9E3779B97F4A7C15ull) >> 20) & (c->memocap - 1);
    while (c->memo[h].key && c->memo[h].key != key)
        h = (h + 1) & (c->memocap - 1);
    return h;
}

static int memo_get(Conv *c, uint32_t src, unsigned tag, uint32_t *dst)
{
    uint64_t key = ((uint64_t)src << 16 | tag) + 1;
    size_t h;
    if (!c->memocap)
        return 0;
    h = memo_slot(c, key);
    if (!c->memo[h].key)
        return 0;
    *dst = c->memo[h].dst;
    return 1;
}

static void memo_put(Conv *c, uint32_t src, unsigned tag, uint32_t dst)
{
    uint64_t key = ((uint64_t)src << 16 | tag) + 1;
    size_t h;
    if ((c->memon + 1) * 2 > c->memocap) {
        Memo *old = c->memo;
        size_t oldcap = c->memocap, i;
        c->memocap = c->memocap ? c->memocap * 2 : 1024;
        c->memo = calloc(c->memocap, sizeof *c->memo);
        for (i = 0; i < oldcap; i++)
            if (old[i].key)
                c->memo[memo_slot(c, old[i].key)] = old[i];
        free(old);
    }
    h = memo_slot(c, key);
    c->memo[h].key = key;
    c->memo[h].dst = dst;
    c->memon++;
}

static void cover(Conv *c, uint32_t src, uint32_t len, int type, const char *owner, const char *field)
{
    if (c->ncov == c->capcov) {
        c->capcov = c->capcov ? c->capcov * 2 : 256;
        c->cov = xrealloc(c->cov, c->capcov * sizeof *c->cov);
    }
    c->cov[c->ncov].src = src;
    c->cov[c->ncov].len = len;
    c->cov[c->ncov].type = type;
    c->cov[c->ncov].owner = owner;
    c->cov[c->ncov].field = field;
    c->ncov++;
}

static uint32_t next_bound(Conv *c, uint32_t off)
{
    size_t lo = 0, hi = c->nbounds;
    while (lo < hi) {
        size_t mid = (lo + hi) / 2;
        if (c->bounds[mid] <= off)
            lo = mid + 1;
        else
            hi = mid;
    }
    return lo < c->nbounds ? c->bounds[lo] : c->dsize;
}

static const HsdField *field_named(int type, const char *name)
{
    const HsdType *t = &hsd_types[type];
    unsigned i;
    for (i = 0; i < t->nfields; i++)
        if (!strcmp(hsd_fields[t->first + i].name, name))
            return &hsd_fields[t->first + i];
    fprintf(stderr, "schema: %s has no field %s\n", t->name, name);
    exit(2);
}

/* ---- exact buffer sizes ------------------------------------------------------------------ */

/* bytes of a GX texture (GXGetTexBufferSize): 32-byte tiles of 8x8 (4 bpp), 8x4 (8 bpp) or
   4x4 (16 bpp) texels, RGBA8 64 bytes per 4x4 tile; levels mip levels */
static uint32_t gx_tex_size(uint32_t fmt, uint32_t w, uint32_t h, uint32_t levels)
{
    uint32_t bw, bh, bytes = 32, total = 0, l;
    switch (fmt) {
    case 0: case 8: case 14: bw = 8; bh = 8; break;   /* I4, C4, CMPR */
    case 1: case 2: case 9: bw = 8; bh = 4; break;    /* I8, IA4, C8 */
    case 3: case 4: case 5: case 10: bw = 4; bh = 4; break; /* IA8, RGB565, RGB5A3, C14X2 */
    case 6: bw = 4; bh = 4; bytes = 64; break;        /* RGBA8 */
    default: return 0;
    }
    for (l = 0; l < levels; l++) {
        total += ((w + bw - 1) / bw) * ((h + bh - 1) / bh) * bytes;
        w = w > 1 ? w / 2 : 1;
        h = h > 1 ? h / 2 : 1;
    }
    return total;
}

/* exact size of the buffer `field` of the struct at src points to, 0 = unknown (extent up to
   the next pointer target) */
static uint32_t blob_size(Conv *c, int type, uint32_t src, const HsdField *f)
{
    if (type == T_HSD_ImageDesc && !strcmp(f->name, "image_ptr")) {
        uint32_t w = be16(c, src + field_named(type, "width")->off32);
        uint32_t h = be16(c, src + field_named(type, "height")->off32);
        uint32_t fmt = be32(c, src + field_named(type, "format")->off32);
        uint32_t mip = be32(c, src + field_named(type, "mipmap")->off32);
        uint32_t maxlod_bits = be32(c, src + field_named(type, "maxLOD")->off32);
        float maxlod;
        memcpy(&maxlod, &maxlod_bits, 4);
        return gx_tex_size(fmt, w, h, mip ? (uint32_t)maxlod + 1 : 1);
    }
    return 0;
}

/* ---- object references -------------------------------------------------------------- */

static int check_target(Conv *c, uint32_t t, const char *what)
{
    if (t >= c->dsize) {
        issue(c, "pointer target past end of data", "%s -> 0x%X (data 0x%X)", what, t, c->dsize);
        return 0;
    }
    return 1;
}

/* number of elements in an array of `type` starting at src, for types stored as arrays */
static uint32_t array_count(Conv *c, int type, uint32_t src)
{
    uint32_t n = 1, sz = hsd_types[type].size32;
    if (type == T_HSD_VtxDescList) { /* terminated by attr == GX_VA_NULL (0xFF) */
        while (src + n * sz <= c->dsize && be32(c, src + (n - 1) * sz) != 0xFF)
            n++;
    } else if (type == T_HSD_EnvelopeDesc || type == T_HSD_RvalueList) { /* terminated by a null joint */
        uint32_t j = field_named(type, "joint")->off32;
        while (src + n * sz <= c->dsize && is_slot(c, src + (n - 1) * sz + j))
            n++;
    }
    return n;
}

static const HsdField *pick_member(Conv *c, int utype, uint32_t usrc, int ptype, uint32_t psrc);

/* source size of the object: for a union, the size of the member its data uses */
static uint32_t obj_size32(Conv *c, int type, uint32_t src)
{
    const HsdField *m;
    if (!hsd_types[type].is_union)
        return hsd_types[type].size32;
    m = pick_member(c, type, src, type, src);
    if (!m)
        return hsd_types[type].size32;
    return m->kind == F_STRUCT ? hsd_types[m->type].size32 : m->kind == F_SCALAR ? m->elem : 4u;
}

static uint32_t ref_struct(Conv *c, uint32_t src, int type, uint32_t count, const char *owner, const char *field)
{
    const HsdType *t = &hsd_types[type];
    uint32_t dst;
    size_t i;
    if (memo_get(c, src, (unsigned)type, &dst))
        return dst;
    /* a terminated array that is the tail of one converted already (vertex descriptor lists
       shared between polygons): point into the existing copy */
    if (count > 1)
        for (i = 0; i < c->ncov; i++) {
            const Cover *cv = &c->cov[i];
            if (cv->type == type && src > cv->src && src < cv->src + cv->len && (src - cv->src) % t->size32 == 0 &&
                memo_get(c, cv->src, (unsigned)type, &dst))
                return dst + (src - cv->src) / t->size32 * t->size64;
        }
    dst = out_alloc(c, (size_t)t->size64 * count, t->align64 < 8 ? 8 : t->align64);
    memo_put(c, src, (unsigned)type, dst);
    cover(c, src, count == 1 ? obj_size32(c, type, src) : t->size32 * count, type, owner, field);
    if (c->qn == c->qcap) {
        c->qcap = c->qcap ? c->qcap * 2 : 256;
        c->q = xrealloc(c->q, c->qcap * sizeof *c->q);
    }
    c->q[c->qn].src = src;
    c->q[c->qn].dst = dst;
    c->q[c->qn].type = type;
    c->q[c->qn].count = count;
    c->qn++;
    return dst;
}

static uint32_t ref_blob(Conv *c, uint32_t src, unsigned elem, const char *owner, const char *field, uint32_t exact)
{
    uint32_t dst, len;
    if (memo_get(c, src, TAG_BLOB, &dst))
        return dst;
    len = next_bound(c, src) - src;
    if (exact) {
        if (exact > c->dsize - src)
            issue(c, "buffer larger than the data", "%s.%s at 0x%X: 0x%X bytes", owner, field, src, exact);
        else
            len = exact;
    }
    dst = out_alloc(c, len, len >= 32 ? 32 : 8);
    memo_put(c, src, TAG_BLOB, dst);
    cover(c, src, len, COVER_BLOB, owner, field);
    copy_swapped(c, dst, src, len, elem);
    return dst;
}

/* array of pointers at src: `count` entries, or (count < 0) up to the first null entry.
   The output always gets a trailing null entry. */
static uint32_t ref_ptrarray(Conv *c, uint32_t src, int elem_type, unsigned blob_elem, int count, const char *owner,
                             const char *field, const char *what)
{
    uint32_t dst, n, i;
    if (memo_get(c, src, TAG_PTRARRAY, &dst))
        return dst;
    if (count >= 0) {
        n = (uint32_t)count;
    } else {
        n = 0;
        while (is_slot(c, src + n * 4))
            n++;
    }
    dst = out_alloc(c, (size_t)(n + 1) * 8, 8);
    memo_put(c, src, TAG_PTRARRAY, dst);
    cover(c, src, n * 4 + (count < 0 ? 4 : 0), COVER_PTRARRAY, owner, field);
    for (i = 0; i < n; i++) {
        uint32_t s = src + i * 4, t, d;
        if (!is_slot(c, s)) {
            if (be32(c, s) != 0)
                issue(c, "non-null entry not relocated in pointer array", "%s[%u] at 0x%X = 0x%X", what, i, s, be32(c, s));
            continue;
        }
        consume(c, s, what);
        t = be32(c, s);
        if (!check_target(c, t, what))
            continue;
        d = elem_type >= 0 ? ref_struct(c, t, elem_type, array_count(c, elem_type, t), "(pointer array)", field)
                           : ref_blob(c, t, blob_elem, "(pointer array)", field, 0);
        out_ptr(c, dst + i * 8, d);
    }
    return dst;
}

/* ---- unions --------------------------------------------------------------------------- */

/* member of a union to convert, chosen the way the HSD loaders read it; NULL = leave zero */
static const HsdField *pick_member(Conv *c, int utype, uint32_t usrc, int ptype, uint32_t psrc)
{
    const char *m = NULL;
    switch (utype) {
    case T_HSD_JObjDesc__u: {
        uint32_t flags = be32(c, psrc + field_named(ptype, "flags")->off32);
        m = flags & 0x4000 ? "spline" : flags & 0x20 ? "ptcl" : "dobjdesc"; /* JOBJ_SPLINE, JOBJ_PTCL */
        break;
    }
    case T_HSD_PObjDesc_u: {
        uint16_t type = be16(c, psrc + field_named(ptype, "flags")->off32) & 0x3000;
        m = type == 0x1000 ? "shape_set" : type == 0x2000 ? "envelope_p" : "joint";
        break;
    }
    case T_HSD_RObjDesc__u: {
        uint32_t type = be32(c, psrc + field_named(ptype, "flags")->off32) & 0x70000000;
        m = type == 0x00000000 ? "exp" : type == 0x10000000 ? "joint" : type == 0x20000000 ? "limit"
          : type == 0x30000000 ? "bcexp" : type == 0x40000000 ? "ik_hint" : NULL;
        break;
    }
    case T_HSD_LightDesc__u: {
        uint16_t flags = be16(c, psrc + field_named(ptype, "flags")->off32);
        uint16_t attn = be16(c, psrc + field_named(ptype, "attnflags")->off32);
        switch (flags & 3) { /* LOBJ_TYPE_MASK, as in HSD_LObjLoadDesc */
        case 2: m = attn & 1 ? "attn" : "point"; break;
        case 3: m = attn ? "attn" : "spot"; break;
        default: m = "p"; break;
        }
        break;
    }
    case T_HSD_CObjDesc: {
        uint16_t proj = be16(c, usrc + 6); /* common.projection_type */
        m = proj == 1 ? "perspective" : proj == 2 ? "frustum" : proj == 3 ? "ortho" : NULL;
        if (!m)
            m = "common";
        break;
    }
    default:
        issue(c, "union without a rule", "%s at 0x%X", hsd_types[utype].name, usrc);
        return NULL;
    }
    if (!m) {
        issue(c, "union member not determined", "%s at 0x%X", hsd_types[utype].name, usrc);
        return NULL;
    }
    {
        const HsdType *t = &hsd_types[utype];
        unsigned i;
        for (i = 0; i < t->nfields; i++)
            if (!strcmp(hsd_fields[t->first + i].name, m))
                return &hsd_fields[t->first + i];
    }
    issue(c, "union member missing from schema", "%s.%s", hsd_types[utype].name, m);
    return NULL;
}

/* count for pointer-array fields that store their length elsewhere; -1 = null-terminated */
static int ptrarray_count(Conv *c, int type, uint32_t src, const HsdField *f)
{
    if (type == T_HSD_TexAnim) {
        if (!strcmp(f->name, "imagetbl"))
            return be16(c, src + field_named(type, "n_imagetbl")->off32);
        if (!strcmp(f->name, "tluttbl"))
            return be16(c, src + field_named(type, "n_tluttbl")->off32);
    }
    return -1;
}

/* ---- struct conversion ------------------------------------------------------------------ */

static void convert_field(Conv *c, const HsdField *f, int type, uint32_t src, uint32_t dst, int ptype, uint32_t psrc);

static void convert_struct(Conv *c, int type, uint32_t src, uint32_t dst, int ptype, uint32_t psrc)
{
    const HsdType *t = &hsd_types[type];
    unsigned i;
    if (t->is_union) {
        const HsdField *f = pick_member(c, type, src, ptype, psrc);
        if (f)
            convert_field(c, f, type, src, dst, ptype, psrc);
        return;
    }
    for (i = 0; i < t->nfields; i++)
        convert_field(c, &hsd_fields[t->first + i], type, src, dst, type, src);
}

static void convert_field(Conv *c, const HsdField *f, int type, uint32_t src, uint32_t dst, int ptype, uint32_t psrc)
{
    char what[96];
    unsigned k;
    snprintf(what, sizeof what, "%s.%s", hsd_types[type].name, f->name);
    for (k = 0; k < f->count; k++) {
        switch (f->kind) {
        case F_SCALAR:
            copy_swapped(c, dst + f->off64 + k * f->elem, src + f->off32 + k * f->elem, f->elem, f->elem);
            break;
        case F_STRUCT: {
            const HsdType *st = &hsd_types[f->type];
            convert_struct(c, f->type, src + f->off32 + k * st->size32, dst + f->off64 + k * st->size64, ptype, psrc);
            break;
        }
        default: {
            uint32_t s = src + f->off32 + k * 4, d = dst + f->off64 + k * 8, t, target;
            if (!is_slot(c, s)) {
                if (be32(c, s) != 0)
                    issue(c, "non-null pointer not relocated", "%s at 0x%X = 0x%X", what, s, be32(c, s));
                break;
            }
            consume(c, s, what);
            t = be32(c, s);
            if (!check_target(c, t, what))
                break;
            if (f->kind == F_PTR)
                target = ref_struct(c, t, f->type, array_count(c, f->type, t), hsd_types[type].name, f->name);
            else if (f->kind == F_PTRPTR)
                target = ref_ptrarray(c, t, f->type, f->elem, ptrarray_count(c, type, src, f), hsd_types[type].name, f->name, what);
            else
                target = ref_blob(c, t, f->elem, hsd_types[type].name, f->name, blob_size(c, type, src, f));
            out_ptr(c, d, target);
            break;
        }
        }
    }
}

/* ---- driver --------------------------------------------------------------------------- */

static uint32_t rd32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }

int hsd_is_archive(const uint8_t *b, size_t n)
{
    uint64_t need;
    if (n < 0x20 || rd32(b) != n)
        return 0;
    need = 0x20ull + rd32(b + 4) + 4ull * rd32(b + 8) + 8ull * (rd32(b + 12) + (uint64_t)rd32(b + 16));
    return need <= n;
}

static int root_type(const char *name)
{
    size_t n = strlen(name);
    if (!strcmp(name, "scene_data"))
        return T_ModelAnimationTable;
    if (n > 6 && !strcmp(name + n - 6, "_joint"))
        return T_HSD_JObjDesc;
    if (n > 10 && !strcmp(name + n - 10, "_model_set"))
        return T_ModelAnimation;
    return -1;
}

static int cmp_u32(const void *a, const void *b)
{
    uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b;
    return x < y ? -1 : x > y;
}

static int cmp_cover(const void *a, const void *b)
{
    const Cover *x = a, *y = b;
    return x->src < y->src ? -1 : x->src > y->src ? 1 : (x->len > y->len ? -1 : x->len < y->len);
}

static void wr32(uint8_t *p, uint32_t v) { memcpy(p, &v, 4); }

void hsd_convert(const uint8_t *src, size_t n, HsdResult *res)
{
    Conv c;
    uint32_t dsize, nrel, npub, next, i;
    const uint8_t *relp, *pubp, *strp;
    uint32_t *pub_dst;
    size_t strsize, hdr = 0x20, at;
    memset(res, 0, sizeof *res);
    memset(&c, 0, sizeof c);
    c.res = res;
    if (!hsd_is_archive(src, n)) {
        issue(&c, "not an HSD archive", "size %zu", n);
        res->fatal = 1;
        return;
    }
    dsize = rd32(src + 4);
    nrel = rd32(src + 8);
    npub = rd32(src + 12);
    next = rd32(src + 16);
    relp = src + hdr + dsize;
    pubp = relp + 4 * nrel;
    strp = pubp + 8 * (npub + next);
    strsize = n - (size_t)(strp - src);
    res->nb_reloc_in = nrel;
    if (next) {
        issue(&c, "archive has external references (unsupported)", "%u externs", next);
        res->fatal = 1;
        return;
    }
    c.d = src + hdr;
    c.dsize = dsize;
    c.slot = calloc(dsize / 4 + 1, 1);
    c.bounds = malloc(sizeof(uint32_t) * (nrel + npub + 1));
    for (i = 0; i < nrel; i++) {
        uint32_t off = rd32(relp + 4 * i);
        if ((off & 3) || off + 4 > dsize) {
            issue(&c, "bad relocation entry", "reloc[%u] = 0x%X", i, off);
            continue;
        }
        c.slot[off / 4] = 1;
        c.bounds[c.nbounds++] = rd32(c.d + off);
    }
    for (i = 0; i < npub; i++)
        c.bounds[c.nbounds++] = rd32(pubp + 8 * i);
    qsort(c.bounds, c.nbounds, sizeof *c.bounds, cmp_u32);
    {
        size_t w = 0, r;
        for (r = 0; r < c.nbounds; r++)
            if (!w || c.bounds[w - 1] != c.bounds[r])
                c.bounds[w++] = c.bounds[r];
        c.nbounds = w;
    }

    pub_dst = calloc(npub + 1, sizeof *pub_dst);
    for (i = 0; i < npub; i++) {
        uint32_t off = rd32(pubp + 8 * i), sym = rd32(pubp + 8 * i + 4);
        const char *name = sym < strsize ? (const char *)strp + sym : "?";
        int t = root_type(name);
        if (t < 0) {
            issue(&c, "unknown root symbol", "%s", name);
            res->fatal = 1;
            continue;
        }
        if (check_target(&c, off, name))
            pub_dst[i] = ref_struct(&c, off, t, 1, "(root)", name);
    }
    /* breadth-first: ref_struct appends work while we walk the queue */
    for (i = 0; i < c.qn; i++) {
        Work w = c.q[i];
        const HsdType *t = &hsd_types[w.type];
        uint32_t k;
        for (k = 0; k < w.count; k++)
            convert_struct(&c, w.type, w.src + k * t->size32, w.dst + k * t->size64, w.type, w.src + k * t->size32);
    }

    /* dead data: regions (split at pointer targets and at the end of every converted object)
       that no pointer path from a root reaches. The exporter leaves such leftovers (unused
       animation trees, a copy of scene_data); the game cannot read them. */
    {
        size_t nb = c.nbounds, w = 0, r;
        c.bounds = xrealloc(c.bounds, sizeof(uint32_t) * (c.nbounds + c.ncov + 1));
        for (i = 0; i < c.ncov; i++)
            if (c.cov[i].src + c.cov[i].len < next_bound(&c, c.cov[i].src))
                c.bounds[nb++] = c.cov[i].src + c.cov[i].len;
        qsort(c.bounds, nb, sizeof *c.bounds, cmp_u32);
        for (r = 0; r < nb; r++)
            if (!w || c.bounds[w - 1] != c.bounds[r])
                c.bounds[w++] = c.bounds[r];
        c.nbounds = w;
    }
    {
        uint8_t *live = calloc(c.nbounds + 1, 1);
        uint32_t *stack = malloc(sizeof(uint32_t) * (c.nbounds + npub + 1));
        size_t sp = 0;
        for (i = 0; i < npub; i++)
            stack[sp++] = rd32(pubp + 8 * i);
        while (sp) {
            uint32_t a = stack[--sp], start, end, s;
            size_t lo = 0, hi = c.nbounds;
            while (lo < hi) { /* region index: last bound <= a */
                size_t mid = (lo + hi) / 2;
                if (c.bounds[mid] <= a)
                    lo = mid + 1;
                else
                    hi = mid;
            }
            if (lo == 0 || live[lo - 1])
                continue;
            live[lo - 1] = 1;
            start = c.bounds[lo - 1];
            end = lo < c.nbounds ? c.bounds[lo] : dsize;
            for (s = start & ~3u; s < end && s + 4 <= dsize; s += 4)
                if (c.slot[s / 4] && sp < c.nbounds + npub)
                    stack[sp++] = rd32(c.d + s);
        }
        for (i = 0; i < dsize / 4; i++) {
            size_t lo = 0, hi = c.nbounds;
            if (c.slot[i] != 1)
                continue;
            while (lo < hi) {
                size_t mid = (lo + hi) / 2;
                if (c.bounds[mid] <= i * 4)
                    lo = mid + 1;
                else
                    hi = mid;
            }
            if (lo == 0 || !live[lo - 1]) {
                c.slot[i] = 3; /* dead */
                res->dead++;
            }
        }
        /* the exporter also writes a copy of scene_data just before the real one */
        for (i = 0; i < npub; i++) {
            uint32_t r = rd32(pubp + 8 * i), k;
            const HsdType *rt = &hsd_types[T_ModelAnimationTable];
            if (r < rt->size32 || memcmp(c.d + r - rt->size32, c.d + r, rt->size32))
                continue;
            for (k = 0; k < rt->size32; k += 4)
                if (c.slot[(r - rt->size32 + k) / 4] == 1) {
                    c.slot[(r - rt->size32 + k) / 4] = 3;
                    res->dead++;
                }
        }
        /* guard: dead pointers right where an array ends would mean the array was cut short
           (a null entry in the middle, a wrong terminator); the scene_data copy is the only
           expected case */
        for (i = 0; i < c.ncov; i++) {
            const Cover *cv = &c.cov[i];
            uint32_t end = cv->src + cv->len, k, is_copy = 0;
            int array = cv->type == COVER_PTRARRAY || cv->type == T_HSD_VtxDescList || cv->type == T_HSD_EnvelopeDesc ||
                        cv->type == T_HSD_RvalueList;
            if (!array || end + 4 > dsize || c.slot[end / 4] != 3)
                continue;
            for (k = 0; k < npub; k++) {
                uint32_t r = rd32(pubp + 8 * k);
                if (end + hsd_types[T_ModelAnimationTable].size32 == r)
                    is_copy = 1;
            }
            if (!is_copy)
                issue(&c, "dead pointers right after an array (cut short?)", "%s.%s at 0x%X, ends 0x%X",
                      cv->owner, cv->field, cv->src, end);
        }
        free(live);
        free(stack);
    }

    /* every other source pointer must have been consumed */
    qsort(c.cov, c.ncov, sizeof *c.cov, cmp_cover);
    for (i = 0; i < nrel; i++) {
        uint32_t off = rd32(relp + 4 * i);
        size_t lo = 0, hi = c.ncov, best = (size_t)-1, j;
        if ((off & 3) || off + 4 > dsize || c.slot[off / 4] >= 2)
            continue;
        res->unexplained++;
        while (lo < hi) { /* last cover starting at or before off */
            size_t mid = (lo + hi) / 2;
            if (c.cov[mid].src <= off)
                lo = mid + 1;
            else
                hi = mid;
        }
        for (j = lo; j-- > 0 && j + 64 >= lo;)
            if (c.cov[j].src + c.cov[j].len > off) {
                best = j;
                break;
            }
        if (best == (size_t)-1) {
            /* not inside any converted object: say what precedes it, to spot undercounted arrays */
            char key[96];
            const char *prev = "start of data";
            uint32_t gap = off;
            res->unreachable++;
            if (lo > 0) {
                const Cover *pv = &c.cov[lo - 1];
                prev = pv->type == COVER_BLOB ? "(buffer)" : pv->type == COVER_PTRARRAY ? "(pointer array)" : hsd_types[pv->type].name;
                gap = off - (pv->src + pv->len);
                snprintf(key, sizeof key, "unreachable, %s after %s from %s.%s", gap < 16 ? "right" : gap < 256 ? "shortly" : "far",
                         prev, pv->owner, pv->field);
            } else {
                snprintf(key, sizeof key, "unreachable, before any object");
            }
            issue(&c, key, "slot 0x%X, gap 0x%X", off, gap);
            continue;
        }
        {
            char key[96];
            const Cover *cv = &c.cov[best];
            const char *tn = cv->type == COVER_BLOB ? "(buffer)" : cv->type == COVER_PTRARRAY ? "(pointer array)" : hsd_types[cv->type].name;
            uint32_t rel = cv->type >= 0 ? (off - cv->src) % hsd_types[cv->type].size32 : off - cv->src;
            if (cv->type < 0)
                snprintf(key, sizeof key, "pointer inside %s from %s.%s", tn, cv->owner, cv->field);
            else
                snprintf(key, sizeof key, "pointer at %s+0x%X not in schema", tn, rel);
            issue(&c, key, "slot 0x%X in %s at 0x%X", off, tn, cv->src);
        }
    }
    /* objects of different types must not overlap */
    for (i = 1; i < c.ncov; i++) {
        const Cover *a = &c.cov[i - 1], *b = &c.cov[i];
        if (b->src < a->src + a->len && a->type >= 0 && b->type >= 0 && a->type != b->type) {
            char key[96];
            snprintf(key, sizeof key, "overlap %s / %s", hsd_types[a->type].name, hsd_types[b->type].name);
            issue(&c, key, "0x%X+0x%X / 0x%X+0x%X", a->src, a->len, b->src, b->len);
        }
    }

    if (!res->fatal) {
        size_t data_size = (c.olen + 31) & ~(size_t)31, total;
        uint8_t *o;
        if (data_size > c.ocap) {
            c.o = xrealloc(c.o, data_size);
            memset(c.o + c.ocap, 0, data_size - c.ocap);
        }
        total = hdr + data_size + 4 * c.nrel + 8 * npub + strsize;
        o = calloc(1, total);
        wr32(o + 0x00, (uint32_t)total);
        wr32(o + 0x04, (uint32_t)data_size);
        wr32(o + 0x08, (uint32_t)c.nrel);
        wr32(o + 0x0C, npub);
        wr32(o + 0x10, 0);
        memcpy(o + 0x14, src + 0x14, 4);
        wr32(o + 0x18, HSD_PORT_MAGIC);
        wr32(o + 0x1C, HSD_PORT_VERSION);
        memcpy(o + hdr, c.o, c.olen);
        at = hdr + data_size;
        qsort(c.rel, c.nrel, sizeof *c.rel, cmp_u32);
        for (i = 0; i < c.nrel; i++, at += 4)
            wr32(o + at, c.rel[i]);
        for (i = 0; i < npub; i++, at += 8) {
            wr32(o + at, pub_dst[i]);
            wr32(o + at + 4, rd32(pubp + 8 * i + 4));
        }
        memcpy(o + at, strp, strsize);
        res->out = o;
        res->out_size = total;
        res->nb_reloc_out = (uint32_t)c.nrel;
    }
    free(pub_dst);
    free(c.slot);
    free(c.bounds);
    free(c.o);
    free(c.rel);
    free(c.memo);
    free(c.q);
    free(c.cov);
}

void hsd_result_free(HsdResult *res)
{
    free(res->out);
    free(res->issues);
    memset(res, 0, sizeof *res);
}
