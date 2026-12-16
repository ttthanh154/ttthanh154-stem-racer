#include "app.h"

namespace {
struct Point {float x,y,z;};
constexpr float distance=525.f;
}

// Local space is in units of 1/300 of the kart's width. Y is up, Z points
// back towards the camera. Project the wing and the paint with the same lens.
void App::wing(float cx,float cy,float width,float roll,float yaw,float boost) {
    float sn=std::sin(yaw),cs=std::cos(yaw);
    float pitch=.315f+.045f*boost;
    float ct=std::cos(pitch),st=std::sin(pitch);
    float cr=std::cos(roll),sr=std::sin(roll);
    auto project=[&](float x,float y,float z) {
        float side=cs*x-sn*z,depth=sn*x+cs*z;
        float altitude=ct*y-st*depth;
        float k=(width/300.f)*distance/(distance-ct*depth-st*y);
        return pos(cx+k*(cr*side+sr*altitude),cy+k*(sr*side-cr*altitude));
    };
    auto face=[&](Point a,Point b,Point c,Point d,ImU32 color){
        auto p=[&](Point v){return project(v.x,v.y,v.z);};
        dl->AddQuadFilled(p(a),p(b),p(c),p(d),color);
    };
    float unit=scale*width/300;
    auto edge=[&](Point a,Point b,ImU32 color,float thickness) {
        dl->AddLine(project(a.x,a.y,a.z),project(b.x,b.y,b.z),color,unit*thickness);
    };
    // Two struts secured to the chassis, swept end plates and a rounded
    // leading edge. Draw the far surfaces first, then highlights and badges.
    for(float s:{-1.f,1.f}) {
        face({44*s,-16,-25},{62*s,-15,-25},{77*s,-25,2},{60*s,-23,2},rgb(0x0b1952));
        edge({60*s,-15,-24},{74*s,-23,2},rgb(0x66b5ff),2);
    }
    face({-126,14,-43},{126,14,-43},{120,13,-6},{-120,13,-6},rgb(0x2c7bf5));
    face({-122,13,-31},{122,13,-31},{120,13,-8},{-120,13,-8},rgb(0x0855ef));
    edge({-126,14,-43},{126,14,-43},rgb(0x9fdfff),1.65f);
    face({-120,13,-6},{120,13,-6},{119,-10,10},{-119,-10,10},rgb(0x0730ba));
    face({-120,13,-6},{120,13,-6},{120,6,-1},{-120,6,-1},rgb(0x1557f7));
    face({-119,-10,10},{119,-10,10},{117,-14,8},{-117,-14,8},rgb(0x061957));
    edge({-120,13,-6},{120,13,-6},rgb(0x86d9ff),1.6f);
    edge({-118,-10,10},{118,-10,10},rgb(0x1cd7ff),1.5f);
    for(float s:{-1.f,1.f}) {
        for(int j=0;j<2;++j) {
            float l=78+j*11, r=l+(j?3:7);
            face({l*s,13,-38},{r*s,13,-38},{(r+4)*s,13,-6},{(l+4)*s,13,-6},rgb(0xc4ebff));
            face({(l+4)*s,13,-6},{(r+4)*s,13,-6},{(r-6)*s,-10,10},{(l-6)*s,-10,10},white);
        }
        face({s*123,17,-42},{s*123,18,10},{s*123,-17,13},{s*123,-10,-35},rgb(0x082475));
        face({s*123,17,-42},{s*113,16,-42},{s*111,16,10},{s*123,18,10},rgb(0x55bdff));
        face({s*123,18,10},{s*111,16,10},{s*111,-14,13},{s*123,-17,13},rgb(0x153aab));
        edge({s*112,16,10},{s*112,-14,13},rgb(0x58e8ff),2.4f);
        edge({s*123,18,10},{s*123,-17,13},rgb(0x060e68),2);
        edge({s*113,16,-42},{s*111,16,10},white,1.5f);
        edge({s*118,11,11},{s*118,-8,12},rgb(0x058dff),3.4f);
    }

    // The slightly curved sponsor panel wraps around the spar. Subdividing
    // the UVs keeps the wordmark in perspective even on software renderers.
    auto panel=[&](float u,float v) {
        float x=2*u-1;
        return project((79+11*v)*x,17-32*v,-3+27*v-4*x*x);
    };
    // Dark extrusion under the lower rim and a sunlit chamfer.
    for(int i=0;i<10;i++) {
        auto p=panel(i*.1f,1),q=panel((i+1)*.1f,1);
        dl->AddQuadFilled(p,q,{q.x,q.y+3*unit},{p.x,p.y+3*unit},rgb(0x061f56));
    }
    float pixels=unit*171*std::cos(yaw);
    int density=640;
    for(int w:{96,128,160,192,224,288,352,480,640}) {
        if(w>=pixels*1.18f) {density=w;break;}
    }
    auto plateId=ImTextureID(uintptr_t(tex("plate"+std::to_string(density))));
    for(int i=0;i<10;i++) {
        float u=i*.1f, next=(i+1)*.1f;
        dl->AddImageQuad(plateId,panel(u,0),panel(next,0),panel(next,1),panel(u,1),
            {u,0},{next,0},{next,1},{u,1},rgb(0xffffff));
    }
}
