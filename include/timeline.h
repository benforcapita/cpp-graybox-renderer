#pragma once

#include "scene.h"

struct Span { int index, start, end; };
struct Timeline {
    std::vector<Span> spans;
    int total=0;
    explicit Timeline(const Scene& scene);
    std::pair<int,int> locate(int frame) const;
    Json info(const Scene& scene) const;
    void print(const Scene& scene) const;
};
