extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "sub_unit_internal.h"

#pragma force_active on
static const char lit_452[54] = "unmatch versions between system(%d) and ptcl-file(%d)";
static const char lit_469[13] = "ZOIDSVS2.TEA";
static const char lit_471[38] = "\x83\x81\x83\x82\x83\x8a\x83J\x81[\x83h:\x83G\x83W\x83" "F\x83N\x83V\x83\x87\x83\x93 SLOT[%d]\n";
static const char lit_473[13] = "MemCardInit\n";
#pragma force_active off
s32 TEA_mcChkSlotZoid(s32 slot)
{
    s32 a = 4;
    s32 b = 8;
    s32 c = 0;
    s32 err = 0;
    s64 limit;

    limit = OSGetTime() / (OS_BUS_CLOCK / 4) + 20;
    if (TEA_mcChkSlotVs(slot) == 0) {
        return 0;
    }
    if (TEA_mcChkSector(slot) == 0) {
        puts("SLOT ZOIDCHK BAD 8192 ");
        TEA_mcMsg(slot, slot + 0x6c);
        return 0;
    }
    while (1) {
        if (slot == 0) {
            err = CARDMount(0, CardWorkArea, TEA_mcCardEject);
        } else {
            err = CARDMount(1, CardWorkArea2, TEA_mcCardEject);
        }
        if (err != -1) {
            break;
        }
        if (OSGetTime() / (OS_BUS_CLOCK / 4) > limit) {
            return 0;
        }
    }
    MemCardStatus[slot] = err;
    switch (err) {
    case -6:
    case -13:
        CARDUnmount(slot);
    case -128:
    case -5:
    case -3:
    case -2:
        MemCardOn[slot] = 0;
        MemCardStatus[slot] = err;
        puts("SLOT ZOIDCHK BAD CARD ");
        TEA_mcMsg(slot, slot + 0x6c);
        return 0;
    }
    OSReport("SLOT ZOIDCHK\tMount OK %d \n", err);
    MemCardOn[slot] = 1;
    strcpy(menusaveloadfilename, MC_FILENAME_MSG);
    if (TEA_mcFileExist(slot, menusaveloadfilename) == 0) {
        CARDUnmount(slot);
        MemCardStatus[slot] = -2;
        puts("SLOT ZOIDCHK NO DATA ");
        if (slot == 0) {
            TEA_mcMsg(slot, 0x71);
        } else {
            TEA_mcMsg(slot, 0x6b);
        }
        return 0;
    }
    CARDUnmount(slot);
    return 1;
}
#undef lit_503
#define lit_503 "SLOT ZOIDCHK BAD 8192 "
#undef lit_504
#define lit_504 "SLOT ZOIDCHK BAD CARD "
#undef lit_505
#define lit_505 "SLOT ZOIDCHK\tMount OK %d \n"
#undef lit_506
#define lit_506 "SLOT ZOIDCHK NO DATA "
#pragma force_active on
static const char lit_528[18] = "CARD FATAL ERROR ";
static const char lit_546[24] = "MemCardCHK EX %d \x82\xc8\x82\xb5 \n";
#pragma force_active off
s32 TEA_mcChkSlotNoChk(s32 slot)
{
    s32 memsize = 4;
    s32 sector = 8;
    s32 unused = 0;
    s32 err = 0;
    s64 limit;

    limit = OSGetTime() / (__OSBusClock / 4) + 30;
    MemcardNowSlot = slot;
    {
        s32 n = 0;
        puts("SLOT CHK 0");
        while (1) {
            err = CARDProbeEx(slot, &memsize, &sector);
            if (err == 0) {
                MemCardSectorSize = sector;
                CARDFreeBlocks(slot, &MemCardFreeSize, &MemCardFreeDir);
                MemCardStatus[slot] = 0;
                MemCardOn[slot] = 1;
                return 1;
            }
            if (err == -2) {
                TEA_mcError(slot, err);
                MemCardStatus[slot] = err;
                return 1;
            }
            if (err == -3) {
                MemCardOn[slot] = 0;
                MemCardStatus[slot] = err;
                puts("NO CARD ");
                return 0;
            }
            if (OSGetTime() / (__OSBusClock / 4) > limit) {
                MemCardStatus[slot] = -128;
                return 0;
            }
            if (err == -128) {
                puts("CARD FATAL ERROR B");
                if (TEA_mcChkSlotEx(slot) == 1) {
                    puts("CARD SLOT CHK EX OK");
                    return 1;
                }
                n++;
                CARDUnmount(slot);
                if (n > 10) {
                    n = 0;
                    CARDInit();
                }
            }
            if (err == -1) {
                continue;
            }
            if (err == 0) {
                continue;
            }
            MemCardOn[slot] = 0;
            MemCardStatus[slot] = err;
            return 0;
        }
    }
}
#undef lit_570
#define lit_570 "SLOT CHK 0"
#undef lit_571
#define lit_571 "NO CARD "
#undef lit_572
#define lit_572 "CARD FATAL ERROR B"
#undef lit_573
#define lit_573 "CARD SLOT CHK EX OK"
s32 TEA_mcChkSlotNoMsg(s32 slot)
{
    s32 memsize = 4;
    s32 sector = 8;
    s32 unused = 0;
    s32 result = 0;
    s32 retry;
    s64 limit;
    limit = OSGetTime() / (__OSBusClock / 4) + 30;
    MemcardNowSlot = slot;
    retry = 0;
    printf("SLOT CHK NO MSG %d\n", slot);
    while (1) {
        result = CARDProbeEx(slot, &memsize, &sector);
        if (result == 0) {
            MemCardSectorSize = sector;
            CARDFreeBlocks(slot, &MemCardFreeSize, &MemCardFreeDir);
            MemCardStatus[slot] = 0;
            MemCardOn[slot] = 1;
            puts("SLOT OK NOMSG");
            return 1;
        }
        if (result == -2) {
            MemCardStatus[slot] = result;
            return 1;
        }
        if (result == -3) {
            MemCardOn[slot] = 0;
            MemCardStatus[slot] = result;
            puts("NO CARD NO MSG-D ");
            return 0;
        }
        if (OSGetTime() / (__OSBusClock / 4) > limit) {
            MemCardStatus[slot] = -128;
            return 0;
        }
        if (result == -128) {
            puts("CARD FATAL ERROR NO MSG  D");
            if (TEA_mcChkSlotEx(slot) == 1) {
                puts("CARD SLOT CHK EX OK D");
                return 1;
            }
            retry++;
            CARDUnmount(slot);
            if (retry > 10) {
                retry = 0;
                CARDInit();
            }
        }
        if (result == -1 || result == 0) continue;
        MemCardOn[slot] = 0;
        MemCardStatus[slot] = result;
        return 0;
    }
}
#undef lit_597
#define lit_597 "SLOT CHK NO MSG %d\n"
#undef lit_598
#define lit_598 "SLOT OK NOMSG"
#undef lit_599
#define lit_599 "NO CARD NO MSG-D "
#undef lit_600
#define lit_600 "CARD FATAL ERROR NO MSG  D"
#undef lit_601
#define lit_601 "CARD SLOT CHK EX OK D"
s32 TEA_mcChkSlotVs(s32 slot)
{
    s32 memsize = 4;
    s32 sector = 8;
    s32 unused = 0;
    s32 result = 0;
    s64 limit;
    limit = OSGetTime() / (__OSBusClock / 4) + 10;
    MemcardNowSlot = slot;
    while (1) {
        result = CARDProbeEx(slot, &memsize, &sector);
        if (result == -1) {
            if (OSGetTime() / (__OSBusClock / 4) > limit) return 0;
            MemCardStatus[slot] = 0;
            continue;
        }
        if (result == 0) {
            MemCardSectorSize = sector;
            CARDFreeBlocks(slot, &MemCardFreeSize, &MemCardFreeDir);
            MemCardStatus[slot] = 0;
            MemCardOn[slot] = 1;
            puts("VS.ON CARD ");
            return 1;
        }
        if (result == -3) {
            MemCardOn[slot] = 0;
            MemCardStatus[slot] = result;
            puts("VS..NO CARD ");
            TEA_mcMsg(slot, slot + 0x47c);
            return 0;
        }
        switch (result) {
        case -2: case -6: case -5: case -13:
            MemCardOn[slot] = 0;
            MemCardStatus[slot] = result;
            puts("VS.BAD CARD ");
            TEA_mcMsg(slot, slot + 0x6c);
            return 0;
        }
        OSReport("VS.MemCard%d \x82\xc8\x82\xb5 \n", slot);
        MemCardStatus[slot] = result;
        MemCardOn[slot] = 0;
        return 0;
    }
}
#undef lit_620
#define lit_620 "VS.ON CARD "
#undef lit_621
#define lit_621 "VS..NO CARD "
#undef lit_622
#define lit_622 "VS.BAD CARD "
#undef lit_623
#define lit_623 "VS.MemCard%d \x82\xc8\x82\xb5 \n"
s32 TEA_mcChkSector(s32 slot)
{
    s32 memSize = 4;
    s32 sectorSize = 8;
    s32 unused = 0;
    s16 memsz = 4;
    u32 sector = 0;
    s32 probeResult = 0;
    s32 err = 0;
    s32 n = 0;
    s64 limit;

    limit = OSGetTime() / (__OSBusClock / 4) + 30;
    MemcardNowSlot = slot;
    for (n = 0; n < 10; n++) {
        err = CARDGetSectorSize(slot, &sector);
        if (err == 0) {
            MemCardSectorSize = sector;
            CARDFreeBlocks(slot, &MemCardFreeSize, &MemCardFreeDir);
            CARDGetMemSize(slot, &memsz);
            MemCardStatus[slot] = 0;
            puts("MEMCARD CHK EX SECTOR8192 OK");
            break;
        }
    }
    if (MemCardSectorSize != 0x2000) {
        OSReport("MemCard%d SECTOR \n", MemCardSectorSize);
        return 0;
    }
    OSReport("MemCard%d SECTOR \n", MemCardSectorSize);
    return 1;
}
#undef lit_634
#define lit_634 "MEMCARD CHK EX SECTOR8192 OK"
#undef lit_635
#define lit_635 "MemCard%d SECTOR \n"
s32 TEA_mcMount(s32 slot)
{
    s32 a = 4;
    s32 b = 8;
    s32 c = 0;
    s32 err = 0;
    s64 limit;

    limit = OSGetTime() / (OS_BUS_CLOCK / 4) + 10;
    MemcardNowSlot = slot;
    if (MemCardOn[slot] == 1) {
        OSReport("MemCard Mount \x8d\xcf\n");
        CARDUnmount(1);
        CARDUnmount(0);
    }
    OSReport("MemCard Mount set \n");
    if (slot == 0) {
        CARDMountAsync(0, CardWorkArea, TEA_mcCardEject, 0);
    } else {
        CARDMountAsync(1, CardWorkArea2, TEA_mcCardEject, 0);
    }
    while ((err = CARDGetResultCode(slot)) == -1) {
        if (OSGetTime() / (OS_BUS_CLOCK / 4) > limit) {
            return 0;
        }
    }
    MemCardStatus[slot] = err;
    switch (err) {
    case -13:
        TEA_mcBadEncFormatEnc(slot);
        return 0;
    case -3:
        return 0;
    case -6:
    case 0:
        MemCardError = 0;
        OSReport("MemCard Mount Ok :");
        err = CARDCheckAsync(slot, 0);
        if (err == -13) {
            return TEA_mcSetEnc(slot);
        }
        if (err < 0) {
            OSReport("\t\x8f" "C\x95\x9c" "1\x8e\xb8\x94s. (%d)\n", err);
            if (TEA_mcError(slot, err) == 1) {
                TEA_mcSetEnc(slot);
                OSReport("\tCardUnMount. (%d)\n", err);
                CARDUnmount(slot);
                return 0;
            }
            CARDUnmount(slot);
            return 0;
        }
        OSReport("\t\x8f" "C\x95\x9c Ok \n");
        MemCardError = 0;
        MemCardOn[slot] = 1;
        return 1;
    case -5:
    case -2:
        TEA_mcResult(err);
        TEA_mcError(slot, err);
        return 0;
    }
    OSReport("\tMount %d \n", err);
    OSReport("MemCard Mount End \n");
    err = err;
    return 1;
}
#undef lit_664
#define lit_664 "MemCard Mount \x8d\xcf\n"
#undef lit_665
#define lit_665 "MemCard Mount set \n"
#undef lit_666
#define lit_666 "MemCard Mount Ok :"
#undef lit_667
#define lit_667 "\t\x8f" "C\x95\x9c" "1\x8e\xb8\x94s. (%d)\n"
#undef lit_668
#define lit_668 "\tCardUnMount. (%d)\n"
#undef lit_669
#define lit_669 "\t\x8f" "C\x95\x9c Ok \n"
#undef lit_670
#define lit_670 "\tMount %d \n"
#undef lit_671
#define lit_671 "MemCard Mount End \n"
s32 TEA_mcMountNoFormat(s32 slot)
{
    s32 a = 4;
    s32 b = 8;
    s32 c = 0;
    s32 err = 0;
    s64 limit;

    limit = OSGetTime() / (OS_BUS_CLOCK / 4) + 15;
    MemcardNowSlot = slot;
    if (MemCardOn[slot] == 1) {
        OSReport("MemCard Mount \x8d\xcf\n");
        CARDUnmount(1);
        CARDUnmount(0);
    }
    OSReport("MemCard Mount set \n");
    if (slot == 0) {
        CARDMountAsync(0, CardWorkArea, TEA_mcCardEject, 0);
    } else {
        CARDMountAsync(1, CardWorkArea2, TEA_mcCardEject, 0);
    }
    while (1) {
        err = CARDGetResultCode(slot);
        if (err != -1) {
            break;
        }
        if (OSGetTime() / (OS_BUS_CLOCK / 4) > limit) {
            MemCardStatus[slot] = -128;
            return 0;
        }
    }
    MemCardStatus[slot] = err;
    switch (err) {
    case -3:
        return 0;
    case 0:
        OSReport("MemCard Mount Ok :");
        err = CARDCheckAsync(slot, 0);
        if (err == -13) {
            CARDUnmount(slot);
            return 0;
        }
        if (err < 0) {
            if (err == -6) {
                MemCardStatus[slot] = err;
                return 0;
            }
            OSReport("\t\x8f" "C\x95\x9c" "2\x8e\xb8\x94s. (%d)\n", err);
            TEA_mcError(slot, err);
            CARDUnmount(slot);
            return 0;
        }
        OSReport("\t\x8f" "C\x95\x9c Ok \n");
        MemCardError = 0;
        return 1;
    case -5:
    case -2:
        TEA_mcError(slot, err);
        return 0;
    case -13:
    case -6:
        MemCardStatus[slot] = err;
        return 0;
    }
    OSReport("\tMount %d \n", err);
    OSReport("MemCard Mount End \n");
    slot = slot;
    slot = slot;
    slot = slot;
    return 1;
}
#undef lit_702
#define lit_702 "\t\x8f" "C\x95\x9c" "2\x8e\xb8\x94s. (%d)\n"
#pragma force_active on
static const char lit_744[18] = "\t\x8f" "C\x95\x9c" "3\x8e\xb8\x94s. (%d)\n";
#pragma force_active off
s32 TEA_mcMountNoChk(s32 slot)
{
    s32 a = 4;
    s32 b = 8;
    s32 c = 0;
    s32 err = 0;
    s64 limit;

    limit = OSGetTime() / (OS_BUS_CLOCK / 4) + 60;
    MemcardNowSlot = slot;
    if (MemCardOn[slot] == 1) {
        OSReport("MemCard Mount \x8d\xcf\n");
        CARDUnmount(1);
        CARDUnmount(0);
    }
    OSReport("MemCard Mountnochk \n");
    if (slot == 0) {
        CARDMountAsync(0, CardWorkArea, TEA_mcCardEject, 0);
    } else {
        CARDMountAsync(1, CardWorkArea2, TEA_mcCardEject, 0);
    }
    while (1) {
        err = CARDGetResultCode(slot);
        if (err != -1) {
            break;
        }
        if (OSGetTime() / (OS_BUS_CLOCK / 4) > limit) {
            MemCardStatus[slot] = -128;
            return 0;
        }
    }
    MemCardStatus[slot] = err;
    switch (err) {
    case -5:
    case -2:
        TEA_mcError(slot, err);
    case -13:
    case -3:
        return 0;
    case -6:
    case 0:
        MemCardError = 0;
        MemCardOn[slot] = 1;
        return 1;
    }
    OSReport("\tMount %d \n", err);
    slot = slot;
    slot = slot;
    slot = slot;
    return 0;
}
#undef lit_785
#define lit_785 "MemCard Mountnochk \n"
s32 TEA_mcMountNoChkError(s32 slot)
{
    s32 a = 4;
    s32 b = 8;
    s32 c = 0;
    s32 d = 0;
    s32 err = 0;
    s64 limit;

    limit = OSGetTime() / (OS_BUS_CLOCK / 4) + 60;
    MemcardNowSlot = slot;
    if (MemCardOn[slot] == 1) {
        OSReport("MemCard Mounter \x8d\xcf\n");
        CARDUnmount(1);
        CARDUnmount(0);
    }
    OSReport("MemCard Mountnochker \n");
    do {
        if (slot == 0) {
            err = CARDMount(0, CardWorkArea, TEA_mcCardEject);
        } else {
            err = CARDMount(1, CardWorkArea2, TEA_mcCardEject);
        }
        if (err == 0) {
            break;
        }
        if (OSGetTime() / (OS_BUS_CLOCK / 4) > limit) {
            MemCardStatus[slot] = -128;
            return 0;
        }
    } while (err == 0 || err == -1);
    MemCardStatus[slot] = err;
    printf("MemCard Mountnochker ret=[%d]\n", err);
    switch (err) {
    case -5:
    case -13:
    case -128:
    case -3:
    case -2:
        OSReport("MemCard Mountnochker Error\n");
        return 0;
    case -6:
        puts("MemCard Mountnochker BrokenReady");
    case 0:
        MemCardError = 0;
        MemCardOn[slot] = 1;
        return 1;
    }
    OSReport("\tMountnochker %d \n", err);
    return 0;
}
#undef lit_814
#define lit_814 "MemCard Mounter \x8d\xcf\n"
#undef lit_815
#define lit_815 "MemCard Mountnochker \n"
#undef lit_816
#define lit_816 "MemCard Mountnochker ret=[%d]\n"
#undef lit_817
#define lit_817 "MemCard Mountnochker Error\n"
#undef lit_818
#define lit_818 "MemCard Mountnochker BrokenReady"
#undef lit_819
#define lit_819 "\tMountnochker %d \n"
#pragma force_active on
static const char lit_830[16] = "Memcard EncErr\n";
static const char lit_831[20] = "Memcard EncErr1End\n";
#pragma force_active off
s32 TEA_mcBadEncFormatEnc(s32 slot)
{
    s64 limit;

    limit = OSGetTime() / (OS_BUS_CLOCK / 4) + 60;
    menudispyesnopoint = 1;
    clrYesNoMsg();
    menuYesNoSetStr((char *)lit_856, GetMenuMsgAdr(0x476));
    menudispyesnoflag = 1;
    while (1) {
        sPadAll();
        menu_sDispStartYesNo();
        if (TEA_mcChkSlot(slot) == 0) {
            clrYesNoMsg();
            return 0;
        }
        menudispyesnopoint = menuYesNo(menudispyesnopoint, (char *)lit_856, GetMenuMsgAdr(0x476));
        if (sPad1->pressed_a != 0) {
            break;
        }
    }
    SeRet();
    puts("[SLOT CHK NEW] format\x8a\x6d\x94\x46\x8f\x49\x97\xb9\x81\x41\x81\x41");
    if (menudispyesnopoint == 1) {
        puts("[SLOT CHK NEW] format\x8a\x6d\x94\x46OK\x81\x41\x81\x41");
        while (1) {
            sPadAll();
            menu_sDispStartYesNo();
            if (TEA_mcChkSlot(slot) == 0) {
                clrYesNoMsg();
                return 0;
            }
            menudispyesnopoint = menuYesNo(menudispyesnopoint, (char *)lit_856, GetMenuMsgAdr(0x438));
            if (sPad1->pressed_a != 0) {
                break;
            }
        }
        SeRet();
    }
    puts("[SLOT CHK NEW] format\x8d\xc4\x8a\x6d\x94\x46 \x8f\x49\x97\xb9\x81\x41\x81\x41");
    clrYesNoMsg();
    if (menudispyesnopoint == 1) {
        menudispyesnopoint = 1;
        clrYesNoMsg();
        menudispyesnoflag = 1;
        menudispyesnopoint = menuYesNo(menudispyesnopoint, GetMenuMsgAdr(0x436), GetMenuMsgAdr(0x436));
        menu_sDispStartYesNo();
        if (TEA_mcFormat(slot) == 1) {
            menudispyesnoflag = 0;
            OSReport("MemCard FormatOk \n");
            clrYesNoMsg();
            return 1;
        }
        menudispyesnoflag = 0;
    } else {
        menudispyesnoflag = 0;
        clrYesNoMsg();
        return 0;
    }
    return 0;
}
#undef lit_857
#define lit_857 "[SLOT CHK NEW] format\x8am\x94" "F\x8fI\x97\xb9\x81" "A\x81" "A"
#undef lit_858
#define lit_858 "[SLOT CHK NEW] format\x8am\x94" "FOK\x81" "A\x81" "A"
#undef lit_859
#define lit_859 "[SLOT CHK NEW] format\x8d\xc4\x8am\x94" "F \x8fI\x97\xb9\x81" "A\x81" "A"
#undef lit_860
#define lit_860 "MemCard FormatOk \n"
#pragma force_active on
static const char lit_882[29] = "MemCard \x8eg\x97p\x82\xc5\x82\xab\x82\xc8\x82\xa2\x83J\x81[\x83h \n";
#pragma force_active off
s32 TEA_mcError(s32 slot, s32 err)
{
    switch (err) {
    case -4:
        break;
    case -5:
        OSReport("MemCard%d mcerrIO\x83G\x83\x89\x81[ \n", slot);
        MemCardError = 1;
        TEA_mcMsgNoChkSlot(slot, 0x477);
        return 0;
    case -2:
        OSReport("MemCard%d mcerr\x83\x81\x83\x82\x83\x8a\x83J\x81[\x83h\x82\xc5\x82\xc8\x82\xa2 \n", slot);
        MemCardError = 1;
        TEA_mcMsgNoChkSlot(slot, 0x472);
        return 0;
    case -6:
        OSReport("MemCard%d mcerr\x94j\x89\xf3\n", slot);
        MemCardError = 1;
        TEA_mcMsgNoChkSlot(slot, 0x47b);
        return 0;
    }
    return 1;
}
#undef lit_890
#define lit_890 "MemCard%d mcerrIO\x83G\x83\x89\x81[ \n"
#undef lit_891
#define lit_891 "MemCard%d mcerr\x83\x81\x83\x82\x83\x8a\x83J\x81[\x83h\x82\xc5\x82\xc8\x82\xa2 \n"
#undef lit_892
#define lit_892 "MemCard%d mcerr\x94j\x89\xf3\n"
#pragma force_active on
static const char lit_914[33] = "MemCard freesize=%d freedir=%d \n";
static const char lit_924[19] = "\tLeave StartCheck\n";
#pragma force_active off
s32 TEA_mcFormat(s32 slot)
{
    s32 err = 0;
    s32 n = 0;
    s64 limit;

    limit = OSGetTime() / (OS_BUS_CLOCK / 4) + 30;
    MemcardNowSlot = slot;
    OSReport("CARD Format :");
    err = CARDFormat(slot);
    if (n > 60) {
        MemCardStatus[slot] = -128;
        return 0;
    }
    if (err == -1) {
        OSReport("\t\x8f\x89\x8a\xfa\x89\xbb\x8e\xb8\x94s 1st . (%d)\n", err);
        return 0;
    }
    if (err < 0) {
        TEA_mcError(slot, err);
        OSReport("\t\x8f\x89\x8a\xfa\x89\xbb\x8e\xb8\x94s 2nd . (%d)\n", err);
        return 0;
    }
    OSReport("\t\x8f\x89\x8a\xfa\x89\xbb done. (%d)\n", err);
    MemCardError = 0;
    slot = slot;
    (void)n;
    (void)n;
    (void)n;
    return 1;
}
#undef lit_939
#define lit_939 "CARD Format :"
#undef lit_940
#define lit_940 "\t\x8f\x89\x8a\xfa\x89\xbb\x8e\xb8\x94s 1st . (%d)\n"
#undef lit_941
#define lit_941 "\t\x8f\x89\x8a\xfa\x89\xbb\x8e\xb8\x94s 2nd . (%d)\n"
#undef lit_942
#define lit_942 "\t\x8f\x89\x8a\xfa\x89\xbb done. (%d)\n"
#pragma readonly_strings off
}
