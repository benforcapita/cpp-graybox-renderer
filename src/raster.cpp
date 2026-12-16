#include "raster.h"
#include "eval.h"

#include <algorithm>

Image::Image(int width,int height) : w(width),h(height),rgb(size_t(w)*h*3) {}

void Image::pixel(int x,int y,Color c) {
    auto p=rgb.data()+3*(y*w+x);
    auto byte=[](double v){ return uint8_t(std::clamp(v,0.,255.)+.5); };
    p[0]=byte(c.x); p[1]=byte(c.y); p[2]=byte(c.z);
}

namespace {
constexpr double nearZ=.05;
int clip(const Vec3* input,Vec3* output) {
    int count=0;
    Vec3 a=input[2];
    for (int i=0;i<3;++i) {
        Vec3 b=input[i];
        if ((a.z>=nearZ)!=(b.z>=nearZ)) {
            auto p=a+(b-a)*((nearZ-a.z)/(b.z-a.z));
            p.z=nearZ;
            output[count++]=p;
        }
        if (b.z>=nearZ) output[count++]=b;
        a=b;
    }
    return count;
}

struct Edge {
    double dx,dy,k;
    bool inclusive;
    Edge(Vec3 a,Vec3 b) : dx(a.y-b.y),dy(b.x-a.x),k(a.x*b.y-a.y*b.x),
                          inclusive(dx>0 || (dx==0 && dy>0)) {}
    double at(double x,double y) const { return dx*x+dy*y+k; }
    bool outside(double d) const { return d<0 || (d==0 && !inclusive); }
};

struct Raster {
    const Settings& s;
    Image image;
    std::vector<double> depth;
    explicit Raster(const Settings& settings) : s(settings),image(s.width,s.height),depth(s.width*s.height) {
        for (int y=0;y<s.height;++y) {
            double t=double(y)/(s.height-1);
            Color sky=s.skyTop*(1-t)+s.skyBottom*t;
            for (int x=0;x<s.width;++x) image.pixel(x,y,sky);
        }
    }

    void triangle(Vec3 a,Vec3 b,Vec3 c,Color color) {
        double area=Edge(a,b).at(c.x,c.y);
        if (std::abs(area)<1e-10) return;
        if (area<0) { std::swap(b,c); area=-area; }
        Edge e0(b,c), e1(c,a), e2(a,b);
        auto bound=[](double x,int limit){return int(std::clamp(x,0.,double(limit)));};
        int x0=bound(std::min({a.x,b.x,c.x}),s.width);
        int x1=bound(std::ceil(std::max({a.x,b.x,c.x})),s.width);
        int y0=bound(std::min({a.y,b.y,c.y}),s.height);
        int y1=bound(std::ceil(std::max({a.y,b.y,c.y})),s.height);
        for (int y=y0;y<y1;++y) for (int x=x0;x<x1;++x) {
            double u=e0.at(x+.5,y+.5),v=e1.at(x+.5,y+.5),w=e2.at(x+.5,y+.5);
            if (e0.outside(u) || e1.outside(v) || e2.outside(w)) continue;
            // Reciprocal camera depth varies linearly in screen space.
            double inv=(u*a.z+v*b.z+w*c.z)/area;
            auto& previous=depth[y*s.width+x];
            if (inv<=previous) continue;
            previous=inv;
            Color pixel=color;
            if (s.fog) {
                double f=std::clamp((1/inv-s.fogStart)/(s.fogEnd-s.fogStart),0.,1.);
                pixel=pixel*(1-f)+s.fogColor*f;
            }
            image.pixel(x,y,pixel);
        }
    }
};
}

Image draw(const Mesh& mesh,const Camera& camera,const Settings& s) {
    View view(camera,s);
    Raster raster(s);
    Vec3 sun=unit(s.sun);
    for (auto& t:mesh) {
        Vec3 input[]={view.cameraSpace(t.a),view.cameraSpace(t.b),view.cameraSpace(t.c)};
        Vec3 polygon[4];
        int count=clip(input,polygon);
        if (count<3) continue;
        Vec3 normal=unit(cross(t.b-t.a,t.c-t.a));
        double light=s.ambient+(1-s.ambient)*std::max(0.,dot(normal,sun));
        for (int i=0;i<count;++i) polygon[i]=view.project(polygon[i]);
        for (int i=2;i<count;++i)
            raster.triangle(polygon[0],polygon[i-1],polygon[i],t.color*light);
    }
    return std::move(raster.image);
}

Image frame(const Scene& scene,const Timeline& timeline,int number) {
    auto [index,local]=timeline.locate(number);
    auto camera=evaluate(scene.shots[index-1],local);
    return draw(geometry(scene,number,index,local),camera,scene.settings);
}
