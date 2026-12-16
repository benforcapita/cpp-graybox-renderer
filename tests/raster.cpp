#include "raster.h"

#include <algorithm>
#include <cassert>
#include <chrono>
#include <iostream>

int main(int argc,char** argv) {
    Scene scene;
    scene.settings.width=scene.settings.height=64;
    scene.settings.ambient=1;
    scene.objects.resize(2);
    scene.parentFirst={0,1};
    scene.objects[0].color={255,0,0};
    scene.objects[1].color={0,255,0};
    scene.objects[1].base.position.z=1;
    Camera c{{0,0,4},{},36,0};
    auto mesh=geometry(scene,0,1,0);
    auto img=draw(mesh,c,scene.settings);
    int center=(32*64+32)*3;
    assert(img.rgb[center+1]==255 && img.rgb.front()!=img.rgb[63*64*3]);
    std::reverse(mesh.begin(),mesh.end());
    assert(draw(mesh,c,scene.settings).rgb==img.rgb);
    auto ids=draw(mesh,c,scene.settings,Pass::Ids);
    auto depth=draw(mesh,c,scene.settings,Pass::Depth);
    assert(ids.rgb[center]==244 && ids.rgb.front()==0);
    assert(depth.rgb[center]==depth.rgb[center+1] && depth.rgb[center]>0);
    assert(draw(mesh,c,scene.settings,Pass::Wire).rgb!=img.rgb);
    Mesh near={{{-1,-1,3},{1,-1,3},{0,1,4.2},{1,2,3},Group::Prop}};
    assert(draw(near,c,scene.settings).rgb[center]==1);
    scene.settings.fog=true;
    scene.settings.fogStart=0; scene.settings.fogEnd=1;
    assert(draw(mesh,c,scene.settings).rgb[center]==206);
    if (argc>1) {
        std::vector<Issue> issues;
        auto s=validate(Json::parse(readScene(argv[1])),issues);
        assert(issues.empty());
        auto start=std::chrono::steady_clock::now();
        auto result=frame(s,Timeline(s),0);
        std::chrono::duration<double> elapsed=std::chrono::steady_clock::now()-start;
        std::cout << result.w << "x" << result.h << " frame: " << elapsed.count() << " s\n";
    }
}
