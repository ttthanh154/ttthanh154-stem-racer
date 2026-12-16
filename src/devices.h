#pragma once
#include <SDL3/SDL.h>
#include "race.h"

enum class Sound { Select, Count, Go, Right, Wrong, Timeout, Tick, Win, Loss, Victory };
struct Audio {
    static constexpr int rate=32000;
    SDL_AudioStream* stream=nullptr;
    bool initialized=false;
    static std::vector<float> synth(Sound,int lane=1);
    void play(Sound,int lane);
    void stop();
    void close();
private:
    SDL_Thread* worker=nullptr;
    std::vector<float> victory;
    void waitForMix();
};
