#include "camera.h"

Matrix matrix(Transform t) {
    Vec3 a=t.rotation*(pi/180);
    double cx=std::cos(a.x), sx=std::sin(a.x);
    double cy=std::cos(a.y), sy=std::sin(a.y);
    double cz=std::cos(a.z), sz=std::sin(a.z);
    Matrix rx{{1,0,0},{0,cx,sx},{0,-sx,cx},{}};
    Matrix ry{{cy,0,-sy},{0,1,0},{sy,0,cy},{}};
    Matrix rz{{cz,sz,0},{-sz,cz,0},{0,0,1},t.position};
    return rz*ry*rx*Matrix{{t.scale.x,0,0},{0,t.scale.y,0},{0,0,t.scale.z},{}};
}

View::View(Camera c,const Settings& s) {
    eye=c.position;
    forward=unit(c.target-eye);
    if (!dot(forward,forward)) throw Failure(3,"camera position and target coincide");
    Vec3 axis=std::abs(forward.y)>.99999 ? Vec3{0,0,1} : Vec3{0,1,0};
    Vec3 r=unit(cross(forward,axis)), u=cross(r,forward);
    double a=c.roll*pi/180;
    right=r*std::cos(a)-u*std::sin(a);
    up=u*std::cos(a)+r*std::sin(a);
    focal=c.lens/s.sensor*s.width;
    cx=s.width*.5; cy=s.height*.5;
}

Vec3 View::cameraSpace(Vec3 p) const {
    Vec3 v=p-eye;
    return {dot(v,right),dot(v,up),dot(v,forward)};
}

Vec3 View::project(Vec3 p) const {
    return {cx+focal*p.x/p.z,cy-focal*p.y/p.z,1/p.z};
}
