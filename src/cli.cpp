#include "cli.h"
#include "scene.h"
#include "timeline.h"
#include "png.h"
#include "manifest.h"
#include "encode.h"

#include <charconv>
#include <iostream>
#include <string_view>
#include <unistd.h>

namespace {
namespace fs=std::filesystem;

struct Options : RenderOptions {
    bool json=false,strict=false;
    int number=-1,fps=0;
    std::string at;
};

int integer(const std::string& s,int minimum) {
    int n=0;
    auto end=s.data()+s.size();
    auto result=std::from_chars(s.data(),end,n);
    if (result.ec!=std::errc{} || result.ptr!=end || n<minimum)
        throw Failure(2,"invalid integer: "+s);
    return n;
}

Options options(const std::string& cmd,int argc,char** argv) {
    Options o;
    std::set<std::string> seen;
    for (int i=3;i<argc;++i) {
        std::string a=argv[i];
        if (!seen.insert(a).second) throw Failure(2,"duplicate option: "+a);
        auto next=[&]() -> std::string {
            if (++i==argc || !*argv[i] || std::string_view(argv[i]).substr(0,2)=="--")
                throw Failure(2,"missing value for "+a);
            return argv[i];
        };
        if (cmd=="encode" && a=="--fps") o.fps=integer(next(),1);
        else if (cmd!="encode" && a=="--strict") o.strict=true;
        else if ((cmd=="validate" || cmd=="info") && a=="--json") o.json=true;
        else if (cmd=="validate" || cmd=="info") throw Failure(2,"unknown option: "+a);
        else if (a=="--out") o.out=next();
        else if (a=="--force") o.force=true;
        else if (cmd=="encode") throw Failure(2,"unknown option: "+a);
        else if (a=="--overlay") o.style.overlay=true;
        else if (a=="--pass") {
            auto mode=next();
            if (mode=="wire") o.style.pass=Pass::Wire;
            else if (mode=="depth") o.style.pass=Pass::Depth;
            else if (mode=="ids") o.style.pass=Pass::Ids;
            else if (mode!="guide") throw Failure(2,"unknown pass: "+mode);
        }
        else if (cmd=="sheet") throw Failure(2,"unknown option: "+a);
        else if (a=="--shot") o.shot=integer(next(),1);
        else if (cmd=="still" && a=="--frame") o.number=integer(next(),0);
        else if (cmd=="still" && a=="--at") o.at=next();
        else if (cmd=="render" && a=="--start") o.start=integer(next(),0);
        else if (cmd=="render" && a=="--frames") o.count=integer(next(),1);
        else if (cmd=="render" && a=="--threads") o.threads=integer(next(),1);
        else if (cmd=="render" && (a=="--png" || a=="--no-png")) o.pngs=a=="--png";
        else if (cmd=="render" && (a=="--mp4" || a=="--no-mp4")) o.mp4=a=="--mp4";
        else if (a=="--scale") {
            std::string v=next();
            if (v=="0.5") o.scale=.5;
            else if (v=="0.25") o.scale=.25;
            else if (v!="1" && v!="1.0") throw Failure(2,"scale must be 1, 0.5 or 0.25");
        } else throw Failure(2,"unknown option: "+a);
    }
    if ((!o.pngs && !o.mp4) || (seen.count("--png") && seen.count("--no-png")) ||
        (seen.count("--mp4") && seen.count("--no-mp4"))) throw Failure(2,"invalid output selection");
    return o;
}

int still(const Scene& scene,const Timeline& t,const Options& o) {
    if ((o.shot>0)==(o.number>=0) || (!o.shot && !o.at.empty()))
        throw Failure(2,"select --shot N [--at start|middle|end] or --frame F");
    int n=o.number;
    std::string name;
    if (o.shot) {
        if (o.shot>int(t.spans.size())) throw Failure(2,"shot out of range");
        auto span=t.spans[o.shot-1];
        auto at=o.at.empty() ? "start" : o.at;
        if (at=="start") n=span.start;
        else if (at=="middle") n=(span.start+span.end+1)/2;
        else if (at=="end") n=span.end;
        else throw Failure(2,"invalid --at");
        name="still_sh"+padded(o.shot,2)+"_"+at+".png";
    } else name="still_f"+padded(n,6)+".png";
    auto bytes=png(frame(scene,t,n,o.style));
    fs::path path=o.out.empty() ? versionDir(scene.name)/name : fs::path(o.out);
    prepare(path,o.force);
    save(path,bytes.data(),bytes.size());
    std::cout << "Frame " << n << ": " << path.string() << '\n';
    return 0;
}

#ifdef __clang__
constexpr auto compiler = __VERSION__;
#else
constexpr auto compiler = "GCC " __VERSION__;
#endif

int doctor() {
    bool ffmpeg=false,x264=false;
    try {
        ffmpegVersion();
        ffmpeg=true;
        x264=hasEncoder();
    } catch (const Failure& e) {
        std::cerr << e.what() << '\n';
    }
    const bool writable=access(".",W_OK)==0;

    std::cout << "Compiler: " << compiler << " (C++17)\n"
              << "FFmpeg: " << (ffmpeg ? "present" : "missing or failed") << '\n'
              << "libx264: " << (x264 ? "available" : "unavailable") << '\n'
              << "Current directory: " << (writable ? "writable" : "not writable") << '\n';
    return x264 ? 0 : 6;
}

}  // namespace

int run_cli(int argc, char* argv[]) try {
    if (argc == 2) {
        const std::string_view command = argv[1];
        if (command == "--version") {
            std::cout << GRAYBOX_COMMIT << '\n';
            return 0;
        }
        if (command == "doctor") {
            return doctor();
        }
    }
    std::string cmd=argc>1 ? argv[1] : "";
    if (argc>=3 && cmd=="encode") {
        auto o=options(cmd,argc,argv);
        if (!o.fps || o.fps>120 || o.out.empty()) throw Failure(2,"encode DIR --fps 1..120 --out FILE.mp4");
        encode(argv[2],0,0,o.fps,o.out,o.force);
        return 0;
    }
    if (argc>=3 && (cmd=="validate" || cmd=="info" || cmd=="still" || cmd=="render" || cmd=="sheet")) {
        auto o=options(cmd,argc,argv);
        bool json=o.json;
        std::vector<Issue> issues;
        auto text=readScene(argv[2]);
        Scene scene;
        try { scene=validate(Json::parse(text),issues,o.strict); }
        catch (const JsonError& e) { issues.push_back({"$",e.what(),false}); }
        Json::Array report;
        bool valid=true;
        for (auto& i:issues) {
            valid &= i.warning;
            if (json && (cmd=="validate" || !i.warning)) report.emplace_back(Json::Object{{"path",i.path},{"message",i.message},{"warning",i.warning}});
            else std::cerr << (i.warning ? "warning: " : "") << i.path << ": " << i.message << '\n';
        }
        if (valid && cmd=="sheet") {
            sheet(scene,Timeline(scene),o.style,o.out,o.force);
        } else if (valid && (cmd=="still" || cmd=="render")) {
            scene.settings.width=int(scene.settings.width*o.scale);
            scene.settings.height=int(scene.settings.height*o.scale);
            if (cmd=="still") return still(scene,Timeline(scene),o);
            render(scene,Timeline(scene),o,text,GRAYBOX_COMMIT);
        } else if (valid && cmd=="info") {
            Timeline t(scene);
            if (json) std::cout << t.info(scene).dump() << '\n';
            else t.print(scene);
        } else if (json) std::cout << Json(report).dump() << '\n';
        else if (valid) std::cout << "Valid: " << scene.name << '\n';
        return valid ? 0 : 3;
    }
    std::cerr << "Usage: graybox --version | doctor | validate|info|still|render|sheet SCENE [options] | encode DIR --fps N --out FILE.mp4\n";
    return 2;
} catch (const Failure& e) {
    std::cerr << e.what() << '\n';
    return e.code;
} catch (const fs::filesystem_error& e) {
    std::cerr << e.what() << '\n';
    return 5;
} catch (const std::exception& e) {
    std::cerr << "Internal error: " << e.what() << '\n';
    return 7;
}
