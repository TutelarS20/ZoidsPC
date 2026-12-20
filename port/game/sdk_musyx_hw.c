/* The hardware MusyX drives, on the host:
   - ARAM (16 MB of audio memory the DSP reads samples from): a host buffer; MusyX's
     transfers into it complete at once (src/sdk/musyx/hw_aramdma.c under ZOIDS_PORT64).
   - AI DMA: on the GameCube the AI played the buffer AIInitDMA gave it and interrupted at
     its end; the handler gave it the next one. MusyX's handler (salCallback) uses 5 ms
     buffers (160 stereo frames at 32 kHz) and has the DSP mix the next; the THP player's
     (movie_unit.cpp AudioCallback) fills 240-frame buffers from the movie. Here
     port_musyx_pump, called every retrace, runs as many handlers as buffers would have
     played since (paced by the output's queue when there is a device) and queues each
     buffer the handler set on the host output.
   - DSP: mixed on the host (musyx_dsp.c); the task and mailbox calls do nothing.
   - The cache operations do nothing: there is one coherent memory. */
extern char *getenv(const char *name);
extern int atoi(const char *s);

#include "types.h"
#include "../include/port_host.h"

extern u64 SDL_GetTicksNS(void);
extern u32 port_musyx_dsp_voices(void);
extern u32 port_musyx_active_voices(void);
extern u32 port_musyx_prio_rebuilds;
extern u32 port_audio_musyx_queued_ms(void);
u32 port_musyx_prio_rebuilds;

typedef void (*AIDCallback)(void);

#define ARAM_BASE 0x4000 /* ARInit keeps the first 16 KB for the OS, as on the GameCube */
#define ARAM_SIZE 0x1000000

static u8 *aram;
static AIDCallback dma_callback;
static s32 dma_running;
static const s16 *dma_buffer; /* AIInitDMA: what plays next */
static u32 dma_frames = 160;


u8 *port_aram(void)
{
    if (!aram)
        aram = (u8 *)port_alloc(ARAM_SIZE);
    return aram;
}

void port_aram_write(u32 address, const void *source, u32 length)
{
    static int sfx_log = -1;
    if (sfx_log < 0) {
        const char *env = getenv("ZOIDS_SFX_LOG");
        sfx_log = env ? atoi(env) : 0;
    }
    if (sfx_log)
        port_log("aram: write 0x%x..0x%x (%u bytes)\n", address, address + length, length);
    u8 *a = port_aram();
    if (address >= ARAM_SIZE || length > ARAM_SIZE - address) {
        port_log("musyx: ARAM write out of range (0x%x, %u bytes)\n", address, length);
        return;
    }
    if (source)
        __builtin_memcpy(a + address, source, length);
}

u32 ARGetBaseAddress(void) { return ARAM_BASE; }
u32 ARGetSize(void) { return ARAM_SIZE; }

AIDCallback AIRegisterDMACallback(AIDCallback callback)
{
    AIDCallback old = dma_callback;
    dma_callback = callback;
    return old;
}

void AIInitDMA(uptr start, u32 length)
{
    dma_buffer = (const s16 *)start;
    dma_frames = length / 4;
}
void AIStartDMA(void) { dma_running = 1; }

void DSPInit(void) {}
void DSPAddTask(void *task) { (void)task; }
void DSPSendMailToDSP(u32 mail) { (void)mail; }
u32 DSPCheckMailToDSP(void) { return 0; }

void DCFlushRangeNoSync(void *address, u32 size) { (void)address, (void)size; }
void DCInvalidateRange(void *address, u32 size) { (void)address, (void)size; }
void DCStoreRange(void *address, u32 size) { (void)address, (void)size; }
void DCStoreRangeNoSync(void *address, u32 size) { (void)address, (void)size; }
void PPCSync(void) {}

#define RATE 32000

/* every retrace: the AI interrupts that would have happened since the last one */
void port_musyx_pump(u32 retrace_count)
{
    static u32 acc, last;
    static int stats = -1;
    static u64 stats_start, pump_total, pump_max;
    static u32 pump_count, frames_total, frames_max, prio_last;
#ifdef __ANDROID__
    static u32 empty, minimum = RATE;
#endif
    u64 pump_start = 0;
    if (stats < 0) {
        const char *env = getenv("ZOIDS_AUDIO_STATS");
        stats = env && atoi(env) == 1;
    }
    if (stats)
        pump_start = SDL_GetTicksNS();
    u32 elapsed = retrace_count - last;
    last = retrace_count;
    if (!dma_callback || !dma_running)
        return;
    if (elapsed > 30)
        elapsed = 30; /* after a stall, do not try to catch up more than half a second */
    acc += RATE * 1001u * elapsed; /* NTSC: 60000/1001 retraces a second */
    u32 frames = dma_frames ? dma_frames : 160, n = 0;
    while (acc >= frames * 60000u)
        acc -= frames * 60000u, n++;
    /* keep the output 30-150 ms ahead: the game's 60 Hz and the device's clock drift apart */
    s32 queued = port_audio_musyx_queued();
    if (queued >= 0) {
#ifdef __ANDROID__
        /* Prime enough DMA blocks for a slow frame. Bound latency after
           loads instead of pushing half a second of stale audio. */
        if (stats) {
            if ((u32)queued < minimum) minimum = queued;
            if (!queued) ++empty;
        }
        const u32 target = RATE * 7 / 100;
        u32 needed = (u32)queued < target ? (target - queued + frames - 1) / frames : 0;
        u32 limit = (u32)queued < RATE / 8 ? (RATE / 8 - queued) / frames : 0;
        if (n < needed) n = needed;
        if (n > limit) n = limit;
#else
        if (queued > RATE * 15 / 100 && n)
            n--;
        else if (queued < RATE * 3 / 100)
            n++;
#endif
    }
    u32 ran = 0;
    while (n-- && dma_callback) {
        dma_callback();
        if (dma_buffer && dma_frames)
            port_audio_musyx_push(dma_buffer, (int)dma_frames);
        ran++;
    }
    if (stats) {
        u64 elapsed_ns = SDL_GetTicksNS() - pump_start;
        if (!stats_start)
            stats_start = pump_start;
        pump_total += elapsed_ns;
        if (elapsed_ns > pump_max)
            pump_max = elapsed_ns;
        pump_count++;
        frames_total += ran;
        if (ran > frames_max)
            frames_max = ran;
        if (SDL_GetTicksNS() - stats_start >= 10000000000ULL) {
            port_log("audio: pump avg %llu us max %llu us, frames/pump avg %u max %u, voices %u, dsp voices %u, queued %u ms, prio rebuilds %u\n",
                     pump_count ? (unsigned long long)(pump_total / pump_count / 1000) : 0,
                     (unsigned long long)(pump_max / 1000),
                     pump_count ? frames_total / pump_count : 0, frames_max,
                     port_musyx_active_voices(),
                     port_musyx_dsp_voices(), port_audio_musyx_queued_ms(),
                     port_musyx_prio_rebuilds - prio_last);
#ifdef __ANDROID__
            port_log("audio: DMA minimum before refill %u ms, empty checks %u/%u\n",
                     minimum * 1000 / RATE, empty, pump_count);
            minimum = RATE;
            empty = 0;
#endif
            stats_start = SDL_GetTicksNS();
            pump_total = pump_max = 0;
            pump_count = frames_total = frames_max = 0;
            prio_last = port_musyx_prio_rebuilds;
        }
    }
}

/* ARAM allocation: HSD takes the whole of it for MusyX once */
u32 ARInit(u32 *stack, u32 entries)
{
    (void)stack, (void)entries;
    port_aram();
    return ARAM_BASE;
}

u32 ARAlloc(u32 length)
{
    (void)length;
    return ARAM_BASE;
}

void ARQInit(void) {}
