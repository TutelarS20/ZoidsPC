#pragma readonly_strings on
#include "game_text.h"
#include "model_archive.h"

#define NULL 0
#define JOBJ_MTX_INDEP_SRT 0x02000000
#define JOBJ_USER_DEF_MTX 0x800000
#define JOBJ_MTX_DIRTY 0x40

extern void sGlobal2Local(HSD_JObj *joint);
extern void HSD_JObjSetMtxDirtySub(HSD_JObj *joint);
extern void __assert(const char *file, u32 line, const char *condition);

static inline s32 HSD_JObjMtxIsDirty(HSD_JObj *jobj)
{
    jobj ? (void)0 : __assert("jobj.h", 605, "jobj");
    return !(jobj->flags & JOBJ_USER_DEF_MTX) && (jobj->flags & JOBJ_MTX_DIRTY);
}

static inline void HSD_JObjSetMtxDirty(HSD_JObj *jobj)
{
    if (jobj != 0 && !HSD_JObjMtxIsDirty(jobj))
        HSD_JObjSetMtxDirtySub(jobj);
}

extern HSD_JObj *GetChild(HSD_JObj *joint, s32 a, s32 b, s32 c, s32 d, s32 e);
extern void jobjDisp(HSD_JObj *joint);

#ifdef ZOIDS_PORT64
#include "cobj.h"
#include "dobj.h"
#include "jobj.h"
#include "../../port/src/port_ui_game.h"
#include "../../port/src/localization.h"

static void measure_glyph(HSD_JObj *sample, struct PortTextRect *r)
{
    r->x0=r->y0=1e30f;
    r->x1=r->y1=-1e30f;
    port_gx_text_state(r,0);
    port_gx_text_probe(r);
    HSD_JObjDispDObj(sample,0,7,0);
    port_gx_text_probe(0);
    r->height=r->leading=r->y1-r->y0;
    HSD_DObj *d=sample->display_object;
    const HSD_Material *m=d && d->mobj ? d->mobj->mat : 0;
    if (m) {
        unsigned a=m->alpha<=0?0:m->alpha>=1?255:(unsigned)(255*m->alpha);
        r->rgba=((u32)m->diffuse.r<<24)|((u32)m->diffuse.g<<16)|((u32)m->diffuse.b<<8)|a;
        r->shadow_rgba=a;
    } else {
        r->rgba=0xffffffffu;
        r->shadow_rgba=255;
    }
}

extern void jobjCopyPos(HSD_JObj *, HSD_JObj *);

int port_text_model_digit(HSD_JObj *glyph, HSD_JObj *reference, int digit)
{
    if (!port_text_enabled() || !glyph || !reference || digit<0 || digit>9 ||
        !HSD_CObjGetCurrent()) return 0;
    struct PortTextRect r = {0};
    if (reference!=glyph) jobjCopyPos(glyph,reference);
    measure_glyph(reference,&r);
    r.font=0;
    r.mode=1;
    char text[]={(char)('0'+digit),0};
    return port_text_collect(&r,text);
}
/* The native VS name slots have a fixed width, even for custom names. */
static f32 vs_label_scale = 1.0f;
void port_vs_label(HSD_JObj *joint, char *text, int columns)
{
    int length = 0;
    while (text[length]) ++length;
    vs_label_scale = length > columns ? (f32)columns / length : 1.0f;
    putAscJobj(joint, 0, text);
    vs_label_scale = 1.0f;
}

static int collect_model_text(Vec3 *p, s32 font, char *text, f32 spacing,
                              HSD_JObj *root, s32 right, f32 *total, f32 *advance)
{
    HSD_CObj *camera = HSD_CObjGetCurrent();
    struct PortTextRect r = {0};
    f32 view[3][4], unused, x0, x1;
    if (!camera || !*text) return 0;
    *total = *advance = 0;
    f32 reserve=0, digit_width=0;
    for (char d='0'; d<='9'; ++d) {
        s32 glyph=getAscNum1(d);
        if (glyph>=0 && glyph<ASC_GLYPH_MAX && ascH[font][glyph]>digit_width)
            digit_width=ascH[font][glyph];
    }
    for (char *scan=text; *scan; ++scan) {
        if ((u8)*scan < 32 || (u8)*scan > 126) return 0;
        const s32 glyph=getAscNum(scan);
        if (glyph>=0 && glyph<ASC_GLYPH_MAX) {
            if (GetChild(root,0,glyph,-1,-1,-1)) {
                *advance += ascH[font][glyph];
                *total += ascH[font][glyph];
                if (*scan>='0' && *scan<='9') reserve+=digit_width-ascH[font][glyph];
            }
            *total += spacing;
        }
    }
    char reference[]="H";
    int index=getAscNum(reference);
    HSD_JObj *sample=index>=0?GetChild(root,0,index,-1,-1,-1):0;
    if (!sample) return 0;
    HSD_CObjGetViewingMtx(camera,view);
    f32 width=getAscH_sp(font,text,spacing)+reserve;
    if (width<=0) width=ascH[font][index];
    char *visible=text;
    while (*visible==' ') ++visible;
    int numeric=0;
    for (const char *c=visible; *c; ++c) {
        if (*c>='0' && *c<='9') numeric=1;
        else if (*c!='-' && *c!='+' && *c!='.') {
            numeric=0;
            break;
        }
    }
    // Many native columns use "%4d" rather than the right-aligned entry
    // point. Their spaces reserve digit cells, not Orbitron space widths.
    const int space=getAscNum1(' ');
    const f32 indent=!right && !numeric && space>=0 ? (visible-text)*ascH[font][space] : 0;
    if (!port_gx_text_point(view,p->x+(right?-width:indent),p->y,p->z,&x0,&unused) ||
        !port_gx_text_point(view,p->x+(right?0:width),p->y,p->z,&x1,&unused))
        return 0;
    sample->matrix[0][3]=p->x;
    sample->matrix[1][3]=p->y;
    sample->matrix[2][3]=p->z;
    sGlobal2Local(sample);
    HSD_JObjSetMtxDirty(sample);
    measure_glyph(sample,&r);
    r.x0=x0;
    r.x1=x0+(x1-x0)*vs_label_scale;
    r.font=font;
    r.mode=right || (numeric && (font==4 || visible!=text))?2:0;
    char label[96];
    const char *localized = !numeric && (font == 0 || font == 2 || font == 4)
        ? port_model_label(visible, label, sizeof label) : visible;
    return port_text_collect(&r, localized);
}
#endif

f32 putAscLR_sp(Vec3 *position, s32 font, char *text, s32 right_align, f32 spacing)
{
    ModelArchive *archive;
    HSD_JObj *root;
    HSD_JObj *child;
    f32 width;
    f32 total;
    s32 glyph;
    s32 i;

    if (font < 0 || font >= ASC_FONT_COUNT)
        return 0.0f;
    archive = ascFile[font];
    if (archive == 0)
        return 0.0f;
    root = archive->models[0];
    if (root == 0)
        return 0.0f;
#ifdef ZOIDS_PORT64
    f32 advance;
    if (port_text_enabled() && collect_model_text(position,font,text,spacing,root,right_align,&total,&advance)) {
        position->x += advance - (right_align ? getAscH_sp(font,text,spacing) : 0);
        return total;
    }
#endif
    if (right_align != 0) {
        width = getAscH_sp(font, text, spacing);
        position->x -= width;
    }
#ifdef ZOIDS_PORT64
    /* A label is one element, even though the game displays a separate joint per glyph. */
    int group=port_native_text_begin();
#endif
    total = 0.0f;
    while (*text != 0) {
        glyph = getAscNum(text);
        if (glyph >= ASC_GLYPH_MAX)
            glyph = -1;
        if (glyph != -1) {
            width = ascH[font][glyph];
            child = GetChild(root, 0, glyph, -1, -1, -1);
            if (child != 0) {
                for (i = 0; i < 3; i++)
                    child->matrix[i][3] = *(f32 *)((u8 *)position + 4 * i);
                sGlobal2Local(child);
                HSD_JObjSetMtxDirty(child);
#ifdef ZOIDS_PORT64
                if (vs_label_scale != 1.0f) {
                    f32 old_scale = child->scale.x;
                    child->scale.x *= vs_label_scale;
                    jobjDisp(child);
                    child->scale.x = old_scale;
                    HSD_JObjSetMtxDirty(child);
                    width *= vs_label_scale;
                } else
#endif
                    jobjDisp(child);
                total += width;
                position->x += width;
            }
            total += spacing;
        }
        if (isKanji(*text))
            text += 2;
        else
            text += 1;
    }
#ifdef ZOIDS_PORT64
    port_native_text_end(group);
#endif
    return total;
}
