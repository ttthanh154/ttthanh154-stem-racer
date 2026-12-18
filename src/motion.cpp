#include "motion.h"
#include <algorithm>

void Motion::open(const std::filesystem::path& assets,const std::string& preferred,bool next) {
    stop();
    problem.clear();
    auto devices=webcam.list();
    if(devices.empty()) {
        problem=webcam.error;
        device.clear();
        return;
    }
    auto it=std::find_if(devices.begin(),devices.end(),[&](auto& d){return d.id==id;});
    if(it==devices.end()) it=std::find_if(devices.begin(),devices.end(),[&](auto& d){return d.name==preferred;});
    if(it!=devices.end() && next) ++it;
    if(it==devices.end()) it=devices.begin();
    id=it->id;
    device=it->name;
    if(!webcam.open(id)) {
        problem=webcam.error;
        return;
    }
    tracker.start(assets);
    opened=SDL_GetTicksNS();
    started=true;
}

void Motion::hide() {
    if(texture) SDL_DestroyTexture(texture);
    texture=nullptr;
}

void Motion::stop() {
    webcam.close();
    tracker.stop();
    started=false;
    person={};
    hold.clear();
    last=opened=0;
    hide();
    std::vector<unsigned char>().swap(input);
    std::vector<unsigned char>().swap(frame);
}

void Motion::event(const SDL_Event& e) {
    if(started) webcam.event(e);
}

int Motion::poll(SDL_Renderer* renderer,bool show,bool reverse,GestureHold::Mode mode) {
    if(!started) return -1;
    int w=0,h=0;
    if(webcam.poll(input,w,h)) tracker.push(input,w,h);
    Uint64 stamp=0;
    bool fresh=tracker.read(person,problem,stamp,frame,width,height);
    if(!webcam.error.empty()) problem=webcam.error;
    Uint64 now=SDL_GetTicksNS();
    if(problem.empty() && now-(last?last:opened)>SDL_SECONDS_TO_NS(6))
        problem="Chưa nhận được hình. Kiểm tra quyền camera rồi thử lại.";
    if(!problem.empty()) {stop();return -1;}
    if(fresh && now-stamp<=GestureHold::maxAge) {
        last=stamp;
        if(show) {
            if(texture && (texture->w!=width || texture->h!=height)) hide();
            if(!texture) texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGB24,
                                                   SDL_TEXTUREACCESS_STREAMING,width,height);
            if(texture && !SDL_UpdateTexture(texture,nullptr,frame.data(),width*3)) hide();
        } else hide();
        return hold.feed(classify(person,reverse),stamp,mode);
    }
    if(stalled()) {
        person={};
        hold.clear(hold.release);
        hide();
    }
    return -1;
}
