/* zoids_extract: converts the game's disc files into the port's data directory.

   usage: zoids_extract <disc files dir | disc image .iso/.gcm/.ciso> <output dir> [--game bl|vs3] [--check] [--only TEXT] [--details N] [--progress] [--bl-content]
     --game      which game's files: bl (Battle Legends) or vs3 (Zoids VS III); default: auto
                 from the game id at the start of <disc files dir>/../sys/boot.bin
     --check     convert and report, write nothing (image unpacking is retained)
     --only      only files whose path contains TEXT
     --details   print up to N example lines per issue kind (default 2)
     --progress  emit PROGRESS done/total lines for the file conversion pass
     --bl-content  Battle Legends (GZSE) or Zoids VS. II Japan (GZSJ) data used only as
                 extra content for VS III's Battle Legends campaign: implies --game bl, and
                 files whose layout does not convert (VS. II Japan's n_Zoid.dat) are skipped
                 instead of failing the extraction
     zoids_extract <VS. II Japan image> <output dir> --jp-voices
                 extract only the pilot DTK clips, without converting other data

   HSD archives are converted (hsd_convert.c); other files are copied unchanged until
   their converters exist. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "extract_paths.h"

/* ---- file system, UTF-8 paths (some disc files have Shift-JIS names) ---- */
#ifdef _WIN32

static int u8_isdir(const char *path)
{
    wchar_t *w = widen(path);
    DWORD a = GetFileAttributesW(w);
    free(w);
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
}

static int u8_isfile(const char *path)
{
    wchar_t *w = widen(path);
    DWORD a = GetFileAttributesW(w);
    free(w);
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

static int u8_remove(const char *path, int dir)
{
    wchar_t *w = widen(path);
    int ok = dir ? RemoveDirectoryW(w) : DeleteFileW(w);
    free(w);
    return ok != 0;
}

/* entry names of a directory (malloc'd), NULL if it cannot be opened */
static char **u8_listdir(const char *path, size_t *count)
{
    char pattern[1100];
    wchar_t *w;
    WIN32_FIND_DATAW fd;
    HANDLE h;
    char **names = NULL;
    size_t n = 0;
    snprintf(pattern, sizeof pattern, "%s/*", path);
    w = widen(pattern);
    h = FindFirstFileW(w, &fd);
    free(w);
    if (h == INVALID_HANDLE_VALUE)
        return NULL;
    do {
        if (!wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L".."))
            continue;
        names = realloc(names, (n + 1) * sizeof *names);
        names[n++] = narrow(fd.cFileName);
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    *count = n;
    return names ? names : calloc(1, sizeof *names);
}
#else
#include <dirent.h>
#include <sys/stat.h>

static int u8_isdir(const char *path)
{
    struct stat st;
    return stat(path, &st) == 0 && S_ISDIR(st.st_mode);
}
static int u8_isfile(const char *path)
{
    struct stat st;
    return stat(path, &st) == 0 && S_ISREG(st.st_mode);
}
static int u8_remove(const char *path, int dir)
{
    (void)dir;
    return remove(path) == 0;
}
static char **u8_listdir(const char *path, size_t *count)
{
    DIR *d = opendir(path);
    struct dirent *e;
    char **names = NULL;
    size_t n = 0;
    if (!d)
        return NULL;
    while ((e = readdir(d)) != NULL) {
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, ".."))
            continue;
        names = realloc(names, (n + 1) * sizeof *names);
        names[n++] = strdup(e->d_name);
    }
    closedir(d);
    *count = n;
    return names ? names : calloc(1, sizeof *names);
}
#endif

#include "hsd_convert.h"
#include "raw_convert.h"
#include "gcm_unpack.h"

#define DATA_FORMAT_VERSION 1

typedef struct Agg {
    char key[96];
    unsigned count, files;
    char examples[8][320];
    unsigned nex;
    char last_file[256];
} Agg;

static struct {
    const char *in, *out, *only;
    int check, progress, bl_content;
    unsigned converted, total;
    unsigned details;
    unsigned files, hsd, hsd_ok, hsd_issues, copied, failed;
    unsigned long long in_bytes, out_bytes, hsd_in, hsd_out;
    unsigned long long unexplained, unreachable, dead;
    Agg *agg;
    size_t nagg;
    struct { const char *kind; unsigned ok, failed; } raw[32];
    size_t nraw;
} g;

static void count_raw(const char *kind, int ok)
{
    size_t i;
    for (i = 0; i < g.nraw && strcmp(g.raw[i].kind, kind); i++)
        ;
    if (i == g.nraw && g.nraw < 32)
        g.raw[g.nraw++].kind = kind;
    if (i < 32)
        *(ok ? &g.raw[i].ok : &g.raw[i].failed) += 1;
}

static void *read_file(const char *path, size_t *size)
{
    FILE *f = u8_fopen(path, "rb");
    long n;
    void *buf;
    if (!f)
        return NULL;
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    buf = malloc(n > 0 ? (size_t)n : 1);
    if (buf && fread(buf, 1, (size_t)n, f) != (size_t)n) {
        free(buf);
        buf = NULL;
    }
    fclose(f);
    *size = (size_t)n;
    return buf;
}

static void make_parents(char *path)
{
    char *p;
    for (p = path + 1; *p; p++) {
        if (*p == '/' || *p == '\\') {
            char ch = *p;
            *p = 0;
            u8_mkdir(path);
            *p = ch;
        }
    }
}

static int remove_tree(const char *path)
{
    size_t n = 0, i;
    char **names = u8_listdir(path, &n);
    int ok = 1;
    if (!names)
        return 0;
    for (i = 0; i < n; i++) {
        size_t len = strlen(path) + strlen(names[i]) + 2;
        char *child = malloc(len);
        if (!child) {
            ok = 0;
        } else {
            snprintf(child, len, "%s/%s", path, names[i]);
            if (u8_isdir(child) ? !remove_tree(child) : !u8_remove(child, 0))
                ok = 0;
            free(child);
        }
        free(names[i]);
    }
    free(names);
    return ok && u8_remove(path, 1);
}

static int write_file(const char *path, const void *data, size_t size)
{
    char tmp[1024];
    FILE *f;
    snprintf(tmp, sizeof tmp, "%s", path);
    make_parents(tmp);
    f = u8_fopen(path, "wb");
    if (!f)
        return 0;
    if (fwrite(data, 1, size, f) != size) {
        fclose(f);
        return 0;
    }
    return fclose(f) == 0;
}

static void add_issue(const char *rel, const HsdIssue *is)
{
    size_t i;
    Agg *a = NULL;
    for (i = 0; i < g.nagg; i++)
        if (!strcmp(g.agg[i].key, is->key)) {
            a = &g.agg[i];
            break;
        }
    if (!a) {
        g.agg = realloc(g.agg, (g.nagg + 1) * sizeof *g.agg);
        a = &g.agg[g.nagg++];
        memset(a, 0, sizeof *a);
        snprintf(a->key, sizeof a->key, "%s", is->key);
    }
    a->count++;
    if (strcmp(a->last_file, rel)) {
        a->files++;
        snprintf(a->last_file, sizeof a->last_file, "%s", rel);
    }
    if (a->nex < 8 && a->nex < g.details)
        snprintf(a->examples[a->nex++], sizeof a->examples[0], "%s: %s", rel, is->detail);
}

static void process(const char *rel)
{
    char src[1024], dst[1024];
    size_t size;
    unsigned char *buf;
    snprintf(src, sizeof src, "%s/%s", g.in, rel);
    snprintf(dst, sizeof dst, "%s/%s", g.out, rel);
    buf = read_file(src, &size);
    if (!buf) {
        fprintf(stderr, "cannot read %s\n", src);
        g.failed++;
        return;
    }
    g.files++;
    g.in_bytes += size;
    if (hsd_is_archive(buf, size)) {
        HsdResult r;
        size_t i;
        hsd_convert(buf, size, &r);
        g.hsd++;
        g.hsd_in += size;
        g.unexplained += r.unexplained;
        g.unreachable += r.unreachable;
        g.dead += r.dead;
        for (i = 0; i < r.nb_issues; i++)
            add_issue(rel, &r.issues[i]);
        if (r.nb_issues)
            g.hsd_issues++;
        else
            g.hsd_ok++;
        if (r.out) {
            g.hsd_out += r.out_size;
            g.out_bytes += r.out_size;
            if (!g.check && !write_file(dst, r.out, r.out_size)) {
                fprintf(stderr, "cannot write %s\n", dst);
                g.failed++;
            }
        } else {
            g.failed++;
        }
        hsd_result_free(&r);
    } else {
        const char *kind = NULL;
        char err[256];
        unsigned char *out = NULL;
        size_t out_size = 0;
        RawResult rr = raw_convert(rel, buf, size, &out, &out_size, &kind, err, sizeof err);
        if (rr == RAW_FAILED) {
            if (g.bl_content) {
                /* Not needed by VS III's Battle Legends campaign: leave it out. */
                printf("skipped %s (%s): %s\n", rel, kind, err);
                free(buf);
                return;
            }
            fprintf(stderr, "%s (%s): %s\n", rel, kind, err);
            count_raw(kind, 0);
            g.failed++;
            free(buf);
            return;
        }
        if (rr == RAW_CONVERTED)
            count_raw(kind, 1);
        else
            g.copied++;
        if (out) {
            free(buf);
            buf = out;
            size = out_size;
        }
        g.out_bytes += size;
        if (!g.check && !write_file(dst, buf, size)) {
            fprintf(stderr, "cannot write %s\n", dst);
            g.failed++;
        }
    }
    free(buf);
}

static int cmp_str(const void *a, const void *b) { return strcmp(*(char *const *)a, *(char *const *)b); }

/* rel: path relative to g.in ("" for the root); files in sorted order */
static void walk(const char *rel, int count_only)
{
    char dir[1024];
    char **names;
    size_t n = 0, i;
    snprintf(dir, sizeof dir, "%s%s%s", g.in, *rel ? "/" : "", rel);
    names = u8_listdir(dir, &n);
    if (!names) {
        if (!count_only) {
            fprintf(stderr, "cannot open %s\n", dir);
            g.failed++;
        }
        return;
    }
    qsort(names, n, sizeof *names, cmp_str);
    for (i = 0; i < n; i++) {
        char child[1024], full[1024];
        snprintf(child, sizeof child, "%s%s%s", rel, *rel ? "/" : "", names[i]);
        snprintf(full, sizeof full, "%s/%s", g.in, child);
        if (u8_isdir(full))
            walk(child, count_only);
        else if (!g.only || strstr(child, g.only)) {
            if (count_only)
                g.total++;
            else {
                process(child);
                if (g.progress) {
                    g.converted++;
                    if (g.converted % 16 == 0 || g.converted == g.total) {
#ifdef __ANDROID__
                        import_progress(2, g.converted, g.total);
#endif
                        printf("PROGRESS %u/%u\n", g.converted, g.total);
                        fflush(stdout);
                    }
                }
            }
        }
        free(names[i]);
    }
    free(names);
}

static int cmp_agg(const void *a, const void *b)
{
    const Agg *x = a, *y = b;
    return y->files != x->files ? (int)y->files - (int)x->files : (int)y->count - (int)x->count;
}

static int extract(int argc, char **argv)
{
    if (argc == 4 && !strcmp(argv[3], "--jp-voices"))
        return gcm_unpack_jp_voices(argv[1], argv[2]) ? 0 : 1;

    int i;
    int game = -1; /* -1 = not given: detect from sys/boot.bin */
    size_t k;
    char disc[1024], disc_files[1024];
    int image = 0;
    g.details = 2;
    for (i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--check"))
            g.check = 1;
        else if (!strcmp(argv[i], "--progress"))
            g.progress = 1;
        else if (!strcmp(argv[i], "--bl-content")) {
            g.bl_content = 1;
            game = RAW_GAME_BL;
        } else if (!strcmp(argv[i], "--game") && i + 1 < argc) {
            const char *v = argv[++i];
            if (!strcmp(v, "bl"))
                game = RAW_GAME_BL;
            else if (!strcmp(v, "vs3"))
                game = RAW_GAME_VS3;
            else {
                fprintf(stderr, "unknown game %s (bl or vs3)\n", v);
                return 1;
            }
        } else if (!strcmp(argv[i], "--only") && i + 1 < argc)
            g.only = argv[++i];
        else if (!strcmp(argv[i], "--details") && i + 1 < argc)
            g.details = (unsigned)atoi(argv[++i]);
        else if (!g.in)
            g.in = argv[i];
        else if (!g.out)
            g.out = argv[i];
        else {
            fprintf(stderr, "unexpected argument %s\n", argv[i]);
            return 1;
        }
    }
    if (!g.in || (!g.out && !g.check)) {
        fprintf(stderr, "usage: zoids_extract <disc files dir | disc image .iso/.gcm/.ciso> <output dir> [--game bl|vs3] [--check] [--only TEXT] [--details N] [--progress] [--bl-content]\n");
        return 1;
    }
    image = u8_isfile(g.in);
    if (image) {
        if (!g.out) {
            fprintf(stderr, "an output directory is required to unpack an image, including with --check\n");
            return 1;
        }
        if (snprintf(disc, sizeof disc, "%s/_disc", g.out) >= (int)sizeof disc ||
            snprintf(disc_files, sizeof disc_files, "%s/files", disc) >= (int)sizeof disc_files) {
            fprintf(stderr, "output path is too long\n");
            return 1;
        }
        make_parents(disc);
        if (!gcm_unpack(g.in, disc))
            return 1;
        g.in = disc_files;
    }
    if (!g.out)
        g.out = ".";
    if (game < 0) {
        /* auto: the game id at the start of the disc's sys/boot.bin ("GZVJ..." = VS III) */
        char path[1024];
        unsigned char *boot;
        size_t n;
        snprintf(path, sizeof path, "%s/../sys/boot.bin", g.in);
        boot = read_file(path, &n);
        if (boot && n >= 6 && !memcmp(boot, "GZVJ", 4))
            game = RAW_GAME_VS3;
        free(boot);
        if (game < 0)
            game = RAW_GAME_BL;
    }
    raw_game = game;
    printf("game: %s\n", raw_game == RAW_GAME_VS3 ? "Zoids VS III" : "Battle Legends");
    if (g.progress) {
        walk("", 1);
        printf("PROGRESS 0/%u\n", g.total);
        fflush(stdout);
    }
    walk("", 0);
    if (!g.check) {
        char path[1024], ver[64];
        snprintf(path, sizeof path, "%s/zoids_data.txt", g.out);
        snprintf(ver, sizeof ver, "zoids_bl data %d\nhsd %u\nraw %u\n", DATA_FORMAT_VERSION, HSD_PORT_VERSION, 1u);
        if (!write_file(path, ver, strlen(ver))) {
            fprintf(stderr, "cannot write %s\n", path);
            g.failed++;
        }
    }
    printf("files %u (%.1f MB)  HSD archives %u: clean %u, with issues %u  copied %u  failed %u\n", g.files,
           g.in_bytes / 1048576.0, g.hsd, g.hsd_ok, g.hsd_issues, g.copied, g.failed);
    printf("HSD %.1f MB -> %.1f MB   dead-data pointers skipped %llu   unexplained pointers %llu (outside objects %llu)\n",
           g.hsd_in / 1048576.0, g.hsd_out / 1048576.0, g.dead, g.unexplained, g.unreachable);
    for (k = 0; k < g.nraw; k++)
        printf("  raw %-6s converted %u  failed %u\n", g.raw[k].kind, g.raw[k].ok, g.raw[k].failed);
    qsort(g.agg, g.nagg, sizeof *g.agg, cmp_agg);
    for (k = 0; k < g.nagg; k++) {
        unsigned e;
        printf("  %5u files %7u x  %s\n", g.agg[k].files, g.agg[k].count, g.agg[k].key);
        for (e = 0; e < g.agg[k].nex; e++)
            printf("        %s\n", g.agg[k].examples[e]);
    }
    if (image && !g.check && !g.failed && !remove_tree(disc)) {
        fprintf(stderr, "cannot remove temporary disc directory %s\n", disc);
        return 1;
    }
    return g.failed ? 1 : 0;
}

#ifdef _WIN32
/* CreateProcessW and SDL pass Unicode paths; the plain Windows main receives ANSI argv. */
int wmain(int argc, wchar_t **wide_argv)
{
    char **argv = calloc((size_t)argc + 1, sizeof *argv);
    if (!argv)
        return 1;
    int i = 0;
    while (i < argc && (argv[i] = narrow(wide_argv[i])))
        i++;
    int result = i == argc ? extract(argc, argv) : 1;
    while (i)
        free(argv[--i]);
    free(argv);
    return result;
}
#elif defined(__ANDROID__)
#include <jni.h>
// The Android launcher serializes imports. These references live only for this call.
static _Thread_local JNIEnv *env;
static _Thread_local jobject receiver;
static _Thread_local jmethodID report, decode;
static _Thread_local int last_progress;

void import_progress(int phase, unsigned done, unsigned total)
{
    if (!total) return;
    int percent = (unsigned long long)done * 100 / total;
    if (last_progress == phase * 101 + percent) return;
    last_progress = phase * 101 + percent;
    (*env)->CallVoidMethod(env, receiver, report, phase, percent);
}

char *import_disc_name(const char *name)
{
    size_t len = strlen(name);
    if (len > 255) return NULL;
    for (size_t i = 0; i < len; ++i) {
        if ((unsigned char)name[i] < 128) continue;
        jbyteArray bytes = (*env)->NewByteArray(env, len);
        if (!bytes) return NULL;
        (*env)->SetByteArrayRegion(env, bytes, 0, len, (const jbyte *)name);
        jstring text = (*env)->CallObjectMethod(env, receiver, decode, bytes);
        (*env)->DeleteLocalRef(env, bytes);
        if (!text) return NULL;
        const char *p = (*env)->GetStringUTFChars(env, text, NULL);
        char *copy = p ? strdup(p) : NULL;
        if (p) (*env)->ReleaseStringUTFChars(env, text, p);
        (*env)->DeleteLocalRef(env, text);
        return copy;
    }
    return strdup(name);
}

JNIEXPORT jboolean JNICALL Java_org_zoidspc_app_DiscImport_convert(
    JNIEnv *e, jobject self, jstring image, jstring output, jboolean bl)
{
    env = e;
    receiver = self;
    last_progress = -1;
    jclass cls = (*e)->GetObjectClass(e, self);
    report = (*e)->GetMethodID(e, cls, "progress", "(II)V");
    decode = (*e)->GetMethodID(e, cls, "decode", "([B)Ljava/lang/String;");
    if (!report || !decode) return JNI_FALSE;
    const char *in = (*e)->GetStringUTFChars(e, image, NULL);
    const char *out = (*e)->GetStringUTFChars(e, output, NULL);
    char *args[] = {"zoids_extract", (char *)in, (char *)out, "--progress", "--bl-content"};
    int ok = in && out && !extract(bl ? 5 : 4, args);
    free(g.agg);
    memset(&g, 0, sizeof g);
    if (in) (*e)->ReleaseStringUTFChars(e, image, in);
    if (out) (*e)->ReleaseStringUTFChars(e, output, out);
    env = NULL;
    receiver = NULL;
    return ok;
}
#else
int main(int argc, char **argv) { return extract(argc, argv); }
#endif
