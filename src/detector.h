#pragma once
#include <array>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>

// Raw, unmirrored camera pixels. Distances use the same unit on both axes.
// Left and right belong to the person facing the camera.
struct Joint {
    float x=0, y=0, confidence=0;
    bool visible() const {return confidence>=.60f;}
};
struct Arm { Joint shoulder, elbow, wrist; };
struct Detection {
    Arm left, right;
    Joint nose;
};

// One instance per inference worker. RGB24 rows must be tightly packed.
class Detector {
public:
    Detector();
    ~Detector();
    bool init(const std::filesystem::path& assets, std::string& error);
    Detection detect(const unsigned char* rgb, int width, int height);
    // One continuous camera feed, timestamped at capture in nanoseconds.
    Detection track(const unsigned char* rgb, int width, int height, std::uint64_t stamp);
private:
    struct State;
    std::unique_ptr<State> state;
};
