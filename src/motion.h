#pragma once
#include "gestures.h"
#include "webcam.h"
#include "tracker.h"

// Camera I/O and preview textures stay on SDL's main thread. The worker
// owns both model sessions and passes back a pose with its original image.
class Motion {
    Webcam webcam;
    Tracker tracker;
    std::vector<unsigned char> input,frame;
    Uint64 last=0,opened=0;
    int width=0,height=0;
    bool started=false;
public:
    GestureHold hold;
    Detection person;
    std::string problem,device;
    SDL_CameraID id=0;
    SDL_Texture* texture=nullptr;
    void open(const std::filesystem::path& assets,const std::string& preferred,bool next=false);
    void stop();
    void event(const SDL_Event& e);
    int poll(SDL_Renderer*,bool show,bool reverse,GestureHold::Mode mode);
    void hide();
    void select(float x=-1,float y=-1) {
        tracker.select(x,y);
        hold.clear();
        person={};person.tracking=Tracking::Acquiring;
    }
    bool connected() const {return started;}
    bool stalled() const {return started && last && SDL_GetTicksNS()-last>GestureHold::maxAge;}
    bool ready() const {return hold.pose!=Pose::Missing && problem.empty();}
};
