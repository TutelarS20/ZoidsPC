#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#define _FILE_OFFSET_BITS 64
#endif
#include "gcm_unpack.h"
#include "extract_paths.h"

#include <stdint.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#ifdef _WIN32
#define seek_file(f, o) _fseeki64(f, (int64_t)(o), SEEK_SET)
#else
#include <sys/types.h>
#define seek_file(f, o) fseeko(f, (off_t)(o), SEEK_SET)
#endif

typedef struct {
    FILE *file;
    uint32_t block_size;
    unsigned char map[0x7ff8];
    uint32_t blocks_before[0x7ff8];
} Disc;

static uint32_t be32(const unsigned char *p)
{
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

static uint32_t le32(const unsigned char *p)
{
    return (uint32_t)p[3] << 24 | (uint32_t)p[2] << 16 | (uint32_t)p[1] << 8 | p[0];
}

static int disc_read(Disc *d, uint64_t offset, void *buf, size_t len)
{
    unsigned char *p = buf;
    while (len) {
        size_t n = len;
        uint64_t physical = offset;
        if (d->block_size) {
            uint64_t block = offset / d->block_size;
            uint32_t within = (uint32_t)(offset % d->block_size);
            if (block >= sizeof d->map || d->map[block] > 1)
                return 0;
            if (n > d->block_size - within)
                n = d->block_size - within;
            if (!d->map[block]) {
                memset(p, 0, n);
                goto next;
            }
            physical = 0x8000ULL + (uint64_t)d->blocks_before[block] * d->block_size + within;
        }
        if (physical > INT64_MAX || seek_file(d->file, physical) || fread(p, 1, n, d->file) != n)
            return 0;
    next:
        p += n;
        offset += n;
        len -= n;
    }
    return 1;
}

static char *join(const char *a, const char *b)
{
    size_t na = strlen(a), nb = strlen(b);
    char *p;
    if (na > SIZE_MAX - nb - 2)
        return NULL;
    p = malloc(na + nb + 2);
    if (p)
        sprintf(p, "%s/%s", a, b);
    return p;
}

static int write_data(const char *path, const void *data, size_t size)
{
    FILE *f = u8_fopen(path, "wb");
    int ok;
    if (!f)
        return 0;
    ok = fwrite(data, 1, size, f) == size;
    if (fclose(f))
        ok = 0;
    return ok;
}

static char *join_disc_name(const char *dir, const char *name)
{
    char *path = NULL;
#ifdef _WIN32
    /* Disc names are ASCII or Shift-JIS; validate after decoding multibyte characters. */
    wchar_t wide[MAX_PATH];
    if (!MultiByteToWideChar(932, MB_ERR_INVALID_CHARS, name, -1, wide, MAX_PATH))
        return NULL;
    size_t len = wcslen(wide);
    if (!len || wide[len - 1] == L'.' || wide[len - 1] == L' ' ||
        wcspbrk(wide, L"<>:\"/\\|?*"))
        return NULL;
    for (size_t i = 0; i < len; i++)
        if (wide[i] < 32)
            return NULL;
    /* Win32 treats device names as special even with an extension. */
    size_t stem = wcscspn(wide, L".");
    while (stem && wide[stem - 1] == L' ')
        stem--;
    if ((stem == 3 && (!_wcsnicmp(wide, L"CON", 3) || !_wcsnicmp(wide, L"PRN", 3) ||
                       !_wcsnicmp(wide, L"AUX", 3) || !_wcsnicmp(wide, L"NUL", 3))) ||
        (stem == 4 && wcschr(L"0123456789\u00b9\u00b2\u00b3", wide[3]) &&
                       (!_wcsnicmp(wide, L"COM", 3) || !_wcsnicmp(wide, L"LPT", 3))) ||
        (stem == 6 && !_wcsnicmp(wide, L"CONIN$", 6)) ||
        (stem == 7 && !_wcsnicmp(wide, L"CONOUT$", 7)))
        return NULL;
    char *utf8 = narrow(wide);
    if (utf8)
        path = join(dir, utf8);
    free(utf8);
#elif defined(__ANDROID__)
    char *utf8 = import_disc_name(name);
    if (utf8 && *utf8 && strcmp(utf8, ".") && strcmp(utf8, "..") && !strpbrk(utf8, "/\\:"))
        path = join(dir, utf8);
    free(utf8);
#else
    if (*name && strcmp(name, ".") && strcmp(name, "..") && !strpbrk(name, "/\\:"))
        path = join(dir, name);
#endif
    return path;
}

static int equals_ascii(const char *a, const char *b)
{
    while (*a && *b && tolower((unsigned char)*a) == (unsigned char)*b)
        a++, b++;
    return !*a && !*b;
}

static int unpack(const char *image, const char *dest, int voices)
{
    Disc *d = calloc(1, sizeof *d);
    unsigned char header[0x440], *fst = NULL, buffer[65536];
    char *sys = NULL, *files = NULL, *boot = NULL;
    char **dirs = NULL;
    uint32_t *ends = NULL, count, fst_size, i, depth = 0;
    uint64_t total = 0, done = 0;
    unsigned next_progress = 5, voice_count = 0;
    uint32_t voice_begin = 0, voice_end = 0;
    int ok = 0;
    if (!d || !(d->file = u8_fopen(image, "rb"))) {
        fprintf(stderr, "cannot open disc image %s\n", image);
        goto out;
    }
    if (fread(header, 1, 8, d->file) != 8) {
        fprintf(stderr, "cannot read disc image %s; for unsupported formats convert to a plain .iso with Dolphin (right click > Convert File > ISO)\n", image);
        goto out;
    }
    if (!memcmp(header, "RVZ\1", 4) || !memcmp(header, "WIA\1", 4) ||
        !memcmp(header, "WBFS", 4) || le32(header) == 0xb10bc001) {
        fprintf(stderr, "unsupported disc image; convert it to a plain .iso with Dolphin (right click > Convert File > ISO)\n");
        goto out;
    }
    if (!memcmp(header, "CISO", 4)) {
        uint32_t n = 0;
        d->block_size = le32(header + 4);
        if (!d->block_size || fread(d->map, 1, sizeof d->map, d->file) != sizeof d->map) {
            fprintf(stderr, "invalid or unreadable CISO header\n");
            goto out;
        }
        for (i = 0; i < sizeof d->map; i++) {
            d->blocks_before[i] = n;
            if (d->map[i] == 1)
                n++;
        }
    }
    if (!disc_read(d, 0, header, sizeof header)) {
        fprintf(stderr, "cannot read disc image header; for unsupported formats convert to a plain .iso with Dolphin (right click > Convert File > ISO)\n");
        goto out;
    }
    if (be32(header + 0x1c) != 0xc2339f3d || !memcmp(header + 0x200, "NKIT", 4)) {
        fprintf(stderr, "unsupported disc image; convert it to a plain .iso with Dolphin (right click > Convert File > ISO)\n");
        goto out;
    }
    if (voices && memcmp(header, "GZSJ", 4)) {
        fprintf(stderr, "Japanese voices require Zoids VS. II (Japan), disc ID GZSJ\n");
        goto out;
    }
    fst_size = be32(header + 0x428);
#ifdef __ANDROID__
    if (fst_size > 16 * 1024 * 1024) goto out;
#endif
    if (fst_size < 12 || !(fst = malloc(fst_size)) ||
        !disc_read(d, be32(header + 0x424), fst, fst_size)) {
        fprintf(stderr, "invalid or unreadable disc FST\n");
        goto out;
    }
    count = be32(fst + 8);
    if (fst[0] != 1 || !count || count > fst_size / 12) {
        fprintf(stderr, "invalid disc FST root\n");
        goto out;
    }
    dirs = calloc(count, sizeof *dirs);
    ends = calloc(count, sizeof *ends);
    if (!dirs || !ends) {
        fprintf(stderr, "out of memory reading disc FST\n");
        goto out;
    }
    if (!voices)
        for (i = 1; i < count; i++)
            if (fst[i * 12] == 0)
                total += be32(fst + i * 12 + 8);
#ifdef __ANDROID__
    if (count > 65536 || total > 1600000000ULL) goto out;
#endif
    if (u8_mkdir(dest)) {
        fprintf(stderr, "cannot create %s (it may already exist): %s\n", dest, strerror(errno));
        goto out;
    }
    files = join(dest, voices ? "" : "files");
    if (!voices) {
        sys = join(dest, "sys");
        boot = sys ? join(sys, "boot.bin") : NULL;
    }
    if (!files || (!voices && (!sys || !boot || u8_mkdir(sys) || u8_mkdir(files) ||
                               !write_data(boot, header, sizeof header)))) {
        fprintf(stderr, "cannot create disc extraction files (disk full or permission denied)\n");
        goto out;
    }
    dirs[0] = files;
    ends[0] = count;
    printf("unpacking 0%%\n");
    fflush(stdout);
    for (i = 1; i < count; i++) {
        unsigned char *entry = fst + i * 12;
        uint32_t name_offset = (uint32_t)entry[1] << 16 | (uint32_t)entry[2] << 8 | entry[3];
        size_t strings = (size_t)count * 12, remain;
        const char *name;
        char *path;
        while (depth && i >= ends[depth]) {
            free(dirs[depth]);
            dirs[depth--] = NULL;
        }
        if (name_offset >= fst_size - strings) {
            fprintf(stderr, "invalid disc FST name\n");
            goto out;
        }
        name = (const char *)fst + strings + name_offset;
        remain = fst_size - strings - name_offset;
        if (!memchr(name, 0, remain)) {
            fprintf(stderr, "unterminated disc FST name\n");
            goto out;
        }
        if (voices) {
            if (entry[0] == 1) {
                uint32_t end = be32(entry + 8);
                if (end <= i || end > ends[depth] || be32(entry + 4) >= i) {
                    fprintf(stderr, "invalid disc FST directory\n");
                    goto out;
                }
                if (!depth && equals_ascii(name, "voice")) {
                    /* Keep voice/ as the implicit root so dest can be named voice-jp. */
                    voice_begin = i;
                    voice_end = end;
                    dirs[++depth] = join(dest, "");
                    if (!dirs[depth])
                        goto out;
                    ends[depth] = end;
                    continue;
                }
                if (depth != 1 || strlen(name) != 2 ||
                    !isdigit((unsigned char)name[0]) || !isdigit((unsigned char)name[1])) {
                    i = end - 1;
                    continue;
                }
            } else if (entry[0] == 0) {
                size_t len = strlen(name);
                uint32_t bytes = be32(entry + 8);
                if (depth != 2 || len <= 4 || !equals_ascii(name + len - 4, ".adp"))
                    continue;
                if (!bytes || bytes % 32) {
                    fprintf(stderr, "invalid Japanese DTK clip %s\n", name);
                    goto out;
                }
                voice_count++;
                while ((uint64_t)(i - voice_begin) * 100 / (voice_end - voice_begin) >= next_progress) {
                    printf("unpacking %u%%\n", next_progress);
                    fflush(stdout);
                    next_progress += 5;
                }
            }
        }
        path = join_disc_name(dirs[depth], name);
#ifdef __ANDROID__
        if (path && (depth > 48 || strlen(path) > 900)) {
            free(path);
            path = NULL;
        }
#endif
        if (!path) {
            fprintf(stderr, "invalid disc FST path or out of memory unpacking disc\n");
            goto out;
        }
        if (entry[0] == 1) {
            uint32_t end = be32(entry + 8);
            if (be32(entry + 4) >= i || end <= i || end > ends[depth] || u8_mkdir(path)) {
                fprintf(stderr, "invalid or unwritable disc directory %s\n", path);
                free(path);
                goto out;
            }
            dirs[++depth] = path;
            ends[depth] = end;
        } else if (entry[0] == 0) {
            uint64_t offset = be32(entry + 4), left = be32(entry + 8);
            FILE *f = u8_fopen(path, "wb");
            if (!f) {
                fprintf(stderr, "cannot write %s: %s\n", path, strerror(errno));
                free(path);
                goto out;
            }
            while (left) {
                size_t n = left > sizeof buffer ? sizeof buffer : (size_t)left;
                if (!disc_read(d, offset, buffer, n) || fwrite(buffer, 1, n, f) != n) {
                    fprintf(stderr, "cannot read image or write %s (disk full or unreadable image)\n", path);
                    fclose(f);
                    free(path);
                    goto out;
                }
                offset += n;
                left -= n;
                done += n;
#ifdef __ANDROID__
                import_progress(1, (unsigned)done, (unsigned)total);
#endif
                while (total && next_progress <= 100 && done * 100 / total >= next_progress) {
                    printf("unpacking %u%%\n", next_progress);
                    fflush(stdout);
                    next_progress += 5;
                }
            }
            if (fclose(f)) {
                fprintf(stderr, "cannot finish writing %s (disk full)\n", path);
                free(path);
                goto out;
            }
            free(path);
        } else {
            fprintf(stderr, "invalid disc FST entry\n");
            free(path);
            goto out;
        }
    }
    if (voices && !voice_count) {
        fprintf(stderr, "no pilot voice files were found on this disc\n");
        goto out;
    }
    if (voices)
        printf("extracted %u Japanese voice files\n", voice_count);
    if (!total)
        printf("unpacking 100%%\n");
    ok = 1;
out:
    if (dirs) {
        while (depth)
            free(dirs[depth--]);
    }
    free(dirs);
    free(ends);
    free(fst);
    free(boot);
    free(sys);
    free(files);
    if (d) {
        if (d->file)
            fclose(d->file);
        free(d);
    }
    return ok;
}

int gcm_unpack(const char *image, const char *dest) { return unpack(image, dest, 0); }
int gcm_unpack_jp_voices(const char *image, const char *dest) { return unpack(image, dest, 1); }
