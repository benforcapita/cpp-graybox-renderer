#pragma once

#include "png.h"

std::string sha256(const void* data,size_t size);
std::string fileHash(const std::filesystem::path& file);
struct RenderOptions {
    Style style;
    bool force=false,pngs=true,mp4=false;
    int shot=0,start=-1,count=0,threads=1;
    double scale=1;
    std::string out;
};
void render(const Scene& scene,const Timeline& t,const RenderOptions& o,
            const std::string& input,const std::string& version);
