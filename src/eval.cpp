#include "eval.h"

double ease(Ease mode,double t) {
    switch (mode) {
        case Ease::Smooth: return t*t*(3-2*t);
        case Ease::Hold: return t<1 ? 0 : 1;
        case Ease::In: return t*t;
        case Ease::Out: return t*(2-t);
        default: return t;
    }
}

// Only keys specifying this channel participate. Ease belongs to the arrival key.
template<class T>
static T sample(const std::vector<Key>& keys,int frame,std::optional<T> Key::*member,T base) {
    const Key* prev=nullptr;
    for (const auto& k:keys) {
        if (!(k.*member)) continue;
        if (k.frame>=frame) {
            if (!prev) return *(k.*member);
            double t=double(frame-prev->frame)/(k.frame-prev->frame);
            double u=ease(k.ease,t);
            return *(prev->*member)*(1-u)+*(k.*member)*u;
        }
        prev=&k;
    }
    return prev ? *(prev->*member) : base;
}

Camera evaluate(const Shot& s,int f) {
    return {sample(s.keys,f,&Key::position,s.camera.position),
            sample(s.keys,f,&Key::target,s.camera.target),
            sample(s.keys,f,&Key::lens,s.camera.lens),
            sample(s.keys,f,&Key::roll,s.camera.roll)};
}

Transform evaluate(const Object& o,int global,int local) {
    int f=o.local ? local : global;
    return {sample(o.keys,f,&Key::position,o.base.position),
            sample(o.keys,f,&Key::rotation,o.base.rotation),
            sample(o.keys,f,&Key::scale,o.base.scale)};
}
