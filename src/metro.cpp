#include "app.h"
#include "camera.h"

namespace {
using namespace circuit;
constexpr unsigned snow=0xf8ffff, steel=0x96bedf, under=0x253e77, midnight=0x102556,
    seam=0x30528e, blue=0x0b49eb, cyanLine=0x55fbff, amber=0xffad23;

// The viaduct follows a diagonal line z = crossing + grade*x. Coordinates
// on its beams, supports, bogies and cars share that same local frame.
struct Rail {
    App& a;
    const Camera& cam;
    ImDrawList& dl;
    V uv;
    float crossing,grade,extent,mist;
    int alpha;
    V p(float x,float y,float d=0) const {
        auto q=cam.project(x,y,crossing+grade*x+d);
        return a.pos(q.x,q.y);
    }
    bool visible(float x,float w) const {
        return crossing+grade*x>2 &&
            std::abs(cam.project(x,0,crossing+grade*x).x-800)<extent+
            w*cam.focal/std::max(1.f,crossing+grade*x-.3f*w);
    }
    ImU32 color(unsigned ink) const {
        auto channel=[&](int k,float sky){return int(((ink>>k)&255)*(1-mist)+sky*mist);};
        return IM_COL32(channel(16,159),channel(8,215),channel(0,255),alpha);
    }
    void quad(V a0,V a1,V b1,V b0,unsigned lo,unsigned hi) const {
        // A whole girder or coach can straddle the near plane as we pass
        // under the bridge. Reject individual offscreen panels as well.
        if(std::max({a0.y,a1.y,b0.y,b1.y})<0 ||
           std::max({a0.x,a1.x,b0.x,b1.x})<0 ||
           std::min({a0.x,a1.x,b0.x,b1.x})>2*extent*a.scale) return;
        ImU32 bottom=color(lo),top=color(hi);
        dl.PrimReserve(6,4);
        int base=dl._VtxCurrentIdx;
        dl.PrimWriteVtx(a0,uv,bottom); dl.PrimWriteVtx(a1,uv,bottom);
        dl.PrimWriteVtx(b1,uv,top); dl.PrimWriteVtx(b0,uv,top);
        for(int i:{0,1,2,2,3,0}) dl.PrimWriteIdx(ImDrawIdx(base+i));
    }
    void panel(float l,float r,float low,float high,unsigned lo,unsigned hi,float d) const {
        quad(p(l,low,d),p(r,low,d),p(r,high,d),p(l,high,d),lo,hi);
    }
    void pier(float x) const {
        float s=x>0?-1.f:1.f;
        auto front=[&](float u,float y){return p(x+u,y,-.8f);};
        auto inner=[&](float u,float y){return p(x+u*s,y,.88f);};
        quad(front(.68f*s,0),inner(.68f,0),inner(.5f,4.5f),front(.5f*s,4.5f),seam,under);
        quad(front(-.68f,0),front(.68f,0),front(.5f,4.5f),front(-.5f,4.5f),steel,snow);
        panel(x-.16f,x+.16f,0,4.4f,under,blue,-.81f);
        quad(front(.50f*s,4.5f),inner(.50f,4.5f),inner(2.1f,5.7f),front(2.1f*s,5.7f),under,midnight);
        quad(front(-.5f,4.5f),front(.5f,4.5f),front(2.1f,5.7f),front(-2.1f,5.7f),snow,seam);
        panel(x-2.1f,x+2.1f,5.58f,5.87f,steel,under,-1.19f);
    }
    void track(float l,float r) const {
        // The deck is high enough for the robot, its rider and all three
        // question gates. No support is placed inside the crash barriers.
        auto floor=[&](float d,float f,unsigned lo,unsigned hi) {
            quad(p(l,5.78f,d),p(r,5.78f,d),p(r,5.78f,f),p(l,5.78f,f),lo,hi);
        };
        floor(1.8f,-1.8f,midnight,0x405582);
        floor(1.46f,1.3f,blue,cyanLine);
        floor(-1.30f,-1.47f,cyanLine,blue);
        quad(p(l,5.73f,1.33f),p(l+.26f,5.73f,1.33f),p(l+.26f,5.73f,-1.33f),
             p(l,5.73f,-1.33f),seam,midnight);
        panel(l,r,5.78f,6.15f,steel,snow,-1.83f);
        panel(l,r,6.15f,6.39f,blue,seam,-1.83f);
        panel(l,l+.48f,6.17f,6.35f,amber,snow,-1.84f);
        panel(l,r,6.39f,6.46f,cyanLine,snow,-1.84f);
        panel(l,r,6.46f,6.59f,under,midnight,-1.66f);
    }
    void coach(float center,float s,bool cab,bool head) const {
        if(!visible(center,10.5f)) return;
        // Cars face the same way except for the streamlined trailing cab.
        auto v=[&](float u,float h,float d=-1.47f){return p(center+s*u,h+6.56f,d);};
        auto section=[&](float l,float r,float y,float top,unsigned lo,unsigned hi) {
            quad(v(l,y),v(r,y),v(r,top),v(l,top),lo,hi);
        };
        float tip=cab?1.92f:6.23f;
        // Underfloor and recessed axles. Glass and door jambs are separate
        // from the painted hull so they stay sharp at steep angles.
        quad(v(-6.24f,.33f,1.4f),v(tip,.33f,1.4f),v(tip,.33f),v(-6.24f,.33f),
             midnight,0x536499);
        section(-5.65f,tip,.05f,.42f,under,midnight);
        section(-6.28f,tip,.33f,.63f,0x4c74bc,steel);
        section(-6.28f,tip,.63f,1.1f,steel,snow);
        section(-6.28f,tip,1.1f,2.41f,midnight,under);
        section(-6.28f,tip,2.41f,2.85f,0xcdedff,snow);
        quad(v(-6.28f,2.85f),v(tip,2.85f),v(tip,3.12f,-1.12f),
             v(-6.28f,3.12f,-1.12f),snow,0x71b4f5);
        section(-6.28f,tip,.55f,.77f,blue,0x0284ff);
        section(-6.28f,tip,.78f,.87f,cyanLine,snow);
        section(-6.24f,tip,2.32f,2.39f,cyanLine,cyanLine);
        if(crossing<98) {
            float reflection=.19f*std::sin((center-cam.x)*.34f);
            for(int i=0;i<(cab?5:8);++i) {
                float x=-5.94f+1.51f*i;
                float y=x+1.24f;
                section(x,y,1.25f,2.21f,i%4?0x0f478d:0x886441,i%4?0x55ddff:0xffefad);
                x+=reflection;
                quad(v(x+.2f,1.26f),v(x+.52f,1.26f),v(x+1.f,2.19f),
                     v(x+.69f,2.19f),i%4?0x256290:0xc9905d,i%4?0xb3ffff:0xfff9d6);
            }
            for(float x:{-5.38f,5.23f}) {
                if(x>tip) continue;
                section(x-.77f,x+.77f,.45f,2.56f,0x1578ef,blue);
                section(x-.55f,x+.55f,1.24f,2.19f,midnight,0x68caff);
                section(x-.04f,x+.04f,.45f,2.54f,midnight,0x9bc6fb);
                section(x-.45f,x+.45f,2.58f,2.72f,amber,0xffe841);
                section(x-.57f,x+.57f,.52f,.61f,steel,snow);
            }
        } else {
            for(int i=0;i<(cab?5:8);i++) {
                float x=-5.94f+1.51f*i;
                section(x,x+1.24f,1.22f,2.22f,seam,cyanLine);
            }
        }
        if(!cab) return;
        // Curved, tapered, glazed cab. Each station of the nose has its
        // own breadth and a distinct windscreen and roof line.
        struct Slice { float u,d,belt,glass,roof; };
        constexpr Slice stations[]={
            {1.92f,-1.47f,1.10f,2.41f,2.85f},{2.67f,-1.44f,1.16f,2.40f,2.82f},
            {3.4f,-1.34f,1.21f,2.24f,2.6f},{4.66f,-1.f,1.29f,1.57f,1.89f},
            {5.64f,-.66f,1.19f,1.2f,1.38f},{6.19f,-.27f,1.01f,1.01f,1.06f},
            {6.32f,0,.87f,.87f,.91f}
        };
        for(size_t i=1;i<std::size(stations);i++) {
            Slice l=stations[i-1],r=stations[i];
            auto band=[&](float lo,float hi,float l2,float h2,unsigned c1,unsigned c2) {
                quad(v(l.u,lo,l.d),v(r.u,l2,r.d),v(r.u,h2,r.d),v(l.u,hi,l.d),c1,c2);
            };
            quad(v(l.u,.33f,-l.d),v(r.u,.33f,-r.d),v(r.u,.33f,r.d),v(l.u,.33f,l.d),
                 midnight,0x536499);
            band(.33f,l.belt,.33f,r.belt,steel,snow);
            band(.55f,.79f,.55f,.79f,blue,0x199eff);
            band(l.belt,l.glass,r.belt,r.glass,midnight,0x0877c8);
            band(l.glass,l.roof,r.glass,r.roof,snow,0xcdedff);
            quad(v(l.u,l.roof,l.d),v(r.u,r.roof,r.d),v(r.u,r.roof-r.d*.19f,r.d*.67f),
                 v(l.u,l.roof-l.d*.19f,l.d*.67f),snow,steel);
        }
        quad(v(2.39f,1.42f),v(3.63f,1.46f,-1.31f),v(2.88f,2.21f,-1.39f),
             v(2.37f,2.22f),0x12458c,cyanLine);
        quad(v(4.5f,.88f,-1.1f),v(5.82f,.84f,-.56f),v(5.58f,1.04f,-.68f),v(4.41f,1.17f,-1.2f),
             head?cyanLine:0xff3231,head?snow:0xffc785);
    }
    void run(int id) const {
        // Visible world-space extent of this crossing. The train's clock
        // is independent of the kart, even when waiting at the starting line.
        float range=9*std::ceil(std::min(190.f,2.4f*crossing+20)/9);
        for(float x=9.5f;x<range;x+=22.5f) {
            for(float s:{-1.f,1.f}) if(visible(s*x,4)) pier(s*x);
        }
        for(float x=-range;x<range;x+=9) if(visible(x+4.5f,7))
            track(x,x+9);
        float direction=grade>0?-1.f:1.f;
        constexpr float spacing=12.83f,period=165;
        float nose=std::fmod(18.6f*a.game.time+id*49.f+147.f,period)-period;
        for(float start=nose-period;start<range+6*spacing;start+=period) {
            if(start< -range) continue;
            for(int i=5;i>=0;--i) {
                float x=direction*(start-i*spacing);
                if(i && visible(x,9)) {
                    float joint=x+direction*spacing*.5f;
                    panel(joint-.54f,joint+.54f,6.69f,9.52f,midnight,0x5792bc,-1.20f);
                    panel(joint-.07f,joint+.07f,6.76f,9.43f,midnight,under,-1.22f);
                }
                coach(x,i==5?-direction:direction,i==5||i==0,i==0);
            }
        }
    }
};
}

void drawMetro(App& a,const circuit::Camera& cam) {
    auto dl=a.dl;
    auto flags=dl->Flags;
    dl->Flags&=~ImDrawListFlags_AntiAliasedFill;
    constexpr float interval=91.f;
    int closest=int(std::floor((a.game.distance-52)/interval))+1;
    for(int i=closest+1;i>=closest;i--) {
        float z=float(52.0+i*double(interval)-a.game.distance);
        if(z<5 || z>128) continue;
        float haze=ease((z-55)/73);
        Rail{a,cam,*dl,ImGui::GetFontTexUvWhitePixel(),z,i%2?-.31f:.31f,800+a.ox/a.scale,
             .04f+.82f*haze,int(255*ease((128-z)/15))}.run(i);
    }
    dl->Flags=flags;
}
