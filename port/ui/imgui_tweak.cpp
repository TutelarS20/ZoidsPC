#include "imgui_tweak.h"
#include "imgui_vs_layout.h"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <map>
#include <sstream>
#include <unordered_map>
#include <vector>

namespace tw {
namespace fs = std::filesystem;
namespace {
// Owned exclusively by the render thread, including file reloads and widget edits.
struct Delta {
    float dx=0,dy=0,dw=0,dh=0,scale=1,alpha=1;
    bool override_color=false;
    int align=0;
    int anchor=2; // 2 = automatic/inherited, otherwise -1/0/+1
    ImU32 ink=IM_COL32_WHITE;
    Glow glow;
};
using Store = std::unordered_map<std::string,Delta>;
Store store;
std::mutex store_mutex;
const Delta defaults;
const Delta &get(const char *id) {
    if (store.empty()) return defaults;
    auto it=store.find(id);
    return it==store.end()? defaults : it->second;
}
constexpr const char *align_names[]={"","left","centre","right"};
Delta combine(Delta d,const Delta &i) {
    d.dx+=i.dx; d.dy+=i.dy; d.dw+=i.dw; d.dh+=i.dh;
    d.scale*=i.scale; d.alpha*=i.alpha;
    if(i.override_color) { d.override_color=true; d.ink=i.ink; }
    if(i.align) d.align=i.align;
    if(i.anchor!=2) d.anchor=i.anchor;
    return d;
}
struct Hit { std::string id,key; size_t index; Box b; bool text=false,root=false; std::string parent_key; };
std::vector<Hit> hits;
std::unordered_map<std::string,size_t> counts;
std::string slug,root_key;
bool has_letter=false,explicit_caption=false,individual=true;
Delta root_d;
// Final pixel transform of the frame the picture is clipped to (same draw
// list / pixel basis). Its instance may have been moved or resized in F2.
struct FrameTransform { float sx,sy,dx,dy; Delta ink; };
std::unordered_map<std::string,FrameTransform> picture_frames;
struct Run { int first,last; float left,right; };
std::vector<Run> runs;
ImDrawList *record_text=nullptr;
imk::LayoutTransform picture;
const char *parent=nullptr;
bool root_pending=false, root_continuation=false, active=false, dirty=false;
size_t root_hit=0;
fs::path source, installed, loaded;
fs::file_time_type stamp;
Uint64 next_check;
std::string status;
struct Pick { std::string id; size_t instance=0; };
std::vector<Pick> selection;
Pick anchor;
ImVec2 snap_offset;
int dragging=-1;
bool click_single=false,drag_moved=false;

fs::path preferred() {
    std::error_code ec;
    return fs::is_regular_file(source,ec)? source : installed;
}
fs::file_time_type modified(const fs::path &path) {
    std::error_code ec;
    return fs::last_write_time(path,ec);
}
void reload() {
    auto path=preferred();
    std::ifstream f(path);
    std::error_code ec;
    if (!f && fs::exists(path,ec)) { status="Cannot read "+path.string(); return; }
    Store parsed;
    std::string line, section;
    while (std::getline(f,line)) {
        auto first=line.find_first_not_of(" \t\r");
        if (first==line.npos) continue;
        line=line.substr(first,line.find_last_not_of(" \t\r")-first+1);
        if (line.front()=='[' && line.back()==']') { section=line.substr(1,line.size()-2); continue; }
        auto eq=line.find('=');
        if (eq==line.npos || section.empty() || line[0]==';' || line[0]=='#') continue;
        auto key=line.substr(0,eq);
        key.erase(key.find_last_not_of(" \t")+1);
        std::istringstream in(line.substr(eq+1));
        auto &d=parsed[section];
        if (key=="on") { int v; if(in>>v) d.glow.enabled=v!=0;
        } else if (key=="radius") { if(in>>d.glow.radius) d.glow.radius=std::clamp(d.glow.radius,0.f,100.f);
        } else if (key=="rings") { if(in>>d.glow.rings) d.glow.rings=std::clamp(d.glow.rings,1.f,8.f);
        } else if (key=="intensity") { if(in>>d.glow.intensity) d.glow.intensity=std::clamp(d.glow.intensity,0.f,4.f);
        } else if (key=="period") { if(in>>d.glow.period) d.glow.period=std::clamp(d.glow.period,.1f,10.f);
        } else if (key=="glowcolor") { unsigned c; if(in>>std::hex>>c) d.glow.color=IM_COL32(c>>16,(c>>8)&255,c&255,255);
        } else if (key=="color") {
            unsigned c;
            if (in>>std::hex>>c) {
                d.ink=IM_COL32(c>>24,(c>>16)&255,(c>>8)&255,c&255);
                d.override_color=true;
            }
        } else if(key=="align") {
            std::string value; in>>value;
            for(int i=1;i<=3;i++) if(value==align_names[i]) d.align=i;
        } else if(key=="anchor") {
            std::string value; in>>value;
            if(value=="left" || value=="L" || value=="-1") d.anchor=-1;
            else if(value=="centre" || value=="center" || value=="C" || value=="0") d.anchor=0;
            else if(value=="right" || value=="R" || value=="1") d.anchor=1;
        } else {
            float v;
            if (!(in>>v) || !std::isfinite(v) || std::abs(v)>100000) continue;
            if (key=="dx") d.dx=v;
            if (key=="dy") d.dy=v;
            if (key=="dw") d.dw=v;
            if (key=="dh") d.dh=v;
            if (key=="scale") d.scale=std::clamp(v,.02f,20.f);
            if (key=="alpha") d.alpha=std::clamp(v,0.f,1.f);
        }
    }
    if (f.bad()) { status="Read failed: "+path.string(); return; }
    store.swap(parsed); loaded=path; stamp=modified(path); dirty=false; status.clear();
}
void save() {
    std::ostringstream text;
    text<<"; UI editor deltas (dp); color is RRGGBBAA.\n";
    for (auto &[id,d]:std::map<std::string,Delta>(store.begin(),store.end())) {
        std::ostringstream fields;
        fields<<std::setprecision(9);
        auto field=[&](const char *k,float v,float base=0) { if(v!=base) fields<<k<<'='<<v<<'\n'; };
        field("dx",d.dx); field("dy",d.dy); field("dw",d.dw); field("dh",d.dh);
        field("scale",d.scale,1); field("alpha",d.alpha,1);
        if(d.align) fields<<"align="<<align_names[d.align]<<'\n';
        if(d.anchor!=2) fields<<"anchor="<<(d.anchor<0?"left":d.anchor>0?"right":"centre")<<'\n';
        if (d.override_color) {
            fields<<"color="<<std::hex<<std::uppercase<<std::setfill('0');
            for (int shift:{IM_COL32_R_SHIFT,IM_COL32_G_SHIFT,IM_COL32_B_SHIFT,IM_COL32_A_SHIFT})
                fields<<std::setw(2)<<((d.ink>>shift)&255);
            fields<<'\n';
        }
        if(id=="glow") {
            fields<<"on="<<d.glow.enabled<<"\nradius="<<d.glow.radius<<"\nrings="<<d.glow.rings
                  <<"\nintensity="<<d.glow.intensity<<"\nperiod="<<d.glow.period<<'\n';
            if(d.glow.color) {
                fields<<"glowcolor="<<std::hex<<std::uppercase<<std::setfill('0');
                for(int shift:{16,8,0}) fields<<std::setw(2)<<((d.glow.color>>shift)&255);
                fields<<'\n';
            }
        }
        if (!fields.str().empty()) text<<"\n["<<id<<"]\n"<<fields.str();
    }
    status.clear();
    std::error_code ec;
    auto write=[&](const fs::path &p) {
        std::ofstream f(p); f<<text.str(); f.close();
        if (!f) status="Cannot save "+p.string();
    };
    if (fs::is_directory(source.parent_path(),ec)) write(source);
    fs::create_directories(installed.parent_path(),ec);
    write(installed);
    loaded=preferred(); stamp=modified(loaded); dirty=!status.empty();
}
ImU32 tint(const Delta &d,ImU32 c) {
    if (d.override_color) c=d.ink;
    return d.alpha==1 ? c : imk::scale_alpha(c,d.alpha);
}
void finish_root() {
    if(!parent || root_pending || root_continuation || !active) return;
    auto &b=hits[root_hit].b;
    b=hits[root_hit+1].b;
    for(size_t i=root_hit+2;i<hits.size();i++) {
        auto h=hits[i].b;
        float r=std::max(b.x+b.w,h.x+h.w), bottom=std::max(b.y+b.h,h.y+h.h);
        b.x=std::min(b.x,h.x); b.y=std::min(b.y,h.y); b.w=r-b.x; b.h=bottom-b.y;
    }
}
}
std::unique_lock<std::mutex> lock_store() { return std::unique_lock<std::mutex>(store_mutex); }
void init(const std::string &dir) {
    auto lock=lock_store();
    installed=fs::path(dir)/"layout.ini";
#ifdef ZOIDS_UI_SOURCE_DIR
    source=fs::path(ZOIDS_UI_SOURCE_DIR)/"layout.ini";
#endif
    reload();
}
void space(const imk::LayoutTransform &lt) { picture=lt; }
void frame(const imk::LayoutTransform &lt) {
    picture=lt; active=editing(); hits.clear(); counts.clear(); picture_frames.clear(); parent=nullptr;
    if (!active) dragging=-1;
    auto now=SDL_GetTicks();
    if (now>=next_check) {
        next_check=now+500;
        if (preferred()!=loaded || modified(loaded)!=stamp) reload();
    }
}
float size(const char *id,float s) { return s*get(id).scale; }
Glow glow() { return get("glow").glow; }
imk::LayoutTransform root(const char *id,const imk::LayoutTransform &lt,bool continuation) {
    finish_root();
    parent=id; root_pending=true;
    root_continuation=continuation;
    root_d=defaults;
    if (!id) return lt;
    auto out=lt;
    root_key=std::string(id)+"#"+std::to_string(continuation?0:counts[id]);
    const auto &d=root_d=combine(get(id),get(root_key.c_str()));
    out.x0+=lt.len_px(d.dx); out.y0+=lt.len_px(d.dy); out.scale*=d.scale;
    if(d.anchor!=2) out.anchor_dir=float(d.anchor);
    return out;
}
namespace {
void append_slug(std::string_view text) {
    for(char c:text) {
        if(c>='A' && c<='Z') c+=('a'-'A');
        bool letter=c>='a' && c<='z';
        has_letter|=letter;
        if(!letter && !(c>='0' && c<='9')) c='_';
        if(slug.size()<32 && (c!='_' || slug.empty() || slug.back()!='_')) slug+=c;
        if(slug.size()==32 && has_letter) break;
    }
}
}
int map_anchor(int group) {
    const auto saved=combine(get("mapinfo"),get("mapinfo#0")).anchor;
    return saved!=2?saved:group;
}
void Elements::begin(const char *name,std::string_view caption,int map_group) {
    end(); id=name; scaled_font=false; geometry_first=first=dl->VtxBuffer.Size; cmd=dl->CmdBuffer.Size-1;
    group_anchor=map_group;
    inherited=false;
    owner_key.clear();
    runs.clear(); slug.clear(); has_letter=false; record_text=dl;
    explicit_caption=caption.data()!=nullptr;
    append_slug(caption);
    auto a=dl->GetClipRectMin(), b=dl->GetClipRectMax(); clip={a.x,a.y,b.x,b.y};
}
void Elements::begin_picture(const char *name,const char *owner,int instance,int side) {
    begin_child("pic",name,owner,instance,side);
    if(strchr(name,'/')) slug=name;
}
void Elements::begin_child(const char *name,std::string_view caption,const char *owner,int instance,int side) {
    begin(name,caption);
    auto key=std::string(owner)+"#"+std::to_string(instance);
    owner_key=key;
    auto anchor=combine(get(owner),get(key.c_str())).anchor;
    group_anchor=anchor!=2?anchor:root_d.anchor!=2?root_d.anchor:side;
    inherited=true;
}
void text_run(ImDrawList *dl,int first,float left,float right,std::string_view text) {
    if(dl!=record_text || first==dl->VtxBuffer.Size) return;
    if(!explicit_caption) {
        if(!runs.empty()) append_slug(" ");
        append_slug(text);
    }
    runs.push_back({first,dl->VtxBuffer.Size,left,right});
}
void Elements::end() {
    if (!id) return;
    record_text=nullptr;
    const char *name=id; id=nullptr;
    int last=dl->VtxBuffer.Size;
    if (first==last) return;
    size_t index=counts[name]++;
    auto key=std::string(name)+"#"+(has_letter?slug:std::to_string(index));
    const auto &instance=get(key.c_str());
    auto d=combine(get(name),instance);
    if(!d.align) d.align=root_d.align;
    auto ink=combine(root_d,d);
    // font() already applied the group's scale before the glyphs were submitted.
    float geometry_scale=scaled_font?instance.scale:d.scale;
    if(parent && root_pending && !root_continuation) {
        root_pending=false;
        auto idx=counts[parent]++;
        if(active) { root_hit=hits.size(); hits.push_back({parent,root_key,idx,{},false,true}); }
    }
    bool paint=d.override_color || d.alpha!=1 || root_d.override_color || root_d.alpha!=1;
    bool do_anchor=parent==nullptr || std::string_view(parent)=="farm" || std::string_view(parent)=="mapinfo";
    ImVec2 lo=dl->VtxBuffer[first].pos, hi=lo;
    for(int i=first;i<last;i++) {
        auto p=dl->VtxBuffer[i].pos;
        lo.x=std::min(lo.x,p.x); lo.y=std::min(lo.y,p.y);
        hi.x=std::max(hi.x,p.x); hi.y=std::max(hi.y,p.y);
    }
    // Use the label's declared room for picking and alignment. Retain the original
    // vertex bounds for legacy resize/scale transforms when no alignment is set.
    float rect_l=lo.x,rect_r=hi.x;
    for(auto &run:runs) {
        rect_l=std::min(rect_l,run.left); rect_r=std::max(rect_r,run.right);
    }
    float unit=picture.scale;
    float w=(hi.x-lo.x)/unit,h=(hi.y-lo.y)/unit;
    Box b{(lo.x-picture.x0)/unit+d.dx,(lo.y-picture.y0)/unit+d.dy,w+d.dw,h+d.dh};
    // +/-3 denote garage left/right groups, independent of MAP INFO overrides.
    int anchor_dir=inherited?(instance.anchor!=2?instance.anchor:group_anchor):group_anchor!=2?(d.anchor!=2?d.anchor:
        std::abs(group_anchor)==3?(root_d.anchor!=2?root_d.anchor:group_anchor/3):map_anchor(group_anchor)):
        do_anchor?(d.anchor!=2?d.anchor:(root_d.anchor!=2?root_d.anchor:
        ((b.x+b.w*.5f)<560.f?-1:(b.x+b.w*.5f)>880.f?1:0))):0;
    bool move=d.dx || d.dy || d.dw || d.dh || geometry_scale!=1 || root_d.dw || root_d.dh ||
              (anchor_dir && picture.edge_shift);
    auto owner=picture_frames.find(owner_key);
    bool framed=inherited && owner!=picture_frames.end();
    const std::string_view id_name(name);
    bool frame=id_name=="farm.name_box" || id_name=="farm.help_frame" ||
               id_name=="saveload.panel_main" || id_name=="saveload.panel_data" ||
               id_name=="saveload.panel_pilot" || id_name=="mapinfo.info_panel" ||
               std::string_view(name)==vs_layout::column[0] || std::string_view(name)==vs_layout::column[1];
    if (!active && !move && !paint && !framed && !frame && !(d.align && !runs.empty())) return;
    float sx=d.dw ? std::max(.01f,b.w)/std::max(.01f,w):1;
    float sy=d.dh ? std::max(.01f,b.h)/std::max(.01f,h):1;
    sx*=geometry_scale; sy*=geometry_scale;
    // Root stretching uses the design canvas, not the changing union of animated children.
    float rx=std::max(.01f,1+root_d.dw/1440), ry=std::max(.01f,1+root_d.dh/1080);
    float anchor_px=anchor_dir*picture.edge_shift*unit;
    float left=picture.x0+(b.x+(b.x-d.dx-root_d.dx)*(rx-1))*unit+anchor_px;
    float top=picture.y0+(b.y+(b.y-d.dy-root_d.dy)*(ry-1))*unit;
    float frame_dx=0,frame_dy=0;
    if (framed) {
        const auto &f=owner->second;
        rx=f.sx; ry=f.sy;
        frame_dx=picture.x0*(1-rx)+f.dx*unit;
        frame_dy=picture.y0*(1-ry)+f.dy*unit;
        left=(lo.x+d.dx*unit)*rx+frame_dx;
        top=(lo.y+d.dy*unit)*ry+frame_dy;
        ink=combine(f.ink,d);
        paint=ink.override_color || ink.alpha!=1;
        move=true;
    }
    // Save in design units; the backing panel and contents may use different draw lists.
    if (frame) picture_frames[key]={sx*rx,sy*ry,
        ((left-picture.x0)-(lo.x-picture.x0)*sx*rx)/unit,
        ((top-picture.y0)-(lo.y-picture.y0)*sy*ry)/unit,ink};
    auto x=[&](float v){return left+(v-lo.x)*sx*rx;};
    auto y=[&](float v){return top+(v-lo.y)*sy*ry;};
    float layout_l=left+(rect_l-lo.x)*rx*instance.scale, layout_r=layout_l+(rect_r-rect_l+(b.w-w)*unit)*rx*geometry_scale;
    if(active) {
        hits.push_back({name,key,index,{},!runs.empty(),false,parent?root_key:""});
        hits.back().b={((runs.empty()?left:layout_l)-picture.x0)/unit-(group_anchor==2?anchor_dir*picture.edge_shift:0),(top-picture.y0)/unit,
                       runs.empty()?w*sx*rx:(layout_r-layout_l)/unit,h*sy*ry};
    }
    // Position each line independently; widening its layout rect creates space
    // rather than stretching the glyphs. Other geometry still resizes normally.
    if(d.align) for(auto &run:runs) {
        float l=dl->VtxBuffer[run.first].pos.x,r=l;
        for(int i=run.first;i<run.last;i++) {
            float v=dl->VtxBuffer[i].pos.x; l=std::min(l,v); r=std::max(r,v);
        }
        float font_scale=rx*geometry_scale;
        float dest=layout_l+(d.align-1)*.5f*(layout_r-layout_l-(r-l)*font_scale);
        for(int i=run.first;i<run.last;i++) {
            auto &v=dl->VtxBuffer[i].pos.x;
            v=dest+(v-l)*font_scale;
        }
    }
    size_t run_index=0;
    if (move || paint) for(int i=geometry_first;i<last;i++) {
        auto &v=dl->VtxBuffer[i];
        if(move) {
            while(run_index<runs.size() && i>=runs[run_index].last) ++run_index;
            if(!d.align || run_index==runs.size() || i<runs[run_index].first) v.pos.x=x(v.pos.x);
            v.pos.y=y(v.pos.y);
        }
        if(paint) v.col=tint(ink,v.col);
    }
    // Carry element-local clip commands (stripes, list names) with the geometry.
    if(move) for(int i=std::max(0,cmd);i<dl->CmdBuffer.Size;i++) {
        auto &c=dl->CmdBuffer[i];
        auto &r=c.ClipRect;
        if(!c.ElemCount || (r.x==clip.x && r.y==clip.y && r.z==clip.z && r.w==clip.w)) continue;
        if (framed) {
            const auto &f=owner->second;
            r={std::max(clip.x,r.x*f.sx+frame_dx),std::max(clip.y,r.y*f.sy+frame_dy),
               std::min(clip.z,r.z*f.sx+frame_dx),std::min(clip.w,r.w*f.sy+frame_dy)};
        } else
            r={std::max(clip.x,x(r.x)),std::max(clip.y,y(r.y)),std::min(clip.z,x(r.z)),std::min(clip.w,y(r.w))};
    }
}

namespace {
std::string screen(const std::string &id) { return id.substr(0,id.find_first_of(".#")); }
const std::string &target(const Hit &h) { return individual?h.key:h.id; }
auto selected_it(const std::string &id) {
    return std::find_if(selection.begin(),selection.end(),[&](const Pick &p){return p.id==id;});
}
void select(Pick p,bool toggle) {
    auto it=selected_it(p.id);
    if(toggle && it!=selection.end()) selection.erase(it);
    else {
        if(!toggle) selection.clear();
        selection.push_back(p);
    }
}
const Hit *find_hit(const Pick &p) {
    const Hit *fallback=nullptr;
    for(auto &h:hits) if(h.id==p.id || h.key==p.id) {
        if(h.index==p.instance) return &h;
        if(!fallback) fallback=&h;
    }
    return fallback;
}
void mode(bool value) {
    if(individual==value) return;
    individual=value; dragging=-1;
    auto old=std::move(selection); selection.clear();
    for(auto &p:old) if(auto h=find_hit(p))
        if(selected_it(target(*h))==selection.end()) selection.push_back({target(*h),h->index});
}
std::string parent_target(const Hit &h) {
    return individual?h.parent_key:h.parent_key.substr(0,h.parent_key.find('#'));
}
const Hit *container(const Hit &h) {
    auto group=screen(h.id);
    if(h.id==group) return nullptr;
    const Hit *best=nullptr,*root=nullptr;
    auto b=h.b;
    for(auto &other:hits) {
        if(&other==&h || screen(other.id)!=group) continue;
        if(other.id==group) { root=&other; continue; }
        auto r=other.b;
        if(r.x<=b.x && r.y<=b.y && r.x+r.w>=b.x+b.w && r.y+r.h>=b.y+b.h &&
           (!best || r.w*r.h<best->b.w*best->b.h)) best=&other;
    }
    return best?best:root;
}
void shift(const std::string &id,float x,float y) {
    if(x || y) { auto &d=store[id]; d.dx+=x; d.dy+=y; dirty=true; }
}
float edge(Box b,bool vertical,float fraction) {
    return vertical?b.y+b.h*fraction:b.x+b.w*fraction;
}
void align_group(const Hit &ref,bool vertical,float fraction) {
    std::map<std::string,float> steps;
    for(auto &p:selection) if(auto h=find_hit(p))
        steps[p.id]=edge(ref.b,vertical,fraction)-edge(h->b,vertical,fraction);
    for(auto &[id,delta]:steps) {
        auto h=find_hit(*selected_it(id));
        auto root=steps.find(parent_target(*h));
        float step=delta-(root!=steps.end() && root->first!=id?root->second:0);
        shift(id,vertical?0:step,vertical?step:0);
    }
}
constexpr Box canvas_box{0,0,1440,1080};
// Return the nearest correction on one axis, preferring the screen on ties.
float snap_axis(Box moving,bool vertical,float step,float &guide) {
    float best=7,correction=0;
    auto check=[&](Box target) {
        for(float a:{0.f,.5f,1.f}) for(float b:{0.f,.5f,1.f}) {
            float line=edge(target,vertical,b), diff=line-(edge(moving,vertical,a)+step);
            if(std::abs(diff)<=6 && std::abs(diff)<best) {
                best=std::abs(diff); correction=diff; guide=line;
            }
        }
    };
    check(canvas_box);
    for(auto &h:hits) {
        if(selected_it(target(h))!=selection.end() || selected_it(parent_target(h))!=selection.end()) continue;
        check(h.b);
    }
    return correction;
}
}
void editor() {
    if(!active) return;
    finish_root();
    ImGuiIO &io=ImGui::GetIO();
    static char filter[128]{};
    static bool outlines=true,metrics=false,snap=true;
    ImGui::SetNextWindowPos({8,8},ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize({std::min(420.f,io.DisplaySize.x),std::min(600.f,io.DisplaySize.y)},ImGuiCond_FirstUseEver);
    bool visible=ImGui::Begin("UI editor (F2)",nullptr,ImGuiWindowFlags_NoFocusOnAppearing);
    bool over_picture=!ImGui::IsWindowHovered(ImGuiHoveredFlags_AnyWindow) &&
        ImGui::IsMouseHoveringRect(picture.to_px(0,0),picture.to_px(1440,1080),false);
    bool shortcut=ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) || over_picture;
    capture_individual(shortcut);
    if(shortcut && !io.WantTextInput && ImGui::IsKeyPressed(ImGuiKey_I,false)) mode(!individual);
    if(visible) {
        auto &gd=store["glow"];
        ImGui::SeparatorText("Selected-button glow");
        dirty|=ImGui::Checkbox("Glow enabled",&gd.glow.enabled);
        ImVec4 gc=ImGui::ColorConvertU32ToFloat4(gd.glow.color?gd.glow.color:IM_COL32(15,235,165,255));
        if(ImGui::ColorEdit3("Glow colour",&gc.x)) { gd.glow.color=ImGui::ColorConvertFloat4ToU32(gc)|IM_COL32(0,0,0,255); dirty=true; }
        dirty|=ImGui::DragFloat("Glow radius",&gd.glow.radius,.5f,0,100);
        dirty|=ImGui::DragFloat("Glow rings",&gd.glow.rings,.1f,1,8);
        dirty|=ImGui::DragFloat("Glow intensity",&gd.glow.intensity,.05f,0,4);
        dirty|=ImGui::DragFloat("Glow pulse period",&gd.glow.period,.05f,.1f,10);
        if(ImGui::Button("Save")) save();
        ImGui::SameLine(); if(ImGui::Button("Reload")) reload();
        ImGui::SameLine(); if(ImGui::Button("Reset screen") && !selection.empty()) {
            auto prefix=screen(selection.front().id);
            for(auto i=store.begin();i!=store.end();) {
                if(screen(i->first)==prefix) i=store.erase(i);
                else ++i;
            }
            dirty=true;
        }
        if(dirty) { ImGui::SameLine(); ImGui::TextUnformatted("*"); }
        ImGui::TextWrapped("%s",loaded.string().c_str());
        if(!status.empty()) ImGui::TextWrapped("%s",status.c_str());
        ImGui::Checkbox("Show all outlines",&outlines);
        ImGui::SameLine(); ImGui::Checkbox("Snap",&snap);
        ImGui::SameLine(); ImGui::Checkbox("Metrics",&metrics);
        bool single=individual;
        if(ImGui::Checkbox("Individual (I)",&single)) mode(single);
        ImGui::InputText("Filter",filter,sizeof filter);
        ImGui::BeginChild("Elements",{0,std::min(180.f,std::max(45.f,ImGui::GetWindowHeight()*.28f))},ImGuiChildFlags_Borders);
        std::map<std::string,std::vector<const Hit *>> groups;
        for(auto &h:hits) if(h.key.find(filter)!=std::string::npos)
            groups[h.id].push_back(&h);
        for(auto &[id,children]:groups) {
            bool open=ImGui::TreeNodeEx(id.c_str(),ImGuiTreeNodeFlags_OpenOnArrow |
                (selected_it(id)!=selection.end()?ImGuiTreeNodeFlags_Selected:0));
            if(ImGui::IsItemClicked()) { mode(false); select({id},io.KeyCtrl); }
            if(open) {
                for(auto h:children) {
                    ImGui::PushID(int(h->index));
                    if(ImGui::Selectable(h->key.c_str(),selected_it(h->key)!=selection.end())) {
                        mode(true); select({h->key,h->index},io.KeyCtrl);
                    }
                    ImGui::PopID();
                }
                ImGui::TreePop();
            }
        }
        ImGui::EndChild();
        if(!selection.empty()) {
            auto &selected=selection.front().id;
            ImGui::Text("%s%s",selected.c_str(),individual?"":" (group)");
            auto &d=store[selected];
            if(auto h=find_hit(selection.front())) {
                auto centre=[&](Box target,bool x,bool y) {
                    shift(selected,x?edge(target,false,.5f)-edge(h->b,false,.5f):0,
                                   y?edge(target,true,.5f)-edge(h->b,true,.5f):0);
                };
                if(ImGui::Button("Centre H")) centre(canvas_box,true,false);
                ImGui::SameLine(); if(ImGui::Button("Centre V")) centre(canvas_box,false,true);
                ImGui::SameLine(); if(ImGui::Button("Centre on screen")) centre(canvas_box,true,true);
                if(auto p=container(*h)) {
                    if(ImGui::Button("Centre in parent")) centre(p->b,true,true);
                    ImGui::SameLine(); ImGui::TextUnformatted(p->id.c_str());
                } else ImGui::TextUnformatted("No parent");
                if(selection.size()>1) {
                    const char *labels[]={"Align left","Align centre H","Align right","Align top","Align centre V","Align bottom"};
                    for(int i=0;i<6;i++) {
                        if(i%3) ImGui::SameLine();
                        if(ImGui::Button(labels[i])) align_group(*h,i>=3,(i%3)*.5f);
                    }
                }
                if(h->text) dirty|=ImGui::Combo("Text align",&d.align,"Default\0Left\0Centre\0Right\0");
            }
            dirty|=ImGui::DragFloat("dx",&d.dx,.5f); dirty|=ImGui::DragFloat("dy",&d.dy,.5f);
            dirty|=ImGui::DragFloat("dw",&d.dw,.5f); dirty|=ImGui::DragFloat("dh",&d.dh,.5f);
            dirty|=ImGui::DragFloat("scale",&d.scale,.01f,.02f,20.f,"%.2f",ImGuiSliderFlags_AlwaysClamp);
            dirty|=ImGui::DragFloat("alpha",&d.alpha,.01f,0,1,"%.2f",ImGuiSliderFlags_AlwaysClamp);
            const char *anchor_label=d.anchor==2?"Anchor: Auto":d.anchor<0?"Anchor: L":d.anchor>0?"Anchor: R":"Anchor: C";
            if(ImGui::Button(anchor_label)) {
                d.anchor=d.anchor==2?-1:d.anchor==-1?0:d.anchor==0?1:2;
                dirty=true;
            }
            dirty|=ImGui::Checkbox("Override colour",&d.override_color);
            auto c=ImGui::ColorConvertU32ToFloat4(d.ink);
            if(d.override_color && ImGui::ColorEdit4("Colour",&c.x)) { d.ink=ImGui::ColorConvertFloat4ToU32(c); dirty=true; }
            if(ImGui::Button("Reset element")) {store.erase(selected); dirty=true;}
            if(!individual) {
                ImGui::SameLine();
                if(ImGui::Button("Reset instances")) {
                    auto prefix=selected+"#";
                    for(auto it=store.begin();it!=store.end();)
                        if(it->first.compare(0,prefix.size(),prefix)==0) { it=store.erase(it); dirty=true; }
                        else ++it;
                }
            }
        }
    }
    ImGui::End();
    if(metrics) ImGui::ShowMetricsWindow(&metrics);
    const Hit *hover=nullptr;
    bool canvas=!ImGui::IsWindowHovered(ImGuiHoveredFlags_AnyWindow) && !ImGui::IsAnyItemActive() && !ImGui::IsPopupOpen(nullptr,ImGuiPopupFlags_AnyPopup);
    if(canvas) for(auto &h:hits) {
        auto a=picture.to_px(h.b.x,h.b.y), b=picture.to_px(h.b.x+h.b.w,h.b.y+h.b.h);
        if(ImGui::IsMouseHoveringRect(a,b,false) && (!h.root || !hover)) hover=&h;
    }
    for(int btn:{0,1}) if(canvas && ImGui::IsMouseClicked(btn)) {
        dragging=-1;
        click_single=false;
        drag_moved=false;
        if(!hover) { if(!io.KeyCtrl) selection.clear(); continue; }
        anchor={target(*hover),hover->index};
        if(io.KeyCtrl || selected_it(anchor.id)==selection.end() || btn)
            select(anchor,io.KeyCtrl);
        else {
            *selected_it(anchor.id)=anchor;
            click_single=selection.size()>1;
        }
        if(selected_it(anchor.id)!=selection.end()) { dragging=btn; snap_offset={}; }
    }
    if(dragging>=0 && !ImGui::IsMouseDown(dragging)) {
        if(click_single && ImGui::IsMouseReleased(dragging)) select(anchor,false);
        dragging=-1;
    }
    float gx=NAN,gy=NAN;
    if(dragging>=0 && !ImGui::IsMouseClicked(dragging) && (io.MouseDelta.x || io.MouseDelta.y))
        drag_moved=true;
    if(dragging>=0 && drag_moved && ImGui::IsMouseDragging(dragging,0)) {
        click_single=false;
        float x=io.MouseDelta.x/picture.scale,y=io.MouseDelta.y/picture.scale;
        if(dragging==1) {
            if(x || y) { auto &d=store[anchor.id]; d.dw+=x; d.dh+=y; dirty=true; }
        } else if(auto h=find_hit(anchor)) {
            x-=snap_offset.x; y-=snap_offset.y;
            snap_offset={};
            if(snap && !io.KeyAlt) {
                snap_offset.x=snap_axis(h->b,false,x,gx);
                snap_offset.y=snap_axis(h->b,true,y,gy);
            }
            for(auto &p:selection) {
                if(auto hit=find_hit(p); hit && selected_it(parent_target(*hit))!=selection.end()) continue;
                shift(p.id,x+snap_offset.x,y+snap_offset.y);
            }
        }
    }
    if(hover && io.MouseWheel) {
        auto &s=store[target(*hover)].scale; s=std::clamp(s+.02f*io.MouseWheel,.02f,20.f); dirty=true;
    }
    if(ImGui::IsKeyPressed(ImGuiKey_Escape,false)) { selection.clear(); dragging=-1; }
    if(io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_S,false)) save();
    if(!selection.empty() && io.KeyShift) {
        int dx=int(ImGui::IsKeyPressed(ImGuiKey_RightArrow))-int(ImGui::IsKeyPressed(ImGuiKey_LeftArrow));
        int dy=int(ImGui::IsKeyPressed(ImGuiKey_DownArrow))-int(ImGui::IsKeyPressed(ImGuiKey_UpArrow));
        shift(selection.front().id,dx*(io.KeyCtrl?10:1),dy*(io.KeyCtrl?10:1));
    }
    auto dl=ImGui::GetForegroundDrawList();
    constexpr auto magenta=IM_COL32(255,0,255,255);
    if(std::isfinite(gx)) dl->AddLine(picture.to_px(gx,0),picture.to_px(gx,1080),magenta);
    if(std::isfinite(gy)) dl->AddLine(picture.to_px(0,gy),picture.to_px(1440,gy),magenta);
    for(auto &h:hits) {
        bool sel=selected_it(target(h))!=selection.end();
        if(!outlines && !sel && hover!=&h) continue;
        auto a=picture.to_px(h.b.x,h.b.y), b=picture.to_px(h.b.x+h.b.w,h.b.y+h.b.h);
        ImU32 c=sel?IM_COL32(0,255,255,255):hover==&h?IM_COL32(255,255,0,255):IM_COL32(255,255,255,90);
        dl->AddRect(a,b,c); if(sel) dl->AddText(a,c,target(h).c_str());
    }
}
}
