/* Audio interface (AI) and DVD audio streaming: the drive streamed DTK audio (voice/ .adp)
   straight to the AI, which mixed it in at its own volume. Here the file region is handed
   to the host mixer (port/src/audio.c). Streams loop until DVDStopStreamAtEndAsync, as the
   drive's did. The AI DMA side (the DSP's output, MusyX) is not emulated yet. */
#include "types.h"
#include "dvd_file.h"
#include "../include/port_host.h"

static u8 vol_left, vol_right;
static u32 play_state;

void AIInit(u8 *stack) { (void)stack; }
void AISetDSPSampleRate(u32 rate) { (void)rate; }
u32 AIGetDSPSampleRate(void) { return 0; } /* AI_SAMPLERATE_32KHZ, as AIInit leaves it */
u32 AIGetStreamSampleRate(void) { return 1; } /* AI_SAMPLERATE_48KHZ */

void AISetStreamPlayState(u32 state)
{
    play_state = state;
    port_audio_stream_play(state != 0);
}

u32 AIGetStreamPlayState(void) { return play_state; }

void AISetStreamVolLeft(u8 vol)
{
    vol_left = vol;
    port_audio_stream_volume(0, vol);
}

void AISetStreamVolRight(u8 vol)
{
    vol_right = vol;
    port_audio_stream_volume(1, vol);
}

u8 AIGetStreamVolLeft(void) { return vol_left; }
u8 AIGetStreamVolRight(void) { return vol_right; }

/* the file's entry number is in startAddr (port/game/sdk_dvd.c) */
s32 DVDPrepareStreamAsync(DVDFileInfo *file, u32 length, u32 offset, DVDCallback callback)
{
    s32 ok = port_audio_stream_prepare((int)file->startAddr, offset, length);
    if (callback)
        callback(ok ? 0 : -1, file);
    return ok;
}

/* the game passes its DVDFileInfo, whose first member is the command block */
s32 DVDCancelStream(DVDCommandBlock *block)
{
    (void)block;
    port_audio_stream_cancel();
    return 0;
}

s32 DVDStopStreamAtEndAsync(DVDCommandBlock *block, DVDCBCallback callback)
{
    (void)block;
    port_audio_stream_stop_at_end();
    if (callback)
        callback(0, block);
    return 1;
}
