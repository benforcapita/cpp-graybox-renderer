#include "geometry.h"

#include <algorithm>
#include <cassert>

int main() {
    Scene s;
    s.objects.resize(2);
    s.parentFirst={1,0};
    s.objects[1].type=Type::Group;
    s.objects[1].base.position={0,3,0};
    auto& o=s.objects[0];
    o.parentIndex=1;
    o.size={1,4,1};
    int counts[]={12,224,64,256,2,1272,0};
    double heights[]={4,8,4,4,0,1.7,0};
    for (int i=0;i<7;++i) {
        o.type=Type(i);
        auto m=geometry(s,0,1,0);
        assert(int(m.size())==counts[i]);
        double lo=3,hi=3;
        for (auto& t:m) {
            auto n=cross(t.b-t.a,t.c-t.a);
            assert(dot(n,n)>0);
            for (auto p:{t.a,t.b,t.c}) {
                lo=std::min(lo,p.y); hi=std::max(hi,p.y);
            }
        }
        assert(std::abs(hi-lo-heights[i])<1e-8);
        if (i==5) assert(lo==3);
    }
    o.type=Type::Box;
    s.objects[1].exceptions.insert(2);
    assert(geometry(s,1,2,0).empty());
}
