#pragma once
#include "player_lock.h"
#include <array>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>

// Raw, unmirrored camera pixels. Distances use the same unit on both axes.
// Left and right belong to the person facing the camera.
struct Joint {
    float x=0, y=0, confidence=0;
    bool visible(float threshold=.60f) const {return confidence>=threshold;}
};
struct Arm {
    Joint shoulder, elbow, wrist;
    // A partly obscured joint needs its partner to be reliable. Never
    // infer an active hand from only a shoulder and an elbow.
    bool located() const {
        return elbow.visible(.45f) && wrist.visible(.45f) &&
               (elbow.visible() || wrist.visible());
    }
};
struct Detection {
    Arm left, right;
    Joint nose;
    Tracking tracking=Tracking::Idle;
};

// One instance per inference worker. RGB24 rows must be tightly packed.
class Detector {
public:
    Detector();
    ~Detector();
    bool init(const std::filesystem::path& assets, std::string& error);
    Detection detect(const unsigned char* rgb, int width, int height);
    // One continuous camera feed, timestamped at capture in nanoseconds.
    void select(float x=-1,float y=-1);
    Detection track(const unsigned char* rgb, int width, int height, std::uint64_t stamp);
private:
    struct State;
    std::unique_ptr<State> state;
};
