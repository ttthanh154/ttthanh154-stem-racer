#pragma once
#include "detector.h"
#include <cstdint>

// Non-negative values map directly to the three gates.
enum class Pose { Missing=-3, Unclear, Rest, Left, Up, Right };
Pose classify(const Detection& person, bool reverse=false);

// Only fresh camera samples can contribute time. Rendering, repeating a
// result or a stalled camera can never finish a gesture.
class GestureHold {
public:
    static constexpr std::uint64_t maxAge=350'000'000, maxGap=maxAge;
    static constexpr std::uint64_t choose=500'000'000, launch=1'000'000'000;
    Pose pose=Pose::Missing;
    bool release=false;
    float progress=0;
    void clear(bool requireRest=false);
    // Practice uses the same hold and release as a race. Launch is a
    // separate, longer gesture, enabled only after practice or on resume.
    enum class Mode { Practice, Launch, Race, Wait };
    int feed(Pose current,std::uint64_t stamp,Mode mode);
private:
    std::uint64_t last=0, held=0, uncertainSince=0;
    Mode previous=Mode::Wait;
};
