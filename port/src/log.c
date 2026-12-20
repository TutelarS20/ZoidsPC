#include <stdarg.h>
#ifdef __ANDROID__
#include <android/log.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port.h"

#ifndef _WIN32
int port_ai_trace_enabled(void)
{
    const char *value = getenv("ZOIDS_AI_TRACE");
    return value && *value && *value != '0';
}
#endif

/* Separate, opt-in diagnostic stream. Read the environment only once. */
static FILE *ai_log_file;
static int ai_log_initialized;
int port_ai_log_enabled(void)
{
    if (!ai_log_initialized) {
        const char *path = getenv("ZOIDS_AI_LOG");
        ai_log_initialized = 1;
        if (path && *path) {
            ai_log_file = strcmp(path, "1") == 0 ? stderr : fopen(path, "w");
            if (!ai_log_file)
                fprintf(stderr, "AILOG error opening output file: %s\n", path);
        }
    }
    return ai_log_file != NULL;
}

void port_ai_log(const char *format, ...)
{
    va_list args;
    if (!ai_log_file) return;
    fputs("AILOG ", ai_log_file);
    va_start(args, format);
    vfprintf(ai_log_file, format, args);
    va_end(args);
    fflush(ai_log_file);
}

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

/* walk a stack from CTX with the x64 unwind tables; stores up to MAX code addresses. Caller
   frames use return address - 1 (inside the call instruction): after a call to a noreturn
   function the return address can be the first byte of the next function. */
/* reads another thread's stack (watchdog): AddressSanitizer must not check it */
__attribute__((no_sanitize_address))
int port_walk_stack(void *context, unsigned long long *out, int max)
{
    CONTEXT ctx = *(CONTEXT *)context;
    int n = 0;
    for (int depth = 0; n < max && ctx.Rip; depth++) {
        DWORD64 pc = depth ? ctx.Rip - 1 : ctx.Rip;
        out[n++] = pc;
        DWORD64 image_base;
        PRUNTIME_FUNCTION fn = RtlLookupFunctionEntry(pc, &image_base, NULL);
        if (!fn) {
            /* leaf function: return address is at [rsp] */
            ctx.Rip = *(DWORD64 *)ctx.Rsp;
            ctx.Rsp += 8;
            continue;
        }
        PVOID handler_data;
        DWORD64 establisher;
        RtlVirtualUnwind(UNW_FLAG_NHANDLER, image_base, pc, fn, &ctx, &handler_data, &establisher, NULL);
    }
    return n;
}

/* print the calling thread's stack ("stack:" + one address per line; port/tools/launch.ps1
   symbolizes it with llvm-symbolizer --obj=build-pc/zoids_bl.exe) */
void port_print_stack(void)
{
    CONTEXT ctx;
    unsigned long long pcs[40];
    RtlCaptureContext(&ctx);
    int n = port_walk_stack(&ctx, pcs, 40);
    fputs("stack:\n", stderr);
    for (int i = 1; i < n; i++) /* 0 is port_print_stack itself */
        fprintf(stderr, "  0x%llx\n", pcs[i]);
    fflush(stderr);
}
#else
void port_print_stack(void) {}
#endif

/* ---- asynchronous log -------------------------------------------------------------------
   The game thread only copies each message into a ring buffer; a writer thread writes it to
   stderr. A write to stderr can stall for seconds (an antivirus scanning the log file, a slow
   pipe), and with direct writes the game froze with it. When the buffer is full, messages are
   dropped (and counted) instead of waiting. */
#include "../include/port_host.h"

#define LOG_RING (1u << 20)
static char log_ring[LOG_RING];
static size_t log_head, log_tail; /* write and read positions, modulo LOG_RING */
static unsigned long log_dropped;
static void *log_mutex, *log_cond;
static int log_started;

/* write out everything queued (the caller holds log_mutex) */
static void log_drain_locked(void)
{
    while (log_tail != log_head) {
        size_t start = log_tail % LOG_RING, n = log_head - log_tail;
        if (n > LOG_RING - start)
            n = LOG_RING - start;
        fwrite(log_ring + start, 1, n, stderr);
        log_tail += n;
    }
    fflush(stderr);
}

static int log_writer(void *arg)
{
    (void)arg;
    static char chunk[16384];
    port_mutex_lock(log_mutex);
    for (;;) {
        while (log_tail == log_head)
            port_cond_wait(log_cond, log_mutex);
        /* copy a chunk out and write it without the lock, so the game never waits on stderr */
        size_t n = 0;
        while (log_tail != log_head && n < sizeof chunk) {
            size_t start = log_tail % LOG_RING, k = log_head - log_tail;
            if (k > LOG_RING - start)
                k = LOG_RING - start;
            if (k > sizeof chunk - n)
                k = sizeof chunk - n;
            memcpy(chunk + n, log_ring + start, k);
            n += k;
            log_tail += k;
        }
        unsigned long dropped = log_dropped;
        log_dropped = 0;
        port_mutex_unlock(log_mutex);
        fwrite(chunk, 1, n, stderr);
        if (dropped)
            fprintf(stderr, "[log] %lu messages dropped (log buffer full)\n", dropped);
        fflush(stderr);
        port_mutex_lock(log_mutex);
    }
    return 0;
}

static void log_at_exit(void)
{
    if (!log_started)
        return;
    port_mutex_lock(log_mutex);
    log_drain_locked();
    port_mutex_unlock(log_mutex);
}

static void log_append(const char *text, size_t n)
{
    if (!log_started) {
        log_started = 1;
        log_mutex = port_mutex_new();
        log_cond = port_cond_new();
        if (!log_mutex || !log_cond || !port_thread_start(log_writer, 0, "log")) {
            log_started = -1; /* no writer: write directly */
        } else {
            atexit(log_at_exit);
        }
    }
    if (log_started < 0) {
        fwrite(text, 1, n, stderr);
        fflush(stderr);
        return;
    }
    port_mutex_lock(log_mutex);
    if (log_head - log_tail + n > LOG_RING) {
        log_dropped++;
    } else {
        for (size_t i = 0; i < n; i++)
            log_ring[(log_head + i) % LOG_RING] = text[i];
        log_head += n;
        port_cond_signal(log_cond);
    }
    port_mutex_unlock(log_mutex);
}

/* write out the queued log now (before a crash report or abort) */
void port_log_flush(void)
{
    if (log_started > 0) {
        port_mutex_lock(log_mutex);
        log_drain_locked();
        port_mutex_unlock(log_mutex);
    }
    fflush(stderr);
}

void port_vlog(const char *fmt, va_list ap)
{
    char buf[4096];
    int n = vsnprintf(buf, sizeof buf, fmt, ap);
    if (n < 0)
        return;
#ifdef __ANDROID__
    __android_log_write(ANDROID_LOG_INFO, "ZoidsPC", buf);
#endif
    log_append(buf, (size_t)n < sizeof buf ? (size_t)n : sizeof buf - 1);
}

void port_log(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    port_vlog(fmt, ap);
    va_end(ap);
}

_Noreturn void port_fatal(const char *fmt, ...)
{
    va_list ap;
    char msg[1024];
    port_log_flush();
    va_start(ap, fmt);
    vsnprintf(msg, sizeof msg, fmt, ap);
    va_end(ap);
#ifdef __ANDROID__
    __android_log_write(ANDROID_LOG_ERROR, "ZoidsPC", msg);
#endif
    fputs("FATAL: ", stderr);
    fputs(msg, stderr);
    fflush(stderr);
#ifdef _WIN32
    /* started by a double click there is no console: say it in a box. A hidden Vulkan
       swapchain means an unattended benchmark/capture run: a modal box would block it. */
    if (!g_port.headless && !port_config_vk_hidden())
        MessageBoxA(NULL, msg, "Zoids: Battle Legends", MB_OK | MB_ICONERROR);
#endif
    port_print_stack();
    abort();
}

/* each stub reports its first call (or every call with --trace-stubs) */
#define MAX_SEEN 4096
static const char *seen[MAX_SEEN];
static int nseen;

void port_stub_hit(const char *name)
{
    if (!g_port.trace_stubs) {
        for (int i = 0; i < nseen; i++)
            if (seen[i] == name)
                return;
        if (nseen < MAX_SEEN)
            seen[nseen++] = name;
    }
    port_log("[stub] %s\n", name);
}
