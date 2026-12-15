/* Dolphin OS replacements (memory, arena, time, interrupts, reset, report), compiled with
   the game's headers so the types are the SDK's. Host work goes through port_host.h. */
#include "types.h"
#include "os_alloc.h"
#include "os_arena.h"
#include "os_error.h"
#include "os_interrupt.h"
#include "os_memory.h"
#include "os_reset.h"
#include "os_sram.h"
#include "os_time.h"
#include "../include/port_host.h"

/* ---- arena ------------------------------------------------------------------------------
   One big host block stands in for MEM1. The game and HSD carve heaps out of it with
   OSCreateHeap(lo, hi); since every struct is bigger on 64-bit, heaps are not bounded by
   their range: allocations come from the host allocator (see below). */

static u8 *arena_lo, *arena_hi;

static void arena_init(void)
{
    if (!arena_lo) {
        arena_lo = (u8 *)port_arena_lo();
        arena_hi = (u8 *)port_arena_hi();
    }
}

void *OSGetArenaLo(void) { arena_init(); return arena_lo; }
void *OSGetArenaHi(void) { arena_init(); return arena_hi; }
void OSSetArenaLo(void *address) { arena_init(); arena_lo = (u8 *)address; }
void OSSetArenaHi(void *address) { arena_init(); arena_hi = (u8 *)address; }

void *OSAllocFromArenaLo(u32 size, u32 alignment)
{
    uptr p;
    arena_init();
    if (alignment == 0)
        alignment = 4;
    p = ((uptr)arena_lo + alignment - 1) & ~(uptr)(alignment - 1);
    arena_lo = (u8 *)(p + ((size + alignment - 1) & ~(alignment - 1)));
    if (arena_lo > arena_hi)
        port_fatal("OSAllocFromArenaLo: arena exhausted (%u bytes)\n", size);
    return (void *)p;
}

/* retail GameCube: 24 MB (the game checks for 0x3000000 = 48 MB development hardware) */
u32 OSGetPhysicalMemSize(void) { return 0x01800000; }

/* ---- heaps ------------------------------------------------------------------------------
   Handles are kept so that OSSetCurrentHeap / -1 checks behave; memory is host memory. */

#define MAX_HEAPS 16
static int heap_count;
extern volatile s32 __OSCurrHeap;

void *OSInitAlloc(void *start, void *end, int heaps)
{
    (void)end;
    heap_count = 0;
    return start; /* no heap descriptors are stored in the arena */
}

int OSCreateHeap(void *start, void *end)
{
    (void)start;
    (void)end;
    if (heap_count >= MAX_HEAPS)
        return -1;
    return heap_count++;
}

int OSSetCurrentHeap(int heap)
{
    int old = __OSCurrHeap;
    __OSCurrHeap = heap;
    return old;
}

/* ZOIDS_ALLOC_TRACE=1: every 20000 allocations, the callers that allocated most (count, bytes) */
static void alloc_trace(void *caller, unsigned long size)
{
    static int on = -1;
    static struct { void *pc; unsigned long n; unsigned long long bytes; } t[256];
    static unsigned long calls;
    if (on < 0)
        on = getenv("ZOIDS_ALLOC_TRACE") != 0;
    if (!on)
        return;
    unsigned h = (unsigned)(((unsigned long long)(uptr)caller >> 2) * 2654435761u) & 255;
    while (t[h].pc && t[h].pc != caller)
        h = (h + 1) & 255;
    t[h].pc = caller;
    t[h].n++;
    t[h].bytes += size;
    if (++calls % 20000)
        return;
    for (int k = 0; k < 8; k++) {
        int best = -1;
        for (int i = 0; i < 256; i++)
            if (t[i].pc && (best < 0 || t[i].bytes > t[best].bytes))
                best = i;
        if (best < 0 || !t[best].bytes)
            break;
        OSReport("alloc: %lu calls %llu KB from 0x%llx\n", t[best].n, t[best].bytes >> 10, (unsigned long long)(uptr)t[best].pc);
        t[best].bytes = 0;
    }
    for (int i = 0; i < 256; i++)
        t[i].pc = 0, t[i].n = 0, t[i].bytes = 0;
}

void *OSAllocFromHeap(int heap, unsigned long size)
{
    (void)heap;
    alloc_trace(__builtin_return_address(0), size);
    return port_alloc(size);
}

void OSFreeToHeap(int heap, void *address)
{
    (void)heap;
    if (address)
        port_free(address);
}

long OSCheckHeap(int heap)
{
    (void)heap;
    return 64l << 20; /* free bytes: the host has plenty */
}

/* ---- interrupts (single-threaded port: nothing to mask) -------------------------------- */

static s32 irq_enabled = 1;
s32 OSDisableInterrupts(void) { s32 old = irq_enabled; irq_enabled = 0; return old; }
s32 OSEnableInterrupts(void) { s32 old = irq_enabled; irq_enabled = 1; return old; }
s32 OSRestoreInterrupts(s32 level) { s32 old = irq_enabled; irq_enabled = level; return old; }

/* ---- time ------------------------------------------------------------------------------- */

s64 OSGetTime(void) { return port_ticks(); }
u32 OSGetTick(void) { return (u32)port_ticks(); }

void OSTicksToCalendarTime(s64 ticks, OSCalendarTime *td)
{
    /* the game only converts "now"; use the host's wall clock */
    static const int mdays[2][12] = { { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 },
                                      { 31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 } };
    s64 rate = 40500000;
    s64 t = port_ticks_since_2000();
    s64 secs = t / rate;
    s64 days = secs / 86400;
    s32 rem = (s32)(secs % 86400);
    s32 year = 2000, leap;
    (void)ticks;
    td->usec = (int)((t % rate) * 1000000 / rate % 1000);
    td->msec = (int)((t % rate) * 1000 / rate);
    td->hour = rem / 3600;
    td->min = rem / 60 % 60;
    td->sec = rem % 60;
    td->wday = (int)((days + 6) % 7); /* 2000-01-01 was a Saturday */
    for (;;) {
        leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
        if (days < 365 + leap)
            break;
        days -= 365 + leap;
        year++;
    }
    td->year = year;
    td->yday = (int)days;
    for (td->mon = 0; days >= mdays[leap][td->mon]; td->mon++)
        days -= mdays[leap][td->mon];
    td->mday = (int)days + 1;
}

/* ---- reset / system --------------------------------------------------------------------- */

extern unsigned long port_reset_code(void);
u32 OSGetResetCode(void) { return (u32)port_reset_code(); } /* 0 = cold boot */
s32 OSGetResetSwitchState(void) { return 0; }
u32 OSGetSoundMode(void) { return 1; } /* stereo */

void OSResetSystem(int reset, unsigned long reset_code, int force_menu)
{
    /* Console reset buttons have no PC equivalent. Menus return via ttlMain. */
    (void)reset;
    (void)reset_code;
    (void)force_menu;
}

void OSSetSaveRegion(void *start, void *end)
{
    (void)start;
    (void)end; /* the region (fixSt..fixEd) is a static buffer in port/src/os_data.c */
}

void DCFlushRange(void *address, u32 size) { (void)address; (void)size; }
void DCZeroRange(void *address, u32 size) { __builtin_memset(address, 0, size); }

/* ---- report ----------------------------------------------------------------------------- */

void OSReport(const char *format, ...)
{
    __builtin_va_list ap;
    __builtin_va_start(ap, format);
    port_vlog(format, ap);
    __builtin_va_end(ap);
}

void OSPanic(const char *file, int line, const char *format, ...)
{
    __builtin_va_list ap;
    port_log("OSPanic %s:%d: ", file, line);
    __builtin_va_start(ap, format);
    port_vlog(format, ap);
    __builtin_va_end(ap);
    port_fatal("game panic\n");
}
