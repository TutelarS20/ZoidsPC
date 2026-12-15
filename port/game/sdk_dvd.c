/* Dolphin DVD replacements: files are read from the extracted disc tree on the host.
   Reads complete immediately; async calls run their callback before returning. */
#include "types.h"
#include "dvd.h"
#include "dvd_file.h"
#include "../include/port_host.h"

/* the file's entry number lives in startAddr (on the GameCube: its disc offset) */

void DVDInit(void) {}

s32 DVDConvertPathToEntrynum(char *path)
{
    /* missing files are reported once each: the game polls some of them every frame (e.g.
       voice/06/V06_00.adp, which is not on the disc either) */
    static char missing[64][96];
    static s32 nmissing;
    s32 e = port_dvd_entry(path);
    s32 i, k;
    if (e >= 0) {
        port_log("[dvd] %s\n", path);
        return e;
    }
    for (i = 0; i < nmissing; i++) {
        for (k = 0; k < 95 && missing[i][k] == path[k] && path[k]; k++)
            ;
        if (missing[i][k] == path[k] || k == 95)
            return e;
    }
    port_log("[dvd] MISSING %s (reported once)\n", path);
    if (nmissing < 64) {
        for (k = 0; k < 95 && path[k]; k++)
            missing[nmissing][k] = path[k];
        missing[nmissing++][k] = 0;
    }
    return e;
}

s32 DVDFastOpen(s32 entry, DVDFileInfo *file)
{
    long long size = port_dvd_entry_size(entry);
    if (size < 0)
        return 0;
    file->startAddr = (u32)entry;
    file->length = (u32)size;
    file->callback = 0;
    file->cb.state = DVD_STATE_END;
    return 1;
}

s32 DVDOpen(char *name, DVDFileInfo *file)
{
    s32 e = DVDConvertPathToEntrynum(name);
    return e < 0 ? 0 : DVDFastOpen(e, file);
}

s32 DVDClose(DVDFileInfo *file)
{
    (void)file;
    return 1;
}

s32 DVDReadPrio(DVDFileInfo *file, void *address, s32 length, s32 offset, s32 priority)
{
    long long got = port_dvd_read((int)file->startAddr, address, offset, length);
    (void)priority;
    if (got < 0)
        return DVD_RESULT_FATAL_ERROR;
    file->cb.transferredSize = (u32)got;
    file->cb.state = DVD_STATE_END;
    return (s32)got;
}

s32 DVDReadAsyncPrio(DVDFileInfo *file, void *address, s32 length, s32 offset,
                     DVDCallback callback, s32 priority)
{
    s32 got = DVDReadPrio(file, address, length, offset, priority);
    file->callback = callback;
    if (callback)
        callback(got, file);
    return 1;
}

s32 DVDSeekAsyncPrio(DVDFileInfo *file, s32 offset, DVDCallback callback, s32 priority)
{
    (void)offset;
    (void)priority;
    if (callback)
        callback(0, file);
    return 1;
}

/* reads complete before they return: nothing is ever in flight to cancel */
s32 DVDCancel(DVDCommandBlock *block)
{
    (void)block;
    return 0;
}

s32 DVDGetCommandBlockStatus(DVDCommandBlock *block)
{
    (void)block;
    return DVD_STATE_END;
}

s32 DVDGetDriveStatus(void) { return DVD_STATE_END; }
s32 DVDCheckDisk(void) { return 1; }
s32 DVDCancelAll(void) { return 0; }
