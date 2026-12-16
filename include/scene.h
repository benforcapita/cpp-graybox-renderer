#pragma once

#include "json.h"

#include <optional>
#include <set>

struct Vec3 { double x=0, y=0, z=0; };
inline Vec3 operator+(Vec3 a,Vec3 b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
inline Vec3 operator-(Vec3 a,Vec3 b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
inline Vec3 operator*(Vec3 a,double k) { return {a.x*k,a.y*k,a.z*k}; }
using Color = Vec3;
struct Transform {
    Vec3 position, rotation, scale{1,1,1};
};
enum class Ease { Linear, Smooth, Hold, In, Out };
struct Key {
    int frame = 0;
    Ease ease = Ease::Linear;
    std::optional<Vec3> position, rotation, scale, target;
    std::optional<double> lens, roll;
};
struct Camera {
    Vec3 position, target;
    double lens = 35, roll = 0;
};
struct Shot {
    std::string name, notes;
    int frames = 0;
    Camera camera;
    std::vector<Key> keys;
};
enum class Type { Box, Sphere, Cylinder, Capsule, Plane, Mannequin, Group };
enum class Group { Ground, Set, Prop, Lead, Secondary, Crowd, Fx };
struct Object {
    std::string id, parent;
    Type type = Type::Box;
    Group group = Group::Prop;
    Vec3 size{1,1,1};
    Color color{160,160,160}, head, torso, arms, legs;
    double height = 1.7;
    Transform base;
    std::vector<Key> keys;
    bool local = false, visible = true;
    std::set<int> exceptions;
    int parentIndex = -1;
};
struct Settings {
    int width = 1920, height = 1080, fps = 24;
    double sensor = 36, ambient = 0.35;
    Color skyTop{92,139,180}, skyBottom{224,232,236}, fogColor{206,218,225};
    Vec3 sun{-1,2,1};
    bool fog = false;
    double fogStart = 10, fogEnd = 80;
};
struct Scene {
    std::string name;
    Settings settings;
    std::vector<Object> objects;
    std::vector<Shot> shots;
    std::vector<int> parentFirst;
};
struct Issue {
    std::string path, message;
    bool warning;
};
struct Failure : std::runtime_error {
    int code;
    Failure(int c, const std::string& msg) : std::runtime_error(msg), code(c) {}
};

std::string readScene(const std::string& path);
Scene validate(const Json& root, std::vector<Issue>& issues, bool strict = false);
