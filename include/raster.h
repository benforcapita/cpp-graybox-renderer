#pragma once

#include "geometry.h"
#include "timeline.h"

#include <cstdint>

struct Image {
    int w,h;
    std::vector<uint8_t> rgb;
    Image(int width,int height);
    void pixel(int x,int y,Color c);
};
Image draw(const Mesh& mesh,const Camera& camera,const Settings& settings);
Image frame(const Scene& scene,const Timeline& timeline,int number);
