/* Memory card storage on the host: one directory per slot (<save>/card_a, <save>/card_b).
   Each card file is <name>.dat (the data) plus <name>.stat (the game's CARDStat bytes).
   Names are kept readable; characters that are not safe in file names become %XX. */
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <direct.h>
#define card_mkdir _mkdir
#define card_seek _fseeki64
#else
#define card_mkdir(path) mkdir(path, 0700)
#define card_seek fseeko
#endif

#include "port.h"
#include "port_host.h"

static void slot_dir(int chan, char *out, size_t n)
{
    snprintf(out, n, "%s/card_%c", g_port.save_root, 'a' + chan);
}

static void ensure_dirs(int chan)
{
    char d[1024];
    card_mkdir(g_port.save_root);
    slot_dir(chan, d, sizeof d);
    card_mkdir(d);
}

static int safe_char(int c)
{
    return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || c == '-' ||
           c == '.' || c == ' ';
}

static void file_path(int chan, const char *name, const char *ext, char *out, size_t n)
{
    char enc[3 * 32 + 1];
    size_t k = 0;
    for (const unsigned char *p = (const unsigned char *)name; *p && k + 3 < sizeof enc; p++) {
        if (safe_char(*p))
            enc[k++] = (char)*p;
        else
            k += (size_t)snprintf(enc + k, sizeof enc - k, "%%%02X", *p);
    }
    enc[k] = 0;
    char d[1024];
    slot_dir(chan, d, sizeof d);
    snprintf(out, n, "%s/%s%s", d, enc, ext);
}

static void decode_name(const char *enc, size_t len, char *out, size_t n)
{
    size_t k = 0;
    for (size_t i = 0; i < len && k + 1 < n; i++) {
        if (enc[i] == '%' && i + 2 < len) {
            char hex[3] = {enc[i + 1], enc[i + 2], 0};
            out[k++] = (char)strtol(hex, NULL, 16);
            i += 2;
        } else {
            out[k++] = enc[i];
        }
    }
    out[k] = 0;
}

int port_card_list(int chan, int index, char *name, int name_size, long long *size)
{
    char d[1024];
    slot_dir(chan, d, sizeof d);
    DIR *dir = opendir(d);
    if (!dir)
        return 0;
    int i = 0, found = 0;
    struct dirent *e;
    while ((e = readdir(dir))) {
        size_t len = strlen(e->d_name);
        if (len < 5 || strcmp(e->d_name + len - 4, ".dat"))
            continue;
        if (i++ != index)
            continue;
        decode_name(e->d_name, len - 4, name, (size_t)name_size);
        if (size)
            *size = port_card_size(chan, name);
        found = 1;
        break;
    }
    closedir(dir);
    return found;
}

long long port_card_size(int chan, const char *name)
{
    char p[1200];
    struct stat st;
    file_path(chan, name, ".dat", p, sizeof p);
    if (stat(p, &st))
        return -1;
    return (long long)st.st_size;
}

int port_card_create(int chan, const char *name, long long size)
{
    char p[1200];
    ensure_dirs(chan);
    file_path(chan, name, ".dat", p, sizeof p);
    FILE *f = fopen(p, "wb");
    if (!f)
        return 0;
    static const char zero[8192];
    for (long long left = size; left > 0; left -= (long long)sizeof zero)
        fwrite(zero, 1, left < (long long)sizeof zero ? (size_t)left : sizeof zero, f);
    fclose(f);
    return 1;
}

int port_card_delete(int chan, const char *name)
{
    char p[1200];
    file_path(chan, name, ".stat", p, sizeof p);
    remove(p);
    file_path(chan, name, ".dat", p, sizeof p);
    return remove(p) == 0;
}

long long port_card_io(int chan, const char *name, void *buf, long long offset, long long length, int write)
{
    char p[1200];
    file_path(chan, name, ".dat", p, sizeof p);
    FILE *f = fopen(p, write ? "r+b" : "rb");
    if (!f)
        return -1;
    long long done = -1;
    if (!card_seek(f, offset, SEEK_SET))
        done = (long long)(write ? fwrite(buf, 1, (size_t)length, f) : fread(buf, 1, (size_t)length, f));
    fclose(f);
    return done;
}

int port_card_meta(int chan, const char *name, void *buf, int length, int write)
{
    char p[1200];
    file_path(chan, name, ".stat", p, sizeof p);
    FILE *f = fopen(p, write ? "wb" : "rb");
    if (!f)
        return 0;
    size_t n = write ? fwrite(buf, 1, (size_t)length, f) : fread(buf, 1, (size_t)length, f);
    fclose(f);
    return n == (size_t)length;
}
