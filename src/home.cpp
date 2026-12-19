#include "app.h"

namespace {
constexpr float pi=3.14159265f;
constexpr float tau=2*pi;
constexpr float menuX=119, menuW=470;
constexpr float rowY[]={342,461,564,667};
constexpr float rowH[]={97,84,84,84};
constexpr const char* labels[]={"Chơi ngay","Bộ câu hỏi","Cài đặt","Thoát"};

void symbol(App& a,int i,float x,float y,ImU32 ink) {
    if(i==0) {a.icon(Icon::Next,x,y,43,ink);return;}
    if(i==1) {
        a.rect(x-14,y-12,25,30,0,4,ink,3);
        a.rect(x-7,y-17,25,30,rgb(0x112e6d),4,ink,3);
        a.text("?",x+5,y-2,31,ink);
    }
    if(i==2) {
        a.circle(x,y,13,0,ink,5);
        a.circle(x,y,5,ink);
        for(int k=0;k<8;k++) {
            float dx=std::cos(k*pi*.25f),dy=std::sin(k*pi*.25f);
            a.line(x+dx*14,y+dy*14,x+dx*19,y+dy*19,ink,6.8f);
        }
    }
    if(i==3) {
        a.dl->PathArcTo(a.pos(x,y+2),16*a.scale,-.28f*pi,1.28f*pi,36);
        a.dl->PathStroke(ink,0,4*a.scale);
        a.line(x,y-18,x,y,ink,4.6f);
    }
}

// The ring is behind the cockpit, and the dial follows the ellipse of
// the turntable. Moving lights use the menu clock, never the race clock.
void lightRig(App& a,float t) {
    auto halo=[&](float x,float y,float w,float h,ImU32 c){
        a.pic("aura",x-w*.5f,y-h*.5f,w,h,c);
    };
    halo(1100,361,825,730,rgb(0x26c7ff,105));
    auto arc=[&](float r,float from,float to,ImU32 col,float thick) {
        a.dl->PathArcTo(a.pos(1100,419),r*a.scale,from,to,std::max(5,int(37*(to-from))));
        a.dl->PathStroke(col,0,thick*a.scale);
    };
    // Broken halo with a pair of travelling light pulses.
    arc(296,pi*.96f,pi*2.04f,rgb(0x19bfff,56),15);
    arc(295,pi*.96f,pi*2.04f,rgb(0x6aefff,91),2);
    arc(313,pi*.99f,pi*2.01f,rgb(0x65cfff,69),1.5f);
    for(int i=0;i<84;i++) {
        float angle=pi*(1+i/84.f);
        float inner=i%7?312:306;
        float c=std::cos(angle),s=std::sin(angle);
        a.line(1100+c*inner,419+s*inner,1100+317*c,419+317*s,rgb(0xb9faff,i%7?87:168),i%7?1.6f:3);
    }
    for(int i=0;i<4;i++) {
        float angle=pi*(1.005f+i*.252f);
        arc(295,angle,angle+.31f,rgb(0x42ebff,156),4);
    }
    for(int i=0;i<2;i++) {
        float p=std::fmod(.18f*t+i*.5f+.21f,1.f),angle=pi*(1+p);
        float fade=std::min({1.f,p*9,(1-p)*9});
        arc(295,angle-.136f,angle,rgb(0xb8feff,int(235*fade)),5);
        float x=1100+295*std::cos(angle), y=419+295*std::sin(angle);
        halo(x,y,113,47,rgb(0x0ee8ff,int(215*fade)));
        halo(x,y,98,6,rgb(0xd5ffff,int(250*fade)));
        a.circle(x,y,3.3f,rgb(0xffffff,int(255*fade)));
    }
    for(int i=0;i<3;i++) {
        float angle=.47f*t+i*tau/3;
        auto point=[&](float u) {return a.pos(1100+398*std::cos(u),675+112.6f*std::sin(u));};
        for(int j=0;j<18;j++)
            a.dl->AddLine(point(angle-.023f*(j+1)),point(angle-.023f*j),rgb(0xeaffff,245-13*j),a.scale*4);
        float x=1100+398*std::cos(angle), y=675+112.6f*std::sin(angle);
        halo(x,y,120,43,rgb(0x3ffaff,205));
        halo(x,y,78,7,white);
    }
    for(int i=0;i<28;i++) {
        float f=std::fmod(t*(.08f+.01f*(i%6))+i*.372f,1.f);
        float x=730+float(i*131%758)+9*std::sin(f*7+i),y=649-440*f;
        float opacity=std::sin(f*pi);
        ImU32 col=rgb(i%4==0?0xcda3ff:0x8befff,int(213*opacity));
        a.line(x,y,x,y-3-i%5,col,1.4f+i%3);
    }
}
}

void App::activateChoice(int index) {
    if(panel!=Panel::Home) return;
    homeChoice=index;
    switch(index) {
        case 0: reset();break;
        case 1: sound(Sound::Select);openEditor();break;
        case 2: sound(Sound::Select);panel=Panel::Settings;break;
        case 3: running=false;break;
    }
}
void App::goHome() {
    // No race remains active after leaving the pause or results panel.
    if(panel==Panel::Pause || panel==Panel::Result || panel==Panel::Camera) {
        rememberQuestions();
        game.start(deck,options);
        homeChoice=0;
        choiceGlow={1,0,0,0};
    }
    previous=Panel::None;
    panel=Panel::Home;
    confirm=Action::None;
    keyboardFocus=true;
    sound(Sound::Select);
}

void App::mainMenu() {
    float t=menuTime, dx=ox/scale,dy=oy/scale;
    // Extend the set for ultrawide and taller windows while maintaining the
    // kart's relationship to the circular floor in the 16:9 safe area.
    auto backdrop=ImTextureID(uintptr_t(tex("showroom")));
    auto tile=[&](float x,float y,float w,float h,float u,float v,float r,float b) {
        int nx=std::max(1,int(std::ceil(w*scale/325)));
        int ny=std::max(1,int(std::ceil(h*scale/325)));
        for(int j=0;j<ny;j++) for(int i=0;i<nx;i++) {
            auto xy=[&](int a,int b) {return pos(x+w*a/nx,y+h*b/ny);};
            auto uv=[&](int k,int l) {return V{u+(r-u)*k/nx,v+(b-v)*l/ny};};
            dl->AddImage(backdrop,xy(i,j),xy(i+1,j+1),uv(i,j),uv(i+1,j+1));
        }
    };
    tile(0,0,1600,900,0,0,1,1);
    if(dx>.01f) {
        tile(-dx,0,dx,900,.045f,0,0,1);
        tile(1600,0,dx,900,1,0,.972f,1);
        dl->AddRectFilledMultiColor(pos(-dx,0),pos(0,900),rgb(0x02081d),0,0,rgb(0x02081d));
        dl->AddRectFilledMultiColor(pos(1600,0),pos(1600+dx,900),0,rgb(0x02081d),rgb(0x02081d),0);
    }
    if(dy>.01f){
        tile(0,-dy,1600,dy,0,.02f,1,0);
        tile(0,900,1600,dy,0,1,1,.987f);
        dl->AddRectFilledMultiColor(pos(0,-dy),pos(1600,0),rgb(0x02081d),rgb(0x02081d),0,0);
        dl->AddRectFilledMultiColor(pos(0,900),pos(1600,900+dy),0,0,rgb(0x02081d),rgb(0x02081d));
    }
    lightRig(*this,t);
    car(1075,709,550,true);
    pic("brandLight",1316,50,225,47);
    pic("aura",-9,-62,762,509,rgb(0x045eff,129));
    pic("title",92,37,531,282);
    // A tiny specular glint on the racing wordmark.
    float glint=std::pow(std::max(0.f,std::cos(t*1.71f)),6.f);
    if(glint>.025f) {
        auto c=rgb(0xffffff,int(235*glint));
        pic("aura",198,79,112,9,c);
        pic("aura",249,53,10,63,c);
    }
    int chosen=-1;
    for(int i=0;i<4;i++) {
        float y=rowY[i], h=rowH[i], w=menuW;
        bool over=panel==Panel::Home && hit(menuX-4,y,menuW+26,h);
        if(over && (!keyboardFocus || clicked)) {
            if(i!=homeChoice && !clicked) sound(Sound::Select);
            homeChoice=i;keyboardFocus=false;
            if(clicked) chosen=i;
        }
        float focus=choiceGlow[i], x=menuX+13*focus;
        bool current=i==homeChoice;
        float mid=y+h*.5f;
        auto glow=rgb(i?0x07d4ff:0xffb800,int(40+80*focus));
        pic("aura",x-67,y-h*.60f,w+134,h*2.34f,glow);
        bool play=i==0;
        ImU32 ink=play?rgb(0x091848):white;
        ImU32 edge=play?rgb(0xfff5a2):current?rgb(0x87ffff):rgb(0x3569bb);
        ImU32 hi=play?rgb(0xfff367):current?rgb(0x0867ae):rgb(0x153774);
        ImU32 low=play?rgb(0xffab05):current?rgb(0x092e72):rgb(0x091b4a);
        cutPanel(x,y+6,w,h,19,rgb(0x051131),play?rgb(0xbd5606):rgb(0x021238),rgb(0x030f36));
        cutPanel(x,y,w,h,19,hi,low,edge);
        line(x+22,y+2,x+w-2,y+2,play?rgb(0xfffcdd):rgb(0x6aceff,99),2.4f);
        if(current) {
            line(x-9,y+22,x-9,y+h-5,play?gold:cyan,5);
            line(x-9,y+22,x+11,y+2,play?gold:cyan,5);
        }
        symbol(*this,i,x+53,mid,play?ink:cyan);
        line(x+98,mid-20,x+86,mid+20,play?rgb(0xee8a06):rgb(0x3065ab),2.5f);
        text(labels[i],x+122,mid,play?47:40,ink,0,true,!play);
        for(int k=0;k<(play?3:1);k++) {
            int bright=int(124+110*std::cos(4.7f*t+k*.97f));
            ImU32 col=play?rgb(0x29224a,bright):rgb(0x79ecff,int(75+155*focus));
            icon(Icon::Arrow,x+w-38-k*18,mid,play?32:25,col);
        }
    }
    float bottom=824;
    for(int i=0;i<2;i++) {
        float x=132+47*i;
        rect(x,bottom-18,39,35,rgb(0x061637),7,rgb(0x466ea5),1.5f);
        icon(i?Icon::Down:Icon::Up,x+19.5f,bottom,20,rgb(0xb9d7ff));
    }
    text("Chọn",232,bottom,25,rgb(0xb1cdee),0,false);
    rect(341,bottom-18,80,35,rgb(0x061637),7,rgb(0x466ea5),1.5f);
    text("Enter",381,bottom,23,rgb(0xd6eaff));
    text("Xác nhận",437,bottom,25,rgb(0xb1cdee),0,false);
    if(chosen>=0) activateChoice(chosen);
}
