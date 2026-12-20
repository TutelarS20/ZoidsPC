/* Host side of the port layer: memory, disc files, time, logging. */
#include <ctype.h>
#include <dirent.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#ifdef _WIN32
#include <windows.h>
#include <timeapi.h>
#endif

#include "port.h"
#include "port_game.h"
#include "port_host.h"
#include "config_file.h"

/* ---- memory --------------------------------------------------------------------------- */

#define ARENA_SIZE (256u << 20)
static uint8_t *arena;

static void arena_init(void)
{
    if (!arena) {
#ifdef _WIN32
        /* own pages with an inaccessible page on each side: the game manages the arena with
           its own allocators, and a write past either end faults right there instead of
           corrupting the C runtime's heap (VirtualAlloc memory starts zeroed) */
        uint8_t *base = VirtualAlloc(NULL, ARENA_SIZE + 2 * 4096, MEM_RESERVE, PAGE_NOACCESS);
        if (base && VirtualAlloc(base + 4096, ARENA_SIZE, MEM_COMMIT, PAGE_READWRITE))
            arena = base + 4096;
#else
        arena = aligned_alloc(64, ARENA_SIZE);
        if (arena)
            memset(arena, 0, ARENA_SIZE);
#endif
        if (!arena)
            port_fatal("cannot allocate the %u MB arena\n", ARENA_SIZE >> 20);
    }
}

void *port_arena_lo(void) { arena_init(); return arena; }
void *port_arena_hi(void) { arena_init(); return arena + ARENA_SIZE; }

/* ZOIDS_HEAPCHECK=1: every block gets a header and a 64-byte guard after it; all live blocks
   are checked on each allocation and free, so an overflow is reported right after it happens
   (with the block's size and the address that allocated it). */
#define GUARD 64
#define GUARD_BYTE 0xA5
typedef struct CheckBlock {
    struct CheckBlock *prev, *next;
    unsigned long long size;
    void *caller[16];
} CheckBlock;
static int heapcheck = -1;
static CheckBlock check_head = {&check_head, &check_head, 0, {0}};

static void heap_check_all(const char *where)
{
    for (CheckBlock *b = check_head.next; b != &check_head; b = b->next) {
        unsigned char *g = (unsigned char *)(b + 1) + b->size;
        for (int i = 0; i < GUARD; i++)
            if (g[i] != GUARD_BYTE) {
                port_log("heapcheck (%s): block %p of %llu bytes overflowed (guard byte %d); allocated at:\n", where,
                         (void *)(b + 1), b->size, i);
                for (int k = 0; k < 16 && b->caller[k]; k++)
                    port_log("  0x%llx\n", (unsigned long long)(uintptr_t)b->caller[k]);
                port_fatal("heap overflow\n");
            }
    }
}

#ifdef _WIN32
/* return addresses of the current stack, skipping the first SKIP frames */
static void capture_stack(void **out, int max, int skip)
{
    CONTEXT ctx;
    unsigned long long pcs[48];
    RtlCaptureContext(&ctx);
    int n = port_walk_stack(&ctx, pcs, 48);
    for (int i = skip, k = 0; i < n && k < max; i++, k++)
        out[k] = (void *)(uintptr_t)pcs[i];
}

#endif

static void *port_alloc_checked(unsigned long long size, void *caller)
{
    heap_check_all("alloc");
    CheckBlock *b = calloc(1, sizeof *b + size + GUARD);
    if (!b)
        port_fatal("out of memory (%llu bytes)\n", size);
    b->size = size;
#ifdef _WIN32
    (void)caller;
    capture_stack(b->caller, 16, 3);
#else
    b->caller[0] = caller;
#endif
    memset((unsigned char *)(b + 1) + size, GUARD_BYTE, GUARD);
    b->next = check_head.next, b->prev = &check_head;
    check_head.next->prev = b, check_head.next = b;
    return b + 1;
}

#ifdef _WIN32
/* ZOIDS_HEAPCHECK=page: every block ends where an inaccessible page begins (8-byte aligned),
   so a write past its end faults at the writing instruction (run under lldb); page:N aligns
   blocks to N bytes instead (page:1 or page:4 also catch overflows of a few bytes) */
#define PAGE_MAGIC 0x5A50414745ull
static unsigned long long page_align = 8;
static void *page_alloc(unsigned long long size)
{
    unsigned long long body = (size + page_align - 1) & ~(page_align - 1);
    unsigned long long total = (body + 16 + 4095) & ~4095ull;
    unsigned char *base = VirtualAlloc(NULL, total + 4096, MEM_RESERVE, PAGE_NOACCESS);
    if (!base || !VirtualAlloc(base, total, MEM_COMMIT, PAGE_READWRITE))
        port_fatal("out of memory (%llu bytes)\n", size);
    unsigned char *p = base + total - body;
    memcpy(p - 16, &(unsigned long long){PAGE_MAGIC}, 8);
    memcpy(p - 8, &base, 8);
    return p;
}

#endif

void *port_alloc(unsigned long long size)
{
    if (heapcheck < 0) {
        const char *e = getenv("ZOIDS_HEAPCHECK");
#ifdef _WIN32
        heapcheck = !e ? 0 : !strncmp(e, "page", 4) ? 2 : 1;
        if (heapcheck == 2 && e[4] == ':' && atoi(e + 5) > 0)
            page_align = (unsigned long long)atoi(e + 5);
#else
        heapcheck = e != NULL;
#endif
    }
#ifdef _WIN32
    if (heapcheck == 2)
        return page_alloc(size);
#endif
    if (heapcheck)
        return port_alloc_checked(size, __builtin_return_address(0));
    /* calloc (16-byte aligned on x64) so AddressSanitizer builds can track every block */
    void *p = calloc(1, size ? size : 1);
    if (!p)
        port_fatal("out of memory (%llu bytes)\n", size);
    return p;
}

void port_free(void *p)
{
#ifdef _WIN32
    if (heapcheck == 2 && p) {
        unsigned long long magic;
        unsigned char *base;
        memcpy(&magic, (unsigned char *)p - 16, 8);
        memcpy(&base, (unsigned char *)p - 8, 8);
        if (magic != PAGE_MAGIC)
            port_fatal("port_free: %p was not allocated by port_alloc\n", p);
        VirtualFree(base, 0, MEM_RELEASE);
        return;
    }
#endif
    if (heapcheck > 0 && p) {
        heap_check_all("free");
        CheckBlock *b = (CheckBlock *)p - 1;
        b->prev->next = b->next, b->next->prev = b->prev;
        free(b);
        return;
    }
    free(p);
}

/* ---- disc files ----------------------------------------------------------------------- */

typedef struct Entry {
    char *key;   /* lower-case path relative to the disc root, '/' separators */
    char *path;  /* host path */
    long long size;
} Entry;

static Entry *entries;
static int nentries, centries;

static void add_entry(const char *rel, const char *host, long long size)
{
    if (nentries == centries) {
        centries = centries ? centries * 2 : 1024;
        entries = realloc(entries, centries * sizeof(Entry));
    }
    Entry *e = &entries[nentries++];
    e->key = strdup(rel);
    for (char *c = e->key; *c; c++)
        *c = (char)tolower((unsigned char)*c);
    e->path = strdup(host);
    e->size = size;
}

static void scan(const char *host_dir, const char *rel_dir)
{
    DIR *d = opendir(host_dir);
    if (!d)
        return;
    struct dirent *de;
    while ((de = readdir(d))) {
        if (!strcmp(de->d_name, ".") || !strcmp(de->d_name, ".."))
            continue;
        char host[1024], rel[1024];
        snprintf(host, sizeof host, "%s/%s", host_dir, de->d_name);
        snprintf(rel, sizeof rel, "%s%s%s", rel_dir, *rel_dir ? "/" : "", de->d_name);
        struct stat st;
        if (stat(host, &st))
            continue;
        if (S_ISDIR(st.st_mode))
            scan(host, rel);
        else
            add_entry(rel, host, st.st_size);
    }
    closedir(d);
}

static void dvd_init(void)
{
    if (entries)
        return;
    scan(g_port.disc_root, "");
    if (PORT_IS_VS3) {
        char legacy_root[1024];
        snprintf(legacy_root, sizeof legacy_root, "%s", port_config_vs1_data_dir());
        scan(legacy_root, "vs1");
        port_log("disc: optional Vs. I content at %s\n", legacy_root);
    }
    if (!nentries)
        port_fatal("no files under '%s' (use --disc <extracted files/ dir>)\n", g_port.disc_root);
    port_log("disc: %d files\n", nentries);
}

static int find_entry(const char *key)
{
    for (int i = 0; i < nentries; i++)
        if (!strcmp(entries[i].key, key))
            return i;
    return -1;
}

/* host path of the data-pc copy of a file already scanned from the disc root; the file
   name keeps its case, so this also works where host paths are case-sensitive */
static int data_pc_sibling(const char *host, char *out, size_t out_size, struct stat *st)
{
    const char *root = g_port.disc_root;
    size_t n = strlen(root);
    if (!host || strncmp(host, root, n) || (host[n] != '/' && host[n] != '\\'))
        return 0;
    snprintf(out, out_size, "%s/../data-pc/%s", root, host + n + 1);
    return !stat(out, st) && !S_ISDIR(st->st_mode) && st->st_size > 0;
}

/* cached BL override of a disc entry: the internal key is distinct from the VS III one,
   so find_entry never resolves the request back to the stock entry */
static int bl_override(const char *key, const char *host, long long size)
{
    char bl_key[1024 + 4];
    snprintf(bl_key, sizeof bl_key, "bl/%s", key);
    int cached = find_entry(bl_key);
    if (cached >= 0)
        return cached;
    add_entry(bl_key, host, size);
    port_log("[dvd] BL asset: %s -> %s\n", key, host);
    return nentries - 1;
}

static int bgm_extension(const char *ext)
{
    static const char *const exts[] = {"son", "poo", "pro", "sdi", "sam", "h"};
    for (int i = 0; i < (int)(sizeof exts / sizeof exts[0]); i++)
        if (!strcmp(ext, exts[i]))
            return 1;
    return 0;
}

int port_dvd_entry(const char *path)
{
    dvd_init();
    char key[1024];
    size_t n = 0;
    while (*path == '/')
        path++;
    for (; *path && n < sizeof key - 1; path++)
        key[n++] = (char)tolower((unsigned char)(*path == '\\' ? '/' : *path));
    key[n] = 0;
    const int original = find_entry(key);
    if (PORT_IS_BL_CAMPAIGN && original >= 0) {
        char sibling[1024];
        struct stat st;
        /* Battle Legends music: keep a whole bank together. A track is taken from data-pc
           only when all four MusyX files are present, so VS III and BL files never mix. */
        if (!strncmp(key, "audio/bgm/", 10)) {
            const char *name = key + 10;
            const char *dot = strrchr(name, '.');
            if (dot && dot != name && !strchr(name, '/') && bgm_extension(dot + 1)) {
                char bl_key[1024 + 4];
                snprintf(bl_key, sizeof bl_key, "bl/%s", key);
                const int cached = find_entry(bl_key);
                if (cached >= 0)
                    return cached;
                static const char *const need[] = {"son", "poo", "pro", "sdi", "sam"};
                const int stem = (int)(dot - name);
                int complete = 1;
                for (int i = 0; i < (int)(sizeof need / sizeof need[0]) && complete; i++) {
                    char rel[1024];
                    snprintf(rel, sizeof rel, "audio/bgm/%.*s.%s", stem, name, need[i]);
                    const int e = find_entry(rel);
                    if (e < 0 || !data_pc_sibling(entries[e].path, sibling, sizeof sibling, &st))
                        complete = 0;
                }
                if (complete && data_pc_sibling(entries[original].path, sibling, sizeof sibling, &st))
                    return bl_override(key, sibling, st.st_size);
            }
        }
        /* The imported missions reference the Battle Legends AI and relay namespaces. */
        long long bl_size = 0;
        if (!strncmp(key, "etc/ai/ai_", 10))
            bl_size = 0x148;
        else if (!strncmp(key, "etc/ai/relay_", 13))
            bl_size = 0x194;
        /* BL's set-number -> track table; its track numbers fit the BL TeaSound table. */
        if (bl_size || !strcmp(key, "menu/bgm.dat")) {
            char bl_key[1024 + 4];
            snprintf(bl_key, sizeof bl_key, "bl/%s", key);
            const int cached = find_entry(bl_key);
            if (cached >= 0)
                return cached;
            if (data_pc_sibling(entries[original].path, sibling, sizeof sibling, &st) &&
                (!bl_size || st.st_size == bl_size))
                return bl_override(key, sibling, st.st_size);
        }
    }
    if (original < 0 && PORT_IS_VS3) {
        /* Optional legacy paint files are additive: VS III entries always win. */
        if (!strncmp(key, "zoid/all_tex/", 13) || !strncmp(key, "zoid/pic_all_tex/", 17)) {
            char legacy[sizeof key];
            snprintf(legacy, sizeof legacy, "vs1/%s", key);
            const int extra = find_entry(legacy);
            if (extra >= 0)
                return extra;
        }
        /* Ported VS II / Battle Legends Zoids in unused VS III slots:
           197 = Shield Liger LM B (a03), 198 = Blade Liger KS (a07). */
        if (!strcmp(key, "zoid/idp/zoid_197.prm"))
            return find_entry("zoid/idp/zoid_048.prm");
        if (!strcmp(key, "zoid/idp/zoid_198.prm"))
            return find_entry("zoid/idp/zoid_069.prm");
        const char *bl_rel = NULL;
        if (!strcmp(key, "zoid/all_tex/a03_f.tpl"))
            bl_rel = "zoid/all_tex/a03_E.tpl";
        else if (!strcmp(key, "menu/picture/sz048_bl.dat"))
            bl_rel = "menu/picture/sz048.dat";
        else if (!strcmp(key, "menu/picture/sz069_bl.dat"))
            bl_rel = "menu/picture/sz069.dat";
        else if (PORT_IS_BL_CAMPAIGN) {
            if (!strcmp(key, "menu/demo/demo_bl.dat"))
                bl_rel = "menu/demo/demo.dat";
            else if (!strcmp(key, "menu/demo/demosell00_bl.dat"))
                bl_rel = "menu/demo/demosell00.dat";
            else if (!strcmp(key, "menu/demo/demosell01_bl.dat"))
                bl_rel = "menu/demo/demosell01.dat";
            else if (!strcmp(key, "menu/demo/demosell02_bl.dat"))
                bl_rel = "menu/demo/demosell02.dat";
        }
        if (bl_rel) {
            char sibling[1024];
            struct stat st;
            snprintf(sibling, sizeof sibling, "%s/../data-pc/%s", g_port.disc_root, bl_rel);
            if (!stat(sibling, &st) && !S_ISDIR(st.st_mode) && st.st_size > 0) {
                add_entry(key, sibling, st.st_size);
                port_log("[dvd] BL asset: %s -> %s\n", key, sibling);
                return nentries - 1;
            }
        }
    }
    if (original >= 0 && port_config_voice_jp() && n > 13 && !strncmp(key, "voice/", 6) &&
        isdigit((unsigned char)key[6]) && isdigit((unsigned char)key[7]) && key[8] == '/' &&
        !strchr(key + 9, '/') && !strcmp(key + n - 4, ".adp")) {
        char local[sizeof key + 3];
        snprintf(local, sizeof local, "voice-jp/%s", key + 6);
        const int jp = find_entry(local);
        if (jp >= 0 && entries[jp].size > 0 && !(entries[jp].size % 32)) {
            port_log("[dvd] Japanese voice: %s -> %s\n", key, local);
            return jp; /* DVD length and reads both use the Japanese entry. */
        }
    }
    return original;
}

long long port_dvd_entry_size(int entry)
{
    return entry >= 0 && entry < nentries ? entries[entry].size : -1;
}

const char *port_dvd_entry_path(int entry)
{
    if (entry < 0 || entry >= nentries)
        return "?";
    /* hide the internal prefix of a BL override: callers see the key they asked for */
    if (!strncmp(entries[entry].key, "bl/", 3))
        return entries[entry].key + 3;
    return entries[entry].key;
}

long long port_dvd_read(int entry, void *dst, long long offset, long long length)
{
    if (port_is_main_thread()) /* the movie player also reads from its own thread */
        port_pump_events_throttled();
    if (entry < 0 || entry >= nentries)
        return -1;
    FILE *f = fopen(entries[entry].path, "rb");
    if (!f)
        return -1;
#ifdef _WIN32
    _fseeki64(f, offset, SEEK_SET);
#else
    fseeko(f, offset, SEEK_SET);
#endif
    long long got = (long long)fread(dst, 1, (size_t)length, f);
    fclose(f);
    return got;
}

/* ---- time ----------------------------------------------------------------------------- */

#define TICK_RATE 40500000ll /* __OSBusClock / 4 */

long long port_ticks(void)
{
#ifdef _WIN32
    static LARGE_INTEGER freq, start;
    LARGE_INTEGER now;
    if (!freq.QuadPart) {
        QueryPerformanceFrequency(&freq);
        QueryPerformanceCounter(&start);
    }
    QueryPerformanceCounter(&now);
    long long d = now.QuadPart - start.QuadPart;
    return d / freq.QuadPart * TICK_RATE + d % freq.QuadPart * TICK_RATE / freq.QuadPart;
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long long)ts.tv_sec * TICK_RATE + (long long)ts.tv_nsec * TICK_RATE / 1000000000ll;
#endif
}

/* Opt-in CPU profiler (ZOIDS_CPU_PROF=1): a wall clock for the particle-cull measurement.
   The flag is read once, so every hook in the game and the renderer costs one cached test
   while the profiler is off. Callers accumulate in port/src/gfx.c. */
int port_cpu_prof_on(void)
{
    static int on = -1;
    if (on < 0) {
        const char *value = getenv("ZOIDS_CPU_PROF");
        on = value != NULL && !strcmp(value, "1");
    }
    return on;
}

double port_cpu_prof_ns(void)
{
#ifdef _WIN32
    static LARGE_INTEGER freq;
    LARGE_INTEGER now;
    if (!freq.QuadPart)
        QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&now);
    return (double)(now.QuadPart / freq.QuadPart) * 1e9 +
           (double)(now.QuadPart % freq.QuadPart) * 1e9 / (double)freq.QuadPart;
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1e9 + (double)ts.tv_nsec;
#endif
}

long long port_ticks_since_2000(void)
{
    /* local wall-clock time, as the GameCube RTC holds local time */
    time_t now = time(NULL);
    struct tm lt;
#ifdef _WIN32
    localtime_s(&lt, &now);
#else
    localtime_r(&now, &lt);
#endif
    long long local = (long long)now + (long long)(mktime(&lt) - mktime(gmtime(&now)));
    return (local - 946684800ll) * TICK_RATE; /* 946684800 = 2000-01-01 00:00:00 */
}

/* ---- output --------------------------------------------------------------------------- */

/* port_vlog: port/src/log.c (asynchronous) */

/* ---- frame pacing ----------------------------------------------------------------------- */

void port_sleep_ticks(long long ticks)
{
#ifdef _WIN32
    static int period_set;
    if (!period_set) {
        timeBeginPeriod(1);
        period_set = 1;
    }
    long long ms = ticks * 1000 / TICK_RATE;
    if (ms > 1)
        Sleep((DWORD)(ms - 1)); /* the caller spins the last millisecond */
#else
    struct timespec ts = { 0, (long)(ticks * 1000000000ll / TICK_RATE) };
    nanosleep(&ts, NULL);
#endif
}

#if defined(ZOIDS_QA_FARM_SAMPLE) && defined(_WIN64) && defined(__x86_64__)
static DWORD WINAPI qa_farm_sample(void *ctx) {
    int render=(uintptr_t)ctx & 1; ctx=(void*)((uintptr_t)ctx & ~(uintptr_t)1);
    HANDLE thread=(HANDLE)ctx;
    uintptr_t base=(uintptr_t)GetModuleHandleA(NULL);
    for (;;) {
        Sleep(4);
        CONTEXT c={0}; c.ContextFlags=CONTEXT_CONTROL;
        if (SuspendThread(thread)==(DWORD)-1) return 0;
        int ok=GetThreadContext(thread,&c);
        uintptr_t ips[12]; int num=0;
        if(ok) {
            uintptr_t *ptr=(uintptr_t*)c.Rsp;
            int max=(4096-(c.Rsp&4095))/8;
            for(int j=0;j<max && j<160 && num<12;j++) {
                if(ptr[j]>=base+4096 && ptr[j]<base+0x4a8000) ips[num++]=ptr[j]-base;
            }
        }
        ResumeThread(thread);
        char stack[256]={0}; int off=0;
        for(int j=0;j<num;j++) off+=snprintf(stack+off,sizeof stack-off," %llx",(unsigned long long)ips[j]);
        if(ok) port_log(render?"QART %s\n":"QAST %s\n",stack);
        if (ok && c.Rip>=base && c.Rip-base<0x8000000) port_log(render?"QARP %llx\n":"QAPC %llx\n",(unsigned long long)(c.Rip-base));
    }
}
void qa_render_sample(void) {
    static int started;
    if(!started && getenv("QA_FARM_SAMPLE")){
        started=1;
        HANDLE t=OpenThread(THREAD_GET_CONTEXT|THREAD_SUSPEND_RESUME,FALSE,GetCurrentThreadId());
        if(t) CloseHandle(CreateThread(NULL,0,qa_farm_sample,(void*)((uintptr_t)t | 1),0,NULL));
    }
}
#endif

/* called once per retrace by VIWaitForRetrace: the window shows the frame (port/src/window.c) */
void port_present_frame(void)
{
#if defined(ZOIDS_QA_FARM_SAMPLE) && defined(_WIN64) && defined(__x86_64__)
    static int sample_started;
    if (!sample_started && getenv("QA_FARM_SAMPLE")) {
        sample_started=1;
        HANDLE t=OpenThread(THREAD_GET_CONTEXT|THREAD_SUSPEND_RESUME,FALSE,GetCurrentThreadId());
        if (t) CloseHandle(CreateThread(NULL,0,qa_farm_sample,t,0,NULL));
    }
#endif
    port_window_present();
    extern volatile long long g_port_frame_counter;
    g_port_frame_counter++;
    static long long last;
    static int frames;
    long long now = port_ticks();
    frames++;
    if (!last)
        last = now;
    if (now - last >= 5 * TICK_RATE) {
        port_log("[vi] %.2f retraces/s\n", frames * (double)TICK_RATE / (double)(now - last));
        frames = 0;
        last = now;
    }
}
