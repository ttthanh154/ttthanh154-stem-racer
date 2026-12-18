#pragma once

#include <SDL3/SDL.h>
#include <string>
#include <vector>

struct CameraChoice {
    SDL_CameraID id;
    std::string name;
};

// Use on the thread that pumps SDL events. No device is opened at startup.
class Webcam {
public:
    Webcam() = default;
    ~Webcam();
    Webcam(const Webcam&) = delete;
    Webcam& operator=(const Webcam&) = delete;

    std::vector<CameraChoice> list();
    bool open(SDL_CameraID id = 0);
    void event(const SDL_Event& e);
    // Only returns true for a fresh, top-down RGB24 frame. A false result
    // with empty error means the device or permission prompt is still pending.
    bool poll(std::vector<unsigned char>& rgb, int& width, int& height);
    void close();
    std::string error;

private:
    bool initialize();
    void fail(const char* message);
    bool initialized = false;
    SDL_Camera* camera = nullptr;
    SDL_CameraID current = 0;
    Uint64 lastGood = 0;
    Uint64 nextCapture = 0;
};
