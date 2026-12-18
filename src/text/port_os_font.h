#ifndef ZOIDS_PORT_OS_FONT_H
#define ZOIDS_PORT_OS_FONT_H

/* String-level bridge for the three Nintendo font-sheet emitters. Native
   widths are still measured by OSGetFontTexture, even in TTF mode. */
#include "os_font.h"
#include "../../port/src/port_ui_game.h"
#include "../../port/src/localization.h"

static int port_os_font_collect(char *text, f32 x, f32 y, f32 z, f32 width_scale,
                                f32 glyph_height, f32 line_step, f32 char_gap,
                                f32 box_width, char newline, int mode,
                                f32 *last_width)
{
    if (!port_text_enabled() || !text || !*text) return 0;
    struct PortTextRect r = {0};
    char western[sizeof r.text];
    f32 line=0, widest=0;
    int lines=1, bytes=0;
    const char *translated = box_width>0 ? port_campaign_text(text) : 0;
    if (translated) {
        while (translated[bytes]) {
            if (bytes>=sizeof western-1) return 0;
            if (translated[bytes]=='\n') ++lines;
            western[bytes]=translated[bytes];
            ++bytes;
        }
    } else for (char *p=text; *p;) {
        if (bytes>=sizeof western-1) return 0;
        if (*p==newline) {
            ++lines;
            line=0;
            western[bytes++]='\n';
            ++p;
        } else if (*p=='\r' || *p=='\n') {
            ++p;
        } else {
            void *image;
            s32 s,t,width;
            if ((u8)*p>126 && box_width>0) {
                port_disc_text(western, sizeof western, text, 1023);
                bytes=0;
                lines=1;
                while (western[bytes]) {
                    if (western[bytes++]=='\n') ++lines;
                }
                break;
            }
            if ((u8)*p<32 || (u8)*p>126) return 0;
            western[bytes++]=*p;
            p=OSGetFontTexture(p,&image,&s,&t,&width);
            line+=width*width_scale+char_gap;
            if (line>widest) widest=line;
        }
    }
    western[bytes]=0;
    const char *body = western;
    if (box_width > 0 && port_is_story_line(text)) {
        body = port_story_body(western);
        if (body != western) --lines;
    }
    f32 bottom, next, unused;
    if (!port_gx_text_point(0,x,y,z,&r.x0,&r.y0) ||
        !port_gx_text_point(0,x+(box_width>0?box_width:widest),y,z,&r.x1,&unused) ||
        !port_gx_text_point(0,x,y-glyph_height,z,&unused,&bottom) ||
        !port_gx_text_point(0,x,y+line_step,z,&unused,&next))
        return 0;
    r.height=bottom-r.y0;
    r.leading=next-r.y0;
    r.y1=r.y0+(lines-1)*r.leading+r.height;
    r.mode=translated && port_is_story_line(text) ? PORT_TEXT_STORY : mode;
    r.font=PORT_FONT_BODY;
    port_gx_text_state(&r,1);
    if (!port_text_collect(&r,body)) return 0;
    if (last_width) *last_width=line;
    return 1;
}
#endif
