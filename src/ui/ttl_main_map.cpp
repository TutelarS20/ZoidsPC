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
#ifdef ZOIDS_PORT64
#include "../../port/src/net_zoids_preview.h"
#include "../../port/game/ttl_battle_preview_names.h"
#endif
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
#ifdef ZOIDS_PORT64
#include "../../port/src/net_zoids_campaign.h"
#endif

#define lit_462 "menu/battle_menu/detail.dat"
#define lit_500 "menu/picture/sz%03d.dat"

void menufnc_MapInfo(s32 mode, s32 map)
{
    char text[0x100];
    u8 flags[0x20];
    MenuArchive *ptrs[30];
    s32 sel = 0;
    s32 prev = -1;
    MenuArchive *arc = 0;
    s32 i;
    s32 dir;
    s32 zoid;
    s8 *info;

#ifdef ZOIDS_PORT64
    const GameSaveRecord &roster = zoids_campaign_native_records()[0];
    if (PORT_IS_VS3) dspLoadF = 0;
#else
    const GameSaveRecord &roster = IveSave[0];
#endif
    for (i = 0; i < 0x1E; i++) {
        flags[i] = 0;
        ptrs[i] = 0;
    }
    info = (s8 *)rdMapInfo(mode, map);
    if (info == NULL) {
        putErr("map info error");
        OSReport("map info error\n");
        info = (s8 *)rdMapInfo(mode, map = 0x63);
    }
    sprintf(text, "menu/battle_menu/farm/%s.dat", info);
    arc = (MenuArchive *)LoadArc2(text);
    for (i = 0; i < 0x11; i++) {
        if (*(info + 0x150 + i * 0x24C) != 0) {
            sprintf(text, "menu/picture/%s.dat", info + i * 0x24C + 0x150);
            ptrs[i] = (MenuArchive *)LoadArc2(text);
        } else {
            zoid = -1;
            if (*(s32 *)(info + i * 0x24C + 0x14C) == 4) {
                if (roster.field_1602 < 0) {
                    *(info + 0x240 + i * 0x24C) = 0;
                } else {
                    zoid = roster.field_15FA;
                }
                if (roster.field_1602 == 0x39) {
                    *(info + 0x240 + i * 0x24C) = 0;
                }
            }
            if (*(s32 *)(info + i * 0x24C + 0x14C) == 3) {
                zoid = roster.field_15F4;
            }
            if (zoid != -1) {
                sprintf(text, lit_500, zoid);
                OSReport("zoid =%s %d \n", text, zoid);
                ptrs[i] = (MenuArchive *)LoadArc2(text);
            }
        }
    }
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) {
        // VS3: unsure: param2+0x2ad4 is the stage id; use the port's current map.
        StgLoad_vs3(GameMode.map);
    }
#endif
    OSReport("part = %d \n", IveSave[0].field_1602);
    for (;;) {
        dir = 0;
        if (*(info + 0x240 + sel * 0x24C) == 0) {
            dir = 1;
        }
        if (sPad1->field_58 != 0) {
            dir = 1;
        }
        if (sPad1->field_57 != 0) {
            dir = -1;
        }
        if (sPad1->field_5A != 0) {
            dir = 0;
            sel = 0;
        }
        if (sPad1->field_59 != 0) {
            dir = 1;
            sel = 0;
        }
        for (;;) {
            sel = sel + dir;
            if (sel < 0) {
                sel = 0x10;
            }
            if (sel > 0x10) {
                sel = 0;
            }
            if (*(info + 0x240 + sel * 0x24C) != 0) {
                break;
            }
            if (dir == 0) {
                dir = 1;
            }
        }
        menu_sDispBattleMapInfo((u8 *)info, flags, sel, prev, arc, ptrs);
        if (prev != sel && prev != -1) {
            SeSelectB();
        }
        prev = sel;
        sPadAll();
#ifdef ZOIDS_PORT64
        if (zoids_campaign_native_active()) {
            zoids_campaign_tick();
            if (zoids_lobby_state() != ZOIDS_STATE_LOBBY) break;
        }
#endif
        if (sPad1->field_5E != 0) {
            sel = 0;
        }
        if (sPad1->pressed_a == 0) {
            continue;
        }
        if (sel != 0) {
            continue;
        }
        SeRet();
        break;
    }
    for (i = 0; i < 0x1E; i++) {
        if (ptrs[i] != 0) {
            PurgeArc2(ptrs[i]);
        }
        ptrs[i] = 0;
    }
    if (arc != 0) {
        PurgeArc2(arc);
    }
}
#undef lit_7285
#define lit_7285 "map info error"
#undef lit_7286
#define lit_7286 "map info error\n"
#undef lit_7287
#define lit_7287 "menu/battle_menu/farm/%s.dat"
#undef lit_7288
#define lit_7288 "menu/picture/%s.dat"
#undef lit_7289
#define lit_7289 "zoid =%s %d \n"
#undef lit_7290
#define lit_7290 "part = %d \n"

void menufncZoidBattle_MapInfo(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { menufncZoidBattle_MapInfo_vs3(); return; }
#endif
    OSReport("=================================\n stage=%d , stage2=%d \n=======================================\n", GameMode.map, GameMode.field_24);
    menufnc_MapInfo(0, GameMode.field_24 + GameMode.map * 3);
}
#undef lit_7292
#define lit_7292 "=================================\n stage=%d , stage2=%d \n=======================================\n"

void menufncZoidMission_MapInfo(void)
{
    menufnc_MapInfo(1, GameMode.map);
}

void loadMapInfo(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { loadMapInfo_vs3(); return; }
#endif
    s32 over;
    s32 mode;
    s32 map;

    if (GameMode.game_type == 1) {
        mode = 0;
        over = GameMode.field_24;
        if (over < 0)
            over = 0;
        if (over > 2)
            over = 2;
        if (GameMode.field_24 != over)
            OSReport("mg  stage*3 + stage2  stage2 over(0,1,2)  is %d \n", GameMode.field_24);
        GameMode.field_24 = over;
        map = GameMode.field_24 + GameMode.map * 3;
    } else {
        mode = 1;
        map = GameMode.map;
    }
    if (GameMode.map != 100)
        rdMapInfo(mode, map);
}
#undef lit_7306
#define lit_7306 "mg  stage*3 + stage2  stage2 over(0,1,2)  is %d \n"
#pragma force_active on
const f32 lit_7328[1] = { 1.0f };
#pragma force_active off

void menu_sDispBattleNextYokok2(void *data, MenuArchive *archive)
{
    s32 a = 0;
    s32 b = 0;
    s32 c = 0;
    GXColor white = {255, 255, 255, 255};
    GXColor black = {0, 0, 0, 0};

    if (data != 0 && archive != 0) {
        GXInvalidateVtxCache();
        GXInvalidateTexAll();
        HSD_SetZSortMode(1, 1);
        HSD_SetZSortMode(1, 1);
        HSD_SetZSortMode(0, 0);
        if (HSD_CObjSetCurrent(archive->cobj) != 0) {
            BL_MENU_CAMERA("briefing");
            HSD_LObjSetCurrentAll(archive->lobj);
            HSD_LObjSetupInit(archive->cobj);
#ifdef ZOIDS_PORT64
            if (PORT_IS_VS3) port_gx_set_edge_fill(1);
#endif
#ifdef ZOIDS_PORT64
            if (PORT_IS_VS3)
                port_battle_preview_draw(archive->joints[0], enemyChara[0], enemyChara[1]);
            else
#endif
                jobjDispAll(archive->joints[0]);
#ifdef ZOIDS_PORT64
            port_gx_set_edge_fill(0);
#endif
            HSD_CObjEndCurrent();
            GXSetCullMode(2);
        }
        HSD_EndRender();
        debugmenudraw();
        vsyncN++;
    }
}

#ifdef ZOIDS_PORT64
#endif
void yokoku2_impl(s32 table, s32 vs3, s32 map, s32 battle)
{
    char buf[0xC8];
    MenuArchive *archive;
    u8 *ent;
    void *mapinfo;
    s32 res;
    s32 i;
    s32 phase;
    s32 timer;
    s32 state;

    state = 0;
    mapinfo = rdMapInfo(0, table);
    sPadAll();
    if (mapinfo != NULL) {
        i = 0;
        phase = 0;
        for (; i < 0x11; i++) {
            if (phase == 2) {
                break;
            }
            ent = (u8 *)mapinfo + 0x12c + i * 0x24c;
            if (*(s32 *)(ent + 0x20) != 1) {
                continue;
            }
            if (*(s8 *)(ent + 0xbc) == 0) {
                continue;
            }
            if ((s32)ent[0x111] == 1) {
                continue;
            }
            enemyChara[phase] = *(s8 *)(ent + 0x110);
            enemyZoid[phase] = *(s32 *)(ent + 0xc0);
            *(s32 *)&((ZoidState *)&((ZoidStateV2 *)Zoid)[phase + 6])->field_0000[0x24] = enemyChara[phase];
            *(s32 *)&((ZoidState *)&((ZoidStateV2 *)Zoid)[phase + 6])->field_0000[0x20] = enemyZoid[phase];
            ((ZoidState *)&((ZoidStateV2 *)Zoid)[phase + 6])->joint = (struct HSD_JObj *)1;
            zdVoiceScript((ZoidState *)&((ZoidStateV2 *)Zoid)[phase + 6]);
            ((ZoidState *)&((ZoidStateV2 *)Zoid)[phase + 6])->joint = 0;
            phase++;
        }
        sprintf(buf, (char *)tst999, table);
        archive = (MenuArchive *)LoadArc2(buf);
        if (archive == 0) {
            sprintf(buf, (char *)tst999, 0);
            archive = (MenuArchive *)LoadArc2(buf);
        }
        if (archive != 0) {
            SetAnimArc2(archive, 0, state);
            jobjAnim(archive->joints[0]);
        }
        GXInvalidateVtxCache();
        GXInvalidateTexAll();
        HSD_SetZSortMode(0, 0);
        HSD_StateInvalidate(-1);
        HSD_SetZSortMode(0, 0);
        gRefresh();
        timer = 0;
        while (1) {
#ifdef ZOIDS_PORT64
            if (!archive || !zoids_preview_pump()) break;
#endif
            menu_sDispBattleNextYokok2(mapinfo, archive);
            sPadAll();
            if (archive == 0) {
                continue;
            }
            if (state == 4) {
                timer++;
                if (sPad1->field_5E != 0) {
                    break;
                }
                if (sPad1->pressed_a != 0) {
                    break;
                }
                if (timer > 0xb4) {
                    break;
                }
            }
            if (jobjAnim(archive->joints[0]) == 0) {
                continue;
            }
            if (state == 4) {
                continue;
            }
            state++;
            timer = 0;
            SetAnimArc2(archive, 0, state);
            switch (state) {
            case 1:
            case 2:
                break;
            case 3: {
                if (yokoSeTBL != 0) {
                    SeOn(((u16 *)yokoSeTBL)[vs3 ? battle + (map + 1) * 10 : table]);
                } else {
                    SeOn(7);
                }
                void *snd = ((ZoidState *)&((ZoidStateV2 *)Zoid)[6])->field_0028;
                if (snd != 0) {
                    VoiceEntry *voice = (VoiceEntry *)binB(snd, 0x63);
                    if (voice != 0) {
                        res = zdVoiceScriptCalc(voice, (ZoidState *)&((ZoidStateV2 *)Zoid)[6], 7, 0);
                        if (res != -1) {
                            camVoiceNow(*(s32 *)&((ZoidState *)&((ZoidStateV2 *)Zoid)[6])->field_0000[0x24], res);
                        }
                    }
                }
                break;
            }
            default:
                break;
            }
            jobjAnim(archive->joints[0]);
        }
        if (yokoSeTBL != 0) {
            SeOn(((u16 *)yokoSeTBL)[vs3 ? 0 : 36]);
        } else {
            SeOn(0x1d);
        }
        if (archive != 0) {
            PurgeArc2(archive);
        }
    }
}
void yokoku2(s32 table)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { yokoku2_vs3(table, GameMode.map, GameMode.field_24); return; }
#endif
    yokoku2_impl(table, 0, 0, 0);
}
void ttlMenu_sDispBattleNextYokok(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ttlMenu_sDispBattleNextYokok_vs3(); return; }
#endif
    gRefresh();
    gClear();
    sPadAll();
    sPad1->pressed_a = 0;
    enemyChara[0] = -1;
    enemyChara[1] = -1;
    enemyZoid[0] = -1;
    enemyZoid[1] = -1;
    ((ZoidState *)&((ZoidStateV2 *)Zoid)[6])->field_0028 = NULL;
    ((ZoidState *)&((ZoidStateV2 *)Zoid)[7])->field_0028 = NULL;
    yokoSeTBL = sReadFileU("menu/yokoku/se_yokoku.tbl", 0);
    yokoku2(GameMode.field_24 + GameMode.map * 3);
    if (yokoSeTBL != 0)
        free(yokoSeTBL);
    free(((ZoidState *)&((ZoidStateV2 *)Zoid)[6])->field_0028);
    free(((ZoidState *)&((ZoidStateV2 *)Zoid)[7])->field_0028);
    gRefresh();
    gClear();
    OSReport("end . battle yokok \n");
}
#undef lit_7432
#define lit_7432 "menu/yokoku/se_yokoku.tbl"
#undef lit_7433
#define lit_7433 "end . battle yokok \n"
namespace { extern const u32 lit_8467[1]; }
namespace { extern const f32 lit_8468[1]; }

s32 menu_sDispMissionHokyu(u8 *info, MenuArchive *arc, s32 done)
{
    s32 unused = 0;
    GXColor white = *(GXColor *)lit_8467;
    GXColor clear = *(GXColor *)lit_8468;
    HSD_JObj *j21;
    HSD_JObj *source;
    s32 cat;
    s32 cnt;
    s32 i;
    HSD_JObj *j28;
    s32 kind;
    s32 rank;
    register HSD_JObj *j30;
    register s32 idx;

    if (info == 0) {
        return 1;
    }
    if (menu1p == 0) {
        return 1;
    }
    j21 = arc->joints[5];
    HSD_SetZSortMode(1, 1);
    HSD_SetZSortMode(1, 1);
    if (HSD_CObjSetCurrent(((MenuArchive *)menu_back1p)->cobj) != 0) {
        HSD_LObjSetCurrentAll(((MenuArchive *)menu_back1p)->lobj);
        HSD_LObjSetupInit(((MenuArchive *)menu_back1p)->cobj);
        GXSetCullMode(2);
        menu_sDispBattleFarmBack();
        menu_sDispBattleFarmZoid();
        HSD_CObjEndCurrent();
        GXSetCullMode(2);
    }
    HSD_SetZSortMode(0, 0);
    if (HSD_CObjSetCurrent(((MenuArchive *)menu1p)->cobj) != 0) {
        BL_MENU_CAMERA("mission_supply");
        HSD_LObjSetCurrentAll(((MenuArchive *)menu1p)->lobj);
        HSD_LObjSetupInit(((MenuArchive *)menu1p)->cobj);
        GXSetCullMode(0);
        if (arc != 0) {
            if (jobjAnim(arc->joints[5]) != 0) {
                if (done != 0) {
                    if (anmN == 3) {
                        SetAnimArc2(arc, 5, 0);
                        anmN = 0;
                    } else {
                        SetAnimArc2(arc, 5, 3);
                        anmN = 3;
                    }
                } else {
                    SetAnimArc2(arc, 5, 2);
                    anmN = 2;
                }
            }
            if (anmN != 0) {
                jobjDispAll(arc->joints[5]);
                sMakeMatrix(j21);
                j28 = GetChild(j21, 0, 0, -1, -1, -1);
                putAscJobj(j28, 4, "SUPPLY LIST");
                j28 = GetChild(j21, 0, 1, -1, -1, -1);
                putAscJobj(j28, 4, "NEW PARTS");
                j28 = GetChild(j21, 0, 2, -1, -1, -1);
                putAscJobj(j28, 4, "NEW ZOIDS");
            }
            for (i = 0, cnt = 0; i < 2; i++) {
                idx = *(s32 *)(info + 0x2aac + i * 4);
                if (idx == -1) {
                    continue;
                }
                j30 = GetChild(((MenuArchive *)menu_zoidp[idx])->joints[0], 0, 1, -1, -1, -1);
                source = GetChild(j21, 0, 2, cnt, -1, -1);
                jobjCopyPos(source, j30);
                jobjDispAll(j30);
#ifdef ZOIDS_PORT64
                j30->matrix[0][3] += lit_7328[0];
#else
                *(f32 *)((u8 *)j30 + 0x50) += lit_7328[0];
#endif
                putAscJobj(j30, 0, Tea_zoiddat[idx].name);
                cnt++;
            }
            for (i = 0, cnt = 0; i < 8; i++) {
                if (cnt >= 8) {
                    break;
                }
                idx = *(s32 *)(info + 0x2ab4 + i * 4);
                if (idx > 0) {
                    j28 = ((MenuArchive *)menu1p)->joints[11];
                    source = GetChild(j21, 0, 1, cnt, -1, -1);
                    jobjCopyPos(source, j28);
                    (void)j28;
                    (void)j28;
                    sMakeMatrix(j28);
                    cat = Tea_partsdat[idx].category;
                    rank = Tea_partsdat[idx].rank;
                    kind = 1;
                    if (cat == 2) {
                        kind = 3;
                    }
                    if (cat == 3) {
                        kind = 4;
                    }
                    if (kind == 1 && rank > 16) {
#ifdef ZOIDS_PORT64
                        rank = PORT_IS_VS3 ? (rank > 19 ? 19 : rank) : 16;
#else
                        rank = 16;
#endif
                    }
                    if (kind == 3 && rank > 4) {
#ifdef ZOIDS_PORT64
                        rank = PORT_IS_VS3 ? (rank > 6 ? 6 : rank) : 4;
#else
                        rank = 4;
#endif
                    }
                    if (kind == 4 && rank > 8) {
                        rank = 8;
                    }
                    jobjDispAll(GetChild(j28, 0, kind, rank, -1, -1));
                    putAscJobj(GetChild(j28, 0, 2, -1, -1, -1), 2, Tea_partsdat[idx].short_name);
                    cnt++;
                }
            }
        }
        HSD_CObjEndCurrent();
        GXSetCullMode(2);
    }
    HSD_EndRender();
    debugmenudraw();
    vsyncN++;
    if (anmN == 0 && done != 0) {
        return 1;
    }
    return 0;
}
#undef lit_8525
#define lit_8525 "SUPPLY LIST"
#undef lit_8526
#define lit_8526 "NEW PARTS"
#undef lit_8527
#define lit_8527 "NEW ZOIDS"

void hokyuu(s32 map)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { hokyuu_vs3(map); return; }
#endif
    u8 *info;
    void *arc;
    s32 done;
    s32 ret;
    s32 i;
    s32 v;

    info = (u8 *)rdMapInfo(1, map);
    if (info == NULL)
        return;
    arc = LoadArc2((char *)lit_462);
    if (arc) {
        SetAnimArc2((MenuArchive *)arc, 5, 1);
        anmN = 1;
    }
    done = 0;
    SeOn(0x1d);
    do {
        ret = menu_sDispMissionHokyu(info, (MenuArchive *)arc, done);
        sPadAll();
        if (sPad1->field_5E)
            done = 1;
        if (sPad1->pressed_a)
            done = 1;
    } while (ret == 0);
    SeRet();
    if (arc != 0)
        PurgeArc2(arc);
    for (i = 0; i < 2; i++) {
        v = *(s32 *)(info + 0x2aac + i * 4);
        if (v != -1) {
            ttl_HaveAddZoid(0, (s16)v);
            ttl_HaveAddZoid(4, (s16)v);
        }
    }
    for (i = 0; i < 8; i++) {
        v = *(s32 *)(info + 0x2ab4 + i * 4);
        if (v > 0) {
            ttl_HaveAddParts(0, (s16)v);
            ttl_HaveAddParts(4, (s16)v);
        }
    }
    if (*(s16 *)IveSave[0].field_1CA0 == 0) {
        v = (s8)info[0x2ad9];
    } else {
        v = (s8)info[0x2ada];
        if (v > 0) {
            ttl_HaveAddHuman(0, (s16)v);
            ttl_HaveAddHuman(4, (s16)v);
        }
        v = (s8)info[0x2adb];
    }
    if (v > 0) {
        ttl_HaveAddHuman(0, (s16)v);
        ttl_HaveAddHuman(4, (s16)v);
    }
}
void ttlMenu_sDispMissionHokyu(void)
{
#ifdef ZOIDS_PORT64
    if (PORT_IS_VS3) { ttlMenu_sDispMissionHokyu_vs3(); return; }
#endif
    debug11();
    OSReport("hokyu start   --------\n");
    hokyuu(GameMode.map);
    OSReport("map no= %d\n", GameMode.map);
    gRefresh();
    gClear();
    debug11();
}
#undef lit_8567
#define lit_8567 "hokyu start   --------\n"
#undef lit_8568
#define lit_8568 "map no= %d\n"
#pragma force_active on
namespace { __declspec(section ".sdata2") extern const u32 lit_8467[1] = {
    0xFFFFFFFF, 
}; }
namespace { __declspec(section ".sdata2") extern const f32 lit_8468[1] = { 0.0f }; }
#pragma force_active off
}
