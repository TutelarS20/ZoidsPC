/* Hang detector: if the game goes WATCHDOG_SECONDS without presenting a frame, suspend the
   main thread, walk its stack with the x64 unwind tables and print the return addresses.
   Turn them into function/file/line with:
     llvm-symbolizer --obj=build-pc/zoids_bl.exe < addresses
   (Debug builds are linked at a fixed base so the printed addresses are link-time ones.) */
#ifdef _WIN32
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <mmsystem.h>
#include <tlhelp32.h>

#include "port.h"

#define WATCHDOG_SECONDS 3

volatile LONG64 g_port_frame_counter;
static HANDLE main_thread;
static DWORD main_thread_id;

static void dump_stack(void)
{
    /* Snapshot every owned thread (including SDL's window/render and audio threads).
       No allocation, logging or stdio while a target is suspended: it may own those locks. */
    static struct { DWORD id; int n; unsigned long long pc[48]; } stacks[128];
    int count = 0;
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    THREADENTRY32 entry = { .dwSize = sizeof entry };
    if (snapshot != INVALID_HANDLE_VALUE && Thread32First(snapshot, &entry)) do {
        if (entry.th32OwnerProcessID != GetCurrentProcessId() ||
            entry.th32ThreadID == GetCurrentThreadId() || count == 128) continue;
        HANDLE thread = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT |
                                   THREAD_QUERY_INFORMATION, FALSE, entry.th32ThreadID);
        if (!thread) continue;
        CONTEXT ctx = {0};
        ctx.ContextFlags = CONTEXT_FULL;
        int n = 0;
        if (SuspendThread(thread) != (DWORD)-1) {
            if (GetThreadContext(thread, &ctx))
                n = port_walk_stack(&ctx, stacks[count].pc, 48);
            ResumeThread(thread);
        }
        stacks[count].id = entry.th32ThreadID;
        stacks[count++].n = n;
        CloseHandle(thread);
    } while (Thread32Next(snapshot, &entry));
    if (snapshot != INVALID_HANDLE_VALUE) CloseHandle(snapshot);
    FILE *f = fopen("zoids_hang.txt", "w");
    port_log("[watchdog] no frame for %d s; all thread stacks (also in zoids_hang.txt):\n", WATCHDOG_SECONDS);
    for (int t = 0; t < count; ++t) {
        const char *label = stacks[t].id == main_thread_id ? "game/main" : "worker/window/audio";
        port_log("thread %lu (%s), %d frames:\n", stacks[t].id, label, stacks[t].n);
        if (f) fprintf(f, "thread %lu (%s), %d frames:\n", stacks[t].id, label, stacks[t].n);
        for (int i = 0; i < stacks[t].n; ++i) {
            port_log("  0x%llx\n", stacks[t].pc[i]);
            if (f) fprintf(f, "0x%llx\n", stacks[t].pc[i]);
        }
    }
    if (f)
        fclose(f);
}

static DWORD WINAPI watchdog(LPVOID arg)
{
    LONG64 last = -1;
    int still = 0, dumped = 0;
    for (;;) {
        Sleep(1000);
        LONG64 now = g_port_frame_counter;
        if (now == last) {
            if (++still >= WATCHDOG_SECONDS && !dumped) {
                dump_stack();
                dumped = 1;
            }
        } else {
            still = 0;
            dumped = 0;
        }
        last = now;
    }
    return 0;
}

/* crash report for runs without a debugger: exception, faulting address, stack (the same
   "stack:" format as port_fatal, so port/tools/launch.ps1 symbolizes it) */
static LONG WINAPI crash_filter(EXCEPTION_POINTERS *ep)
{
    EXCEPTION_RECORD *er = ep->ExceptionRecord;
    static volatile LONG reported;
    switch (er->ExceptionCode) { /* first-chance handler: only real crashes, reported once */
    case EXCEPTION_ACCESS_VIOLATION: case EXCEPTION_ILLEGAL_INSTRUCTION: case EXCEPTION_INT_DIVIDE_BY_ZERO:
    case EXCEPTION_STACK_OVERFLOW: case STATUS_HEAP_CORRUPTION: case EXCEPTION_PRIV_INSTRUCTION:
        break;
    default:
        return EXCEPTION_CONTINUE_SEARCH;
    }
    if (InterlockedExchange(&reported, 1))
        return EXCEPTION_CONTINUE_SEARCH;
    CONTEXT ctx = *ep->ContextRecord;
    port_log_flush();
    fprintf(stderr, "CRASH: exception 0x%08lX at 0x%llx", er->ExceptionCode, (unsigned long long)ctx.Rip);
    if (er->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && er->NumberParameters >= 2)
        fprintf(stderr, " (%s 0x%llx)", er->ExceptionInformation[0] == 1 ? "writing" : "reading",
                (unsigned long long)er->ExceptionInformation[1]);
    fputs("\nstack:\n", stderr);
    unsigned long long pcs[40];
    int n = port_walk_stack(&ctx, pcs, 40);
    for (int i = 0; i < n; i++)
        fprintf(stderr, "  0x%llx\n", pcs[i]);
    fflush(stderr);
    return EXCEPTION_CONTINUE_SEARCH;
}

/* ZOIDS_PROFILE=<seconds>: sampling profiler. Every 2 ms the main thread is suspended and the
   first PROFILE_DEPTH addresses of its stack are counted (inclusive: a function counts in
   every sample it is on the stack); every <seconds> the busiest addresses are printed as
   "profile: <samples> 0x<address>" and the counts start over. Symbolize the addresses with
   llvm-symbolizer and add up per function. */
#define PROFILE_DEPTH 12
#define PROFILE_SLOTS 8192
static struct {
    unsigned long long pc;
    unsigned count;
} profile[PROFILE_SLOTS];

static void profile_print(unsigned samples)
{
    port_log("profile: %u samples\n", samples);
    for (int top = 0; top < 40; top++) {
        int best = -1;
        for (int i = 0; i < PROFILE_SLOTS; i++)
            if (profile[i].count && (best < 0 || profile[i].count > profile[best].count))
                best = i;
        if (best < 0)
            break;
        port_log("profile: %u 0x%llx\n", profile[best].count, profile[best].pc);
        profile[best].count = 0;
    }
    memset(profile, 0, sizeof profile);
}

static DWORD WINAPI profiler(LPVOID arg)
{
    DWORD period = (DWORD)(uintptr_t)arg * 1000, start = GetTickCount();
    unsigned samples = 0;
    timeBeginPeriod(1);
    for (;;) {
        Sleep(2);
        CONTEXT ctx;
        memset(&ctx, 0, sizeof ctx);
        ctx.ContextFlags = CONTEXT_FULL;
        unsigned long long pcs[PROFILE_DEPTH];
        if (SuspendThread(main_thread) == (DWORD)-1)
            continue;
        int n = GetThreadContext(main_thread, &ctx) ? port_walk_stack(&ctx, pcs, PROFILE_DEPTH) : 0;
        ResumeThread(main_thread);
        for (int i = 0; i < n; i++) {
            unsigned h = (unsigned)(pcs[i] * 0x9E3779B97F4A7C15ull >> 51) & (PROFILE_SLOTS - 1);
            while (profile[h].count && profile[h].pc != pcs[i])
                h = (h + 1) & (PROFILE_SLOTS - 1);
            profile[h].pc = pcs[i];
            profile[h].count++;
        }
        samples++;
        if (GetTickCount() - start >= period) {
            profile_print(samples);
            samples = 0;
            start = GetTickCount();
        }
    }
    return 0;
}

void port_watchdog_start(void)
{
    main_thread_id = GetCurrentThreadId();
    if (!IsDebuggerPresent())
        AddVectoredExceptionHandler(1, crash_filter);
    DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &main_thread, 0, FALSE,
                    DUPLICATE_SAME_ACCESS);
    if (getenv("ZOIDS_PROFILE"))
        CreateThread(NULL, 0, profiler, (LPVOID)(uintptr_t)(atoi(getenv("ZOIDS_PROFILE")) > 0 ? atoi(getenv("ZOIDS_PROFILE")) : 10), 0, NULL);
    if (getenv("ZOIDS_NO_WATCHDOG"))
        return;
    CreateThread(NULL, 0, watchdog, NULL, 0, NULL);
}
#else
volatile long long g_port_frame_counter;
void port_watchdog_start(void) {}
#endif
