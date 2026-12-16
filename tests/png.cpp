#include "png.h"

#include <cassert>

int main() {
    Image image(257,200);
    for (size_t i=0;i<image.rgb.size();++i) image.rgb[i]=uint8_t(i*137);
    auto encoded=png(image);
    size_t pos=43;
    Bytes raw;
    bool last=false;
    while (!last) {
        last=encoded.at(pos++);
        int length=encoded.at(pos)+256*encoded.at(pos+1);
        assert(length+encoded.at(pos+2)+256*encoded.at(pos+3)==65535);
        pos+=4;
        for (int i=0;i<length;++i) raw.push_back(encoded.at(pos++));
    }
    assert(raw.size()==image.rgb.size()+image.h);
    size_t i=0;
    for (int y=0;y<image.h;++y) {
        assert(raw.at(i++)==0);
        for (int x=0;x<image.w*3;++x) assert(raw.at(i++)==image.rgb[y*image.w*3+x]);
    }
}
