#include "scene.h"

#include <algorithm>
#include <cmath>

namespace {
using namespace std;
struct Context {
    vector<Issue>& issues;
    bool strict;
    map<string,Color> palette;
};

// A missing optional field keeps its default. Present but malformed fields
// report their full path and allow checking the remaining siblings.
struct Field {
    Context& ctx;
    const Json* j;
    string path;
    void error(string msg, bool warn=false) const {
        ctx.issues.push_back({path.empty() ? "$" : path, msg, warn && !ctx.strict});
    }
    Field operator[](const string& key) const {
        return {ctx, j ? j->find(key) : nullptr, path.empty() ? key : path+"."+key};
    }
    template<class T> const T* get() const { return j ? j->as<T>() : nullptr; }
    void fields(initializer_list<string> allowed, initializer_list<string> required={}) const {
        if (!j) return;
        auto obj = get<Json::Object>();
        if (!obj) return error("expected object");
        for (auto& k : required) if (!j->find(k)) (*this)[k].error("required");
        for (auto& p : *obj)
            if (find(allowed.begin(),allowed.end(),p.first)==allowed.end())
                (*this)[p.first].error("unknown field",true);
    }
    template<class Fn> void each(Fn fn) const {
        if (!j) return;
        auto a = get<Json::Array>();
        if (!a) return error("expected array");
        for (size_t i=0; i<a->size(); ++i)
            fn(Field{ctx,&(*a)[i],path+"["+to_string(i)+"]"});
    }
    string text(string fallback="") const {
        if (auto s=get<string>()) return *s;
        if (j) error("expected string");
        return fallback;
    }
    int choice(initializer_list<string> names, int fallback=0) const {
        if (!j) return fallback;
        auto it=find(names.begin(),names.end(),text());
        if (it!=names.end()) return int(it-names.begin());
        error("unsupported value");
        return fallback;
    }
    bool flag(bool fallback) const {
        if (auto b=get<bool>()) return *b;
        if (j) error("expected boolean");
        return fallback;
    }
    double number(double fallback, double lo=-1e6, double hi=1e6) const {
        if (j) {
            auto n=get<double>();
            if (n && *n>=lo && *n<=hi) return *n;
            error("expected number in ["+to_string(lo)+", "+to_string(hi)+"]");
        }
        return fallback;
    }
    int integer(int fallback,int lo,int hi) const {
        double n=number(fallback,lo,hi);
        if (trunc(n)!=n) error("expected integer");
        return int(n);
    }
    Vec3 vec(Vec3 fallback={}, bool positive=false) const {
        if (!j) return fallback;
        auto a=get<Json::Array>();
        if (!a || a->size()!=3) { error("expected three numbers"); return fallback; }
        double v[3]; int i=0;
        each([&](Field f){ v[i++]=f.number(1,positive ? 1e-6 : -1e6); });
        return {v[0],v[1],v[2]};
    }
    Vec3 scale() const {
        if (get<double>()) {
            double n=number(1,1e-6);
            return {n,n,n};
        }
        return vec({1,1,1},true);
    }
    Color color(Color fallback, bool literal=false) const {
        if (!j) return fallback;
        auto s=text();
        if (s.size()==7 && s[0]=='#' && s.find_first_not_of("0123456789abcdefABCDEF",1)==string::npos) {
            int rgb=stoi(s.substr(1),nullptr,16);
            return {double(rgb>>16),double((rgb>>8)&255),double(rgb&255)};
        }
        if (!literal && ctx.palette.count(s)) return ctx.palette.at(s);
        error("expected #rrggbb or known palette color");
        return fallback;
    }
};

vector<Key> keys(Field list, int frames, bool camera) {
    vector<Key> result;
    list.each([&](Field f){
        if (camera) f.fields({"frame","position","target","lens_mm","roll_deg","ease"},{"frame"});
        else f.fields({"frame","position","rotation","scale","ease"},{"frame"});
        Key k;
        k.frame=f["frame"].integer(0,0,frames-1);
        if (!result.empty() && k.frame<=result.back().frame) f["frame"].error("frames must increase");
        k.ease=Ease(f["ease"].choice({"linear","smooth","hold","ease_in","ease_out"}));
        if (f["position"].j) k.position=f["position"].vec();
        if (camera) {
            if (f["target"].j) k.target=f["target"].vec();
            if (f["lens_mm"].j) k.lens=f["lens_mm"].number(35,5,300);
            if (f["roll_deg"].j) k.roll=f["roll_deg"].number(0);
        } else {
            if (f["rotation"].j) k.rotation=f["rotation"].vec();
            if (f["scale"].j) k.scale=f["scale"].scale();
        }
        result.push_back(k);
    });
    return result;
}

Settings settings(Field f) {
    Settings s;
    f.fields({"width","height","fps","sensor_width_mm","sky_top","sky_bottom","ambient","sun_direction","fog"});
    s.width=f["width"].integer(s.width,16,4096);
    s.height=f["height"].integer(s.height,16,4096);
    s.fps=f["fps"].integer(s.fps,1,120);
    s.sensor=f["sensor_width_mm"].number(s.sensor,0.001);
    s.skyTop=f["sky_top"].color(s.skyTop);
    s.skyBottom=f["sky_bottom"].color(s.skyBottom);
    s.ambient=f["ambient"].number(s.ambient,0,1);
    s.sun=f["sun_direction"].vec(s.sun);
    if (!s.sun.x && !s.sun.y && !s.sun.z) f["sun_direction"].error("zero direction");
    auto fog=f["fog"];
    fog.fields({"enabled","start","end","color"});
    s.fog=fog["enabled"].flag(false);
    s.fogStart=fog["start"].number(s.fogStart,0);
    s.fogEnd=fog["end"].number(s.fogEnd,0);
    if (s.fogEnd<=s.fogStart) fog["end"].error("must exceed fog start");
    s.fogColor=fog["color"].color(s.fogColor);
    return s;
}

Object object(Field f, int total, int longest, int shots) {
    f.fields({"id","type","size","color","group","parent","transform","keys","visible","parts","time_base"},{"id","type"});
    Object o;
    o.id=f["id"].text();
    if (o.id.empty()) f["id"].error("empty id");
    o.type=Type(f["type"].choice({"box","sphere","cylinder","capsule","plane","mannequin","group"}));
    o.group=Group(f["group"].choice({"ground","set","prop","lead","secondary","crowd","fx"},2));
    o.size=f["size"].vec(o.size,true);
    o.color=f["color"].color(o.color);
    o.parent=f["parent"].text();
    if (f["parent"].j && o.parent.empty()) f["parent"].error("empty parent");
    auto t=f["transform"];
    t.fields({"position","rotation","scale"});
    o.base={t["position"].vec(),t["rotation"].vec(),t["scale"].scale()};
    o.local=f["time_base"].choice({"global","shot"});
    o.keys=keys(f["keys"],o.local ? longest : total,false);
    auto v=f["visible"];
    if (v.get<bool>()) o.visible=v.flag(true);
    else if (v.j) {
        o.visible=!v.get<Json::Array>();
        if (o.visible) v.fields({"except_shots"},{"except_shots"});
        (o.visible ? v["except_shots"] : v).each([&](Field x){ o.exceptions.insert(x.integer(1,1,shots)); });
    }
    auto p=f["parts"];
    if (p.j && o.type!=Type::Mannequin) p.error("mannequin only");
    p.fields({"height","head","torso","arms","legs"});
    o.height=p["height"].number(o.height,1e-6);
    o.head=p["head"].color(o.color); o.torso=p["torso"].color(o.color);
    o.arms=p["arms"].color(o.color); o.legs=p["legs"].color(o.color);
    return o;
}
}

Scene validate(const Json& root, std::vector<Issue>& issues, bool strict) {
    Context ctx{issues,strict,{}};
    Field r{ctx,&root,""};
    r.fields({"format","version","name","settings","palette","objects","shots"},
             {"format","version","name","objects","shots"});
    r["format"].choice({"graybox-scene"});
    r["version"].integer(1,1,1);
    Scene scene;
    scene.name=r["name"].text();
    if (scene.name.empty() || scene.name.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-")!=string::npos)
        r["name"].error("expected [a-z0-9-]+");
    auto pal=r["palette"];
    if (auto p=pal.get<Json::Object>()) {
        for (auto& kv:*p) ctx.palette[kv.first]=pal[kv.first].color({},true);
    } else if (pal.j) pal.error("expected object");
    scene.settings=settings(r["settings"]);
    int total=0,longest=0,limit=600*scene.settings.fps;
    r["shots"].each([&](Field f){
        f.fields({"name","frames","camera","notes"},{"name","frames","camera"});
        Shot s;
        s.name=f["name"].text(); s.notes=f["notes"].text();
        if (s.name.empty()) f["name"].error("empty shot name");
        s.frames=f["frames"].integer(1,1,limit);
        total=min(limit+1,total+s.frames);
        longest=max(longest,s.frames);
        auto c=f["camera"];
        c.fields({"position","target","lens_mm","roll_deg","keys"},{"position","target"});
        s.camera={c["position"].vec(),c["target"].vec(),c["lens_mm"].number(35,5,300),c["roll_deg"].number(0)};
        s.keys=keys(c["keys"],s.frames,true);
        bool moving=any_of(s.keys.begin(),s.keys.end(),[](const Key& k){ return k.position || k.target; });
        Vec3 delta=s.camera.target-s.camera.position;
        if (!moving && c["target"].j && c["position"].j && !delta.x && !delta.y && !delta.z)
            c["target"].error("camera position and target coincide");
        scene.shots.push_back(std::move(s));
    });
    if (total==0 || total>limit) r["shots"].error("expected 1 frame to 10 minutes");
    map<string,int> ids;
    r["objects"].each([&](Field f){
        auto o=object(f,total,longest,int(scene.shots.size()));
        if (!ids.emplace(o.id,int(scene.objects.size())).second) f["id"].error("duplicate id");
        scene.objects.push_back(std::move(o));
    });
    auto parentError=[&](int i,string msg){ issues.push_back({"objects["+to_string(i)+"].parent",msg,false}); };
    int n=int(scene.objects.size());
    for (int i=0;i<n;++i) {
        auto& o=scene.objects[i];
        if (o.parent.empty()) continue;
        if (!ids.count(o.parent)) parentError(i,"unknown parent");
        else o.parentIndex=ids.at(o.parent);
    }
    // Iterative parent walk avoids recursion on long chains and fixes evaluation order.
    vector<int> state(n);
    for (int i=0;i<n;++i) {
        vector<int> chain;
        int p=i;
        while (p>=0 && !state[p]) {
            chain.push_back(p); state[p]=1; p=scene.objects[p].parentIndex;
        }
        if (p>=0 && state[p]==1) parentError(p,"parent cycle");
        for (auto it=chain.rbegin();it!=chain.rend();++it) {
            state[*it]=2;
            scene.parentFirst.push_back(*it);
        }
    }
    return scene;
}
