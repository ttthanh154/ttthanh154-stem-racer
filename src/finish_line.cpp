#include "app.h"
#include "camera.h"

namespace {
// All longitudinal offsets are relative to the finish line. Keep the back
// beams in the scene as the front fascia passes above the camera.
struct Gantry {
    App& a;
    const circuit::Camera& cam;
    float z,t;
    ImDrawList* dl;
    V p(float x,float y,float depth=0) const {
        auto q=cam.project(x,y,z+depth);
        return a.pos(q.x,q.y);
    }
    void face(float x,float y,float r,float top,ImU32 c,float d=0) {
        dl->AddQuadFilled(p(x,y,d),p(r,y,d),p(r,top,d),p(x,top,d),c);
    }
    void deck(float x,float r,float back,float front,float y,ImU32 c) {
        if(y==0) {
            // Clip asphalt at the near plane before the camera crosses it.
            back=std::max(back,1.4f-z);
            front=std::max(front,1.4f-z);
            if(back==front) return;
        }
        dl->AddQuadFilled(p(x,y,back),p(r,y,back),p(r,y,front),p(x,y,front),c);
    }
    void panel(const char* art,float x,float r,float y,float top,float d) {
        auto material=ImTextureID(uintptr_t(a.tex(art)));
        // Short strips preserve perspective during the lateral part of
        // the approach, including on SDL's affine software renderer.
        int count=r-x>5?10:4,rows=r-x>5?4:1;
        for(int j=0;j<rows;j++) for(int i=0;i<count;i++) {
            float u=float(i)/count,v=float(i+1)/count;
            float l=x+u*(r-x),h=x+v*(r-x);
            float m=float(j)/rows,n=float(j+1)/rows;
            float high=top-m*(top-y),low=top-n*(top-y);
            auto bl=p(l,low,d),br=p(h,low,d);
            if(bl.y<0 && br.y<0) continue;
            dl->AddImageQuad(material,p(l,high,d),p(h,high,d),br,bl,
                             {u,m},{v,m},{v,n},{u,n});
        }
    }
    void flare(float x,float y,float d,float radius,ImU32 c) {
        auto q=cam.project(x,y,z+d);
        float r=q.scale*radius;
        a.pic("aura",q.x-r,q.y-r,2*r,2*r,c);
    }
    void paint() {
        // White and black asphalt paint, with a small overlap under the
        // gold edge. The approaching grid stays attached to the road.
        deck(-6.45f,6.45f,2.32f,-1.8f,0,rgb(0x001537,78));
        deck(-6.35f,6.35f,1.50f,-1.50f,0,rgb(0x081332,238));
        constexpr float unit=.63f;
        for(int j=0;j<4;j++) {
            float f=(2-j)*unit;
            for(int i=j%2;i<20;i+=2) {
                float u=(i-10)*unit;
                deck(u,u+unit,f,f-unit,0,rgb(0xf7fcff,239));
            }
        }
        for(float s:{-1.f,1.f}) {
            deck(-6.35f,6.35f,s*1.52f,s*1.38f,0,rgb(0xffbb01));
            deck(-6.35f,6.35f,s*1.54f,s*1.50f,0,rgb(0xfff5ac));
            deck(-6.3f,6.3f,s*1.31f,s*1.27f,0,rgb(0xfafcff));
        }
    }
    void pennant(float side) {
        auto pos=[&](float u,float v) {
            float a=u*6-8*t+side;
            float curl=std::sin(a+v*.95f);
            float height=8.42f-1.51f*v+u*(.14f*curl-.18f);
            return p(side*(6.85f+2.24f*u),height,.41f+u*(.7f+.38f*curl));
        };
        face(6.81f*side,5.8f,6.89f*side,8.57f,rgb(0x182557),.41f);
        face(6.8f*side,6.1f,6.84f*side,8.58f,rgb(0xffdf4c),.39f);
        for(int i=0;i<6;i++) {
            float u=i/6.f,b=(i+1)/6.f;
            float sunlight=.5f+.5f*std::cos(6*u-8*t+side);
            for(int j=0;j<4;j++) {
                float v=j*.25f,m=v+.25f;
                int l=184+int(71*sunlight);
                auto ink=(i+j)%2?IM_COL32(l,l,255,255):rgb(0x071536);
                dl->AddQuadFilled(pos(u,v),pos(b,v),pos(b,m),pos(u,m),ink);
            }
        }
    }
    void support(float s) {
        auto front=[&](float x,float y,float r,float h,ImU32 c,float d=0.f){
            face(x*s,y,r*s,h,c,d);
        };
        // The inboard side of each column exposes the rear strut and
        // diagonals. The front has a beveled foot and inset light channel.
        front(5.95f,0,7.18f,4.86f,rgb(0x10234e),1.5f);
        float x=5.99f*s;
        front(5.98f,.16f,6.12f,4.38f,rgb(0x78faff),1.49f);
        for(int j=0;j<4;j++) {
            float h=.22f+j*.94f;
            float near=j%2?.15f:1.45f,far=1.6f-near;
            dl->AddQuadFilled(p(x,h,near),p(x,h+.22f,near),p(x,h+1.18f,far),
                              p(x,h+.96f,far),rgb(0x0b266b));
            dl->AddQuadFilled(p(x,h+.17f,near),p(x,h+.22f,near),p(x,h+1.18f,far),
                              p(x,h+1.13f,far),rgb(0x769aff));
        }
        front(5.90f,0,7.23f,5.87f,rgb(0x02133c));
        front(5.99f,.17f,7.14f,5.79f,rgb(0x184dd1));
        front(6.12f,.18f,6.98f,5.64f,rgb(0x0d2663));
        front(5.94f,.39f,6.04f,4.33f,rgb(0x39efff));
        front(6.99f,.36f,7.06f,4.55f,rgb(0x87bfff));
        front(6.28f,.83f,6.85f,3.86f,rgb(0x031a41));
        for(int i=0;i<6;i++) {
            float h=1.1f+i*.42f;
            float wave=.5f+.5f*std::sin(11*t-.65f*i);
            auto c=IM_COL32(255,157+int(wave*92),12+int(wave*95),255);
            dl->AddQuadFilled(p(6.34f*s,h),p(6.79f*s,h+.15f),p(6.79f*s,h+.4f),
                              p(6.34f*s,h+.25f),c);
        }
        front(5.80f,.03f,7.32f,.76f,rgb(0x0b1b38));
        front(5.84f,.09f,7.28f,.54f,rgb(0x1951b5));
        front(5.83f,.49f,7.27f,.64f,rgb(0x3ae9ff));
        front(5.83f,.56f,7.28f,.6f,white);
        dl->AddQuadFilled(p(5.14f*s,4.07f),p(6.21f*s,4.07f),p(6.19f*s,3.02f),
                          p(5.97f*s,3.07f),rgb(0x0c2e74));
        dl->AddQuadFilled(p(5.22f*s,4.07f),p(5.43f*s,4.07f),p(6.04f*s,3.32f),
                          p(6.04f*s,3.08f),rgb(0x64faff));
        flare(6.34f*s,.25f,.1f,1.58f,rgb(0x12ebff,187));
    }
    void marquee() {
        // Recessed soffit. Lamps remain visible as the camera passes under.
        deck(-6.18f,6.18f,1.61f,0,3.94f,rgb(0x051537));
        for(float d:{.16f,1.29f}) {
            deck(-6,6,d+.14f,d,3.925f,rgb(0x0a92ff));
            deck(-6,6,d+.10f,d+.04f,3.92f,rgb(0xb9ffff));
        }
        for(int i=-7;i<=7;i++)
            deck(i*.72f-.09f,i*.72f+.09f,1.25f,.34f,3.93f,rgb(0x2863aa));
        face(-7.23f,3.93f,7.23f,6.12f,rgb(0x041435));
        face(-7.14f,4,7.14f,6.08f,rgb(0x194097));
        face(-7.07f,4.03f,7.07f,6.02f,rgb(0x09132a));
        face(-7.17f,3.96f,7.17f,4.06f,rgb(0xffb800));
        face(-7.12f,4.04f,7.12f,4.08f,rgb(0xfffcbd));
        face(-7.15f,6,7.15f,6.08f,rgb(0xffcf2e));
        for(float s:{-1.f,1.f}) {
            for(int j=0;j<4;j++) {
                for(int i=j%2;i<8;i+=2) {
                    float x=3.1f+i*.48f, y=4.10f+j*.47f;
                    face(s*x,y,s*(x+.48f),y+.47f,j<2?rgb(0xd6e7ff):white);
                }
            }
            face(3.42f*s,6.07f,6.62f*s,6.66f,rgb(0x001947),.18f);
            face(3.48f*s,6.55f,6.56f*s,6.62f,rgb(0x7ebcff),.17f);
            for(int i=0;i<5;i++) {
                float x=3.78f+.62f*i;
                face((x-.22f)*s,6.14f,(x+.22f)*s,6.51f,rgb(0x2776de),.16f);
                face((x-.16f)*s,6.18f,(x+.16f)*s,6.48f,white,.15f);
                float phase=.5f+.5f*std::cos(8*t-.9f*i);
                flare(x*s,6.33f,.13f,.67f+.36f*phase,rgb(0x77e9ff,123+int(132*phase)));
            }
        }
        face(-2.42f,6.21f,2.42f,7.75f,rgb(0x082058),-.04f);
        face(-2.34f,6.3f,2.34f,7.68f,rgb(0x72eaff),-.06f);
        face(-2.29f,6.36f,2.29f,7.63f,white,-.07f);
        panel("brand",-1.84f,1.84f,6.74f,7.51f,-.08f);
        deck(-3.1f,3.1f,.68f,-.08f,3.7f,rgb(0x041740));
        deck(-3.1f,3.1f,.31f,.25f,3.69f,rgb(0xd98713));
        panel("finish",-4,4,3.64f,6.64f,-.12f);
        for(float s:{-1.f,1.f}) {
            float k=std::cos(11*t+s*1.3f);
            flare(3.10f*s,s<0?6.45f:3.9f,-.13f,.55f+.19f*k,rgb(0xffeb79,165+int(90*k)));
        }
    }
};
}

void drawFinishLine(App& a,const circuit::Camera& cam,float z,float t) {
    if(z<1.4f) return;
    Gantry arch{a,cam,z,t,a.dl};
    auto flags=a.dl->Flags;
    a.dl->Flags&=~ImDrawListFlags_AntiAliasedFill;
    if(cam.project(0,0,z+2.32f).y<915+a.oy/a.scale) arch.paint();
    for(float s:{-1.f,1.f}) {
        auto q=cam.project(s*5.1f,0,z+1.5f);
        if((q.x-800)*s>800+a.ox/a.scale) continue;
        if(z>5) arch.pennant(s);
        arch.support(s);
    }
    if(cam.project(0,3.7f,z+1.61f).y>=-a.oy/a.scale) arch.marquee();
    a.dl->Flags=flags;
}
