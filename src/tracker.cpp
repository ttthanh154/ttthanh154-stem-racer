#include "tracker.h"
void Tracker::stop() {
    if(!worker.joinable())return;
    {
        std::lock_guard lock(mutex);
        stopping=true;
    }
    cv.notify_one();
    worker.join();
    result={};
    std::vector<unsigned char>().swap(pending);
    std::vector<unsigned char>().swap(processed);
}
void Tracker::start(const std::filesystem::path& assets) {
    stop();
    submitted=completed=selection=0;
    targetX=targetY=-1;
    stopping=false;
    error.clear();
    worker=std::thread([this,assets] {
        try {
            Detector detector;
            std::string problem;
            if(!detector.init(assets,problem)) {
                std::lock_guard lock(mutex);
                error=problem;
                return;
            }
            std::vector<unsigned char> input;
            Uint64 applied=0;
            for(;;) {
                std::unique_lock lock(mutex);
                cv.wait(lock,[&]{return stopping || submitted;});
                if(stopping) break;
                pending.swap(input);
                int width=w,height=h;
                Uint64 stamp=submitted,request=selection;
                float x=targetX,y=targetY;
                submitted=0;
                lock.unlock();
                if(applied!=request) {
                    detector.select(x,y);
                    applied=request;
                }
                auto person=detector.track(input.data(),width,height,stamp);
                lock.lock();
                if(request!=selection)continue; // Selection changed during inference.
                input.swap(processed);
                readyWidth=width;
                readyHeight=height;
                completed=stamp;
                result=person;
            }
        } catch(...) {
            std::lock_guard lock(mutex);
            error="Không chạy được mô hình nhận diện. Hãy kiểm tra bộ cài.";
        }
    });
}
void Tracker::select(float x,float y) {
    std::lock_guard lock(mutex);
    ++selection;
    targetX=x;targetY=y;
    submitted=completed=0;
}
void Tracker::push(std::vector<unsigned char>& rgb,int width,int height) {
    {
        std::lock_guard lock(mutex);
        rgb.swap(pending);
        w=width;h=height;
        submitted=SDL_GetTicksNS();
    }
    cv.notify_one();
}
bool Tracker::read(Detection& person,std::string& problem,Uint64& stamp,
                   std::vector<unsigned char>& frame,int& width,int& height) {
    std::lock_guard lock(mutex);
    problem=error;
    if(!completed)return false;
    width=readyWidth;
    height=readyHeight;
    processed.swap(frame);
    person=std::move(result);stamp=completed;
    completed=0;
    return true;
}
