#include "gfx_vtx_cache_internal.h"
#include "gfx_record_internal.h"
#include "gfx_present_internal.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* ZOIDS_VTX_CACHE=1: persistent device-local vertices for raw GPU-TL streams. */
enum { VTX_CACHE_CAPACITY = 128 * 1024 * 1024, VTX_CACHE_TABLE_SIZE = 1u << 17 };
typedef struct VtxCacheEntry {
    unsigned long long source, hash, size;
    unsigned offset, nverts; /* offset is a byte offset into the cache buffer */
} VtxCacheEntry;
/* Content lookup lets a no-source capture batch read vertices appended for a
   source batch in the same frame. It also aliases different sources that carry
   identical bytes, so one raw range is never appended twice. */
typedef struct VtxCacheContent {
    unsigned long long hash, size;
    unsigned offset, nverts;
} VtxCacheContent;
typedef struct VtxCachePending {
    unsigned slot, first, count, offset; /* offset is a byte offset into the cache buffer */
} VtxCachePending;
typedef struct VtxCacheRange {
    unsigned first, end;
} VtxCacheRange;
int vtx_cache_enabled, vtx_cache_compare_enabled;
static int vtx_cache_unavailable;
static unsigned vtx_cache_epoch = 1, vtx_cache_reset_requested, vtx_cache_blocked;
unsigned vtx_cache_replay_off; /* compare A/B: force the per-frame raw buffer */
GfxBuffer *vtx_cache_buffer;
static VtxCacheEntry *vtx_cache_table;
static unsigned vtx_cache_table_count;
static VtxCacheContent *vtx_cache_content;
static unsigned vtx_cache_content_count;
static size_t vtx_cache_arena_used, vtx_cache_pending_start;
size_t vtx_cache_pending_bytes;
static VtxCachePending *vtx_cache_pending;
static unsigned nvtx_cache_pending, cap_vtx_cache_pending;
static VtxCacheRange *vtx_cache_ranges;
static unsigned nvtx_cache_ranges, cap_vtx_cache_ranges;
static unsigned long long vtx_cache_hits, vtx_cache_misses, vtx_cache_mismatches;
/* Window counters, reset with the 600-frame log. */
static unsigned long long vtx_cache_saved_bytes, vtx_cache_upload_bytes;
static unsigned long long vtx_cache_raw_total_bytes;
static unsigned vtx_cache_frame_count;
static unsigned vtx_cache_invariant_logged;
extern uint64_t gxt_xxh64(const void *data, size_t len, uint64_t seed);

static VtxCacheEntry *vtx_cache_find(unsigned long long source)
{
    if (!vtx_cache_table || !source)
        return NULL;
    unsigned h = (unsigned)(source ^ (source >> 32)) & (VTX_CACHE_TABLE_SIZE - 1);
    for (unsigned n = 0; n < VTX_CACHE_TABLE_SIZE; ++n) {
        VtxCacheEntry *e = &vtx_cache_table[h];
        if (!e->source)
            return NULL;
        if (e->source == source)
            return e;
        h = (h + 1) & (VTX_CACHE_TABLE_SIZE - 1);
    }
    return NULL;
}

static int vtx_cache_insert(unsigned long long source, unsigned long long hash,
                            unsigned long long size, unsigned offset, unsigned nverts)
{
    if (!vtx_cache_table || !source ||
        (unsigned long long)vtx_cache_table_count * 4 >=
            (unsigned long long)VTX_CACHE_TABLE_SIZE * 3)
        return -1;
    unsigned h = (unsigned)(source ^ (source >> 32)) & (VTX_CACHE_TABLE_SIZE - 1);
    for (unsigned n = 0; n < VTX_CACHE_TABLE_SIZE; ++n) {
        VtxCacheEntry *e = &vtx_cache_table[h];
        if (!e->source) {
            *e = (VtxCacheEntry){source, hash, size, offset, nverts};
            ++vtx_cache_table_count;
            return (int)h;
        }
        if (e->source == source)
            return (int)h;
        h = (h + 1) & (VTX_CACHE_TABLE_SIZE - 1);
    }
    return -1;
}

static VtxCacheContent *vtx_cache_content_find(unsigned long long hash,
                                              unsigned long long size,
                                              unsigned nverts)
{
    if (!vtx_cache_content || !size)
        return NULL;
    unsigned h = (unsigned)(hash ^ (hash >> 32)) & (VTX_CACHE_TABLE_SIZE - 1);
    for (unsigned n = 0; n < VTX_CACHE_TABLE_SIZE; ++n) {
        VtxCacheContent *e = &vtx_cache_content[h];
        if (!e->size)
            return NULL;
        if (e->hash == hash && e->size == size && e->nverts == nverts)
            return e;
        h = (h + 1) & (VTX_CACHE_TABLE_SIZE - 1);
    }
    return NULL;
}

static int vtx_cache_content_insert(unsigned long long hash, unsigned long long size,
                                    unsigned offset, unsigned nverts)
{
    if (!vtx_cache_content ||
        (unsigned long long)vtx_cache_content_count * 4 >=
            (unsigned long long)VTX_CACHE_TABLE_SIZE * 3)
        return -1;
    unsigned h = (unsigned)(hash ^ (hash >> 32)) & (VTX_CACHE_TABLE_SIZE - 1);
    for (unsigned n = 0; n < VTX_CACHE_TABLE_SIZE; ++n) {
        VtxCacheContent *e = &vtx_cache_content[h];
        if (!e->size) {
            *e = (VtxCacheContent){hash, size, offset, nverts};
            ++vtx_cache_content_count;
            return 0;
        }
        if (e->hash == hash && e->size == size && e->nverts == nverts)
            return 0;
        h = (h + 1) & (VTX_CACHE_TABLE_SIZE - 1);
    }
    return -1;
}

static int vtx_cache_range_cmp(const void *a, const void *b)
{
    const VtxCacheRange *ra = a, *rb = b;
    if (ra->first != rb->first)
        return ra->first < rb->first ? -1 : 1;
    if (ra->end != rb->end)
        return ra->end < rb->end ? -1 : 1;
    return 0;
}

/* Both the source key and the content lookup are cleared with the arena. */
static void vtx_cache_reset_tables(void)
{
    if (vtx_cache_table)
        memset(vtx_cache_table, 0, (size_t)VTX_CACHE_TABLE_SIZE * sizeof *vtx_cache_table);
    if (vtx_cache_content)
        memset(vtx_cache_content, 0, (size_t)VTX_CACHE_TABLE_SIZE * sizeof *vtx_cache_content);
    vtx_cache_table_count = 0;
    vtx_cache_content_count = 0;
}

void port_gfx_vtx_cache_scene_reset(void)
{
    vtx_cache_reset_requested = 1;
}

/* Decide, once per finished frame, which raw batches can read from the persistent
   buffer. source is only a lookup hint: the stored XXH64 and byte size are checked
   every time, and a changed stream falls back to the normal per-frame buffer. gen is
   deliberately not part of the key: transforms live in uniforms, not in these bytes,
   while matrix indices and CPU-edited arrays still change the verified content. */
void vtx_cache_prepare(Frame *f)
{
    nvtx_cache_pending = 0;
    vtx_cache_pending_bytes = 0;
    for (unsigned i = 0; i < f->nbatches; ++i) {
        f->batches[i].cached = 0;
        f->batches[i].cache_offset = 0;
    }
    if (!vtx_cache_enabled || !gpu)
        return;

    if (vtx_cache_reset_requested) {
        vtx_cache_reset_requested = 0;
        if (++vtx_cache_epoch == 0)
            ++vtx_cache_epoch;
        vtx_cache_reset_tables();
        vtx_cache_blocked = 1;
    }
    f->vtx_cache_epoch = vtx_cache_epoch;
    if (vtx_cache_blocked) {
        int safe = 1;
        for (int k = 0; k < NSLOTS; ++k) {
            if (&slots[k] == f || !slots[k].serial)
                continue;
            if (slots[k].vtx_cache_epoch != vtx_cache_epoch) {
                safe = 0;
                break;
            }
        }
        if (safe) {
            vtx_cache_arena_used = 0;
            vtx_cache_blocked = 0;
        }
    }
    ++vtx_cache_frame_count;
    if (vtx_cache_blocked)
        return;
    /* The arena may have been reclaimed above, so the first pending byte has to
       be sampled only after the blocked check. Sampling it before a reset made
       pending_bytes wrap and uploaded garbage past the end of the arena. */
    vtx_cache_pending_start = vtx_cache_arena_used;

    if (!vtx_cache_table) {
        vtx_cache_table = calloc(VTX_CACHE_TABLE_SIZE, sizeof *vtx_cache_table);
        vtx_cache_content = calloc(VTX_CACHE_TABLE_SIZE, sizeof *vtx_cache_content);
        if (!vtx_cache_table || !vtx_cache_content) {
            vtx_cache_unavailable = 1;
            return;
        }
    }
    if (!vtx_cache_buffer && !vtx_cache_unavailable) {
        GfxBufferInfo bci = {SDL_GPU_BUFFERUSAGE_VERTEX, VTX_CACHE_CAPACITY, 0};
        vtx_cache_buffer = gfx_gpu_create_buffer(gpu, &bci);
        if (!vtx_cache_buffer) {
            vtx_cache_unavailable = 1;
            port_log("vtx-cache: buffer unavailable (%s); using dynamic vertices\n", SDL_GetError());
            return;
        }
        port_log("vtx-cache: %u MB device-local vertex buffer\n", VTX_CACHE_CAPACITY >> 20);
    }
    if (!vtx_cache_buffer)
        return;

    /* Source batches first, so a no-source capture batch later in the frame can
       resolve against entries appended for the main view or an earlier capture.
       Two batches with identical bytes share one appended arena range even when
       their sources differ; only distinct content costs an upload. */
    for (unsigned i = 0; i < f->nbatches; ++i) {
        Batch *b = &f->batches[i];
        if (!b->raw || !b->source || !b->count)
            continue;
        size_t bytes = (size_t)b->count * sizeof *raw_verts;
        unsigned long long hash = gxt_xxh64(raw_verts + b->first, bytes, 0);
        VtxCacheEntry *e = vtx_cache_find(b->source);
        if (e) {
            if (e->hash == hash && e->size == (unsigned long long)bytes &&
                e->nverts == b->count) {
                b->cached = 1;
                /* Draw calls take a vertex index; the arena and uploads work in bytes. */
                b->cache_offset = e->offset / (unsigned)sizeof *raw_verts;
                ++vtx_cache_hits;
                vtx_cache_saved_bytes += bytes;
            } else {
                /* The source/gen pair is not proof: same pointers, new bytes. */
                ++vtx_cache_mismatches;
            }
            continue;
        }
        if ((unsigned long long)vtx_cache_table_count * 4 >=
                (unsigned long long)VTX_CACHE_TABLE_SIZE * 3) {
            ++vtx_cache_misses;
            continue;
        }
        VtxCacheContent *content =
            vtx_cache_content_find(hash, (unsigned long long)bytes, b->count);
        unsigned offset;
        if (content) {
            offset = content->offset;
            /* A different source carrying already resident bytes is a hit; a
               range appended earlier in this same frame was already counted as
               a miss and is still part of the pending upload. */
            if (offset < vtx_cache_pending_start) {
                ++vtx_cache_hits;
                vtx_cache_saved_bytes += bytes;
            }
        } else {
            if (vtx_cache_arena_used + bytes > VTX_CACHE_CAPACITY ||
                (unsigned long long)vtx_cache_content_count * 4 >=
                    (unsigned long long)VTX_CACHE_TABLE_SIZE * 3) {
                ++vtx_cache_misses;
                continue;
            }
            offset = (unsigned)vtx_cache_arena_used;
        }
        int slot = vtx_cache_insert(b->source, hash, (unsigned long long)bytes,
                                    offset, b->count);
        if (slot < 0) {
            ++vtx_cache_misses;
            continue;
        }
        if (!content) {
            /* Capacity was checked above; the content table grows no faster
               than the source table, so this cannot fail in practice. */
            (void)vtx_cache_content_insert(hash, (unsigned long long)bytes,
                                           offset, b->count);
            vtx_cache_pending = grow(vtx_cache_pending, &cap_vtx_cache_pending,
                                     nvtx_cache_pending + 1, sizeof *vtx_cache_pending);
            vtx_cache_pending[nvtx_cache_pending++] =
                (VtxCachePending){(unsigned)slot, b->first, b->count, offset};
            vtx_cache_arena_used += bytes;
            vtx_cache_pending_bytes = vtx_cache_arena_used - vtx_cache_pending_start;
            ++vtx_cache_misses;
        }
        b->cached = 1;
        b->cache_offset = offset / (unsigned)sizeof *raw_verts;
    }

    /* Capture passes deliberately have no source: the source is not stable
       across shots. They can still use bytes that the main view already put in
       the cache, which keeps shadow cascades, env faces and portrait passes
       from re-uploading ranges they share with it. */
    for (unsigned i = 0; i < f->nbatches; ++i) {
        Batch *b = &f->batches[i];
        if (!b->raw || b->source || !b->count)
            continue;
        size_t bytes = (size_t)b->count * sizeof *raw_verts;
        unsigned long long hash = gxt_xxh64(raw_verts + b->first, bytes, 0);
        VtxCacheContent *content =
            vtx_cache_content_find(hash, (unsigned long long)bytes, b->count);
        if (!content)
            continue;
        b->cached = 1;
        b->cache_offset = content->offset / (unsigned)sizeof *raw_verts;
        if (content->offset < vtx_cache_pending_start) {
            ++vtx_cache_hits;
            vtx_cache_saved_bytes += bytes;
        }
    }
}

void vtx_cache_log_window(void)
{
    if (!vtx_cache_enabled || vtx_cache_frame_count % 600u != 0u)
        return;
    port_log("vtx-cache: hits=%llu misses=%llu mismatches=%llu entries=%u bytes=%zu "
             "saved_bytes=%llu upload_bytes=%llu raw_total_bytes=%llu\n",
             vtx_cache_hits, vtx_cache_misses, vtx_cache_mismatches,
             vtx_cache_table_count, vtx_cache_arena_used,
             vtx_cache_saved_bytes, vtx_cache_upload_bytes,
             vtx_cache_raw_total_bytes);
    vtx_cache_saved_bytes = 0;
    vtx_cache_upload_bytes = 0;
    vtx_cache_raw_total_bytes = 0;
}

static void vtx_cache_upload_full(Frame *f, GfxPass *cp)
{
    Uint32 raw_bytes = nraw_verts * (Uint32)sizeof *raw_verts;
    void *map = gfx_gpu_map_transfer(gpu, f->raw_vt, true);
    memcpy(map, raw_verts, raw_bytes);
    gfx_gpu_unmap_transfer(gpu, f->raw_vt);
    gfx_gpu_upload_buffer(cp, f->raw_vt, f->raw_vbuf, 0, raw_bytes, true);
    if (vtx_cache_enabled)
        vtx_cache_upload_bytes += raw_bytes;
}

static void vtx_cache_upload_run(Frame *f, GfxPass *cp, unsigned first, unsigned count)
{
    size_t bytes = (size_t)count * sizeof *raw_verts;
    void *map = gfx_gpu_map_transfer(gpu, f->raw_vt, true);
    memcpy(map, raw_verts + first, bytes);
    gfx_gpu_unmap_transfer(gpu, f->raw_vt);
    gfx_gpu_upload_buffer(cp, f->raw_vt, f->raw_vbuf,
                          (size_t)first * sizeof *raw_verts, bytes, true);
    vtx_cache_upload_bytes += bytes;
}

static void vtx_cache_upload_pending(Frame *f, GfxPass *cp)
{
    if (!nvtx_cache_pending || !vtx_cache_buffer || !vtx_cache_pending_bytes)
        return;
    char *map = gfx_gpu_map_transfer(gpu, f->raw_vt, true);
    for (unsigned i = 0; i < nvtx_cache_pending; ++i) {
        const VtxCachePending *p = &vtx_cache_pending[i];
        memcpy(map + ((size_t)p->offset - vtx_cache_pending_start),
               raw_verts + p->first, (size_t)p->count * sizeof *raw_verts);
    }
    gfx_gpu_unmap_transfer(gpu, f->raw_vt);
    gfx_gpu_upload_buffer(cp, f->raw_vt, vtx_cache_buffer,
                          vtx_cache_pending_start, vtx_cache_pending_bytes, true);
    vtx_cache_upload_bytes += vtx_cache_pending_bytes;
}

void vtx_cache_upload_raw(Frame *f, GfxPass *cp)
{
    Uint32 raw_bytes = nraw_verts * (Uint32)sizeof *raw_verts;
    unsigned long long before = vtx_cache_upload_bytes;
    if (vtx_cache_enabled)
        vtx_cache_raw_total_bytes += raw_bytes;
    int cached_path = vtx_cache_enabled && vtx_cache_buffer && !vtx_cache_unavailable &&
                      !vtx_cache_blocked;
    if (!cached_path) {
        vtx_cache_upload_pending(f, cp);
        vtx_cache_upload_full(f, cp);
    } else {
        vtx_cache_upload_pending(f, cp);
        /* Batch order is not range order: shadow cascades, env faces and other
           passes revisit ranges in a different sequence. Collect the whole
           frame's uncached intervals, then upload their union once, so a shared
           or overlapping range is never copied per referencing batch. */
        nvtx_cache_ranges = 0;
        for (unsigned i = 0; i < f->nbatches; ++i) {
            const Batch *b = &f->batches[i];
            if (!b->raw || b->cached || !b->count)
                continue;
            vtx_cache_ranges = grow(vtx_cache_ranges, &cap_vtx_cache_ranges,
                                    nvtx_cache_ranges + 1, sizeof *vtx_cache_ranges);
            vtx_cache_ranges[nvtx_cache_ranges++] =
                (VtxCacheRange){b->first, b->first + b->count};
        }
        if (nvtx_cache_ranges) {
            qsort(vtx_cache_ranges, nvtx_cache_ranges, sizeof *vtx_cache_ranges,
                  vtx_cache_range_cmp);
            unsigned run_first = vtx_cache_ranges[0].first;
            unsigned run_end = vtx_cache_ranges[0].end;
            for (unsigned i = 1; i < nvtx_cache_ranges; ++i) {
                const VtxCacheRange *r = &vtx_cache_ranges[i];
                if (r->first <= run_end) {
                    if (r->end > run_end)
                        run_end = r->end;
                    continue;
                }
                vtx_cache_upload_run(f, cp, run_first, run_end - run_first);
                run_first = r->first;
                run_end = r->end;
            }
            vtx_cache_upload_run(f, cp, run_first, run_end - run_first);
        }
    }
    if (vtx_cache_enabled) {
        unsigned long long uploaded = vtx_cache_upload_bytes - before;
        if (uploaded > raw_bytes && !vtx_cache_invariant_logged) {
            vtx_cache_invariant_logged = 1;
            port_log("vtx-cache: INVARIANT violated: uploaded=%llu raw_total=%u "
                     "raw_verts=%u batches=%u pending=%zu\n",
                     uploaded, raw_bytes, nraw_verts, f->nbatches,
                     vtx_cache_pending_bytes);
        }
    }
}

/* The compare's "off" replay reads the per-frame buffer, but the ordinary
   frame now uploads only cache misses and uncached ranges. Refill that buffer
   once per shot instead of uploading every raw vertex on every frame. */
void vtx_cache_upload_raw_snapshot(Frame *f)
{
    if (!f->raw_vbuf || !f->raw_vt || !nraw_verts)
        return;
    Uint32 bytes = nraw_verts * (Uint32)sizeof *raw_verts;
    void *map = gfx_gpu_map_transfer(gpu, f->raw_vt, true);
    if (!map)
        return;
    if (vtx_cache_enabled)
        vtx_cache_raw_total_bytes += bytes;
    memcpy(map, raw_verts, bytes);
    gfx_gpu_unmap_transfer(gpu, f->raw_vt);
    GfxCmd *cmd = gfx_gpu_acquire_command(gpu);
    if (!cmd)
        return;
    GfxPass *cp = gfx_gpu_begin_copy(cmd);
    gfx_gpu_upload_buffer(cp, f->raw_vt, f->raw_vbuf, 0, bytes, true);
    gfx_gpu_end_copy(cp);
    GfxFence *fence = gfx_gpu_submit_fence(cmd);
    if (fence) {
        gfx_gpu_wait_fence(gpu, fence);
        gfx_gpu_release_fence(gpu, fence);
    } else {
        gfx_gpu_release_command(cmd);
    }
    vtx_cache_upload_bytes += bytes;
}

void vtx_cache_submit_result(int submitted)
{
    if (!submitted && nvtx_cache_pending)
        vtx_cache_reset_requested = 1;
    nvtx_cache_pending = 0;
    vtx_cache_pending_bytes = 0;
}

