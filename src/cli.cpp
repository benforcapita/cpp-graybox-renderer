#include "cli.h"
#include "scene.h"
#include "timeline.h"

#include <cstdlib>
#include <iostream>
#include <string_view>

namespace {

#ifdef __clang__
constexpr auto compiler = __VERSION__;
#else
constexpr auto compiler = "GCC " __VERSION__;
#endif

int doctor() {
    // Only fixed probes go to the command processor, never CLI or scene data.
    const bool ffmpeg = std::system("ffmpeg -version >/dev/null 2>&1") == 0;
    const bool x264 = ffmpeg && std::system(R"(
        encoders=$(ffmpeg -hide_banner -encoders 2>/dev/null) || exit 1
        while read -r flags name description; do
            if [ "$name" = libx264 ]; then exit 0; fi
        done <<EOF
$encoders
EOF
        exit 1
    )") == 0;
    const bool writable = std::system("test -w .") == 0;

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
    if (argc>=3 && (cmd=="validate" || cmd=="info")) {
        bool json=false, strict=false;
        for (int i=3;i<argc;++i) {
            std::string arg=argv[i];
            if (arg=="--json") json=true;
            else if (arg=="--strict") strict=true;
            else throw Failure(2,"unknown option: "+arg);
        }
        std::vector<Issue> issues;
        auto text=readScene(argv[2]);
        Scene scene;
        try { scene=validate(Json::parse(text),issues,strict); }
        catch (const JsonError& e) { issues.push_back({"$",e.what(),false}); }
        Json::Array report;
        bool valid=true;
        for (auto& i:issues) {
            valid &= i.warning;
            if (json && (cmd=="validate" || !i.warning)) report.emplace_back(Json::Object{{"path",i.path},{"message",i.message},{"warning",i.warning}});
            else std::cerr << (i.warning ? "warning: " : "") << i.path << ": " << i.message << '\n';
        }
        if (valid && cmd=="info") {
            Timeline t(scene);
            if (json) std::cout << t.info(scene).dump() << '\n';
            else t.print(scene);
        } else if (json) std::cout << Json(report).dump() << '\n';
        else if (valid) std::cout << "Valid: " << scene.name << '\n';
        return valid ? 0 : 3;
    }
    std::cerr << "Usage: graybox --version | doctor | validate|info SCENE [--json] [--strict]\n";
    return 2;
} catch (const Failure& e) {
    std::cerr << e.what() << '\n';
    return e.code;
} catch (const std::exception& e) {
    std::cerr << "Internal error: " << e.what() << '\n';
    return 7;
}
