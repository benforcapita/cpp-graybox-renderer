#include "geometry.h"
#include "eval.h"

#include <algorithm>

namespace {
struct Builder {
    Mesh& mesh;
    Matrix world;
    Group group;

    void tri(Vec3 a,Vec3 b,Vec3 c,Color color) {
        if (mesh.size()>=1000000) throw Failure(3,"triangle budget exceeded");
        mesh.push_back({world.point(a),world.point(b),world.point(c),color,group});
    }
    void quad(Vec3 center,Vec3 u,Vec3 v,Color color) {
        tri(center-u-v,center+u-v,center+u+v,color);
        tri(center-u-v,center+u+v,center-u+v,color);
    }
    void box(Vec3 p,Vec3 size,Color color) {
        Vec3 x{size.x/2,0,0},y{0,size.y/2,0},z{0,0,size.z/2};
        for (double sign:{-1.,1.}) {
            quad(p+x*sign,y*sign,z,color);
            quad(p+y*sign,z*sign,x,color);
            quad(p+z*sign,x*sign,y,color);
        }
    }

    // Revolve a bottom-to-top profile. The first and last rings are poles.
    void round(Vec3 p,Vec3 size,Type type,Color color) {
        constexpr int sides=16;
        double half=size.y/2;
        std::vector<std::pair<double,double>> profile;
        if (type==Type::Cylinder) profile={{0,-half},{1,-half},{1,half},{0,half}};
        else {
            double cap=type==Type::Sphere ? size.y : std::min(size.x,half);
            double stem=type==Type::Sphere ? 0 : half-cap;
            for (int j=-4;j<=4;++j) {
                double angle=j*pi/8;
                profile.emplace_back(std::abs(j)==4 ? 0 : std::cos(angle),
                                     cap*std::sin(angle)+(j>0 ? stem : -stem));
                if (j==0 && stem>0) profile.emplace_back(1,stem);
            }
        }
        Vec3 prev[sides]{};
        for (size_t j=0;j<profile.size();++j) {
            auto [r,y]=profile[j];
            Vec3 ring[sides];
            for (int i=0;i<sides;++i) {
                double a=2*pi*i/sides;
                ring[i]=p+Vec3{size.x*r*std::cos(a),y,size.z*r*std::sin(a)};
            }
            if (j) for (int i=0;i<sides;++i) {
                int next=(i+1)%sides;
                if (r) tri(prev[i],ring[i],ring[next],color);
                if (j>1) tri(prev[i],ring[next],prev[next],color);
            }
            std::copy_n(ring,sides,prev);
        }
    }
    void build(const Object& o) {
        switch (o.type) {
        case Type::Group: break;
        case Type::Box: box({},o.size,o.color); break;
        case Type::Plane: quad({},{0,0,o.size.z/2},{o.size.x/2,0,0},o.color); break;
        case Type::Mannequin:
            world=world*matrix({{},{},{o.height,o.height,o.height}});
            round({0,.92,0},{.072,.08,.075},Type::Sphere,o.head);
            box({0,.66,0},{.235,.36,.145},o.torso);
            for (double side:{-1.,1.}) {
                round({side*.16,.62,0},{.038,.405,.038},Type::Capsule,o.arms);
                round({side*.064,.25,0},{.053,.5,.053},Type::Capsule,o.legs);
            }
            box({0,.918,.074},{.05,.032,.035},o.head*.58);
            break;
        default: round({},o.size,o.type,o.color);
        }
    }
};
}

Mesh geometry(const Scene& scene,int global,int shot,int local) {
    Mesh mesh;
    std::vector<Matrix> matrices(scene.objects.size());
    std::vector<bool> visible(scene.objects.size());
    for (int i:scene.parentFirst) {
        auto& o=scene.objects[i];
        int parent=o.parentIndex;
        if (parent>=0 && !visible[parent]) continue;
        if (o.visible==bool(o.exceptions.count(shot))) continue;
        visible[i]=true;
        Matrix m=matrix(evaluate(o,global,local));
        if (parent>=0) m=matrices[parent]*m;
        for (auto v:{m.x,m.y,m.z,m.origin})
            if (!(dot(v,v)<1e40)) throw Failure(3,"transform too large: "+o.id);
        matrices[i]=m;
        Builder{mesh,m,o.group}.build(o);
    }
    return mesh;
}
