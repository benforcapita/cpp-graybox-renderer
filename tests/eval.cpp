#include "eval.h"

#include <cassert>

int main() {
    assert(ease(Ease::Linear,.25)==.25);
    assert(ease(Ease::Smooth,.25)==.15625);
    assert(ease(Ease::In,.25)==.0625);
    assert(ease(Ease::Out,.25)==.4375);
    assert(ease(Ease::Hold,.99)==0 && ease(Ease::Hold,1)==1);
    Key a,b,c;
    a.frame=2; a.position=Vec3{1,0,0}; a.lens=20;
    b.frame=4; b.roll=9;
    c.frame=10; c.position=Vec3{9,0,0}; c.lens=60;
    Shot s;
    s.keys={a,b,c};
    for (int i:{6,20,1,6,10,3}) {
        auto cam=evaluate(s,i);
        assert(cam.roll==9);
        assert(cam.position.x==(i<2 ? 1 : i>=10 ? 9 : i-1));
        assert(cam.lens==15+5*cam.position.x);
    }
    Object o;
    o.keys=s.keys;
    assert(evaluate(o,9,3).position.x==8);
    o.local=true;
    assert(evaluate(o,9,3).position.x==2);
}
