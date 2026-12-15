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

typedef struct HSD_JObj HSD_JObj;
/* the inline JObj accessors below used GameCube word offsets (flags at word 5, rotation at
   7, scale at 11, translation at 14); the 64-bit HSD_JObj is laid out differently */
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

extern void testbitsetmenu_zoid(void);
extern void sPutString2(char *text, s32 x, s32 y, s32 z, GXColor color, GXColor shadow, s32 a, s32 b);
extern s32 Tea_atoi(char *text);
extern s32 testnumedit(s32 x, s32 y, s32 value);
extern void ttlMenuOption(void);

void ttlMenuOption(void) {}
#pragma force_active on
static const char lit_796[7] = "\x92\xe9\x8d\x91\x8cR";
#pragma force_active off

void testbitsetmenu_zoid(void)
{
    char buf[0x50];
    s32 d2 = 0;
    s32 d1 = 0;
    s32 base = 150;
    s32 y = base;
    s32 page = 0;
    s32 i = 0;
    s32 cursor = 0;
    s32 x = -240;
    s32 sel = 0;
    s32 d0 = 0;

    menuCursor = 0;
    menuParticles = 0;
    OSReport("MenuZoidBattle\n");
    while (1) {
        sPadAll();
        if (sPad3->field_5C != 0) {
            if (page < 5) {
                page++;
            }
        }
        if (sPad3->field_5B != 0) {
            if (page > 0) {
                page--;
            }
        }
        if (sPad3->field_4F != 0) {
            cursor--;
        }
        if (sPad3->field_50 != 0) {
            cursor++;
        }
        if (cursor < 0) {
            cursor = 9;
        }
        if (cursor > 9) {
            cursor = 0;
        }
        if (sPad3->field_5E != 0) {
            break;
        }
        if (sPad3->pressed_a != 0) {
            sel = testnumedit(x, -150, sel);
        }
        for (i = 0; i < 10; i++) {
            y = base - 24 * i;
            sPutString2(buf, x, y, -450, (GXColor){255, 255, 255, 255}, (GXColor){255, 255, 255, 0}, 0, 2);
        }
        {
            sPutString2("\x81\xa8", x - 40, base - 24 * cursor, -450, (GXColor){255, 255, 255, 255}, (GXColor){0, 255, 255, 55}, 0, 2);
        }
        if (page != 5) {
            sPutString2("R:\x8e\x9f\x82\xd6", 160, -150, -450, (GXColor){255, 255, 255, 255}, (GXColor){0, 0, 0, 0}, 0, 2);
        }
        if (page != 0) {
            sPutString2("L:\x91O\x82\xd6", -300, -150, -450, (GXColor){255, 255, 255, 255}, (GXColor){0, 0, 0, 0}, 0, 2);
        }
        debugmenudraw();
    }
}
#undef lit_844
#define lit_844 "\xff\xff\xff"
#undef lit_888
#define lit_888 "MenuZoidBattle\n"
#undef lit_889
#define lit_889 "\x81\xa8"
#undef lit_890
#define lit_890 "R:\x8e\x9f\x82\xd6"
#undef lit_891
#define lit_891 "L:\x91O\x82\xd6"

s32 Tea_atoi(char *text)
{
    s32 i = 0;
    register s8 digit = 0;
    s32 tmp = 0;
    s32 len = 6;
    s32 value = 0;
    s32 scale[6] = { 1, 10, 100, 1000, 10000, 100000 };

    for (i = 0; i < len; i++) {
        digit = text[len - 1 - i] - '0';
        if (digit == 10)
            digit = 0;
        tmp = digit * scale[i];
        value += tmp;
    }
    return value;
}
#pragma force_active on
static const char lit_1010[21] = "PARTS SET %d max=%d\n";
#pragma force_active off

s32 testnumedit(s32 x, s32 y, s32 value)
{
    char text[20];
    s32 unused = 0;
    s8 digit = 0;
    s32 cursor = 0;
    s32 len = 6;
    s32 number = value;

    while (1) {
        sprintf(text, "%06d", number);
        sPadAll();
        if (sPad3->field_51)
            cursor--;
        if (sPad3->field_52)
            cursor++;
        if (cursor > len - 1)
            cursor = 0;
        if (cursor < 0)
            cursor = len - 1;
        digit = text[cursor] - '0';
        if (sPad3->field_4F)
            digit++;
        if (sPad3->field_50)
            digit--;
        if (digit < 1)
            digit = 10;
        if (digit > 10)
            digit = 1;
        text[cursor] = digit + '0';
        number = Tea_atoi(text);
        if (sPad3->field_5E)
            return value;
        if (sPad3->pressed_a)
            return number;
        sprintf(text, "%06d", number);
        sPutString2(text, x, y, -450, (GXColor){ 255, 255, 255, 255 }, (GXColor){ 255, 255, 255, 0 }, 0, 2);
        sPutString2("\x81\xab", x + cursor * 13 - 4, y + 20, -450, (GXColor){ 255, 255, 255, 255 },
                    (GXColor){ 0, 255, 255, 0 }, 0, 2);
        debugmenudraw();
        digit = digit;
    }
}
#undef lit_927
#define lit_927 "\xff\xff\xff"
#undef lit_946
#define lit_946 "%06d"
#undef lit_947
#define lit_947 "\x81\xab"

}
