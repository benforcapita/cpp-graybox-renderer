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
enum class Pass { Guide, Wire, Depth, Ids };
struct Style {
    Pass pass=Pass::Guide;
    bool overlay=false;
    std::string name() const {
        constexpr const char* names[]={"guide","wire","depth","ids"};
        return names[int(pass)];
    }
};
void label(Image& image,int x,int y,int scale,const std::string& text);
Image draw(const Mesh& mesh,const Camera& camera,const Settings& settings,Pass pass=Pass::Guide);
Image frame(const Scene& scene,const Timeline& timeline,int number,Style style={});
