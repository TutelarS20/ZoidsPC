#include "../../port/src/port_menu_scope.h"
extern "C" {
#include "s_file_unit_internal.h"
#undef lit_692
#define lit_692 "Syns"
#undef lit_693
#define lit_693 "Syne"
#undef lit_694
#define lit_694 "Synr"
void *sReadFileLen(char *name, s32 *size)
{
    DVDFileInfo3 file;
    s32 length;
    void *memory;

    if (size != 0)
        *size = 0;
    debug11();
    dspLoadNow();
    memory = 0;
    OSReport("loading file (%s) ...", name);
    if (!DVDOpen(name, &file)) {
        OSReport("cannot open file\n", name);
        return 0;
    }
    length = file.length;
    OSReport("size[%d]..", length);
    if (length != 0) {
        memory = malloc2((length + 31) & ~31);
        if (memory == 0) {
            OSReport("error........cannot allocate memory\n");
            DVDClose(&file);
            return 0;
        }
        OSReport("memAloc...[%X]....", memory);
        if (fReadO(&file, memory, length) < 0) {
            OSReport("cannot load file\n");
            DVDClose(&file);
            free(memory);
            OSReport(lit_473);
            return 0;
        }
    }
    DVDClose(&file);
    OSReport("Done\n");
    if (size != 0)
        *size = length;
    return memory;
}
#undef lit_739
#define lit_739 "loading file (%s) ..."
#undef lit_740
#define lit_740 "cannot open file\n"
#undef lit_741
#define lit_741 "size[%d].."
#undef lit_742
#define lit_742 "error........cannot allocate memory\n"
#undef lit_743
#define lit_743 "memAloc...[%X]...."
#undef lit_744
#define lit_744 "cannot load file\n"
#undef lit_745
#define lit_745 "Done\n"
s32 sReadFileLenPtr(char *name, char *buf, s32 ofst, s32 len)
{
    DVDFileInfo3 file;
    s32 size;
    s32 base;
    s32 result;
    char *mem;

    debug11();
    dspLoadNow();
    OSReport("loading file (%s) ...", name);
    if (!DVDOpen(name, &file)) {
        OSReport("cannot open file\n", name);
        return -1;
    }
    size = file.length;
    OSReport("size[%d]..", size);
    if (size <= ofst)
        size = 0;
    if (size < ofst + len)
        len = size - ofst;
    if (len <= 0)
        len = 0;
    if (len == 0)
        size = 0;
    result = len;
    if (size != 0) {
        base = ofst & ~3;
        mem = (char *)malloc2(len + 32);
        if (mem != 0) {
            fReadO2(&file, mem, (len + (ofst - base) + 31) & ~31, base);
            MemCpy(mem + (ofst - base), buf, len);
            free(mem);
        }
    }
    buf[len] = 0;
    DVDClose(&file);
    OSReport("Done\n");
    return result;
}
void *sArchiveLoad(char *name, void **out)
{
    s32 length;
    void *data;
    void *arc;

    if (out != 0)
        *out = 0;
    OSReport("archive load %s ", name);
    if (!fexist(name)) {
        OSReport("where?\n");
        return 0;
    }
    data = sReadFileLen(name, &length);
    if (data == 0)
        return 0;
    if (out != 0)
        *out = data;
#ifdef ZOIDS_PORT64
    arc = mallocSys(port_hsd_archive_size()); /* sizeof(HSD_Archive), 0x44 on GameCube */
#else
    arc = mallocSys(0x44);
#endif
    if (arc == 0) {
        OSReport("error lost \n");
        free(data);
        if (out != 0)
            *out = 0;
        return 0;
    }
    OSReport("archive ok \n");
    HSD_ArchiveParse(arc, data, length);
    return arc;
}
#undef lit_784
#define lit_784 "archive load %s "
#undef lit_785
#define lit_785 "where?\n"
#undef lit_786
#define lit_786 "error lost \n"
#undef lit_787
#define lit_787 "archive ok \n"
}
