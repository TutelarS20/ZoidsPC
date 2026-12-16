extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "sub_unit_internal.h"
#include "../../port/src/mod/mod_api.h"

#ifdef ZOIDS_PORT64
void LoadIconC8_vs3(u8 *area, CARDStat *stat)
{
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
    memcpy(buf, "ZOIDS VS.\x87\x56                           ", 0x20);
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
#endif
#ifdef ZOIDS_PORT64
s32 TEA_mcFileMake_vs3(s32 slot, s32 arg2, void *src, s32 size)
{
    s32 s0 = 0;
    s32 s1 = 0;
    s32 s2 = 0;
    s32 d0 = 0;
    s64 limit;

    limit = OSGetTime() / (OS_BUS_CLOCK / 4) + 60;
    u8 *area = (u8 *)MemCardAdr;
    strcpy(menusaveloadcommentname, "\x83\x56\x83\x58\x83\x65\x83\x80\x83\x66\x81\x5b\x83\x5e                                   ");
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
    memcpy(MemCardAdr, src, SAVE_REC_SIZE);
    port_campaign_variant_pack(MemCardAdr, arg2);
    (void)size;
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
#endif
#ifdef ZOIDS_PORT64
s32 TEA_mcFileMakeSystemIcon_vs3(s32 slot)
{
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
    strcpy(menusaveloadcommentname, "\x83\x56\x83\x58\x83\x65\x83\x80\x83\x66\x81\x5b\x83\x5e                                   ");
    strcpy(menusaveloadfilename, MC_FILENAME_MSG);
    size = SAVE_REC_SIZE;
    memcpy(packed, &IveSaveFlag, SAVE_REC_SIZE);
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
#endif
#ifdef ZOIDS_PORT64
s32 TEA_mcFileReadGather_vs3(s32 slot, s32 cnt, void *dst)
{
    s64 limit = OSGetTime() / (OS_BUS_CLOCK / 4) + 60;
    s32 err, start, previous, transferred;
    MemCardSectorSize = 0x2000;
    MemcardNowSlot = slot;
    ZeroMemory(MemCardAdr, 0x6000);
    if (TEA_mcFileOpen(slot, menusaveloadfilename) == 0)
        return 0;
    start = previous = transferred = CARDGetXferredBytes(slot);
    ZeroMemory(MemCardAdr, 0x6000);
    CARDRead(&MemCardFileInfo, MemCardAdr, 0x2000, cnt * 0x2000);
    while ((err = CARDGetResultCode(slot)) == -1) {
        transferred = CARDGetXferredBytes(slot);
        if (transferred != previous) {
            OSReport("\tReadByteRG(%d)\n", transferred - start);
            previous = transferred;
        }
        if (OSGetTime() / (OS_BUS_CLOCK / 4) > limit) {
            MemCardStatus[slot] = -128;
            TEA_mcFileClose();
            return 0;
        }
    }
    if (err < -1) {
        TEA_mcFileClose();
        return 0;
    }
    MemCpy(MemCardAdr, dst, SAVE_REC_SIZE);
    TEA_mcFileClose();
    return 1;
}
#endif
#ifdef ZOIDS_PORT64
s32 TEA_mcLoadFile0_vs3(s32 slot, s32 sector, s32 record)
{
    GameSaveRecord data;
    u8 *bytes = (u8 *)&data;
    s32 retry = 0;
    s32 valid = 1;
    u8 sum = 0;
    s64 limit = OSGetTime() / (__OSBusClock / 4) + 60;
    strcpy(menusaveloadfilename, MC_FILENAME_MSG);
    MemcardNowSlot = slot;
    MemCardFileFnNo = sector;
    while ((menu_SlotOn[slot] = TEA_mcChkSlot(slot)) != 1) {
        if (OSGetTime() / (__OSBusClock / 4) > limit) {
            MemCardStatus[slot] = -128;
            return 0;
        }
        if (++retry > 10) {
            TEA_mcUnMount(slot);
            return 0;
        }
    }
    if (TEA_mcChkSector(slot) == 0)
        return 0;
    if (TEA_mcMount(slot) == 0) {
        TEA_mcUnMount(slot);
        return 0;
    }
    if (TEA_mcFileExist(slot, menusaveloadfilename) != 1 ||
        TEA_mcFileReadGather(slot, sector, &data) != 1) {
        TEA_mcUnMount(slot);
        return 0;
    }
    TEA_mcUnMount(slot);
    if (record != -1 && data.has_data == 0)
        valid = 0;
    for (s32 i = 0; i < 5; ++i)
        if (data.sig[i] != "Tears"[i])
            valid = 0;
    for (s32 i = 0; i < SAVE_REC_SIZE - 10; ++i)
        sum += bytes[i];
    if (bytes[SAVE_REC_SIZE - 6] != sum)
        return 0;
    if (!valid) {
        ZoidFileBroken = 1;
        return 0;
    }
    if (record == 2) port_campaign_variant_restore(&data, MemCardAdr, sector);
    if (record == -1)
        memcpy(&IveSaveFlag, &data, SAVE_REC_SIZE);
    else
        memcpy(&IveSave[record], &data, SAVE_REC_SIZE);
    return 1;
}
#endif
#ifdef ZOIDS_PORT64
s32 TEA_mcFileOldFileChk_vs3(s32 slot, s32 fileNo)
{
    char *game = "GZSJ";
    char *comp = "DA";
    char *name = "ZOIDSVS2.TEA";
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
#endif
#pragma readonly_strings off
}
