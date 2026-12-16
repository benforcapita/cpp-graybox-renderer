#include "raster.h"

#include <algorithm>
#include <cctype>
#include <string_view>

// Five-bit rows, top to bottom. Unsupported glyphs use a question mark.
void label(Image& image,int x,int y,int scale,const std::string& text) {
    constexpr std::string_view chars="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 :-./_?";
    constexpr unsigned rows[][7]={
        {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{15,16,16,16,16,16,15},
        {30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
        {15,16,16,23,17,17,15},{17,17,17,31,17,17,17},{31,4,4,4,4,4,31},
        {7,2,2,2,2,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
        {17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},
        {30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
        {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},
        {17,17,17,17,17,10,4},{17,17,17,21,21,27,17},{17,17,10,4,10,17,17},
        {17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
        {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},
        {30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},
        {14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},
        {14,17,17,15,1,1,14},{},{0,4,4,0,4,4,0},{0,0,0,31,0,0,0},
        {0,0,0,0,0,6,6},{1,2,2,4,8,8,16},{0,0,0,0,0,0,31},{14,17,1,2,4,0,4}
    };
    static_assert(sizeof(rows)/sizeof(rows[0])==chars.size());
    auto rect=[&](int left,int top,int w,int h,Color c) {
        for (int j=std::max(0,top);j<std::min(image.h,top+h);++j)
            for (int i=std::max(0,left);i<std::min(image.w,left+w);++i) image.pixel(i,j,c);
    };
    rect(x,y,(4+6*int(text.size()))*scale,11*scale,{16,23,32});
    x+=2*scale;
    for (unsigned char c:text) {
        if (x>=image.w) break;
        if ((c&192)==128) continue;
        auto index=chars.find(char(std::toupper(c)));
        auto& glyph=rows[index==chars.npos ? chars.size()-1 : index];
        for (int j=0;j<7;++j) for (int i=0;i<5;++i)
            if (glyph[j]&(16>>i)) rect(x+i*scale,y+(2+j)*scale,scale,scale,{242,247,250});
        x+=6*scale;
    }
}
