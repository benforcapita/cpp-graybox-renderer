#include "png.h"

#include <algorithm>
#include <array>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace fs=std::filesystem;
namespace {
void big(Bytes& b,uint32_t n) {
    for (int shift=24;shift>=0;shift-=8) b.push_back(uint8_t(n>>shift));
}

void chunk(Bytes& b,const char* type,const Bytes& data) {
    static const auto table=[] {
        std::array<uint32_t,256> t{};
        for (unsigned i=0;i<256;++i) {
            unsigned c=i;
            for (int k=0;k<8;++k) c=(c>>1)^((c&1) ? 0xedb88320u : 0);
            t[i]=c;
        }
        return t;
    }();
    big(b,uint32_t(data.size()));
    auto start=b.size();
    b.insert(b.end(),type,type+4);
    b.insert(b.end(),data.begin(),data.end());
    uint32_t crc=~0u;
    for (size_t i=start;i<b.size();++i) crc=table[(crc^b[i])&255]^(crc>>8);
    big(b,~crc);
}
}

Bytes png(const Image& image) {
    Bytes out{137,80,78,71,13,10,26,10},header;
    big(header,image.w); big(header,image.h);
    header.insert(header.end(),{8,2,0,0,0});
    chunk(out,"IHDR",header);

    // Stored DEFLATE blocks start at byte boundaries; every scanline uses filter 0.
    Bytes z{0x78,0x01};
    size_t stride=image.w*3+1, total=stride*image.h;
    z.reserve(total+total/1000+16);
    uint32_t a=1,b=0;
    for (size_t pos=0;pos<total;) {
        uint16_t n=uint16_t(std::min<size_t>(65535,total-pos));
        z.insert(z.end(),{uint8_t(pos+n==total),uint8_t(n),uint8_t(n>>8),uint8_t(~n),uint8_t(~(n>>8))});
        for (size_t end=pos+n;pos<end;) {
            size_t col=pos%stride;
            if (!col) { z.push_back(0); ++pos; continue; }
            size_t run=std::min(end-pos,stride-col);
            auto src=image.rgb.begin()+(pos-pos/stride-1);
            z.insert(z.end(),src,src+run);
            pos+=run;
        }
        for (size_t i=z.size()-n;i<z.size();++i) {
            a+=z[i]; if (a>=65521) a-=65521;
            b+=a; if (b>=65521) b-=65521;
        }
    }
    big(z,(b<<16)|a);
    chunk(out,"IDAT",z);
    chunk(out,"IEND",{});
    return out;
}

void save(const fs::path& path,const void* data,size_t size) {
    std::ofstream file(path,std::ios::binary);
    file.write(static_cast<const char*>(data),size);
    file.close();
    if (!file) throw Failure(5,"cannot write "+path.string());
}

void prepare(const fs::path& path,bool force) {
    if (fs::is_symlink(path) || (fs::exists(path) && (!force || !fs::is_regular_file(path))))
        throw Failure(5,"refusing to overwrite "+path.string());
    if (path.has_parent_path()) fs::create_directories(path.parent_path());
}

std::string padded(int n,int digits) {
    std::ostringstream s;
    s << std::setfill('0') << std::setw(digits) << n;
    return s.str();
}

fs::path versionDir(const std::string& name) {
    auto root=fs::path("renders")/name;
    fs::create_directories(root);
    for (int n=1;;++n) {
        auto dir=root/("v"+padded(n,3));
        if (fs::create_directory(dir)) return dir;
    }
}
