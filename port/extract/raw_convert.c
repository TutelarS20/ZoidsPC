/* Non-HSD file converters (see raw_convert.h). The struct layouts are the game's, in
   include/ (named per format below); fields are swapped in place. */
#include "raw_convert.h"

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hsd_convert.h"

RawGame raw_game = RAW_GAME_BL;

typedef struct Ctx {
    unsigned char *buf;
    size_t size;
    char *err;
    size_t err_size;
    unsigned char *out; /* set by converters that rebuild the file */
    size_t out_size;
} Ctx;

static int fail(Ctx *c, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(c->err, c->err_size, fmt, ap);
    va_end(ap);
    return 0;
}

static uint32_t be32(const unsigned char *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
static uint16_t be16(const unsigned char *p) { return (uint16_t)(p[0] << 8 | p[1]); }

static void swap16(unsigned char *p, size_t count)
{
    for (size_t i = 0; i < count; i++, p += 2) {
        unsigned char t = p[0];
        p[0] = p[1];
        p[1] = t;
    }
}

static void swap32(unsigned char *p, size_t count)
{
    for (size_t i = 0; i < count; i++, p += 4) {
        unsigned char t0 = p[0], t1 = p[1];
        p[0] = p[3];
        p[1] = p[2];
        p[2] = t1;
        p[3] = t0;
    }
}

/* the range [off, off + count * elem) lies in the file */
static int in_file(Ctx *c, uint32_t off, size_t count, size_t elem, const char *what)
{
    if (off > c->size || count > (c->size - off) / (elem ? elem : 1))
        return fail(c, "%s out of file: offset 0x%X count %zu x %zu, file 0x%zX", what, off, count, elem, c->size);
    return 1;
}

static int has_ext(const char *rel, const char *ext)
{
    size_t n = strlen(rel), e = strlen(ext);
    if (n < e)
        return 0;
    for (size_t i = 0; i < e; i++) {
        char a = rel[n - e + i];
        if (a >= 'A' && a <= 'Z')
            a = (char)(a - 'A' + 'a');
        if (a != ext[i])
            return 0;
    }
    return 1;
}

/* ---- stage/stNN.xb: ground collision (GroundColHeader, include/ground_collision.h) ---- */
static int convert_xb(Ctx *c)
{
    unsigned char *h = c->buf;
    if (c->size < 0x5C)
        return fail(c, "shorter than the 0x5C header");
    uint32_t npoly = be16(h + 0x20), nvtx = be16(h + 0x22), nmat = be16(h + 0x24), nnrm = be16(h + 0x26);
    uint32_t divx = be16(h + 0x28), divz = be16(h + 0x2A);
    uint32_t opoly = be32(h + 0x40), ovtx = be32(h + 0x44), omat = be32(h + 0x48), onrm = be32(h + 0x4C);
    uint32_t od2 = be32(h + 0x50), oh2 = be32(h + 0x54), nh2 = be32(h + 0x58);
    if (!in_file(c, opoly, npoly, 32, "polygons") || !in_file(c, ovtx, nvtx, 12, "vertices") ||
        !in_file(c, omat, nmat, 4, "materials") || !in_file(c, onrm, nnrm, 12, "normals") ||
        !in_file(c, od2, (size_t)divx * divz, 4, "grid") || !in_file(c, oh2, nh2, 2, "polygon lists"))
        return 0;
    /* sanity: grid cells point into the lists, polygons into vertices */
    for (uint32_t i = 0; i < divx * divz; i++) {
        uint32_t v = be32(h + od2 + 4 * i);
        if (v != 0xFFFFFFFFu && v >= nh2)
            return fail(c, "grid cell %u -> list entry %u of %u", i, v, nh2);
    }
    for (uint32_t i = 0; i < npoly; i++) {
        unsigned char *p = h + opoly + 32 * i;
        uint32_t n = be16(p);
        if (n > 4)
            return fail(c, "polygon %u has %u vertices", i, n);
        for (uint32_t k = 0; k < n; k++)
            if (be16(p + 8 + 2 * k) >= nvtx)
                return fail(c, "polygon %u vertex %u out of %u", i, be16(p + 8 + 2 * k), nvtx);
    }
    swap16(h + 0x20, 6);
    swap32(h + 0x30, 11); /* start/diff x z, then the 7 offsets/counts */
    for (uint32_t i = 0; i < npoly; i++) {
        unsigned char *p = h + opoly + 32 * i;
        swap16(p, 8);       /* vertex_count material normal_index reserved vertices[4] */
        swap32(p + 16, 4);  /* normal, plane_offset */
    }
    swap32(h + ovtx, (size_t)nvtx * 3);
    /* materials: GroundMask, 4 bytes, no swap */
    swap32(h + onrm, (size_t)nnrm * 3);
    swap32(h + od2, (size_t)divx * divz);
    swap16(h + oh2, nh2);
    return 1;
}

static void put32(unsigned char *p, uint32_t v) { memcpy(p, &v, 4); }

/* ---- .mg under menu/map_info_dat: mission / battle setup, read into mgI (0x321C bytes) ----
   No single struct in the decomp; the layout comes from its views (MgI3, MapInfoV2,
   MapUnitV2, MapGeneV2, ZoidInfo* in zoid.cpp, MapObjRec3, ttl_main offsets) and was checked
   against all files with port/tools/word_stats.py. Text and fields nobody reads stay raw.
     0x0000 header text (farm, title, victory text)
     0x012C units[18] x 0x24C: name, s32 kind @0x20, text, s32 x/heading/z @0xB0,
            bytes @0xBC, ZoidInfo @0xC0, text @0x114
     0x2A84 mode text, s32[13] @0x2AA4 (kind, condition, ..., stage @0x2AD4), bytes @0x2AD8
     0x2C6C genes[10] x 0x68: bytes, ZoidInfo @4, s32 x z frames count @0x58
     0x307C s16[11] (target id, health, kills, x, z, radius, type, time, hold x z radius), s8
   VS III appends 0xE4 bytes at 0x321C: bytes @0x321C, s32 flags x z @0x322C (getWarn),
   s32 height / flight limits @0x3248 (calcHigh, zdAI_setHigh); some files stop early */
static void swap_zoid_info(unsigned char *p) /* ZoidInfo (zoid.cpp), 0x51 bytes */
{
    swap32(p, 1);         /* type */
    swap16(p + 0x04, 4);  /* additional_parts[3], health_bonus */
    swap16(p + 0x18, 20); /* weapon_slots[10], weapon_parts[10] */
    swap16(p + 0x4A, 1);  /* option; then bytes (weapon colours, code, colour, person) */
}

static int convert_mg(Ctx *c)
{
    unsigned char *h = c->buf;
    if (raw_game == RAW_GAME_VS3) {
        /* the disc also keeps old-format copies (menu/map_info_dat/m_back/), 0x321C/0x3218;
           they only get the swaps below, the tail words are skipped by their size checks */
        if ((c->size < 0x3248 || c->size > 0x3300) && c->size != 0x321C && c->size != 0x3218)
            return fail(c, "size 0x%zX, expected 0x3248..0x3300, or 0x321C/0x3218 (old format)",
                        c->size);
    } else if (c->size != 0x321C && c->size != 0x3218) {
        return fail(c, "size 0x%zX, expected 0x321C", c->size);
    }
    for (int i = 0; i < 18; i++) {
        unsigned char *u = h + 0x12C + 0x24C * i;
        swap32(u + 0x20, 1);
        swap32(u + 0xB0, 3);
        swap_zoid_info(u + 0xC0);
    }
    swap32(h + 0x2AA4, 13);
    for (int i = 0; i < 10; i++) {
        unsigned char *g = h + 0x2C6C + 0x68 * i;
        swap_zoid_info(g + 0x04);
        swap32(g + 0x58, 4);
    }
    swap16(h + 0x307C, 11);
    if (raw_game == RAW_GAME_VS3) { /* the tail words, each only when it fits */
        if (c->size >= 0x3238)
            swap32(h + 0x322C, 3); /* flags, x, z (getWarn) */
        if (c->size >= 0x3258)
            swap32(h + 0x3248, 4); /* height / flight limits (calcHigh, zdAI_setHigh) */
    }
    return 1;
}

/* ---- effect/ef.b, missile/am.b: packs of HSD archives (binB2.c) ----
   u32 count, u32 (copy of count), then {u32 offset, u32 size} per entry (offset 0 = empty).
   Each archive is converted, so the pack is rebuilt with new offsets, 32-byte aligned. */
static int convert_b(Ctx *c)
{
    unsigned char *h = c->buf;
    if (c->size < 8)
        return fail(c, "no header");
    uint32_t count = be32(h);
    if (!in_file(c, 8, count, 8, "entries"))
        return 0;
    size_t head = 8 + (size_t)count * 8, cap = 0, len = (head + 31) & ~(size_t)31;
    unsigned char *out = NULL;
    for (int pass = 0; pass < 2; pass++) {
        if (pass == 1) {
            cap = len;
            out = calloc(1, cap);
            if (!out)
                return fail(c, "out of memory");
            put32(out, count);
            put32(out + 4, be32(h + 4));
            len = (head + 31) & ~(size_t)31;
        }
        for (uint32_t i = 0; i < count; i++) {
            uint32_t off = be32(h + 8 + 8 * i), sz = be32(h + 12 + 8 * i);
            if (off == 0)
                continue;
            if (!in_file(c, off, sz, 1, "archive")) {
                free(out);
                return 0;
            }
            if (!hsd_is_archive(h + off, sz)) {
                free(out);
                return fail(c, "entry %u is not an HSD archive", i);
            }
            HsdResult r;
            hsd_convert(h + off, sz, &r);
            if (!r.out || r.nb_issues) {
                fail(c, "entry %u: %s", i, r.nb_issues ? r.issues[0].detail : "conversion failed");
                hsd_result_free(&r);
                free(out);
                return 0;
            }
            if (pass == 1) {
                memcpy(out + len, r.out, r.out_size);
                put32(out + 8 + 8 * i, (uint32_t)len);
                put32(out + 12 + 8 * i, (uint32_t)r.out_size);
            }
            len = (len + r.out_size + 31) & ~(size_t)31;
            hsd_result_free(&r);
        }
    }
    c->out = out;
    c->out_size = len;
    return 1;
}

/* ---- .cam under zoid/mdp: camera mounts, CameraMountInfo[20] (include/zoid.h) then s32 settings
   up to 0x164 (zoid.cpp ZoidInit_, ZoidCtl3); all s32 ---- */
static int convert_all_s32(Ctx *c)
{
    if (c->size % 4)
        return fail(c, "size 0x%zX is not a multiple of 4", c->size);
    swap32(c->buf, c->size / 4);
    return 1;
}

/* ---- etc/n_*.dat: the game's master tables (Tea_zoiddat, Tea_partsdat, ...), arrays of
   fixed records; the swap layout is generated from every struct view in the decomp ---- */
typedef struct RawField {
    unsigned short offset, width, count;
} RawField;

#include "raw_tables.inc"

typedef struct RawTable {
    const char *path; /* as the game loads it, case-insensitive; one "*" matches digits */
    const RawField *fields;
    size_t nfields, record;
} RawTable;

#define TABLE(prefix, f, rec) {prefix, f, sizeof f / sizeof f[0], rec}
static const RawTable tables[] = {
    TABLE("etc/n_zoid.dat", zoid_fields, 0x7FC),    TABLE("etc/n_parts.dat", part_fields, 0x124),
    TABLE("etc/n_bullet.dat", bullet_fields, 0x4C), TABLE("etc/n_person.dat", person_fields, 0x68),
    TABLE("etc/n_effect.dat", effect_fields, 0x1A), TABLE("etc/ai/ai_*.dat", ai_fields, 0x148),
    TABLE("etc/ai/relay_*.dat", relay_fields, 0x194),
    /* whole files of s16: mission demo scripts (Tea_demomsg, s16[11] records), menu BGM per
       screen (ttl_main.cpp sReadLenPtr "menu/bgm.dat"), preview sound effects (yokoSeTBL) */
    TABLE("etc/demo/demo_*.bin", s16_fields, 2),   TABLE("etc/demo_us/demo_*.bin", s16_fields, 2),
    TABLE("menu/bgm.dat", s16_fields, 2),
    TABLE("menu/yokoku/se_yokoku.tbl", s16_fields, 2),
    /* stage map object definitions, InfoT[] (s_grd.cpp) */
    TABLE("stage/map_obj/def.bin", mapobj_fields, 0x20),
};

/* case-insensitive match of REL against PATTERN, where "*" stands for one or more digits */
static int path_match(const char *rel, const char *pattern)
{
    for (; *pattern; pattern++, rel++) {
        if (*pattern == '*') {
            if (*rel < '0' || *rel > '9')
                return 0;
            while (rel[1] >= '0' && rel[1] <= '9')
                rel++;
            continue;
        }
        char a = *rel;
        if (a >= 'A' && a <= 'Z')
            a = (char)(a - 'A' + 'a');
        if (a != *pattern)
            return 0;
    }
    return *rel == 0;
}

static int is_mission_file(const char *rel)
{
    if (!has_ext(rel, ".mg"))
        return 0;
    // Convert game records and the stock backup folders only. The English patch
    // adds editing workspaces with trial .mg files that are not game records.
    static const char *const dirs[] = {
        "menu/map_info_dat/", "menu/map_info_dat/vback/",
        "menu/map_info_dat/m_back/", "menu/map_info_dat/m_back/vs/",
        "menu/map_info_dat_us/", "menu/map_info_dat_us/vback/",
    };
    const char *leaf = strrchr(rel, '/');
    if (!leaf)
        return 0;
    const size_t len = (size_t)(leaf + 1 - rel);
    for (size_t d = 0; d < sizeof dirs / sizeof dirs[0]; d++) {
        const char *dir = dirs[d];
        if (strlen(dir) != len)
            continue;
        size_t i = 0;
        for (; i < len; i++) {
            char c = rel[i];
            if (c >= 'A' && c <= 'Z')
                c = (char)(c - 'A' + 'a');
            if (c != dir[i])
                break;
        }
        if (i == len)
            return 1;
    }
    return 0;
}

/* VS III's ai_NNNN.dat records are 0x160 bytes: BL's fields plus fE0 (see raw_tables.inc) */
static const RawTable ai_table_vs3 = TABLE("etc/ai/ai_*.dat", ai_vs3_fields, 0x160);
static const RawTable mapobj_table_vs3 = TABLE("stage/map_obj/def.bin", mapobj_vs3_fields, 0x80);

static const RawTable *find_table(const char *rel)
{
    for (size_t i = 0; i < sizeof tables / sizeof tables[0]; i++) {
        if (!path_match(rel, tables[i].path))
            continue;
        if (raw_game == RAW_GAME_VS3 && tables[i].fields == ai_fields)
            return &ai_table_vs3;
        if (raw_game == RAW_GAME_VS3 && tables[i].fields == mapobj_fields)
            return &mapobj_table_vs3;
        return &tables[i];
    }
    return NULL;
}

static const RawTable *cur_table;

static int convert_table(Ctx *c)
{
    const RawTable *t = cur_table;
    if (c->size % t->record)
        return fail(c, "size 0x%zX is not a whole number of 0x%zX-byte records", c->size, t->record);
    for (size_t r = 0; r < c->size / t->record; r++) {
        unsigned char *rec = c->buf + r * t->record;
        for (size_t i = 0; i < t->nfields; i++) {
            const RawField *f = &t->fields[i];
            if (f->width == 2)
                swap16(rec + f->offset, f->count);
            else if (f->width == 4)
                swap32(rec + f->offset, f->count);
        }
    }
    return 1;
}

/* ---- zoid/IDP/zoid_NNN.prm, zoid/<model>.prm: ZoidControlData.
   VS III also reads four words beyond the BL fields; leave the other tail bytes alone. ---- */
static int convert_prm(Ctx *c)
{
    if (c->size < 0x310)
        return fail(c, "size 0x%zX, shorter than ZoidControlData (0x310)", c->size);
    if (raw_game == RAW_GAME_VS3 && c->size < 0x340)
        return fail(c, "size 0x%zX, shorter than VS III parameter fields (0x340)", c->size);
    swap32(c->buf, 0x310 / 4);
    if (raw_game == RAW_GAME_VS3) {
        swap32(c->buf + 0x310, 2);
        swap32(c->buf + 0x338, 2);
    }
    return 1;
}

/* ---- chara/v_sc/man_NN.sc: pilot voice scripts read with binB (src/file/binB.c): u32 count,
   u32 offset[count] (0 = no script), then VoiceEntry records {u8 flags, s8 kind, u16 value,
   s8 choices[4]} (zoid.cpp zdVoiceScriptCalc) up to the end of the file ---- */
static int convert_sc(Ctx *c)
{
    if (c->size < 4)
        return fail(c, "size 0x%zX, no header", c->size);
    uint32_t count = be32(c->buf);
    size_t header = 4 + (size_t)count * 4;
    if (!in_file(c, 4, count, 4, "offset table"))
        return 0;
    if ((c->size - header) % 8)
        return fail(c, "records 0x%zX..0x%zX are not whole 8-byte VoiceEntry records", header, c->size);
    for (uint32_t i = 0; i < count; i++) {
        uint32_t off = be32(c->buf + 4 + i * 4);
        if (off && (off < header || off >= c->size || (off - header) % 8))
            return fail(c, "script %u at 0x%X is not a record in 0x%zX..0x%zX", i, off, header, c->size);
    }
    swap32(c->buf, 1 + count);
    for (size_t off = header; off < c->size; off += 8)
        swap16(c->buf + off + 2, 1);
    return 1;
}

/* ---- etc/demo/text.bin: mission demo texts. The s32 end-offset table has 2000 entries
   in Battle Legends (0x1F40 bytes) and 4000 in VS III (0x3E80 bytes). The text starts
   immediately after the table; its first end offset need not equal that boundary. ---- */
static int convert_demo_text_count(Ctx *c, size_t count)
{
    uint32_t table_end = (uint32_t)(count * 4), prev = table_end;
    if (c->size < table_end)
        return fail(c, "size 0x%zX, shorter than the %zu-entry offset table (0x%X)", c->size, count, table_end);
    for (size_t i = 0; i < count; i++) {
        uint32_t off = be32(c->buf + i * 4);
        if (!off)
            continue;
        if (off < table_end || off > c->size)
            return fail(c, "text %zu ends at 0x%X, outside the text area [0x%X, 0x%zX]", i, off, table_end, c->size);
        if (off < prev)
            return fail(c, "text %zu ends at 0x%X, before the preceding end 0x%X", i, off, prev);
        prev = off;
    }
    swap32(c->buf, count);
    return 1;
}

static int convert_demo_text(Ctx *c)
{
    return convert_demo_text_count(c, raw_game == RAW_GAME_VS3 ? 4000 : 2000);
}

static int convert_demo_text_bl(Ctx *c)
{
    return convert_demo_text_count(c, 2000);
}

/* ---- .p_a under zoid/mdp: zoid slider/joint settings copied over zoid->slider_info (0x732-byte
   buffer, zoid.cpp ZoidInit_). Accessed through raw offsets: SliderEntry[20] {u16 range,
   u8 joint, u8 type, s16 min, s16 max, u8[8]} at 0, u16[200] at 0x142, u8 tables at 0x2D2,
   0x39A and 0x6BA, u16 rates/limits at 0x702-0x708, u8 flags at 0x70A-0x711. VS III files are
   0x752 bytes: the BL layout up to 0x732, then a u8 at 0x712 and a u8 table at 0x714, bytes,
   so nothing extra to swap ---- */
static int convert_pa(Ctx *c)
{
    if (raw_game == RAW_GAME_VS3) {
        if (c->size != 0x752)
            return fail(c, "size 0x%zX, expected 0x752", c->size);
    } else if (c->size < 0x70A || c->size > 0x732) {
        return fail(c, "size 0x%zX, expected 0x70A..0x732", c->size);
    }
    for (int i = 0; i < 20; i++) {
        swap16(c->buf + i * 16, 1);     /* range */
        swap16(c->buf + i * 16 + 4, 2); /* min, max */
    }
    swap16(c->buf + 0x142, 200);
    swap16(c->buf + 0x702, 4);
    return 1;
}

/* ---- .ptl, .txg, .ref under ptcl: particle banks (include/particle.h, read by
   src/graphics/readPtcl.c, relocated by particle.c psInitDataBankLocate).

   On the GameCube both files hold tables of u32 offsets (from the file start) that the game
   turns into pointers in place; a 64-bit pointer needs 8 bytes, so the converted files get a
   new header with u64 offset tables, followed by a copy of the whole original file whose
   structures are byte-swapped (the original offsets are relative to that copy). Particle
   bytecode (HSD_PSCmdList.cmdList) is read byte by byte and stays as it is; texture and
   palette data stay in GX (big-endian) order for the renderer's GX texture decoder.

   .ptl, port layout:  u16 version, u16 bank, s32 count, s32 n, u32 0,
                       u64 cmdlist[n] (offset or 0), original file at copy (32-aligned)
   .txg, port layout:  u32 num_groups, u32 0, u64 group[num_groups],
                       groups: {u32 num, fmt, tlutfmt, width, height; u16 palnum, palflag;
                                u64 texTable[entries]} (8-aligned), original file at copy ---- */
static size_t align_up(size_t v, size_t a) { return (v + a - 1) & ~(a - 1); }

static void put64(unsigned char *p, uint64_t v) { memcpy(p, &v, 8); }

/* texTable entries psInitDataBankLocate relocates: the textures, plus palettes for the
   color-index formats (GX_TF_C4 8, C8 9, C14X2 10) */
static size_t txg_entries(uint32_t num, uint32_t fmt, uint16_t palnum, uint16_t palflag)
{
    if (fmt < 8 || fmt > 10)
        return num;
    if (palflag & 1)
        return (size_t)num + 1;
    if (palnum)
        return (size_t)num + palnum;
    return (size_t)num * 2;
}

static int convert_ptl(Ctx *c)
{
    if (c->size < 12)
        return fail(c, "size 0x%zX, no header", c->size);
    uint16_t version = be16(c->buf), bank = be16(c->buf + 2);
    if (version < 0x40 || version > 0x43)
        return fail(c, "version 0x%X (the port handles 0x40-0x43)", version);
    uint32_t count = be32(c->buf + 4), n = be32(c->buf + 8);
    if (!in_file(c, 12, n, 4, "command list table"))
        return 0;
    size_t table = 16, copy = align_up(table + (size_t)n * 8, 32);
    unsigned char *out = calloc(1, copy + c->size);
    unsigned char *done = calloc(1, c->size / 4 + 1); /* lists already swapped (shared offsets) */
    if (!out || !done) {
        free(out), free(done);
        return fail(c, "out of memory");
    }
    memcpy(out + copy, c->buf, c->size);
    memcpy(out, &version, 2);
    memcpy(out + 2, &bank, 2);
    memcpy(out + 4, &count, 4);
    memcpy(out + 8, &n, 4);
    for (uint32_t i = 0; i < n; i++) {
        uint32_t off = be32(c->buf + 12 + i * 4);
        if (off == 0) {
            put64(out + table + i * 8, 0);
            continue;
        }
        if (off % 4 || off < 12 + (size_t)n * 4 || off + 0x3C > c->size) {
            free(out), free(done);
            return fail(c, "command list %u at 0x%X is outside the file or misaligned", i, off);
        }
        if (!done[off / 4]) {
            done[off / 4] = 1;
            swap16(out + copy + off, 4);       /* type, texGroup, genLife, life */
            swap32(out + copy + off + 8, 13);  /* kind, grav ... param3 */
        }
        put64(out + table + i * 8, copy + off);
    }
    free(done);
    c->out = out;
    c->out_size = copy + c->size;
    return 1;
}

static int convert_txg(Ctx *c)
{
    if (c->size < 4)
        return fail(c, "size 0x%zX, no header", c->size);
    uint32_t ngroups = be32(c->buf);
    if (!in_file(c, 4, ngroups, 4, "group table"))
        return 0;
    /* pass 1: validate and size the new group headers */
    size_t groups = align_up(8 + (size_t)ngroups * 8, 8), end = groups;
    for (uint32_t g = 0; g < ngroups; g++) {
        uint32_t off = be32(c->buf + 4 + g * 4);
        if (!off)
            continue;
        if (off % 4 || off + 24 > c->size)
            return fail(c, "group %u at 0x%X is outside the file", g, off);
        size_t e = txg_entries(be32(c->buf + off), be32(c->buf + off + 4), be16(c->buf + off + 20),
                               be16(c->buf + off + 22));
        if (!in_file(c, off + 24, e, 4, "texture table"))
            return 0;
        end = align_up(end + 24 + e * 8, 8);
    }
    size_t copy = align_up(end, 32);
    unsigned char *out = calloc(1, copy + c->size);
    if (!out)
        return fail(c, "out of memory");
    memcpy(out + copy, c->buf, c->size);
    memcpy(out, &ngroups, 4);
    size_t at = groups;
    for (uint32_t g = 0; g < ngroups; g++) {
        uint32_t off = be32(c->buf + 4 + g * 4);
        if (!off) {
            put64(out + 8 + g * 8, 0);
            continue;
        }
        put64(out + 8 + g * 8, at);
        uint32_t head[5];
        for (int k = 0; k < 5; k++)
            head[k] = be32(c->buf + off + k * 4);
        uint16_t palnum = be16(c->buf + off + 20), palflag = be16(c->buf + off + 22);
        memcpy(out + at, head, 20);
        memcpy(out + at + 20, &palnum, 2);
        memcpy(out + at + 22, &palflag, 2);
        size_t e = txg_entries(head[0], head[1], palnum, palflag);
        for (size_t k = 0; k < e; k++) {
            uint32_t tex = be32(c->buf + off + 24 + k * 4);
            if (tex && tex >= c->size) {
                free(out);
                return fail(c, "group %u texture %zu at 0x%X is outside the file", g, k, tex);
            }
            put64(out + at + 24 + k * 8, tex ? copy + tex : 0);
        }
        at = align_up(at + 24 + e * 8, 8);
    }
    c->out = out;
    c->out_size = copy + c->size;
    return 1;
}

/* ---- .thp under movie: THP movies (include/thp_player.h, read by src/thp). THPHeader (12 words
   after the magic), the component list {u32 count, u8 kinds[16]} with each component's
   info (video: x/y size; audio: channels, frequency, samples; version 1.1 adds a word to
   each), the optional frame offset table, then the frames: {u32 next frame size, u32 previous
   frame size, u32 size of each component} followed by the components' data. A video frame
   is JPEG data (bytes); an audio frame starts with THPAudioFrame (u32 channel size, u32
   sample count, s16 coefficients[2][16], s16 histories[4]) followed by ADPCM bytes. */
static int convert_thp(Ctx *c)
{
    unsigned char *h = c->buf;
    if (c->size < 0x30 || memcmp(h, "THP", 4))
        return fail(c, "no THP header");
    uint32_t version = be32(h + 4), frames = be32(h + 0x14), first = be32(h + 0x18);
    uint32_t comp = be32(h + 0x20), offsets = be32(h + 0x24), movie = be32(h + 0x28);
    uint32_t extra = version >= 0x11000 ? 1 : 0;
    if (!in_file(c, comp, 1, 20, "component list"))
        return 0;
    uint32_t ncomp = be32(h + comp);
    if (ncomp > 16)
        return fail(c, "%u components", ncomp);
    int has_audio = 0;
    uint32_t info = comp + 20;
    for (uint32_t k = 0; k < ncomp; k++) {
        uint32_t kind = h[comp + 4 + k], words = (kind == 0 ? 2 : kind == 1 ? 3 : 0) + extra;
        if (kind > 1)
            return fail(c, "component %u has kind %u", k, kind);
        if (!in_file(c, info, words, 4, "component info"))
            return 0;
        has_audio |= kind == 1;
        info += words * 4;
    }
    if (offsets && !in_file(c, offsets, frames, 4, "frame offsets"))
        return 0;
    /* check every frame before swapping anything */
    uint32_t off = movie, size = first;
    for (uint32_t f = 0; f < frames; f++) {
        if (!in_file(c, off, 1, 8 + 4 * ncomp, "frame header") || !in_file(c, off, 1, size, "frame"))
            return 0;
        uint32_t data = off + 8 + 4 * ncomp;
        for (uint32_t k = 0; k < ncomp; k++) {
            uint32_t n = be32(h + off + 8 + 4 * k);
            if (h[comp + 4 + k] == 1 && n < 0x50)
                return fail(c, "frame %u: audio of %u bytes", f, n);
            data += n;
        }
        if (data > off + size)
            return fail(c, "frame %u: components end past the frame", f);
        uint32_t next = be32(h + off);
        off += size;
        size = next;
    }
    (void)has_audio;
    off = movie, size = first;
    for (uint32_t f = 0; f < frames; f++) {
        uint32_t next = be32(h + off), data = off + 8 + 4 * ncomp;
        for (uint32_t k = 0; k < ncomp; k++) {
            uint32_t n = be32(h + off + 8 + 4 * k);
            if (h[comp + 4 + k] == 1) {
                swap32(h + data, 2);
                swap16(h + data + 8, 36);
            }
            data += n;
        }
        swap32(h + off, 2 + ncomp);
        off += size;
        size = next;
    }
    if (offsets)
        swap32(h + offsets, frames);
    swap32(h + comp, 1);
    swap32(h + comp + 20, (info - comp - 20) / 4);
    swap32(h + 4, 11);
    return 1;
}

RawResult raw_convert(const char *rel, unsigned char *buf, size_t size, unsigned char **out, size_t *out_size,
                      const char **kind, char *err, size_t err_size)
{
    Ctx c = {buf, size, err, err_size, NULL, 0};
    int (*fn)(Ctx *) = NULL;
    err[0] = 0;
    *out = NULL;
    if (has_ext(rel, ".xb"))
        fn = convert_xb, *kind = "xb";
    else if (has_ext(rel, ".b"))
        fn = convert_b, *kind = "b";
    else if (is_mission_file(rel))
        fn = convert_mg, *kind = "mg";
    else if (has_ext(rel, ".cam"))
        fn = convert_all_s32, *kind = "cam";
    else if (has_ext(rel, ".prm"))
        fn = convert_prm, *kind = "prm";
    else if (has_ext(rel, ".sc"))
        fn = convert_sc, *kind = "sc";
    else if (path_match(rel, "etc/demo/text.bin"))
        fn = convert_demo_text, *kind = "text";
    else if (path_match(rel, "etc/demo_us/text.bin"))
        fn = convert_demo_text_bl, *kind = "text";
    else if (has_ext(rel, ".p_a"))
        fn = convert_pa, *kind = "p_a";
    else if (has_ext(rel, ".ptl"))
        fn = convert_ptl, *kind = "ptl";
    else if (has_ext(rel, ".txg"))
        fn = convert_txg, *kind = "txg";
    else if (has_ext(rel, ".ref"))
        fn = convert_all_s32, *kind = "ref"; /* ptclref: u32 command list numbers */
    else if (has_ext(rel, ".thp"))
        fn = convert_thp, *kind = "thp";
    else if ((cur_table = find_table(rel)) != NULL)
        fn = convert_table, *kind = "table";
    if (!fn)
        return RAW_NOT_HANDLED;
    if (!fn(&c))
        return RAW_FAILED;
    *out = c.out;
    *out_size = c.out_size;
    return RAW_CONVERTED;
}
