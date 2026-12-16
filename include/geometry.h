#pragma once

#include "camera.h"

struct Triangle {
    Vec3 a,b,c;
    Color color;
    Group group;
};
using Mesh=std::vector<Triangle>;
Mesh geometry(const Scene& scene,int global,int shot,int local);
