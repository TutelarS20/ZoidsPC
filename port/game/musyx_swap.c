/* MusyX data comes off the disc in GameCube (big-endian) order and MusyX reads it in place,
   so each file is converted to host order once, when HSD's audio loader has read it
   (src/sdk/audio/audio.c under ZOIDS_PORT64). Every structure is offset-based; the layouts
   are the ones src/sdk/musyx reads:
   - pool (.poo): {u32 macros, tables, keymaps, layers} section offsets; each section is a
     list of {u32 size, u16 id, u16 pad} entries ending with size 0xFFFFFFFF.
       macros: 8-byte steps (two u32); tables: an ADSR (4 x u16), a DLS ADSR
       (s32 s32 u16 u16 s32 s32) or a 128-byte curve, told apart by size; keymaps:
       8-byte KEYMAPs (u16 id, s8, u8, s16, pad); layers: u32 count + 12-byte LAYERs.
   - project (.pro): group headers {u32 next, u16 id, u16 type, u32 x 8 offsets} ending with
     next 0xFFFFFFFF; u16 id lists ending with 0xFFFF; sound effect groups: {u16 count, pad}
     + 10-byte FX_DATAs (u16 id, u16 macro, 6 x u8); song groups: 6-byte PAGEs (u16 macro)
     ending with index 0xFF and 84-byte MIDISETUPs (u16 song id) ending with 0xFFFF.
   - sample directory (.sdi): 32-byte entries (u16 id, u16, then u32s) ending with id
     0xFFFF; ADPCM entries point at {u16, u8, u8, s16 x 2, s16 coefs[16]} (+ 6-byte blocks
     {s16, s16, u8, u8} for ADPCM+, one per 14 samples).
   - song (.son): ARR {u32 tracks, patterns, track MIDI table, master track, info,
     loop points[16], section table}; the track table is 64 u32 offsets to TENTRY lists
     {u32 time, 4 x u8, u16 pattern, 2 x s8} ending with pattern 0xFFFF, or 0xFFFE (a loop,
     whose two s8 are read as one u16: the index of the entry to go back to); the
     pattern table is u32 offsets to {u32 header length, pitch bend, modulation} followed by
     notes {u16 time, u8 key, u8 velocity[, u16 length]} (4 bytes for controller and
     time-only records) ending with key = velocity = 0xFF; the master track is
     {u32 time, u32 bpm} ending with time 0xFFFFFFFF. Byte tables and the pitch
     bend / modulation streams are read byte by byte and stay as they are.
   The sample data (.sam) stays big-endian: the host DSP reads it as the hardware did. */
#include "types.h"
#include "../include/port_host.h"

static u32 rd32(const u8 *p) { return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3]; }
static void sw16(u8 *p)
{
    u8 t = p[0];
    p[0] = p[1], p[1] = t;
}
static void sw32(u8 *p)
{
    u8 t = p[0];
    p[0] = p[3], p[3] = t;
    t = p[1], p[1] = p[2], p[2] = t;
}
static u16 sw16r(u8 *p) /* swap, return the host value */
{
    sw16(p);
    return *(u16 *)p;
}
static u32 sw32r(u8 *p)
{
    sw32(p);
    return *(u32 *)p;
}

/* a u16 list ending with 0xFFFF */
static void id_list(u8 *p, u8 *end)
{
    for (; p + 2 <= end; p += 2)
        if (sw16r(p) == 0xFFFF)
            break;
}

/* ---- pool ---------------------------------------------------------------------------------- */
static void pool_section(u8 *base, u32 size, u32 offset, int kind)
{
    u8 *end = base + size;
    for (u8 *e = base + offset; e + 8 <= end;) {
        u32 next = sw32r(e);
        if (next == 0xFFFFFFFF)
            break;
        sw16(e + 4);
        u8 *data = e + 8, *stop = e + next < end ? e + next : end;
        switch (kind) {
        case 0: /* macro steps */
            for (u8 *p = data; p + 4 <= stop; p += 4)
                sw32(p);
            break;
        case 1: { /* tables */
            u32 n = (u32)(stop - data);
            if (n == 8) {
                for (u32 i = 0; i < 8; i += 2)
                    sw16(data + i);
            } else if (n == 20 || n == 24) {
                /* The DLS ADSR's s32 fields (atime, dtime, ascale, dscale) are little-endian in the
                 * file and macros.c assembles them byte by byte, so they must stay in file order;
                 * the u16 fields are swapped like the linear ADSR because macros.c swaps them back. */
                sw16(data + 8), sw16(data + 10);
            }
            break;
        }
        case 2: /* keymaps */
            for (u8 *p = data; p + 8 <= stop; p += 8)
                sw16(p), sw16(p + 4);
            break;
        case 3: { /* layers */
            u32 count = sw32r(data);
            for (u8 *p = data + 4; count-- && p + 12 <= stop; p += 12)
                sw16(p), sw16(p + 6);
            break;
        }
        }
        if (next < 8)
            break;
        e += next;
    }
}

void port_musyx_swap_pool(void *pool, u32 size)
{
    u8 *b = (u8 *)pool;
    if (!b || size < 16)
        return;
    u32 off[4];
    for (int i = 0; i < 4; i++)
        off[i] = sw32r(b + i * 4);
    for (int i = 0; i < 4; i++)
        if (off[i] && off[i] < size)
            pool_section(b, size, off[i], i);
}

/* ---- project ------------------------------------------------------------------------------- */
void port_musyx_swap_project(void *project, u32 size)
{
    u8 *b = (u8 *)project, *end = b + size;
    if (!b)
        return;
    for (u8 *h = b; h + 40 <= end;) {
        u32 next = sw32r(h);
        if (next == 0xFFFFFFFF)
            break;
        sw16(h + 4);
        u16 type = sw16r(h + 6);
        u32 off[8];
        for (int i = 0; i < 8; i++)
            off[i] = sw32r(h + 8 + i * 4);
        for (int i = 0; i < 5; i++) /* macros, samples, curves, keymaps, layers */
            if (off[i] < size)
                id_list(b + off[i], end);
        if (type == 1) {
            u8 *fx = b + off[5];
            if (off[5] + 4 <= size) {
                u16 count = sw16r(fx);
                sw16(fx + 2);
                for (u8 *p = fx + 4; count-- && p + 10 <= end; p += 10)
                    sw16(p), sw16(p + 2);
            }
        } else {
            for (int i = 5; i < 7; i++) /* normal and drum pages: end with index 0xFF */
                if (off[i] && off[i] < size)
                    for (u8 *p = b + off[i]; p + 6 <= end; p += 6) {
                        sw16(p);
                        if (p[4] == 0xFF)
                            break;
                    }
            if (off[7] && off[7] < size)
                for (u8 *p = b + off[7]; p + 84 <= end; p += 84) {
                    sw16(p + 2);
                    if (sw16r(p) == 0xFFFF)
                        break;
                }
        }
        if (next <= (u32)(h - b) || next >= size)
            break;
        h = b + next;
    }
}

/* ---- sample directory ---------------------------------------------------------------------- */
void port_musyx_swap_sdir(void *sdir, u32 size)
{
    u8 *b = (u8 *)sdir, *end = b + size;
    if (!b)
        return;
    for (u8 *e = b; e + 32 <= end; e += 32) {
        if (sw16r(e) == 0xFFFF)
            break;
        sw16(e + 2);
        for (int i = 4; i < 32; i += 4)
            sw32(e + i);
        u32 length = *(u32 *)(e + 16), extra = *(u32 *)(e + 28);
        u32 type = length >> 24;
        if (!extra || extra + 40 > size)
            continue;
        if (type == 0 || type == 1 || type == 4 || type == 5) { /* the ADPCM kinds */
            u8 *x = b + extra;
            sw16(x), sw16(x + 4), sw16(x + 6);
            for (int i = 0; i < 16; i++)
                sw16(x + 8 + i * 2);
            if (type == 1) /* ADPCM+: the state at each 14-sample frame */
                for (u32 k = 0, n = ((length & 0xFFFFFF) + 13) / 14; k < n && x + 40 + k * 6 + 6 <= end; k++)
                    sw16(x + 40 + k * 6), sw16(x + 42 + k * 6);
        }
    }
}

/* ---- songs --------------------------------------------------------------------------------- */
/* Song parts can overlap (the track table often starts inside the header's loop points, which
   are then never read as such), so each 16-bit unit is swapped once: song_done marks them. */
static u8 *song_base, *song_done;
static void ssw16(u8 *p)
{
    u32 k = (u32)(p - song_base) >> 1;
    if (song_done[k >> 3] & (1 << (k & 7)))
        return;
    song_done[k >> 3] |= (u8)(1 << (k & 7));
    sw16(p);
}
static void ssw32(u8 *p)
{
    u32 k = (u32)(p - song_base) >> 1;
    if (song_done[k >> 3] & (1 << (k & 7)))
        return;
    song_done[k >> 3] |= (u8)(1 << (k & 7));
    k++;
    song_done[k >> 3] |= (u8)(1 << (k & 7));
    sw32(p);
}
static u32 ssw32r(u8 *p)
{
    ssw32(p);
    return *(u32 *)p;
}
static u16 ssw16r(u8 *p)
{
    ssw16(p);
    return *(u16 *)p;
}

void port_musyx_swap_song(void *song, u32 size)
{
    u8 *b = (u8 *)song, *end = b + size;
    if (!b || size < 88)
        return;
    song_base = b;
    song_done = (u8 *)port_alloc(size / 16 + 1);
    u32 tracks = ssw32r(b), patterns = ssw32r(b + 4);
    ssw32(b + 8);
    u32 master = ssw32r(b + 12);
    u32 info = ssw32r(b + 16);
    if (info & 0x80000000) { /* sections: loop points and the section table are used */
        for (int i = 0; i < 16; i++)
            ssw32(b + 20 + i * 4);
        ssw32(b + 84);
    } else {
        /* without sections the sequencer still loops section 0 back to loopPoint[0]
           (seq.c HandleTrackEvents); left big-endian, a loop jumped to ~0xFF050000 ticks and
           the song looped forever inside one audio frame (the menu hangs in voiceAllocate).
           When the track table starts there instead, it is the same u32 swapped once. */
        ssw32(b + 20);
    }
    s32 max_pattern = -1;
    if (tracks && tracks + 256 <= size)
        for (int t = 0; t < 64; t++) {
            u32 off = ssw32r(b + tracks + t * 4);
            if (!off)
                continue;
            for (u8 *p = b + off; p + 12 <= end; p += 12) {
                ssw32(p);
                u16 pat = ssw16r(p + 8);
                if (pat == 0xFFFE) { /* loop: the entry to go back to is the u16 over transpose/velocityAdd */
                    ssw16(p + 10);
                    break;
                }
                if (pat == 0xFFFF)
                    break;
                if ((s32)pat > max_pattern)
                    max_pattern = pat;
            }
        }
    if (patterns && max_pattern >= 0 && patterns + (u32)(max_pattern + 1) * 4 <= size)
        for (s32 k = 0; k <= max_pattern; k++) {
            u32 off = ssw32r(b + patterns + k * 4);
            if (!off || off + 12 > size)
                continue;
            u8 *p = b + off;
            ssw32(p), ssw32(p + 4), ssw32(p + 8);
            for (p += 12; p + 4 <= end;) {
                u8 key = p[2], vel = p[3];
                ssw16(p);
                if (key == 0xFF && vel == 0xFF)
                    break;
                if ((key & 0x80) || (key | vel) == 0) {
                    p += 4;
                } else {
                    if (p + 6 > end)
                        break;
                    ssw16(p + 4);
                    p += 6;
                }
            }
        }
    if (master && master < size)
        for (u8 *p = b + master; p + 8 <= end; p += 8) {
            u32 t = ssw32r(p);
            ssw32(p + 4);
            if (t == 0xFFFFFFFF)
                break;
        }
    port_free(song_done);
    (void)rd32;
}
