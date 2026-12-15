/* THP video decompression (replaces src/thp/thp_decompress.c, whose IDCT and Huffman decoding
   are paired-single assembly). THP frames are baseline JPEG, 4:2:0, decoded a row of 16x16
   MCUs at a time into GX I8 textures (Y full size, U and V half size) in their tiled layout:
   8x4-pixel tiles of 32 bytes, rows of tiles one after the other.

   The original decodes each MCU row into the CPU's locked cache and DMAs it out
   (LCStoreData); here the "locked cache" is ordinary memory and the copy a memcpy. The bit
   reader keeps the original's state (video_tables.c, __THPPrepBitStream): the 32-bit word at
   'c' in 'currByte', read big-endian, and 'cnt' - 1 bits of it already used (33: all of it).
   There is no 0xFF00 byte stuffing in THP data, and restart intervals only realign to a byte.

   The IDCT is the AAN float one the assembly computes (libjpeg's jidctflt): the quantization
   tables already hold the AAN scale factors (video_tables.c), rows first, then columns; the
   result is biased by 1024 and stored through a quantized store that divides by 8 and
   saturates to u8 (GQR6: u8, scale -3), truncating like the hardware's conversion. */
#include "types.h"

typedef int BOOL;
typedef u8 THPSample;
typedef s16 THPCoeff;
typedef f32 THPQuantTab[64];

typedef struct _THPHuffmanTab {
    u8 quick[32];
    u8 increment[32];
    u8 *Vij;
    s32 maxCode[18];
    s32 valPtr[18];
    u8 Vij1;
    u8 pad[11];
} THPHuffmanTab;

typedef struct _THPComponent {
    u8 quantizationTableSelector;
    u8 DCTableSelector;
    u8 ACTableSelector;
    THPCoeff predDC;
} THPComponent;

typedef struct _THPFileInfo {
    THPQuantTab quantTabs[3];
    THPHuffmanTab huffmanTabs[4];
    THPComponent components[3];
    u16 xPixelSize;
    u16 yPixelSize;
    u16 MCUsPerRow;
    u16 decompressedY;
    u8 *c;
    u32 currByte;
    u32 cnt;
    u8 validHuffmanTabs;
    u8 RST;
    u16 nMCU;
    u16 currMCU;
    u8 *dLC[3];
} THPFileInfo;

extern void __THPPrepBitStream(void);

/* the decoder's globals (video_tables.c shares them) */
THPHuffmanTab *Ydchuff, *Udchuff, *Vdchuff, *Yachuff, *Uachuff, *Vachuff;
THPSample *Gbase;
u32 Gwid;
f32 *Gq;
THPFileInfo *__THPInfo;
BOOL __THPInitFlag;
u8 *__THPWorkArea;
THPCoeff *__THPMCUBuffer[6];
u8 *__THPHuffmanBits, *__THPHuffmanSizeTab;
u16 *__THPHuffmanCodeTab;

#define LC_MAX_WIDTH 1024 /* the work rows hold MCU rows up to this wide */
static u8 *__THPLCWork512[3];
static u8 *__THPLCWork640[3];

static const u8 natural_order[64] = {
    0,  1,  8,  16, 9,  2,  3,  10, 17, 24, 32, 25, 18, 11, 4,  5,  12, 19, 26, 33, 40, 48,
    41, 34, 27, 20, 13, 6,  7,  14, 21, 28, 35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23,
    30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63,
};

/* ---- the locked cache ------------------------------------------------------------------------ */
void LCEnable(void) {}
void LCDisable(void) {}
void LCQueueWait(u32 len) { (void)len; }
u32 LCStoreData(void *dest, void *src, u32 len)
{
    __builtin_memcpy(dest, src, len);
    return (len + 31) / 32;
}
u32 PPCMfhid2(void) { return 0x10000000; } /* HID2: the locked cache is enabled */

/* ---- bit reader and Huffman decoding --------------------------------------------------------- */
static u32 be32(const u8 *p) { return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3]; }

static u32 get_bits(THPFileInfo *info, u32 n) /* 1 <= n <= 16 */
{
    u32 used = info->cnt - 1, v;
    if (used + n <= 32) {
        v = (u32)(((u64)info->currByte << used) >> (32 - n)) & ((1u << n) - 1);
        info->cnt += n;
    } else {
        u32 have = 32 - used, rest = n - have;
        u32 high = info->currByte & ((1u << have) - 1);
        info->c += 4;
        info->currByte = be32(info->c);
        v = high << rest | info->currByte >> (32 - rest);
        info->cnt = 1 + rest;
    }
    return v;
}

static u32 huff_decode(THPFileInfo *info, const THPHuffmanTab *h)
{
    s32 code = 0;
    for (u32 length = 1; length <= 16; length++) {
        code = code << 1 | (s32)get_bits(info, 1);
        if (code <= h->maxCode[length])
            return h->Vij[code + h->valPtr[length]];
    }
    return 0; /* not a code of this table: corrupt data */
}

static s32 receive_extend(THPFileInfo *info, u32 size)
{
    if (!size)
        return 0;
    u32 v = get_bits(info, size);
    return v < 1u << (size - 1) ? (s32)v - (1 << size) + 1 : (s32)v;
}

static void decode_block(THPFileInfo *info, THPCoeff *block, THPComponent *comp, const THPHuffmanTab *dc,
                         const THPHuffmanTab *ac)
{
    __builtin_memset(block, 0, 64 * sizeof(THPCoeff));
    comp->predDC = (THPCoeff)(comp->predDC + receive_extend(info, huff_decode(info, dc)));
    block[0] = comp->predDC;
    for (u32 k = 1; k < 64; k++) {
        u32 rs = huff_decode(info, ac), run = rs >> 4, size = rs & 15;
        if (size) {
            k += run;
            if (k > 63)
                break;
            block[natural_order[k]] = (THPCoeff)receive_extend(info, size);
        } else {
            if (run != 15)
                break; /* end of block */
            k += 15;
        }
    }
}

static void __THPHuffDecodeDCTCompY(THPFileInfo *info, THPCoeff *block)
{
    decode_block(info, block, &info->components[0], Ydchuff, Yachuff);
}
static void __THPHuffDecodeDCTCompU(THPFileInfo *info, THPCoeff *block)
{
    decode_block(info, block, &info->components[1], Udchuff, Uachuff);
}
static void __THPHuffDecodeDCTCompV(THPFileInfo *info, THPCoeff *block)
{
    decode_block(info, block, &info->components[2], Vdchuff, Vachuff);
}

/* ---- IDCT ------------------------------------------------------------------------------------ */
static void idct_1d(const f32 *in, s32 step, f32 *out, s32 out_step)
{
    f32 tmp0 = in[0], tmp1 = in[2 * step], tmp2 = in[4 * step], tmp3 = in[6 * step];
    f32 tmp10 = tmp0 + tmp2, tmp11 = tmp0 - tmp2;
    f32 tmp13 = tmp1 + tmp3, tmp12 = (tmp1 - tmp3) * 1.414213562f - tmp13;
    tmp0 = tmp10 + tmp13;
    tmp3 = tmp10 - tmp13;
    tmp1 = tmp11 + tmp12;
    tmp2 = tmp11 - tmp12;
    f32 tmp4 = in[1 * step], tmp5 = in[3 * step], tmp6 = in[5 * step], tmp7 = in[7 * step];
    f32 z13 = tmp6 + tmp5, z10 = tmp6 - tmp5, z11 = tmp4 + tmp7, z12 = tmp4 - tmp7;
    tmp7 = z11 + z13;
    tmp11 = (z11 - z13) * 1.414213562f;
    f32 z5 = (z10 + z12) * 1.847759065f;
    tmp10 = 1.082392200f * z12 - z5;
    tmp12 = -2.613125930f * z10 + z5;
    tmp6 = tmp12 - tmp7;
    tmp5 = tmp11 - tmp6;
    tmp4 = tmp10 + tmp5;
    out[0 * out_step] = tmp0 + tmp7;
    out[7 * out_step] = tmp0 - tmp7;
    out[1 * out_step] = tmp1 + tmp6;
    out[6 * out_step] = tmp1 - tmp6;
    out[2 * out_step] = tmp2 + tmp5;
    out[5 * out_step] = tmp2 - tmp5;
    out[4 * out_step] = tmp3 + tmp4;
    out[3 * out_step] = tmp3 - tmp4;
}

static u8 to_sample(f32 v)
{
    f32 s = (v + 1024.0f) * 0.125f;
    if (s <= 0.0f)
        return 0;
    if (s >= 255.0f)
        return 255;
    return (u8)(s32)s;
}

/* the 8x8 block at pixel (x_pos, y_pos) of the MCU row at Gbase, Gwid pixels wide, tiled */
static void idct_block(const THPCoeff *in, u32 x_pos, u32 y_pos)
{
    f32 deq[64], ws[64], col[8];
    for (u32 i = 0; i < 64; i++)
        deq[i] = (f32)in[i] * Gq[i];
    for (u32 r = 0; r < 8; r++)
        idct_1d(&deq[r * 8], 1, &ws[r * 8], 1);
    for (u32 c = 0; c < 8; c++) {
        idct_1d(&ws[c], 8, col, 1);
        u32 x = x_pos + c;
        for (u32 r = 0; r < 8; r++) {
            u32 y = y_pos + r;
            Gbase[(y >> 2) * (Gwid * 4) + (x >> 3) * 32 + (y & 3) * 8 + (x & 7)] = to_sample(col[r]);
        }
    }
}

/* ---- MCU rows -------------------------------------------------------------------------------- */
static void restart_check(u32 cap)
{
    if (__THPInfo->RST != 0) {
        if ((--__THPInfo->currMCU) == 0) {
            __THPInfo->currMCU = __THPInfo->nMCU;
            __THPInfo->cnt = 1 + ((__THPInfo->cnt + 6) & 0xFFFFFFF8);
            if (__THPInfo->cnt > cap)
                __THPInfo->cnt = 33;
            __THPInfo->components[0].predDC = 0;
            __THPInfo->components[1].predDC = 0;
            __THPInfo->components[2].predDC = 0;
        }
    }
}

/* one MCU row of an x-pixel-wide frame into work[3]; cap: the restart realignment's limit,
   which differs between the original's 512x448 / 640x480 paths (33) and the others (32) */
static void decompress_row(u8 **work, u32 x, u32 cap)
{
    u32 cl_num, x_pos;
    THPComponent *comp;

    LCQueueWait(3);
    for (cl_num = 0; cl_num < __THPInfo->MCUsPerRow; cl_num++) {
        __THPHuffDecodeDCTCompY(__THPInfo, __THPMCUBuffer[0]);
        __THPHuffDecodeDCTCompY(__THPInfo, __THPMCUBuffer[1]);
        __THPHuffDecodeDCTCompY(__THPInfo, __THPMCUBuffer[2]);
        __THPHuffDecodeDCTCompY(__THPInfo, __THPMCUBuffer[3]);
        __THPHuffDecodeDCTCompU(__THPInfo, __THPMCUBuffer[4]);
        __THPHuffDecodeDCTCompV(__THPInfo, __THPMCUBuffer[5]);

        comp = &__THPInfo->components[0];
        Gbase = work[0];
        Gwid = x;
        Gq = __THPInfo->quantTabs[comp->quantizationTableSelector];
        x_pos = cl_num * 16;
        idct_block(__THPMCUBuffer[0], x_pos, 0);
        idct_block(__THPMCUBuffer[1], x_pos + 8, 0);
        idct_block(__THPMCUBuffer[2], x_pos, 8);
        idct_block(__THPMCUBuffer[3], x_pos + 8, 8);

        comp = &__THPInfo->components[1];
        Gbase = work[1];
        Gwid = x / 2;
        Gq = __THPInfo->quantTabs[comp->quantizationTableSelector];
        x_pos /= 2;
        idct_block(__THPMCUBuffer[4], x_pos, 0);
        comp = &__THPInfo->components[2];
        Gbase = work[2];
        Gq = __THPInfo->quantTabs[comp->quantizationTableSelector];
        idct_block(__THPMCUBuffer[5], x_pos, 0);

        restart_check(cap);
    }

    LCStoreData(__THPInfo->dLC[0], work[0], x * 16);
    LCStoreData(__THPInfo->dLC[1], work[1], x / 2 * 8);
    LCStoreData(__THPInfo->dLC[2], work[2], x / 2 * 8);
    __THPInfo->dLC[0] += x * 16;
    __THPInfo->dLC[1] += x / 2 * 8;
    __THPInfo->dLC[2] += x / 2 * 8;
}

void __THPDecompressYUV(void *tileY, void *tileU, void *tileV)
{
    u16 currentY, targetY;
    __THPInfo->dLC[0] = tileY;
    __THPInfo->dLC[1] = tileU;
    __THPInfo->dLC[2] = tileV;

    currentY = __THPInfo->decompressedY;
    targetY = __THPInfo->yPixelSize;
    if (__THPInfo->xPixelSize > LC_MAX_WIDTH)
        return;

    __THPPrepBitStream();

    if (__THPInfo->xPixelSize == 512 && targetY == 448) {
        while (currentY < targetY) {
            decompress_row(__THPLCWork512, 512, 33);
            currentY += 16;
        }
    } else if (__THPInfo->xPixelSize == 640 && targetY == 480) {
        while (currentY < targetY) {
            decompress_row(__THPLCWork640, 640, 33);
            currentY += 16;
        }
    } else {
        while (currentY < targetY) {
            decompress_row(__THPLCWork640, __THPInfo->xPixelSize, 32);
            currentY += 16;
        }
    }
}

extern void *port_alloc(unsigned long long size);

BOOL THPInit(void)
{
    if (!__THPLCWork640[0]) {
        /* one set of work rows serves both of the original's layouts */
        u8 *base = (u8 *)port_alloc(LC_MAX_WIDTH * 16 + LC_MAX_WIDTH / 2 * 8 * 2);
        __THPLCWork640[0] = __THPLCWork512[0] = base;
        __THPLCWork640[1] = __THPLCWork512[1] = base + LC_MAX_WIDTH * 16;
        __THPLCWork640[2] = __THPLCWork512[2] = base + LC_MAX_WIDTH * 16 + LC_MAX_WIDTH / 2 * 8;
    }
    __THPInitFlag = 1;
    return 1;
}
