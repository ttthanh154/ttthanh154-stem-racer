#include "app.h"
#include "camera.h"

namespace {
using namespace circuit;
constexpr float pi=3.14159265f;
struct Point {
    float x,y,z;
    Point operator+(Point p) const {return {x+p.x,y+p.y,z+p.z};}
    Point operator*(float k) const {return {k*x,k*y,k*z};}
};

// Horizontal sections in local metres. The rotating profile carries the
// colour of the next band downwards. Flattened corners distinguish the
// faceted saloon from the round motors and camera housing.
struct Ring {float y,rx,rz,offset; unsigned paint;};
constexpr unsigned sun=0xffcd12, honey=0xff8b03, shade=0x10244d,
    glass=0x1553ae, ice=0x40faff, chrome=0xc4e5ff, ink=0x070f29;

struct Aircraft {
    App& a;
    const Camera& cam;
    Point center;
    float cs,sn,bank,pitch,k;
    Aircraft(App& app,const Camera& view,Point at,float yaw,float roll,float nose):
        a(app),cam(view),center(at),cs(std::cos(yaw)),sn(std::sin(yaw)),
        bank(roll),pitch(nose),k(cam.project(at.x,at.y,at.z).scale) {}
    Projection project(Point p)const {
        // Small-angle bank and pitch. Each rotor, marker and light follows
        // the same airframe transform even as the chase camera changes lanes.
        float x=p.x-bank*p.y,z=p.z-pitch*p.y;
        return cam.project(center.x+cs*x-sn*z,center.y+p.y+bank*p.x+pitch*p.z,
                           center.z+sn*x+cs*z);
    }
    V place(Point p)const {
        auto q=project(p);
        return a.pos(q.x,q.y);
    }
    void line(Point p,Point q,ImU32 color,float width)const {
        a.dl->AddLine(place(p),place(q),color,std::max(1.f,width*k*a.scale));
    }
    void quad(Point p,Point q,Point r,Point s,ImU32 color)const {
        a.dl->AddQuadFilled(place(p),place(q),place(r),place(s),color);
    }
    void glow(Point p,float radius,ImU32 color)const {
        auto q=project(p);
        float w=q.scale*radius;
        a.pic("aura",q.x-w,q.y-w,w*2,w*2,color);
    }
    void disc(Point p,float radius,ImU32 color)const {
        auto q=project(p);
        a.dl->AddCircleFilled(a.pos(q.x,q.y),q.scale*a.scale*radius,color,16);
    }

    // Render the convex vessel from the top down, including the underside
    // seen from the track. Back-facing patches collapse to zero indices.
    void shell(Point origin,std::initializer_list<Ring> rings,int steps,bool square=false)const {
        struct Row {Point r;float diffuse,spec;};
        Row table[32];
        IM_ASSERT(steps<=32);
        for(int j=0;j<steps;++j) {
            float u=j*(2*pi/steps),x=std::cos(u),z=std::sin(u);
            float key=sat(.19f-.61f*x-.79f*z);
            float sheen=sat(1-std::abs(x+.53f)*5);
            float edge=sat(1-std::abs(x-.54f)*8);
            if(square) {
                x=std::copysign(std::sqrt(std::abs(x)),x);
                z=std::copysign(std::sqrt(std::abs(z)),z);
            }
            table[j]={{x,0,z},.63f+.43f*key,87*sheen*sheen+41*edge*edge};
        }
        auto dl=a.dl;
        auto uv=ImGui::GetFontTexUvWhitePixel();
        int count=int(rings.size());
        dl->PrimReserve((count-1)*steps*6,steps*count);
        int base=dl->_VtxCurrentIdx;
        V previous[32],current[32];
        int row=0;
        for(auto section:rings) {
            unsigned c=section.paint;
            for(int j=0;j<steps;++j) {
                auto sample=table[j];
                auto tone=[&](int shift,float reflection) {
                    float value=((c>>shift)&255)*sample.diffuse+sample.spec*reflection;
                    return std::min(255,int(value));
                };
                auto color=c==ice?rgb(ice):IM_COL32(tone(16,.9f),tone(8,1),tone(0,1.2f),255);
                current[j]=place(origin+Point{section.offset+sample.r.x*section.rx,section.y,sample.r.z*section.rz});
                dl->PrimWriteVtx(current[j],uv,color);
            }
            if(row) for(int j=0;j<steps;++j) {
                int h=j+1==steps?0:j+1;
                int p=base+j,q=base+h;
                V l=previous[j],r=previous[h],b=current[j];
                if((r.x-l.x)*(b.y-l.y)<(r.y-l.y)*(b.x-l.x)) q=p;
                for(int i:{p,q,q+steps,p,q+steps,p+steps}) dl->PrimWriteIdx(ImDrawIdx(i));
            }
            std::copy_n(current,steps,previous);
            if(row++) base+=steps;
        }
    }
};

void turbine(const Aircraft& ship,Point p,float t) {
    float length=.49f+.06f*std::sin(t*12+3*p.x);
    Point jet=p+Point{0,-.24f,0};
    for(int i=3;i;--i) {
        float r=.091f*i;
        ship.quad(jet+Point{-r,0,0},jet+Point{r,0,0},jet+Point{r*.3f,-length,0},
                  jet+Point{-r*.3f,-length,0},rgb(i==1?0xf8ffff:0x03dfff,i==1?210:74));
    }
    ship.shell(p,{{.24f,.12f,.12f,0,sun},{.2f,.32f,.32f,0,sun},
          {.11f,.39f,.39f,0,honey},{.02f,.4f,.4f,0,shade},
          {-.13f,.38f,.38f,0,ink},{-.17f,.33f,.33f,0,ice},
          {-.21f,.33f,.33f,0,chrome},{-.24f,.22f,.22f,0,ice},
          {-.24f,0,0,0,ice}},14);
    ship.glow(jet,.57f,rgb(0x22faff,188));
}

void taxi(const Aircraft& ship,float t) {
    for(float x:{-1.31f,1.32f}) turbine(ship,{x,-.31f,.84f},t);
    // Raised cab sign and lettering are attached to the roof in 3D.
    auto sign=[](float u,float v){return Point{.15f+u,1.19f+v,-.32f};};
    auto tile=[&](float l,float b,float r,float h,ImU32 c) {
        ship.quad(sign(l,b),sign(r,b),sign(r,h),sign(l,h),c);
    };
    tile(-.51f,-.24f,.51f,.195f,rgb(shade));
    tile(-.48f,-.158f,.48f,.16f,rgb(0xffe73b));
    auto mark=[&](float x,float y,float u,float v) {
        ship.line(sign(x,y),sign(u,v),rgb(ink),.048f);
    };
    mark(-.407f,.095f,-.24f,.095f);mark(-.323f,.09f,-.323f,-.108f);
    mark(-.204f,-.11f,-.128f,.109f);mark(-.128f,.109f,-.042f,-.11f);
    mark(-.175f,-.032f,-.074f,-.032f);
    mark(.044f,.103f,.209f,-.105f);mark(.044f,-.105f,.209f,.103f);
    mark(.327f,.103f,.327f,-.105f);
    ship.shell({},{{1.03f,.63f,.46f,.13f,sun},{.97f,.96f,.64f,.12f,sun},
        {.9f,1.1f,.73f,.1f,honey},{.86f,1.16f,.74f,.1f,shade},
        {.82f,1.18f,.75f,.1f,0x56cfff},{.61f,1.38f,.81f,0,glass},
        {.33f,1.62f,.87f,-.08f,0x072a70},{.29f,1.69f,.88f,-.08f,shade},
        {.26f,1.90f,.94f,-.03f,sun},{.14f,2.07f,1,0,sun},
        {-.09f,2.09f,1.02f,0,0xffb003},{-.21f,2.05f,1.01f,0,honey},
        {-.30f,2.01f,.96f,0,shade},{-.39f,1.91f,.93f,0,ice},
        {-.415f,1.88f,.91f,0,ink},{-.51f,1.67f,.8f,0,shade},
        {-.59f,1.3f,.65f,0,ink},{-.59f,0,0,0,ink}},28,true);
    ship.line({-.82f,.86f,-.65f},{-1.17f,.28f,-.82f},rgb(0xffb009),.079f);
    ship.line({-1.57f,.304f,-.47f},{-1.16f,.31f,-.824f},rgb(shade),.044f);
    ship.line({.19f,.87f,-.75f},{.18f,.29f,-.89f},rgb(0x081e4a),.101f);
    ship.line({.93f,.83f,-.67f},{1.02f,.29f,-.82f},rgb(sun),.083f);
    ship.line({-.62f,.74f,-.78f},{-.88f,.45f,-.86f},rgb(0xb6faff,142),.071f);
    ship.line({.65f,.76f,-.77f},{.48f,.56f,-.86f},rgb(0x9feaff,139),.042f);
    // Two checker rows bordered by the yellow sill.
    for(int j=0;j<2;++j) for(int i=0;i<12;++i) {
        float x=-.9f+.15f*i,y=.17f-.14f*j;
        ship.quad({x,y,-1.025f},{x+.15f,y,-1.025f},{x+.15f,y-.14f,-1.025f},
                  {x,y-.14f,-1.025f},(i+j)%2?rgb(ink):rgb(0xfffada));
    }
    for(float s:{-1.f,1.f}) {
        Point lamp{-2.021f,.026f,.55f*s};
        ship.line(lamp,{-1.94f,.06f,.78f*s},rgb(shade),.16f);
        ship.line(lamp,{-1.94f,.06f,.78f*s},white,.078f);
        ship.glow(lamp,.41f,rgb(0xabffff,208));
    }
    ship.line({1.91f,.091f,-.72f},{2,.02f,-.57f},rgb(0xf94131),.13f);
    ship.line({-2.069f,-.106f,.414f},{-2.069f,-.106f,-.414f},rgb(ink),.083f);
    ship.line({-2.074f,-.105f,.32f},{-2.074f,-.105f,-.32f},rgb(ice),.026f);
    for(float x:{-1.31f,1.32f}) turbine(ship,{x,-.31f,-.93f},t);
}

void rotor(const Aircraft& ship,Point hub,float phase,bool red) {
    Point axis=hub+Point{0,.19f,0};
    ship.shell(hub,{{.17f,.071f,.071f,0,chrome},{.12f,.127f,.127f,0,shade},
        {.02f,.138f,.138f,0,0xfafcff},{-.08f,.124f,.124f,0,glass},
        {-.13f,.10f,.10f,0,shade},{-.14f,0,0,0,shade}},10);
    auto ring=[&](float r,float angle) {
        return axis+Point{r*std::cos(angle),0,r*std::sin(angle)};
    };
    // Two solid blades plus translucent swept arcs. Adjacent propellers
    // counter-rotate, with their hubs and LED lenses rigidly mounted.
    for(int i=0;i<2;++i) {
        float u=phase+i*pi;
        for(int j=0;j<8;++j) {
            float h=u-.27f*j;
            ship.quad(ring(.07f,h),ring(.55f,h),ring(.55f,h-.27f),ring(.07f,h-.27f),
                      rgb(0x173068,98-10*j));
            ship.line(ring(.53f,h),ring(.53f,h-.27f),rgb(0xe3feff,186-20*j),.018f);
        }
        ship.quad(ring(.01f,u-.27f),ring(.52f,u-.09f),ring(.56f,u+.085f),
                  ring(.10f,u+.31f),rgb(ink));
        ship.line(ring(.43f,u),ring(.54f,u),rgb(0x56f9ff),.068f);
    }
    ship.disc(axis,.068f,rgb(0x214fa2));
    Point marker=hub+Point{0,-.118f,-.071f};
    ship.glow(marker,.27f,rgb(red?0xff2620:0x00f4ff,220));
    ship.disc(marker,.047f,rgb(red?0xff402b:0x66ffff));
}

void drone(const Aircraft& ship,float t) {
    auto pair=[&](float z) {
        for(float s:{-1.f,1.f}) {
            Point hub{.865f*s,.12f,.66f*z};
            Point joint{.27f*s,.03f,.16f*z};
            ship.line(joint,hub,rgb(ink),.146f);
            ship.line(joint,hub,rgb(0xeafbff),.093f);
            ship.line(joint,hub,rgb(0x5681cd),.047f);
            rotor(ship,hub,s*z*t*38.6f+s*.9f,z>0);
        }
    };
    pair(1);
    ship.shell({},{{.259f,.19f,.14f,0,0xffffff},{.2f,.36f,.26f,0,0xf3fbff},
        {.12f,.443f,.36f,0,0x237dff},{.04f,.465f,.41f,0,shade},
        {-.045f,.452f,.407f,0,ice},{-.068f,.45f,.41f,0,chrome},
        {-.16f,.39f,.35f,0,0xf5faff},{-.239f,.28f,.22f,0,shade},
        {-.26f,0,0,0,shade}},18,true);
    for(float s:{-1.f,1.f}) {
        Point p{.177f*s,-.015f,-.4f};
        ship.glow(p,.19f,rgb(ice,185));ship.disc(p,.037f,rgb(ice));
        ship.line({.2f*s,-.15f,-.22f},{.195f*s,-.329f,-.23f},rgb(ink),.073f);
        ship.line({.32f*s,-.12f,.08f},{.49f*s,-.47f,.05f},rgb(shade),.067f);
        ship.line({.49f*s,-.47f,.18f},{.49f*s,-.47f,-.25f},rgb(ink),.073f);
    }
    // The two-axis gimbal scans independently from the banking body.
    Point aim{.057f*std::sin(t*1.84f),-.36f+.018f*std::sin(t*2.35f),-.36f};
    ship.disc({0,-.337f,-.24f},.204f,rgb(ink));
    ship.disc(aim,.169f,rgb(0xfafcff));
    ship.disc(aim,.149f,rgb(0x072256));
    ship.disc(aim,.108f,rgb(ice));
    ship.disc(aim,.091f,rgb(0x163295));
    ship.disc(aim,.071f,rgb(ink));
    ship.disc(aim+Point{-.034f,.04f,0},.032f,white);
    pair(-1);
}
} // namespace

void drawAirTraffic(App& a,const circuit::Camera& cam) {
    // Both aircraft escort the player down the course. Position and banking
    // come from simulation time, independent of the countdown and road speed.
    const float t=a.game.time;
    const float join=circuit::ease((t-.21f)/2.72f);
    float surge=circuit::ease((a.game.speed-9)/6);
    float z=21+1.08f*std::sin(.81f*t)-1.25f*surge;
    Point cab{8.1f+2.43f*join+.70f*std::sin(t*.71f),7.16f-2.59f*join+.16f*std::sin(1.16f*t),z};
    Point scout{-6.79f-.91f*join+.39f*std::sin(1.27f*t),
                6.67f-2.58f*join+.13f*std::sin(2.81f*t),17.6f+.64f*std::sin(.86f*t)-1.1f*surge};
    auto flags=a.dl->Flags;
    a.dl->Flags&=~ImDrawListFlags_AntiAliasedFill;
    taxi(Aircraft(a,cam,cab,.12f+.14f*std::sin(.57f*t),.043f*std::sin(1.39f*t),.018f),t);
    drone(Aircraft(a,cam,scout,-.21f+.10f*std::sin(t*.97f),.078f*std::sin(t*2.13f),-.108f),t);
    a.dl->Flags=flags;
}
