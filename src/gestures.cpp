#include "gestures.h"
#include <algorithm>
#include <cmath>

Pose classify(const Detection& p,bool reverse) {
    const auto& l=p.left;
    const auto& r=p.right;
    if(!l.shoulder.visible() || !r.shoulder.visible() || !p.nose.visible()) return Pose::Missing;
    // A front-facing person's left shoulder lies to the right in raw
    // camera pixels. Change the displayed mirror and lane mapping together.
    bool swapped=l.shoulder.x<r.shoulder.x;
    float span=std::abs(l.shoulder.x-r.shoulder.x);
    // A small player may occupy just a dozen pixels across the shoulders.
    // Accept that span only when the upper body is resolved confidently.
    if(span<16 && (!l.shoulder.visible(.85f) || !r.shoulder.visible(.85f) ||
                   !p.nose.visible(.85f))) return Pose::Missing;
    if(span<9 || std::abs(l.shoulder.y-r.shoulder.y)>.45f*span ||
       p.nose.y>std::min(l.shoulder.y,r.shoulder.y)) return Pose::Missing;
    auto up=[&](const Arm& arm) {
        return arm.located() &&
               arm.wrist.y<p.nose.y-.08f*span && arm.wrist.y<arm.shoulder.y-.65f*span &&
               arm.elbow.y<arm.shoulder.y+.18f*span;
    };
    auto out=[&](const Arm& arm,int dir) {
        const auto& s=arm.shoulder;
        const auto& e=arm.elbow;
        const auto& w=arm.wrist;
        // Horizontal is an angle along the player's own arm. A narrow
        // shoulder span should not make a small wrist tilt fail.
        float reach=dir*(w.x-s.x);
        return arm.located() && reach>.70f*span && reach<3.f*span &&
               dir*(e.x-s.x)>.24f*span && dir*(w.x-e.x)>.19f*span &&
               std::abs(w.y-s.y)<.54f*reach &&
               std::abs(e.y-s.y)<.52f*reach+.08f*span;
    };
    auto down=[&](const Arm& arm) {
        // The resting wrist may be below the bottom of a waist-up shot.
        auto& s=arm.shoulder;
        auto& e=arm.elbow;
        auto& w=arm.wrist;
        if(w.visible(.45f) && w.y<s.y+.39f*span) return false;
        if(e.visible(.45f)) {
            return (e.visible() || w.visible()) && e.y>s.y+.30f*span &&
                   e.y-s.y>.65f*std::abs(e.x-s.x);
        }
        // A reliable wrist hanging beside the torso can establish rest
        // even if a sleeve blends into the background at the elbow.
        return w.visible(.75f) && w.y>s.y+.8f*span && std::abs(w.x-s.x)<.65f*span;
    };
    // At small scales the landmark model sometimes swaps left and right.
    // Only the symmetric gesture is meaningful then, and only when both
    // complete arms of the locked player are clearly raised on either side.
    if(swapped) {
        auto clear=[](const Arm& a) {
            return a.elbow.visible(.85f) && a.wrist.visible(.85f) && a.elbow.y<a.shoulder.y;
        };
        if(p.tracking==Tracking::Locked && up(l) && up(r) && clear(l) && clear(r) &&
           l.wrist.x<p.nose.x && r.wrist.x>p.nose.x && r.wrist.x-l.wrist.x>.5f*span)
            return Pose::Up;
        return Pose::Missing;
    }
    if(up(l) && up(r)) {
        // A single ambiguous hand near the face can be predicted twice.
        if((!l.wrist.visible() || !r.wrist.visible()) &&
           std::hypot(l.wrist.x-r.wrist.x,l.wrist.y-r.wrist.y)<.25f*span) return Pose::Unclear;
        return Pose::Up;
    }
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
    // Brief joint jitter can freeze a hold, never advance or finish it.
    // A lost person, arms down, a different lane or mode cancels it now.
    constexpr std::uint64_t grace=160'000'000;
    if(current==Pose::Unclear && int(pose)>=0 && !release && mode==previous) {
        if(!uncertainSince) uncertainSince=last;
        if(stamp-uncertainSince<=grace) {
            last=stamp;
            return -1;
        }
    }
    if(dt>maxGap || pose!=current || mode!=previous ||
       (uncertainSince && stamp-uncertainSince>grace)) held=0;
    // Cap the credit for slow frames. At least five distinct observations
    // are required even if the device briefly drops to a few frames/s.
    else if(!uncertainSince) held+=std::min<std::uint64_t>(dt,150'000'000);
    uncertainSince=0;
    pose=current;
    last=stamp;
    previous=mode;
    progress=0;
    if(mode==Mode::Wait && int(pose)>=0) release=true;
    if(pose==Pose::Rest && held>=120'000'000) release=false;
    if(release || int(pose)<0 || mode==Mode::Wait ||
       (mode==Mode::Launch && pose!=Pose::Up)) return -1;
    auto goal=mode==Mode::Launch?launch:choose;
    progress=std::min(1.f,float(held)/float(goal));
    if(held<goal) return -1;
    release=true;
    return int(pose);
}
