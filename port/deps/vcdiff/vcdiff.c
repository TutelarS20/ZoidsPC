/* SPDX-License-Identifier: MIT
   VCDIFF (RFC 3284), with xdelta3's optional per-window Adler-32. */
#ifdef _WIN32
#define seek64 _fseeki64
#define tell64 _ftelli64
#else
#define _POSIX_C_SOURCE 200809L
#define _FILE_OFFSET_BITS 64
#define seek64 fseeko
#define tell64 ftello
#endif
#include "vcdiff.h"
#include <stdlib.h>
#include <string.h>

#define LIMIT (64u * 1024 * 1024)
#define SOURCE_LIMIT (128u * 1024 * 1024)

typedef struct {
    const unsigned char *p, *end;
} Reader;

static int next(void *user)
{
    Reader *r = user;
    return r->p != r->end ? *r->p++ : EOF;
}

static int from_file(void *user) { return fgetc(user); }

static int integer(int (*get)(void *), void *user, uint64_t *out)
{
    uint64_t value = 0;
    for (int i = 0; i < 10; i++) {
        int c = get(user);
        if (c == EOF || value > (UINT64_MAX >> 7))
            return 0;
        value = (value << 7) | (c & 127);
        if (!(c & 128)) {
            *out = value;
            return 1;
        }
    }
    return 0;
}

static int take(Reader *r, uint64_t size, Reader *out)
{
    if (size > (uint64_t)(r->end - r->p))
        return 0;
    out->p = r->p;
    r->p += size;
    out->end = r->p;
    return 1;
}

enum { RUN, ADD, COPY };
typedef struct { unsigned type, size, mode; } Instruction;

static void instructions(unsigned op, Instruction *a, Instruction *b)
{
    *b = (Instruction){ADD, 0, 0};
    if (op == 0)
        *a = (Instruction){RUN, 0, 0};
    else if (op <= 18)
        *a = (Instruction){ADD, op - 1, 0};
    else if (op <= 162) {
        op -= 19;
        unsigned size = op % 16;
        *a = (Instruction){COPY, size ? size + 3 : 0, op / 16};
    } else if (op <= 234) {
        op -= 163;
        *a = (Instruction){ADD, op % 12 / 3 + 1, 0};
        *b = (Instruction){COPY, op % 3 + 4, op / 12};
    } else if (op <= 246) {
        op -= 235;
        *a = (Instruction){ADD, op % 4 + 1, 0};
        *b = (Instruction){COPY, 4, op / 4 + 6};
    } else {
        *a = (Instruction){COPY, 4, op - 247};
        *b = (Instruction){ADD, 1, 0};
    }
}

typedef struct {
    Reader data, code, addr;
    const unsigned char *source;
    unsigned char *target;
    size_t src_size, size, done, next_near;
    size_t near[4], same[3 * 256];
} Window;

static int execute(Window *w, Instruction ins)
{
    uint64_t len = ins.size;
    if ((!len && !integer(next, &w->code, &len)) || len > w->size - w->done)
        return 0;
    if (ins.type == ADD) {
        Reader bytes;
        if (!take(&w->data, len, &bytes))
            return 0;
        memcpy(w->target + w->done, bytes.p, len);
    } else if (ins.type == RUN) {
        int c = next(&w->data);
        if (c == EOF)
            return 0;
        memset(w->target + w->done, c, len);
    } else {
        const size_t here = w->src_size + w->done;
        uint64_t addr;
        if (ins.mode >= 6) {
            int byte = next(&w->addr);
            if (byte == EOF)
                return 0;
            addr = w->same[(ins.mode - 6) * 256 + byte];
        } else {
            if (!integer(next, &w->addr, &addr) || addr > here)
                return 0;
            if (ins.mode == 1)
                addr = here - addr;
            else if (ins.mode >= 2)
                addr += w->near[ins.mode - 2];
        }
        if (addr >= here)
            return 0;
        w->near[w->next_near++ % 4] = addr;
        w->same[addr % (3 * 256)] = addr;
        unsigned char *dest = w->target + w->done;
        size_t left = (size_t)len;
        if (addr < w->src_size) {
            size_t bytes = w->src_size - (size_t)addr;
            if (bytes > left)
                bytes = left;
            memcpy(dest, w->source + addr, bytes);
            dest += bytes;
            addr += bytes;
            left -= bytes;
        }
        if (left) {
            /* Here/target copies can overlap: copy the prefix, then double the
               available span until the entire repeated sequence is written. */
            const unsigned char *start = w->target + (addr - w->src_size);
            size_t available = (size_t)(dest - start);
            while (left) {
                size_t bytes = left < available ? left : available;
                memcpy(dest, start, bytes);
                dest += bytes;
                left -= bytes;
                available += bytes;
            }
        }
    }
    w->done += (size_t)len;
    return 1;
}

static uint32_t adler32(const unsigned char *p, size_t n)
{
    uint32_t a = 1, b = 0;
    while (n) {
        size_t count = n < 5552 ? n : 5552; /* reduce before either sum can overflow */
        n -= count;
        while (count--) {
            a += *p++;
            b += a;
        }
        a %= 65521;
        b %= 65521;
    }
    return b << 16 | a;
}

static const char *decode_window(Reader r, uint64_t source_size, const unsigned char *source,
                                 int flags, FILE *output, uint64_t *written, uint64_t limit)
{
    uint64_t size, data, code, addr;
    if (!integer(next, &r, &size) || !size || size > LIMIT || size > limit - *written)
        return "Invalid or oversized xdelta target window.";
    if (next(&r) != 0)
        return "Compressed xdelta sections are not supported.";
    if (!integer(next, &r, &data) || !integer(next, &r, &code) || !integer(next, &r, &addr))
        return "Invalid xdelta section lengths.";
    uint32_t checksum = 0;
    if (flags & 4) {
        Reader bytes;
        if (!take(&r, 4, &bytes))
            return "Missing xdelta checksum.";
        for (int i = 0; i < 4; i++)
            checksum = checksum << 8 | bytes.p[i];
    }
    Window w = {.source = source, .src_size = source_size, .size = size};
    if (!take(&r, data, &w.data) || !take(&r, code, &w.code) ||
        !take(&r, addr, &w.addr) || r.p != r.end)
        return "Invalid xdelta section lengths.";
    if (!(w.target = malloc(w.size)))
        return "Not enough memory to apply the xdelta patch.";
    const char *error = "Invalid xdelta instructions.";
    while (w.code.p != w.code.end) {
        Instruction a, b;
        instructions((unsigned)next(&w.code), &a, &b);
        if (!execute(&w, a) || (b.size && !execute(&w, b)))
            goto done;
    }
    if (w.done != w.size || w.data.p != w.data.end || w.addr.p != w.addr.end)
        goto done;
    if ((flags & 4) && adler32(w.target, w.size) != checksum)
        error = "xdelta checksum mismatch. Use a clean, unmodified VS III Japan ISO matching the patch.";
    else if (fwrite(w.target, 1, w.size, output) != w.size)
        error = "Could not write the patched ISO (check free disk space).";
    else {
        *written += size;
        error = NULL;
    }
done:
    free(w.target);
    return error;
}

const char *vcdiff_decode(FILE *source, FILE *patch, FILE *output, uint64_t output_limit,
                          int (*progress)(uint64_t, void *), void *user)
{
    unsigned char header[5];
    if (fread(header, 1, sizeof header, patch) != sizeof header ||
        memcmp(header, "\xd6\xc3\xc4\0", 4))
        return "The patch is not an xdelta/VCDIFF file.";
    if (header[4] & ~4)
        return "This xdelta patch uses secondary compression or a custom code table.";
    if (header[4] & 4) {
        uint64_t len;
        if (!integer(from_file, patch, &len) || len > LIMIT || seek64(patch, len, SEEK_CUR))
            return "Invalid xdelta application header.";
    }
    if (seek64(source, 0, SEEK_END))
        return "Could not read the source ISO.";
    int64_t source_len = tell64(source);
    if (source_len < 0)
        return "Could not read the source ISO size.";
    uint64_t written = 0;
    int flags;
    while ((flags = fgetc(patch)) != EOF) {
        uint64_t src_len = 0, src_pos = 0, delta_len;
        if (flags & ~5)
            return "Unsupported xdelta window type.";
        if (((flags & 1) &&
             (!integer(from_file, patch, &src_len) || !integer(from_file, patch, &src_pos))) ||
            src_pos > (uint64_t)source_len || src_len > (uint64_t)source_len - src_pos)
            return "The source image does not contain the data required by the xdelta patch.";
        if (src_len > SOURCE_LIMIT)
            return "Oversized xdelta source segment.";
        if (!integer(from_file, patch, &delta_len) || !delta_len || delta_len > LIMIT)
            return "Invalid or oversized xdelta window.";
        unsigned char *delta = malloc(delta_len), *src = malloc(src_len ? src_len : 1);
        const char *error;
        if (!delta || !src)
            error = "Not enough memory to apply the xdelta patch.";
        else if (fread(delta, 1, delta_len, patch) != delta_len)
            error = "Truncated xdelta patch.";
        else if (src_len && (seek64(source, src_pos, SEEK_SET) || fread(src, 1, src_len, source) != src_len))
            error = "Could not read the source ISO.";
        else
            error = decode_window((Reader){delta, delta + delta_len}, src_len, src, flags,
                                  output, &written, output_limit);
        free(src);
        free(delta);
        if (error)
            return error;
        int64_t pos = tell64(patch);
        if (pos < 0)
            return "Could not read the xdelta patch position.";
        if (progress && !progress((uint64_t)pos, user))
            return "Installation canceled.";
    }
    if (!written || ferror(patch))
        return "Empty or unreadable xdelta patch.";
    return NULL;
}
