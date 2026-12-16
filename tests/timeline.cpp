#include "timeline.h"

#include <cassert>

int main() {
    Scene scene;
    for (int n:{48,48,36}) {
        scene.shots.emplace_back();
        scene.shots.back().frames=n;
    }
    Timeline t(scene);
    assert(t.total==132);
    for (int i=0;i<132;++i) {
        assert(t.locate(i)==std::make_pair(1+i/48,i%48));
    }
    for (int n:{-1,132}) {
        try { t.locate(n); assert(false); } catch (const Failure& e) { assert(e.code==2); }
    }
    assert(*t.info(scene).find("seconds")->as<double>()==5.5);
}
