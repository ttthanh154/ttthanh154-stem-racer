#include "gestures.h"
#include <algorithm>
#include <cmath>

Pose classify(const Detection& p,bool reverse) {
    const auto& l=p.left;
    const auto& r=p.right;
    if(!l.shoulder.visible() || !r.shoulder.visible() || !p.nose.visible()) return Pose::Missing;
    // A front-facing person's left shoulder lies to the right in raw
    // camera pixels. Change the displayed mirror and lane mapping together.
    float span=l.shoulder.x-r.shoulder.x;
    if(span<18 || std::abs(l.shoulder.y-r.shoulder.y)>.45f*span ||
       p.nose.y>std::min(l.shoulder.y,r.shoulder.y)) return Pose::Missing;
    auto up=[&](const Arm& arm) {
        return arm.wrist.visible() && arm.elbow.visible() &&
               arm.wrist.y<p.nose.y-.08f*span && arm.wrist.y<arm.shoulder.y-.78f*span &&
               arm.elbow.y<arm.shoulder.y+.09f*span;
    };
    auto out=[&](const Arm& arm,int dir) {
        const auto& s=arm.shoulder;
        const auto& e=arm.elbow;
        const auto& w=arm.wrist;
        return e.visible() && w.visible() && dir*(e.x-s.x)>.32f*span &&
               dir*(w.x-e.x)>.28f*span && dir*(w.x-s.x)>.94f*span &&
               std::abs(w.y-s.y)<.43f*span && std::abs(e.y-s.y)<.36f*span;
    };
    auto down=[&](const Arm& arm) {
        // The resting wrist may be below the bottom of a waist-up shot.
        return arm.elbow.visible() && arm.elbow.y>arm.shoulder.y+.35f*span &&
               (!arm.wrist.visible() || arm.wrist.y>arm.shoulder.y+.39f*span);
    };
    if(up(l) && up(r)) return Pose::Up;
    if(out(l,1) && out(r,-1)) return Pose::Unclear;
    if(out(l,1) && down(r)) return reverse?Pose::Right:Pose::Left;
    if(out(r,-1) && down(l)) return reverse?Pose::Left:Pose::Right;
    if(down(l) && down(r)) return Pose::Rest;
    return Pose::Unclear;
}

void GestureHold::clear(bool requireRest) {
    *this={};
    release=requireRest;
}

int GestureHold::feed(Pose current,std::uint64_t stamp,Mode mode) {
    if(stamp<=last) return -1;
    auto dt=stamp-last;
    if(dt>maxGap || pose!=current || mode!=previous) held=0;
    // Cap the credit for slow frames. At least five distinct observations
    // are required even if the device briefly drops to a few frames/s.
    else held+=std::min<std::uint64_t>(dt,150'000'000);
    pose=current;
    last=stamp;
    previous=mode;
    progress=0;
    if(mode==Mode::Wait && int(pose)>=0) release=true;
    if(pose==Pose::Rest && held>=120'000'000) release=false;
    if(release || int(pose)<0 || mode==Mode::Wait ||
       (mode==Mode::Setup && pose!=Pose::Up)) return -1;
    auto goal=mode==Mode::Setup?launch:choose;
    progress=std::min(1.f,float(held)/float(goal));
    if(held<goal) return -1;
    release=true;
    return int(pose);
}
