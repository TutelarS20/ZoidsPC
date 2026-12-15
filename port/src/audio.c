/* Audio output: one SDL playback stream at 48 kHz stereo, fed from SDL's audio thread.
   Sources mixed into it:
   - the DVD audio stream (DTK, the voice/ .adp files): the game's AI/DVD streaming calls
     (port/game/sdk_ai.c) start, loop, stop and set its volume; decoding is port/src/dtk.c.
   - MusyX (music and sound effects): 32 kHz buffers mixed by the host DSP
     (port/game/musyx_dsp.c), queued by the game thread on a second stream that SDL
     resamples and mixes with the first.
   ZOIDS_AUDIO_OUT_DUMP=<file> also writes the final device mix there as raw float32.
   Without a window (--headless) or with ZOIDS_NO_AUDIO=1 no device is opened and the
   stream calls only keep their state. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL.h>

#include "port.h"
#include "port_host.h"
#include "dtk.h"

static SDL_AudioStream *out, *musyx;
static SDL_Mutex *lock;
static SDL_AtomicInt muted;

void port_audio_set_mute(int on)
{
    if (SDL_SetAtomicInt(&muted, on != 0) != (on != 0))
        port_log("mixer: master gain=%.3f mute=%d\n", on ? 0.0 : 1.0, on != 0);
}

/* ZOIDS_AUDIO_OUT_DUMP=<file>: the final device mix, written as raw float32 (see postmix) */
static FILE *out_dump;

static struct {
    uint8_t *data;       /* the streamed region of the file */
    size_t size, pos;    /* in bytes, whole blocks */
    int playing, stop_at_end;
    DtkState st;
    int16_t frames[DTK_BLOCK_SAMPLES * 2];
    int frame_pos;       /* next unread frame in frames[], DTK_BLOCK_SAMPLES = none left */
    float vol[2];
} dtk = {.frame_pos = DTK_BLOCK_SAMPLES, .vol = {1, 1}};

static void lock_audio(void)
{
    if (lock)
        SDL_LockMutex(lock);
}

static void unlock_audio(void)
{
    if (lock)
        SDL_UnlockMutex(lock);
}

/* n stereo frames of the stream, added to mix */
static void mix_dtk(float *mix, int n)
{
    for (int i = 0; i < n && dtk.playing; i++) {
        if (dtk.frame_pos == DTK_BLOCK_SAMPLES) {
            if (dtk.pos + DTK_BLOCK_BYTES > dtk.size) {
                /* the drive loops the prepared region until told to stop at its end */
                if (dtk.stop_at_end || dtk.size < DTK_BLOCK_BYTES) {
                    dtk.playing = 0;
                    break;
                }
                dtk.pos = 0;
            }
            dtk_decode_block(&dtk.st, dtk.data + dtk.pos, dtk.frames);
            dtk.pos += DTK_BLOCK_BYTES;
            dtk.frame_pos = 0;
        }
        mix[i * 2] += dtk.frames[dtk.frame_pos * 2] * dtk.vol[0];
        mix[i * 2 + 1] += dtk.frames[dtk.frame_pos * 2 + 1] * dtk.vol[1];
        dtk.frame_pos++;
    }
}

static void SDLCALL feed(void *user, SDL_AudioStream *stream, int additional, int total)
{
    (void)user, (void)total;
    float mix[1024 * 2];
    int16_t pcm[1024 * 2];
    int frames = additional / 4;
    while (frames > 0) {
        int n = frames < 1024 ? frames : 1024;
        memset(mix, 0, sizeof(float) * 2 * (size_t)n);
        lock_audio();
        mix_dtk(mix, n);
        unlock_audio();
        for (int i = 0; i < n * 2; i++) {
            float v = mix[i];
            pcm[i] = (int16_t)(v > 32767.0f ? 32767 : v < -32768.0f ? -32768 : v);
        }
        SDL_PutAudioStreamData(stream, pcm, n * 4);
        frames -= n;
    }
}

/* the final device mix, after all bound streams are mixed and converted; buflen is in bytes */
static void SDLCALL postmix(void *userdata, const SDL_AudioSpec *spec, float *buffer, int buflen)
{
    (void)userdata;
    static int logged;
    static int last_mute = -1;
    static unsigned long long output_frames;
    if (out_dump && !logged) {
        logged = 1;
        port_log("audio: output dump %d ch %d Hz float32\n", spec->channels, spec->freq);
    }
    int mute = SDL_GetAtomicInt(&muted);
    if (mute)
        memset(buffer, 0, (size_t)buflen);
    if (mute != last_mute) {
        port_log("mixer: output gain=%.3f frame=%llu\n", mute ? 0.0 : 1.0, output_frames);
        last_mute = mute;
    }
    if (out_dump) {
        fwrite(buffer, 1, (size_t)buflen, out_dump);
        fflush(out_dump);
    }
    output_frames += (unsigned)buflen / (sizeof(float) * spec->channels);
}

void port_audio_init(void)
{
    port_audio_set_mute(g_port.mute);
    if (g_port.headless || getenv("ZOIDS_NO_AUDIO"))
        return;
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        port_log("audio: %s, running silent\n", SDL_GetError());
        return;
    }
    lock = SDL_CreateMutex();
    SDL_AudioSpec spec = {SDL_AUDIO_S16, 2, DTK_RATE};
    SDL_AudioDeviceID dev = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec);
    if (!dev) {
        port_log("audio: no output device (%s), running silent\n", SDL_GetError());
        return;
    }
    /* both streams are bound to the device, which mixes them (and converts their rates) */
    out = SDL_CreateAudioStream(&spec, NULL);
    if (!out || !SDL_SetAudioStreamGetCallback(out, feed, NULL) || !SDL_BindAudioStream(dev, out)) {
        port_log("audio: stream failed (%s), running silent\n", SDL_GetError());
        SDL_DestroyAudioStream(out);
        SDL_CloseAudioDevice(dev);
        out = NULL;
        return;
    }
    SDL_AudioSpec mspec = {SDL_AUDIO_S16, 2, 32000};
    musyx = SDL_CreateAudioStream(&mspec, NULL);
    if (!musyx || !SDL_BindAudioStream(dev, musyx)) {
        port_log("audio: MusyX stream failed: %s\n", SDL_GetError());
        SDL_DestroyAudioStream(musyx);
        musyx = NULL;
    }
    /* ZOIDS_AUDIO_OUT_DUMP=<file>: the final device mix as raw float32 (see postmix) */
    const char *dump_path = getenv("ZOIDS_AUDIO_OUT_DUMP");
    if (dump_path) {
        out_dump = fopen(dump_path, "wb");
        if (!out_dump)
            port_log("audio: cannot open output dump %s\n", dump_path);
    }
    /* Install even when starting unmuted: CONFIG can toggle at any time.
       The callback only reads an atomic; no device/stream/config lock cycle. */
    SDL_SetAudioPostmixCallback(dev, postmix, NULL);
    port_log("audio: %s, 48 kHz stereo\n", SDL_GetCurrentAudioDriver());
}

/* ---- DVD audio stream ------------------------------------------------------------------- */
int port_audio_stream_prepare(int entry, unsigned offset, unsigned length)
{
    uint8_t *buf = NULL;
    length &= ~(unsigned)(DTK_BLOCK_BYTES - 1);
    if (length) {
        buf = malloc(length);
        if (!buf || port_dvd_read(entry, buf, offset, length) != (long long)length) {
            free(buf);
            port_log("audio: cannot read stream (entry %d, %u bytes at %u)\n", entry, length, offset);
            return 0;
        }
    }
    lock_audio();
    uint8_t *old = dtk.data;
    dtk.data = buf;
    dtk.size = length;
    dtk.pos = 0;
    dtk.stop_at_end = 0;
    dtk.frame_pos = DTK_BLOCK_SAMPLES;
    memset(&dtk.st, 0, sizeof dtk.st);
    unlock_audio();
    free(old);
    return 1;
}

void port_audio_stream_play(int on)
{
    lock_audio();
    dtk.playing = on && dtk.data;
    unlock_audio();
}

void port_audio_stream_stop_at_end(void)
{
    lock_audio();
    dtk.stop_at_end = 1;
    unlock_audio();
}

void port_audio_stream_cancel(void)
{
    lock_audio();
    uint8_t *old = dtk.data;
    dtk.data = NULL;
    dtk.size = dtk.pos = 0;
    dtk.playing = 0;
    unlock_audio();
    free(old);
}

/* AI stream volume: 0-255, linear */
void port_audio_stream_volume(int channel, unsigned vol)
{
    lock_audio();
    float gain = (vol > 255 ? 255 : vol) / 255.0f;
    int changed = dtk.vol[channel & 1] != gain;
    dtk.vol[channel & 1] = gain;
    unlock_audio();
    if (changed)
        port_log("mixer: voice %c gain=%.3f\n", (channel & 1) ? 'R' : 'L', gain);
}

int port_audio_stream_playing(void)
{
    lock_audio();
    int p = dtk.playing;
    unlock_audio();
    return p;
}

/* ---- MusyX output ------------------------------------------------------------------------ */
static unsigned long long musyx_frames;

void port_audio_musyx_push(const short *frames, int count)
{
    musyx_frames += (unsigned)count;
    /* ZOIDS_AUDIO_DUMP=<file>: the MusyX output appended as raw 32 kHz stereo s16, little-endian */
    static FILE *dump;
    static int dump_state = -1;
    if (dump_state < 0) {
        const char *path = getenv("ZOIDS_AUDIO_DUMP");
        dump = path ? fopen(path, "ab") : NULL; /* appended: a soft reset restarts the process */
        dump_state = dump != NULL;
    }
    if (dump_state) {
        fwrite(frames, 4, (size_t)count, dump);
        fflush(dump);
    }
    if (musyx)
        SDL_PutAudioStreamData(musyx, frames, count * 4);
}

/* stereo frames waiting to be played, -1 without an output device */
int port_audio_musyx_queued(void)
{
    return musyx ? SDL_GetAudioStreamQueued(musyx) / 4 : -1;
}

/* Queue depth in milliseconds, using the MusyX stream's source format. */
unsigned port_audio_musyx_queued_ms(void)
{
    SDL_AudioSpec src;
    if (!musyx || !SDL_GetAudioStreamFormat(musyx, &src, NULL) || !src.freq || !src.channels)
        return 0;
    Uint64 bytes_per_frame = (Uint64)SDL_AUDIO_BYTESIZE(src.format) * src.channels;
    return bytes_per_frame
        ? (unsigned)(SDL_GetAudioStreamQueued(musyx) * 1000 / bytes_per_frame / src.freq)
        : 0;
}

/* stereo frames pushed to the MusyX output so far, at 32 kHz (a clock for the game's logs) */
unsigned long long port_audio_musyx_frames(void)
{
    return musyx_frames;
}
