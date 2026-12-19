#include "app.h"

namespace {
constexpr auto muted=rgb(0xaecbf5), mint=rgb(0x47ffd2), dim=rgb(0x223f70);
void eye(App& a,float x,float y,bool opened,ImU32 color) {
    for(int s:{-1,1}) {
        a.dl->AddBezierQuadratic(a.pos(x-13,y),a.pos(x,y+s*17),a.pos(x+13,y),color,2.5f*a.scale,14);
    }
    a.circle(x,y,3.8f,color);
    if(!opened) a.line(x-10,y-10,x+10,y+10,color,3);
}
const char* armHint(const Detection& person,bool reverse) {
    const auto& left=reverse?person.right:person.left;
    const auto& right=reverse?person.left:person.right;
    if(!left.located() && !right.located())
        return "Đưa cả hai tay vào khung hình. Tránh đứng ngược sáng.";
    if(!left.located()) return "Tay trái chưa rõ. Đưa khuỷu tay và cổ tay trái vào hình.";
    if(!right.located()) return "Tay phải chưa rõ. Đưa khuỷu tay và cổ tay phải vào hình.";
    return "Dang một tay ngang vai, hạ tay còn lại. Chọn làn giữa thì giơ cả hai tay.";
}
}

// Icons are drawn as the player sees them in a mirror. Every gate reuses
// the same silhouette and accent colour as the pre-race instructions.
void App::armIcon(int lane,float x,float y,float size,ImU32 color) {
    float u=size/48;
    circle(x,y-10*u,5.8f*u,color);
    rect(x-6*u,y-1*u,12*u,19*u,color,4*u);
    for(int dir:{-1,1}) {
        bool flat=lane==dir+1,raised=lane==1;
        float sx=x+dir*4*u,sy=y+1*u;
        float ex=x+dir*(flat?14:raised?12:10)*u,ey=y+(flat?1:raised?-5:5)*u;
        float wx=x+dir*(flat?23:raised?14:11)*u,wy=y+(flat?1:raised?-18:14)*u;
        line(sx,sy,ex,ey,color,4.6f*u);
        line(ex,ey,wx,wy,color,4.6f*u);
        circle(ex,ey,2.3f*u,color);
        circle(wx,wy,2.6f*u,color);
    }
}

void App::cameraView(float x,float y,float w,float h) {
    rect(x,y,w,h,rgb(0x040f29),9);
    if(!motion.texture || !options.showCamera) {
        if(!motion.problem.empty()) {
            armIcon(-1,x+w/2,y+h*.36f,76,muted);
            fit(motion.problem,x+w/2,y+h*.69f,w-48,105,25,3,rgb(0xffca98));
        } else if(h>200) {
            armIcon(int(motion.hold.pose),x+w/2,y+h*.41f,116,motion.ready()?mint:muted);
            text(!options.showCamera?"Đã ẩn hình camera":motion.ready()?"Theo dõi cử chỉ":"Đang kết nối…",x+w/2,y+h*.78f,25,muted);
        } else armIcon(int(motion.hold.pose),x+w/2,y+h*.5f,57,muted);
        return;
    }
    // Letterbox rather than crop a raised wrist. Mirror only the display.
    const auto* tex=motion.texture;
    float k=std::min(w/tex->w,h/tex->h);
    float x0=x+(w-k*tex->w)*.5f,y0=y+(h-k*tex->h)*.5f;
    float flip=options.reverseCamera?0.f:1.f;
    dl->AddImageRounded(ImTextureID(uintptr_t(tex)),pos(x0,y0),pos(x0+k*tex->w,y0+k*tex->h),
                        {flip,0},{1-flip,1},white,scale*8);
    if(!motion.ready()) return;
    auto point=[&](Joint p) {
        return pos(x0+k*(flip?tex->w-p.x:p.x),y0+k*p.y);
    };
    auto arm=[&](Arm a,int lane) {
        float radius=(h>200?5.f:3.f)*scale;
        if(options.reverseCamera) lane=2-lane;
        auto c=motion.hold.pose==Pose::Up?gold:hues[lane];
        if(!a.elbow.visible(.45f)) return;
        for(auto end:{a.shoulder,a.wrist}) if(end.visible(.45f)) {
            dl->AddLine(point(a.elbow),point(end),rgb(0x001133,160),radius*1.23f);
            dl->AddLine(point(a.elbow),point(end),c,radius*.65f);
        }
        for(auto p:{a.shoulder,a.elbow,a.wrist}) if(p.visible(.45f)) {
            dl->AddCircleFilled(point(p),radius*1.25f,rgb(0x061631));
            dl->AddCircleFilled(point(p),radius,!p.visible()?gold:p.x==a.wrist.x?white:c);
        }
    };
    arm(motion.person.left,0);
    arm(motion.person.right,2);
}

// Use the same gates, colours and left-to-right order as the track. The
// illuminated gate follows the current observation, never a previous check.
void App::testGates() {
    constexpr float center=1140;
    constexpr const char* direction[]={"Trái","Giữa","Phải"};
    constexpr const char* liveLane[]={"A   ·   Làn trái","B   ·   Làn giữa","C   ·   Làn phải"};
    constexpr const char* action[]={"Tay trái","Hai tay","Tay phải"};
    const auto& hold=motion.hold;
    const int lane=motion.ready()?int(hold.pose):-1;
    const char* label;
    if(lane>=0) label=liveLane[lane];
    else if(!motion.problem.empty()) label="Lỗi camera";
    else if(motion.person.tracking==Tracking::Reselect) label="Chọn lại người chơi";
    else if(motion.person.tracking==Tracking::Lost) label="Mất dấu người chơi";
    else if(!motion.ready()) label="Đang tìm người…";
    else if(hold.pose==Pose::Unclear) label="Chưa rõ động tác";
    else label=testedLanes.all()?"Sẵn sàng đua":"Chưa chọn làn";
    text(lane>=0?"ĐANG NHẬN":"NHẬN DIỆN",center,177,22,muted);
    text(label,center,223,49,lane>=0?hues[lane]:white,.5f,true,true);

    for(int i=0;i<3;++i) {
        const float x=center+184*(i-1);
        const bool current=i==lane;
        const auto c=hues[i];
        const bool checked=testedLanes[i];
        if(current) {
            pic("aura",x-146,236,292,235,(c&0xffffff)|IM_COL32(0,0,0,110));
            pic("aura",x-135,370,270,88,(c&0xffffff)|IM_COL32(0,0,0,160));
        }
        pic("gate"+std::to_string(i),x-90,261,180,150,current?white:rgb(0xbac8ea,185));
        text(letters[i],x,287,36,white,.5f,true,true);
        text(direction[i],x,324,32,current?white:rgb(0xd3e4ff),.5f,true,true);
        armIcon(i,x,379,58,current?white:c);
        if(checked) {
            circle(x+63,291,19,mint,rgb(0x052044),3);
            icon(Icon::Check,x+63,291,22,rgb(0x062642));
        }
        if(newRace) {
            float progress=checked?1.f:current?hold.progress:0.f;
            rect(x-73,425,146,7,dim,4);
            if(progress>0) rect(x-73,425,146*progress,7,checked?mint:c,4);
        }
        text(action[i],x,469,31,current?c:white);
        text(i==1?"trên đầu":"ngang vai",x,500,26,muted,.5f,false);
    }
}

void App::cameraSetup() {
    modal(124,36,1352,818,newRace?"Thử camera":"Tiếp tục cuộc đua");
    pic("brandLight",1255,76,176,37);
    // Apply device changes before adding a draw command for the texture.
    const bool failed=!motion.problem.empty();
    if(button(failed?"Thử lại":"Đổi camera",168,551,208,54,false,Icon::Restart)) openCamera(!failed);
    if(button(options.showCamera?"Ẩn hình":"Hiện hình",390,551,177,54)) {
        options.showCamera=!options.showCamera;
        storeOptions();
    }
    if(failed) {
        if(button("Đổi camera",581,551,235,54)) openCamera(true);
    } else if(button("Đảo trái / phải",581,551,235,54,options.reverseCamera)) {
        options.reverseCamera=!options.reverseCamera;
        testedLanes.reset();
        motion.hold.clear();
        storeOptions();
    }
    if(newRace && !failed && button("Thử lại",1242,551,190,54,false,Icon::Restart,testedLanes.any())) {
        testedLanes.reset();
        motion.hold.clear();
    }
    // Convert a click on the preview through its letterbox and mirror.
    if(options.showCamera && motion.texture && !failed) {
        float k=std::min(640.f/motion.texture->w,360.f/motion.texture->h);
        float w=k*motion.texture->w,h=k*motion.texture->h;
        float x=492-w*.5f,y=348-h*.5f;
        if(hit(x,y,w,h) && clicked) {
            float u=(mx-x)/w;
            motion.select(options.reverseCamera?u:1-u,(my-y)/h);
            testedLanes.reset();
        }
    }
    const bool ready=motion.ready();
    const auto& hold=motion.hold;
    const bool practice=gestureMode()==GestureHold::Mode::Practice;
    rect(168,164,648,368,0,12,ready?mint:dim,2);
    cameraView(172,168,640,360);
    if(motion.problem.empty() && !motion.device.empty()) {
        rect(184,479,616,37,rgb(0x030e29,201),7);
        circle(206,497,6,ready?mint:gold);
        string status=motion.person.tracking==Tracking::Locked?"Đã khóa người chơi":"Đang tìm người chơi";
        fit(options.showCamera?status+"   ·   Bấm vào người để chọn lại":motion.device,492,497,550,35,22,1);
    }
    testGates();
    line(848,530,1432,530,dim,2);
    if(!motion.problem.empty()) {
        text("Chưa kết nối được camera",1140,578,26,gold);
    } else if(newRace) {
        text("Đã thử "+std::to_string(testedLanes.count())+"/3 động tác",868,578,29,practice?white:mint,0);
    } else text("Giữ 0,5 giây để chọn làn khi đua.",1140,578,26,muted);
    line(168,631,1432,631,dim,2);

    const char* hint;
    if(!motion.problem.empty()) hint="Kiểm tra kết nối và quyền dùng camera rồi bấm Thử lại.";
    else if(motion.person.tracking==Tracking::Reselect) hint="Nhấn R để khóa lại hoặc bấm vào người chơi trên hình camera.";
    else if(motion.person.tracking==Tracking::Lost) hint="Trở lại vị trí cũ để tiếp tục.";
    else if(!ready && motion.person.tracking==Tracking::Locked)
        hint="Lại gần một chút để camera thấy rõ vai và hai tay.";
    else if(!ready) hint=options.showCamera?"Đứng giữa khung hình hoặc bấm vào người cần khóa.":
        "Đứng giữa khung hình. Bấm Hiện hình để kiểm tra.";
    else if(hold.release) hint=practice?"Hạ cả hai tay rồi thử động tác tiếp theo.":
        "Hạ cả hai tay, sau đó giơ lại trong 1 giây để xuất phát.";
    else if(!practice) hint=newRace?"Giơ cả hai tay trong 1 giây hoặc bấm Bắt đầu đua.":
        "Giơ cả hai tay trong 1 giây hoặc bấm Tiếp tục.";
    else if(hold.pose==Pose::Unclear) hint=armHint(motion.person,options.reverseCamera);
    else hint="Thử cả 3 động tác. Giữ mỗi động tác 0,5 giây rồi hạ hai tay.";
    text(hint,800,682,31,ready && hold.release?gold:white);

    if(button(newRace?"Menu chính":"Quay lại",168,733,321,78,false,Icon::Left)) {
        if(newRace) goHome();
        else panel=Panel::Pause;
    }
    const char* start=!newRace?"Tiếp tục":practice?"Bỏ qua và đua":"Bắt đầu đua";
    if(button(start,510,733,922,78,ready && !practice,Icon::Next,ready)) beginRace();
    if(ready && !practice && !hold.release && hold.progress>0)
        rect(530,797,882*hold.progress,7,rgb(0x082654),4);
}

void App::cameraHud() {
    const bool visible=options.showCamera;
    float y=visible?688:813;
    bool over=hit(33,y,visible?229:132,visible?181:56);
    auto& hold=motion.hold;
    bool needRest=hold.release;
    bool reselect=motion.person.tracking==Tracking::Reselect;
    if(reselect) {
        plate(509,683,582,66,false,12);
        text("Mất dấu người chơi   ·   Nhấn R để khóa lại",800,716,25,gold);
    }
    auto c=!motion.ready()?gold:needRest?gold:mint;
    if(visible) {
        plate(33,y,229,181,over,17);
        cameraView(40,y+7,215,123);
        circle(54,y+153,6,c);
        string hint=!motion.ready()?"Tìm người…":needRest?"Hạ hai tay":
                    int(hold.pose)>=0?string("Làn ")+letters[int(hold.pose)]:hold.pose==Pose::Rest?"Sẵn sàng":"Chỉnh tay";
        text(hint,72,y+153,22,c,0);
        eye(*this,230,y+153,true,white);
        if(hold.progress>0 && !needRest) rect(47,y+128,201*hold.progress,4,c,2);
    } else {
        plate(33,y,132,56,over,16);
        eye(*this,61,y+28,false,cyan);
        text("Hiện",109,y+28,23);
        if(needRest || !motion.ready()) {
            rect(176,y,177,56,rgb(0x06173c,232),14);
            text(needRest?"Hạ hai tay":"Tìm người…",264,y+28,23,gold);
        }
    }
    if(clicked && over) {
        options.showCamera=!visible;
        storeOptions();
    }
}

void App::resetInput() {
    panel=Panel::Camera;
    newRace=true;
    testedLanes.reset();
    motion.problem.clear();
    motion.hold.clear();
}

void App::inputEvent(const SDL_Event& e) {
    motion.event(e);
    if(e.type==SDL_EVENT_KEY_DOWN && e.key.key==SDLK_R && !e.key.repeat && !dialog &&
       !(e.key.mod&(SDL_KMOD_CTRL|SDL_KMOD_ALT|SDL_KMOD_GUI)) && motion.connected() &&
       (panel==Panel::Camera || panel==Panel::None)) {
        motion.select();
        testedLanes.reset();
        panel=Panel::Camera;
    }
}
void App::stopInput() { motion.stop(); }
void App::drawInput(float) { cameraHud(); }
bool App::gateFocus(int lane,float,float,float,float) {
    return int(motion.hold.pose)==lane && !motion.hold.release;
}
void App::pauseHints() {
    for(int i=0;i<3;i++) {
        float x=507+i*234;
        armIcon(i,x,507,50,hues[i]);
        text(i==0?"A   Tay trái":i==1?"B   Hai tay":"C   Tay phải",x+39,508,24,white,0);
    }
}

void App::openCamera(bool next) {
    testedLanes.reset();
    motion.open(assets,options.camera,next);
    if(motion.connected() && !motion.device.empty() && options.camera!=motion.device) {
        options.camera=motion.device;
        storeOptions();
    }
}
void App::beginRace() {
    if(panel!=Panel::Camera || !motion.ready()) return;
    motion.hold.clear(motion.hold.pose!=Pose::Rest);
    panel=Panel::None;
    if(newRace) sound(Sound::Count);
    newRace=false;
    testedLanes.reset();
}
GestureHold::Mode App::gestureMode() const {
    using Mode=GestureHold::Mode;
    if(panel==Panel::Camera) return newRace && !testedLanes.all()?Mode::Practice:Mode::Launch;
    return panel==Panel::None && game.stage==Stage::Running?Mode::Race:Mode::Wait;
}
void App::motionInput(int lane) {
    if(lane<0 || lane>2) return;
    using Mode=GestureHold::Mode;
    switch(gestureMode()) {
        case Mode::Practice:
            // Keep the hold's release latch even on the final check. A
            // sustained middle-lane test must never double as "start".
            if(!testedLanes[lane]) {
                testedLanes.set(lane);
                sound(Sound::Select);
            }
            break;
        case Mode::Launch: if(lane==1) beginRace(); break;
        case Mode::Race: answer(lane); break;
        case Mode::Wait: break;
    }
}
bool App::updateInput() {
    // Never open a device for headless checks. Suspend capture and discard
    // pending inputs when showing a menu, editor or the finish ceremony.
    if(panel!=Panel::Camera && panel!=Panel::None) {
        if(motion.connected()) motion.stop();
    } else if(!testing) {
        if(!motion.connected() && motion.problem.empty()) {
            panel=Panel::Camera;
            openCamera();
        }
        auto mode=gestureMode();
        auto lane=motion.poll(renderer,options.showCamera,options.reverseCamera,mode);
        if(!motion.problem.empty()) {
            testedLanes.reset();
            panel=Panel::Camera;
        }
        motionInput(lane);
        if(panel==Panel::Camera || lane>=0 || motion.stalled()) return true;
        if((game.stage==Stage::Countdown || game.stage==Stage::Running) &&
           motion.person.tracking!=Tracking::Locked) return true;
    }
    return false;
}
