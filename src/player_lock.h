#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

enum class Tracking { Idle, Acquiring, Locked, Lost, Reselect };

// Coordinates are normalized in the original, unmirrored camera image.
// No image, face template or persistent ID is stored. The two colour
// samples describe the current outfit, not the player's identity.
struct PlayerSample {
    float x=0,y=0,radius=0,confidence=0;
    std::array<float,6> shirt{};
    void sampleShirt(const unsigned char* rgb,int w,int h,float hipX,float hipY) {
        // Partial crops can put the hip estimate on the background. Keep
        // both small patches on the upright torso below the head.
        float span=.12f*radius*h/w;
        hipX=std::clamp(hipX,x-span,x+span);
        hipY=std::clamp(hipY,y+.52f*radius,y+.85f*radius);
        for(int band=0;band<2;++band) {
            for(int row=-1;row<=1;++row) {
                float f=.36f+.25f*band+.07f*row;
                float v=std::lerp(y,hipY,f);
                float u=std::lerp(x,hipX,f);
                for(int col=-2;col<=2;++col) {
                    int i=std::clamp(int(u*w+col*.045f*radius*h),0,w-1);
                    int j=std::clamp(int(v*h),0,h-1);
                    for(int c=0;c<3;++c) shirt[band*3+c]+=rgb[(size_t(j)*w+i)*3+c]/15.f;
                }
            }
        }
    }
    float difference(const PlayerSample& other) const {
        float sum=0;
        for(int i=0;i<6;++i) sum+=std::abs(shirt[i]-other.shirt[i]);
        return sum/6;
    }
};

class PlayerLock {
    PlayerSample reference{},last{};
    std::uint64_t began=0,seen=0;
    float targetX=-1,targetY=-1;
    int samples=0;
    bool locked=false,expired=false;
public:
    static constexpr float reject=1000;
    void select(float x=-1,float y=-1) {
        *this={};
        targetX=x;targetY=y;
    }
    bool active() const {return locked;}
    bool needsSelection() const {return expired;}
    float focus() const {return locked?last.x:targetX>=0?targetX:.5f;}
    // Evaluate the alternatives without updating history. A rejected
    // detection, or a second pass on the same frame, cannot move the lock.
    float cost(const PlayerSample& p,std::uint64_t now) const {
        if(expired || !(p.x>=0 && p.x<=1 && p.y>=0 && p.y<=1 && p.radius>0 && p.radius<4))
            return reject;
        if(!locked) {
            if(targetX>=0) {
                float dx=std::abs(targetX-p.x),dy=targetY-p.y;
                if(dx>std::clamp(.23f*p.radius,.065f,.15f) || dy<-.35f*p.radius || dy>1.2f*p.radius)
                    return reject;
                return dx*4+std::abs(dy-.32f*p.radius);
            }
            // Only the middle lane can enrol automatically. A larger
            // person waiting to one side must not steal a child's turn.
            if(std::abs(p.x-.5f)>.15f) return reject;
            return .25f-.25f*std::min(.75f,p.radius)+2*std::abs(p.x-.5f)+.12f*(1-p.confidence);
        }
        if(now<=seen || now-seen>=2'500'000'000ULL) return reject;
        float dt=(now-seen)*1e-9f;
        float dx=std::abs(p.x-last.x);
        float dy=std::abs(p.y-reference.y);
        float scale=std::abs(std::log(p.radius/reference.radius));
        float colour=p.difference(reference);
        // Never allow a distant jump just because no better match exists.
        // After an occlusion demand a closer match to the original outfit.
        if(dx>std::min(.24f,.065f+1.65f*dt) || dy>.046f+.07f*reference.radius ||
           scale>.72f || colour>(dt>.35f?47.f:70.f)) return reject;
        // After an interruption, a similar shirt in the same lane is not
        // enough: require the original head height and apparent scale.
        if(dt>.30f && (dy>.048f || scale>.48f)) return reject;
        float mismatch=colour/78.f+dy*4.5f+.57f*scale;
        if((dy>.05f && colour>24.f) || mismatch>(dt>.35f?.78f:1.09f)) return reject;
        return mismatch+dx*2+.1f*(1-p.confidence);
    }
    Tracking update(const PlayerSample* p,std::uint64_t now) {
        if(locked) {
            if(expired || (now>seen && now-seen>=2'500'000'000ULL)) {
                expired=true;
                return Tracking::Reselect;
            }
            if(!p || cost(*p,now)>=reject) return Tracking::Lost;
            last=*p;seen=now;
            return Tracking::Locked;
        }
        if(!p) {
            if(samples && now>seen && now-seen>250'000'000ULL) samples=0;
            return Tracking::Acquiring;
        }
        if(!samples || now<=seen || now-seen>250'000'000ULL || std::abs(p->x-reference.x)>.06f ||
           std::abs(p->y-reference.y)>.07f || p->difference(reference)>48.f) {
            samples=0;began=now;reference=*p;
        }
        last=*p;seen=now;
        ++samples;
        if(samples<3 || now-began<150'000'000ULL) return Tracking::Acquiring;
        // Freeze the template. Updating it on every match would allow a
        // passer-by to gradually replace the original player.
        reference=last;
        locked=true;
        return Tracking::Locked;
    }
};
