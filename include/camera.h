#pragma once

#include "scene.h"

#include <cmath>

constexpr double pi=3.14159265358979323846;
inline double dot(Vec3 a,Vec3 b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
inline Vec3 cross(Vec3 a,Vec3 b) {
    return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
}
inline Vec3 unit(Vec3 v) {
    double length=std::sqrt(dot(v,v));
    return length>0 ? v*(1/length) : Vec3{};
}

// Affine transform stored as basis columns plus translation.
struct Matrix {
    Vec3 x{1,0,0}, y{0,1,0}, z{0,0,1}, origin;
    Vec3 vector(Vec3 v) const { return x*v.x+y*v.y+z*v.z; }
    Vec3 point(Vec3 v) const { return origin+vector(v); }
    Matrix operator*(const Matrix& b) const {
        return {vector(b.x),vector(b.y),vector(b.z),point(b.origin)};
    }
};
Matrix matrix(Transform t);

struct View {
    Vec3 eye,right,up,forward;
    double focal,cx,cy;
    View(Camera camera,const Settings& settings);
    Vec3 cameraSpace(Vec3 p) const;
    Vec3 project(Vec3 p) const;
};
