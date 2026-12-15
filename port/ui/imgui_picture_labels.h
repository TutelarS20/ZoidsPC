#pragma once

#include "imgui_screens.h"
#include <algorithm>
#include <cmath>
#include <iterator>
#include <string>
#include <string_view>
#include <vector>

namespace picture_labels {

// Native atlas coordinates in 256ths (also for the 64x64 entry stat sheet).
// HSD builds captions out of glyph quads and batches them with unrelated
// artwork, sometimes splitting a single word across multiple GX primitives.
struct Cell { const char *text; float u,v,w,h; bool dark=false; };
inline constexpr Cell menu[] = {
    // Large ENTRY title.
    {"E",113,1,27,20}, {"N",1,43,27,20}, {"R",115,43,27,20},
    {"T",1,64,27,20}, {"Y",149,64,27,20},
    // Small outlined letters and figures.
    {"A",143,139,12,10}, {"B",155,139,12,10}, {"C",167,139,12,10},
    {"D",179,139,12,10}, {"E",191,139,12,10}, {"F",203,139,12,10},
    {"G",215,139,12,10}, {"H",227,139,12,10}, {"I",239,139,5,10},
    {"I",238,139,6,10},
    {"L",155,149,12,10}, {"M",167,149,15,10}, {"N",182,149,13,10},
    {"O",195,149,12,10}, {"P",207,149,12,10}, {"R",232,149,12,10},
    {"S",244,149,12,10}, {"T",138,159,13,10}, {"U",151,159,12,10},
    {"V",163,159,12,10}, {"W",175,159,15,10}, {"X",190,159,12,10},
    {"Y",202,159,13,10}, {"Y",202,159,12.5f,10}, {"Z",215,159,12,10},
    {"0",136,169,12,10}, {"1",148,169,12,10}, {"2",160,169,12,10},
    {"3",172,169,12,10}, {"4",184,169,12,10},
    // Medium outlined letters.
    {"A",0,175,16,12}, {"B",16,175,16,12}, {"C",32,175,16,12},
    {"D",48,175,16,12}, {"E",64,175,16,12}, {"F",80,175,16,12},
    {"G",96,175,16,12}, {"I",0,187,6,12}, {"L",38,187,16,12},
    {"M",54,187,18,12}, {"N",72,187,16,12}, {"O",88,187,16,12},
    {"P",104,187,16,12}, {"R",16,199,16,12}, {"S",32,199,16,12},
    {"T",48,199,16,12}, {"U",64,199,16,12}, {"X",0,211,16,12},
    {"Y",16,211,16,12}, {"!",56,211,6,12},
    // Flat ink drawn over separate orange/green badge geometry.
    {"B",155,191,12,8,true}, {"D",177,191,12,8,true}, {"E",189,191,10,8,true},
    {"F",199,191,12,8,true}, {"M",166,200,15,8,true}, {"N",181,200,12,8,true},
    {"O",193,200,11,8,true}, {"U",155,209,12,8,true},
    // Weapon mount number tags.
    {"0",144,234,12,8,true}, {"1",155,234,12,8,true}, {"2",166,234,12,8,true},
    {"3",177,234,12,8,true}, {"4",188,234,12,8,true}, {"5",199,234,12,8,true},
    {"6",210,234,12,8,true}, {"7",221,234,12,8,true}, {"8",232,234,12,8,true},
    {"9",243,234,12,8,true}
};
inline constexpr Cell entry[] = {
    {"COMBAT",4,4,212,52,true}, {"ARMS",4,60,144,52,true},
    {"TURNING",4,116,220,52,true}
};
inline constexpr Cell order[] = {
    {"SUPPORT",2,2,188,28,true}, {"GUARDING",2,34,206,28,true},
    {"COMBAT",2,66,174,28,true}, {"BOMBARDM",2,98,224,28,true}, {"ENT",0,130,80,28,true}
};
inline constexpr unsigned long long menu_hash=0x0ec0d083bd089bbeull;
inline constexpr unsigned long long save_hash=0xe7947ac8bf6d82c7ull;
inline constexpr unsigned long long entry_hash=0x6545e028c501430dull;
inline constexpr unsigned long long order_hash=0x3bb95fda0c135dd2ull;

inline ImVec2 clean_texel(unsigned long long hash) {
    // Use the stencil's unlettered fill, not a new rectangle over its bevel.
    // Values are texel centres normalized in the original atlas, also used
    // when an HD replacement has scaled that atlas.
    if (hash==entry_hash) return {32.5f/64,55.5f/64};
    if (hash==order_hash) return {55.5f/128,75.5f/128};
    return {200.5f/256,217.5f/256};
}

struct Caption {
    std::string_view atlas;
    const char *english=nullptr; // some native meshes distort/reuse a different letter cell
    int align=0;                 // left, centre, right in the native ink span
};
inline constexpr Caption captions[] = {
    {"PRICE",nullptr,2}, {"BP",nullptr,1}, {"LIST"}, {"NONE",nullptr,1},
    {"DURABILITY"}, {"MOBILITY"}, {"DEFENSIVE ABILITY"}, {"COMBAT ABILITY"},
    {"ARMS ABILITY"}, {"ARMES ABILITY","ARMS ABILITY"}, {"TURNING ABILITY"},
    {"SEARCHING ABILITY"}, {"RADAR SCOPE"}, {"VALUE",nullptr,2}, {"WEIGHT"},
    {"DU"}, {"MB"}, {"TB","MB"}, {"DF"}, {"COMBAT"}, {"ARMS"}, {"TURNING"},
    {"ENTRY",nullptr,1}, {"ENSMY","ENTRY"}, {"SESSING","SETTING",2},
    {"SETTING",nullptr,2}, {"MAP INFO",nullptr,2}, {"RYRSEM","SYSTEM",2},
    {"SYSTEM",nullptr,2}, {"BASSLE !","BATTLE !",2}, {"BATTLE !",nullptr,2},
    {"PLAYER"}, {"PLAYEM","PLAYER"}, {"PARTNER"}, {"EXIT",nullptr,2}, {"EXIS","EXIT",2},
    {"A SELECT","SELECT"}, {"B EXIT","EXIT"}, {"Z DETAIL","DETAIL"},
    {"SUPPORT",nullptr,1}, {"GUARDING",nullptr,1},
    {"BOMBARDMENT",nullptr,1},
    {"SELECT"}, {"DETAIL"}, {"PARTS LIST"}, {"MENU OFF"}, {"COLORING"}, {"REMOVE"},
    {"STAGE"}, {"SSAGE","STAGE"}, {"ZOIDS LIST LOAD",nullptr,1},
    {"PILOT"}, {"ZOIDS"}, {"BATTLE"}, {"FARM"}, {"MISSION"}, {"MISSION DATA"},
    {"PLAY TIME"}, {"REPUBLIC"}, {"EMPIRE"}, {"DATA"}, {"01"}, {"02"}, {"03"}, {"04"}
};

// Keep this topology shared with the actual picture renderer. The bit number
// identifies an original triangle; degenerate strip connectors still consume
// a bit so that they cannot shift the masks.
template<class F> void triangles(const PortPicture &p,F f) {
    unsigned i=0;
    auto submit=[&](int a,int b,int c) {
        const auto *u=p.mesh[a], *v=p.mesh[b], *w=p.mesh[c];
        const float area=(v[0]-u[0])*(w[1]-u[1])-(v[1]-u[1])*(w[0]-u[0]);
        const unsigned bit=1u<<i++;
        if (area && !(area>0 && p.cull==1) && !(area<0 && p.cull==2)) f(a,b,c,bit);
    };
    if (p.primitive==0x98 || p.primitive==0xa0)
        for (int k=2;k<p.vertices;++k) {
            if (p.primitive==0x98 && (k&1)) submit(k-1,k-2,k);
            else submit(p.primitive==0xa0?0:k-2,k-1,k);
        }
    else if (p.primitive==0x90)
        for (int k=2;k<p.vertices;k+=3) submit(k-2,k-1,k);
    else
        for (int k=3;k<p.vertices;k+=4) { submit(k-3,k-2,k-1); submit(k-3,k-1,k); }
}

struct Box { float l,t,r,b; };
inline bool near(float a,float b) { return std::abs(a-b)<.08f; }
struct Glyph {
    Box box;
    const Cell *cell;
    ImU32 tint;
    struct Half { int picture; unsigned bit; } halves[2];
    int count, corners;
};
struct Run { PortTextRect rect; int picture; };
struct Group {
    struct Mask { unsigned omit=0, fill=0; };
    std::vector<Mask> mask;
    std::vector<Run> runs;
};

inline Group collect(const PortPicture *pics,int first,int end) {
    std::vector<Glyph> glyphs;
    for (int i=first;i<end;++i) {
        const auto &p=pics[i];
        if (!p.vertices || p.additive) continue;
        const Cell *start=nullptr,*stop=nullptr;
        switch (p.source_hash) {
        case menu_hash: case save_hash: start=std::begin(menu); stop=std::end(menu); break;
        case entry_hash: start=std::begin(entry); stop=std::end(entry); break;
        case order_hash: start=std::begin(order); stop=std::end(order); break;
        default: continue;
        }
        triangles(p,[&](int a,int b,int c,unsigned bit) {
            const auto *u=p.mesh[a], *v=p.mesh[b], *w=p.mesh[c];
            auto extent=[&](int x,int y,float scale) -> Box {
                return {std::min({u[x],v[x],w[x]})*scale,std::min({u[y],v[y],w[y]})*scale,
                        std::max({u[x],v[x],w[x]})*scale,std::max({u[y],v[y],w[y]})*scale};
            };
            const Box box=extent(0,1,1), uv=extent(2,3,256);
            if (box.r-box.l<1 || box.b-box.t<1 || uv.r-uv.l<3 || uv.b-uv.t<5) return;
            int corners=0;
            for (const auto *j:{u,v,w}) {
                if (!(near(j[0],box.l) || near(j[0],box.r)) ||
                    !(near(j[1],box.t) || near(j[1],box.b))) return;
                corners|=1<<((near(j[0],box.r)?1:0)+(near(j[1],box.b)?2:0));
            }
            // Detail's stock material has a 257/256 scale and one-texel
            // V offset. Match complete cells, not just centres.
            auto matches=[&](const Cell &j) {
                auto within=[&](float ul,float vt,float ur,float vb) {
                    return std::abs(ul-j.u)<.35f && std::abs(vt-j.v)<.35f &&
                           std::abs(ur-j.u-j.w)<.35f && std::abs(vb-j.v-j.h)<.35f;
                };
                return within(uv.l,uv.t,uv.r,uv.b) ||
                       within(uv.l*256/257,(uv.t+1)*256/257,
                              uv.r*256/257,(uv.b+1)*256/257);
            };
            const Cell *cell=std::find_if(start,stop,matches);
            if (cell==stop) return;
            auto old=std::find_if(glyphs.rbegin(),glyphs.rend(),[&](const Glyph &g) {
                return cell==g.cell && near(box.l,g.box.l) && near(box.r,g.box.r) &&
                       near(box.t,g.box.t) && near(box.b,g.box.b);
            });
            if (old==glyphs.rend()) glyphs.push_back({box,cell,p.label_tint,{{i,bit},{}},1,corners});
            else if (old->count++==1) {
                old->halves[1]={i,bit};
                old->corners|=corners;
            }
        });
    }
    Group result;
    if (glyphs.empty()) return result;
    glyphs.erase(std::remove_if(glyphs.begin(),glyphs.end(),[](const Glyph &g) {
        return g.count!=2 || g.corners!=15;
    }),glyphs.end());
    // Same-baseline quads can be out of order in GX (e.g. DEFENSIVE ABILITY
    // shares a strip with parts of the next line). Quantize the baseline only
    // for sorting. A subsequent check still requires equal top/bottom edges.
    std::stable_sort(glyphs.begin(),glyphs.end(),[](const Glyph &a,const Glyph &b) {
        int ay=std::lround(a.box.t*4), by=std::lround(b.box.t*4);
        return ay==by?a.box.l<b.box.l:ay<by;
    });
    for (size_t l=0;l<glyphs.size();) {
        const auto &head=glyphs[l];
        const float height=head.box.b-head.box.t;
        size_t r=l;
        std::string decoded;
        while (r<glyphs.size()) {
            const auto &g=glyphs[r];
            float gap=r>l?g.box.l-glyphs[r-1].box.r:0;
            if (!near(g.box.t,head.box.t) || !near(g.box.b,head.box.b) ||
                g.cell->dark!=head.cell->dark || gap>height*1.35f || gap<-.25f) break;
            if (gap>height*.16f) decoded+=' ';
            decoded+=g.cell->text;
            ++r;
        }
        const auto *caption=std::find_if(std::begin(captions),std::end(captions),
                                        [&](const auto &c) { return c.atlas==decoded; });
        const bool known=caption!=std::end(captions);
        const bool mount=head.cell->dark && decoded.size()==3 &&
                         std::string_view(pics[first].owner).compare(0,12,"setting.tag/")==0 &&
                         decoded.find_first_not_of("0123456789")==std::string::npos;
        if (known || mount) {
            if (result.mask.empty()) result.mask.resize(end-first);
            Run run{};
            auto &out=run.rect;
            const bool pad=decoded=="A SELECT" || decoded=="B EXIT" || decoded=="Z DETAIL";
            const size_t text_first=l+(pad?1:0);
            for (size_t j=text_first;j<r;++j) for (auto half:glyphs[j].halves) {
                auto &mask=result.mask[half.picture-first];
                if (head.cell->dark) mask.fill|=half.bit;
                else mask.omit|=half.bit;
                run.picture=std::max(run.picture,half.picture);
            }
            SDL_strlcpy(out.text,known && caption->english?caption->english:decoded.c_str(),sizeof out.text);
            out.x0=glyphs[text_first].box.l; out.x1=glyphs[r-1].box.r;
            out.y0=head.box.t; out.y1=head.box.b;
            out.height=height;
            out.mode=mount?1:caption->align;
            out.font=PORT_FONT_LABEL;
            const unsigned tint=head.tint;
            const unsigned alpha=tint>>24;
            out.rgba=head.cell->dark ? alpha :
                ((tint&255)<<24)|((tint&0xff00)<<8)|((tint>>8)&0xff00)|alpha;
            // Large title letters use orange ink; its screw and scrolling
            // stripes live in the other GX pictures and remain untouched.
            if (head.cell->h==20) out.rgba=0xff900000u|alpha;
            if (pics[run.picture].source_hash==order_hash) {
                out.height=height*.72f;
                out.y0+=(height-out.height)*.5f;
                out.mode=1;
            }
            if (!head.cell->dark) out.shadow_rgba=alpha;
            out.clip[0]=out.clip[1]=-10000; // inherit the picture's scissor
            out.clip[2]=out.clip[3]=10000;
            result.runs.push_back(run);
        }
        l=r;
    }
    return result;
}
}
