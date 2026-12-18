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
        if(!a.elbow.visible()) return;
        for(auto end:{a.shoulder,a.wrist}) if(end.visible()) {
            dl->AddLine(point(a.elbow),point(end),rgb(0x001133,160),radius*1.23f);
            dl->AddLine(point(a.elbow),point(end),c,radius*.65f);
        }
        for(auto p:{a.shoulder,a.elbow,a.wrist}) if(p.visible()) {
            dl->AddCircleFilled(point(p),radius*1.25f,rgb(0x061631));
            dl->AddCircleFilled(point(p),radius,p.x==a.wrist.x?white:c);
        }
    };
    arm(motion.person.left,0);
    arm(motion.person.right,2);
}

void App::cameraSetup() {
    modal(238,69,1124,756,newRace?"Lái xe bằng cử chỉ":"Tiếp tục cuộc đua");
    // Apply device changes before adding a draw command for the texture.
    bool failed=!motion.problem.empty();
    if(button(failed?"Thử lại":"Đổi camera",282,548,176,50,false,Icon::Restart)) openCamera(!failed);
    if(button(options.showCamera?"Ẩn hình":"Hiện hình",469,548,150,50)) {
        options.showCamera=!options.showCamera;
        storeOptions();
    }
    if(failed) {
        if(button("Đổi camera",630,548,198,50)) openCamera(true);
    } else if(button("Đảo trái / phải",630,548,198,50,options.reverseCamera)) {
        options.reverseCamera=!options.reverseCamera;
        motion.hold.clear();
        storeOptions();
    }
    const bool ready=motion.ready();
    Pose pose=motion.hold.pose;
    rect(280,202,550,314,0,12,ready?mint:dim,2);
    cameraView(284,206,542,306);
    auto status=ready?mint:gold;
    rect(297,219,178,37,rgb(0x030e29,222),18);
    circle(316,237,5.5f,status);
    text(ready?"Đã nhận diện":motion.problem.empty()?"Tìm người…":"Mất kết nối",393,237,21,status);
    if(!motion.device.empty()) {
        rect(294,467,522,37,rgb(0x030e29,201),6);
        fit(motion.device,555,485,507,34,21,1);
    }
    for(int i=0;i<3;++i) {
        float y=202+110*i;
        bool active=ready && int(pose)==i;
        auto c=hues[i];
        cutPanel(864,y,452,94,14,active?rgb(0x175490):rgb(0x102a55),
                 active?rgb(0x14366c):rgb(0x0a1837),active?c:dim);
        armIcon(i,922,y+47,70,c);
        line(973,y+22,973,y+72,active?c:dim,2);
        text(i==0?"Tay trái ngang":i==1?"Hai tay giơ cao":"Tay phải ngang",997,y+33,30,white,0);
        text(i==0?"Làn trái":i==1?"Làn giữa":"Làn phải",997,y+65,22,active?white:muted,0,false);
        circle(1269,y+47,25,active?c:rgb(0x071934),c,2);
        text(letters[i],1269,y+47,31,active?rgb(0x071736):c);
    }
    text("Giữ 0,5 giây để chọn làn.",1090,557,25);
    text("Hạ tay trước khi trả lời câu tiếp theo.",1090,588,23,muted,.5f,false);
    line(282,624,1318,624,dim,2);
    if(!motion.problem.empty())
        text("Kiểm tra kết nối và quyền dùng camera, sau đó chọn Thử lại.",800,665,26,muted);
    else if(ready)
        text("Giơ hai tay lên trong 1 giây hoặc bấm nút bên dưới.",800,665,28,white);
    else
        text("Nhìn thẳng vào camera. Lùi lại để thấy cả hai tay khi giơ cao.",800,665,27,muted);
    if(button(newRace?"Menu chính":"Quay lại",282,711,281,71,false,Icon::Left)) {
        if(newRace) goHome();
        else panel=Panel::Pause;
    }
    if(button(newRace?"Bắt đầu":"Tiếp tục",582,711,734,71,ready,Icon::Next,ready)) beginRace();
    if(ready && motion.hold.progress>0)
        rect(598,770,696*motion.hold.progress,7,rgb(0x082654),4);
}

void App::cameraHud() {
    const bool visible=options.showCamera;
    float y=visible?688:813;
    bool over=hit(33,y,visible?229:132,visible?181:56);
    auto& hold=motion.hold;
    bool needRest=hold.release;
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
    motion.problem.clear();
    motion.hold.clear();
}

void App::inputEvent(const SDL_Event& e) { motion.event(e); }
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
}
void App::motionInput(int lane) {
    if(lane<0) return;
    if(panel==Panel::Camera && lane==1) beginRace();
    else if(panel==Panel::None && game.stage==Stage::Running) answer(lane);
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
        using Mode=GestureHold::Mode;
        Mode mode=panel==Panel::Camera?Mode::Setup:game.stage==Stage::Running?Mode::Race:Mode::Wait;
        auto lane=motion.poll(renderer,options.showCamera,options.reverseCamera,mode);
        if(!motion.problem.empty()) panel=Panel::Camera;
        motionInput(lane);
        if(mode==Mode::Setup || lane>=0 || motion.stalled()) return true;
    }
    return false;
}
