#include "raster.h"
#include "eval.h"
#include "png.h"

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
    Pass pass;
    Image image;
    std::vector<double> depth;
    Raster(const Settings& settings,Pass mode) : s(settings),pass(mode),image(s.width,s.height),depth(s.width*s.height) {
        for (int y=0;y<s.height;++y) {
            double t=double(y)/(s.height-1);
            Color sky=pass==Pass::Ids || pass==Pass::Depth ? Color{} : s.skyTop*(1-t)+s.skyBottom*t;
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
            if (pass==Pass::Depth) {
                double grey=255/(1+.1/inv);
                pixel={grey,grey,grey};
            } else if (pass==Pass::Wire) {
                auto edge=[](const Edge& e,double d){return d*d<.49*(e.dx*e.dx+e.dy*e.dy);};
                pixel=edge(e0,u)||edge(e1,v)||edge(e2,w) ? Color{197,229,239} : color*.35;
            } else if (pass==Pass::Guide && s.fog) {
                double f=std::clamp((1/inv-s.fogStart)/(s.fogEnd-s.fogStart),0.,1.);
                pixel=pixel*(1-f)+s.fogColor*f;
            }
            image.pixel(x,y,pixel);
        }
    }
};
}

Image draw(const Mesh& mesh,const Camera& camera,const Settings& s,Pass pass) {
    View view(camera,s);
    Raster raster(s,pass);
    Vec3 sun=unit(s.sun);
    for (auto& t:mesh) {
        Vec3 input[]={view.cameraSpace(t.a),view.cameraSpace(t.b),view.cameraSpace(t.c)};
        Vec3 polygon[4];
        int count=clip(input,polygon);
        if (count<3) continue;
        Vec3 normal=unit(cross(t.b-t.a,t.c-t.a));
        double light=s.ambient+(1-s.ambient)*std::max(0.,dot(normal,sun));
        constexpr Color ids[]={{114,135,102},{120,125,153},{244,183,56},{242,62,58},
                               {49,151,245},{174,88,209},{31,226,190}};
        auto color=pass==Pass::Ids ? ids[int(t.group)] : t.color*light;
        for (int i=0;i<count;++i) polygon[i]=view.project(polygon[i]);
        for (int i=2;i<count;++i)
            raster.triangle(polygon[0],polygon[i-1],polygon[i],color);
    }
    return std::move(raster.image);
}

Image frame(const Scene& scene,const Timeline& timeline,int number,Style style) {
    auto [index,local]=timeline.locate(number);
    auto camera=evaluate(scene.shots[index-1],local);
    auto image=draw(geometry(scene,number,index,local),camera,scene.settings,style.pass);
    if (style.overlay) {
        int scale=std::max(1,image.w/640);
        int fps=scene.settings.fps, seconds=number/fps;
        auto tc=padded(seconds/3600,2)+":"+padded(seconds/60%60,2)+":"+
                padded(seconds%60,2)+":"+padded(number%fps,2);
        label(image,0,0,scale,scene.shots[index-1].name);
        label(image,0,image.h-11*scale,scale,"F "+padded(number,6)+"  "+tc);
    }
    return image;
}
