#include "app.h"
#include "fabric.h"

namespace {
float unit(float x){return std::clamp(x,0.f,1.f);}
float smooth(float x){x=unit(x);return x*x*(3-2*x);}
ImU32 fade(ImU32 c,float alpha){return (c&0xffffff)|(ImU32(unit(alpha)*255)<<24);}
float cycle(float t){return t-std::floor(t);}
}
// A road plane in perspective. Use unmarked asphalt from the center of the
// track as the material. Keep the shoulders, sunlight and scenery in place.
void App::road() {
    float dx=ox/scale,dy=oy/scale;
    float horizon=422.f-dy*.062f, slope=1.45f*(800+dx)/800*450/(450+dy);
    float maxDepth=901+dy-horizon;
    float z=game.time*.55f;
    if(game.stage==Stage::Reveal) {
        float a=game.reveal;
        if(game.correct()) z+=1.7f*smooth((a-.25f)*.74f);
        else z-=std::max(0.f,a-.38f)*.60f;
    }
    ImTextureID surface=(ImTextureID)(uintptr_t)tex("track");
    // Keep the original light and shadows on the pavement. Mirror clean
    // strips at the same depth, then project our moving markings over them.
    float start=10, end=std::min(maxDepth,660.f/slope);
    for(int d:{-1,1}) {
        auto corner=[&](float a,float edge){return pos(800+d*slope*a*edge,horizon+a);};
        auto uv=[&](float a,float edge){return V{.5f+d*slope*a*edge/(1600+2*dx),(horizon+a+dy)/(900+2*dy)};};
        dl->AddImageQuad(surface,corner(start,.77f),corner(start,1.80f),corner(end,1.80f),corner(end,.77f),
            uv(start,.77f),uv(start,.035f),uv(end,.035f),uv(end,.77f));
    }
    for(int i=0;i<32;i++) {
        float n=i-cycle(z*4.6f+.28f);
        float a=540/(n+1.f),b=n>.54f?std::min(maxDepth,540/(n+.46f)):maxDepth;
        if(a>maxDepth) continue;
        for(int d:{-1,1}) {
            float s=d*slope;
            auto corner=[&](float depth,float edge){
                return pos(800+(s+edge)*depth,horizon+depth);
            };
            dl->AddQuadFilled(corner(a,-.053f),corner(a,.053f),corner(b,.053f),corner(b,-.053f),rgb(0xf2f5ff));
        }
    }
}
void App::car(float x,float bottom,float w) {
    float t=game.time;
    float boost=game.correct()?smooth((game.reveal-.24f)*5)*(1-smooth((game.reveal-1)*2)):0;
    float bump=game.reveal>0 && !game.correct()?std::sin(unit((game.reveal-.37f)*2.1f)*3.14159f):0;
    float tilt=std::clamp(game.velocity*.005f,-.035f,.035f)+bump*std::sin(32*t)*.09f;
    x+=bump*std::sin(32*t)*14;
    float h=w*.95f, left=x-w*.5f, top=bottom-h+1.7f*std::sin(12*t)-bump*32;
    pic("aura",x-w*.76f,bottom-h*.21f,w*1.52f,h*.41f,rgb(0x000923,219));
    pic("aura",x-w*.62f,bottom-h*.12f,w*1.24f,h*.2f,rgb(0x001334,240));
    pic("aura",x-w*.45f,bottom-h*.17f,w*.9f,h*.26f,rgb(0x008eff,190));
    pic("kart",left,top,w,h,white,tilt,x,bottom);

    // A sewn back panel with anchored collar and belt. The airflow lifts
    // the fabric off the torso and moves creases outwards from the spine.
    float c=std::cos(tilt),s=std::sin(tilt);
    float wind=10*t+boost*2.7f;
    float strength=.69f+.36f*boost+.12f*std::abs(game.velocity);
    float sewn=scale*w*.216f;
    fabric(dl,tex(sewn<43?"jersey52":sewn<72?"jersey84":sewn<112?"jersey128":"jersey196"),options.eco?7:12,options.eco?6:10,[&](float u,float v) {
        float edge=2*u-1;
        float free=std::sin(3.141593f*v);
        float phi=wind-6.6f*v-3*edge*edge;
        float side=std::sin(1.25f*wind-7*v+3*edge);
        float z=free*strength*(.68f+.33f*std::sin(phi)+.16f*side);
        float px=w*((.108f+z*.017f)*edge+.006f*free*side);
        float py=top-bottom+h*(.348f+.173f*v-.012f*z+.007f*free*side);
        float light=.96f+strength*free*(.088f*std::cos(phi)+.089f*edge*side);
        return ClothPoint{pos(x+c*px-s*py,bottom+s*px+c*py),light};
    });
    float yaw=.34f*std::tanh(.32f*game.velocity)
        +.135f*(game.position-1)*(1-smooth((game.reveal-1.4f)*1.6f))
        +.021f*std::sin(t*2.9f);
    float localY=top+h*.642f-bottom;
    wing(x-s*localY,bottom+c*localY,w,tilt,yaw,boost);
    for(int side:{-1,1}) {
        float px=x+w*.108f*side+tilt*h*.15f,py=top+h*.844f+tilt*w*.108f*side;
        float length=h*(.46f+.045f*std::sin(34*t+side)+boost*.6f);
        float offset=w*.118f*side-game.velocity*16;
        pic("aura",px-39,py-36,78,83,rgb(0x12f9ff,160));
        for(int r=4;r>=1;--r) {
            float v=w*.026f*r;
            dl->AddQuadFilled(pos(px-v,py),pos(px+v,py),pos(px+offset+v*1.4f,py+length),pos(px+offset-v*1.4f,py+length),rgb(0x008cff,28));
            dl->AddTriangleFilled(pos(px-v*.54f,py),pos(px+v*.54f,py),pos(px+offset*.8f,py+length*.82f),r==1?rgb(0xe8ffff,230):rgb(0x00ebff,70));
        }
        circle(px,py,w*.026f,rgb(0xefffff,230));
    }
    pic("aura",x+h*tilt-30,top-17,60,60,rgb(0xffdf33,int(106+70*std::sin(7*t))));
}
void App::world() {
    bool reveal=game.stage==Stage::Reveal || game.stage==Stage::Finish;
    bool success=reveal && game.correct();
    float t=game.time, rt=game.reveal;
    float back=smooth((rt-2.1f)/.55f);
    float drive=success?smooth((rt-.31f)/1.08f):0;
    float jump=success?std::sin(3.14159f*drive):0;
    float shake=reveal && !success ? std::sin(rt*99)*std::sin(unit((rt-.37f)/.34f)*3.14159f)*8 : 0;
    float dx=ox/scale,dy=oy/scale;
    road();
    flags();
    dl->AddRectFilledMultiColor(pos(-dx,520),pos(1600+dx,900+dy),0,0,rgb(0x031542,116),rgb(0x031542,116));
    // Light trails are projected from the vanishing point with increasing speed.
    int streaks=options.eco?12:32;
    for(int k=0;k<streaks;++k) {
        float phase=cycle(t*(.51f+.04f*(k%11))+k*.618033f+drive*1.7f);
        float depth=phase*phase;
        float side=(k%2?1.f:-1.f)*(260+(k*139)%1170);
        float reach=depth*(.045f+(k%6)*.022f+drive*.11f);
        auto ray=[&](float z){return pos(800+side*z,459+565*z);};
        dl->AddLine(ray(depth),ray(depth+reach),rgb(k%5==0?0x8cdcff:0xf4fdff,int((60+100*jump)*unit(depth*1.8f))),scale*(1+depth*5));
    }
    // Gates approach on the same road plane as their shadows. Text stays crisp
    // because it is laid out independently from the gate texture.
    for(int i=0;i<3;i++) {
        float delta=(i-1)*352.f;
        bool chosen=game.picked==i && reveal;
        bool target=game.question().key==i && reveal;
        bool focus=panel==Panel::None && !reveal && hit(800+delta-174,215,348,358);
        if(focus && clicked) {answer(i);clicked=false;}
        float enter=smooth(std::min(1.f,arrival*1.2f-i*.08f));
        float k=1+drive*drive*3.2f-(1-enter)*.26f;
        float x=800+delta*k-(game.lane-1)*352.f*(k-1+drive)+shake;
        float y=501+92*(k-1);
        float alpha=enter*(1-smooth((drive-.59f)*3.4f))*(1-back);
        if(reveal && !chosen && !target) alpha*=1-.23f*smooth(rt*4);
        if(alpha<.01f) continue;
        float w=355*k+(focus?12.f:0.f),h=w*.832f;
        auto ink=target && rt>.45f?rgb(0x45ffaf):hues[i];
        pic("aura",x-w*.7f,y-24,w*1.4f,58,fade(rgb(0x001238),alpha*.82f));
        pic("aura",x-w*.75f,y-h*.14f,w*1.5f,h*.56f,fade(ink,alpha*(chosen||focus?.87f:.48f)));
        if(focus || target) pic("aura",x-w*.69f,y-h*.96f,w*1.38f,h*.94f,fade(ink,alpha));
        pic("gate"+std::to_string(i),x-w*.5f,y-h*.96f,w,h,fade(white,alpha));
        for(int s:{-1,1}) {
            pic("aura",x+w*s*.398f-w*.155f,y-h*.074f,w*.31f,h*.155f,fade(ink,alpha));
            pic("aura",x+w*s*.398f-w*.1f,y-h*.027f,w*.2f,h*.056f,fade(white,alpha*.86f));
        }
        if(k<2.6f) {
            float labelAlpha=alpha*(1-smooth((k-1.78f)*1.28f));
            text(letters[i],x,y-h*.785f,64,fade(white,labelAlpha),.5f,true,true);
            fit(game.question().answers[i],x,y-h*.52f,w*.83f,h*.261f,44,3,fade(white,labelAlpha));
        }
        if(reveal && !success && rt>.25f && (chosen || target)) {
            circle(x,y-57,32,target?rgb(0x00b072):rgb(0xf42d41),white,3);
            icon(target?Icon::Check:Icon::X,x,y-57,42);
        }
        for(int j=0;j<2;j++) {
            float cy=y+8+j*26;
            float cx=x+delta*(.081f+.075f*j);
            float r=52+j*11.f;
            float glow=.84f+.15f*std::sin(t*5-j*1.8f);
            pic("aura",cx-108,cy-34,216,112,fade(ink,.68f*glow*alpha));
            for(int s:{-1,1}) {
                auto p1=pos(cx,cy),p2=pos(cx+s*r*.76f,cy+16),p3=pos(cx+s*r,cy+31),p4=pos(cx,cy+12);
                dl->AddQuadFilled(p1,p2,p3,p4,fade(ink,alpha*glow));
                line(cx,cy+1,cx+s*r*.76f,cy+17,fade(white,alpha*.77f*glow),2.6f);
            }
        }
    }
    float x=800+(game.position-1)*464*(1-drive)*(1-back);
    if(!success && game.picked>=0) {
        float cx=800+(game.lane-1)*446;
        float a=smooth(rt*4)*(1-back);
        float y=570-72*a;
        pic("aura",cx-227,y-54,454,194,fade(rgb(0xff2f0a),a*.77f));
        for(int j:{-1,1}) {
            rect(cx+j*141-10,y+20,20,83,fade(rgb(0x202746),a),4);
            rect(cx+j*141-26,y+95,52,11,fade(rgb(0x141b2f),a),3);
        }
        rect(cx-170,y,340,63,fade(rgb(0xd3292c),a),7,fade(white,a),3);
        for(int i=-2;i<=2;++i){
            float u=cx+i*61;
            dl->AddQuadFilled(pos(u-27,y+57),pos(u+3,y+5),pos(u+29,y+5),pos(u-2,y+57),fade(rgb(0xffefe2),a));
        }
    }
    float push=success?drive*(1-back):.29f*smooth(rt/.36f)*(1-smooth((rt-.36f)/.49f));
    car(x,850-248*push,300-124*push);
    if(reveal) effects();
}
void App::effects() {
    bool win=game.correct();
    float a=game.reveal-.38f;
    if(a<0) return;
    int count=options.eco?26:78;
    float x=800+(game.lane-1)*464.f;
    ImU32 palette[]={rgb(0xffda16),rgb(0x5afaff),rgb(0xff5092),rgb(0x57ff89),white};
    for(int i=0;i<count;i++) {
        float p=a-(i%10)*.014f;
        if(p<0) continue;
        float theta=i*2.4f;
        float speed=215+(i*63)%410;
        float px=x+(i%2?1:-1)*(win?110:76)+p*speed*std::sin(theta)*(win?1.75f:1.f);
        float py=(win?657:557)-p*(speed*std::cos(theta)+(win?590:190))+p*p*(win?570:895);
        if(py>930) continue;
        ImU32 col=win?palette[i%5]:(i%2?rgb(0xffb106):rgb(0xffefaa));
        line(px,py,px+std::sin(theta+8*p)*14,py+std::cos(theta+8*p)*15,col,win?8:5);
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
        if(!options.audio) audio.close(); else sound(Sound::Go);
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
