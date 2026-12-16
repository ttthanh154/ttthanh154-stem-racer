#include "app.h"
#include "camera.h"
#include "fabric.h"
using namespace circuit;
void drawAirTraffic(App&,const Camera&);

void App::flags() {
    Camera cam(game);
    float ext=ox/scale;
    auto sprig=[&](const char* image,float x,float z,float y,float w,float h,ImU32 tint) {
        if(z<1.8f) return;
        auto base=cam.project(x,y,z);
        float half=w*base.scale*.5f;
        if(base.x+half < -ext || base.x-half > 1600+ext) return;
        pic(image,base.x-half,base.y-h*base.scale,half*2,h*base.scale,tint);
    };
    auto row=[&](float spacing,float reach,auto place) {
        int first=int(game.distance/spacing);
        for(int i=first+int(reach/spacing);i>=first;--i)
            for(int side:{-1,1}) place(side,i,float(i*double(spacing)-game.distance));
    };
    // Each planted cluster has its own depth and world-space identity.
    row(7,115,[&](int s,int i,float z) {
        float h=3.2f+.83f*((i+1)%3);
        sprig("tree",s*(15.9f+(i%5)),z+2.f,-.72f,h*1.1f,h,rgb(0x98e9cb));
    });
    row(9,112,[&](int s,int i,float z) {
        int seed=(i*37+s*11+13)%23;
        bool tall=seed%3==0;
        float h=(tall?7.3f:5.1f)+seed*.067f;
        sprig(tall?"tree2":"tree",s*(11.8f+seed*.115f),z+(s<0?2.f:5.f),-.1f,
              h*(tall?.696f:.842f),h,seed%2?white:rgb(0xc8fff1));
    });
    row(3,84,[&](int s,int i,float z) {
        int k=(i*3+3+s*2)%7;
        sprig("hedge",s*(9.37f+.19f*k),z,-.1f,5.35f,1.5f+.141f*k,k%2?white:rgb(0xcdfff2));
    });

    // The aircraft fly down the corridor between the trees and flags.
    drawAirTraffic(*this,cam);
    // The same gust travels down the track. The top and luff are pinned,
    // leaving the fly free to lift and billow in world space.
    row(8.5f,92,[&](int s,int i,float z) {
        z+=s>0?2.7f:6.4f;
        if(z<1.7f) return;
        float x=s*7.62f;
        auto pole=cam.project(x,3.22f,z);
        float w=.99f,h=2.46f;
        float px=w*pole.scale;
        if(pole.x+px*1.45f < -ext || pole.x-px*1.45f>1600+ext) return;
        auto foot=cam.project(x,.32f,z), cap=cam.project(x+s*(w+.07f),3.22f,z+.21f);
        float d=.071f*px;
        line(pole.x,pole.y-d,pole.x,foot.y,rgb(0x1a316c),d);
        line(pole.x-d*.18f,pole.y-d*.7f,pole.x-d*.18f,foot.y,rgb(0xd7eeff),d*.43f);
        line(pole.x,pole.y,cap.x,cap.y,rgb(0x2149a6),d);
        line(pole.x,pole.y-d*.25f,cap.x,cap.y-d*.25f,rgb(0xb8d1ff),d*.4f);
        if(px>27) {
            circle(pole.x,pole.y,d*.89f,rgb(0x3156af));
            circle(pole.x-1,pole.y-1,d*.5f,cyan);
        }
        float t=game.time;
        float phase=(i%41)*1.83f+s;
        float gust=phase+5.8f*t+std::sin(2.6f*t);
        float power=.74f+.26f*std::sin(t*2.2f+phase);
        int n=px<32?2:px<60?4:8;
        px*=scale;
        fabric(dl,tex(px<52?"banner64":px<92?"banner104":px<145?"banner168":"banner256"),n,2*n,[&](float u,float v) {
            float along=s>0?u:1-u;
            float free=along*std::sqrt(v);
            float wave=gust-6.7f*along-6.3f*v;
            float ripple=gust*1.45f-10.7f*along+5.4f*v;
            float depth=free*(std::sin(wave)+.38f*std::sin(ripple))*power;
            float lift=free*(.038f*std::sin(gust-4*along-5.2f*v)-.035f)*power;
            float billow=free*std::sin(3.6f*v+gust*.60f)*.092f;
            float shade=.914f+free*(.194f*std::cos(wave)+.12f*std::cos(ripple))+.068f*std::cos(12*along+gust);
            auto q=cam.project(x+s*w*(.031f+along+billow),3.195f-h*(v+lift+.016f*depth),z+.195f*along+.18f*depth);
            return ClothPoint{pos(q.x,q.y),shade};
        });
    });
}
