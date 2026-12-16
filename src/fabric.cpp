#include "app.h"
#include "fabric.h"
void App::flags() {
    // The same gust travels past consecutive flagpoles. The upper support
    // and luff remain pinned. The lower fly corner has the most freedom.
    float t=game.time;
    int cols=options.eco?5:9, rows=options.eco?10:18;
    auto flag=[&](float x,float y,float height,float phase) {
        float w=height*.42f;
        float gust=phase+5.8f*t+std::sin(2.6f*t);
        float power=.74f+.26f*std::sin(t*2.2f+phase);
        float pole=w*.091f;
        line(x,y-6,x,446,rgb(0x273763),pole);
        line(x-1,y-6,x-1,443,rgb(0xc6dcf9),pole*.5f);
        line(x,y,x+w+6,y,rgb(0x2149a6),pole);
        line(x,y-1,x+w+6,y-1,rgb(0xb8d1ff),pole*.45f);
        circle(x,y,pole*.92f,rgb(0x3156af));
        circle(x-1,y-1,pole*.5f,cyan);
        float px=scale*w;
        fabric(dl,tex(px<52?"banner64":px<92?"banner104":px<145?"banner168":"banner256"),cols,rows,[&](float u,float v) {
            float free=u*std::sqrt(v);
            float wave=gust-6.7f*u-6.3f*v;
            float ripple=gust*1.45f-10.7f*u+5.4f*v;
            float z=free*(std::sin(wave)+.38f*std::sin(ripple))*power;
            float lift=free*(.038f*std::sin(gust-4*u-5.2f*v)-.035f)*power;
            float billow=free*std::sin(3.6f*v+gust*.60f)*.115f;
            float shade=.914f+free*(.194f*std::cos(wave)+.12f*std::cos(ripple))+.068f*std::cos(12*u+gust);
            return ClothPoint{pos(x+pole*.5f+w*(u+.074f*z+billow),y+2+height*(v+lift+.017f*z)),shade};
        });
    };
    flag(1336,319,113,2.5f);
    flag(1402,283,150,1.32f);
    flag(1493,244,194,0);
}
