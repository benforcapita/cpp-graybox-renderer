#include "manifest.h"

#include <array>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace {
constexpr uint32_t rotate(uint32_t v,unsigned n) { return (v>>n)|(v<<(32-n)); }
using State=std::array<uint32_t,8>;

// SHA-256 message schedule and compression (FIPS 180-4, section 6.2).
void compress(State& state,const uint8_t* block) {
    constexpr uint32_t k[]={
        0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
        0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
        0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
        0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
        0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
        0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
        0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
        0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
    };
    uint32_t w[64]{};
    for (int i=0;i<64;++i) w[i/4]=(w[i/4]<<8)|block[i];
    for (int i=16;i<64;++i) {
        auto x=w[i-15],y=w[i-2];
        w[i]=w[i-16]+(rotate(x,7)^rotate(x,18)^(x>>3))+w[i-7]+(rotate(y,17)^rotate(y,19)^(y>>10));
    }
    auto [a,b,c,d,e,f,g,h]=state;
    for (int i=0;i<64;++i) {
        auto first=h+(rotate(e,6)^rotate(e,11)^rotate(e,25))+((e&f)^(~e&g))+k[i]+w[i];
        auto second=(rotate(a,2)^rotate(a,13)^rotate(a,22))+((a&b)^(a&c)^(b&c));
        h=g; g=f; f=e; e=d+first; d=c; c=b; b=a; a=first+second;
    }
    State result{a,b,c,d,e,f,g,h};
    for (size_t i=0;i<8;++i) state[i]+=result[i];
}
constexpr State initial{0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
std::string finish(State s,const uint8_t* p,size_t size,uint64_t bits) {
    while (size>=64) { compress(s,p); p+=64; size-=64; }
    uint8_t tail[128]{};
    if (size) std::memcpy(tail,p,size);
    tail[size]=128;
    int length=size<56 ? 64 : 128;
    for (int i=0;i<8;++i) tail[length-i-1]=uint8_t(bits>>(8*i));
    compress(s,tail);
    if (length==128) compress(s,tail+64);
    std::ostringstream out;
    out << std::hex << std::setfill('0');
    for (auto word:s) out << std::setw(8) << word;
    return out.str();
}
}

std::string sha256(const void* data,size_t size) {
    return finish(initial,static_cast<const uint8_t*>(data),size,uint64_t(size)*8);
}

std::string fileHash(const std::filesystem::path& file) {
    std::ifstream input(file,std::ios::binary);
    State state=initial;
    uint8_t block[65536];
    uint64_t bytes=0;
    while (input.read(reinterpret_cast<char*>(block),sizeof block)) {
        for (size_t i=0;i<sizeof block;i+=64) compress(state,block+i);
        bytes+=sizeof block;
    }
    if (!input.eof() || input.bad()) throw Failure(5,"cannot hash "+file.string());
    return finish(state,block,input.gcount(),(bytes+input.gcount())*8);
}
