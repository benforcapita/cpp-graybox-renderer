#include "scene.h"

#include <filesystem>
#include <fstream>

std::string readScene(const std::string& path) {
    std::error_code ec;
    if (!std::filesystem::is_regular_file(path,ec)) throw Failure(4,"not a readable file: "+path);
    std::ifstream in(path, std::ios::binary);
    if (!in) throw Failure(4, "cannot open " + path);
    std::string text;
    char block[8192];
    while (in) {
        in.read(block, sizeof block);
        text.append(block, in.gcount());
        if (text.size() > 10 * 1024 * 1024) throw Failure(3, "scene exceeds 10 MiB");
    }
    if (in.bad()) throw Failure(4, "cannot read " + path);
    return text;
}
