/* Dolphin CARD replacement: slot A holds a 16 Mbit card (251 blocks of 8 KiB) whose files
   live on the host (port/src/card_host.c); slot B is empty. Asynchronous calls finish at
   once: the result is kept for CARDGetResultCode and the callback, if any, runs before the
   call returns. */
#include "types.h"
#include "card.h"
#include "card_status.h"
#include "../include/port_host.h"

#define SECTOR_SIZE 8192
#define MEM_SIZE_MBITS 16
#define USER_BLOCKS 251

typedef struct PortCardFile {
    char name[CARD_FILENAME_MAX + 1];
    s32 length;
} PortCardFile;

static PortCardFile files[CARD_MAX_FILE];
static s32 file_count;
static s32 mounted;
static s32 result_code[2];
static s32 xferred[2];

static s32 finish(s32 chan, s32 result, CARDCallback callback)
{
    if (chan >= 0 && chan < 2)
        result_code[chan] = result;
    if (callback)
        callback(chan, result);
    return result;
}

static s32 present(s32 chan) { return chan == 0; }

static void scan_files(void)
{
    long long size;
    file_count = 0;
    while (file_count < CARD_MAX_FILE &&
           port_card_list(0, file_count, files[file_count].name, sizeof files[0].name, &size)) {
        files[file_count].length = (s32)size;
        file_count++;
    }
}

static s32 find(const char *name)
{
    s32 i, k;
    for (i = 0; i < file_count; i++) {
        for (k = 0; k < CARD_FILENAME_MAX && files[i].name[k] == name[k] && name[k]; k++)
            ;
        if (k == CARD_FILENAME_MAX || files[i].name[k] == name[k])
            return i;
    }
    return -1;
}

static s32 used_blocks(void)
{
    s32 i, n = 0;
    for (i = 0; i < file_count; i++)
        n += (files[i].length + SECTOR_SIZE - 1) / SECTOR_SIZE;
    return n;
}

static s32 check_chan(s32 chan)
{
    if (chan < 0 || chan > 1)
        return CARD_RESULT_FATAL_ERROR;
    if (!present(chan))
        return CARD_RESULT_NOCARD;
    return mounted ? CARD_RESULT_READY : CARD_RESULT_NOCARD;
}

void CARDInit(void) {}

s32 CARDGetResultCode(s32 chan) { return (chan >= 0 && chan < 2) ? result_code[chan] : CARD_RESULT_FATAL_ERROR; }
s32 CARDGetXferredBytes(s32 chan) { return (chan >= 0 && chan < 2) ? xferred[chan] : 0; }

s32 CARDProbe(s32 chan) { return present(chan); }

s32 CARDProbeEx(s32 chan, s32 *memory_size, s32 *sector_size)
{
    if (!present(chan))
        return CARD_RESULT_NOCARD;
    if (memory_size)
        *memory_size = MEM_SIZE_MBITS;
    if (sector_size)
        *sector_size = SECTOR_SIZE;
    return CARD_RESULT_READY;
}

s32 CARDMountAsync(s32 chan, void *work_area, CARDCallback detach_callback, CARDCallback attach_callback)
{
    (void)work_area;
    (void)detach_callback;
    if (!present(chan))
        return finish(chan, CARD_RESULT_NOCARD, attach_callback);
    mounted = 1;
    scan_files();
    return finish(chan, CARD_RESULT_READY, attach_callback);
}

s32 CARDMount(s32 chan, void *work, CARDCallback detach_callback)
{
    return CARDMountAsync(chan, work, detach_callback, 0);
}

s32 CARDUnmount(s32 chan)
{
    if (!present(chan))
        return finish(chan, CARD_RESULT_NOCARD, 0);
    mounted = 0;
    return finish(chan, CARD_RESULT_READY, 0);
}

s32 CARDCheckExAsync(s32 chan, s32 *transferred_bytes, CARDCallback callback)
{
    if (transferred_bytes)
        *transferred_bytes = 0;
    return finish(chan, check_chan(chan), callback);
}
s32 CARDCheckAsync(s32 chan, CARDCallback callback) { return CARDCheckExAsync(chan, 0, callback); }
s32 CARDCheck(s32 chan) { return CARDCheckAsync(chan, 0); }

s32 CARDFormat(s32 chan)
{
    s32 r = check_chan(chan);
    if (r == CARD_RESULT_READY) {
        while (file_count > 0) {
            port_card_delete(0, files[0].name);
            scan_files();
        }
    }
    return finish(chan, r, 0);
}

s32 CARDGetMemSize(s32 chan, u16 *size)
{
    if (!present(chan))
        return CARD_RESULT_NOCARD;
    if (size)
        *size = MEM_SIZE_MBITS;
    return CARD_RESULT_READY;
}

s32 CARDGetSectorSize(s32 chan, u32 *size)
{
    s32 r = check_chan(chan);
    if (r == CARD_RESULT_READY && size)
        *size = SECTOR_SIZE;
    return r;
}

s32 CARDFreeBlocks(s32 chan, s32 *bytes_free, s32 *files_free)
{
    s32 r = check_chan(chan);
    if (r != CARD_RESULT_READY)
        return r;
    if (bytes_free)
        *bytes_free = (USER_BLOCKS - used_blocks()) * SECTOR_SIZE;
    if (files_free)
        *files_free = CARD_MAX_FILE - file_count;
    return CARD_RESULT_READY;
}

s32 CARDOpen(s32 chan, char *name, CARDFileInfo *file)
{
    s32 r = check_chan(chan);
    s32 i;
    if (r != CARD_RESULT_READY)
        return r;
    i = find(name);
    if (i < 0)
        return CARD_RESULT_NOFILE;
    file->chan = chan;
    file->fileNo = i;
    file->offset = 0;
    file->length = files[i].length;
    file->iBlock = 0;
    return CARD_RESULT_READY;
}

s32 CARDClose(CARDFileInfo *file)
{
    (void)file;
    return CARD_RESULT_READY;
}

s32 CARDCreateAsync(s32 chan, const char *name, u32 size, CARDFileInfo *file, CARDCallback callback)
{
    s32 r = check_chan(chan);
    CARDStat st;
    s32 k;
    if (r != CARD_RESULT_READY)
        return finish(chan, r, callback);
    if (find(name) >= 0)
        return finish(chan, CARD_RESULT_EXIST, callback);
    if (file_count >= CARD_MAX_FILE || used_blocks() + (s32)((size + SECTOR_SIZE - 1) / SECTOR_SIZE) > USER_BLOCKS)
        return finish(chan, CARD_RESULT_INSSPACE, callback);
    if (!port_card_create(0, name, size))
        return finish(chan, CARD_RESULT_IOERROR, callback);
    for (k = 0; k < (s32)sizeof st; k++)
        ((u8 *)&st)[k] = 0;
    for (k = 0; k < CARD_FILENAME_MAX && name[k]; k++)
        st.fileName[k] = name[k];
    st.length = size;
    st.gameName[0] = 'G'; st.gameName[1] = 'Z'; st.gameName[2] = 'S'; st.gameName[3] = 'E';
    st.company[0] = '7'; st.company[1] = '0';
    port_card_meta(0, name, &st, sizeof st, 1);
    scan_files();
    return finish(chan, CARDOpen(chan, (char *)name, file), callback);
}

s32 CARDDelete(s32 chan, const char *name)
{
    s32 r = check_chan(chan);
    if (r != CARD_RESULT_READY)
        return finish(chan, r, 0);
    if (find(name) < 0)
        return finish(chan, CARD_RESULT_NOFILE, 0);
    port_card_delete(0, name);
    scan_files();
    return finish(chan, CARD_RESULT_READY, 0);
}

static s32 file_io(CARDFileInfo *file, void *buffer, long length, long offset, int write, CARDCallback callback)
{
    s32 chan = file->chan;
    s32 r = check_chan(chan);
    long long done;
    if (r != CARD_RESULT_READY)
        return finish(chan, r, callback);
    if (file->fileNo < 0 || file->fileNo >= file_count)
        return finish(chan, CARD_RESULT_NOFILE, callback);
    if (offset < 0 || length < 0 || offset + length > files[file->fileNo].length)
        return finish(chan, CARD_RESULT_LIMIT, callback);
    done = port_card_io(0, files[file->fileNo].name, buffer, offset, length, write);
    if (done != length)
        return finish(chan, CARD_RESULT_IOERROR, callback);
    xferred[chan] += (s32)length;
    return finish(chan, CARD_RESULT_READY, callback);
}

s32 CARDReadAsync(CARDFileInfo *file, void *buffer, s32 length, s32 offset, CARDCallback callback)
{
    return file_io(file, buffer, length, offset, 0, callback);
}
long CARDRead(CARDFileInfo *file, void *buffer, long length, long offset)
{
    return file_io(file, buffer, length, offset, 0, 0);
}
long CARDWriteAsync(CARDFileInfo *file, void *buffer, long length, long offset, CARDCallback callback)
{
    return file_io(file, buffer, length, offset, 1, callback);
}
long CARDWrite(CARDFileInfo *file, void *buffer, long length, long offset)
{
    return file_io(file, buffer, length, offset, 1, 0);
}

s32 CARDGetStatus(s32 chan, s32 file_number, CARDStat *status)
{
    s32 r = check_chan(chan);
    s32 k;
    if (r != CARD_RESULT_READY)
        return r;
    if (file_number < 0 || file_number >= file_count)
        return CARD_RESULT_NOFILE;
    for (k = 0; k < (s32)sizeof *status; k++)
        ((u8 *)status)[k] = 0;
    port_card_meta(0, files[file_number].name, status, sizeof *status, 0);
    for (k = 0; k < CARD_FILENAME_MAX; k++)
        status->fileName[k] = files[file_number].name[k];
    status->length = files[file_number].length;
    return CARD_RESULT_READY;
}

s32 CARDSetStatusAsync(s32 chan, s32 file_number, CARDStat *status, CARDCallback callback)
{
    s32 r = check_chan(chan);
    if (r != CARD_RESULT_READY)
        return finish(chan, r, callback);
    if (file_number < 0 || file_number >= file_count)
        return finish(chan, CARD_RESULT_NOFILE, callback);
    port_card_meta(0, files[file_number].name, status, sizeof *status, 1);
    return finish(chan, CARD_RESULT_READY, callback);
}
s32 CARDSetStatus(s32 chan, s32 file_number, CARDStat *status)
{
    return CARDSetStatusAsync(chan, file_number, status, 0);
}
