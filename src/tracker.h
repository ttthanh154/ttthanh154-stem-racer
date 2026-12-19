#pragma once
#include "detector.h"
#include <vector>
#include <mutex>
#include <thread>
#include <condition_variable>
#include <SDL3/SDL.h>

// One in-flight inference and one pending frame. The newest frame wins.
class Tracker {
    // Pair the joints and pixels from the same capture for the preview.
    std::vector<unsigned char> pending,processed;
    int readyWidth=0,readyHeight=0;
    int w=0,h=0;
    Uint64 submitted=0,completed=0;
    std::thread worker;
    std::mutex mutex;
    std::condition_variable cv;
    bool stopping=false;
    Uint64 selection=0;
    float targetX=-1,targetY=-1;
    Detection result;
    std::string error;
public:
    ~Tracker(){stop();}
    void start(const std::filesystem::path&);
    void stop();
    void select(float x=-1,float y=-1);
    void push(std::vector<unsigned char>& rgb,int width,int height);
    bool read(Detection&,std::string&,Uint64&,std::vector<unsigned char>&,int&,int&);
};
