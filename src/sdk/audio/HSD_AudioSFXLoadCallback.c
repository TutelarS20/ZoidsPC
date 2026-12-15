#include "audio.h"
#include "dvd_file.h"
#include "os_interrupt.h"
#include "os_error.h"
#include "os_memory.h"

typedef struct AudioSFXStack {
    struct AudioSFXStack *next;
    void *pool;
    void *project;
    void *directory;
} AudioSFXStack;

extern AudioSFXStack *hsd_AudioSFXStackTop;
extern s32 hsd_AudioSFXLoadBusyFlag;
extern void *hsd_AudioSFXLoadSam;
extern void *hsd_AudioSFXLoadSdi;
extern void *hsd_AudioSFXLoadPro;
extern u16 hsd_AudioSFXLoadGid;
extern void *hsd_AudioSFXLoadPoo;
#ifdef ZOIDS_PORT64
extern DVDFileInfo hsd_AudioFInfo[];
extern void port_musyx_swap_pool(void *pool, u32 size);
extern void port_musyx_swap_project(void *project, u32 size);
extern void port_musyx_swap_sdir(void *sdir, u32 size);
#endif
extern AudioAllocate hsd_AudioMallocProc;
extern AudioFree hsd_AudioFreeProc;
extern void __assert(const char *file, u32 line, const char *condition);

static inline void *audio_allocate(u32 size)
{
    void *p = hsd_AudioMallocProc(size);
    s32 allocated = p != 0;
    if (!allocated) {
        OSReport("audio heap overflow.\n");
        __assert("audio.c", 51, "p");
    }
    return p;
}

#pragma force_active on
void HSD_AudioSFXLoadCallback(s32 result, DVDFileInfo *file)
{
    AudioSFXStack *entry;
    s32 previous = OSEnableInterrupts();
#ifdef ZOIDS_PORT64
    /* MusyX data to host byte order (port/game/musyx_swap.c); sizes from the file infos */
    port_musyx_swap_pool(hsd_AudioSFXLoadPoo, hsd_AudioFInfo[0].length);
    port_musyx_swap_project(hsd_AudioSFXLoadPro, hsd_AudioFInfo[1].length);
    port_musyx_swap_sdir(hsd_AudioSFXLoadSdi, hsd_AudioFInfo[2].length);
#endif
    sndPushGroup(hsd_AudioSFXLoadPro, hsd_AudioSFXLoadGid, hsd_AudioSFXLoadSam,
                 hsd_AudioSFXLoadSdi, hsd_AudioSFXLoadPoo);
    OSRestoreInterrupts(previous);
    hsd_AudioFreeProc(hsd_AudioSFXLoadSam);
    entry = audio_allocate(sizeof(AudioSFXStack));
    entry->pool = hsd_AudioSFXLoadPoo;
    entry->project = hsd_AudioSFXLoadPro;
    entry->directory = hsd_AudioSFXLoadSdi;
    entry->next = hsd_AudioSFXStackTop;
    hsd_AudioSFXStackTop = entry;
    hsd_AudioSFXLoadBusyFlag = 0;
}
#pragma force_active off
