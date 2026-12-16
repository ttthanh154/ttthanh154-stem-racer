#pragma once
#include "race.h"

// Metres, Y up, Z along the circuit. Z is local to the camera to keep
// subpixel precision even on the last question of a long race.
namespace circuit {
constexpr float laneWidth=4.4f;
constexpr float edge=1.5f*laneWidth;
constexpr float kartZ=4.7f;
constexpr float horizon=355.f;
constexpr float eye=2.19f;
constexpr float laneX(float lane) { return (lane-1)*laneWidth; }
inline float sat(float t) { return std::clamp(t,0.f,1.f); }
inline float ease(float t) { t=sat(t); return t*t*(3-2*t); }

struct Projection { float x,y,scale; };
struct Camera {
    float x, height, focal, skyline;
    float sine, cosine;
    explicit Camera(const Race& race) {
        x=laneX(race.camera);
        // Turn slightly towards the track centre. The outside gate remains
        // readable even from a side lane. Keep the horizon level while steering.
        float heading=(1-race.camera)*.145f+(race.position-race.camera)*.09f;
        sine=std::sin(heading);
        cosine=std::cos(heading);
        float surge=ease((race.speed-9.f)/6.f);
        float hit=race.stage==Stage::Reveal && !race.correct() && race.picked>=0
            ? sat((race.reveal-.57f)*3.4f) : 0;
        float kick=std::sin(3.141593f*hit)*std::sin(21.f*hit);
        height=eye+.007f*std::sin(float(std::fmod(race.distance,32.0))*1.5707963f);
        focal=1040-62*surge;
        skyline=horizon-4*surge+kick*6;
        x+=kick*.024f;
    }
    Projection project(float worldX,float y,float z) const {
        float dx=worldX-x;
        float depth=z*cosine+dx*sine;
        float k=focal/std::max(.28f,depth);
        return {800+(dx*cosine-z*sine)*k,skyline+(height-y)*k,k};
    }
};
}
