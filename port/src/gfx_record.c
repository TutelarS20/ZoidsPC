#include "gfx_record_internal.h"
#include "gfx_device_internal.h"
#include "gfx_draw_internal.h"

#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <float.h>
#include <stdio.h>
#include "config_file.h"
#include "gfx_tl_ref.h"
#include "port_menu_settings.h"

int efb_valid;
float clear_rgba[4] = {0, 0, 0, 1};

Copy copies[64];
unsigned ncopies;
/* ---- frame lists ------------------------------------------------------------------------- */
int batch_is_capture(const Batch *b) { return b->shadow_cascade >= 0 || b->env_face >= 0 || b->portrait; }

/* the frame's TEV configurations, each kept once in a row (consecutive draws share them) */
PortGfxTev *tevs;
unsigned ntevs;
static unsigned cap_tevs;

static unsigned tev_index(const PortGfxTev *t)
{
    static const PortGfxTev none = {.misc = {1, 7 | 7 << 3, 0, 0}};
    if (!t)
        t = &none;
    if (ntevs && !memcmp(&tevs[ntevs - 1], t, sizeof *t))
        return ntevs - 1;
    if (ntevs == cap_tevs) {
        cap_tevs = cap_tevs ? cap_tevs * 2 : 256;
        tevs = realloc(tevs, cap_tevs * sizeof *tevs);
        if (!tevs)
            port_fatal("gfx: out of memory for TEV states");
    }
    tevs[ntevs] = *t;
    return ntevs++;
}

PortGfxVertex *verts;
unsigned nverts;
static unsigned cap_verts;
PortGfxGpuVertex *raw_verts;
unsigned nraw_verts;
static unsigned cap_raw_verts;
unsigned raw_range_epoch = 1;

PortGfxXform *xforms;
unsigned nxforms, cap_xforms;
unsigned last_xform_gen;
static unsigned last_xform_index;
static unsigned long long *xform_keys;
static unsigned cap_xform_keys;
static unsigned long long *xform_sources;
static unsigned cap_xform_sources;
static unsigned char *xform_cuts;
static unsigned cap_xform_cuts;
struct RawOccurrence *raw_occurrence_table;
unsigned cap_raw_occurrence_table, nraw_occurrences;
Batch *batches;
unsigned nbatches;
static unsigned cap_batches;
/* Ghosts of particles dropped by the game's cull (port_gfx_particle_ghost).
   They are attached, in draw order, to the next recorded batch (or to the
   frame's tail) so that the half-resolution particle runs (>= 8 consecutive
   eligible batches) group exactly as if the particles had been drawn. */
unsigned ghost_head, ghost_run;
int ghost_break;
int ui_mark = -1;
struct PortTextRect ordered_text[TEXT_CAP];
unsigned text_at[TEXT_CAP], ntext, ui_text_mark;

void port_gfx_ui_mark(void)
{
    if (ui_mark < 0) {
        ui_mark = (int)nbatches;
        ui_text_mark = ntext;
    }
}

const char *menu_ui_owner;
int generic_on, generic_group, generic_sequence;
static int menu_panel_anchor=PORT_MENU_SCREEN_PASS;
extern void port_gx_flush(void);
static void flush_triangle(void);
const char *port_menu_ui_owner(void) { return menu_ui_owner; }

void port_gfx_set_menu_ui(const char *owner)
{
    if (!owner && !menu_ui_owner) return;
    port_gx_flush();
    flush_triangle();
    menu_ui_owner = owner;
    menu_panel_anchor = port_menu_panel_anchor(owner);
    const int terminal_overlay = owner && PORT_IS_VS3 && !port_ui_bm_off() && !strcmp(owner,"detail");
    generic_on = owner && port_menu_renderer_ready() && (!port_ui_panels_off() || terminal_overlay);
}

int batch_is_2d_ui(const Batch *b, unsigned i, unsigned split)
{
    return !batch_is_capture(b) && (b->explicit_menu_ui || (i >= split && !b->perspective));
}

void port_gx_set_clear(unsigned char r, unsigned char g, unsigned char b, unsigned char a)
{
    clear_rgba[0] = r / 255.0f;
    clear_rgba[1] = g / 255.0f;
    clear_rgba[2] = b / 255.0f;
    clear_rgba[3] = a / 255.0f;
}

/* pipeline key: class (0 triangles, 1 lines, 2 points), cull, z test/func/write, blend, masks */
static unsigned state_key(int cls, const PortGfxState *s)
{
    unsigned zt = s->z_compare ? 1 : 0, zw = s->z_compare && s->z_update ? 1 : 0;
    unsigned bm = s->blend_mode & 3;
    unsigned src = bm == 1 ? s->blend_src & 7 : 0, dst = bm == 1 ? s->blend_dst & 7 : 0;
    unsigned cull = cls == 0 ? s->cull & 3 : 0;
    return (unsigned)cls | cull << 2 | zt << 4 | (s->z_func & 7) << 5 | zw << 8 | bm << 9 | src << 11 |
           dst << 14 | (s->color_update ? 1u : 0) << 17 | (s->alpha_update ? 1u : 0) << 18 |
           (s->shadow_cascade > 0 ? 1u << 23 : 0) | (s->env_face > 0 ? 1u << 25 : 0);
}

static PortGfxVertex *alloc_verts(unsigned n)
{
    if (nverts + n > cap_verts) {
        while (nverts + n > cap_verts)
            cap_verts = cap_verts ? cap_verts * 2 : 65536;
        verts = realloc(verts, cap_verts * sizeof *verts);
        if (!verts)
            port_fatal("gfx: out of memory for %u vertices", cap_verts);
    }
    PortGfxVertex *p = verts + nverts;
    nverts += n;
    return p;
}

/* Scoped probe of one DObj. Use the actual GX-projected vertices and generated
   texture coordinates: HSD has already applied the animated TObj matrix and
   loaded its active TLUT through port_gfx_texture (including replacements). */
struct PortPicture pictures[PIC_CAP];
int npictures;
struct PortShopBuy recorded_shop_buy;
void port_shop_buy_publish(const struct PortShopBuy *shop) { recorded_shop_buy = *shop; }
void port_shop_buy_fallback(const struct PortShopBuy *shop)
{
    if (!recorded_shop_buy.count) recorded_shop_buy = *shop;
    recorded_shop_buy.prompt = shop->prompt;
    recorded_shop_buy.inventory = shop->inventory;
}
struct PortSaveTerminal recorded_save_terminal;
void port_save_terminal_publish(const struct PortSaveTerminal *save) { recorded_save_terminal = *save; }
struct PortEntryHud recorded_entry_hud;
struct PortSettingZoids recorded_setting_zoids;
void port_setting_zoids_publish(const struct PortSettingZoids *list) { recorded_setting_zoids = *list; }
struct PortDetailHud recorded_detail_hud;
void port_entry_hud_publish(const struct PortEntryHud *entry) { recorded_entry_hud = *entry; }
void port_detail_hud_publish(int kind)
{
    recorded_detail_hud.kind = kind;
    recorded_detail_hud.count = 0;
    recorded_detail_hud.parameters_count = 0;
}
int port_detail_comment_publish(const struct PortDetailComment *comment)
{
    if (!recorded_detail_hud.kind || recorded_detail_hud.count >= 2)
        return 0;
    recorded_detail_hud.comments[recorded_detail_hud.count++] = *comment;
    return 1;
}
int port_detail_parameter_publish(const struct PortDetailParameter *parameter)
{
    if (!recorded_detail_hud.kind || recorded_detail_hud.parameters_count >= 9)
        return 0;
    recorded_detail_hud.parameters[recorded_detail_hud.parameters_count++] = *parameter;
    return 1;
}
static const char *scope_group, *scope_path;
static int scope_side, scope_layer, scope_index, saved_anchor;
static unsigned long long scope_portrait_hash;
struct PortPictureDebug picture_debug;
static PortGfxVertex pending_tri[6];
static PortGfxTev pending_tev;
static PortGfxState pending_state;
static int pending_prim;
int have_frame;
static int scope_parent=PIC_SUBTREE;
static float frame_box[4];
static struct {
    unsigned verts,batches,last_count,tevs;
    int pics,failed;
} checkpoint;
static void native_draw(int,const PortGfxVertex *,int,const PortGfxState *);
static void flush_triangle(void)
{
    if(!pending_prim) return;
    pending_prim=0;
    checkpoint.failed=1;
    ++scope_index;
}

void port_picture_scope(const char *group,const char *path,int anchor,int layer)
{
    flush_triangle();
    if(scope_group) {
        if(checkpoint.failed) {
            npictures=checkpoint.pics;
            int i=picture_debug.skipped++;
            if(i<10) snprintf(picture_debug.skipped_names[i],144,"%s/%s",scope_group,scope_path);
            /* Captures start in design space. If GX keeps this surface, move
               its native vertices to the same edge as the ImGui parent. */
            if(widen>1 && (scope_side==1 || scope_side==-1))
                for(unsigned k=checkpoint.batches;k<nbatches;k++) {
                    Batch *b=batches+k;
                    for(unsigned j=b->first;j<b->first+b->count;j++)
                        verts[j].pos[0]=(b->wide?verts[j].pos[0]:verts[j].pos[0]/widen)
                            +scope_side*(1-1/widen)*verts[j].pos[3];
                    b->wide=1;
                    if(have_frame && (scope_parent==PIC_HELP || scope_parent==PIC_ENTRY)) {
                        b->frame_side=scope_side;
                        memcpy(b->frame_clip,frame_box,sizeof frame_box);
                    }
                }
        } else {
            nverts=checkpoint.verts; nbatches=checkpoint.batches; ntevs=checkpoint.tevs;
            if(nbatches) batches[nbatches-1].count=checkpoint.last_count;
        }
        port_gx_exchange_anchor(saved_anchor);
    }
    if(group) {
        saved_anchor=port_gx_exchange_anchor(0);
        checkpoint.verts=nverts; checkpoint.batches=nbatches; checkpoint.tevs=ntevs;
        checkpoint.last_count=nbatches?batches[nbatches-1].count:0;
        checkpoint.pics=npictures; checkpoint.failed=0;
    }
    scope_group=group; scope_path=path; scope_side=anchor; scope_layer=layer; scope_index=0;
}
static int measuring_frame;
int pictures_occluded;
void port_picture_occlude(void)
{
    pictures_occluded = 1;
    int n=0;
    for (int i=0;i<npictures;++i)
        if (pictures[i].group == PIC_DETAIL ||
            (pictures[i].generic && !strcmp(pictures[i].owner,"detail")) ||
            (recorded_entry_hud.mode && (!strcmp(pictures[i].owner,"entry.pilot_preview") ||
             !strcmp(pictures[i].owner,"entry.player_preview") ||
             !strcmp(pictures[i].owner,"entry.partner_preview") ||
             !strcmp(pictures[i].owner,"entry.player_face") ||
             !strcmp(pictures[i].owner,"entry.partner_face"))) ||
            (recorded_shop_buy.count && !strcmp(pictures[i].owner,"shop.terminal_part")))
            pictures[n++]=pictures[i];
    npictures=n;
}
static int scope_row;
void port_picture_parent(int group,int row)
{
    scope_parent=group; scope_row=row;
    if(group==PIC_SUBTREE) have_frame=0;
}
void port_picture_portrait_hash(unsigned long long hash)
{
    flush_triangle();
    scope_portrait_hash = hash;
}
void port_picture_frame_begin(void) { measuring_frame = 1; have_frame = 0; }
void port_picture_frame_end(void) { measuring_frame = 0; }
void port_picture_frame_rect(float x,float y,float w,float h)
{
    frame_box[0]=x; frame_box[1]=y; frame_box[2]=x+w; frame_box[3]=y+h;
    have_frame=1;
}

/* Reduce the common HSD TEV programs (loads and modulations) to the
   ImGui fragment equation. A term is a byte times one texture channel,
   or just a byte. Never guess at an unsupported stage. */
typedef struct { int value, channel; } PicTerm;
static PicTerm pic_input(const PortGfxTev *t,unsigned arg,int c,unsigned order,
                         unsigned sel,const PortGfxVertex *v,PicTerm reg[4][4])
{
    if (c==3) {
        if (arg<4) return reg[arg][3];
        arg=(unsigned[]){8,10,14,15}[arg-4];
    }
    if (arg<8) return reg[arg/2][arg%2?3:c];
    if (arg<=11) {
        int tex=arg<10, ch=t->swap[(order>>(tex?14:12))&3][arg%2?3:c]&3;
        if (tex) return (PicTerm){255,((order>>4)&15)==15?-1:ch};
        unsigned ras=(order>>8)&3;
        return (PicTerm){ras<2?v->color[ras][ch]:0,-1};
    }
    int k=sel<8?(int[]){255,223,191,159,128,96,64,32}[sel]:
          sel>=16?t->konst[sel&3][(sel-16)/4]:
          sel>=12 && c!=3?t->konst[sel-12][c]:0;
    return (PicTerm){arg==12?255:arg==13?128:arg==14?k:0,-1};
}

static int picture_color(const PortGfxTev *t,const PortGfxVertex *v,int textured,int opaque,unsigned *color)
{
    PicTerm reg[4][4], out[4];
    for(int i=0;i<4;i++) for(int c=0;c<4;c++) reg[i][c]=(PicTerm){t->reg[i][c],-1};
    *color=0;
    for(unsigned i=0;i<t->misc[0];i++) {
        const unsigned *st=t->stage[i];
        for(int c=0;c<4;c++) {
            int alpha=c==3, step=alpha?3:4;
            unsigned bits=st[0]>>(alpha?16:0), op=(st[1]>>(alpha?8:0))&255;
            if(op&31) return 0;
            PicTerm in[4];
            for(int j=0;j<4;j++,bits>>=step)
                in[j]=pic_input(t,bits&((1u<<step)-1),c,st[2],(st[1]>>(alpha?21:16))&31,v,reg);
            PicTerm a=in[0],b=in[1],k=in[2],d=in[3],r;
            if(!k.value || (a.value==b.value && a.channel==b.channel)) r=a;
            else if(k.value==255 && k.channel<0) r=b;
            else if(!a.value && (k.channel<0 || b.channel<0))
                r=(PicTerm){(b.value*k.value+127)/255,b.channel<0?k.channel:b.channel};
            else return 0;
            if(!r.value) r=d;
            else if(d.value) return 0;
            out[c]=r;
        }
        for(int c=0;c<4;c++) reg[(st[1]>>(c==3?14:6))&3][c]=out[c];
    }
    for(int c=0;c<4;c++) {
        if(out[c].value && out[c].channel!=(textured?c:-1) &&
           !(c==3 && opaque && out[c].channel==-1)) return 0;
        *color|=(unsigned)SDL_clamp(out[c].value,0,255)<<(8*c);
    }
    return 1;
}

GfxTextureSamplerBinding sdl_tex_binding(unsigned binding)
{
    return gfx_tex_binding(binding);
}

static PortGfxGpuVertex *alloc_raw_verts(unsigned n)
{
    if (nraw_verts + n > cap_raw_verts) {
        while (nraw_verts + n > cap_raw_verts)
            cap_raw_verts = cap_raw_verts ? cap_raw_verts * 2 : 65536;
        raw_verts = realloc(raw_verts, cap_raw_verts * sizeof *raw_verts);
        if (!raw_verts)
            port_fatal("gfx: out of memory for %u raw vertices", cap_raw_verts);
    }
    PortGfxGpuVertex *p = raw_verts + nraw_verts;
    nraw_verts += n;
    return p;
}

static int capture_quad(int prim,const PortGfxVertex *v,int n,const PortGfxState *s)
{
    const PortGfxTev *t=s->tev;
    /* Setting's existing underlay scopes include opaque stencil glyphs and
       textured row art in the same surface. Keep the original TEV there. */
    const int setting_panel = PORT_IS_VS3 && scope_group &&
        (!strncmp(scope_group, "setting.inventory_", 18) ||
         !strncmp(scope_group, "setting.equipment_", 18) ||
         !strncmp(scope_group, "setting.unfold/", 15) ||
         (port_config_hud_palette() == PORT_HUD_PALETTE_BATTLE_LEGENDS &&
          (!strncmp(scope_group, "setting.tag/", 12) || !strncmp(scope_group, "setting.equipment/", 18))));
    const int stage_preview = scope_group && !strcmp(scope_group, "mapinfo.stage_preview");
    const int full_material=generic_group || setting_panel || stage_preview ||
        (!PORT_IS_VS3 && scope_group && !strncmp(scope_group,"setting.",8) &&
         (!strncmp(scope_group+8,"tag/",4) || !strncmp(scope_group+8,"equipment/",10) ||
          !strncmp(scope_group+8,"inventory/",10)));
    if (!t || !t->misc[0] || t->misc[0]>16 || (t->misc[2]&(full_material?7:0x107)) ||
        s->kind!=PORT_GFX_KIND_DEFAULT || !s->color_update ||
        (!full_material && s->blend_mode && !(s->blend_mode==1 && s->blend_src==4 && (s->blend_dst==5 || s->blend_dst==1))))
        return 0;
    unsigned ac=t->misc[1];
    /* Both compares must pass for all nonzero alpha values. These are the
       normal UI alpha tests (always, >0, !=0, >=0/1 or <=255). */
    int pass[2];
    for(int k=0;k<2;k++) {
        unsigned ref=(ac>>(8+8*k))&255, cmp=(ac>>(3*k))&7;
        pass[k]=cmp==7 || ((cmp==4 || cmp==5) && !ref) || (cmp==6 && ref<=1) ||
                (cmp==3 && ref==255);
    }
    if(!full_material && (((ac>>6)&3)==0 ? !(pass[0] && pass[1]) :
       ((ac>>6)&3)==1 ? !(pass[0] || pass[1]) : 1)) return 0;
    unsigned map=15,tc=0,channels=0;
    /* BL's mission help and shopkeeper use the same three-texture strip
       material. Reconstruct its independent UVs in the ImGui TEV shader. */
    int strip_uv=generic_group &&
        (!strcmp(menu_ui_owner,"mission_farm") || !strcmp(menu_ui_owner,"shop.footer")) &&
        prim==0x98 && n==4 && t->misc[0]==3 &&
        (t->stage[0][2]&255)==0 && (t->stage[1][2]&255)==0x11 && (t->stage[2][2]&255)==0x22;
    for(unsigned i=0;i<t->misc[0];i++) {
        unsigned ord=t->stage[i][2], m=(ord>>4)&15;
        if (full_material && ((ord>>8)&3)<2) channels |= 1u<<((ord>>8)&3);
        if(m==15) continue;
        if(strip_uv && i) continue;
        if(m>=8 || (ord&15)>=8 || (map!=15 && (map!=m || tc!=(ord&15)))) return 0;
        map=m; tc=ord&15;
    }
    int mesh=(full_material || scope_parent==PIC_ENTRY || (n>4 && prim!=0x90)) &&
             prim>=0x80 && prim<=0xa0 && n>=3 && n<=32;
    if(!mesh && !((n==4 && (prim==0x80 || prim==0x88 || prim==0x98 || prim==0xa0)) ||
         (n==6 && prim==0x90))) return 0;
    if(npictures==PIC_CAP) return 0;
    struct PortPicture p={0};
    if(strip_uv) for(int k=0;k<3;k++) {
        float q=v[0].tc[k][2];
        for(int i=1;i<4;i++) if(v[i].tc[k][2]!=q) return 0;
        if(!q) q=1;
        if(v[0].tc[k][0]!=v[1].tc[k][0] || v[2].tc[k][0]!=v[3].tc[k][0] ||
           v[0].tc[k][1]!=v[2].tc[k][1] || v[1].tc[k][1]!=v[3].tc[k][1]) return 0;
        p.mission_uv[k][0]=v[0].tc[k][0]/q;
        p.mission_uv[k][1]=v[0].tc[k][1]/q;
        p.mission_uv[k][2]=(v[2].tc[k][0]-v[0].tc[k][0])/q;
        p.mission_uv[k][3]=(v[1].tc[k][1]-v[0].tc[k][1])/q;
        if(k) {
            GfxTextureSamplerBinding bind=gfx_tex_binding(s->tex[k]);
            if(!s->tex[k] || !bind.texture) return 0;
            p.extra_texture[k-1]=bind.texture; p.extra_sampler[k-1]=bind.sampler;
        }
    }
    unsigned raster=channels==2;
    if(full_material) {
        p.tev=*t;
        if(channels==3) {
            int varies[2]={0,0}, distinct=0;
            for(int i=0;i<n;i++) {
                distinct |= memcmp(v[i].color[0],v[i].color[1],4)!=0;
                for(int j=0;j<2;j++) varies[j] |= memcmp(v[0].color[j],v[i].color[j],4)!=0;
            }
            if(distinct) {
                if(varies[0] && varies[1]) return 0;
                raster=varies[1];
                p.raster[0]=2-raster;
                memcpy(&p.raster[1],v[0].color[1-raster],4);
            }
        }
        p.blend_key=s->blend_mode==1 ? 1+(s->blend_src&7)*8+(s->blend_dst&7) :
                    s->blend_mode==3 ? 65 : 0;
    }
    if(map!=15) {
        GfxTextureSamplerBinding bind=gfx_tex_binding(s->tex[map]);
        if(!s->tex[map] || !bind.texture) return 0;
        p.texture=bind.texture; p.sampler=bind.sampler;
        if (!strip_uv) p.source_hash=gfx_tex_source_hash(s->tex[map]);
    }
    int corners=0, index[6], opaque=map==15 || gfx_tex_opaque(s->tex[map]);
    p.label_tint=0xffffffffu;
    if (p.source_hash) {
        unsigned tint;
        if (picture_color(t,v,1,1,&tint)) p.label_tint=tint;
    }
    float bounds[4]={0};
    for(int i=0;i<n;i++) {
        float w=v[i].pos[3], q=v[i].tc[tc][2];
        if(!(w>0) || (map!=15 && q!=v[0].tc[tc][2])) return 0;
        float x=720*(1+v[i].pos[0]/w*(s->wide?widen:1)), y=594*(1-v[i].pos[1]/w);
        float u=v[i].tc[tc][0]/(q?q:1), vv=v[i].tc[tc][1]/(q?q:1);
        if(strip_uv) { u=i>>1; vv=i&1; }
        unsigned col;
        if(full_material) {
            memcpy(&col,v[i].color[raster],4);
        } else if(!picture_color(t,v+i,map!=15,opaque,&col) ||
                  (!s->blend_mode && (!opaque || (col>>24)!=255))) return 0;
        if(mesh) {
            p.mesh[i][0]=x; p.mesh[i][1]=y; p.mesh[i][2]=u; p.mesh[i][3]=vv; p.mesh_color[i]=col;
            if(!i) { bounds[0]=bounds[2]=x; bounds[1]=bounds[3]=y; }
            bounds[0]=SDL_min(bounds[0],x); bounds[1]=SDL_min(bounds[1],y);
            bounds[2]=SDL_max(bounds[2],x); bounds[3]=SDL_max(bounds[3],y);
            continue;
        }
        int j=0;
        while(j<corners && (x!=p.xy[j][0] || y!=p.xy[j][1])) j++;
        index[i]=j;
        if(j<corners) {
            if(p.corner[j]!=col || u!=p.uv[j][0] || vv!=p.uv[j][1]) return 0;
        } else {
            if(corners==4) return 0;
            p.xy[j][0]=x; p.xy[j][1]=y; p.uv[j][0]=u; p.uv[j][1]=vv; p.corner[j]=col; corners++;
        }
    }
    if(mesh) {
        if(!full_material && map==15 && scope_parent==PIC_ENTRY) return 1; /* FARM name box supplies the backing. */
        p.vertices=n; p.primitive=prim; p.cull=s->cull;
        for(int i=0;i<4;i++) { p.xy[i][0]=bounds[(i&1)*2]; p.xy[i][1]=bounds[(i&2)+1]; }
    } else {
    if(corners!=4) return 0;
    int order[4]={0,1,2,3};
    if(prim==0x98) { order[0]=1; order[1]=3; order[2]=2; order[3]=0; }
    if(n==6) {
        int j=0;
        while(j<3 && (j==index[3] || j==index[4] || j==index[5])) j++;
        if(j==3 || index[3]==index[4] || index[4]==index[5] || index[3]==index[5]) return 0;
        order[0]=(j+2)%3; order[1]=j; order[2]=(j+1)%3; order[3]=3;
    }
    struct PortPicture original=p;
    float turn=0;
    for(int i=0;i<4;i++) {
        int j=order[i];
        const float *a=original.xy[j], *b=original.xy[order[(i+1)%4]], *c=original.xy[order[(i+2)%4]];
        float cross=(b[0]-a[0])*(c[1]-b[1])-(b[1]-a[1])*(c[0]-b[0]);
        if(!cross || (i && cross*turn<=0) || (cross>0 && s->cull==1) || (cross<0 && s->cull==2)) return 0;
        turn=cross;
        memcpy(p.xy[i],a,sizeof p.xy[i]);
        memcpy(p.uv[i],original.uv[j],sizeof p.uv[i]);
        p.corner[i]=original.corner[j];
    }
    }
    p.group=generic_group?PIC_SUBTREE:scope_parent; p.row=scope_row; p.side=scope_side; p.layer=scope_layer;
    // Pass the SETTING shader palette with the captured material so the
    // renderer doesn't have to classify the same menu owner a second time.
    if (setting_panel)
        p.raster[2] = port_config_hud_palette() == PORT_HUD_PALETTE_BATTLE_LEGENDS ? 2 : 3;
    p.portrait_hash=scope_portrait_hash;
    p.generic=generic_group;
    p.additive=s->blend_mode==1 && s->blend_dst==1;
    snprintf(p.owner,sizeof p.owner,"%s",scope_group);
    snprintf(p.name,sizeof p.name,"%s/%s/%d",scope_group,scope_path,scope_index);
    for(int k=0;k<2;k++) {
        p.clip[k]=s->scissor[k]*2.25f;
        p.clip[k+2]=p.clip[k]+s->scissor[k+2]*2.25f;
        if(p.group!=PIC_SUBTREE && have_frame) {
            p.clip[k]=SDL_max(p.clip[k],frame_box[k]);
            p.clip[k+2]=SDL_min(p.clip[k+2],frame_box[k+2]);
        }
    }
    if(generic_group || !pictures_occluded || p.group==PIC_DETAIL) pictures[npictures++]=p;
    return 1;
}

/* One outer display call = one transaction. Recursion and explicitly published pictures
   keep their existing owner. Immediate GX outside a subtree is one primitive group. */
static char generic_path[24];
static float generic_left, generic_right;
static int generic_layer(void)
{
    return !strcmp(menu_ui_owner,"title") || !strcmp(menu_ui_owner,"options") ||
           !strcmp(menu_ui_owner,"saveload") ||
           ((!strcmp(menu_ui_owner,"vs_setup") || !strcmp(menu_ui_owner,"vs_entry")) && ui_mark<0)
           ? PIC_BACKGROUND : PIC_OVERLAY;
}
int port_menu_capture_on(void) { return generic_on && !scope_group; }
int port_menu_capture_possible(void)
{
    return generic_on && !(scope_group && !generic_group) && gpu;
}
int port_menu_rigid_pass(void) {
    return port_menu_capture_on() && (!strcmp(menu_ui_owner,"detail") ||
           !strcmp(menu_ui_owner,"saveload.mission_slots") ||
           !strcmp(menu_ui_owner,"shop.footer") || !strcmp(menu_ui_owner,"shop.list") ||
           !strcmp(menu_ui_owner,"setting.zoid_list") || !strcmp(menu_ui_owner,"setting.summary"));
}

int port_menu_panel_anchor(const char *owner)
{
    if (!owner) return PORT_MENU_SCREEN_PASS;
    if (!strcmp(owner,"shop.list") || !strcmp(owner,"setting.zoid_list") ||
        !strcmp(owner,"setting.summary") || !strcmp(owner,"hud.order")) return -1;
    if (!strcmp(owner,"shop.preview")) return 1;
    if (!strcmp(owner,"shop.footer") || !strcmp(owner,"detail") ||
        !strcmp(owner,"saveload.mission_slots") || !strcmp(owner,"entry.roster")) return 0;
    return PORT_MENU_SCREEN_PASS;
}

static void begin_generic(void)
{
    generic_group=++generic_sequence;
    snprintf(generic_path,sizeof generic_path,"group%d",generic_group);
    generic_left=1e30f; generic_right=-1e30f;
}
static int generic_side(void)
{
    if (menu_panel_anchor!=PORT_MENU_SCREEN_PASS) return menu_panel_anchor;
    /* Compatibility for unpartitioned screen passes, not named panels. */
    float center=(generic_left+generic_right)*0.5f;
    return generic_right-generic_left>=1296 ? 0 : center<480 ? -1 : center>960 ? 1 : 0;
}
int port_menu_group_begin(void)
{
    if(!port_menu_capture_on()) return 0;
    port_gx_flush();
    begin_generic();
    port_picture_scope(menu_ui_owner,generic_path,0,generic_layer());
    return 1;
}
void port_menu_group_end(void)
{
    port_gx_flush();
    scope_side=generic_side();
    for(int i=checkpoint.pics;i<npictures;i++) pictures[i].side=scope_side;
    port_picture_scope(NULL,NULL,0,0);
    generic_group=0;
}

static const char *native_previous_owner;
static int native_previous_anchor, native_previous_generic;
int port_menu_native_text_begin(const char *owner, int side)
{
    if (scope_group) return 0;
    port_gx_flush();
    native_previous_owner=menu_ui_owner;
    native_previous_anchor=menu_panel_anchor;
    native_previous_generic=generic_on;
    menu_ui_owner=owner;
    menu_panel_anchor=side;
    generic_on=1;
    return port_menu_group_begin();
}

void port_menu_native_text_end(void)
{
    port_menu_group_end();
    menu_ui_owner=native_previous_owner;
    menu_panel_anchor=native_previous_anchor;
    generic_on=native_previous_generic;
}

int port_menu_capture_primitive(int prim,const PortGfxVertex *v,int n,const PortGfxState *s)
{
    if(!port_menu_capture_possible() || n<=0) return 0;
    int immediate=!scope_group, start=npictures;
    if(immediate) {
        begin_generic();
        scope_group=menu_ui_owner; scope_path=generic_path; scope_layer=generic_layer(); scope_index=0;
    }
    if(menu_panel_anchor==PORT_MENU_SCREEN_PASS) {
        for(int i=0;i<n;i++) if(v[i].pos[3]>0) {
            float x=720*(1+v[i].pos[0]/v[i].pos[3]);
            generic_left=SDL_min(generic_left,x); generic_right=SDL_max(generic_right,x);
        }
    }
    int ok=immediate || !checkpoint.failed;
    /* Split independent primitives at a topology boundary. Strips overlap by two
       vertices (even stride preserves winding); fan chunks repeat the hub. */
    prim &= 0xf8;
    for(int i=0;ok && i<n;) {
        int count=SDL_min(n-i,prim==0x90?30:32);
        PortGfxVertex fan[32];
        const PortGfxVertex *chunk=v+i;
        if(prim==0xa0 && i) {
            fan[0]=v[0]; memcpy(fan+1,chunk+1,(count-1)*sizeof *v); chunk=fan;
        }
        ok=prim<=0xa0 && count>=3 && capture_quad(prim,chunk,count,s);
        i+=count;
        if(i<n && (prim==0xa0 || prim==0x98)) i-=2;
        scope_index++;
    }
    if(immediate) {
        if(ok) for(int i=start;i<npictures;i++) pictures[i].side=generic_side();
        else {
            npictures=start;
            int i=picture_debug.skipped++;
            if(i<10) snprintf(picture_debug.skipped_names[i],144,"%s/%s",scope_group,scope_path);
        }
        scope_group=scope_path=NULL; generic_group=0;
    } else if(!ok) checkpoint.failed=1;
    return immediate && ok;
}
int port_menu_capture_rect(const struct PortTextRect *r)
{
    if(!port_menu_capture_on()) return 0;
    port_gx_flush();
    if(npictures==PIC_CAP) return 0;
    begin_generic();
    struct PortPicture *p=&pictures[npictures++];
    memset(p,0,sizeof *p);
    p->group=PIC_SUBTREE; p->generic=generic_group; p->layer=generic_layer(); p->rect=*r;
    generic_left=SDL_min(r->x0,r->x1); generic_right=SDL_max(r->x0,r->x1);
    p->side=generic_side(); p->row=0;
    for(int j=0;j<4;j++) {
        p->xy[j][0]=j&1?r->x1:r->x0;
        p->xy[j][1]=j&2?r->y1:r->y0;
    }
    snprintf(p->owner,sizeof p->owner,"%s",menu_ui_owner);
    snprintf(p->name,sizeof p->name,"%s/%s",menu_ui_owner,generic_path);
    generic_group=0;
    return 1;
}

int port_gfx_text_enqueue(const struct PortTextRect *r)
{
    extern int port_ordered_text_ready(void);
    if (!gpu || scope_group || ntext==TEXT_CAP || !port_ordered_text_ready()) return 0;
    port_gx_flush();
    ordered_text[ntext]=*r;
    text_at[ntext++]=nbatches;
    return 1;
}

void port_gfx_draw(int primitive, const PortGfxVertex *v, int count, const PortGfxState *state)
{
    if ((!gpu && (!port_renderer_vulkan() || !gfx_lock)) || count <= 0)
        return;
    if(generic_group) {
        native_draw(primitive,v,count,state); /* retained only if the subtree fails */
        return;
    }
    if(scope_group) {
        /* Keep the original batches until the last primitive of this DObj.
           A partial mesh, special pass or full picture buffer falls back
           atomically, including the tail of a previously merged batch. */
        native_draw(primitive,v,count,state);
        if(checkpoint.failed) return;
        int prim=primitive&0xf8;
        int tri=scope_parent!=PIC_ENTRY && count==3 && (prim==0x90 || prim==0x98 || prim==0xa0) && state->tev;
        if(pending_prim) {
            PortGfxState s=*state;
            s.tev=&pending_tev;
            if(tri && !memcmp(&s,&pending_state,sizeof s) && !memcmp(state->tev,&pending_tev,sizeof pending_tev)) {
                memcpy(pending_tri+3,v,3*sizeof *v);
                if(capture_quad(0x90,pending_tri,6,state)) {
                    pending_prim=0; scope_index++; return;
                }
            }
            flush_triangle();
        }
        if(tri) {
            pending_prim=prim; pending_state=*state; pending_tev=*state->tev;
            pending_state.tev=&pending_tev;
            memcpy(pending_tri,v,3*sizeof *v);
            return;
        }
        int stride=scope_parent==PIC_ENTRY?count:(prim==0x80 || prim==0x88)?
            (count<=32 && count%4==0?count:4):prim==0x90?6:count;
        int start=npictures, i=0;
        if(count%stride==0) for(;i<count;i+=stride) {
            if(!capture_quad(prim,v+i,stride,state)) break;
            scope_index++;
        }
        if(i==count) return;
        npictures=start;
        checkpoint.failed=1;
        return;
    }
    native_draw(primitive,v,count,state);
}

static void native_draw(int primitive,const PortGfxVertex *v,int count,const PortGfxState *state)
{
    if (measuring_frame) for (int i=0;i<count;++i) {
        float w = v[i].pos[3];
        if (w<=0) continue;
        float x=720*(1+v[i].pos[0]/w*(state->wide?widen:1)), y=594*(1-v[i].pos[1]/w);
        if (!have_frame) {
            frame_box[0]=frame_box[2]=x; frame_box[1]=frame_box[3]=y; have_frame=1;
        } else {
            frame_box[0]=SDL_min(frame_box[0],x); frame_box[1]=SDL_min(frame_box[1],y);
            frame_box[2]=SDL_max(frame_box[2],x); frame_box[3]=SDL_max(frame_box[3],y);
        }
    }
    int cls = primitive >= 0xB8 ? 2 : primitive >= 0xA8 ? 1 : 0;
    unsigned first = nverts, n = 0;
    PortGfxVertex *o;
    switch (primitive & 0xF8) {
    case 0x80: /* quads */
    case 0x88:
        o = alloc_verts((unsigned)(count / 4) * 6);
        for (int i = 0; i + 3 < count; i += 4) {
            o[n++] = v[i], o[n++] = v[i + 1], o[n++] = v[i + 2];
            o[n++] = v[i], o[n++] = v[i + 2], o[n++] = v[i + 3];
        }
        break;
    case 0x90: /* triangles */
        o = alloc_verts((unsigned)(count / 3) * 3);
        for (int i = 0; i + 2 < count; i += 3)
            o[n++] = v[i], o[n++] = v[i + 1], o[n++] = v[i + 2];
        break;
    case 0x98: /* triangle strip: every other triangle swaps to keep the winding */
        if (count < 3)
            return;
        o = alloc_verts((unsigned)(count - 2) * 3);
        for (int i = 2; i < count; i++) {
            if (i & 1)
                o[n++] = v[i - 1], o[n++] = v[i - 2], o[n++] = v[i];
            else
                o[n++] = v[i - 2], o[n++] = v[i - 1], o[n++] = v[i];
        }
        break;
    case 0xA0: /* fan */
        if (count < 3)
            return;
        o = alloc_verts((unsigned)(count - 2) * 3);
        for (int i = 2; i < count; i++)
            o[n++] = v[0], o[n++] = v[i - 1], o[n++] = v[i];
        break;
    case 0xA8: /* lines */
        o = alloc_verts((unsigned)(count / 2) * 2);
        for (int i = 0; i + 1 < count; i += 2)
            o[n++] = v[i], o[n++] = v[i + 1];
        break;
    case 0xB0: /* line strip */
        if (count < 2)
            return;
        o = alloc_verts((unsigned)(count - 1) * 2);
        for (int i = 1; i < count; i++)
            o[n++] = v[i - 1], o[n++] = v[i];
        break;
    default: /* points */
        o = alloc_verts((unsigned)count);
        for (int i = 0; i < count; i++)
            o[n++] = v[i];
        break;
    }
    nverts = first + n;
    stat_prims++;
    if (!n)
        return;
    if (debug_view)
        for (unsigned i = 0; i < n; i++)
            o[i].flags += 4;
    unsigned key = state_key(cls, state);
    unsigned long long geometry = 1469598103934665603ull;
    int reliable = 1;
    for (unsigned i = 0; i < n; i++) {
        reliable &= o[i].source != 0;
        geometry = (geometry ^ o[i].source) * 1099511628211ull;
    }
    geometry = (geometry ^ (unsigned)primitive) * 1099511628211ull;
    if (!reliable)
        geometry = 0;
    unsigned tev = tev_index(state->tev);
    PortPaintParams paint = {0};
    int paint_pack = -1;
    if (port_paint_gpu()) port_paint_snapshot(&paint, &paint_pack);
    Batch *b = nbatches && (int)nbatches != ui_mark && (!ntext || text_at[ntext-1]!=nbatches)
             ? &batches[nbatches - 1] : NULL;
    char owner[64]="";
    if (menu_ui_owner) {
        snprintf(owner, sizeof owner, "%s", menu_ui_owner);
    } else if(!state->perspective) {
        if(scope_group) snprintf(owner,sizeof owner,"%s",scope_group);
        else if(state->owner_root) snprintf(owner,sizeof owner,"HSD_JObj:%p",state->owner_root);
        else strcpy(owner,state->display_list?"GXCallDisplayList":"GXBegin");
    }
    if(scope_group && nbatches==checkpoint.batches) b=NULL;
    if (b && b->paint_pack == paint_pack && !memcmp(&b->paint, &paint, sizeof paint) &&
        !b->frame_side && b->key == key && !memcmp(b->scissor, state->scissor, sizeof b->scissor) && b->first + b->count == first &&
        !memcmp(b->tex, state->tex, sizeof b->tex) && b->layer == state->layer && b->kind == state->kind && b->wide == state->wide && b->tev == tev &&
         b->particle_bank == state->particle_bank && b->particle_group == state->particle_group && b->particle_pose == state->particle_pose &&
         b->particle_seed == state->particle_seed &&
         b->particle_effect == state->particle_effect &&
         b->perspective==state->perspective && b->shadow_cascade==state->shadow_cascade - 1 &&
         b->env_face == state->env_face - 1 && b->portrait == state->portrait &&
        b->explicit_menu_ui==(menu_ui_owner != NULL) &&
        b->interp_cut == state->interp_cut && !strcmp(b->owner,owner)) {
        b->count += n;
        b->geometry = b->geometry && geometry ? (b->geometry ^ geometry) * 1099511628211ull : 0;
        return;
    }
    if (nbatches == cap_batches) {
        cap_batches = cap_batches ? cap_batches * 2 : 1024;
        batches = realloc(batches, cap_batches * sizeof *batches);
        if (!batches)
            port_fatal("gfx: out of memory for batches");
    }
    b = &batches[nbatches++];
    b->ghost_head = ghost_head;
    b->ghost_run = ghost_run;
    b->ghost_break = (unsigned char) ghost_break;
    ghost_head = ghost_run = 0;
    ghost_break = 0;
    b->paint = paint;
    b->paint_pack = paint_pack;
    memset(b->paint_layers, 0, sizeof b->paint_layers);
    b->raw = 0;
    b->xform = 0;
    b->geometry = geometry;
    b->key = key;
    memcpy(b->scissor, state->scissor, sizeof b->scissor);
    b->first = first;
    b->count = n;
    memcpy(b->tex, state->tex, sizeof b->tex);
    b->tev = tev;
    b->layer = state->layer;
    b->kind = state->kind;
    b->wide = state->wide;
    b->perspective=state->perspective;
    b->explicit_menu_ui=menu_ui_owner != NULL;
    b->frame_side=0;
    strcpy(b->owner,owner);
    b->interp_cut = state->interp_cut;
    b->shadow_cascade = state->shadow_cascade - 1;
    b->env_face = state->env_face - 1;
    b->portrait = state->portrait;
    b->particle_bank = state->particle_bank;
    b->particle_group = state->particle_group;
    b->particle_pose = state->particle_pose;
    b->particle_seed = state->particle_seed;
    b->particle_effect = state->particle_effect;
}

void *grow(void *p, unsigned *cap, unsigned need, size_t size)
{
    if (need <= *cap)
        return p;
    unsigned c = *cap ? *cap : 256;
    while (c < need)
        c *= 2;
    p = realloc(p, (size_t)c * size);
    if (!p)
        port_fatal("gfx: out of memory (%u x %u bytes)", c, (unsigned)size);
    *cap = c;
    return p;
}

unsigned port_gfx_triangle_vertices(int primitive, unsigned count)
{
    switch (primitive & 0xf8) {
    case 0x80: case 0x88: return count / 4 * 6;
    case 0x90: return count / 3 * 3;
    case 0x98: case 0xa0: return count >= 3 ? (count - 2) * 3 : 0;
    default: return 0;
    }
}

void port_gfx_pack_triangles(int primitive, const PortGfxRawVertex *raw, int count, PortGfxGpuVertex *o)
{
    unsigned n = 0;
    switch (primitive & 0xf8) {
    case 0x80: case 0x88:
        for (int i = 0; i + 3 < count; i += 4) {
            unsigned ix[6] = {(unsigned)i, (unsigned)i + 1, (unsigned)i + 2,
                              (unsigned)i, (unsigned)i + 2, (unsigned)i + 3};
            for (unsigned j = 0; j < 6; j++) port_gfx_gpu_vertex(raw + ix[j], o + n++);
        }
        break;
    case 0x90:
        /* Copy every vertex of every complete triangle. The old
           i+2<count test uploaded two fewer vertices than cap; cached
           range replay then read the next primitive's first two
           vertices, fabricating long terrain-corner CSM triangles. */
        for (unsigned i = 0; i < (unsigned)(count / 3) * 3; i++)
            port_gfx_gpu_vertex(raw + i, o + n++);
        break;
    case 0x98:
        for (int i = 2; i < count; i++) {
            int a = i & 1 ? i - 1 : i - 2, b = i & 1 ? i - 2 : i - 1;
            port_gfx_gpu_vertex(raw + a, o + n++);
            port_gfx_gpu_vertex(raw + b, o + n++);
            port_gfx_gpu_vertex(raw + i, o + n++);
        }
        break;
    case 0xa0:
        for (int i = 2; i < count; i++) {
            port_gfx_gpu_vertex(raw, o + n++);
            port_gfx_gpu_vertex(raw + i - 1, o + n++);
            port_gfx_gpu_vertex(raw + i, o + n++);
        }
        break;
    }
}

static void record_raw_batch(unsigned first, unsigned n, const PortGfxState *state,
                             const PortGfxXform *xform, unsigned long long source, unsigned gen)
{
    unsigned xi;
    if (gen && gen == last_xform_gen) {
        xi = last_xform_index;
    } else {
        xi = nxforms++;
        xforms = grow(xforms, &cap_xforms, nxforms, sizeof *xforms);
        xforms[xi] = *xform;
        last_xform_gen = gen;
        last_xform_index = xi;
    }
    xform_keys = grow(xform_keys, &cap_xform_keys, nxforms, sizeof *xform_keys);
    xform_sources = grow(xform_sources, &cap_xform_sources, nxforms, sizeof *xform_sources);
    xform_cuts = grow(xform_cuts, &cap_xform_cuts, nxforms, sizeof *xform_cuts);
    unsigned occurrence = 0;
    if (source) {
        if (!cap_raw_occurrence_table ||
            (nraw_occurrences + 1) * 2 > cap_raw_occurrence_table) {
            unsigned old_cap = cap_raw_occurrence_table;
            unsigned new_cap = old_cap ? old_cap * 2 : 256;
            while ((nraw_occurrences + 1) * 2 > new_cap) new_cap *= 2;
            struct RawOccurrence *new_table = calloc(new_cap, sizeof *new_table);
            if (!new_table) port_fatal("gfx: out of memory for raw source occurrences");
            for (unsigned k = 0; k < old_cap; ++k) {
                struct RawOccurrence entry = raw_occurrence_table[k];
                if (!entry.source) continue;
                unsigned h = (unsigned)(entry.source ^ (entry.source >> 32)) & (new_cap - 1);
                while (new_table[h].source) h = (h + 1) & (new_cap - 1);
                new_table[h] = entry;
            }
            free(raw_occurrence_table);
            raw_occurrence_table = new_table;
            cap_raw_occurrence_table = new_cap;
        }
        unsigned h = (unsigned)(source ^ (source >> 32)) & (cap_raw_occurrence_table - 1);
        while (raw_occurrence_table[h].source && raw_occurrence_table[h].source != source)
            h = (h + 1) & (cap_raw_occurrence_table - 1);
        if (!raw_occurrence_table[h].source) {
            ++nraw_occurrences;
            raw_occurrence_table[h] = (struct RawOccurrence){source, 0};
        }
        occurrence = raw_occurrence_table[h].count++;
    }
    if (nbatches == cap_batches) {
        cap_batches = cap_batches ? cap_batches * 2 : 1024;
        batches = realloc(batches, cap_batches * sizeof *batches);
        if (!batches) port_fatal("gfx: out of memory for batches");
    }
    Batch *b = &batches[nbatches++];
    memset(b, 0, sizeof *b);
    b->ghost_head = ghost_head;
    b->ghost_run = ghost_run;
    b->ghost_break = (unsigned char) ghost_break;
    ghost_head = ghost_run = 0;
    ghost_break = 0;
    b->paint_pack = -1;
    if (port_paint_gpu()) port_paint_snapshot(&b->paint, &b->paint_pack);
    b->key = state_key(0, state) | (1u << 19);
    memcpy(b->scissor, state->scissor, sizeof b->scissor);
    b->first = first; b->count = n; b->raw = 1; b->xform = xi;
    b->source = source; b->occurrence = occurrence;
    memcpy(b->tex, state->tex, sizeof b->tex);
    b->tev = tev_index(state->tev);
    b->layer = state->layer; b->kind = state->kind; b->wide = state->wide;
    b->shadow_cascade = state->shadow_cascade - 1;
    b->env_face = state->env_face - 1;
    b->portrait = state->portrait;
    b->particle_bank = state->particle_bank;
    b->particle_group = state->particle_group;
    b->particle_pose = state->particle_pose;
    b->particle_seed = state->particle_seed;
    b->particle_effect = state->particle_effect;
    b->perspective = state->perspective; b->interp_cut = state->interp_cut;
    b->explicit_menu_ui = menu_ui_owner != NULL;
    if (menu_ui_owner) snprintf(b->owner, sizeof b->owner, "%s", menu_ui_owner);
    else if (!state->perspective) {
        if (state->owner_root) snprintf(b->owner, sizeof b->owner, "HSD_JObj:%p", state->owner_root);
        else strcpy(b->owner, state->display_list ? "GXCallDisplayList" : "GXBegin");
    }
    stat_prims++;
}

// Keep validated meshes at the front of the normal vertex stream. Reservations
// take effect next frame, after all current draws have been submitted.
static unsigned mesh_reserved, mesh_prefix;

void port_gfx_mesh_reset(void)
{
    mesh_reserved = mesh_prefix = 0;
}

int port_gfx_mesh_reserve(unsigned count, unsigned *first)
{
    const unsigned limit = 384u * 1024u;
    if (!count || count > limit - mesh_reserved) return 0;
    *first = mesh_reserved;
    mesh_reserved += count;
    return 1;
}

void gfx_begin_raw_frame(void)
{
    nraw_verts = mesh_prefix;
    if (mesh_reserved > mesh_prefix) {
        unsigned extra = mesh_reserved - mesh_prefix;
        memset(alloc_raw_verts(extra), 0, extra * sizeof *raw_verts);
        mesh_prefix = mesh_reserved;
    }
}

PortGfxGpuVertex *port_gfx_mesh_vertices(unsigned first, unsigned count)
{
    return first + count <= mesh_prefix ? raw_verts + first : NULL;
}

int port_gfx_draw_mesh(unsigned first, unsigned count, const PortGfxState *state,
                       const PortGfxXform *xform, unsigned long long source, unsigned gen)
{
    if (generic_group || scope_group) return 0;
    record_raw_batch(first, count, state, xform, source, gen);
    return 1;
}

void port_gfx_draw_raw(int primitive, const PortGfxRawVertex *raw, int count,
                       const PortGfxState *state, const PortGfxXform *xform,
                       unsigned long long source, unsigned gen, PortGfxRawRange *range)
{
    if (port_config_gpu_tl() == 1 && !generic_group && !scope_group && xform && count > 0) {
        unsigned n = port_gfx_triangle_vertices(primitive, count);
        if (!n) goto cpu_expand;
        unsigned first = nraw_verts;
        if (range && range->epoch == raw_range_epoch && range->mtx == raw[0].mtx) {
            first = range->first;
        } else {
            port_gfx_pack_triangles(primitive, raw, count, alloc_raw_verts(n));
            if (range) *range = (PortGfxRawRange){raw_range_epoch, first, raw[0].mtx};
        }
        record_raw_batch(first, n, state, xform, source, gen);
        return;
    }
cpu_expand:;
    static PortGfxVertex expanded[65536];
    if (count > (int)(sizeof expanded / sizeof expanded[0]))
        count = (int)(sizeof expanded / sizeof expanded[0]);
    for (int i = 0; i < count; i++)
        port_gfx_tl_expand(raw + i, expanded + i, xform);
    port_gfx_draw(primitive, expanded, count, state);
}

