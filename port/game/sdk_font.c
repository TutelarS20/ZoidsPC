/* OS ROM font (the GameCube IPL font): src/sdk/os/font.c, ANSI only, with the IPL ROM read
   replaced by the embedded font of port/game/ipl_font_ansi.c (Dolphin's free replacement of
   the IPL font). The ROM image is big-endian: the Yay0 stream is read as such and the decoded
   header is swapped to host order; the width table and the 2-bit glyph sheet are bytes. */
#include "types.h"
#include "os_font.h"

extern const unsigned char port_ipl_font_ansi[];
extern const unsigned long port_ipl_font_ansi_size;

#define GX_TF_I4 0
#define GX_TF_IA4 2

static OSFontHeader *FontData;
static u8 *SheetImage;
static u8 *WidthTable;
static int CharsInSheet;

static u32 be32(const u8 *p) { return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3]; }
static u16 be16(const u8 *p) { return (u16)(p[0] << 8 | p[1]); }

static int GetFontCode(u16 code)
{
    if (code > 0x20 && code <= 0xFF)
        return code - 0x20;
    return 0;
}

/* Yay0 */
static void Decode(const u8 *s, u8 *d)
{
    int i, j, k, p, q, r7, r25, cnt, os;
    u32 flag, code = 0;

    os = (int)be32(s + 0x4);
    r7 = (int)be32(s + 0x8);
    r25 = (int)be32(s + 0xC);
    q = 0;
    flag = 0;
    p = 16;
    do {
        if (flag == 0) {
            code = be32(s + p);
            p += 4;
            flag = 32;
        }
        if (code & 0x80000000) {
            d[q++] = s[r25++];
        } else {
            j = s[r7] << 8 | s[r7 + 1];
            r7 += 2;
            k = q - (j & 0x0FFF);
            cnt = j >> 12;
            if (cnt == 0)
                cnt = s[r25++] + 0x12;
            else
                cnt += 2;
            for (i = 0; i < cnt; i++, q++, k++)
                d[q] = d[k - 1];
        }
        code <<= 1;
        flag--;
    } while (q < os);
}

static void swap_header(OSFontHeader *f)
{
    u8 *b = (u8 *)f;
    u16 *h = (u16 *)f;
    for (int i = 0; i < 10; i++) /* fontType .. cellHeight */
        h[i] = be16(b + i * 2);
    f->sheetSize = be32(b + 20);
    for (int i = 0; i < 6; i++) /* sheetFormat .. widthTable */
        h[12 + i] = be16(b + 24 + i * 2);
    f->sheetImage = be32(b + 36);
    f->sheetFullSize = be32(b + 40);
}

u16 OSGetFontEncode(void) { return OS_FONT_ENCODE_ANSI; }

static void ReadROM(void *buf, int length, int offset)
{
    (void)offset; /* 0x1FCF00: where the IPL ROM keeps the ANSI font */
    u32 n = (u32)length < port_ipl_font_ansi_size ? (u32)length : (u32)port_ipl_font_ansi_size;
    for (u32 i = 0; i < n; i++)
        ((u8 *)buf)[i] = port_ipl_font_ansi[i];
}

static u32 ReadFont(void *img)
{
    u8 *buf = (u8 *)img;
    ReadROM(img, OS_FONT_ROM_SIZE_ANSI, 0x1FCF00);
    if (buf[0] == 'Y' && buf[1] == 'a' && buf[2] == 'y')
        return be32(buf + 4);
    return 0;
}

u32 OSLoadFont(OSFontHeader *fontData, void *temp)
{
    u32 size;

    SheetImage = 0;
    size = ReadFont(temp);
    if (size) {
        Decode((u8 *)temp, (u8 *)fontData);
        swap_header(fontData);
        FontData = fontData;
        WidthTable = (u8 *)FontData + FontData->widthTable;
        CharsInSheet = FontData->sheetColumn * FontData->sheetRow;
    }
    return size;
}

static void ExpandFontSheet(u8 *src, u8 *dst)
{
    int i;
    u8 *colorIndex = &FontData->c0;

    if (FontData->sheetFormat == GX_TF_I4) {
        for (i = (s32)(FontData->sheetFullSize) / 2 - 1; i >= 0; i--) {
            dst[i * 2 + 0] = (colorIndex[src[i] >> 6 & 3] & 0xF0) | (colorIndex[src[i] >> 4 & 3] & 0x0F);
            dst[i * 2 + 1] = (colorIndex[src[i] >> 2 & 3] & 0xF0) | (colorIndex[src[i] >> 0 & 3] & 0x0F);
        }
    } else if (FontData->sheetFormat == GX_TF_IA4) {
        for (i = (s32)(FontData->sheetFullSize) / 4 - 1; i >= 0; i--) {
            dst[i * 4 + 0] = colorIndex[src[i] >> 6 & 3];
            dst[i * 4 + 1] = colorIndex[src[i] >> 4 & 3];
            dst[i * 4 + 2] = colorIndex[src[i] >> 2 & 3];
            dst[i * 4 + 3] = colorIndex[src[i] >> 0 & 3];
        }
    }
}

s32 OSInitFont(OSFontHeader *fontData)
{
    u32 size;
    void *temp = (void *)((uptr)((u8 *)fontData + 0x1D120) & ~(uptr)31);

    size = OSLoadFont(fontData, temp);
    if (size == 0)
        return 0;
    SheetImage = (u8 *)FontData + FontData->sheetImage;
    SheetImage = (u8 *)(((uptr)SheetImage + 0x1F) & ~(uptr)0x1F);
    ExpandFontSheet((u8 *)FontData + FontData->sheetImage, SheetImage);
    return 1;
}

char *OSGetFontTexture(char *string, void **image, s32 *x, s32 *y, s32 *width)
{
    u16 code;
    int fontCode, sheet, numChars, row, column;

    code = *(u8 *)string;
    if (code == 0) {
        *image = 0;
        return string;
    }
    string++;
    fontCode = GetFontCode(code);
    sheet = fontCode / CharsInSheet;
    *image = (void *)(SheetImage + (FontData->sheetSize * sheet));
    numChars = fontCode - (sheet * CharsInSheet);
    row = numChars / FontData->sheetColumn;
    column = numChars - (row * FontData->sheetColumn);
    *x = column * FontData->cellWidth;
    *y = row * FontData->cellHeight;
    if (width)
        *width = WidthTable[fontCode];
    return string;
}
