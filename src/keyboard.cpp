#include "app.h"

// This edition has no camera worker, device access or pose model.
void App::resetInput() {
    panel=Panel::None;
    sound(Sound::Count);
}

bool App::updateInput() { return false; }
void App::stopInput() {}

void App::inputEvent(const SDL_Event& e) {
    if(e.type!=SDL_EVENT_KEY_DOWN || e.key.repeat || panel!=Panel::None ||
       confirm!=Action::None || dialog || game.stage!=Stage::Running ||
       (e.key.mod&(SDL_KMOD_CTRL|SDL_KMOD_ALT|SDL_KMOD_GUI))) return;
    switch(e.key.key) {
        case SDLK_A: case SDLK_LEFT: answer(0);break;
        case SDLK_W: case SDLK_UP: answer(1);break;
        case SDLK_D: case SDLK_RIGHT: answer(2);break;
    }
}

bool App::gateFocus(int lane,float x,float y,float width,float height) {
    bool focus=hit(x,y,width,height);
    if(focus && clicked) {answer(lane);clicked=false;}
    return focus;
}

void App::drawInput(float dy) {
    plate(33,766+dy,371,103);
    Icon arrows[]={Icon::Left,Icon::Up,Icon::Right};
    for(int i=0;i<3;++i) {
        float x=53+i*57;
        bool hover=game.accepting() && hit(x,782+dy,51,70);
        rect(x,793+dy,49,51,rgb(0x2589eb),11);
        rect(x,790+dy,49,49,hover?gold:rgb(0xf4fcff),10,hues[i],2);
        icon(arrows[i],x+24.5f,815+dy,32,rgb(0x053485));
        if(hover && clicked) answer(i);
    }
    line(237,785+dy,237,850+dy,rgb(0x477dc2),2);
    text("Chọn làn",317,800+dy,28);
    text("A  W  D",317,834+dy,31,gold);
}

void App::pauseHints() {
    for(int i=0;i<3;i++) {
        float x=600+i*240;
        text(string("Cổng ")+letters[i],x-103,508,25,hues[i]);
        for(int j:{-1,1}) rect(x+j*27-22,487,44,42,rgb(0x0a1635),8,hues[i],1.5f);
        text(i==0?"A":i==1?"W":"D",x-27,508,26);
        icon(i==0?Icon::Left:i==1?Icon::Up:Icon::Right,x+27,508,23);
    }
}
