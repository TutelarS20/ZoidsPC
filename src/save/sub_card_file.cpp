extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "sub_unit_internal.h"

s32 TEA_mcFileStatus(s32 slot, s32 fileNo)
{
    s32 err = 0;

    MemcardNowSlot = slot;
    OSReport("GetStatus \n");
    err = CARDGetStatus(slot, fileNo, &MemCardStatInfo);
    if (err < 0) {
        OSReport("failed. (%d)\n", err);
        return 0;
    }
    OSReport("\tGameName:%.4s Company:%.2s Fno:%d\n", MemCardStatInfo.gameName, MemCardStatInfo.company, fileNo);
    OSReport("\tSaveSize:%d Time:%d \n", MemCardStatInfo.length, MemCardStatInfo.time);
    OSReport("\tfileName[%.32s] MSG[ADR=%d] \n", MemCardStatInfo.fileName, MemCardStatInfo.commentAddr);
    CARDFreeBlocks(slot, &MemCardFreeSize, &MemCardFreeDir);
    OSReport("\tFreeSize:%d FreeDir:%d \n", MemCardFreeSize, MemCardFreeDir);
    return 1;
}
#undef lit_946
#define lit_946 "GetStatus \n"
#undef lit_947
#define lit_947 "failed. (%d)\n"
#undef lit_948
#define lit_948 "\tGameName:%.4s Company:%.2s Fno:%d\n"
#undef lit_949
#define lit_949 "\tSaveSize:%d Time:%d \n"
#undef lit_950
#define lit_950 "\tfileName[%.32s] MSG[ADR=%d] \n"
#undef lit_951
#define lit_951 "\tFreeSize:%d FreeDir:%d \n"
#pragma force_active on
static const char lit_972[35] = "\tCARDGetSectorSize() failed. (%d)\n";
static const char lit_973[17] = "File:%s Delete \n";
static const char lit_974[18] = "MemCard \x8d\xec\x90\xac 1st\t";
extern "C++" { namespace sub_card_detail {
extern const char lit_975[18] = "done. (%d:%d:%d)\n";
} }
static const char lit_976[21] = "TypeStart\n%sTypeEnd\n";
static const char lit_977[53] = "CARDWriteSize \x83" "f\x81[\x83^\x83T\x83" "C\x83Y%dByte \x83Z\x81[\x83u\x83T\x83" "C\x83Y%dByte\n";
static const char lit_978[23] = "\x83\x81\x83\x82\x83\x8a\x93]\x91\x97 %d Byte %x\n";
static const char lit_979[15] = "CARD CLOSE OK\n";
static const char lit_980[19] = "CARD \x83\x81\x83\x82\x83\x8a\x8aJ\x95\xfaOK\n";
#pragma force_active off
s32 TEA_mcFileWrite(s32 slot, void *buf, s32 len)
{
    s32 err = 0;
    s32 x0 = 0;
    s32 x1 = 0;
    s32 x2 = 0;
    u32 alen;
    s64 limit;

    alen = (len + MemCardSectorSize - 1) & ~(MemCardSectorSize - 1);
    limit = OSGetTime() / (OS_BUS_CLOCK / 4) + 60;
    MemcardNowSlot = slot;
    OSReport("CARDWrite %dByte SaveSize=%d \n", len, alen);
    x2 = x1 = x0 = CARDGetXferredBytes(slot);
    err = CARDWriteAsync(&MemCardFileInfo, buf, alen, 0, 0);
    TEA_mcResult(err);
    if (err < -1) {
        TEA_mcError(slot, err);
        OSReport("failedwrite_a. (%d)\n", err);
        return 0;
    }
    while ((err = CARDGetResultCode(slot)) == -1) {
        x1 = CARDGetXferredBytes(slot);
        if (x1 != x2) {
            OSReport("\tWriteByte(%8d)\n", x1 - x0);
            x2 = x1;
        }
        if (OSGetTime() / (OS_BUS_CLOCK / 4) > limit) {
            MemCardStatus[slot] = -128;
            return 0;
        }
        if (MemCardOn[slot] == 0) {
            return 0;
        }
    }
    if (err < -1) {
        OSReport("failedwrite_b. (%d)\n", err);
        return 0;
    }
    OSReport("done. (%d)\n", err);
    if (MemCardOn[slot] == 0) {
        return 0;
    }
    return 1;
}
#undef lit_998
#define lit_998 "CARDWrite %dByte SaveSize=%d \n"
#undef lit_999
#define lit_999 "failedwrite_a. (%d)\n"
#undef lit_1000
#define lit_1000 "\tWriteByte(%8d)\n"
#undef lit_1001
#define lit_1001 "failedwrite_b. (%d)\n"
#undef lit_1002
#define lit_1002 "done. (%d)\n"
#pragma force_active on
static const char lit_449[5] = ".ptl";
static const char lit_450[5] = ".txg";
static const char lit_451[5] = ".ref";
__declspec(section ".sdata2") extern const char lit_856[1] = "";
#pragma force_active off
s32 TEA_mcFileOpen(s32 slot, char *name)
{
    s32 err;
    s32 n = 0;
    s64 limit;

    limit = OSGetTime() / (OS_BUS_CLOCK / 4) + 60;
    MemcardNowSlot = slot;
    OSReport("MemCardOpen\t%s ", name);
    while (1) {
        err = CARDOpen(slot, name, &MemCardFileInfo);
        if (err == 0) {
            break;
        }
        n++;
        if (n >= 10) {
            OSReport("FileOpen failed. (%d)\n", err);
            if (err == -1) {
                continue;
            }
            if (err == -4) {
                return 0;
            }
            if (err == -10) {
                return 0;
            }
            return 0;
        }
    }
    OSReport("Done\n");
    TEA_mcFileStatus(slot, MemCardFileInfo.fileNo);
    if (MemCardOn[slot] == 0) {
        printf("MemCard SLOT \x96\xb3\x82\xb5" "2 %d On[%d]", slot, MemCardOn[slot]);
    }
    return 1;
}
#undef lit_1020
#define lit_1020 "MemCardOpen\t%s "
#undef lit_1021
#define lit_1021 "FileOpen failed. (%d)\n"
#undef lit_1022
#define lit_1022 "Done\n"
#undef lit_1023
#define lit_1023 "MemCard SLOT \x96\xb3\x82\xb5" "2 %d On[%d]"
#pragma force_active on
static const char lit_1037[14] = "MemCardClose\t";
#pragma force_active off
s32 TEA_mcFileDel(void)
{
    s32 retry = 0;
    s32 slot = MemcardNowSlot;
    s64 time = OSGetTime() / (OS_BUS_CLOCK / 4) + 60;
    s32 result;

    strcpy(menusaveloadfilename, MC_FILENAME_MSG);
    OSReport("MemCardDel\t%s ", menusaveloadfilename);
    for (;;) {
        result = CARDDelete(slot, menusaveloadfilename);
        if (result == 0) {
            break;
        }
        retry++;
        if (retry < 10) {
            continue;
        }
        OSReport("FileDel failed. (%d)\n", result);
        if (result == -1) {
            continue;
        }
        if (result == -10) {
            return 0;
        }
        return 0;
    }
    return 1;
}
#undef lit_1051
#define lit_1051 "MemCardDel\t%s "
#undef lit_1052
#define lit_1052 "FileDel failed. (%d)\n"
#pragma force_active on
static const char lit_1065[9] = "\xa5\xa5" "Busy\xa5\xa5";
static const char lit_1100[25] = "\t\x83\x81\x83\x82\x83\x8a\x81[SizeErr1:%d %x\n";
static const char lit_1101[25] = "\t\x83\x81\x83\x82\x83\x8a\x81[SizeErr2:%d %x\n";
static const char lit_1102[28] = "MemCardRead %dByte %dByte \n";
static const char lit_1103[21] = "\t\x83\x81\x83\x82\x83\x8a\x81[\x8am\x95\xdb:%d %x\n";
static const char lit_1104[19] = "Read:failed. (%d)\n";
static const char lit_1105[15] = "\tReadByte(%d)\n";
static const char lit_1106[15] = "failedB. (%d)\n";
static const char lit_1107[20] = "done. (%d) %d Byte\n";
static const char lit_1108[28] = "\t\x83\x81\x83\x82\x83\x8a\x81[ReadSizeErr:%d %x\n";
#pragma force_active off
void LoadIconC8(u8 *area, CARDStat *stat)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { LoadIconC8_vs3(area, stat); return; }
#endif
    const char *names[3] = {"/etc/zoidvs.tga", "/etc/ci.tpl", lit_856};
    u8 buf[0x640];
    u32 unused;
    s8 tmp[0x800];
    TObjLite *tobj = 0;
    void *p = 0;
    s16 i = 0;
    void **list;

    OSReport("Memcpy St\n");
    stat->commentAddr = 0;
    stat->iconAddr = 0x40;
    stat->bannerFormat = (stat->bannerFormat & ~3) | 0;
    stat->bannerFormat = (stat->bannerFormat & ~4) | 0;
    stat->iconFormat = (stat->iconFormat & ~3) | 1;
    stat->iconSpeed = (stat->iconSpeed & ~3) | 3;
    stat->iconSpeed = (stat->iconSpeed & ~0xC) | 0;
    memcpy(buf, "ZOIDS BATTLE LEGENDS                             ", 0x20);
    strcpy((char *)tmp, menusaveloadcommentname);
    memcpy(buf + 0x20, tmp, 0x20);
    for (i = 0; i < 0x800; i++) {
        tmp[i] = i;
    }
    memcpy(buf + 0x40, tmp, 0x400);
    for (i = 0; i < 0xff; i++) {
        tmp[i] = i;
    }
    memcpy(buf + 0x440, tmp, 0x200);
    tobj = searchTObj(menu_saveloadiconp->obj);
    if (tobj != 0) {
        list = tobj->tex;
        if (list != 0) {
            p = *list;
            if (p != 0) {
                memcpy(buf + 0x40, p, 0x400);
            } else {
                OSReport("ICON NO IMG\n");
            }
        }
        if (tobj->tlut == 0) {
            OSReport("CLUT ERR\n");
        } else {
            OSReport("CLUT OK\n");
        }
        p = *tobj->tlut;
        if (p != 0) {
            memcpy(buf + 0x440, p, 0x200);
        } else {
            OSReport("ICON NO CLUT\n");
        }
    }
    memcpy(area, buf, 0x640);
    OSReport("Status set\x8f\x80\x94\xf5 memcpy\n");
}
#undef lit_1112
#define lit_1112 "/etc/zoidvs.tga"
#undef lit_1113
#define lit_1113 "/etc/ci.tpl"
#undef lit_1139
#define lit_1139 "Memcpy St\n"
#undef lit_1140
#define lit_1140 "ZOIDS BATTLE LEGENDS                             "
#undef lit_1141
#define lit_1141 "ICON NO IMG\n"
#undef lit_1142
#define lit_1142 "CLUT ERR\n"
#undef lit_1143
#define lit_1143 "CLUT OK\n"
#undef lit_1144
#define lit_1144 "ICON NO CLUT\n"
#undef lit_1145
#define lit_1145 "Status set\x8f\x80\x94\xf5 memcpy\n"
#pragma force_active on
static const char lit_1176[44] = "MemFile SaveSt slot=%d fname=[%s] iveno=%d\n";
static const char lit_1223[75] = "Load1:End Stage=%d Mapno=%d Single=%d NowZoid=%d NowCust=%d \x90l\x95\xa8=%d \x8b\xe0=%d\n";
static const char lit_1224[17] = "\x83\x81\x83\x82\x83J:File\x96\xb3\x82\xb5\n";
static const char lit_1225[20] = "Zoid\x82\xcc\x83" "f\x81[\x83^\x82\xc5\x82\xc8\x82\xa2\n";
static const char lit_1226[34] = "Zoid\x82\xcc\x83" "f\x81[\x83^\x81" "F\x83`\x83" "F\x83" "b\x83N\x83T\x83\x80\x83G\x83\x89\x81[\n";
static const char lit_1301[37] = "Memcard MsgWaitPut:SLOT=%d MSGNO=%d\n";
static const char lit_1328[47] = "Memcard MsgWaitPutNotSlotChk:SLOT=%d MSGNO=%d\n";
static const char lit_1340[34] = "\x83\x81\x83\x82\x83JMSGOUT1 \x83X\x83\x8d\x83" "b\x83g\x96\xb3\x82\xb5 %d[%d]";
static const char lit_1352[34] = "\x83\x81\x83\x82\x83JMSGOUT2 \x83X\x83\x8d\x83" "b\x83g\x96\xb3\x82\xb5 %d[%d]";
#pragma force_active off
s32 TEA_mcFileMake(s32 slot, s32 arg2, void *src, s32 size)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return TEA_mcFileMake_vs3(slot, arg2, src, size);
#endif
    s32 s0 = 0;
    s32 s1 = 0;
    s32 s2 = 0;
    s32 d0 = 0;
    s64 limit;

    limit = OSGetTime() / (OS_BUS_CLOCK / 4) + 60;
    u8 *area = (u8 *)MemCardAdr;
    strcpy(menusaveloadcommentname, "Saved Data                                       ");
    strcpy(menusaveloadfilename, MC_FILENAME_MSG);
    MemcardNowSlot = slot;
    if (TEA_mcFileOpen(slot, menusaveloadfilename) == 0) {
        OSReport("MemCardFileMake\x96\xb3\x82\xb5 \x83t\x83@\x83" "C\x83\x8b\x83N\x83\x8a\x83G\x83" "C\x83g\x8aJ\x8en\n");
        if (TEA_mcFileCreat0(slot, menusaveloadfilename, 0x14000) == 0) {
            OSReport("MemCardFileMake\x96\xb3\x82\xb5 \x83t\x83@\x83" "C\x83\x8b\x83N\x83\x8a\x83G\x83" "C\x83g\x8e\xb8\x94s\n");
            return 0;
        }
        if (TEA_mcFileMakeSystemIcon(slot) == 0) {
            OSReport("MemCardFileICON\x8f\xee\x95\xf1\x90\xb6\x90\xac\x8e\xb8\x94s \n");
        } else {
            OSReport("MemCardFileICON\x8f\xee\x95\xf1\x90\xb6\x90\xac \x90\xac\x8c\xf7 \n");
        }
        if (TEA_mcFileOpen(slot, menusaveloadfilename) == 0) {
            OSReport("MemCardFileMake\x96\xb3\x82\xb5 \x83t\x83@\x83" "C\x83\x8b\x83N\x83\x8a\x83G\x83" "C\x83g\x8c\xe3\x81@\x8d\xc4\x83I\x81[\x83v\x83\x93\x8e\xb8\x94s\n");
        }
    }
    MemCardSectorSize = 0x2000;
    MemCardLength = 0x2000;
    memcpy(MemCardAdr, src, size);
    OSReport(lit_975, d0, MemCardFileInfo.chan, MemCardFileInfo.fileNo);
    if (TEA_mcFileWriteGather(slot, MemCardAdr, MemCardLength, arg2) == 0) {
        TEA_mcFileClose();
        puts("\x8f\x91\x82\xab\x83\x81\x83" "C\x83N\x83M\x83\x83\x83U\x8e\xb8\x94s");
        return 0;
    }
    TEA_mcFileClose();
    slot = slot;
    return 1;
}
#undef lit_1376
#define lit_1376 "Saved Data                                       "
#undef lit_1377
#define lit_1377 "MemCardFileMake\x96\xb3\x82\xb5 \x83t\x83@\x83" "C\x83\x8b\x83N\x83\x8a\x83G\x83" "C\x83g\x8aJ\x8en\n"
#undef lit_1378
#define lit_1378 "MemCardFileMake\x96\xb3\x82\xb5 \x83t\x83@\x83" "C\x83\x8b\x83N\x83\x8a\x83G\x83" "C\x83g\x8e\xb8\x94s\n"
#undef lit_1379
#define lit_1379 "MemCardFileICON\x8f\xee\x95\xf1\x90\xb6\x90\xac\x8e\xb8\x94s \n"
#undef lit_1380
#define lit_1380 "MemCardFileICON\x8f\xee\x95\xf1\x90\xb6\x90\xac \x90\xac\x8c\xf7 \n"
#undef lit_1381
#define lit_1381 "MemCardFileMake\x96\xb3\x82\xb5 \x83t\x83@\x83" "C\x83\x8b\x83N\x83\x8a\x83G\x83" "C\x83g\x8c\xe3\x81@\x8d\xc4\x83I\x81[\x83v\x83\x93\x8e\xb8\x94s\n"
#undef lit_1382
#define lit_1382 "\x8f\x91\x82\xab\x83\x81\x83" "C\x83N\x83M\x83\x83\x83U\x8e\xb8\x94s"
s32 TEA_mcFileMakeSystemIcon(s32 slot)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return TEA_mcFileMakeSystemIcon_vs3(slot);
#endif
    s32 s0 = 0;
    s32 s1 = 0;
    s32 s2 = 0;
    s32 s3 = 0;
    s32 size = 0;
    s64 limit;
    u8 packed[SAVE_REC_SIZE];

    limit = OSGetTime() / (OS_BUS_CLOCK / 4) + 60;
    u8 *area = (u8 *)MemCardAdr;
    MemCardSectorSize = 0x2000;
    strcpy(menusaveloadcommentname, "Saved Data                                       ");
    strcpy(menusaveloadfilename, MC_FILENAME_MSG);
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) {
        size = SAVE_REC_SIZE;
        memcpy(packed, &IveSaveFlag, SAVE_REC_SIZE);
    } else
#endif
    {
        size = SAVE_REC_SIZE_BL;
        save_rec_to_bl(packed, &IveSaveFlag);
    }
    memcpy(area, packed, size);
    MemcardNowSlot = slot;
    if (TEA_mcFileOpen(slot, menusaveloadfilename) == 0) {
        return 0;
    }
    MemCardLength = (size + 0x643 + MemCardSectorSize) & ~(MemCardSectorSize - 1);
    if (MemCardLength > 0x2000) {
        MemCardLength = 0x2000;
    }
    TEA_mcFileStatus(slot, MemCardFileInfo.fileNo);
    *(s32 *)(area + 0x640) = size;
    OSReport("CARDMakeIconSize \x83" "f\x81[\x83^\x83T\x83" "C\x83Y%dByte \x83Z\x81[\x83u\x83T\x83" "C\x83Y%dByte\n", size, MemCardLength);
    memcpy(MemCardAdr + 0x644, packed, size);
    LoadIconC8(MemCardAdr, &MemCardStatInfo);
    CARDSetStatus(slot, MemCardFileInfo.fileNo, &MemCardStatInfo);
    if (TEA_mcFileWrite(slot, MemCardAdr, MemCardLength) == 0) {
        OSReport("CARDMakeIconSize \x8e\xb8\x94s\n");
        TEA_mcFileClose();
        return 0;
    }
    OSReport("CARDMakeIconSize \x90\xac\x8c\xf7\n");
    TEA_mcFileClose();
    return 1;
}
#undef lit_1390
#define lit_1390 "CARDMakeIconSize \x83" "f\x81[\x83^\x83T\x83" "C\x83Y%dByte \x83Z\x81[\x83u\x83T\x83" "C\x83Y%dByte\n"
#undef lit_1391
#define lit_1391 "CARDMakeIconSize \x8e\xb8\x94s\n"
#undef lit_1392
#define lit_1392 "CARDMakeIconSize \x90\xac\x8c\xf7\n"
s32 TEA_mcFileWriteGather(s32 slot, void *buf, s32 len, s32 cnt)
{
    s32 err = 0;
    s32 x0 = 0;
    s32 x1 = 0;
    s32 x2 = 0;
    s32 alen;
    s64 limit;

    alen = (len + MemCardSectorSize - 1) & ~(MemCardSectorSize - 1);
    limit = OSGetTime() / (OS_BUS_CLOCK / 4) + 60;
    void *keep = buf;
    alen = 0x2000;
    if (alen > 0x2000) {
        alen = 0x2000;
    }
    if (len > 0x2000) {
        len = 0x2000;
    }
    MemcardNowSlot = slot;
    MemCardSectorSize = 0x2000;
    OSReport("CARDWriteG %dByte SaveSize=%d no=%d \n", len, alen, cnt);
    OSReport((char *)MemCardAdr);
    x2 = x1 = x0 = CARDGetXferredBytes(slot);
    CARDWrite(&MemCardFileInfo, MemCardAdr, alen, MemCardSectorSize * cnt);
    while ((err = CARDGetResultCode(slot)) == -1) {
        x1 = CARDGetXferredBytes(slot);
        if (x1 != x2) {
            OSReport("\tWriteByte(%8d)\n", x1 - x0);
            x2 = x1;
        }
        if (OSGetTime() / (OS_BUS_CLOCK / 4) > limit) {
            MemCardStatus[slot] = -128;
            return 0;
        }
    }
    if (err < 0) {
        OSReport(lit_947, err);
        return 0;
    }
    OSReport("done. (%d)\n", err);
    return 1;
}
#undef lit_1408
#define lit_1408 "CARDWriteG %dByte SaveSize=%d no=%d \n"
s32 TEA_mcFileReadGather(s32 slot, s32 cnt, void *dst)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return TEA_mcFileReadGather_vs3(slot, cnt, dst);
#endif
    s32 s0 = 0;
    s32 size = 0;
    s32 err;
    s32 x0 = 0;
    s32 x1 = 0;
    s32 x2 = 0;
    s64 limit;

    limit = OSGetTime() / (OS_BUS_CLOCK / 4) + 60;
    u8 *area = (u8 *)MemCardAdr;
    MemcardNowSlot = slot;
    MemCardSectorSize = 0x2000;
#ifdef ZOIDS_PORT64
    size = PORT_IS_VS3 ? SAVE_REC_SIZE : SAVE_REC_SIZE_BL;
#else
    size = SAVE_REC_SIZE_BL;
#endif
    ZeroMemory(MemCardAdr, 0x6000);
    OSReport("\t\x83\x81\x83\x82\x83\x8a\x81[\x83t\x83@\x83" "C\x83\x8b\x83\x8a\x81[\x83h\x83M\x83\x83\x83U\x8aJ\x8en \n");
    if (TEA_mcFileOpen(slot, menusaveloadfilename) == 0) {
        puts("\t\x83\x81\x83\x82\x83\x8a\x81[\x83t\x83@\x83" "C\x83\x8b\x83\x8a\x81[\x83h\x83M\x83\x83\x83U\x8e\xb8\x94s");
        return 0;
    }
    OSReport("\t\x83\x81\x83\x82\x83\x8a\x81[\x8am\x95\xdbRG:%d %x no=%d \n", size, size, cnt);
    x2 = x1 = x0 = CARDGetXferredBytes(slot);
    ZeroMemory(MemCardAdr, 0x6000);
    CARDRead(&MemCardFileInfo, MemCardAdr, 0x2000, cnt * 0x2000);
    while ((err = CARDGetResultCode(slot)) == -1) {
        x1 = CARDGetXferredBytes(slot);
        if (x1 != x2) {
            OSReport("\tReadByteRG(%d)\n", x1 - x0);
            x2 = x1;
        }
        if (OSGetTime() / (OS_BUS_CLOCK / 4) > limit) {
            MemCardStatus[slot] = -128;
            TEA_mcFileClose();
            return 0;
        }
    }
    if (err < -1) {
        OSReport(lit_1106, err);
        TEA_mcFileClose();
        return 0;
    }
    OSReport("done.RG (%d) %d Byte size=%d\n", err, x1 - x0, size);
    if (size > 0x2000 || size < 0) {
        OSReport(lit_1108, size, size);
        size = 0x2000;
    }
    MemCpy(MemCardAdr, dst, size);
    TEA_mcFileClose();
    (void)err;
    (void)x0;
    return 1;
}
#undef lit_1425
#define lit_1425 "\t\x83\x81\x83\x82\x83\x8a\x81[\x83t\x83@\x83" "C\x83\x8b\x83\x8a\x81[\x83h\x83M\x83\x83\x83U\x8aJ\x8en \n"
#undef lit_1426
#define lit_1426 "\t\x83\x81\x83\x82\x83\x8a\x81[\x83t\x83@\x83" "C\x83\x8b\x83\x8a\x81[\x83h\x83M\x83\x83\x83U\x8e\xb8\x94s"
#undef lit_1427
#define lit_1427 "\t\x83\x81\x83\x82\x83\x8a\x81[\x8am\x95\xdbRG:%d %x no=%d \n"
#undef lit_1428
#define lit_1428 "\tReadByteRG(%d)\n"
#undef lit_1429
#define lit_1429 "done.RG (%d) %d Byte size=%d\n"

s32 TEA_mcSaveFile0(s32 slot, s32 fno, s32 idx)
{
#ifdef PORT_GAME_API
    if (port_save_should_skip()) return 1;
#endif
    u8 bufB[SAVE_REC_SIZE];
    GameSaveRecord recA;
    s16 z;
    OSCalendarTime cal;
    s16 size;
    s16 n;
    s16 i;
    s32 sum;
    s8 mday;
    s8 mon;
    s16 year;

    OSGetTime() / (__OSBusClock / 4) + 30;
    MemcardNowSlot = slot;
    MemCardFileFnNo = fno;
    n = 0;
    z = 0;
    strcpy(menusaveloadfilename, MC_FILENAME_MSG);
    if (idx <= -1) {
        memcpy(&recA, &IveSaveFlag, SAVE_REC_SIZE);
    } else {
        memcpy(&recA, &IveSave[idx], SAVE_REC_SIZE);
    }
    strcpy(recA.sig, "Tears");
    OSTicksToCalendarTime(OSGetTime(), &cal);
    year = cal.year;
    (void)year;
    recA.save_year = cal.year;
    mon = cal.mon;
    (void)mon;
    recA.save_month = cal.mon;
    mday = cal.mday;
    (void)mday;
    recA.save_day = cal.mday;
    recA.field_1C96[0] = cal.hour;
    recA.field_1C96[1] = cal.min;
    recA.field_1C96[2] = cal.sec;
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) {
        size = SAVE_REC_SIZE;
        memcpy(bufB, &recA, SAVE_REC_SIZE);
    } else
#endif
    {
        size = SAVE_REC_SIZE_BL;
        save_rec_to_bl(bufB, &recA);
    }
    sum = 0;
    for (i = 0; i < size - 10; i++) {
        sum += bufB[i];
    }
    bufB[size - 6] = (u8)sum;
    OSGetTime() / (__OSBusClock / 4);
    while (1) {
        menu_SlotOn[slot] = TEA_mcChkSlot(slot);
        if (menu_SlotOn[slot] == 1) {
            if (TEA_mcChkSector(slot) == 0) {
                puts("\x83\x81\x83\x82\x83J\x8d\xec\x90\xac \x83Z\x83N\x83^ERR");
                return 0;
            }
            if (TEA_mcMount(slot) != 0) {
            if (TEA_mcFileExist(slot, menusaveloadfilename) == 1) {
                OSReport("\n\n\nLoad\x8b\x8c:Start Stage=%d Mapno=%d Single=%d NowZoid=%d NowCust=%d\n \x90l\x95\xa8=%d \x8b\xe0=%d partsnum=%d posh=%d %s \x95\xaa\x8a\x84%d SaveSize=%d\n", recA.stage, recA.map_no, recA.single_team, recA.field_15F4, recA.zoid_slot, recA.field_1600, recA.money, recA.shop_count, recA.mount_9, recA.sig, recA.cfg_vsmode, size);
                if (TEA_mcFileMake(slot, fno, bufB, size) == 1) {
                    OSReport("MemSaveFile0\x90\xac\x8c\xf7" "A EndSUM:%d %s \x83T\x83" "C\x83Y=%d\n", bufB[size - 6], recA.sig, size);
                    puts(recA.sig);
                    return 1;
                }
                puts("\x83\x81\x83\x82\x83J\x83\x81\x83" "C\x83N\x8e\xb8\x94sB");
                TEA_mcUnMount(slot);
                return 0;
            } else {
                if (TEA_mcFileMake(slot, fno, bufB, size) == 1) {
                    strcpy(menusaveloadfilename, MC_FILENAME_MSG);
                    TEA_mcUnMount(slot);
                    OSReport("MemSaveFile0\x90\xac\x8c\xf7" "B EndSUM:%d %s \x83T\x83" "C\x83Y=%d\n", bufB[size - 6], recA.sig, size);
                    puts(recA.sig);
                    return 1;
                }
                puts("\x83\x81\x83\x82\x83J\x83\x81\x83" "C\x83N\x8e\xb8\x94sC");
                TEA_mcUnMount(slot);
                return 0;
            }
            } else {
                puts("\x83\x81\x83\x82\x83J\x83\x81\x83" "C\x83N\x8e\xb8\x94sD");
                TEA_mcUnMount(slot);
                return 0;
            }
        }
        n++;
        if (n <= 10) {
            continue;
        }
        puts("\x83\x81\x83\x82\x83J\x83\x81\x83" "C\x83N SLOT NON");
        return 0;
    }
}
#undef lit_1177
#define lit_1177 "Tears"
#undef lit_1462
#define lit_1462 "\x83\x81\x83\x82\x83J\x8d\xec\x90\xac \x83Z\x83N\x83^ERR"
#undef lit_1463
#define lit_1463 "\n\n\nLoad\x8b\x8c:Start Stage=%d Mapno=%d Single=%d NowZoid=%d NowCust=%d\n \x90l\x95\xa8=%d \x8b\xe0=%d partsnum=%d posh=%d %s \x95\xaa\x8a\x84%d SaveSize=%d\n"
#undef lit_1464
#define lit_1464 "MemSaveFile0\x90\xac\x8c\xf7" "A EndSUM:%d %s \x83T\x83" "C\x83Y=%d\n"
#undef lit_1465
#define lit_1465 "\x83\x81\x83\x82\x83J\x83\x81\x83" "C\x83N\x8e\xb8\x94sB"
#undef lit_1466
#define lit_1466 "MemSaveFile0\x90\xac\x8c\xf7" "B EndSUM:%d %s \x83T\x83" "C\x83Y=%d\n"
#undef lit_1467
#define lit_1467 "\x83\x81\x83\x82\x83J\x83\x81\x83" "C\x83N\x8e\xb8\x94sC"
#undef lit_1468
#define lit_1468 "\x83\x81\x83\x82\x83J\x83\x81\x83" "C\x83N\x8e\xb8\x94sD"
#undef lit_1469
#define lit_1469 "\x83\x81\x83\x82\x83J\x83\x81\x83" "C\x83N SLOT NON"
s32 TEA_mcLoadFile0(s32 slot, s32 sector, s32 record)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return TEA_mcLoadFile0_vs3(slot, sector, record);
#endif
    u8 copy[SAVE_REC_SIZE];
    GameSaveRecord data;
    u8 packed[SAVE_REC_SIZE];
    s32 sum;
    s16 size;
    s64 limit = OSGetTime() / (__OSBusClock / 4) + 60;
    s16 status = 0;
    s16 cardSize = 4;
    s16 retry = 0;
    s16 i;
    u8 checksum;
    s32 ok;

#ifdef ZOIDS_PORT64
    size = PORT_IS_VS3 ? SAVE_REC_SIZE : SAVE_REC_SIZE_BL;
#else
    size = SAVE_REC_SIZE_BL;
#endif

    strcpy(menusaveloadfilename, MC_FILENAME_MSG);
    MemcardNowSlot = slot;
    MemCardFileFnNo = sector;
    while (1) {
        menu_SlotOn[slot] = TEA_mcChkSlot(slot);
        if (menu_SlotOn[slot] == 1) {
            if (TEA_mcChkSector(slot) == 0) {
                puts("\x83\x81\x83\x82\x83JRead0 \x83Z\x83N\x83^ERR");
                return 0;
            }
            if (TEA_mcMount(slot) != 0) {
                if (TEA_mcFileExist(slot, menusaveloadfilename) == 1) {
                    if (TEA_mcFileReadGather(slot, sector, packed) == 1) {
                        ok = 1;
                    } else {
#ifdef ZOIDS_PORT64
                        if (PORT_IS_VS3)
                            memcpy(&data, packed, SAVE_REC_SIZE);
                        else
                            save_rec_from_bl(&data, packed);
#else
                        save_rec_from_bl(&data, packed);
#endif
                        OSReport("\n\nLoadGather:End1 Stage=%d Mapno=%d Single=%d NowZoid=%d NowCust=%d\n \x90l\x95\xa8=%d \x8b\xe0=%d partsnum=%d posh=%d %s \x95\xaa\x8a\x84%d\n", data.stage, data.map_no, data.single_team,
                                 data.field_15F4, data.zoid_slot, data.field_1600, data.money,
                                 data.shop_count, data.mount_9, data.sig, data.cfg_vsmode);
                        TEA_mcUnMount(slot);
                        return 0;
                    }
#ifdef ZOIDS_PORT64
                    if (PORT_IS_VS3)
                        memcpy(&data, packed, SAVE_REC_SIZE);
                    else
                        save_rec_from_bl(&data, packed);
#else
                    save_rec_from_bl(&data, packed);
#endif
                    OSReport("\n\nLoadGather:End2 \x83o\x83g\x83N\x83\x8a\x83" "A=%d Stage=%d Mapno=%d Single=%d NowZoid=%d NowCust=%d\n \x90l\x95\xa8=%d \x8b\xe0=%d partsnum=%d posh=%d %s \x95\xaa\x8a\x84%d\n", data.system_flags[0], data.stage, data.map_no, data.single_team,
                             data.field_15F4, data.zoid_slot, data.field_1600, data.money,
                             data.shop_count, data.mount_9, data.sig, data.cfg_vsmode);
                    break;
                } else {
                    printf("\x83\x81\x83\x82\x83J\x83t\x83@\x83" "C\x83\x8b\x96\xb3\x82\xb5:%d[%s] no=%d \n", slot, menusaveloadfilename, sector);
                    TEA_mcUnMount(slot);
                    return 0;
                }
            } else {
                TEA_mcUnMount(slot);
                return 0;
            }
        } else if (OSGetTime() / (__OSBusClock / 4) > limit) {
            MemCardStatus[slot] = -128;
            return 0;
        }
        retry++;
        if (retry <= 10)
            continue;
        TEA_mcUnMount(slot);
        return 0;
    }
    TEA_mcUnMount(slot);
    if (record != -1 && data.has_data == 0)
        ok = 0;
    memcpy(copy, lit_1177, 5);
    for (i = 0; i < 5; i++) {
        if (data.sig[i] != copy[i]) {
            OSReport("Zoid\x82\xcc\x83" "f\x81[\x83^\x82\xc5\x82\xc8\x82\xa2" "A\n");
            memcpy(copy, data.sig, 5);
            copy[5] = 0;
            OSReport("Tears[");
            OSReport((char *)copy);
            OSReport("]\n");
            puts(data.sig);
            ok = 0;
            break;
        }
    }
    memcpy(copy, packed, size);
    sum = 0;
    for (i = 0; i < size - 10; i++)
        sum += copy[i];
    checksum = sum;
    (void)checksum;
    if (packed[size - 6] != checksum) {
        OSReport("Zoid\x82\xcc\x83" "f\x81[\x83^\x81" "F\x83`\x83" "F\x83" "b\x83N\x83T\x83\x80\x83G\x83\x89\x81[ SUM=%d \n", packed[size - 6]);
        return 0;
    }
    OSReport("Zoid\x82\xcc\x83" "f\x81[\x83^\x81" "F\x83`\x83" "F\x83" "b\x83N\x83T\x83\x80OK SUM=%d \n", packed[size - 6]);
    if (ok == 0) {
        ZoidFileBroken = 1;
        return 0;
    }
    if (record != -1)
        memcpy(&IveSave[record], &data, SAVE_REC_SIZE);
    else
        memcpy(&IveSaveFlag, &data, SAVE_REC_SIZE);
    return 1;
}
#undef lit_1517
#define lit_1517 "\x83\x81\x83\x82\x83JRead0 \x83Z\x83N\x83^ERR"
#undef lit_1518
#define lit_1518 "\n\nLoadGather:End1 Stage=%d Mapno=%d Single=%d NowZoid=%d NowCust=%d\n \x90l\x95\xa8=%d \x8b\xe0=%d partsnum=%d posh=%d %s \x95\xaa\x8a\x84%d\n"
#undef lit_1519
#define lit_1519 "\n\nLoadGather:End2 \x83o\x83g\x83N\x83\x8a\x83" "A=%d Stage=%d Mapno=%d Single=%d NowZoid=%d NowCust=%d\n \x90l\x95\xa8=%d \x8b\xe0=%d partsnum=%d posh=%d %s \x95\xaa\x8a\x84%d\n"
#undef lit_1520
#define lit_1520 "\x83\x81\x83\x82\x83J\x83t\x83@\x83" "C\x83\x8b\x96\xb3\x82\xb5:%d[%s] no=%d \n"
#undef lit_1521
#define lit_1521 "Zoid\x82\xcc\x83" "f\x81[\x83^\x82\xc5\x82\xc8\x82\xa2" "A\n"
#undef lit_1522
#define lit_1522 "Tears["
#undef lit_1523
#define lit_1523 "]\n"
#undef lit_1524
#define lit_1524 "Zoid\x82\xcc\x83" "f\x81[\x83^\x81" "F\x83`\x83" "F\x83" "b\x83N\x83T\x83\x80\x83G\x83\x89\x81[ SUM=%d \n"
#undef lit_1525
#define lit_1525 "Zoid\x82\xcc\x83" "f\x81[\x83^\x81" "F\x83`\x83" "F\x83" "b\x83N\x83T\x83\x80OK SUM=%d \n"
s32 TEA_mcFileCreat0(s32 slot, char *name, s32 size)
{
    s32 s0 = 0;
    s32 s1 = 0;
    s32 s2 = 0;
    s32 err = 0;
    s64 limit;

    limit = OSGetTime() / (OS_BUS_CLOCK / 4) + 60;
    u8 *area = (u8 *)MemCardAdr;
    MemcardNowSlot = slot;
    err = CARDGetSectorSize(slot, &MemCardSectorSize);
    if (err < -1) {
        OSReport(lit_972, err);
        return 0;
    }
    MemCardLength = (size + 0x643 + MemCardSectorSize) & ~(MemCardSectorSize - 1);
    if (MemCardLength > 0x14000) {
        MemCardLength = 0x14000;
    }
    CARDDelete(slot, name);
    OSReport("FileCreat0 File1:%s Delete \n", name);
    err = CARDCreateAsync(slot, name, MemCardLength, &MemCardFileInfo, 0);
    if (err < -1) {
        TEA_mcError(slot, err);
        OSReport("FileCreat0 failed. (%d)\n", err);
        return 0;
    }
    while (CARDGetResultCode(slot) == -1) {
        if (OSGetTime() / (OS_BUS_CLOCK / 4) > limit) {
            MemCardStatus[slot] = -128;
            OSReport("\x83t\x83@\x83" "C\x83\x8b\x8d\xec\x90\xac" "0\x8e\xb8\x94s TimeOver\n");
            CARDClose(&MemCardFileInfo);
            return 0;
        }
    }
    if (err < -1) {
        MemCardStatus[slot] = err;
    }
    if (err == -5) {
        OSReport("\x83t\x83@\x83" "C\x83\x8b\x8d\xec\x90\xac" "0\x8e\xb8\x94sIOERR\n");
        CARDClose(&MemCardFileInfo);
        return 0;
    }
    OSReport("FileCreat0 done. (%d:%d:%d)\n", err, MemCardFileInfo.chan, MemCardFileInfo.fileNo);
    TEA_mcFileStatus(slot, MemCardFileInfo.fileNo);
    ZeroMemory(MemCardSaveArea0, 0x14000);
    CARDWriteAsync(&MemCardFileInfo, MemCardSaveArea0, 0x14000, 0, 0);
    while ((err = CARDGetResultCode(slot)) == -1) {
    }
    if (err < -1) {
        puts("FileCreat0 writeErr");
        CARDClose(&MemCardFileInfo);
        return 0;
    }
    CARDClose(&MemCardFileInfo);
    OSReport(lit_979);
    return 1;
}
#undef lit_1549
#define lit_1549 "FileCreat0 File1:%s Delete \n"
#undef lit_1550
#define lit_1550 "FileCreat0 failed. (%d)\n"
#undef lit_1551
#define lit_1551 "\x83t\x83@\x83" "C\x83\x8b\x8d\xec\x90\xac" "0\x8e\xb8\x94s TimeOver\n"
#undef lit_1552
#define lit_1552 "\x83t\x83@\x83" "C\x83\x8b\x8d\xec\x90\xac" "0\x8e\xb8\x94sIOERR\n"
#undef lit_1553
#define lit_1553 "FileCreat0 done. (%d:%d:%d)\n"
#undef lit_1554
#define lit_1554 "FileCreat0 writeErr"
s32 TEA_mcFileOldFileChk(s32 slot, s32 fileNo)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) return TEA_mcFileOldFileChk_vs3(slot, fileNo);
#endif
    char *game = "GZOJ";
    char *comp = "DA";
    char *name = "ZOIDSVS.TEA";
    s16 i = 0;
    s32 ok = 0;
    s64 limit;

    limit = OSGetTime() / (OS_BUS_CLOCK / 4) + 60;
    if (TEA_mcChkSlotNoChk(slot) == 0) {
        return 0;
    }
    if (TEA_mcMountNoChk(slot) == 0) {
        return 0;
    }
    ok = 1;
    if (TEA_mcFileStatus(slot, fileNo) == 0) {
        ok = 0;
    }
    TEA_mcUnMount(slot);
    if (ok == 0) {
        return 0;
    }
    for (i = 0; i < 4; i++) {
        if (MemCardStatInfo.gameName[i] != game[i]) {
            ok = 0;
        }
    }
    for (i = 0; i < 2; i++) {
        if (MemCardStatInfo.company[i] != comp[i]) {
            ok = 0;
        }
    }
    for (i = 0; i < 11; i++) {
        if (MemCardStatInfo.fileName[i] != name[i]) {
            ok = 0;
        }
    }
    if (MemCardStatInfo.length != 0x14000) {
        ok = 0;
    }
    if (ok == 1) {
        OSReport("\x8b\x8c\x83t\x83@\x83" "C\x83\x8b\x8am\x94" "F-GameName:%.4s company:%.2s Fno:%d\n", MemCardStatInfo.gameName, MemCardStatInfo.company, fileNo);
        OSReport("\x8b\x8c\x83t\x83@\x83" "C\x83\x8b\x8am\x94" "F-fileName[%.32s] MSG[ADR=%d] \n", MemCardStatInfo.fileName, MemCardStatInfo.commentAddr);
        OSReport("\x8b\x8c\x83t\x83@\x83" "C\x83\x8b OK SaveSize:%d Time:%d \n", MemCardStatInfo.length, MemCardStatInfo.time);
    }
    return ok;
}
#undef lit_1589
#define lit_1589 "GZOJ"
#undef lit_1590
#define lit_1590 "DA"
#undef lit_1591
#define lit_1591 "ZOIDSVS.TEA"
#undef lit_1592
#define lit_1592 "\x8b\x8c\x83t\x83@\x83" "C\x83\x8b\x8am\x94" "F-GameName:%.4s company:%.2s Fno:%d\n"
#undef lit_1593
#define lit_1593 "\x8b\x8c\x83t\x83@\x83" "C\x83\x8b\x8am\x94" "F-fileName[%.32s] MSG[ADR=%d] \n"
#undef lit_1594
#define lit_1594 "\x8b\x8c\x83t\x83@\x83" "C\x83\x8b OK SaveSize:%d Time:%d \n"
#pragma force_active on
static const char lit_1603[26] = "\x8b\x8c\x83]\x83" "C\x83h\x83t\x83@\x83" "C\x83\x8b\x91\xb6\x8d\xdd\x82\xb9\x82\xb8\n";
#pragma force_active off
#pragma readonly_strings off
}
