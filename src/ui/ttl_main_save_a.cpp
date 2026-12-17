#include "../../port/src/port_menu_scope.h"
extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "types.h"
#ifndef MODELARCHIVE_MODELS_OFS /* port64: include/port64/static_desc.h */
#define MODELARCHIVE_MODELS_OFS 0x3C
#endif

#define NULL ((void *)0)

#include "ttl_main_vs3_internal.h"
#include "game_save.h"
#include "ttl_internal.h"
#include "../../port/src/port_vanilla_config.h"
#ifdef ZOIDS_PORT64
#include "joint.h"
#include "dvd_file.h"
#define TTL_JOBJ_FLAGS(j) ((j)->flags)
#define TTL_JOBJ_ROT_Y(j) ((j)->rotation[1])
#define TTL_JOBJ_SCALE_X(j) ((j)->scale.x)
#define TTL_JOBJ_TRANS_X(j) ((j)->translation.x)
#define TTL_JOBJ_TRANS_Y(j) ((j)->translation.y)
#else
#define TTL_JOBJ_FLAGS(j) (((u32 *)(j))[5])
#define TTL_JOBJ_ROT_Y(j) (((f32 *)(j))[8])
#define TTL_JOBJ_SCALE_X(j) (((f32 *)(j))[11])
#define TTL_JOBJ_TRANS_X(j) (((f32 *)(j))[14])
#define TTL_JOBJ_TRANS_Y(j) (((f32 *)(j))[15])
#endif
#ifdef ZOIDS_PORT64
#include "../../port/src/port_ui_game.h"
#include "../../port/src/port_game.h"
#include "../../port/src/port_main_menu.h"
#include "../../port/src/port_debug.h"
#include "../zoid/zoid_vs3.h"
#endif

#include "ttl_main_internal.h"

#ifndef ZOIDS_PORT64
#define menu_sDispSaveLoadNotice menu_sDispStartYesNo
#endif

#define lit_574 ""
#define lit_732 "save load icon\n"

static const char lit_2378[45] = "[ttlMemCardChk] 1137 err\x82\xb1\x82\xcc\x82\xdc\x82\xdc\x83Q\x81[\x83\x80\x82\xc5\x81" "A\x81" "A";
static const char lit_2379[34] = "[ttlMemCardChk] SLOT CHK \x8aJ\x8en\x81" "A\x81" "A";
static const char lit_2380[32] = "[ttlMemCardChk] SLOT CHK OK\x81" "A\x81" "A";
static const char lit_2381[35] = "[ttlMemCardChk] SLOT SECTOR OK\x81" "A\x81" "A";
static const char lit_2382[29] = "[ttlMemCardChk] MOUNT OK\x81" "A\x81" "A";
static const char lit_2383[48] = "[ttlMemCardChk] TeaMemCardChk Zoid Chk \x8e\xb8\x94s\x81" "A\x81" "A";
static const char lit_2384[49] = "[ttlMemCardChk] TeaMemCardChk ZoidChk\x8e\xb8\x94s \x8d\xc4\x81" "A\x81" "A";
static const char lit_2385[42] = "[ttlMemCardChk] TeaMemCardChk ZOID OK\x81" "A\x81" "A";
static const char lit_2386[11] = "MOunt\x8b\x96\x89\xc2\n";
static const char lit_2387[35] = "[ttlMemCardChk] ZOID DATS CHK \x81" "A\x81" "A";
static const char lit_2388[33] = "[ttlMemCardChk] ZOID DATS OK\x81" "A\x81" "A";
static const char lit_2389[40] = "[ttlMemCardChk] ZOID DATA \x96\xb3\x82\xb5 1120\x81" "A\x81" "A";
#pragma force_active off

s32 ttlMemCardChkStartNew(void)
{
    s32 error = 0;
    s32 slot = menusaveloadslot;

    ttlMenuLoadYesNo();
    ttlMenuSaveDataSetFileName(-1, 0);
    error = 0;
    while (1) {
        if (error == 1) {
            clrYesNoMsg();
            puts("[SLOT CHK NEW] err 1137 \x82\xb1\x82\xcc\x82\xdc\x82\xdc\x83Q\x81[\x83\x80\x82\xc5\x81" "A\x81" "A");
            if (TEA_mcMsgYesNoNotChkSlot(slot, 0x471) != 0) {
                OSReport("\x82\xb1\x82\xcc\x82\xdc\x82\xdc\x83Q\x81[\x83\x80\n");
                clrYesNoMsg();
                TEA_mcUnMount(slot);
                return 0;
            }
            OSReport("SLOT \x8d\xc4\n");
            clrYesNoMsg();
            TEA_mcUnMount(slot);
            error = 0;
            continue;
        }
        OSReport("SLOT CHK\n");
        puts("[SLOT CHK NEW] SLOTCHK1\x81" "A\x81" "A");
        menu_SlotOn[slot] = TEA_mcChkSlot(slot);
        if (menu_SlotOn[slot] == 0) {
            TEA_mcMsg(slot, 0x47C);
            error = 1;
            continue;
        }
        if (MemCardStatus[slot] == -2) {
            TEA_mcMsgNoChkSlot(slot, 0x472);
            error = 1;
            continue;
        }
        OSReport("SLOT \x82\xa0\x82\xe8 \n");
        puts("[SLOT CHK NEW] SLOTCHK1 OK\x81" "A\x81" "A");
        puts("[SLOT CHK NEW] CHK SECTOR\x81" "A\x81" "A");
        if (TEA_mcChkSector(slot) == 0) {
            TEA_mcMsgNoChkSlot(slot, 0x47F);
            error = 1;
            continue;
        }
        puts("[SLOT CHK NEW] SECTOR OK\x81" "A\x81" "A");
        puts("[SLOT CHK NEW] MOUNT \x8aJ\x8en\x81" "A\x81" "A");
        if (TEA_mcMountNoChkError(slot) == 0) {
            if (MemCardStatus[slot] == -2) {
                TEA_mcMsgNoChkSlot(slot, 0x472);
                error = 1;
                continue;
            }
            if (MemCardStatus[slot] == -128) {
                TEA_mcMsgNoChkSlot(slot, 0x477);
                error = 1;
                continue;
            }
            if (MemCardStatus[slot] == -5) {
                TEA_mcMsgNoChkSlot(slot, 0x477);
                error = 1;
                continue;
            }
            if (MemCardStatus[slot] == -13) {
                if (TEA_mcBadEncFormatEnc(slot) == 1) {
                    error = 0;
                    continue;
                }
                if (TEA_mcChkSlot(slot) == 0)
                    TEA_mcMsgNoChkSlot(slot, 0x47C);
                error = 1;
                TEA_mcUnMount(slot);
                continue;
            }
        } else if (MemCardStatus[slot] == -6) {
            if (TEA_mcBadEncFormatEnc(slot) == 1) {
                error = 0;
                TEA_mcUnMount(slot);
                continue;
            }
            error = 1;
            TEA_mcUnMount(slot);
            continue;
        }
        puts("[SLOT CHK NEW] MOUNT OK\x81" "A\x81" "A");
        OSReport("SLOT IOERR CHK\n");
        if (TEA_mcChkIoErr(slot) == 0) {
            OSReport("SLOT IOERR \x8eg\x82\xa6\x82\xc8\x82\xa2\x83\x81\x83" "f\x83" "B\x83" "A\n");
            if (MemCardStatus[slot] == -2)
                TEA_mcMsgNoChkSlot(slot, 0x472);
            if (MemCardStatus[slot] == -5)
                TEA_mcMsgNoChkSlot(slot, 0x477);
            if (MemCardStatus[slot] == -128)
                TEA_mcMsgNoChkSlot(slot, 0x477);
            error = 1;
            continue;
        }
        puts("[SLOT CHK NEW] CHK BROKEN\x81" "A\x81" "A");
        if (TEA_mcChkBroken(slot) == 0 && MemCardStatus[slot] == -6) {
            clrYesNoMsg();
            if (TEA_mcBadEncFormatEnc(slot) == 1) {
                clrYesNoMsg();
                error = 0;
                continue;
            }
            clrYesNoMsg();
            if (TEA_mcChkSlot(slot) == 0) {
                clrYesNoMsg();
                TEA_mcMsgNoChkSlot(slot, 0x47C);
                clrYesNoMsg();
                error = 1;
                TEA_mcUnMount(slot);
                continue;
            }
            clrYesNoMsg();
            error = 1;
            TEA_mcUnMount(slot);
            continue;
        }
        puts("[SLOT CHK NEW] BROKEN CHK OK\x81" "A\x81" "A");
        clrYesNoMsg();
        OSReport("SLOT \x83Z\x83N\x83^\x83T\x83" "C\x83Y ok\n");
        puts("[SLOT CHK NEW] TeaMemCardChk \x8aJ\x8en\x81" "A\x81" "A");
        if (TeaMemCardChk() == 0) {
            puts("[SLOT CHK NEW] TeaMemCardChk \x8e\xb8\x94s\x81" "A\x81" "A");
            error = 1;
            TEA_mcUnMount(slot);
            continue;
        }
        clrYesNoMsg();
        puts("[SLOT CHK NEW] TeaMemCardChk OK\x81" "A\x81" "A");
        OSReport(lit_2386);
        ZoidFileBroken = 0;
        if (ttlMenuSaveLoadexistenceDataStartNew0() != 0) {
            puts("ZOID \x83" "f\x81[\x83^\x83`\x83" "F\x83" "b\x83NOK");
            TEA_mcUnMount(slot);
            return 1;
        }
        puts("ZOID \x83" "f\x81[\x83^\x83`\x83" "F\x83" "b\x83N \x83~\x83X");
        if (ZoidFileBroken == 1) {
            ZoidFileBroken = 0;
            if (TEA_mcChkSlot(slot) == 0) {
                TEA_mcMsgNoChkSlot(slot, 0x47C);
                error = 1;
                continue;
            }
            #ifdef ZOIDS_PORT64
            TEA_mcMsgNoChkSlot(slot, PORT_IS_VS3 ? 4 : 0x47B);
#else
            TEA_mcMsgNoChkSlot(slot, 0x47B);
#endif
            puts("ZOID \x83" "f\x81[\x83^\x8d\xed\x8f\x9c\x81H");
            #ifdef ZOIDS_PORT64
            if (TEA_mcMsgYesNoNotChkSlot(slot, PORT_IS_VS3 ? 0x47A : 4) != 0) {
#else
            if (TEA_mcMsgYesNoNotChkSlot(slot, 4) != 0) {
#endif
                strcpy(menusaveloadfilename, MC_FILENAME_MSG);
                TEA_mcMount(slot);
                TEA_mcFileDel();
                TEA_mcUnMount(slot);
                puts("ZOID \x83" "f\x81[\x83^\x8d\xed\x8f\x9cOK");
                error = 0;
                continue;
            }
            puts("ZOID \x83" "f\x81[\x83^\x8d\xed\x8f\x9c\x82\xb5\x82\xc8\x82\xa2");
            puts("ZOID \x83" "f\x81[\x83^\x82\xaa\x89\xf3\x82\xea\x82\xc4\x82\xe9");
            error = 1;
            continue;
        }
        if (TEA_mcMsgYesNo(slot, 0x480) != 0) {
            TEA_mcMsgDisp(slot, 0x478);
            OSReport("Zoid SystemData \x8d\xec\x90\xac\x8aJ\x8en\n");
            if (ttlMenuSaveLoadexistenceData0(1) != 0) {
                menudispyesnoflag = 0;
                return 1;
            }
            TEA_mcUnMount(slot);
            if (ZoidFileBroken == 1)
                TEA_mcMsgNoChkSlot(slot, 0x477);
            ZoidFileBroken = 0;
            error = 1;
            continue;
        }
        TEA_mcUnMount(slot);
        error = 1;
    }
}
#undef lit_2465
#define lit_2465 "[SLOT CHK NEW] err 1137 \x82\xb1\x82\xcc\x82\xdc\x82\xdc\x83Q\x81[\x83\x80\x82\xc5\x81" "A\x81" "A"
#undef lit_2466
#define lit_2466 "\x82\xb1\x82\xcc\x82\xdc\x82\xdc\x83Q\x81[\x83\x80\n"
#undef lit_2467
#define lit_2467 "SLOT \x8d\xc4\n"
#undef lit_2468
#define lit_2468 "SLOT CHK\n"
#undef lit_2469
#define lit_2469 "[SLOT CHK NEW] SLOTCHK1\x81" "A\x81" "A"
#undef lit_2470
#define lit_2470 "SLOT \x82\xa0\x82\xe8 \n"
#undef lit_2471
#define lit_2471 "[SLOT CHK NEW] SLOTCHK1 OK\x81" "A\x81" "A"
#undef lit_2472
#define lit_2472 "[SLOT CHK NEW] CHK SECTOR\x81" "A\x81" "A"
#undef lit_2473
#define lit_2473 "[SLOT CHK NEW] SECTOR OK\x81" "A\x81" "A"
#undef lit_2474
#define lit_2474 "[SLOT CHK NEW] MOUNT \x8aJ\x8en\x81" "A\x81" "A"
#undef lit_2475
#define lit_2475 "[SLOT CHK NEW] MOUNT OK\x81" "A\x81" "A"
#undef lit_2476
#define lit_2476 "SLOT IOERR CHK\n"
#undef lit_2477
#define lit_2477 "SLOT IOERR \x8eg\x82\xa6\x82\xc8\x82\xa2\x83\x81\x83" "f\x83" "B\x83" "A\n"
#undef lit_2478
#define lit_2478 "[SLOT CHK NEW] CHK BROKEN\x81" "A\x81" "A"
#undef lit_2479
#define lit_2479 "[SLOT CHK NEW] BROKEN CHK OK\x81" "A\x81" "A"
#undef lit_2480
#define lit_2480 "SLOT \x83Z\x83N\x83^\x83T\x83" "C\x83Y ok\n"
#undef lit_2481
#define lit_2481 "[SLOT CHK NEW] TeaMemCardChk \x8aJ\x8en\x81" "A\x81" "A"
#undef lit_2482
#define lit_2482 "[SLOT CHK NEW] TeaMemCardChk \x8e\xb8\x94s\x81" "A\x81" "A"
#undef lit_2483
#define lit_2483 "[SLOT CHK NEW] TeaMemCardChk OK\x81" "A\x81" "A"
#undef lit_2484
#define lit_2484 "ZOID \x83" "f\x81[\x83^\x83`\x83" "F\x83" "b\x83NOK"
#undef lit_2485
#define lit_2485 "ZOID \x83" "f\x81[\x83^\x83`\x83" "F\x83" "b\x83N \x83~\x83X"
#undef lit_2486
#define lit_2486 "ZOID \x83" "f\x81[\x83^\x8d\xed\x8f\x9c\x81H"
#undef lit_2487
#define lit_2487 "ZOID \x83" "f\x81[\x83^\x8d\xed\x8f\x9cOK"
#undef lit_2488
#define lit_2488 "ZOID \x83" "f\x81[\x83^\x8d\xed\x8f\x9c\x82\xb5\x82\xc8\x82\xa2"
#undef lit_2489
#define lit_2489 "ZOID \x83" "f\x81[\x83^\x82\xaa\x89\xf3\x82\xea\x82\xc4\x82\xe9"
#undef lit_2490
#define lit_2490 "Zoid SystemData \x8d\xec\x90\xac\x8aJ\x8en\n"

s32 ttlMenuSystemCardLoad(void)
{
    s32 error = 0;
    s32 slot = menusaveloadslot;

    ttlMenuLoadYesNo();
    ttlMenuSaveDataSetFileName(-1, 0);
    puts("ttlMenuSystemCardLoad");
    error = 0;
    while (1) {
        if (error == 1) {
            error = 1;
            TEA_mcUnMount(slot);
            puts("ttlMenuSystemCardLoad FALSE");
            return 0;
        }
        menu_SlotOn[slot] = TEA_mcChkSlotNoMsg(slot);
        if (menu_SlotOn[slot] == 0) {
            error = 1;
            continue;
        }
        if (MemCardStatus[slot] == -2) {
            error = 1;
            continue;
        }
        puts("[SYSTEM LOAD] CHK SECTOR\x81" "A\x81" "A");
        if (TEA_mcChkSector(slot) == 0) {
            error = 1;
            continue;
        }
        puts("[SYSTEMLOAD] SECTOR OK\x81" "A\x81" "A");
        if (TEA_mcMountNoChkError(slot) == 0) {
            if (MemCardStatus[slot] == -2) {
                error = 1;
                continue;
            }
            if (MemCardStatus[slot] == -5) {
                error = 1;
                continue;
            }
            if (MemCardStatus[slot] == -13) {
                error = 1;
                TEA_mcUnMount(slot);
                continue;
            }
        } else {
            if (MemCardStatus[slot] == -6) {
                error = 1;
                TEA_mcUnMount(slot);
                continue;
            }
        }
        puts("ttlMenuSystemCardLoad MountOk");
        if (TEA_mcChkSector(slot) == 0) {
            error = 1;
            continue;
        }
        puts("ttlMenuSystemCardLoad SectorOk");
        if (TEA_mcChkBroken(slot) == 0) {
            error = 1;
            continue;
        }
        puts("ttlMenuSystemCardLoad BrokenOk");
        if (TEA_mcChkIoErr(slot) == 0) {
            error = 1;
            continue;
        }
        puts("ttlMenuSystemCardLoad IoErrOk");
        clrYesNoMsg();
        if (TeaMemCardChk() == 0) {
            error = 1;
            TEA_mcUnMount(slot);
            continue;
        }
        clrYesNoMsg();
        ZoidFileBroken = 0;
        if (ttlMenuSaveLoadexistenceDataStartNew0() != 0) {
            puts(lit_2484);
            TEA_mcUnMount(slot);
            return 1;
        }
        puts(lit_2485);
        if (ZoidFileBroken == 1) {
            ZoidFileBroken = 0;
            error = 1;
            continue;
        }
        TEA_mcUnMount(slot);
        ZoidFileBroken = 0;
        error = 1;
    }
}
#undef lit_2529
#define lit_2529 "ttlMenuSystemCardLoad"
#undef lit_2530
#define lit_2530 "ttlMenuSystemCardLoad FALSE"
#undef lit_2531
#define lit_2531 "[SYSTEM LOAD] CHK SECTOR\x81" "A\x81" "A"
#undef lit_2532
#define lit_2532 "[SYSTEMLOAD] SECTOR OK\x81" "A\x81" "A"
#undef lit_2533
#define lit_2533 "ttlMenuSystemCardLoad MountOk"
#undef lit_2534
#define lit_2534 "ttlMenuSystemCardLoad SectorOk"
#undef lit_2535
#define lit_2535 "ttlMenuSystemCardLoad BrokenOk"
#undef lit_2536
#define lit_2536 "ttlMenuSystemCardLoad IoErrOk"
#pragma force_active on
void ttlMenuKeyClr1P2P(s32 pad1, s32 pad2)
{
    if (pad1 == 0) {
        sPad1->pressed_a = 0;
        sPad1->field_5E = 0;
        sPad1->field_5F = 0;
        sPad1->field_60 = 0;
        sPad1->field_61 = 0;
        sPad1->field_47 = 0;
        sPad1->field_63 = 0;
        sPad1->field_5B = 0;
        sPad1->field_5C = 0;
        sPad1->field_57 = 0;
        sPad1->field_58 = 0;
        sPad1->field_59 = 0;
        sPad1->field_5A = 0;
        sPad1->field_4F = 0;
        sPad1->field_50 = 0;
        sPad1->field_51 = 0;
        sPad1->field_52 = 0;
    }
    if (pad2 == 0) {
        sPad2->pressed_a = 0;
        sPad2->field_5E = 0;
        sPad2->field_5F = 0;
        sPad2->field_60 = 0;
        sPad2->field_61 = 0;
        sPad2->field_47 = 0;
        sPad2->field_63 = 0;
        sPad2->field_5B = 0;
        sPad2->field_5C = 0;
        sPad2->field_57 = 0;
        sPad2->field_58 = 0;
        sPad2->field_59 = 0;
        sPad2->field_5A = 0;
        sPad2->field_4F = 0;
        sPad2->field_50 = 0;
        sPad2->field_51 = 0;
        sPad2->field_52 = 0;
    }
}
extern s32 TEA_mcMsgYesNoEx(s32 slot, s16 message);
extern s32 TEA_menufnc12p(s16 *a, s16 *b, s16 c, s16 d);
extern s64 gametimenow;
extern u32 __OSBusClock;
#ifndef ZOIDS_PORT64
__asm__(".set __OSBusClock, 0x800000F8"); /* port64: a real variable in the port layer */
#endif
#ifdef PORT_GAME_API
extern "C" {
int port_mod_save_protected(void);
void port_mod_notify_save_skipped(void);
}
#endif

static s32 battleSaveLoad(s32 mode, s32 a, s32 b, const GameSaveRecord *farmFlags)
{
#ifdef PORT_GAME_API
    if (mode == 1 && port_mod_save_protected()) {
        port_mod_notify_save_skipped();
        flag_saveok = 1;
        return 1;
    }
#endif
    s16 x21 = 0;
    s16 slot = 0;
    s16 x23 = 0;
    s32 x20 = 0;
    register s32 ret = 0;
    register s32 done = 0;
    s32 i;

    OSReport((char *)lit_732);
    MemCardKeepBlock = 10;
    if (a != 0) {
        slot = 0;
    } else {
        slot = 1;
    }
    menusaveloadslot = slot;
    ttlMenuLoadSaveLoad();
    menu_SlotOn[slot] = TEA_mcChkSlot(slot);
    if (GameMode.game_type == 4) {
        x23 = 0;
        if (GameMode.field_2C == 0)
            x23 = 2;
        x21 = x23;
        if (mode) {
            (void)0;
        }
        if (mode != 0) {
            x21 = 0;
        } else {
            x21 = 1;
        }
    } else {
        if (mode != 0) {
            x21 = 2;
        } else {
            x21 = 3;
        }
    }
    menusaveloadmode = x21;
    menuSetTitle(x21);
    menuSetTitleButton(0xb);
    if (mode == 1) {
        x20 = 0;
    } else {
        x20 = 1;
    }
    menu_SlotOn[slot] = TEA_mcChkSlot(slot);
    OSReport("SLOT CHECK\n");
    menuSLPos[0] = 0;
    menuSLPos[1] = 0;
    menuSLPos[2] = 0;
    menuSLPos[3] = 4;
    menuSLPos[4] = 4;
    menusaveloadDataSelect = 1;
    menusaveloadDatamainanm.anim = 0;
    menusaveloadDatamainanm.state = 1;
    menusaveloadDataNoanm.anim = 1;
    menusaveloadDataNoanm.state = 1;
    ttlMenuSaveDataChk();
    SetMenuMsgAdr(x20 + 0x5f, menudispwinstr);
    strcpy(menusaveloadfilename, MC_FILENAME_MSG);
    flag_saveok = 0;
    for (;;) {
        sPadAll();
        ttlMenuKeyClr1P2P(a, b);
        menu_SlotOn[slot] = TEA_mcChkSlot(slot);
        if (menu_SlotOn[slot] == 0) {
            ttlMenuPurgeSaveLoad();
            return 0;
        }
        done = 0;
        menuSLPos[0] = (u16)TEA_menufnc12p(&menuSLPos[1], &menuSLPos[2], menuSLPos[3], menuSLPos[4]);
        menu_sDispSaveLoad();
        if (sPad1->pressed_a || sPad2->pressed_a) {
            SeRet();
            if (GameMode.game_type == 4) {
                x23 = 0;
            } else {
                x23 = 1;
            }
            strcpy(menusaveloadfilename, MC_FILENAME_MSG);
            if (mode == 1) {
                OSReport("save -1 \n");
                clrYesNoMsg();
                menudispyesnoflag = 1;
                menudispyesnopoint = 1;
                for (;;) {
                    sPadAll();
                    ttlMenuKeyClr1P2P(a, b);
                    menudispyesnopoint = menuYesNo(menudispyesnopoint, GetMenuMsgAdr(0x4d), lit_574);
                    menu_sDispSaveLoad();
                    if (sPad1->pressed_a || sPad2->pressed_a)
                        break;
                    if (TEA_mcChkSlot(slot) == 0) {
                        menuYesNoSetStr(lit_574, lit_574);
                        menu_sDispSaveLoadNotice();
                        menudispyesnoflag = 0;
                        ttlMenuPurgeSaveLoad();
                        TEA_mcUnMount(menusaveloadslot);
                        return 0;
                    }
                }
                if (done == 1)
                    continue;
#ifdef ZOIDS_PORT64
                if (PORT_IS_VS3) SeRet();
#endif
                clrYesNoMsg();
                menudispyesnoflag = 0;
                if (menudispyesnopoint == 0)
                    continue;
                if (menu_SlotDataOn[menuSLPos[0]] == 1) {
                    clrYesNoMsg();
                    menudispyesnoflag = 1;
                    menudispyesnopoint = 1;
                    for (;;) {
                        sPadAll();
                        ttlMenuKeyClr1P2P(a, b);
                        menudispyesnopoint = menuYesNo(menudispyesnopoint, GetMenuMsgAdr(0x54), lit_574);
                        menu_sDispSaveLoad();
                        if (TEA_mcChkSlot(slot) == 0) {
                            menuYesNoSetStr(lit_574, lit_574);
                            menu_sDispSaveLoadNotice();
                            menudispyesnoflag = 0;
                            ttlMenuPurgeSaveLoad();
                            return 0;
                        }
                        if (sPad1->pressed_a || sPad2->pressed_a)
                            break;
                    }
                    if (done == 1)
                        continue;
#ifdef ZOIDS_PORT64
                    if (PORT_IS_VS3) SeRet();
#endif
                    menudispyesnoflag = 0;
                    menu_sDispSaveLoadNotice();
                    clrYesNoMsg();
                    if (menudispyesnopoint == 0)
                        continue;
                }
                if (TEA_mcLoadFile0(slot, 1, -1) == 0) {
                    TEA_mcMsg(0, 0x437);
                    return 0;
                }
                if (TEA_mcSaveFile0(slot, 1, -1) == 0) {
                    TEA_mcMsg(0, 0x437);
                    return 0;
                }
                IveSave[0].has_data = 1;
                clrYesNoMsg();
                menudispyesnoflag = 1;
                menudispyesnopoint = menuYesNo(menudispyesnopoint, GetMenuMsgAdr(0x478), GetMenuMsgAdr(0x478));
                menu_sDispSaveLoadNotice();
                IveSave[0].has_data = 1;
                gametimenow = (OSGetTime() / (s64)(__OSBusClock / 4)) - gametimestart;
                IveSave[0].play_time = (s32)gametimenow;
                if (TEA_mcSaveFile0(slot, menuSLPos[0] + ((s16)x23 << 2) + 2, 0) != 0) {
                    memcpy(&IveSave[menuSLPos[0] + 5], &IveSave[0], sizeof(GameSaveRecord));
                    ttlMenuSaveDataSetFileName(-1, 0);
                    // The selector reloaded sector 1 before writing the slot.
                    // Merge Battle clears only after the slot write succeeded.
                    if (farmFlags) {
                        const auto &earned = farmFlags->system_flags;
                        auto &flags = IveSaveFlag.system_flags;
                        flags[0] |= earned[0];
                        if (flags[0] && flags[3]) flags[8] = 1;
                        for (int i = 0; i < 5; ++i) {
                            flags[10 + i] |= earned[10 + i];
                            flags[30 + i] |= earned[30 + i];
                        }
                    }
                    if (TEA_mcSaveFile0(slot, 1, -1) == 0) {
                        TEA_mcMsg(0, 0x437);
                        return 0;
                    }
                    ttlMenuSaveDataChk();
                    menudispyesnopoint = 1;
                    clrYesNoMsg();
                    menudispyesnoflag = 1;
                    for (;;) {
                        sPadAll();
                        ttlMenuKeyClr1P2P(a, b);
                        menuYesNoSetStr(GetMenuMsgAdr(0x55), GetMenuMsgAdr(0x55));
                        menu_sDispSaveLoadNotice();
                        if (TEA_mcChkSlot(slot) == 0) {
                            menuYesNoSetStr(lit_574, lit_574);
                            menu_sDispSaveLoadNotice();
                            menudispyesnoflag = 0;
                            flag_saveok = 1;
                            return 0;
                        }
                        if (sPad1->pressed_a || sPad2->pressed_a)
                            break;
                    }
                    SeRet();
                    menudispyesnoflag = 0;
                    menuYesNoSetStr(lit_574, lit_574);
                    menu_sDispSaveLoadNotice();
                } else {
                    puts("mc SaveError01 1079");
                    TEA_mcMsg(0, 0x437);
                    return 0;
                }
                menudispyesnoflag = 0;
                menu_sDispSaveLoadNotice();
                clrYesNoMsg();
            } else {
                if (menu_SlotDataOn[menuSLPos[0]] == 0)
                    continue;
                clrYesNoMsg();
                menudispyesnoflag = 1;
                menudispyesnopoint = 1;
                for (;;) {
                    sPadAll();
                    ttlMenuKeyClr1P2P(a, b);
                    menudispyesnopoint = menuYesNo(menudispyesnopoint, GetMenuMsgAdr(0x4e), lit_574);
                    menu_sDispSaveLoad();
                    if (TEA_mcChkSlot(slot) == 0) {
                        menuYesNoSetStr(lit_574, lit_574);
                        menudispyesnoflag = 0;
                        menu_sDispSaveLoadNotice();
                        ttlMenuPurgeSaveLoad();
                        return 0;
                    }
                    if (sPad1->pressed_a || sPad2->pressed_a)
                        break;
                }
                if (done == 1)
                    continue;
                SeRet();
                menudispyesnoflag = 0;
                clrYesNoMsg();
                if (menudispyesnopoint == 0)
                    continue;
                menudispyesnoflag = 1;
                menudispyesnopoint = menuYesNo(menudispyesnopoint, GetMenuMsgAdr(0x69), GetMenuMsgAdr(0x69));
                menu_sDispSaveLoadNotice();
                if (TEA_mcLoadFile0(slot, menuSLPos[0] + ((s16)x23 << 2) + 2, 2) != 0) {
                    gametimestart = (OSGetTime() / (s64)(__OSBusClock / 4));
                    OSReport("MemLoad End Stage=%d Mapno=%d Single=%d NowZoid=%d NowCust=%d \x90l\x95\xa8=%d \n", (s8)IveSave[2].stage, IveSave[2].map_no, (s8)IveSave[2].single_team, IveSave[2].field_15F4, IveSave[2].zoid_slot);
                    GameMode.map = (s8)IveSave[2].stage;
                    menuZoidBattleStage = IveSave[2].stage;
                    GameMode.field_28 = IveSave[2].map_no;
                    menuZoidBattleModeSingleTeam = IveSave[2].single_team;
                    if ((u8)menuZoidBattleModeSingleTeam == 0) {
                        IveSave[2].partner_slot = 0;
                        if (IveSave[2].zoid_slot == 0)
                            IveSave[2].partner_slot = 1;
                        IveSave[2].field_15FA = IveSave[2].owned_zoids[IveSave[2].partner_slot];
                    }
                    GameMode.win = 1;
                    gametimestart = (OSGetTime() / (s64)(__OSBusClock / 4)) - (s64)(u32)IveSave[2].play_time;
                    gametimenow = (OSGetTime() / (s64)(__OSBusClock / 4)) - gametimestart;
                    IveSave[2].play_time = (s32)gametimenow;
                    menudispyesnopoint = 1;
                    clrYesNoMsg();
                    menudispyesnoflag = 1;
                    for (;;) {
                        sPadAll();
                        ttlMenuKeyClr1P2P(a, b);
                        menuYesNoSetStr(GetMenuMsgAdr(0x56), GetMenuMsgAdr(0x56));
                        menu_sDispSaveLoadNotice();
                        if (sPad1->pressed_a || sPad2->pressed_a)
                            break;
                    }
                    SeRet();
                    menudispyesnoflag = 0;
                    clrYesNoMsg();
                    for (i = 0; i < 60; i++) {
                        (void)ret;
                        (void)done;

                        sPadAll();
                        HSD_StartRender(0);
                        HSD_EndRender();
                        debugmenudraw();
                        vsyncN++;
                    }
                    clearFlagThink(2, GameMode.game_type);
#ifdef ZOIDS_PORT64
                    if (PORT_IS_VS3)
                        port_precache_portraits(&IveSave[2]);
#endif
                    ret = 1;
                    goto finish;
                } else {
                    menudispyesnoflag = 0;
                    clrYesNoMsg();
                    menu_sDispSaveLoadNotice();
                    return 0;
                }
            }
        }
        {
            if (sPad1->field_5E == 0 && sPad2->field_5E == 0)
                continue;
            menudispwinstr[0] = 0;
            SeCancel();
            if (mode == 1) {
                if (TEA_mcMsgYesNoEx(slot, 0xc) != 0) {
                    flag_saveok = 1;
                    goto finish;
                }
                if (TEA_mcChkSlot(slot) == 0)
                    goto finish;
                continue;
            } else {
                if (TEA_mcMsgYesNoEx(slot, 0xd) != 0)
                    goto finish;
                if (TEA_mcChkSlot(slot) != 0)
                    continue;
                goto finish;
            }
        }
    }
finish:
    menuYesNoSetStr(lit_574, lit_574);
    menusaveloadDataNoanm.anim = 2;
    menusaveloadDataNoanm.state = 1;
    menusaveloadDatamainanm.anim = 2;
    menusaveloadDatamainanm.state = 1;
    menusaveloadDataSelect = 0;
    TEA_mcUnMount(slot);
    menudispyesnoflag = 0;
    menudispyesnoflag = 0;
    if (mode != 0) {
        OSReport("MemCard SaveTrueEnd \x90l\x95\xa8=%d:%s Zd=%d:%s\n", IveSave[0].field_1600, Tea_persondat[IveSave[0].field_1600].name, IveSave[0].field_15F4, Tea_zoiddat[IveSave[0].field_15F4].name);
    } else {
        (void)menuSLPos[0];
        OSReport("MemCard LoadTrueEnd \x90l\x95\xa8=%d:%s Zd=%d:%s\n", IveSave[2].field_1600, Tea_persondat[IveSave[2].field_1600].name, IveSave[2].field_15F4, Tea_zoiddat[IveSave[2].field_15F4].name);
    }
    menudispyesnoflag = 0;
    ttlMenuPurgeSaveLoad();
    MemCardKeepBlock = 10;
    return ret;
}
#undef lit_3094
#define lit_3094 "SLOT CHECK\n"
#undef lit_3095
#define lit_3095 "save -1 \n"
#undef lit_3096
#define lit_3096 "mc SaveError01 1079"
#undef lit_3097
#define lit_3097 "MemLoad End Stage=%d Mapno=%d Single=%d NowZoid=%d NowCust=%d \x90l\x95\xa8=%d \n"
#undef lit_3098
#define lit_3098 "MemCard SaveTrueEnd \x90l\x95\xa8=%d:%s Zd=%d:%s\n"
#undef lit_3099
#define lit_3099 "MemCard LoadTrueEnd \x90l\x95\xa8=%d:%s Zd=%d:%s\n"

s32 ttlMenuBatSaveLoad1P2P(s32 mode, s32 a, s32 b)
{
    return battleSaveLoad(mode, a, b, nullptr);
}

s32 ttlMenuSaveBattleFarm(const GameSaveRecord *flags)
{
    return battleSaveLoad(1, 1, 1, flags);
}

s32 ttlMenuBatSaveLoad(s32 mode)
{
    return ttlMenuBatSaveLoad1P2P(mode, 1, 1);
}

void ttlMenuSaveDataChk(void)
{
    s16 i = 0;
    s16 kind = 0;
    s16 slot = menusaveloadslot;

    if (GameMode.game_type == 4)
        kind = 0;
    else
        kind = 1;
    strcpy(menusaveloadfilename, MC_FILENAME_MSG);
    for (i = 0; i < 4; i++) {
        menu_SlotDataOn[i] = TEA_mcLoadFile0(slot, i + (kind << 2) + 2, i + 5);
        if (menu_SlotDataOn[i] == 1)
            menu_SlotDataOn[i] = IveSave[i + 5].has_data;
        OSReport("menu_SlotData %d_%d:%d Stage=%d\n", i, menu_SlotDataOn[i], IveSave[i + 5].has_data, IveSave[i + 5].stage);
    }
}
#undef lit_3202
#define lit_3202 "menu_SlotData %d_%d:%d Stage=%d\n"

}
