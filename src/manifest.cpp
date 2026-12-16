#include "manifest.h"
#include "encode.h"

#include <algorithm>
#include <chrono>
#include <ctime>
#include <future>
#include <iostream>

namespace fs=std::filesystem;
namespace {
using namespace std;
Json vec(Vec3 p) { return Json::Array{p.x,p.y,p.z}; }
Json metadata(const Settings& s) {
    return Json::Object{{"width",s.width},{"height",s.height},{"fps",s.fps},
        {"ambient",s.ambient},{"sensor_width_mm",s.sensor},{"sun_direction",vec(s.sun)},
        {"sky_top",vec(s.skyTop)},{"sky_bottom",vec(s.skyBottom)},
        {"fog",Json::Object{{"enabled",s.fog},{"start",s.fogStart},{"end",s.fogEnd},{"color",vec(s.fogColor)}}}};
}
string timestamp() {
    time_t now=time(nullptr);
    char text[32];
    strftime(text,sizeof text,"%Y-%m-%dT%H:%M:%SZ",gmtime(&now));
    return text;
}

pair<int,int> range(const Timeline& t,const RenderOptions& o) {
    if (o.shot) {
        if (o.shot>int(t.spans.size()) || o.start!=-1 || o.count) throw Failure(2,"invalid shot selection");
        auto span=t.spans[o.shot-1];
        return {span.start,span.end};
    }
    if (o.start==-1 && !o.count) return {0,t.total-1};
    if (o.start<0 || !o.count || o.count>t.total-o.start) throw Failure(2,"invalid --start/--frames range");
    return {o.start,o.start+o.count-1};
}
}

void render(const Scene& scene,const Timeline& t,const RenderOptions& o,
            const std::string& input,const std::string& version) {
    using namespace std;
    auto [first,last]=range(t,o);
    if (o.threads>16) throw Failure(2,"maximum 16 threads");
    fs::path dir=o.out.empty() ? versionDir(scene.name) : fs::path(o.out);
    if (!o.out.empty() && !fs::create_directories(dir) && !o.force)
        throw Failure(5,"output directory already exists: "+dir.string());
    auto sub=fs::path("frames")/o.style.name();
    auto path=dir/"manifest.json";
    prepare(path,o.force);
    auto start=chrono::steady_clock::now();
    Json::Object manifest{{"scene_name",scene.name},{"scene_sha256",sha256(input.data(),input.size())},
        {"tool_version",version},{"settings",metadata(scene.settings)},{"pass",o.style.name()},
        {"overlay",o.style.overlay},{"scale",o.scale},{"range",Json::Object{{"start",first},{"end",last}}},
        {"shots",*t.info(scene).find("shots")},{"frame_count",last-first+1},{"created_at",timestamp()},
        {"ffmpeg_version",Json{}},{"status","INCOMPLETE"},{"outputs",Json::Array{}}};
    auto flush=[&] {
        chrono::duration<double> elapsed=chrono::steady_clock::now()-start;
        manifest["render_seconds"]=elapsed.count();
        auto text=Json(manifest).dump()+"\n";
        auto tmp=dir/"manifest.json.tmp";
        prepare(tmp,o.force);
        save(tmp,text.data(),text.size());
        fs::rename(tmp,path);
    };
    flush();
    if (o.pngs) {
        if (fs::is_symlink(dir/"frames") || fs::is_symlink(dir/sub))
            throw Failure(5,"output frame directory is a symbolic link");
        fs::create_directories(dir/sub);
    }
    Json::Array outputs;
    auto produce=[&](int number) {
        auto name=sub/("frame_"+padded(number,6)+".png");
        auto bytes=png(frame(scene,t,number,o.style));
        prepare(dir/name,o.force);
        save(dir/name,bytes.data(),bytes.size());
        return Json(Json::Object{{"path",name.string()},{"sha256",sha256(bytes.data(),bytes.size())}});
    };
    // Limit in-flight image memory and collect hashes in frame order.
    auto policy=o.threads==1 ? launch::deferred : launch::async;
    for (int i=first;o.pngs && i<=last;i+=o.threads) {
        vector<future<Json>> batch;
        for (int n=i;n<=min(last,i+o.threads-1);++n) batch.push_back(async(policy,produce,n));
        for (auto& result:batch) outputs.push_back(result.get());
    }
    manifest["outputs"]=std::move(outputs);
    if (o.mp4) {
        flush();
        manifest["ffmpeg_version"]=ffmpegVersion();
        auto name=scene.name+"-"+o.style.name()+(o.shot ? "-sh"+padded(o.shot,2) : "")+".mp4";
        if (o.pngs) encode(dir/sub,first,last-first+1,scene.settings.fps,dir/name,o.force);
        else streamVideo(scene.settings,first,last,dir/name,o.force,
                         [&](int n){return frame(scene,t,n,o.style);});
        std::get<Json::Array>(manifest["outputs"].value).emplace_back(
            Json::Object{{"path",name},{"sha256",fileHash(dir/name)}});
    }
    manifest["status"]="COMPLETE";
    flush();
    cout << last-first+1 << " frames: " << path.string() << '\n';
}
