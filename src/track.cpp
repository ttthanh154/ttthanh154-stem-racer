#include "app.h"
#include "camera.h"
using namespace circuit;
void drawRails(App&,const Camera&);
void drawFinishLine(App&,const Camera&,float,float);
namespace {
float smooth(float x){return ease(x);}
float unit(float x){return sat(x);}
ImU32 fade(ImU32 c,float alpha){return (c&0xffffff)|(ImU32(sat(alpha)*255)<<24);}
}

void App::world() {
    const Camera cam(game);
    bool reveal=!game.accepting();
    bool success=reveal && game.correct();
    float t=game.time,rt=game.reveal;
    road();
    flags();
    drawRails(*this,cam);
    if(game.stage==Stage::Countdown) {
        auto p=cam.project(0,0,kartZ);
        car(p.x,p.y,p.scale*1.39f);
        return;
    }
    if(game.stage==Stage::Reveal && game.earnedFinish()) {
        // Reveal the finish gantry from the distance before the HUD drops.
        float lead=2.65f-game.reveal;
        drawFinishLine(*this,cam,28.f+lead*9+lead*lead*11,t);
    }
    auto proj=[&](float x,float y,float z) {
        auto p=cam.project(x,y,z);
        return pos(p.x,p.y);
    };

    // The gantries have a lit front, a deep inner wall and feet on the
    // ground. The sign lifts to clear the camera as the kart races through.
    float z=game.gateZ+3.7f*(1-ease(arrival));
    float lift=success?1.95f*ease((11.5f-z)/7.1f):0.f;
    float alpha=ease(arrival*2)*(success?ease((z-1.6f)/1.25f):1-ease((rt-1.45f)/.66f));
    for(int i=0;i<3 && alpha>.005f;++i) {
        float base=laneX(i);
        auto q=cam.project(base,0,z);
        if(q.x+3*q.scale < -ox/scale || q.x-3*q.scale > 1600+ox/scale) continue;
        auto l=cam.project(base-laneWidth/2,0,z),r=cam.project(base+laneWidth/2,0,z);
        bool chosen=reveal && game.picked==i, target=reveal && game.question().key==i;
        bool focus=panel==Panel::None && !reveal && hit(l.x,q.y-3.58f*q.scale,r.x-l.x,3.94f*q.scale);
        if(focus && clicked) {answer(i);clicked=false;}
        auto ink=target && rt>.47f?rgb(0x45ffaf):hues[i];
        float a=alpha;
        float w=r.x-l.x;
        pic("aura",q.x-w*.7f,q.y-.08f*w,w*1.4f,w*.18f,fade(rgb(0x001238),a*.82f));
        pic("aura",q.x-w*.74f,q.y-w*.15f,w*1.48f,w*.48f,fade(ink,a*(chosen||focus?.8f:.49f)));
        if(focus || target) pic("aura",q.x-w*.68f,q.y-w*.82f,w*1.36f,w*.83f,fade(ink,a*.66f*ease((z-6.f)/4)));
        auto g=[&](float x,float y,float back=0) {return proj(base+x,y,z+back);};
        for(int s:{-1,1}) {
            float u=s*1.7f;
            dl->AddQuadFilled(g(u,0),g(u,0,.85f),g(u,1.49f+lift,.85f),g(u,1.49f+lift),fade(rgb(0x0b3261),a));
            dl->AddQuadFilled(g(u,0,.66f),g(u,0,.78f),g(u,1.45f+lift,.78f),g(u,1.45f+lift,.66f),fade(ink,a*.8f));
        }
        auto id=ImTextureID(uintptr_t(tex("gate"+std::to_string(i))));
        // Keep the typography flat to the sign; extend only the legs.
        auto face=[&](float u,float v){
            float y=(.957f-v)*3.68f+lift*(1-sat((v-.706f)/.251f));
            return g((u-.5f)*laneWidth,y);
        };
        constexpr float cuts[]={0,.706f,.957f,1};
        for(int k=0;k<3;k++) {
            float u=cuts[k],v=cuts[k+1];
            dl->AddImageQuad(id,face(0,u),face(1,u),face(1,v),face(0,v),{0,u},{1,u},{1,v},{0,v},fade(white,a));
        }
        for(int s:{-1,1}) {
            auto b=cam.project(base+s*1.81f,0,z);
            pic("aura",b.x-w*.14f,b.y-w*.08f,w*.28f,w*.16f,fade(ink,a));
            pic("aura",b.x-w*.09f,b.y-w*.024f,w*.18f,w*.048f,fade(white,a*.94f));
        }
        float label=a*ease((z-5.75f)/2.25f);
        if(label>.01f) {
            auto letter=cam.project(base,2.92f+lift,z),answerPos=cam.project(base,2.01f+lift,z);
            float k=std::clamp(w/352.f,.75f,1.27f);
            text(letters[i],letter.x,letter.y,62*k,fade(white,label),.5f,true,true);
            fit(game.question().answers[i],answerPos.x,answerPos.y,w*.82f,w*.217f,43*k,3,fade(white,label));
        }
        if(reveal && !success && rt>.38f && (chosen || target)) {
            auto badge=cam.project(base,.79f,z);
            circle(badge.x,badge.y,31,fade(target?rgb(0x00b072):rgb(0xf42d41),a),fade(white,a),3);
            icon(target?Icon::Check:Icon::X,badge.x,badge.y,42,fade(white,a));
        }
        if(z<6.f) continue;
        for(int j=0;j<2;j++) {
            float f=z-.17f-1.38f*j;
            float glow=(.83f+.15f*std::sin(t*5-j*1.8f))*ease((z-6.f)/2);
            auto ground=cam.project(base,.016f,f-.73f);
            float radius=ground.scale*1.43f;
            pic("aura",ground.x-radius,ground.y-radius*.4f,2*radius,radius*.84f,fade(ink,.68f*glow*a));
            for(int s:{-1,1}) {
                auto p=g(0,.012f,f-z),b=g(.67f*s,.012f,f-z-.76f);
                dl->AddQuadFilled(p,b,g(.75f*s,.012f,f-z-1.36f),g(0,.012f,f-z-.55f),fade(ink,a*glow));
                dl->AddLine(p,b,fade(white,a*.8f*glow),scale*2.4f);
            }
        }
    }
    if(reveal && !success && game.picked>=0 && rt<1.68f) {
        // A physical stop in the chosen lane, retracting before take-off.
        float x=laneX(game.lane);
        float distance=std::max(5.92f,11.73f-game.impactZ);
        float h=ease(rt*4)*(1-ease((rt-1.15f)*2));
        float shock=std::sin(35*rt)*ease((rt-.54f)*19)*(1-ease((rt-.62f)*3));
        auto post=[&](float u,float v){return proj(x+u,h*v+.049f*shock*u,distance+.13f*shock);};
        auto board=[&](float u,float y,float v,float top,ImU32 c) {
            dl->AddQuadFilled(post(u,y),post(v,y),post(v,top),post(u,top),c);
        };
        for(float s:{-1.f,1.f}) {
            board(s*1.27f-.09f,0,s*1.27f+.09f,1.12f,rgb(0x1e2b48));
            board(s*1.27f-.21f,0,s*1.27f+.21f,.08f,rgb(0x0c1637));
        }
        board(-1.59f,.64f,1.59f,1.28f,rgb(0x671831));
        board(-1.59f,.73f,1.59f,1.28f,rgb(0xff383c));
        board(-1.59f,1.23f,1.59f,1.28f,rgb(0xffcd69));
        for(int j=-2;j<=2;++j) {
            float u=j*.58f;
            dl->AddQuadFilled(post(u-.29f,.73f),post(u-.014f,.73f),post(u+.257f,1.23f),post(u,1.23f),white);
        }
    }
    auto center=cam.project(laneX(game.position),0,kartZ);
    car(center.x,center.y,center.scale*1.39f);
    if(reveal) effects();
}

void App::effects() {
    bool win=game.correct();
    float a=game.reveal-(win?.63f:.56f);
    if(a<0 || game.picked<0) return;
    Camera cam(game);
    ImU32 palette[]={rgb(0xffda16),rgb(0x5afaff),rgb(0xff5092),rgb(0x57ff89),white};
    for(int i=0;i<72;++i) {
        float p=a-(i%10)*.012f;
        if(p<0) continue;
        float theta=i*2.4f;
        float speed=1+(i*63)%410*.007f;
        float x=laneX(game.lane)+(i%2?1:-1)*(win?1.44f:.83f)+p*speed*std::sin(theta);
        float y=(win?1.4f:.96f)+p*(speed*std::cos(theta)+(win?4:1.5f))-p*p*(win?5.7f:8.8f);
        float z=(win?8.3f:5.25f)-p*(win?3.6f:.9f)+p*std::cos(theta);
        if(y<0 || z<1.6f) continue;
        auto q=cam.project(x,y,z);
        ImU32 col=win?palette[i%5]:(i%2?rgb(0xffb106):rgb(0xffefaa));
        line(q.x,q.y,q.x+std::sin(theta+8*p)*14,q.y+std::cos(theta+8*p)*15,col,win?7:4);
    }
}
void App::hud() {
    bool controls=panel==Panel::None;
    pic("title",21,12,259,138);
    pic("question",292,6,1016,209);
    text("Câu "+std::to_string(game.current+1)+" / "+std::to_string(game.order.size()),800,39,41,white,.5f,true,true);
    if(game.reveal<.38f) fit(game.question().text,800,128,820,106,55,3);
    else {
        float y=103-6*std::sin(3.14f*unit((game.reveal-.38f)*3));
        bool win=game.correct();
        text(win?"Chính xác!  +100":game.picked<0?"Hết giờ!  -1 lượt":"Va chạm!  -1 lượt",800,y,48,win?gold:rgb(0xff9986),.5f,true,true);
        fit(string("Đáp án ")+letters[game.question().key]+"  •  "+game.question().answers[game.question().key],800,151,807,58,35);
    }
    plate(33,172,196,141,false,25);
    pic("cup",50,188,55,55);
    text("Điểm",156,198,26);
    text(std::to_string(game.score),156,229,42,gold,.5f,true,true);
    line(51,253,212,253,rgb(0x498bdf),1.8f);
    for(int i=0;i<3;i++) pic("heart",51+56*i,263,47,43,i<game.lives?white:rgb(0x737bbf,130));
    plate(1354,28,215,117,false,29);
    bool low=game.remaining<=3;
    auto tick=low?rgb(0xff6a74):white;
    circle(1407,82,23,0,tick,4);
    line(1407,59,1407,50,tick,4);line(1399,50,1415,50,tick,4);
    line(1392,65,1386,59,tick,4);
    line(1407,82,1414,68,tick,4);
    circle(1407,82,3,tick);
    text(std::to_string(int(std::ceil(game.remaining)))+"s",1491,77,62,tick,.5f,true,true);
    if(game.stage==Stage::Ready) {
        bool over=controls && hit(1354,28,215,117);
        rect(1375,106,172,32,over?rgb(0xffef98):gold,13);
        icon(Icon::Next,1409,122,17,rgb(0x122952));
        text("Bắt đầu",1473,121,26,rgb(0x122952));
        if(over && clicked) {game.stage=Stage::Running;sound(Sound::Go);}
    } else {
        rect(1373,112,176,16,rgb(0x3d5d91),8);
        rect(1373,112,176*(game.remaining/game.seconds),16,low?rgb(0xff4767):gold,8);
        line(1381,115,1374+std::max(7.f,166*(game.remaining/game.seconds)),115,rgb(0xfffac0,185),2);
    }
    if(roundButton(options.audio?Icon::Volume:Icon::Mute,1450,197)) {
        options.audio=!options.audio;
        if(!options.audio) audio.close(); else sound(Sound::Select);
        storeOptions();
    }
    if(roundButton(Icon::Pause,1533,197)) togglePause();

    float dy=game.stage==Stage::Reveal ? (148+oy/scale)*smooth(game.reveal*5)*(1-smooth((game.reveal-2.21f)*2.3f)) : 0;
    plate(33,766+dy,371,103);
    Icon arrows[]={Icon::Left,Icon::Up,Icon::Right};
    for(int i=0;i<3;++i) {
        float x=53+i*57;
        bool hover=controls && game.accepting() && hit(x,782+dy,51,70);
        rect(x,793+dy,49,51,rgb(0x2589eb),11);
        rect(x,790+dy,49,49,hover?gold:rgb(0xf4fcff),10,hues[i],2);
        icon(arrows[i],x+24.5f,815+dy,32,rgb(0x053485));
        if(hover && clicked) answer(i);
    }
    line(237,785+dy,237,850+dy,rgb(0x477dc2),2);
    text("Chọn làn",317,800+dy,28);
    text("A  W  D",317,834+dy,31,gold);
    bool focus=controls && hit(1240,792+dy,245,74);
    plate(1240,792+dy,245,74,focus);
    icon(Icon::File,1278,828+dy,32,cyan);
    text("Bộ câu hỏi",1386,828+dy,32);
    if(focus && clicked) openEditor();
    if(roundButton(Icon::Full,1535,829+dy))
        SDL_SetWindowFullscreen(win,!(SDL_GetWindowFlags(win)&SDL_WINDOW_FULLSCREEN));
}
