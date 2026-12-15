#include "thp_player.h"

#ifdef ZOIDS_PORT64
/* port64: the decomp splits this function into its own file, but the queue is audio_decode.c's */
extern OSMessageQueue DecodedAudioBufferQueue;
#else
static OSMessageQueue DecodedAudioBufferQueue;
#endif

void *PopDecodedAudioBuffer(s32 flags)
{
    void *buf;
    if (OSReceiveMessage(&DecodedAudioBufferQueue, &buf, flags) == 1) {
        return buf;
    }
    return NULL;
}
