#include "cli.h"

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

int run_cli(int argc, char* argv[]) {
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
    std::cerr << "Usage: graybox --version | doctor\n";
    return 2;
}
