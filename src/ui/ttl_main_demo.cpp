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

void menu_sDispMissionDemo(void)
{
    s32 a = 0;
    s32 b = 0;
    s32 c = 0;
    s32 d = 0;
    s32 e = 0;

    HSD_StartRender(0);
    HSD_SetZSortMode(0, 0);
    if (HSD_CObjSetCurrent(((MenuArchive *)menudemo[0])->cobj)) {
        HSD_LObjSetCurrentAll(((MenuArchive *)menudemo[0])->lobj);
        HSD_LObjSetupInit(((MenuArchive *)menudemo[0])->cobj);
        GXSetCullMode(0);
        if (menudemoend == 1) {
#ifdef ZOIDS_PORT64
            if (!PORT_IS_VS3) port_gfx_set_menu_ui("story_vn");
            port_gx_set_vn_layout(PORT_GX_VN_BACKGROUND);
#endif
            menu_sDispMissionDemoBack();
#ifdef ZOIDS_PORT64
            port_gx_set_vn_layout(PORT_GX_VN_FOREGROUND);
#endif
            menu_sDispMissionDemoPerson(1);
            menu_sDispMissionDemoPerson(0);
            if (menudemoanmend[0] == 1 && menudemoanmend[1] == 1) {
                menudemocharain = 1;
            }
            menu_sDispMissionDemoMsgArea();
            menu_sDispMissionDemoMsgCursor();
            menu_sDispMissionDemoSelectMenu();
#ifdef ZOIDS_PORT64
            port_gx_set_vn_layout(PORT_GX_VN_OFF);
            if (!PORT_IS_VS3) port_gfx_set_menu_ui((const char *)0);
#endif
        }
        HSD_CObjEndCurrent();
        GXSetCullMode(2);
    }
    HSD_EndRender();
    debugmenudraw();
    vsyncN++;
}

static s32 read_mission_demo_text(s16 no, char *buf, s32 capacity, s32 &start, s32 &end)
{
    const char *path =
#ifdef ZOIDS_PORT64
        PORT_IS_BL_CAMPAIGN ? "etc/demo_US/text.bin" :
#endif
        "etc/demo/text.bin";
#ifdef ZOIDS_PORT64
    const s32 count = (PORT_IS_VS3 && !PORT_IS_BL_CAMPAIGN) ? 4000 : 2000;
    const s32 table_end = count * 4;
    DVDFileInfo file;
    buf[0] = 0;
    start = end = 0;
    if (no < 0 || no >= count) {
        OSReport("%s: text %d outside the %d-entry table\n", path, no, count);
        return 0;
    }
    if (!DVDOpen((char *)path, &file)) {
        OSReport("%s: cannot open file for text %d\n", path, no);
        return 0;
    }

    s32 offsets[2] = {table_end, 0};
    const bool first = no == 0;
    const s32 offset = first ? 0 : (no - 1) * 4;
    const s32 length = first ? 4 : 8;
    const char *error = 0;
    s32 size = 0;
    if (file.length < (u32)table_end ||
        DVDReadPrio(&file, first ? &offsets[1] : offsets, length, offset, 2) != length) {
        error = "missing or short offset table";
    } else {
        /* Auto-detect big-endian offset table (e.g. inactive etc/demo_US/text.bin on VS III). */
        u32 probe = 0;
        if (DVDReadPrio(&file, &probe, 4, 0, 2) == 4 &&
            (probe < (u32)table_end || probe > file.length)) {
            u32 swapped = __builtin_bswap32(probe);
            if (swapped >= (u32)table_end && swapped <= file.length) {
                if (!first)
                    offsets[0] = (s32)__builtin_bswap32((u32)offsets[0]);
                offsets[1] = (s32)__builtin_bswap32((u32)offsets[1]);
            }
        }
        start = offsets[0];
        end = offsets[1];
        if (end != 0) { // A zero end offset denotes an empty entry.
            if (start < table_end || end < start || (u32)end > file.length) {
                error = "invalid text range";
            } else if (end - start >= capacity) {
                error = "text does not fit in the destination";
            } else if (end > start) {
                size = end - start;
                if (DVDReadPrio(&file, buf, size, start, 2) != size) {
                    error = "short text read";
                    size = 0;
                }
            }
        }
    }
    if (error) {
        OSReport("%s: text %d: %s (start=%d, end=%d, file size=%u)\n",
                 path, no, error, start, end, file.length);
        start = end = 0;
    }
    DVDClose(&file);
    buf[size] = 0;
    return size;
#else
    (void)capacity;
    if (no == 0)
        start = 8000;
    else
        sReadLenPtr(path, &start, (no - 1) * 4, 4);
    sReadLenPtr(path, &end, no * 4, 4);
    return sReadLenPtr(path, buf, start, end - start);
#endif
}

void ttl_demomenumsgset(s16 no)
{
    char buf[0x128];
    s32 start = 0;
    s32 end = 0;
    s32 size = read_mission_demo_text(no, buf, sizeof(buf), start, end);
    s32 second = 2;
    s32 written = 0;

    for (s32 i = 0; i < size; i++) {
        if (buf[i] == 0xd) {
            second = i + 2; // Skip the CRLF.
            break;
        }
        if (written < (s32)sizeof(menudemoselstr1) - 1)
            menudemoselstr1[written++] = buf[i];
    }
    menudemoselstr1[written] = 0;
    written = 0;
    while (written < (s32)sizeof(menudemoselstr2) - 1 && second + written < size && buf[second + written] != 0xd) {
        menudemoselstr2[written] = buf[second + written];
        written++;
    }
    menudemoselstr2[written] = 0;
    printf("MissionDemoMsg no=%d size=%d [%s]-[%s]\n", no, size, menudemoselstr1, menudemoselstr2);
}
void ttl_demoflagset(s16 fl, s16 dat)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ttl_demoflagset_vs3(fl, dat); return; }
#endif
    if (fl < 0 || fl >= 50) {
        OSReport("FLAG ERR fl=%d dat=%d\n", fl, dat);
    }
    IveSave[0].system_flags[fl] = dat;
    IveSave[4].system_flags[fl] = dat;
    if (fl == 0 && dat == 100) {
        IveSave[0].stage = dat;
        GameMode.map = dat;
    }
    OSReport("FLAG SET FL=%d D=%d\n", fl, dat);
}
#undef lit_8177
#define lit_8177 "FLAG ERR fl=%d dat=%d\n"
#undef lit_8178
#define lit_8178 "FLAG SET FL=%d D=%d\n"

void menu_sDispMissionDemoSelectMenu(void)
{
    s8 on = -1;
    s8 off = -0x7f;
    s8 alpha = 0;
    s16 i = 0;
    HSD_JObj *c1 = 0;
    HSD_JObj *c2 = 0;

    if (menudemoselect != -1) {
        if (menudemoselstr1[0] != 0 || menudemoselstr2[0] != 0) {
            jobjDisp(GetChild(((MenuArchive *)menudemo[0])->joints[2], 0, 0, -1, -1, -1));
            jobjDisp(GetChild(((MenuArchive *)menudemo[0])->joints[2], 0, 1, -1, -1, -1));
            if (menudemoselect == 1) {
                jobjDisp(GetChild(((MenuArchive *)menudemo[0])->joints[2], 0, 0, 1, -1, -1));
            }
            if (menudemoselect == 0) {
                jobjDisp(GetChild(((MenuArchive *)menudemo[0])->joints[2], 0, 1, 1, -1, -1));
            }
            i = 0;
            if (menudemoselect == i) {
                alpha = on;
            } else {
                alpha = off;
            }
            c1 = GetChild(((MenuArchive *)menudemo[0])->joints[2], 0, i, 0, -1, -1);
            c2 = GetChild(((MenuArchive *)menudemo[0])->joints[2], 0, i, 0, 0, -1);
            sPutFontRect(menudemoselstr1, c1, c2, (GXColor){alpha, alpha, alpha, alpha}, (GXColor){0, 0, 0, 0}, 0, 2);
            i = 1;
            if (menudemoselect == i) {
                alpha = on;
            } else {
                alpha = off;
            }
            c1 = GetChild(((MenuArchive *)menudemo[0])->joints[2], 0, i, 0, -1, -1);
            c2 = GetChild(((MenuArchive *)menudemo[0])->joints[2], 0, i, 0, 0, -1);
            sPutFontRect(menudemoselstr2, c1, c2, (GXColor){alpha, alpha, alpha, alpha}, (GXColor){0, 0, 0, 0}, 0, 2);
        }
    }
}

void menu_sDispMissionDemoMsgCursor(void)
{
    s32 a = 0;
    HSD_JObj *child = 0;

    if (menudemocur != 0 && menudemokeywait != 0 && menudemocharain != 0) {
        child = GetChild(((MenuArchive *)menudemo[0])->joints[1], 0, -1, -1, -1, -1);
        if (menudemocur == 1) {
            SetAnimArc2((MenuArchive *)menudemo[0], 1, 0);
            menudemocur = 2;
        }
        if (menudemocur == 2)
            jobjAnim(((MenuArchive *)menudemo[0])->joints[1]);
        jobjDispAll(child);
    }
}

void menu_sDispMissionDemoMsgArea(void)
{
    register HSD_JObj *end = 0;
    HSD_JObj *start = 0;

#ifdef ZOIDS_PORT64
    port_gx_set_vn_layout(PORT_GX_VN_DIALOG_FRAME);
#endif
    jobjDispAll(GetChild(((MenuArchive *)menudemo[0])->joints[0], 0, 1, (s8)IveSave[0].country - 1, -1, -1));
    jobjDisp(GetChild(((MenuArchive *)menudemo[0])->joints[0], 0, -1, -1, -1, -1));
    jobjDispAll(GetChild(((MenuArchive *)menudemo[0])->joints[0], 0, 0, -1, -1, -1));
#ifdef ZOIDS_PORT64
    port_gx_set_vn_layout(PORT_GX_VN_FOREGROUND);
#endif
    if (menudemocharain == 1 && menudispwinstr[0] != 0) {
        start = GetChild(((MenuArchive *)menudemo[0])->joints[0], 0, 0, 0, -1, -1);
        end = GetChild(((MenuArchive *)menudemo[0])->joints[0], 0, 0, 2, 0, -1);
        sPutFontRect(menudispwinstr, start, end, (GXColor){255, 255, 255, 255}, (GXColor){0, 0, 0, 0}, 0, 2);
    }
}

void menu_sDispMissionDemoBack(void)
{
    register s32 dead = 0;

    if (menudemobg != -1)
        jobjDispAll(GetChild(((MenuArchive *)menudemo[3])->joints[0], 0, menudemobg, -1, -1, -1));
}

s16 menuDemoSelectMenu(s16 cur)
{
    sPadAll();
    if (sPad1->field_4F || sPad1->field_53) {
        SeSelectB();
        return 0;
    }
    if (sPad1->field_50 || sPad1->field_54) {
        SeSelectB();
        return 1;
    }
    return cur;
}

void menu_MissionDemo(void)
{
    s32 ret = 0;

    menudemop = 0;
    menudemoC = 0;
    menudemocha[1] = -1;
    menudemocha[4] = -1;
    menudemofase[0] = -1;
    menudemofase[1] = -1;
    menudemomsg = -1;
    menudemobg = -1;
    menudemobgm = -1;
    menudemovno = -1;
    menudemokeywait = 0;
    menudemojmp = -1;
    menudemoselmsg[0] = -1;
    menudemoselmsg[1] = -1;
    menudemoseljmp[0] = -1;
    menudemoseljmp[1] = -1;
    menudemocur = 0;
    menudemoanmend[0] = 0;
    menudemoanmend[1] = 0;
    menudemocharain = 0;
    menudemoselect = -1;
    menudemoend = 0;
    menudispwinstr[0] = 0;
    strcpy(menudemoselstr1, "");
    strcpy(menudemoselstr2, "");
    menudemoselstr1[0] = 0;
    menudemoselstr2[0] = 0;
    TeaBgm(0x1E);
    TEA_AudioSeqVol(0, 0);
    menu_MissionDemoLoadScrFile(GameMode.map);
    menudemoselect = -1;
    OSReport("DemoLoadEnd\n");
    OSReport("DemoLoadEnd\n");
    OSReport("DemoLoadEnd\n");
    OSReport("DemoLoadEnd\n");
    OSReport("DemoLoadEnd\n");
    OSReport("DemoLoadEnd\n");
    OSReport("DemoLoadEnd\n");
    menudemoend = 1;
    menudemop = 0;
    menudemoC = 0;
    MenuDemoSkipFlag = 0;
    menu_MissionDemoScrPlay1();
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) {
        dspLoadF = 0;
        HSD_SetZSortMode(0, 0);
    }
#endif

    for (;;) {
        sPadAll();
        menu_sDispMissionDemo();
        if (sPad1->field_63 != 0) {
            if (MenuDemoSkipFlag == 1) {
                MenuDemoSkipFlag = 0;
            } else {
                MenuDemoSkipFlag = 1;
            }
        }
        if (MenuDemoSkipFlag == 1) {
            menudemokeywait = 0;
        }
        if (menudemokeywait == 1) {
            if (sPad1->pressed_a != 0) {
                SeRetDemo();
                if (menudemokeywait == 1 && menudemoanmend[0] == 1 && menudemoanmend[1] == 1) {
                    menudemop = menudemop + 1;
                    ret = menu_MissionDemoScrPlay1();
                    menudemoselect = -1;
                    if (ret == 0) {
                        break;
                    }
                }
            }
        } else {
            if (menudemoanmend[0] == 1 && menudemoanmend[1] == 1) {
                menudemop = menudemop + 1;
                ret = menu_MissionDemoScrPlay1();
                menudemoselect = -1;
                if (ret == 0) {
                    break;
                }
                printf("MissionDemo Loop----------------------------%d %d \n", MenuDemoSkipFlag, menudemokeywait);
            }
        }
    }
    TeaBgm(-1);
    menudemoend = 0;
    menu_sDispMissionDemo();
    HSD_VIWaitEFBFlush();
    OSReport("demo End\n");
}
#undef lit_8340
#define lit_8340 "DemoLoadEnd\n"
#undef lit_8341
#define lit_8341 "MissionDemo Loop----------------------------%d %d \n"
#undef lit_8342
#define lit_8342 "demo End\n"

s32 menu_MissionDemoScrPlay1(void)
{
    s32 start = 0;
    s32 end = 0;
    s16 mode = 0;
    s16 size = 0;
    s16 p = menudemop;

    mode = ((s16 (*)[11])Tea_demomsg)[menudemop][0];
    menudemokeywait = 0;
    menudemocur = 0;
    menudemoanmend[0] = 0;
    menudemoanmend[1] = 0;
    menudemoselect = -1;
    OSReport("demo no=%d mode=%d \n", menudemop, ((s16 (*)[11])Tea_demomsg)[menudemop][0]);
    switch (mode) {
    case -1:
        MenuDemoSkipFlag = 0;
        return 0;
    case -2:
        menudemoend = 1;
        MenuDemoSkipFlag = 0;
        memcpy(Tea_demomenu, ((s16 (*)[11])Tea_demomsg)[menudemop], 22);
        menudemoselmsg[0] = Tea_demomenu[1];
        menudemoseljmp[0] = Tea_demomenu[2];
        ttl_demomenumsgset(menudemoselmsg[0]);
        ((s16 *)&menudemoselflg)[0] = Tea_demomenu[3];
        ((s16 *)&menudemoseldat)[0] = Tea_demomenu[4];
        menudemoselmsg[1] = Tea_demomenu[6];
        menudemoseljmp[1] = Tea_demomenu[7];
        ((s16 *)&menudemoselflg)[1] = Tea_demomenu[8];
        ((s16 *)&menudemoseldat)[1] = Tea_demomenu[9];
        menudemoselect = -2;
        menudemoselect = 0;
        for (;;) {
            menudemoselect = menuDemoSelectMenu(menudemoselect);
            (void)p;
            menu_sDispMissionDemo();
            if (sPad1->pressed_a != 0) {
                if (menudemoselect == -2) {
                    SeBuzzerC();
                } else {
                    SeRet();
                    break;
                }
            }
        }
        if (((s16 *)&menudemoselflg)[menudemoselect] != -1) {
            ttl_demoflagset(((s16 *)&menudemoselflg)[menudemoselect], ((s16 *)&menudemoseldat)[menudemoselect]);
        }
        if (menudemoseljmp[menudemoselect] != -1) {
            menu_MissionDemoLoadScrFile(menudemoseljmp[menudemoselect]);
            printf("JMP Menu Set %d no=%d ------------\n", menudemoselect, menudemoseljmp[menudemoselect]);
            menudemoselect = -1;
            menudemop = -1;
            menudemokeywait = 0;
            menudemocur = 0;
            menudemoanmend[0] = 0;
            menudemoanmend[1] = 0;
            menu_MissionDemoScr_MenuAfter_SetMsg1();
            menudemoselect = -1;
            return 1;
        }
        menudemop = p;
        menudemoselect = -1;
        menudemokeywait = 0;
        return 1;
    case -3:
        MenuDemoSkipFlag = 0;
        memcpy(Tea_demomenu, ((s16 (*)[11])Tea_demomsg)[menudemop], 22);
        OSReport("FLAG JMP FL=%d JMP=%d D=%d\n", Tea_demomenu[3], Tea_demomenu[2], Tea_demomenu[4]);
        menudemoseljmp[0] = Tea_demomenu[2];
        ((s16 *)&menudemoselflg)[0] = Tea_demomenu[3];
        ((s16 *)&menudemoseldat)[0] = Tea_demomenu[4];
        if (((s16 *)&menudemoselflg)[0] != -1) {
            s16 flag = ((s16 *)&menudemoselflg)[0];
            s32 flag_value;
#ifdef ZOIDS_PORT64
            if (PORT_IS_VS3 && flag >= 100) {
                // VS3: unsure: out-of-range script flags have no corresponding host save field.
                flag_value = flag - 100 < 50 ? (s8)IveSaveFlag.system_flags[flag - 100] : 0;
            } else if (PORT_IS_VS3 && flag >= 50) {
                flag_value = 0;
            } else
#endif
                flag_value = (s8)IveSave[0].system_flags[flag];
            if (flag_value == ((s16 *)&menudemoseldat)[0]) {
                OSReport("FLAG JMP --OK\n");
                if (menudemoseljmp[0] != -1) {
                    menu_MissionDemoLoadScrFile(menudemoseljmp[0]);
                    menudemoselect = -1;
                    menudemop = -1;
                    menudemokeywait = 0;
                    menudemocur = 0;
                    menudemoanmend[0] = 0;
                    menudemoanmend[1] = 0;
                    menu_MissionDemoScr_MenuAfter_SetMsg1();
                    return 1;
                }
            }
        }
        menudemop = p;
        menudemokeywait = 0;
        menudemoanmend[0] = 1;
        menudemoanmend[1] = 1;
        return 1;
    case -4:
        memcpy(Tea_demomenu, ((s16 (*)[11])Tea_demomsg)[menudemop], 22);
        OSReport(lit_8178, Tea_demomenu[3], Tea_demomenu[4]);
        ((s16 *)&menudemoselflg)[0] = Tea_demomenu[3];
        ((s16 *)&menudemoseldat)[0] = Tea_demomenu[4];
        if (((s16 *)&menudemoselflg)[0] != -1) {
            ttl_demoflagset(((s16 *)&menudemoselflg)[0], ((s16 *)&menudemoseldat)[0]);
        }
        menudemop = p;
        menudemokeywait = 0;
        menudemoanmend[0] = 1;
        menudemoanmend[1] = 1;
        return 1;
    default:
        menudemoend = 1;
        menudemoC = menudemop;
        OSReport("\x90l\x95\xa8\x83`\x83" "F\x83\x93\x83W \x8d\xb6:%d \x89" "E:%d \n", ((s16 (*)[11])Tea_demomsg)[menudemop][2], ((s16 (*)[11])Tea_demomsg)[menudemop][4]);
        if (((s16 (*)[11])Tea_demomsg)[menudemop][2] == -1) {
            ((s16 (*)[11])Tea_demomsg)[menudemop][2] = 2;
        }
        if (menudemofase[0] != ((s16 (*)[11])Tea_demomsg)[menudemop][2]) {
            menudemocha[1] = ((s16 (*)[11])Tea_demomsg)[menudemop][2];
            if (menudemocha[1] == -1) {
                menudemocha[1] = 2;
            }
            menudemocha[0] = 1;
            menudemocharain = 0;
        }
        if (((s16 (*)[11])Tea_demomsg)[menudemop][4] == -1) {
            ((s16 (*)[11])Tea_demomsg)[menudemop][4] = 2;
        }
        if (menudemofase[1] != ((s16 (*)[11])Tea_demomsg)[menudemop][4]) {
            menudemocha[4] = ((s16 (*)[11])Tea_demomsg)[menudemop][4];
            if (menudemocha[4] == -1) {
                menudemocha[4] = 2;
            }
            menudemocha[3] = 1;
            menudemocharain = 0;
        }
        menudemobg = ((s16 (*)[11])Tea_demomsg)[menudemop][5];
#ifdef ZOIDS_PORT64
        if (PORT_IS_VS3 && !PORT_IS_BL_CAMPAIGN) {
            s16 bg = menudemobg;
            menudemobg = bg % 100;
            // VS3: unsure: VI gamma is at HSD_VIData+0x44 in the VS3 layout.
            if (bg / 100 == 0) *(s32 *)((u8 *)&HSD_VIData + 0x44) = 0;
            if (bg / 100 == 1) *(s32 *)((u8 *)&HSD_VIData + 0x44) = 2;
        }
#endif
        if (((s16 (*)[11])Tea_demomsg)[menudemop][6] == -2 || menudemomsg == ((s16 (*)[11])Tea_demomsg)[menudemop][6]) {
            menudemokeywait = 0;
            menudemocharain = 1;
            menudemocur = 0;
        } else {
            menudemomsg = ((s16 (*)[11])Tea_demomsg)[menudemop][6];
            if (((s16 (*)[11])Tea_demomsg)[menudemop][6] != -1) {
                menudemokeywait = 1;
                menudemocur = 1;
                size = read_mission_demo_text(menudemomsg, menudispwinstr, sizeof(menudispwinstr), start, end);
                printf("no=%d [%d] fadr=%d nextadr=%d size=%d rdsize=%d %s\n", menudemomsg, ((s16 (*)[11])Tea_demomsg)[menudemop][6], start, end, end - start, size, menudispwinstr);
            } else {
                menudemokeywait = 0;
                menudemocur = 0;
            }
        }
        if (((s16 (*)[11])Tea_demomsg)[menudemop][7] == -2) {
            if (((s16 (*)[11])Tea_demomsg)[menudemop][7] < 1000) {
                menudemobgm = ((s16 (*)[11])Tea_demomsg)[menudemop][7];
            } else if (((s16 (*)[11])Tea_demomsg)[menudemop][7] - 1000 != -1) {
                TEA_SeOn(((s16 (*)[11])Tea_demomsg)[menudemop][7] - 1000, 0.0f, 0.0f);
            }
        } else {
            if (((s16 (*)[11])Tea_demomsg)[menudemop][7] < 1000) {
                menudemobgm = ((s16 (*)[11])Tea_demomsg)[menudemop][7];
                TeaBgm(menudemobgm);
                TEA_AudioSeqVol(TEA_BGMVOL, 1);
            } else if (((s16 (*)[11])Tea_demomsg)[menudemop][7] - 1000 != -1) {
                TEA_SeOn(((s16 (*)[11])Tea_demomsg)[menudemop][7] - 1000, 0.0f, 0.0f);
            }
        }
        menudemovno = ((s16 (*)[11])Tea_demomsg)[menudemop][8];
        (void)(menudemovno + 1);
        (void)(menudemovno + 1);
        (void)(menudemop + 1);
        (void)(menudemovno + 1);
        (void)(menudemovno + 1);
        return 1;
    }
}
#undef lit_8408
#define lit_8408 "demo no=%d mode=%d \n"
#undef lit_8409
#define lit_8409 "JMP Menu Set %d no=%d ------------\n"
#undef lit_8410
#define lit_8410 "FLAG JMP FL=%d JMP=%d D=%d\n"
#undef lit_8411
#define lit_8411 "FLAG JMP --OK\n"
#undef lit_8412
#define lit_8412 "\x90l\x95\xa8\x83`\x83" "F\x83\x93\x83W \x8d\xb6:%d \x89" "E:%d \n"
#undef lit_8413
#define lit_8413 "no=%d [%d] fadr=%d nextadr=%d size=%d rdsize=%d %s\n"

#ifdef ZOIDS_PORT64
static int demo_script_is_be(const u8 *buf, s32 length)
{
    s32 rows = length / 22;
    s32 limit = rows < 32 ? rows : 32;
    s32 be_votes = 0;
    s32 le_votes = 0;
    for (s32 i = 0; i < limit; ++i) {
        const u16 *w = (const u16 *)(buf + i * 22);
        s16 le0 = (s16)w[0];
        s16 be0 = (s16)__builtin_bswap16(w[0]);
        if (le0 != be0) {
            int le_ok = (le0 >= -4 && le0 <= 200);
            int be_ok = (be0 >= -4 && be0 <= 200);
            if (be_ok && !le_ok) be_votes += 2;
            else if (le_ok && !be_ok) le_votes += 2;
        }
        s16 le6 = (s16)w[6];
        s16 be6 = (s16)__builtin_bswap16(w[6]);
        if (le6 != be6) {
            int le_ok = (le6 >= -2 && le6 < 4000);
            int be_ok = (be6 >= -2 && be6 < 4000);
            if (be_ok && !le_ok) be_votes += 1;
            else if (le_ok && !be_ok) le_votes += 1;
        }
    }
    return be_votes > le_votes;
}
#endif

void menu_MissionDemoLoadScrFile(s16 no)
{
    s16 dead = 0;
    char path[80];
    void *data;

#ifdef ZOIDS_PORT64
    if (PORT_IS_BL_CAMPAIGN)
        sprintf(path, "etc/demo_US/demo_%03d.bin", no);
    else
#endif
        sprintf(path, "etc/demo/demo_%03d.bin", no);
#ifdef ZOIDS_PORT64
    { /* port64: most files are shorter than 0x898 (one 22-byte record); copy what the file has
         and clear the rest instead of reading past the end of the buffer */
        s32 length = 0;
        data = sReadFileLenU(path, 0, &length);
        s32 capacity = PORT_IS_VS3 ? 0x1130 : 0x898;
        for (s32 k = 0; k < capacity; k++)
            Tea_demomsg[k] = 0;
        if (data != 0) {
            s32 copied = length < capacity ? length : capacity;
            memcpy(Tea_demomsg, data, copied);
            if (demo_script_is_be(Tea_demomsg, copied)) {
                u16 *words = (u16 *)Tea_demomsg;
                s32 nwords = copied / 2;
                for (s32 k = 0; k < nwords; ++k)
                    words[k] = __builtin_bswap16(words[k]);
            }
        }
    }
#else
    data = sReadFileU(path, 0);
    memcpy(Tea_demomsg, data, 0x898);
#endif
    free(data);
    OSReport("=========================================================\n%s", path);
    menudemop = 0;
    menudemocha[1] = -1;
    menudemocha[4] = -1;
    GameMode.map = no;
    IveSave[0].stage = no;
    if (no != 100)
        rdMapInfo(1, no);
    printf("_MissionDemoMsg_Read_End__----------------------_____\n");
}
#undef lit_8417
#define lit_8417 "etc/demo/demo_%03d.bin"
#undef lit_8418
#define lit_8418 "=========================================================\n%s"
#undef lit_8419
#define lit_8419 "_MissionDemoMsg_Read_End__----------------------_____\n"

s32 menu_MissionDemoScr_MenuAfter_SetMsg1(void)
{
    s32 start = 0;
    s32 end = 0;
    s16 mode = 0;
    s16 size = 0;
    s16 p = menudemop;

    menudemop = 0;
    mode = ((s16 (*)[11])Tea_demomsg)[menudemop][0];
    menudemokeywait = 0;
    menudemocur = 0;
    menudemoanmend[0] = 0;
    menudemoanmend[1] = 0;
    menudemoselect = 0;
    OSReport("demoMegReSet no=%d mode=%d \n", menudemop, ((s16 (*)[11])Tea_demomsg)[menudemop][0]);
    switch (mode) {
    case -1:
        MenuDemoSkipFlag = 0;
        return 0;
    case -2:
    case -3:
        menudemoanmend[0] = 1;
        menudemoanmend[1] = 1;
        break;
    case -4:
        memcpy(Tea_demomenu, ((s16 (*)[11])Tea_demomsg)[menudemop], 22);
        OSReport(lit_8178, Tea_demomenu[3], Tea_demomenu[4]);
        ((s16 *)&menudemoselflg)[0] = Tea_demomenu[3];
        ((s16 *)&menudemoseldat)[0] = Tea_demomenu[4];
        if (((s16 *)&menudemoselflg)[0] != -1) {
            ttl_demoflagset(((s16 *)&menudemoselflg)[0], ((s16 *)&menudemoseldat)[0]);
        }
        menudemop = p;
        menudemokeywait = 0;
        menudemoanmend[0] = 1;
        menudemoanmend[1] = 1;
        return 1;
    default:
        menudemoend = 1;
        menudemoC = menudemop;
        OSReport("\x90l\x95\xa8\x83`\x83" "F\x83\x93\x83W \x8d\xb6:%d \x89" "E:%d \n", ((s16 (*)[11])Tea_demomsg)[menudemop][2], ((s16 (*)[11])Tea_demomsg)[menudemop][4]);
        if (((s16 (*)[11])Tea_demomsg)[menudemop][2] == -1) {
            ((s16 (*)[11])Tea_demomsg)[menudemop][2] = 2;
        }
        if (menudemofase[0] != ((s16 (*)[11])Tea_demomsg)[menudemop][2]) {
            menudemocha[1] = ((s16 (*)[11])Tea_demomsg)[menudemop][2];
            if (menudemocha[1] == -1) {
                menudemocha[1] = 2;
            }
            menudemocha[0] = 1;
            menudemocharain = 0;
        }
        if (((s16 (*)[11])Tea_demomsg)[menudemop][4] == -1) {
            ((s16 (*)[11])Tea_demomsg)[menudemop][4] = 2;
        }
        if (menudemofase[1] != ((s16 (*)[11])Tea_demomsg)[menudemop][4]) {
            menudemocha[4] = ((s16 (*)[11])Tea_demomsg)[menudemop][4];
            if (menudemocha[4] == -1) {
                menudemocha[4] = 2;
            }
            menudemocha[3] = 1;
            menudemocharain = 0;
        }
        menudemobg = ((s16 (*)[11])Tea_demomsg)[menudemop][5];
#ifdef ZOIDS_PORT64
        if (PORT_IS_VS3 && !PORT_IS_BL_CAMPAIGN) {
            s16 bg = menudemobg;
            menudemobg = bg % 100;
            // VS3: unsure: VI gamma is at HSD_VIData+0x44 in the VS3 layout.
            if (bg / 100 == 0) *(s32 *)((u8 *)&HSD_VIData + 0x44) = 0;
            if (bg / 100 == 1) *(s32 *)((u8 *)&HSD_VIData + 0x44) = 2;
        }
#endif
        if (((s16 (*)[11])Tea_demomsg)[menudemop][6] == -2 || menudemomsg == ((s16 (*)[11])Tea_demomsg)[menudemop][6]) {
            menudemokeywait = 0;
            menudemocharain = 1;
            menudemocur = 0;
        } else {
            menudemomsg = ((s16 (*)[11])Tea_demomsg)[menudemop][6];
            if (((s16 (*)[11])Tea_demomsg)[menudemop][6] != -1) {
                menudemokeywait = 1;
                menudemocur = 1;
                size = read_mission_demo_text(menudemomsg, menudispwinstr, sizeof(menudispwinstr), start, end);
                printf("no=%d [%d] fadr=%d nextadr=%d size=%d rdsize=%d %s\n", menudemomsg, ((s16 (*)[11])Tea_demomsg)[menudemop][6], start, end, end - start, size, menudispwinstr);
            } else {
                menudemokeywait = 0;
                menudemocur = 0;
            }
        }
        if (((s16 (*)[11])Tea_demomsg)[menudemop][7] == -2) {
            if (((s16 (*)[11])Tea_demomsg)[menudemop][7] < 1000) {
                menudemobgm = ((s16 (*)[11])Tea_demomsg)[menudemop][7];
            } else if (((s16 (*)[11])Tea_demomsg)[menudemop][7] - 1000 != -1) {
                TEA_SeOn(((s16 (*)[11])Tea_demomsg)[menudemop][7] - 1000, 0.0f, 0.0f);
            }
        } else {
            if (((s16 (*)[11])Tea_demomsg)[menudemop][7] < 1000) {
                menudemobgm = ((s16 (*)[11])Tea_demomsg)[menudemop][7];
                TeaBgm(menudemobgm);
                TEA_AudioSeqVol(TEA_BGMVOL, 1);
            } else if (((s16 (*)[11])Tea_demomsg)[menudemop][7] - 1000 != -1) {
                TEA_SeOn(((s16 (*)[11])Tea_demomsg)[menudemop][7] - 1000, 0.0f, 0.0f);
            }
        }
        mode = (menudemovno = ((s16 (*)[11])Tea_demomsg)[menudemop][8]) + 1;
        (void)(start + 1);
        (void)(menudemop + 1);
        break;
    }
    return 1;
}
#undef lit_8466
#define lit_8466 "demoMegReSet no=%d mode=%d \n"
}
