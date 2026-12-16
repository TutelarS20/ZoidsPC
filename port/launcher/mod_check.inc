// Included in workshop.cpp to use its bounded file reads and path rules.
struct VsRig {
    string data;
    size_t root = 0, end = 0;
    std::set<size_t> pointers;
    static unsigned word(const string &b, size_t at) {
        require(at + 4 <= b.size());
        unsigned n;
        SDL_memcpy(&n, b.data()+at, 4);
        return n;
    }
    size_t ptr(size_t off) const {
        require(off + 8 <= end && pointers.count(off) && !word(data,off+4));
        size_t dest = 32ull + word(data,off);
        require(dest < end);
        return dest;
    }
    explicit VsRig(const Path &path) : data(read_file(path)) {
        require(data.size() >= 32 && data.compare(24,4,"Z64H")==0 && word(data,28)==1);
        end = 32ull + word(data,4);
        size_t symbols = end + 4ull*word(data,8);
        size_t names = symbols + 8ull*(word(data,12)+size_t(word(data,16)));
        require(names <= data.size());
        for (size_t off=end; off<symbols; off+=4) pointers.insert(32ull+word(data,off));
        for (size_t i=0; i<word(data,12); ++i) {
            auto off = symbols+8*i;
            if (data.compare(names+word(data,off+4),11,"scene_data",11)==0) {
                root = ptr(ptr(ptr(32ull+word(data,off))));
                return;
            }
        }
        require(false);
    }
    size_t joint(const string &path) const {
        size_t j = root;
        for (unsigned char n : path) {
            j = ptr(j+16);
            for (unsigned i=0; i<n; ++i) j = ptr(j+24);
        }
        return j;
    }
    void object(const string &path, int index) const {
        auto j = joint(path);
        require(!(word(data,j+8) & 0x4020));
        auto obj = ptr(j+32);
        while (index-- > 0) obj = ptr(obj+8);
    }
};

static int number(const string &s, int limit) {
    require(!s.empty());
    int n = 0;
    for (char c : s) {
        require(c >= '0' && c <= '9');
        n = n*10+c-'0';
        require(n <= limit);
    }
    return n;
}

static string joint_path(const string &s) {
    if (s=="root") return {};
    string bytes;
    for (size_t start=0;;) {
        auto end = s.find('/',start);
        require(bytes.size()<32);
        bytes += char(number(s.substr(start,end-start),255));
        if (end==string::npos) return bytes;
        start = end+1;
    }
}

struct CheckMod {
    string name, version, game, model, variant_name;
    int id=0, base=-1, engine=0;
    bool active=false, variant=false, ready=false, malformed=false;
    std::map<string,string> meshes, dependencies;
    std::set<string> issues;
    static void key(const char *section, const char *k, const char *v, void *user) {
        auto &m = *static_cast<CheckMod *>(user);
        auto is = [](const char *a,const char *b) { return !SDL_strcasecmp(a,b); };
        try {
            if (is(section,"mod")) {
                if (is(k,"name")) m.name=v;
                if (is(k,"game")) m.game=v;
                if (is(k,"version")) m.version=v;
                if (is(k,"min_engine")) m.engine=mod_version_number(v);
            } else if (is(section,"variant")) {
                m.variant=true;
                if (is(k,"name")) m.variant_name=v;
                if (is(k,"based_on")) m.base=number(v,159);
                if (is(k,"id")) m.id=is(v,"auto") ? 0 : number(v,299);
            } else if (is(section,"attachments")) {
                require(mod_dependency_name(k) && m.meshes.emplace(k,v).second);
            } else if (is(section,"dependencies")) {
                require(mod_dependency_name(k) && mod_version_number(v)>=0);
                require(m.dependencies.emplace(k,v).second);
            }
        } catch (...) { m.malformed=true; }
    }
    void mesh(const Path &folder, const Path &data, const VsRig &rig, string stem, string path) {
        string what = "joint / replacement";
        try {
            if (!SDL_strncasecmp(path.c_str(),"replace:",8)) {
                path.erase(0,8);
                auto at=path.find('@');
                if (at!=string::npos) {
                    auto end=path.find(':',at);
                    require(end!=string::npos);
                    rig.object(joint_path(path.substr(0,at)),number(path.substr(at+1,end-at-1),255));
                    path.erase(0,end+1);
                } else rig.object(joint_path(path),0);
            }
            what="missing .zmesh";
            auto b=read_file(folder/"models"/(stem+".zmesh"), 1<<20);
            auto u=[&](size_t at){return VsRig::word(b,at);};
            what="ZVM header / base";
            bool v2=b.compare(0,4,"ZVM2")==0;
            require(b.size()>=48 && (v2 || !b.compare(0,4,"ZVM1")) && u(4)==unsigned(base));
            unsigned n=u(8);
            require(n && n<=12288 && !(n%3) && u(12)<=32);
            what="joint / embedded path";
            string embedded=b.substr(16,u(12));
            require(path.empty() || joint_path(path)==embedded);
            rig.joint(embedded);
            what="vertex / UV data";
            size_t pos=48+n*(v2 ? 20 : 12);
            require(pos<=b.size());
            for (size_t off=48;off<pos;off+=4) {
                float x;
                SDL_memcpy(&x,b.data()+off,4);
                require(SDL_fabsf(x)<=(off<48+12*n ? 1000.f : 65536.f));
            }
            if (!v2) { require(pos==b.size()); return; }
            what="materials";
            unsigned groups=u(pos), last=0;
            pos+=4;
            require(groups && groups<=32 && pos+10*groups==b.size());
            for (unsigned i=0;i<groups;++i,pos+=10) {
                what="material range";
                require(u(pos)>last && u(pos)<=n && !(u(pos)%3));
                last=u(pos);
                unsigned t=(unsigned char)b[pos+9];
                if (!t) continue;
                if (t>=129 && t<=154) {
                    what=model+"_"+char('A'+t-129)+".tpl";
                    auto atlas=read_file(data/"zoid/all_tex"/what);
                    require(atlas.size()>=64+131072 &&
                            !SDL_memcmp(atlas.data(),"\x00\x20\xaf\x30\0\0\0\1\0\0\0\x0c\0\0\0\x14",16) &&
                            !SDL_memcmp(atlas.data()+20,"\x02\0\x02\0\0\0\0\x0e\0\0\0\x40",12));
                } else {
                    require(t<=32);
                    what="base_"+string(t<10?"0":"")+std::to_string(t)+".png";
                    auto file=folder/"textures"/what;
                    auto bytes=read_file(file);
                    require(bytes.size()>=24 && !SDL_memcmp(bytes.data(),"\x89PNG\r\n\x1a\n\0\0\0\rIHDR",16) &&
                            SDL_Swap32BE(VsRig::word(bytes,16))<=2048 &&
                            SDL_Swap32BE(VsRig::word(bytes,20))<=2048);
                    SDL_Surface *png=SDL_LoadPNG(file.u8string().c_str());
                    require(png!=nullptr);
                    SDL_DestroySurface(png);
                }
            }
            what="material coverage";
            require(last==n);
        } catch (...) { issues.insert(stem+" / "+what); }
    }
};

static string check_installed(const Path &root, const string &ini, const Path &data) {
    std::map<string,CheckMod> mods;
    std::map<int,string> claimed;
    string table;
    try { table=read_file(data/"etc/n_Zoid.dat"); } catch (...) {}
    auto model=[&](int id) {
        size_t off=2044*size_t(id)+0x48;
        require(off+8<=table.size());
        auto s=table.substr(off,8);
        return s.substr(0,s.find('\0'));
    };
    if (!fs::is_directory(root)) return "No installed mods";
    for (const auto &dir:fs::directory_iterator(root)) {
        auto file=dir.path()/"mod.ini";
        if (!fs::is_regular_file(file)) continue;
        auto id=dir.path().filename().u8string();
        auto &m=mods[id];
        m.active=enabled(ini,id);
        if (!port_ini_visit(file.u8string().c_str(),CheckMod::key,&m) || m.malformed ||
            m.name.empty() || m.version.empty() || (m.game!="vs3" && m.game!="bl" && m.game!="both") ||
            m.dependencies.size()>16 || m.meshes.size()>32 || (!m.variant && !m.meshes.empty()))
            m.issues.insert("mod.ini");
        if (m.engine<0 || m.engine>mod_version_number(PORT_MOD_ENGINE)) m.issues.insert("min_engine / " PORT_MOD_ENGINE);
        if (!m.variant) continue;
        if (m.active && m.id && !claimed.emplace(m.id,id).second) {
            m.issues.insert("ID conflict / "+claimed[m.id]);
            mods[claimed[m.id]].issues.insert("ID conflict / "+id);
        }
        if (m.game!="vs3" || m.variant_name.empty() || m.variant_name.size()>30 || !mod_id_valid(m.id))
            m.issues.insert("[variant]");
        try {
            if (m.id && !model(m.id).empty()) m.issues.insert("ID occupied / "+std::to_string(m.id));
            require(m.base>=0);
            m.model=model(m.base);
            require(mod_dependency_name(m.model.c_str()));
            VsRig rig(data/"zoid"/(m.model+".dat"));
            if (m.meshes.empty() && fs::exists(dir.path()/"models/parts.zmesh")) m.meshes["parts"]="";
            for (auto &[stem,path]:m.meshes) m.mesh(dir.path(),data,rig,stem,path);
        } catch (...) { m.issues.insert("VS III data / based_on / Z64H rig"); }
    }
    for (size_t pass=0;pass<mods.size();++pass) {
        bool changed=false;
        for (auto &[id,m]:mods) {
            if (m.ready || !m.active || !m.issues.empty()) continue;
            bool ok=true;
            for (auto &[key,v]:m.dependencies) {
                const char *required=key.c_str();
                auto dep=std::find_if(mods.begin(),mods.end(),[required](auto &p){
                    return !SDL_strcasecmp(p.first.c_str(),required);
                });
                if (dep==mods.end() || !dep->second.ready ||
                    mod_version_number(dep->second.version.c_str())<mod_version_number(v.c_str()) ||
                    (dep->second.game!="both" && dep->second.game!=m.game)) ok=false;
            }
            if (ok) changed=m.ready=true;
        }
        if (!changed) break;
    }
    string result;
    for (auto &[id,m]:mods) {
        if (m.active && !m.ready && m.issues.empty())
            for (auto &[key,v]:m.dependencies) m.issues.insert("dependency / "+key+" >= "+v+" (check enabled, version and cycles)");
        result+=id+(m.active?"":" [off]")+" / "+std::to_string(m.meshes.size())+" meshes";
        if (m.issues.empty()) result+=" / OK";
        for (auto &issue:m.issues) result+="\n  ! "+issue;
        result+="\n";
    }
    return result.empty() ? "No installed mods" : result;
}
