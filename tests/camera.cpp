#include "camera.h"

#include <cassert>

int main() {
    Camera c{{0,0,4},{},36,0};
    View v(c,{});
    auto p=v.project(v.cameraSpace({1,0,0}));
    assert(p.x==1440 && p.y==540 && p.z==.25);
    assert(std::abs(360/pi*std::atan(v.cx/v.focal)-53.13)<.01);
    c.roll=90;
    View rolled(c,{});
    assert(std::abs(rolled.cameraSpace({1,0,0}).y-1)<1e-9);
    c.target={0,100,4.00001};
    View vertical(c,{});
    assert(std::abs(dot(vertical.right,vertical.right)-1)<1e-9);
    assert(std::abs(dot(vertical.up,vertical.forward))<1e-9);
    auto a=matrix({{2,3,4},{0,0,90},{2,1,1}});
    auto b=matrix({{1,0,0},{},{1,1,1}});
    auto q=(a*b).point({1,0,0});
    assert(std::abs(q.x-2)<1e-9 && q.y==7 && q.z==4);
}
