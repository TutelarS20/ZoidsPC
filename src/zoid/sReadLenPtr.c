#include "types.h"

extern s32 sReadPre(void);
extern s32 sReadFileLenPtr(char *name, char *buf, s32 ofst, s32 len);

/* port64: the buffer was an s32 here, truncating its address */
s32 sReadLenPtr(char *name, void *buf, s32 ofst, s32 len)
{
    sReadPre();
#ifdef ZOIDS_PORT64
    /* sReadFileLenPtr always stores a terminating 0 after the data, one byte past the
       s16/s32 variables the game reads its table entries into (it overflowed on the
       GameCube too). Small reads go through a buffer with room for it. */
    if (len > 0 && len <= 4) {
        char tmp[8];
        s32 i, result = sReadFileLenPtr(name, tmp, ofst, len);
        for (i = 0; i < result && i < len; i++)
            ((char *)buf)[i] = tmp[i];
        return result;
    }
#endif
    return sReadFileLenPtr(name, (char *)buf, ofst, len);
}
