/* Dolphin VI (video interface) replacement.

   On the GameCube the retrace interrupt fires 59.94 times a second whatever the game does;
   the game's main loop counts retraces (VIGetRetraceCount) to decide whether to draw or
   skip a frame, and waits on VIWaitForRetrace. Here the retrace count is derived from the
   host clock, so game logic keeps running at the original rate on any machine, and the
   retrace callbacks (HSD uses them to flip frame buffers) run for every retrace that has
   passed, the next time the game asks. */
#include "types.h"
#include "vi.h"
#include "../include/port_host.h"
#ifdef ENABLE_DEBUG_MENU
#include "../include/port_debug_menu_bridge.h"
#endif

extern void port_musyx_pump(u32 retrace_count); /* sdk_musyx_hw.c */
extern void port_os_cpu_release(void);          /* sdk_thread.c */
extern void port_os_cpu_acquire(void);

#define TICK_RATE 40500000ll
/* NTSC field rate: 60000/1001 Hz */
#define TICKS_PER_RETRACE_NUM (TICK_RATE * 1001ll)
#define TICKS_PER_RETRACE_DEN 60000ll

static VIRetraceCallback pre_cb, post_cb;
static u32 retraces;     /* retraces whose callbacks have run */
static s64 start_ticks;
static s32 started;

extern void port_present_frame(void);   /* host: show the frame, pump window events */
extern void port_sleep_ticks(s64 ticks); /* host: sleep (ticks of TICK_RATE) */

static u32 retraces_by_clock(void)
{
    s64 t;
    if (!started) {
        start_ticks = port_ticks();
        started = 1;
    }
    t = port_ticks() - start_ticks;
    return (u32)(t * TICKS_PER_RETRACE_DEN / TICKS_PER_RETRACE_NUM);
}

/* run the callbacks of the retraces that happened since the last call */
static void catch_up(void)
{
    u32 now = retraces_by_clock();
    while ((s32)(now - retraces) > 0) {
        retraces++;
        if (pre_cb)
            pre_cb(retraces);
        if (post_cb)
            post_cb(retraces);
    }
}

void VIInit(void) { retraces_by_clock(); }
void VIConfigure(struct GXRenderModeObj *mode) { (void)mode; }
void VIFlush(void) {}
void VISetBlack(s32 black) { (void)black; }
void VISetNextFrameBuffer(void *buffer) { (void)buffer; }
u32 VIGetNextField(void) { return retraces_by_clock() & 1; }
u32 VIGetTvFormat(void) { return 0; } /* VI_NTSC */

VIRetraceCallback VISetPreRetraceCallback(VIRetraceCallback callback)
{
    VIRetraceCallback old = pre_cb;
    pre_cb = callback;
    return old;
}

VIRetraceCallback VISetPostRetraceCallback(VIRetraceCallback callback)
{
    VIRetraceCallback old = post_cb;
    post_cb = callback;
    return old;
}

u32 VIGetRetraceCount(void)
{
    catch_up();
    return retraces;
}

/* debugging aid for NaNs (ZOIDS_FPE=N): from retrace N on, an SSE operation that makes a
   NaN traps (run under a debugger). Every retrace, reports the first time a camera's
   origin/focus/eye (CameraState2 0x204-0x234, 64-bit layout) holds a NaN. */
extern char *getenv(const char *name);
extern long strtol(const char *s, char **end, int base);
extern u64 sCamera[];
static void nan_watch(void)
{
    static int state = -1;
#if defined(__x86_64__) || defined(__i386__)
    static u32 trap_at;
#endif
    s32 cam, i;
    if (state < 0) {
        const char *e = getenv("ZOIDS_FPE");
        state = e != 0;
#if defined(__x86_64__) || defined(__i386__)
        trap_at = e ? (u32)strtol(e, 0, 0) : 0;
#else
        if (state)
            OSReport("[fpe] SSE trap unavailable on this architecture; watching cameras for NaNs\n");
#endif
    }
    if (!state)
        return;
#if defined(__x86_64__) || defined(__i386__)
    if (state == 1 && retraces >= trap_at) {
        __builtin_ia32_ldmxcsr(__builtin_ia32_stmxcsr() & ~0x80u); /* unmask invalid operation */
        OSReport("[fpe] trapping NaNs from retrace %u\n", retraces);
        state = 2;
    }
#endif
    for (cam = 0; cam < 4; cam++) {
        f32 *v = (f32 *)((u8 *)sCamera + cam * 0x5B0 + 0x204);
        for (i = 0; i < 12; i++) {
            if (v[i] != v[i]) {
                OSReport("[fpe] camera %d has a NaN at +0x%X, retrace %u\n", cam, 0x204 + i * 4, retraces);
                state = 0;
                return;
            }
        }
    }
}

#ifdef __ANDROID__
/* A slow draw can skip VIWaitForRetrace entirely. Keep DMA on the game
   thread and service each clock interval at most once. */
void port_android_frame_clock(void)
{
    static u32 serviced = (u32)-1;
    u32 now = retraces_by_clock();
    if (now == serviced) return;
    serviced = now;
    port_vi_retrace(start_ticks + (s64)now * TICKS_PER_RETRACE_NUM / TICKS_PER_RETRACE_DEN);
    port_musyx_pump(now);
}
#endif

static void present_retrace(void)
{
#ifdef __ANDROID__
    port_android_frame_clock();
#else
    port_vi_retrace(start_ticks + (s64)retraces * TICKS_PER_RETRACE_NUM / TICKS_PER_RETRACE_DEN);
    port_musyx_pump(retraces);
#endif
    port_game_api_frame();
    port_present_frame();
}

void VIWaitForRetrace(void)
{
    nan_watch();
    u32 target;
    s64 next;
    catch_up();
    target = retraces + 1;
    /* sleep until the clock reaches the next retrace; the other OS threads (movie decoding)
       run meanwhile */
    next = start_ticks + (s64)target * TICKS_PER_RETRACE_NUM / TICKS_PER_RETRACE_DEN;
    port_os_cpu_release();
    {
        s64 left = next - port_ticks();
        if (left > 0)
            port_sleep_ticks(left);
    }
    while (retraces_by_clock() < target)
        ;
    port_os_cpu_acquire();
    catch_up();
    present_retrace();
}

/* Stay on the simulation clock even when drawing crosses a retrace. Allow
   one catch-up step, never a burst after a long stall or a loading screen. */
u32 port_vi_finish_step(u32 start, int rendered)
{
    u32 elapsed = VIGetRetraceCount() - start;
    if (!elapsed) {
        VIWaitForRetrace();
        return start + 1;
    }
    if (rendered) present_retrace();
    return elapsed > 1 ? retraces - 1 : retraces;
}
