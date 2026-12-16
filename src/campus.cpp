#include "app.h"
#include "camera.h"
#include <initializer_list>

namespace {
using namespace circuit;
constexpr float pi=3.14159265f;
constexpr unsigned ceramic=0xf9fcff, shade=0x5585c6, silver=0xb2d2f1,
    window=0x1051b8, blue=0x1163ef, indigo=0x152e7e, glass=0x47ccff,
    light=0x5dfbff, amber=0xff9d20;

struct P {
    float x,y,z;
    P operator+(P v)const { return {x+v.x,y+v.y,z+v.z}; }
    P operator*(float k)const { return {x*k,y*k,z*k}; }
};
float dot(P a,P b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
P normal(P p) { return p*(1/std::sqrt(dot(p,p))); }
constexpr P up{0,1,0};

// Each profile describes a connected surface of revolution. The rows of
// windows, trim, flared skirts and highlights share projected vertices.
struct Ring { float h,r; unsigned tint; };
struct Campus {
    App& a;
    const Camera& cam;
    P center;
    float fog,azimuth;
    int slices,opacity;
    V uv;

    V project(P p) const {
        auto q=cam.project(p.x,p.y,p.z);
        return a.pos(q.x,q.y);
    }

    ImU32 lit(unsigned c, P n) const {
        float key=sat(-.74f*n.x-.61f*n.z+.24f*n.y+.25f);
        float s=sat(1-std::abs(n.x+.52f)*3.5f);
        float rim=sat((n.x-.40f)*1.65f);
        float intensity=c==light?1.f:.62f+.45f*key;
        float glint=s*s*56+rim*79;
        auto channel=[&](int shift,float sky,float indirect) {
            float base=((c>>shift)&255)*intensity+indirect*(1-key)+glint;
            return int(std::min(base,255.f)*(1-fog)+sky*fog);
        };
        return IM_COL32(channel(16,162,0),channel(8,217,8),channel(0,255,37),opacity);
    }

    void strip(std::initializer_list<Ring> profile, P origin, P front,P side,P axis,
               int steps,float halfAngle) {
        ImDrawList& dl=*a.dl;
        int count=int(profile.size());
        dl.PrimReserve(6*steps*(count-1),(steps+1)*count);
        for(int i=0;i<=steps;i++) {
            float phi=(2.f*i/steps-1)*halfAngle;
            P dir=front*std::cos(phi)+side*std::sin(phi);
            int first=dl._VtxCurrentIdx;
            for(auto r:profile) {
                P p=origin+axis*r.h+dir*r.r;
                dl.PrimWriteVtx(project(p),uv,lit(r.tint,dir));
            }
            if(!i) continue;
            for(int j=first;j<first+count-1;j++)
                for(int index:{j-count,j,j+1,j+1,j+1-count,j-count})
                    dl.PrimWriteIdx(ImDrawIdx(index));
        }
    }
    void shell(std::initializer_list<Ring> profile,bool rear=false) {
        float sn=std::sin(azimuth),cs=std::cos(azimuth);
        P front{sn,0,-cs}, side{cs,0,sn};
        strip(profile,center,rear?front*(-1):front,side,up,slices,pi*.5f);
    }

    // Fixed bearings keep the structural ribs and glazing seams stationary
    // on their drum while the camera drives past them.
    void ribs(float y,float end,float r,float top,float width,int count,unsigned tint) {
        for(int i=0;i<count;i++) {
            float phi=(2*pi/count)*i;
            float sn=std::sin(phi),cs=std::cos(phi);
            P radial{sn,0,-cs},side{cs*width,0,sn*width};
            if(dot(radial,{cam.x-center.x,0,-center.z})<r) continue;
            P l=center+radial*r+up*y,h=center+radial*top+up*end;
            a.dl->AddQuadFilled(project(l+side*(-1)),project(l+side),
                project(h+side),project(h+side*(-1)),lit(tint,radial));
        }
    }

    void observatory() {
        shell({{0,5.3f,shade},{1.74f,5.3f,window},{2.16f,5.3f,light},
            {2.25f,5.3f,silver},{4,5.3f,ceramic},{5,5.3f,shade},
            {5.08f,5.45f,indigo},{6.65f,5.45f,glass},{6.81f,5.45f,window},
            {6.94f,5.45f,light},{7,5.9f,shade},{7.43f,5.9f,ceramic},
            {7.52f,5.75f,ceramic},{7.6f,4.75f,indigo},{7.9f,4.72f,blue},
            {8,4.70f,light},{8.12f,4.68f,window},{9.68f,4.42f,blue},
            {10.92f,3.77f,window},{11.83f,2.8f,glass},{12.47f,1.6f,glass},
            {12.72f,.01f,ceramic}});
        ribs(5.1f,6.9f,5.47f,5.47f,.075f,16,silver);
        for(int i=0;i<5;i++){
            float t=i*pi/10,u=t+pi/10;
            ribs(8+4.8f*std::sin(t),8+4.8f*std::sin(u),4.72f*std::cos(t),
                4.72f*std::cos(u),.054f,8,silver);
        }
        // Scope fixed to the dome. Its aperture points up and over the road.
        P axis{center.x>0?-.8f:.8f,.48f,-.36f};
        P sight{cam.x-center.x,cam.height-8,-center.z};
        P p=normal(sight+axis*(-dot(axis,sight)));
        P q{axis.y*p.z-axis.z*p.y,axis.z*p.x-axis.x*p.z,axis.x*p.y-axis.y*p.x};
        // The barrel ends before the lens. Draw the lens last to keep
        // the far rim from bleeding through it on a glancing view.
        strip({{3.86f,1.39f,indigo},{4.74f,1.39f,shade},{4.88f,1.17f,silver},
               {5,1.1f,blue},{5.27f,1.1f,light},{5.35f,1.08f,shade},
               {7.1f,.86f,ceramic},{7.2f,.96f,amber},{7.36f,.96f,amber},
               {7.45f,.96f,blue},{7.81f,.96f,window}},
               center+up*8,p,q,axis,slices/2,pi*.5f);
        strip({{7.81f,.96f,window},{7.92f,.76f,light},{7.86f,.66f,indigo},
               {7.86f,.43f,window},{7.85f,0,light}},
               center+up*8,p,q,axis,slices,pi);
    }

    void tower() {
        std::initializer_list<Ring> halo={{10.85f,6.79f,shade},{11.02f,7.05f,silver},
            {11.18f,7.01f,light},{11.28f,7,blue},{11.44f,6.94f,ceramic},
            {11.52f,6.75f,ceramic}};
        shell(halo,true);
        shell({{0,3.2f,shade},{2.67f,2.48f,silver},{2.8f,2.52f,blue},
            {2.94f,2.44f,light},{3.1f,2,ceramic},{8.02f,1.24f,silver},
            {8.6f,1.86f,shade},{9,3.05f,indigo},{9.44f,3.71f,silver},
            {9.64f,3.73f,ceramic},{9.78f,3.73f,ceramic},{9.85f,3.42f,window},
            {10,3.37f,light},{10.16f,3.34f,window},{11.62f,3.04f,glass},
            {11.79f,3.07f,indigo},{11.89f,3.48f,silver},{12.22f,3.37f,ceramic},
            {12.32f,2.42f,glass},{12.89f,2.06f,blue},{13.47f,1.18f,glass},
            {13.49f,1.21f,ceramic},{14.21f,.81f,ceramic},{16.59f,.12f,silver},
            {17.42f,.081f,ceramic},{17.58f,0,amber}});
        ribs(2.94f,8.8f,2.12f,1.34f,.119f,8,blue);
        ribs(10,11.72f,3.38f,3.12f,.08f,14,silver);
        shell(halo);
    }

    void launchPad() {
        shell({{0,5.5f,shade},{2.25f,5.5f,blue},{2.38f,5.5f,light},
            {2.5f,5.5f,silver},{2.8f,4.42f,ceramic},{3.04f,4.2f,glass},
            {3.1f,4.2f,shade},{3.4f,3.27f,ceramic}});
        P direction{.96f,0,center.x>0?-.28f:.28f};
        P front{direction.z,0,-direction.x};
        for(float sign:{-1.f,1.f}) {
            auto p=[&](float h,float r){return project(center+up*h+direction*(r*sign));};
            a.dl->AddQuadFilled(p(3.42f,3.26f),p(3.62f,2.38f),
                p(7.71f,1.16f),p(5.6f,2.72f),lit(blue,direction*sign));
            a.dl->AddQuadFilled(p(3.38f,3.37f),p(3.66f,3.04f),
                p(5.52f,2.58f),p(5.66f,2.73f),lit(light,direction*sign));
            a.dl->AddQuadFilled(p(4.46f,2.41f),p(4.7f,1.12f),
                p(7.71f,1.16f),p(5.6f,2.72f),lit(blue,direction*sign));
        }
        shell({{3.4f,1.79f,indigo},{3.69f,1.71f,shade},{3.84f,1.21f,amber},
            {4.48f,1.13f,indigo},{4.55f,1.51f,window},{4.8f,1.62f,blue},
            {4.89f,1.66f,light},{5.05f,1.72f,blue},{5.1f,1.75f,silver},
            {6,1.88f,ceramic},{6.06f,1.89f,silver},{6.23f,1.9f,ceramic},
            {7,1.99f,ceramic},{10.95f,1.99f,ceramic},{11.12f,1.97f,shade},
            {11.23f,1.97f,window},{11.85f,1.89f,glass},{12,1.85f,indigo},
            {12.06f,1.84f,ceramic},{12.56f,1.74f,ceramic},{12.63f,1.7f,amber},
            {12.92f,1.64f,amber},{13.02f,1.61f,blue},{14.3f,1.1f,window},
            {15.62f,.43f,blue},{16.21f,.01f,glass}});
        ribs(11.21f,11.99f,2,1.88f,.068f,9,silver);
        strip({{1.87f,.84f,shade},{2.17f,.76f,ceramic},{2.17f,.65f,indigo},
            {2.21f,.54f,blue},{2.25f,.41f,window},{2.32f,0,glass}},
            center+up*8.96f,up,direction,front,slices,pi);
    }
};
}

void drawCampus(App& a,const circuit::Camera& cam) {
    ImDrawListFlags flags=a.dl->Flags;
    a.dl->Flags&=~ImDrawListFlags_AntiAliasedFill;
    V whiteUV=ImGui::GetFontTexUvWhitePixel();
    const float extent=800+a.ox/a.scale;
    for(int side:{-1,1}) {
        double travel=a.game.distance-(side<0?39:44);
        int first=int(std::floor(travel/38.0))+1;
        for(int n=first+4;n>=first;--n) {
            float z=float(n*38.0-travel);
            if(z>166 || z<5) continue;
            int kind=(n+(side>0))%3;
            float x=side*(24.f+((n+6)*11)%7);
            auto mid=cam.project(x,0,z);
            if(std::abs(mid.x-800)>extent+mid.scale*13) continue;
            int slices=z<52?16:z<87?12:z<121?9:7;
            Campus b{a,cam,{x,0,z},.07f+.72f*ease((z-32)/142),
                std::atan2(cam.x-x,z),slices,int(255*ease((166-z)/23)),whiteUV};
            if(kind==0) b.observatory();
            else if(kind==1) b.tower();
            else b.launchPad();
        }
    }
    a.dl->Flags=flags;
}
