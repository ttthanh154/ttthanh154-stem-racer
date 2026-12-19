#include "app.h"
#include "camera.h"
using namespace circuit;
void drawRails(App&,const Camera&);
void drawFinishLine(App&,const Camera&,float,float);
namespace {
constexpr float pi=3.14159265f;
constexpr float crossTime=1.65f, cutTime=2.65f, endTime=6.9f;
constexpr float initialZ=28.f;
constexpr float acceleration=(initialZ-kartZ-9*crossTime)/(crossTime*crossTime);
float travel(float t) {return t*(9+acceleration*t);}
float frac(float a){return a-std::floor(a);}
unsigned hash(unsigned i) {
    i^=i>>16;i*=0x7feb352du;i^=i>>15;i*=0x846ca68bu;return i^(i>>16);
}
float noise(unsigned i) {return (hash(i)>>8)*(1.f/16777216);}
ImU32 tint(ImU32 c,float f){return (c&0xffffff)|(ImU32(255*sat(f))<<24);}
void glow(App& a,float x,float y,float w,float h,ImU32 c){
    a.pic("aura",x-w*.5f,y-h*.5f,w,h,c);
}
void glint(App& a,float x,float y,float r) {
    if(r<1) return;
    glow(a,x,y,r*6,r*5,rgb(0xffbc28,178));
    glow(a,x,y,r*8,r*.33f,white);
    for(int i=0;i<4;i++) {
        float u=std::cos(i*pi*.5f),v=std::sin(i*pi*.5f);
        a.dl->AddTriangleFilled(a.pos(x-u*r*.16f,y-v*r*.16f),a.pos(x+r*(u+.16f*v),y+r*(v-.16f*u)),a.pos(x+r*.17f*v,y-r*.17f*u),white);
    }
}
// Subdivide the hall texture to keep UV interpolation stable with SDL software.
void hall(App& a) {
    float dx=a.ox/a.scale,dy=a.oy/a.scale;
    auto id=ImTextureID(uintptr_t(a.tex("podium")));
    auto tile=[&](float x,float y,float w,float h,float u,float v,float du,float dv) {
        int cols=std::max(1,int(std::ceil(w*a.scale/300.f)));
        int rows=std::max(1,int(std::ceil(h*a.scale/300.f)));
        for(int j=0;j<rows;j++) for(int i=0;i<cols;i++) {
            auto p=[&](int i,int j){return a.pos(x+w*i/cols,y+h*j/rows);};
            auto uv=[&](int i,int j){return V{u+du*i/cols,v+dv*j/rows};};
            a.dl->AddImage(id,p(i,j),p(i+1,j+1),uv(i,j),uv(i+1,j+1));
        }
    };
    tile(0,0,1600,900,0,0,1,1);
    ImU32 dark=rgb(0x010722);
    if(dx>.01f) {
        tile(-dx,0,dx,900,.05f,0,-.05f,1);
        tile(1600,0,dx,900,1,0,-.05f,1);
        a.dl->AddRectFilledMultiColor(a.pos(-dx,0),a.pos(0,900),dark,0,0,dark);
        a.dl->AddRectFilledMultiColor(a.pos(1600,0),a.pos(1600+dx,900),0,dark,dark,0);
    }
    if(dy>.01f) {
        tile(0,-dy,1600,dy,0,.012f,1,-.012f);
        tile(0,900,1600,dy,0,1,1,-.012f);
        a.dl->AddRectFilledMultiColor(a.pos(0,-dy),a.pos(1600,0),dark,dark,0,0);
        a.dl->AddRectFilledMultiColor(a.pos(0,900),a.pos(1600,900+dy),0,0,dark,dark);
    }
}
// Cloth folds carry the highlights across the checks as the flag unfurls.
void chequeredFlag(App& a,float t,float side) {
    auto p=[&](float u,float v) {
        float wave=std::sin(8*u-5*t+v*.9f+side);
        return a.pos(800+side*(294+u*197+41*(1-v)+wave*6*u),
                     41+111*v-17*u+17*u*wave+15*std::sin(pi*u));
    };
    a.dl->AddLine(p(0,-.05f),p(0,1.22f),gold,7*a.scale);
    auto flags=a.dl->Flags;
    a.dl->Flags&=~ImDrawListFlags_AntiAliasedFill;
    for(int i=0;i<24;i++) for(int j=0;j<5;j++) {
        float u=i/24.f,v=j/5.f,r=(i+1)/24.f,b=(j+1)/5.f;
        int l=int(211+43*std::cos(8*u-5*t+v*.9f+side));
        ImU32 c=(i/3+j)%2?IM_COL32(l-17,l-8,255,255):IM_COL32(5,9,l/5,255);
        a.dl->AddQuadFilled(p(u,v),p(r,v),p(r,b),p(u,b),c);
    }
    a.dl->Flags=flags;
}
// Radial firework shells with air drag, gravitational drop and fading trails.
void shell(App& a,float x,float y,float t,float size,ImU32 color) {
    if(t<-.34f || t>1.8f) return;
    if(t<0) {
        float tip=y-900*t;
        a.line(x,tip,x,tip+63,rgb(0xffce63,180),3);
        glint(a,x,tip,9);
        return;
    }
    float lit=1-ease((t-.31f)/1.49f);
    glow(a,x,y,480*size,390*size,tint(color,lit*.37f));
    glint(a,x,y,63*(1-ease(t/.35f)));
    for(int i=0;i<88;i++){
        float angle=2*pi*(i/88.f+.008f*noise(i));
        float r=(113+113*noise(i+94))*size;
        float vx=r*std::cos(angle),vy=r*std::sin(angle);
        float strength=lit*(.54f+.46f*std::sin(i*4+t*11)*std::sin(i*4+t*11));
        auto point=[&](float h){
            h=std::max(0.f,h);
            float d=1-std::exp(-2.25f*h);
            return a.pos(x+d*vx,y+d*vy+43*h*h);
        };
        a.dl->AddLine(point(t-.22f),point(t),tint(color,.68f*strength),a.scale*2.1f);
        a.dl->AddLine(point(t-.046f),point(t),tint(i%4?rgb(0xfff5d4):white,strength),a.scale*3.2f);
    }
}
void fountains(App& a,float t) {
    for(float s:{-1.f,1.f}) {
        float x=800+665*s;
        glow(a,x,608,194,298,rgb(0xff8c00,184));
        for(int i=0;i<125;i++) {
            float age=frac(t*(1.2f+noise(i+70)*.41f)+noise(i+340));
            float vx=(noise(i+41)-.5f)*265;
            float vy=484+noise(i+100)*335;
            auto spark=[&](float u){return a.pos(x+vx*u,624-vy*u+u*u*450);};
            a.dl->AddLine(spark(age),spark(std::max(0.f,age-.013f-.05f*noise(i+18))),
                          tint(i%3?rgb(0xffdb58):white,1-ease((age-.22f)*1.3f)),a.scale*2.8f);
        }
        glint(a,x,621,22);
    }
}
void ribbon(App& a,float x,float y,float length,float phase,ImU32 color) {
    float dx=std::cos(phase)*length,dy=std::sin(phase)*length;
    float w=.37f*std::cos(phase*2.23f);
    auto p=[&](int i,int j) {return a.pos(x+dx*i-dy*w*j,y+dy*i+dx*w*j);};
    a.dl->AddQuadFilled(p(-1,-1),p(1,-1),p(1,1),p(-1,1),color);
}
constexpr ImU32 palette[]={rgb(0xffce0b),rgb(0xff8c14),rgb(0xfff597),rgb(0x24f7ff),white,rgb(0xff519b),gold};
void confetti(App& a,float t,bool front) {
    auto old=a.dl->Flags;
    a.dl->Flags&=~ImDrawListFlags_AntiAliasedFill;
    for(int i=front?190:0;i<(front?295:190);i++) {
        float x=noise(i+12)*1800-100+45*std::sin(3*t+i);
        float y=frac(noise(i+870)+t*(.18f+.21f*noise(i+34)))*880-50;
        if(front && x>180 && x<1370 && y>150 && y<714) continue;
        float scale=front?1.36f:.92f;
        ribbon(a,x,y,scale*(4+5*noise(i+36)),4.8f*t+i*1.51f,tint(palette[i%7],.95f*(1-ease((y-691)/99))));
    }
    a.dl->Flags=old;
}
void podium(App& a,float t) {
    hall(a);
    auto& game=a.game;
    for(int i=0;i<6;i++){
        float x=i<3?100+i*77:1500-(i-3)*77;
        float u=x+(i<3?1:-1)*(216+320*std::sin(1.38f*t+i*1.8f));
        a.dl->AddTriangleFilled(a.pos(x,486),a.pos(u-73,-a.oy/a.scale),a.pos(u+73,-a.oy/a.scale),rgb(0x64eaff,21));
    }
    shell(a,216,219,t-.21f,.95f,rgb(0xffc21d));
    shell(a,1437,190,t-.58f,.91f,rgb(0xff88db));
    shell(a,879,244,t-1.33f,1.15f,rgb(0x4bf3ff));
    shell(a,236,258,t-2.04f,1.18f,rgb(0x2edbff));
    shell(a,1404,226,t-2.57f,1.2f,rgb(0xffbd32));
    shell(a,119,165,t-3.25f,.80f,rgb(0xffae41));
    confetti(a,t,false);
    fountains(a,t);
    float entry=ease(t/.59f);
    float bounce=1+.065f*std::sin(entry*pi);
    float h=(260+106*entry)*bounce,w=h*6/7;
    float x=501-w*.5f,y=544-h;
    glow(a,500,365,689,651,rgb(0xffb928,216));
    glow(a,501,541,358,58,rgb(0x130621,237));
    a.pic("trophy",x,y,w,h);
    for(auto p:{V{.19f,.061f},V{.6f,.12f},V{.5f,.213f},V{.306f,.76f}}){
        float f=std::max(0.f,std::cos(3.8f*t+p.x*14+p.y*4));
        glint(a,x+p.x*w,y+p.y*h,25*f*f*f*f);
    }
    a.car(1060,662,458,true,t);
    // Lettering is baked at high resolution. Scaling the mesh on entrance
    // avoids adding a different font size to the atlas for every frame.
    for(float side:{-1.f,1.f}) chequeredFlag(a,t,side);
    float k=.77f+.23f*ease(t/.32f)+.059f*std::sin(pi*ease(t/.49f));
    glow(a,800,125,800,258,rgb(0x1261ff,162));
    a.pic(game.perfect()?"champion":"complete",800-343*k,95-105*k,686*k,211*k);
    glint(a,572,66,23*std::max(0.f,std::cos(3.4f*t)));
    glint(a,1081,124,19*std::max(0.f,std::sin(4*t)));
    a.pic("title",28,18,217,115);
    a.pic("brandLight",1368,48,201,42);
    confetti(a,t,true);
    int points=int(std::lround(game.score*ease((t-.17f)/1.65f)));
    a.text(std::to_string(points)+" điểm",501,623,70,gold,.5f,true,true);
    a.text("Đúng "+std::to_string(game.score/100)+" / "+std::to_string(game.order.size())+
           " câu   •   Còn "+std::to_string(game.lives)+" lượt",501,675,30,white,.5f,true,true);
}
// Two staggered bursts from the edges of the finish line. Advance each
// fragment in track coordinates, with drag and gravity before projection.
void crossing(App& a,const Camera& cam,float z,float t) {
    if(t<.68f) return;
    for(int i=0;i<370;i++) {
        float age=t-.68f-noise(i+61)*.65f;
        if(age<=0) continue;
        float lift=1-std::exp(-age*2.2f);
        float x=(i%2?1:-1)*(6.13f-lift*(1.2f+noise(i+70)*8.1f));
        float y=.5f+(8+noise(i+4)*5)*age-7.1f*age*age;
        float depth=z+age*(2+noise(i+11)*12)-2.f;
        if(y<.15f || depth<1.2f) continue;
        auto p=cam.project(x,y,depth);
        if(p.x < -120-a.ox/a.scale || p.x>1720+a.ox/a.scale) continue;
        ribbon(a,p.x,p.y,std::min(21.f,p.scale*.075f),age*8.35f+i,palette[i%7]);
    }
}
void wipe(App& a,float t) {
    float d=(t-cutTime)/.34f;
    if(std::abs(d)>=1) return;
    float left=-a.ox/a.scale, right=1600-left,top=-a.oy/a.scale,bottom=900-top;
    float length=right-left+(bottom-top)*.29f+132;
    float x=800+d*length;
    auto p=[&](float u,float v){return a.pos(x+u-.29f*(v-450),v);};
    for(int i=0;i<20;i++) for(int j=0;j<10;j++){
        float l=length*(i*.05f-.5f),r=l+length*.05f;
        float y=top+(bottom-top)*.1f*j,b=y+(bottom-top)*.1f;
        a.dl->AddQuadFilled(p(l,y),p(r+1,y),p(r+1,b+1),p(l,b+1),(i+j)%2?rgb(0x062258):rgb(0xebf4ff));
    }
    for(float side:{-1.f,1.f}) {
        float l=length*side*.5f;
        a.dl->AddLine(p(l,top),p(l,bottom),gold,32*a.scale);
        a.dl->AddLine(p(l,top),p(l,bottom),white,5*a.scale);
    }
}
}

void App::finishRace() {
    rememberQuestions();
    if(!game.earnedFinish()) {
        panel=Panel::Result;
        sound(Sound::Loss);
        return;
    }
    panel=Panel::Victory;
    finishTime=0;
    finishStart=game.distance;
    game.speed=9;
    sound(Sound::Victory);
}
void App::advanceFinish(float dt) {
    float last=finishTime;
    finishTime=std::min(endTime,finishTime+dt);
    float t=std::min(finishTime,cutTime);
    game.time+=t-std::min(last,cutTime);
    game.speed=9+2*acceleration*t;
    game.distance=finishStart+travel(t);
    float u=sat(t/1.23f);
    game.position=1+(game.lane-1)*(1-ease(u));
    game.camera=1+(game.lane-1)*(1-ease(t/1.39f));
    game.velocity=(1-game.lane)*6*u*(1-u)/1.23f;
    if(finishTime>=endTime) panel=Panel::Result;
}
void App::skipFinish() {
    if(panel!=Panel::Victory) return;
    advanceFinish(endTime);
    audio.stop();
}
void App::victory() {
    float t=finishTime;
    if(t<cutTime) {
        Camera cam(game);
        road();flags();drawRails(*this,cam);
        float z=initialZ-travel(t);
        drawFinishLine(*this,cam,z,game.time);
        auto p=cam.project(laneX(game.position),0,kartZ);
        car(p.x,p.y,p.scale*1.39f);
        crossing(*this,cam,z,t);
        // Tangential streaks emphasize the acceleration without moving the HUD.
        float strength=ease((t-.75f)/.7f);
        for(int i=0;i<48;i++) {
            float v=frac(t*1.71f+noise(i));
            float s=(i%2?1:-1),x=s*(540+v*371),y=(noise(i+54)-.37f)*x;
            line(800+x,cam.skyline+y,800+x*1.28f,cam.skyline+y*1.28f,
                tint(white,.48f*strength*std::sin(pi*v)),i%3?2:4);
        }
    } else podium(*this,t-cutTime);
    wipe(*this,t);
    if(panel==Panel::Victory) {
        bool hot=hit(1358,799,196,66);
        rect(1358,803,196,59,rgb(0x031139,hot?247:185),14,hot?cyan:rgb(0xffffff,100),1.5f);
        text("Bỏ qua",1440,832,29,white);
        icon(Icon::Arrow,1506,832,28,cyan);
        if(hot && clicked) skipFinish();
    } else if(panel==Panel::Result) {
        if(button("Bộ câu hỏi",310,779,290,76,false,Icon::File)) openEditor();
        if(button("Chơi lại",619,779,362,76,true,Icon::Restart)) reset();
        if(button("Menu chính",1000,779,290,76,false,Icon::Left)) goHome();
    }
}

void App::startLights() {
    float t=game.time;
    bool green=t>=Race::green;
    float u=green?t-Race::green:frac(t);
    if(!green) {
        pic("title",33,22,228,121);
        glow(*this,1457,74,310,111,rgb(0x081f60,221));
        pic("brandLight",1342,52,222,46);
    }
    float y=101-260*ease((u-.27f)/.32f)*(green?1:0);
    if(y>-90) {
        line(610,-oy/scale,610,y-53,rgb(0x12234b),8);
        line(990,-oy/scale,990,y-53,rgb(0x12234b),8);
        cutPanel(572,y-60,456,128,25,rgb(0x030819),rgb(0x09133b),rgb(0x00134b));
        cutPanel(572,y-67,456,126,25,rgb(0x192958),rgb(0x010622),rgb(0x8cc7ff));
        for(int i=0;i<3;i++){
            float x=666+134*i;
            bool lit=green || int(t)>=i;
            ImU32 c=green?rgb(0x17ff91):rgb(0xff143e);
            circle(x,y-4,50,rgb(0x000821),rgb(0x345384),3);
            circle(x,y-4,42,lit?c:rgb(0x17243e));
            if(lit) {
                glow(*this,x,y-4,227,211,tint(c,.79f));
                glow(*this,x,y-4,113,109,green?rgb(0xdaff92):rgb(0xff9754));
            }
            for(int r=-4;r<=4;r++) for(int k=-4;k<=4;k++) if(k*k+r*r<=22)
                dl->AddCircleFilled(pos(x+8*k,y-4+8*r),2.8f*scale,lit?rgb(0xffefce,172):rgb(0x34466a),6);
        }
    }
    if(!green) {
        constexpr const char* digits[]={"three","two","one"};
        float k=.96f+.22f*(1-ease(u/.2f))-.2f*ease((u-.81f)/.19f);
        float cy=339+33*ease((u-.82f)/.18f);
        glow(*this,800,cy,569,430,rgb(0x063bd2,189));
        pic(digits[std::min(int(t),2)],800-146*k,cy-159*k,292*k,318*k);
        glint(*this,854,cy-88,24*(1-ease(u/.63f)));
    } else {
        float k=.66f+.15f*ease(u/.19f)+.23f*ease((u-.37f)/.31f);
        float fade=1-ease((u-.29f)/.39f);
        glow(*this,800,338,822,238,tint(rgb(0x05ff9b),fade*.58f));
        pic("launch",800-444*k,337-105*k,888*k,210*k,tint(white,fade));
    }
}
