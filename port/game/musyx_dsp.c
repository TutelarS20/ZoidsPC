/* MusyX's DSP, on the host (high level). salBuildCommandList (src/sdk/musyx/hw_dspctrl.c)
   prepares a parameter block (_PB) per voice and a command list per 5 ms frame; the DSP ucode
   then mixed 160 frames at 32 kHz. The command list holds 32-bit addresses, so here the same
   work is done from the structures it points at: each active studio, in order,
   - starts its buses (main, aux A, aux B; left, right, surround) from the depop ramps in
     its _SPB (sounds cut off fade out from their last level instead of clicking),
   - mixes in its input studios' previous frame (DL_AND_VOL_MIX),
   - mixes the voices salBuildCommandList linked (port_musyx_dsp_link), in 5 sub-frames of
     32 samples: before each one the voice's patch list for it is applied to its _PB (pitch,
     envelope, ramp resets, stop), then each sample is fetched through the ARAM accelerator
     (DSP-ADPCM, PCM16 or PCM8, with loops), resampled at the pitch ratio, scaled by the
     volume envelope and added to the buses with per-sample volume ramps,
   - hands aux A / aux B to the CPU effects (triple-buffered, as the ucode did) and adds
     their returned output,
   - stores its main bus for the next frame's inputs, and the master studios go to output.
   The resampler is an approximation: cubic (polyphase in the ucode) or linear. */
#include "types.h"
#include "musyx_dsp.h"
#include "../include/port_host.h"

#define SUB 32
#define FRAME 160
#define MAX_CHAIN 64

extern DSPstudioinfo dspStudio[8];
extern u8 salMaxStudioNum, salFrame, salAuxFrame;
extern u8 *port_aram(void);
extern char *getenv(const char *);

static DSPvoice *chain[8][MAX_CHAIN];
static u32 nchain[8];
static u32 last_dsp_voices;

u32 port_musyx_dsp_voices(void) { return last_dsp_voices; }

/* ZOIDS_DSP_WATCH: hexadecimal ARAM byte address to report voices near (0 = off) */
static u32 watch, watch_init;

static u32 parse_hex(const char *s)
{
    u32 v = 0;
    if (!s)
        return 0;
    while (*s == ' ' || *s == '\t')
        s++;
    if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X'))
        s += 2;
    for (; *s; s++) {
        u32 d;
        if (*s >= '0' && *s <= '9')
            d = (u32)(*s - '0');
        else if (*s >= 'a' && *s <= 'f')
            d = (u32)(*s - 'a' + 10);
        else if (*s >= 'A' && *s <= 'F')
            d = (u32)(*s - 'A' + 10);
        else
            break;
        v = v * 16 + d;
    }
    return v;
}

void port_musyx_dsp_begin(void)
{
    for (u32 i = 0; i < 8; i++)
        nchain[i] = 0;
}

void port_musyx_dsp_link(u8 studio, DSPvoice *voice)
{
    if (studio < 8 && nchain[studio] < MAX_CHAIN)
        chain[studio][nchain[studio]++] = voice;
}

/* ---- the ARAM accelerator ----------------------------------------------------------------- */
#define ARAM_SIZE 0x1000000
static s16 clamp16(s32 v) { return (s16)(v < -32768 ? -32768 : v > 32767 ? 32767 : v); }

static u32 rd32(u16 hi, u16 lo) { return (u32)hi << 16 | lo; }

/* the next sample of a voice in its own rate */
static s16 fetch(_PB *pb, const u8 *aram)
{
    u32 cur = rd32(pb->addr.currentAddressHi, pb->addr.currentAddressLo);
    u32 end = rd32(pb->addr.endAddressHi, pb->addr.endAddressLo);
    s32 v = 0;
    switch (pb->addr.format) {
    case 0: { /* DSP-ADPCM: 8-byte frames of a header and 14 nibbles; addresses in nibbles */
        if ((cur & 15) == 0) {
            pb->adpcm.pred_scale = (cur >> 1) < ARAM_SIZE ? aram[cur >> 1] : 0;
            cur += 2;
        }
        u32 byte = (cur >> 1) < ARAM_SIZE ? aram[cur >> 1] : 0;
        s32 nib = (cur & 1) ? (byte & 15) : (byte >> 4);
        if (nib >= 8)
            nib -= 16;
        u32 ci = (pb->adpcm.pred_scale >> 4) & 7;
        s32 c1 = (s16)pb->adpcm.a[ci][0], c2 = (s16)pb->adpcm.a[ci][1];
        s32 val = (nib << (pb->adpcm.pred_scale & 15)) +
                  ((0x400 + c1 * (s16)pb->adpcm.yn1 + c2 * (s16)pb->adpcm.yn2) >> 11);
        v = clamp16(val);
        pb->adpcm.yn2 = pb->adpcm.yn1;
        pb->adpcm.yn1 = (u16)v;
        break;
    }
    case 0xA: /* PCM16, big-endian; addresses in samples */
        if (cur * 2 + 1 < ARAM_SIZE)
            v = (s16)(aram[cur * 2] << 8 | aram[cur * 2 + 1]);
        break;
    case 0x19: /* PCM8; addresses in bytes */
        if (cur < ARAM_SIZE)
            v = (s8)aram[cur] << 8;
        break;
    default:
        break;
    }
    if (cur == end) {
        /* the end is inclusive: go to the loop start (for a one-shot sound, a silent buffer,
           until the CPU sees the sample has played out and stops the voice) */
        cur = rd32(pb->addr.loopAddressHi, pb->addr.loopAddressLo);
        if (pb->addr.format == 0) {
            if (pb->addr.loopFlag) {
                pb->adpcm.pred_scale = pb->adpcmLoop.loop_pred_scale;
                if (pb->loopType == 0) { /* streams keep their history across the loop */
                    pb->adpcm.yn1 = pb->adpcmLoop.loop_yn1;
                    pb->adpcm.yn2 = pb->adpcmLoop.loop_yn2;
                }
            } else {
                pb->adpcm.yn1 = pb->adpcm.yn2 = 0;
            }
        }
        if (pb->addr.loopFlag)
            pb->streamLoopCnt++;
    } else {
        cur++;
    }
    pb->addr.currentAddressHi = (u16)(cur >> 16);
    pb->addr.currentAddressLo = (u16)cur;
    return (s16)v;
}

/* the next output sample at the voice's pitch (ratio 16.16, 1.0 = 32 kHz) */
static s32 resample(_PB *pb, const u8 *aram)
{
    s16 *h = (s16 *)pb->src.last_samples;
    if (pb->srcSelect == 2) /* no conversion */
        return fetch(pb, aram);
    u32 ratio = rd32(pb->src.ratioHi, pb->src.ratioLo);
    u32 acc = pb->src.currentAddressFrac + ratio;
    for (u32 n = acc >> 16; n; n--) {
        h[0] = h[1], h[1] = h[2], h[2] = h[3];
        h[3] = fetch(pb, aram);
    }
    pb->src.currentAddressFrac = (u16)acc;
    float t = (u16)acc / 65536.0f;
    if (pb->srcSelect == 1) /* linear */
        return (s32)(h[2] + (h[3] - h[2]) * t);
    /* cubic (Catmull-Rom) between h[1] and h[2] */
    float p0 = h[0], p1 = h[1], p2 = h[2], p3 = h[3];
    float v = p1 + 0.5f * t * (p2 - p0 + t * (2 * p0 - 5 * p1 + 4 * p2 - p3 + t * (3 * (p1 - p2) + p3 - p0)));
    return clamp16((s32)v);
}

/* ---- voices -------------------------------------------------------------------------------- */
typedef struct Buses {
    s32 main[3][FRAME], a[3][FRAME], b[3][FRAME];
} Buses;

static s32 scale(s32 sample, u16 vol) { return (sample * (s32)(s16)vol) >> 15; }

static void ramp(u16 *vol, u16 delta, u32 on)
{
    if (on)
        *vol = (u16)(*vol + delta);
}

static void mix_voice(DSPvoice *v, Buses *bus, u32 dpl2, const u8 *aram)
{
    _PB *pb = v->pb;
    const u16 *patch = (const u16 *)v->patchData;
    u16 *words = (u16 *)pb;
    s32 last = 0;
    if (!watch_init) {
        watch = parse_hex(getenv("ZOIDS_DSP_WATCH"));
        watch_init = 1;
    }
    for (u32 sub = 0; sub < 5; sub++) {
        for (u32 k = 0; k < pb->update.updNum[sub]; k++, patch += 2)
            if (patch[0] < sizeof(_PB) / 2)
                words[patch[0]] = patch[1];
        if (pb->state != DSP_PB_STATE_PLAYING)
            continue;
        u32 ctrl = pb->mixerCtrl, ramps = ctrl & 8;
        u32 aux_a = ctrl & 1, aux_b = dpl2 ? ctrl & 0x10 : ctrl & 2, surround = ctrl & 4;
        _PBMIX *m = &pb->mix;
        for (u32 i = sub * SUB; i < (sub + 1) * SUB; i++) {
            s32 s = resample(pb, aram);
            s = (s * (s32)pb->ve.currentVolume) >> 15;
            pb->ve.currentVolume = (u16)((s32)pb->ve.currentVolume + (s16)pb->ve.currentDelta);
            last = s;
            bus->main[0][i] += scale(s, m->vL);
            bus->main[1][i] += scale(s, m->vR);
            ramp(&m->vL, m->vDeltaL, ramps);
            ramp(&m->vR, m->vDeltaR, ramps);
            if (surround) {
                bus->main[2][i] += scale(s, m->vS);
                ramp(&m->vS, m->vDeltaS, ramps);
            }
            if (aux_a) {
                bus->a[0][i] += scale(s, m->vAuxAL);
                bus->a[1][i] += scale(s, m->vAuxAR);
                ramp(&m->vAuxAL, m->vDeltaAuxAL, ramps);
                ramp(&m->vAuxAR, m->vDeltaAuxAR, ramps);
                if (surround || dpl2) {
                    bus->a[2][i] += scale(s, m->vAuxAS);
                    ramp(&m->vAuxAS, m->vDeltaAuxAS, ramps);
                }
            }
            if (aux_b) {
                bus->b[0][i] += scale(s, m->vAuxBL);
                bus->b[1][i] += scale(s, m->vAuxBR);
                ramp(&m->vAuxBL, m->vDeltaAuxBL, ramps);
                ramp(&m->vAuxBR, m->vDeltaAuxBR, ramps);
                if (surround && !dpl2) {
                    bus->b[2][i] += scale(s, m->vAuxBS);
                    ramp(&m->vAuxBS, m->vDeltaAuxBS, ramps);
                }
            }
        }
    }
    /* the last output per bus, for the CPU's depop when the voice is cut */
    pb->dpop.aL = (u16)scale(last, pb->mix.vL);
    pb->dpop.aR = (u16)scale(last, pb->mix.vR);
    pb->dpop.aS = (u16)scale(last, pb->mix.vS);
    pb->dpop.aAuxAL = (u16)scale(last, pb->mix.vAuxAL);
    pb->dpop.aAuxAR = (u16)scale(last, pb->mix.vAuxAR);
    pb->dpop.aAuxAS = (u16)scale(last, pb->mix.vAuxAS);
    pb->dpop.aAuxBL = (u16)scale(last, pb->mix.vAuxBL);
    pb->dpop.aAuxBR = (u16)scale(last, pb->mix.vAuxBR);
    pb->dpop.aAuxBS = (u16)scale(last, pb->mix.vAuxBS);
    if (watch != 0) {
        u32 byteaddr = rd32(pb->addr.currentAddressHi, pb->addr.currentAddressLo);
        if (pb->addr.format == 0)
            byteaddr >>= 1;
        if (byteaddr >= watch && byteaddr < watch + 2200)
            port_log("dsp: watch state %d fmt %d addr 0x%x env %d delta %d vL %d vR %d ratio 0x%x ctrl 0x%x src %d last %d\n",
                     pb->state, pb->addr.format, byteaddr, pb->ve.currentVolume,
                     (s16)pb->ve.currentDelta, pb->mix.vL, pb->mix.vR,
                     rd32(pb->src.ratioHi, pb->src.ratioLo), pb->mixerCtrl,
                     pb->srcSelect, last);
    }
}

/* ---- studios ------------------------------------------------------------------------------- */
static void depop(s32 *bus, u16 *start_hi, u16 delta)
{
    s32 v = *(s32 *)start_hi; /* written there as one 32-bit value by DoDepopFade */
    for (u32 i = 0; i < FRAME; i++, v += (s16)delta)
        bus[i] = v;
}

/* bus <-> the planar L/R/S buffer (160 s32 each) the CPU side uses */
static void store(s32 *dst, s32 (*bus)[FRAME])
{
    for (u32 c = 0; c < 3; c++)
        for (u32 i = 0; i < FRAME; i++)
            dst[c * FRAME + i] = bus[c][i];
}

static void add(s32 (*bus)[FRAME], const s32 *src, u16 vol)
{
    for (u32 c = 0; c < 3; c++)
        for (u32 i = 0; i < FRAME; i++)
            bus[c][i] += (s32)(((s64)src[c * FRAME + i] * vol) >> 15);
}

void port_musyx_dsp_render(s16 *dest)
{
    static Buses bus;
    static s32 out[3][FRAME];
    const u8 *aram = port_aram();
    u8 aux_get = (u8)((salAuxFrame + 1) % 3);
    last_dsp_voices = 0;
    for (u32 st = 0; st < 8; st++)
        last_dsp_voices += nchain[st];
    for (u32 c = 0; c < 3; c++)
        for (u32 i = 0; i < FRAME; i++)
            out[c][i] = 0;
    for (u32 st = 0; st < salMaxStudioNum && st < 8; st++) {
        DSPstudioinfo *sp = &dspStudio[st];
        if (sp->state != DSP_STUDIO_STATE_ACTIVE)
            continue;
        _SPB *spb = sp->spb;
        depop(bus.main[0], &spb->dpopLHi, spb->dpopLDelta);
        depop(bus.main[1], &spb->dpopRHi, spb->dpopRDelta);
        depop(bus.main[2], &spb->dpopSHi, spb->dpopSDelta);
        depop(bus.a[0], &spb->dpopALHi, spb->dpopALDelta);
        depop(bus.a[1], &spb->dpopARHi, spb->dpopARDelta);
        depop(bus.a[2], &spb->dpopASHi, spb->dpopASDelta);
        depop(bus.b[0], &spb->dpopBLHi, spb->dpopBLDelta);
        depop(bus.b[1], &spb->dpopBRHi, spb->dpopBRDelta);
        depop(bus.b[2], &spb->dpopBSHi, spb->dpopBSDelta);
        for (u32 in = 0; in < sp->numInputs; in++) {
            const s32 *src = dspStudio[sp->in[in].studio].main[salFrame ^ 1];
            add(bus.main, src, sp->in[in].vol);
            add(bus.a, src, sp->in[in].volA);
            add(bus.b, src, sp->in[in].volB);
        }
        u32 dpl2 = sp->type != SND_STUDIO_TYPE_STD;
        for (u32 k = 0; k < nchain[st]; k++)
            mix_voice(chain[st][k], &bus, dpl2, aram);
        if (sp->auxAHandler) {
            store(sp->auxA[salAuxFrame], bus.a);
            add(bus.main, sp->auxA[aux_get], 0x8000);
        }
        if (!dpl2 && sp->auxBHandler) {
            store(sp->auxB[salAuxFrame], bus.b);
            add(bus.main, sp->auxB[aux_get], 0x8000);
        } else if (dpl2) {
            store(sp->auxB[salFrame], bus.b); /* rear channels: not output in stereo */
        }
        store(sp->main[salFrame], bus.main);
        if (sp->isMaster)
            for (u32 c = 0; c < 3; c++)
                for (u32 i = 0; i < FRAME; i++)
                    out[c][i] += bus.main[c][i];
    }
    /* stereo with the surround channel matrixed out of phase (Dolby Surround) */
    for (u32 i = 0; i < FRAME; i++) {
        s32 s = (out[2][i] * 23170) >> 15; /* -3 dB */
        dest[i * 2] = clamp16(out[0][i] - s);
        dest[i * 2 + 1] = clamp16(out[1][i] + s);
    }
}
