#include "app.h"
#include "fabric.h"

namespace {
constexpr float pi=3.14159265f;
float sat(float x){return std::clamp(x,0.f,1.f);}
float smooth(float x) {x=sat(x);return x*x*(3-2*x);}
float sq(float x){return x*x;}
float highlight(float x){return sq(sq(sq(sq(sq(sq(x))))));}

struct P {
    float x,y,z;
    P operator+(P b)const{return {x+b.x,y+b.y,z+b.z};}
    P operator-(P b)const{return {x-b.x,y-b.y,z-b.z};}
    P operator*(float k)const{return {x*k,y*k,z*k};}
};
float dot(P a,P b){return a.x*b.x+a.y*b.y+a.z*b.z;}
P unit(P v){return v*(1.f/std::sqrt(std::max(1e-8f,dot(v,v))));}
P cross(P a,P b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}

struct Finish {unsigned paint; float polish;};
constexpr Finish blue{0x0945ed,1}, lightBlue{0x108aff,1}, navy{0x061860,.64f},
    pearl{0xebf2ff,.84f}, metal{0x92a5c0,1.1f}, rubber{0x3e3c48,.23f},
    tread{0x1a1825,.08f}, carbon{0x101a32,.38f}, steel{0x47526c,.86f},
    lit{0x2df8ff,-1}, hot{0xff2308,-1};

// Bake sky reflection, sun glints and a rim light into the projected vertices.
// The highlights travel over the surface as its orientation changes.
ImU32 shade(P n,Finish m,bool studio,float light,bool podium) {
    if(m.polish<0) return rgb(m.paint);
    float key=sat(dot(n,{-.46f,.75f,.47f}));
    float spec=sat(dot(n,{-.37f,.52f,.77f}));
    float gloss=sat(dot(n,{.61f,.35f,.71f}));
    float rim=sq(1-std::abs(n.z));
    float sky=sat(2.f*n.y+.16f);
    float band=sq(sat(1-std::abs(n.y-.22f)*7));
    float a=.4f+.22f*sky+.41f*key+.17f*rim;
    float b=m.polish*(490*highlight(spec)+325*highlight(gloss)+
                       30*band+71*rim+18*sky);
    unsigned p=m.paint;
    if(studio) {
        // The platform throws a blue rim under the car. A narrow softbox
        // glides along the clearcoat as the turntable moves.
        float fresnel=sq(1-sat(n.z));
        float strip=sq(sat(1-std::abs(n.x-light)*5))*sat(2*n.y+.22f);
        float sheen=m.polish*(45*strip+20*fresnel);
        float bounce=(60*fresnel+36*sat(-n.y))*(.45f+.55f*m.polish);
        if(podium) {
            // Gold spotlights skim the clearcoat, leaving the shadows
            // cool and the two sponsor decals true to their printed colours.
            float glint=highlight(sat(dot(n,{.76f,.56f,.33f})));
            float gold=(61*fresnel+32*strip+145*glint)*(.25f+.75f*m.polish);
            return IM_COL32(std::min(255,int((p>>16)*a+b+sheen+gold)),
                std::min(255,int((p>>8&255)*a+.95f*b+sheen+.68f*gold+.23f*bounce)),
                std::min(255,int((p&255)*(a+.12f)+b*.85f+sheen*.77f+.59f*bounce)),255);
        }
        return IM_COL32(std::min(255,int((p>>16)*a+b*.84f+sheen)),
            std::min(255,int((p>>8&255)*a+b+sheen+.81f*bounce)),
            std::min(255,int((p&255)*(a+.14f)+b*1.12f+sheen+bounce)),255);
    }
    return IM_COL32(std::min(255,int((p>>16)*a+b*.92f)),std::min(255,int((p>>8&255)*a+b)),
                    std::min(255,int((p&255)*(a+.14f)+b*1.16f)),255);
}

struct Vertex {V screen; float depth; ImU32 color;};
struct Face {int a,b,c,next;};
struct Geometry {
    std::vector<Vertex> points;
    std::vector<Face> faces;
    std::array<int,2048> bins{};
};

// Right-handed model space (Y up, +Z towards the chase camera). The
// rear axle is 50 units behind the origin. Dimensions use a 300-unit kart.
struct Model {
    App& app;
    Geometry& g;
    float x,y,k,cy,sy,cp,sp,cr,sr;
    Model(App& a,Geometry& geo,float cx,float bottom,float w,float yaw,float pitch,float roll):
        app(a),g(geo),x(cx),y(bottom-110*w/300),k(w/300),
        cy(std::cos(yaw)),sy(std::sin(yaw)),cp(std::cos(pitch)),sp(std::sin(pitch)),
        cr(std::cos(roll)),sr(std::sin(roll)) {}
    P orient(P p)const {
        float h=cy*p.x-sy*p.z,d=sy*p.x+cy*p.z,v=cp*p.y-sp*d;
        return {cr*h+sr*v,cr*v-sr*h,cp*d+sp*p.y};
    }
    P project(P p)const {
        P q=orient(p-P{0,94,0});
        float s=k*620/(620-q.z);
        return {x+q.x*s,y-q.y*s,q.z};
    }
    bool studio=false,podium=false;
    float light=0, bias=0;
    int vertex(P p,P n,Finish m) {
        P q=project(p);
        g.points.push_back({app.pos(q.x,q.y),q.z+bias,shade(orient(n),m,studio,light,podium)});
        return int(g.points.size())-1;
    }
    // Sort by view depth in a fixed array instead of comparing every
    // triangle. One bucket spans a third of a model unit, subpixel at 1080p.
    void tri(int a,int b,int c) {
        float z=g.points[a].depth+g.points[b].depth+g.points[c].depth;
        auto& slot=g.bins[std::clamp(1024+int(z),0,int(g.bins.size())-1)];
        g.faces.push_back({a,b,c,slot});
        slot=int(g.faces.size());
    }
    void outside(int a,int b,int c) {
        // All revolved shells have the same outward winding.
        V p=g.points[a].screen,q=g.points[b].screen,r=g.points[c].screen;
        if((q.x-p.x)*(r.y-p.y)<(r.x-p.x)*(q.y-p.y)) tri(a,b,c);
    }
    void flush() {
        auto dl=app.dl;
        dl->PrimReserve(int(g.faces.size()*3),int(g.points.size()));
        int base=dl->_VtxCurrentIdx;
        V uv=ImGui::GetFontTexUvWhitePixel();
        for(auto& v:g.points) dl->PrimWriteVtx(v.screen,uv,v.color);
        for(int index:g.bins) while(index) {
            Face f=g.faces[index-1];
            dl->PrimWriteIdx(ImDrawIdx(base+f.a));
            dl->PrimWriteIdx(ImDrawIdx(base+f.b));
            dl->PrimWriteIdx(ImDrawIdx(base+f.c));
            index=f.next;
        }
        g.bins.fill(0);g.points.clear();g.faces.clear();
    }

    // Revolve a profile around an arbitrary axis. Each ring controls the
    // finish of its outgoing band. A change in material gets a hard seam.
    struct Ring {float at,r;Finish m;};
    void lathe(P center,P axis,std::initializer_list<Ring> rings,int steps=16,
               float phase=0,float squash=1) {
        P dir=unit(axis),u=unit(cross(dir,std::abs(dir.z)<.9f?P{0,0,1}:P{1,0,0})),v=cross(dir,u);
        if(studio) steps=steps*3/2;
        P radial[64],normal[64];
        IM_ASSERT(steps>2 && steps<=64);
        for(int j=0;j<steps;++j) {
            float angle=phase+j*(2*pi/steps),c=std::cos(angle),s=std::sin(angle);
            radial[j]=u*c+v*(s*squash);
            normal[j]=u*c+v*(s/squash);
        }
        auto tangent=[](Ring a,Ring b){return unit({a.r-b.r,b.at-a.at,0});};
        int previous=-1;
        for(auto r=rings.begin();r<rings.end()-1;++r) {
            auto b=r+1;
            P t=tangent(*r,*b);
            if(dot(t,t)<.1f){previous=-1;continue;}
            auto band=[&](Ring q,P slope){
                int start=int(g.points.size());
                for(int j=0;j<steps;++j){
                    P p=center+dir*q.at+radial[j]*q.r;
                    vertex(p,unit(dir*slope.x+normal[j]*slope.y),r->m);
                }
                return start;
            };
            P n0=t,n1=t;
            if(r!=rings.begin() && dot(t,tangent(r[-1],*r))>.56f) n0=t+tangent(r[-1],*r);
            if(b+1!=rings.end() && dot(t,tangent(*b,b[1]))>.56f) n1=t+tangent(*b,b[1]);
            if(previous<0 || r==rings.begin() || r[-1].m.paint!=r->m.paint ||
               r[-1].m.polish!=r->m.polish || dot(n0,n0)<1.1f)
                previous=band(*r,n0);
            int next=band(*b,n1);
            for(int j=0;j<steps;++j) {
                int h=j+1==steps?0:j+1;
                if(r->r>0) outside(previous+j,previous+h,next+j);
                if(b->r>0) outside(next+j,previous+h,next+h);
            }
            previous=next;
        }
    }
    void ball(P p,float r,Finish m,int count=14) {
        lathe(p,{0,1,0},{{-r,0,m},{-.866f*r,.5f*r,m},{-.5f*r,.866f*r,m},{0,r,m},
            {.5f*r,.866f*r,m},{.866f*r,.5f*r,m},{r,0,m}},count);
    }
    // Faceted castings. Split long panels into strips so a nearby detail
    // can occlude the near portion only, even in a sharp turn.
    void panel(P a,P b,P c,P d,Finish m,int pieces=1) {
        P n=unit(cross(b-a,d-a));
        if(orient(n).z<0)n=n*-1;
        int l=vertex(a,n,m),r=vertex(d,n,m);
        for(int i=1;i<=pieces;++i) {
            float t=float(i)/pieces;
            int f=vertex(a+(b-a)*t,n,m),h=vertex(d+(c-d)*t,n,m);
            tri(l,f,r);tri(r,f,h);l=f;r=h;
        }
    }
};

void wheels(Model& m,float s,double distance,float steer) {
    // Open-wheel radial tyres with two fine grooves and turning outer hubs.
    for(bool front:{true,false}) {
        float z=front?-141:50;
        float r=front?.925f:1;
        float spin=float(std::fmod(distance/(.334*r),2*pi));
        P axle{std::cos(front?steer:0)*s,0,std::sin(front?steer:0)*-s};
        P hub{(front?124:110)*s,37*r,z};
        if(m.studio) m.bias=14;
        m.lathe(hub,axle,{{-24,0,tread},{-24,29*r,rubber},{-22,35*r,rubber},
            {-17,37*r,rubber},{-10,37*r,tread},{-9,36*r,tread},{-8,37*r,rubber},
            {8,37*r,tread},{9,36*r,tread},{10,37*r,rubber},
            {17,37*r,rubber},{22,35*r,rubber},{24,29*r,tread},{24,0,tread}},front?16:26);
        // A chevron passes over the rear edge for each tread block.
        // The side hubs and treads use the same arc length travelled.
        if(!front) {
            if(m.studio) m.bias=21;
            for(int j=0;j<14;++j) {
                float a=spin+2*pi*j/14;
                if(std::cos(a-.31f)<.35f) continue;
                auto groove=[&](float x,float angle) {
                    return hub+P{x,37.65f*std::sin(angle),37.65f*std::cos(angle)};
                };
                for(float d:{-1.f,1.f}) {
                    m.panel(groove(0,a),groove(17*d,a+.12f),groove(17*d,a+.16f),groove(0,a+.04f),m.studio?tread:rubber,m.studio?4:1);
                }
            }
        }
        if(m.studio && s<0) {m.bias=0; continue;}
        if(m.studio) m.bias=36;
        m.lathe(hub,axle,{{24,27*r,metal},{25,25*r,blue},{25,22*r,lit},
            {25,20*r,carbon},{25,0,carbon}},18);
        if(m.studio) m.bias=60;
        m.lathe(hub,axle,{{25,10*r,steel},{28,7*r,lightBlue},{28,0,lightBlue}},12);
        if(m.studio) {
            m.bias=67;
            m.lathe(hub,axle,{{28,5*r,navy},{29,4*r,lit},{29,3*r,blue},{29,0,blue}},12);
            m.bias=52;
        }
        for(int j=0;j<5;++j) {
            float a=spin*s+2*pi*j/5;
            P out{-std::sin(a)*axle.z,-std::cos(a),std::sin(a)*axle.x};
            P u=cross(out,axle);
            P base=hub+axle*26;
            m.panel(base+out*8,base+out*19-u*5,base+out*20-u*2,base+out*9+u*4,metal);
        }
        m.bias=0;
    }
}
void body(Model& m,float s,float spring) {
    auto p=[&](float x,float y,float z){return P{x*s,y+spring,z};};
    // Chassis, side intakes, pilot's seat, rear wheel arches and bumper.
    m.panel(p(0,49,-128),p(0,50,62),p(95,50,64),p(92,49,-128),carbon,9);
    m.panel(p(0,18,68),p(0,74,68),p(86,74,68),p(86,18,68),carbon,4);
    m.panel(p(0,103,13),p(0,61,53),p(59,64,53),p(43,103,13),steel,4);
    m.panel(p(0,98,16),p(0,80,47),p(49,80,47),p(43,98,16),carbon,4);
    // Sidepods and the raised hoop around the pilot. Each tube gets
    // sun highlights independently as the cockpit turns.
    auto rail=[&](P a,P b,float r,Finish finish) {
        P segment=b-a;
        float span=std::sqrt(dot(segment,segment));
        if(m.studio)
            m.lathe(a,segment,{{0,0,finish},{0,r,finish},{span*.25f,r,finish},{span*.5f,r,finish},
                {span*.75f,r,finish},{span,r,finish},{span,0,finish}},10);
        else m.lathe(a,segment,{{0,0,finish},{0,r,finish},{span,r,finish},{span,0,finish}},12);
    };
    m.panel(p(0,117,-135),p(0,94,16),p(75,94,14),p(75,115,-132),carbon,11);
    // Wishbone and damper, visible beyond the fairing in a drift.
    rail(p(76,28,-102),p(111,32,-141),6,steel);
    rail(p(78,31,-174),p(111,32,-141),6,steel);
    rail(p(75,92,-120),p(111,42,-141),8,navy);
    rail(p(87,78,-124),p(99,59,-133),9,metal);
    rail(p(76,66,-88),p(105,42,-142),5,metal);
    m.panel(p(0,117,-135),p(0,124,-117),p(77,124,-117),p(75,115,-132),blue,4);
    m.panel(p(75,115,-132),p(75,94,14),p(94,85,19),p(101,93,-103),blue,8);
    m.panel(p(101,93,-103),p(94,85,19),p(94,41,15),p(94,53,-121),navy,8);
    rail(p(32,108,-12),p(63,111,-44),6,metal);
    rail(p(63,111,-44),p(68,123,-122),6,steel);
    rail(p(66,124,-114),p(15,129,-119),6,carbon);
    rail(p(74,118,-121),p(82,112,-27),9,blue);
    rail(p(82,112,-27),p(70,84,42),9,blue);
    if(!m.studio) rail(p(86,110,-108),p(91,101,-40),3,pearl);
    if(m.studio) {
        m.ball(p(82,112,-27),9,blue);
        m.ball(p(63,111,-44),6,steel);
        m.ball(p(32,108,-12),6,metal);
        m.bias=6;
        m.panel(p(0,107,-14),p(32,111,-16),p(62,111,-44),p(0,107,-65),carbon,6);
        // Sunken cooling vents, the polished shoulder of the side pod
        // and two strips of reflective paint along the sill.
        auto vent=[&](float z,float h) {return p(100,h+.08f*(z+45),z);};
        m.bias=14;
        m.panel(vent(8,61),vent(-110,61),vent(-110,92),vent(8,92),carbon,10);
        m.bias=24;
        for(int k=0;k<4;++k) {
            float z=-31-18*k;
            m.panel(vent(z,67),vent(z-7,67),vent(z-14,87),vent(z-6,87),steel,2);
            m.panel(vent(z,67),vent(z+1,67),vent(z-5,87),vent(z-6,87),lit,2);
        }
        m.panel(vent(9,90),vent(-110,90),vent(-110,93),vent(9,93),lit,9);
        m.panel(vent(9,95),vent(-110,95),vent(-110,99),vent(9,99),pearl,9);
        m.bias=0;
    }
    rail(p(33,103,-9),p(3,102,-9),7,steel);
    m.panel(p(83,52,-128),p(85,61,70),p(86,15,70),p(84,12,-128),navy,12);
    m.panel(p(70,54,-128),p(69,97,-40),p(89,94,-40),p(86,57,-128),blue,5);
    m.panel(p(89,94,-40),p(86,57,-128),p(92,38,-128),p(92,40,-39),lightBlue,6);
    m.panel(p(70,97,-40),p(71,96,50),p(88,96,51),p(89,94,-40),blue,6);
    m.panel(p(89,94,-40),p(88,96,51),p(92,51,58),p(92,40,-39),navy,6);
    m.panel(p(70,97,-40),p(71,96,50),p(65,62,57),p(59,52,-40),metal,5);
    // Swept wheel fairing, a lightly crowned shell with a rolled rim.
    auto arch=[&](float t,float v) {
        float angle=(t-.4f)*1.8f;
        return p(78+56*t+7*v,79+12*std::cos(angle)-10*v*v,5+68*v-5*t);
    };
    if(m.studio) m.bias=33;
    for(int i=0;i<10;++i) {
        float a=i/10.f,b=(i+1)/10.f;
        for(int j=0;j<6;++j) {
            float c=j/6.f,d=(j+1)/6.f;
            if(m.studio) {
                auto vertex=[&](float u,float v) {
                    P n=unit({s*1.35f*(u-.46f),1.f,.73f*v});
                    return m.vertex(arch(u,v),n,j==5?lightBlue:blue);
                };
                int i0=vertex(a,c),i1=vertex(b,c),i2=vertex(b,d),i3=vertex(a,d);
                m.tri(i0,i1,i2);m.tri(i0,i2,i3);
            } else m.panel(arch(a,c),arch(b,c),arch(b,d),arch(a,d),j==5?lightBlue:blue);
        }
        P l=arch(a,1),h=arch(b,1);
        m.panel(l,h,h+P{0,-3,2},l+P{0,-3,2},blue);
        m.panel(l+P{0,-3,2},h+P{0,-3,2},h+P{0,-6,1},l+P{0,-6,1},navy);
    }
    if(m.studio) {
        for(int i=0;i<8;++i) {
            P l=arch(1,i/8.f),r=arch(1,(i+1)/8.f);
            m.panel(l,r,r+P{2*s,-5,0},l+P{2*s,-5,0},blue);
            m.panel(l+P{2*s,-5,0},r+P{2*s,-5,0},r+P{2*s,-6,0},l+P{2*s,-6,0},lit);
        }
    } else rail(p(138,76,68),p(132,81,16),3,blue);
    m.bias=0;
    if(m.studio) {
        // Continuous rear fascia with a recessed grille and silver diffuser.
        m.panel(p(58,19,87),p(83,19,68),p(96,80,73),p(86,81,84),navy,7);
        m.panel(p(80,75,70),p(89,71,69),p(88,34,67),p(80,17,70),carbon,4);
        m.panel(p(0,17,87),p(58,17,87),p(87,75,84),p(0,75,84),steel,9);
        m.bias=8;
        m.panel(p(0,64,88),p(84,64,88),p(97,89,77),p(0,89,77),blue,12);
        m.panel(p(0,88,77),p(97,88,77),p(90,92,42),p(0,92,42),blue,9);
        m.bias=15;
        m.panel(p(0,22,89),p(59,22,89),p(70,61,89),p(0,61,89),carbon,14);
        m.panel(p(0,61,89),p(26,61,89),p(35,81,89),p(0,81,89),navy,10);
        m.panel(p(0,13,88),p(64,13,88),p(67,20,91),p(0,20,91),carbon,10);
        m.bias=22;
        m.panel(p(0,18,91),p(64,18,91),p(66,21,91),p(0,21,91),metal,8);
        m.panel(p(3,70,90),p(23,70,90),p(27,74,90),p(4,74,90),lit,6);
        for(int i=0;i<3;++i)
            m.panel(p(0,37+i*7,91),p(11,37+i*7,91),p(11,39+i*7,91),p(0,39+i*7,91),steel,2);
        m.bias=0;
    } else {
        m.panel(p(0,17,86),p(71,17,86),p(84,52,86),p(0,52,86),steel,6);
        m.panel(p(0,14,86),p(68,14,86),p(63,23,90),p(0,23,90),carbon,6);
        m.panel(p(0,23,90),p(63,23,90),p(60,26,91),p(0,26,91),metal,6);
        m.panel(p(0,30,91),p(58,30,91),p(78,58,85),p(0,58,85),carbon,6);
        m.panel(p(0,54,84),p(78,52,84),p(97,89,77),p(0,85,77),blue,6);
        m.panel(p(0,86,78),p(94,89,78),p(88,92,41),p(0,86,41),blue,7);
        m.panel(p(0,79,85),p(37,79,85),p(25,64,89),p(0,64,89),navy,3);
        m.panel(p(3,68,90),p(19,68,90),p(23,72,90),p(6,72,90),lit);
    }
    // Layered tail lenses and brake LEDs.
    auto lens=[&](float b,float z,Finish finish) {
        m.bias+=m.studio?36.f:0.f;
        m.panel(p(45+b,62+b,z),p(80-b,62+b,z),p(91-b,80-b,z),p(35+b,80-b,z),finish,m.studio?12:6);
    };
    m.bias=5; lens(-4,86,navy);
    m.bias=12; lens(-2,88,carbon);
    m.bias=19; lens(0,90,{0xd70710,-1});
    m.bias=26; lens(2,91,hot);
    m.bias=33; lens(5,92,{0xffbd24,-1});
    m.bias=40; lens(7,93,{0xfff9db,-1});
    m.bias=m.studio?49:0;
    // Metallic turbine nozzles with a cyan inner chamber.
    m.lathe(p(31,45,89),{0,0,1},{{-15,27,steel},{-3,26,metal},{4,24,carbon},
        {6,21,metal},{9,20,steel},{9,17,lit},{8,15,blue},{6,12,lit},{6,0,lit}},22);
    m.bias=0;
}

// A shoulder swing leads the fist. Keeping both bone lengths constant
// avoids a stretching sleeve as the glove rises from the steering yoke.
void salute(Model& m,P joint,P grip,float time,float pump) {
    float reach=smooth(time/.57f);
    float bend=smooth((time-.08f)/.49f);
    P rest={22,-18,-14};
    P upper=unit(rest*(1-reach)+P{33,5+16*pump,-7}*reach);
    P elbow=joint+upper*32;
    P aim=unit({.49f+.09f*std::sin(2.1f*time),1,-.49f+.35f*pump});
    P fore=unit(unit(grip-joint-rest)*(1-bend)+aim*bend);
    P glove=elbow+fore*48;
    m.bias=15;
    m.ball(joint,17,blue);
    m.bias=21;
    m.lathe(joint,upper,{{0,16,blue},{6,17,pearl},{11,16,blue},{21,15,blue},
                          {25,15,pearl},{29,14,navy},{32,13,navy}},14);
    m.bias=24;
    m.ball(elbow,15,navy);
    m.bias=28;
    m.lathe(elbow,fore,{{0,13,blue},{7,15,blue},{11,16,pearl},{24,14,pearl},
                        {28,12,navy},{30,15,blue},{34,15,lit},{36,15,navy},{40,11,navy}},16);
    // The clenched glove rotates with the wrist. Four rounded knuckle
    // plates cover the fingers, with the thumb folded against the palm.
    P across=unit(cross(fore,{0,.44f,1}));
    P back=cross(across,fore);
    m.bias=34;
    m.lathe(glove,fore,{{-12,10,navy},{-9,13,blue},{-3,16,pearl},
                        {7,16,blue},{12,13,navy},{13,0,navy}},18,0,.92f);
    m.bias=44;
    for(int i=0;i<4;++i) {
        P base=glove+across*((i-1.5f)*8.3f)+fore*(9-(i==3?2.f:0.f));
        m.lathe(base,back,{{-8,0,navy},{-7,4,blue},{0,4,pearl},
                           {8,4,pearl},{11,3,pearl},{12,0,pearl}},10);
    }
    m.ball(glove-across*13+fore*2-back*3,6.5f,blue);
    m.ball(glove-across*10+fore*4-back*8,5.5f,pearl);
    m.bias=0;
}

void pilot(Model& m,P shoulder,P head,float steer,float look,float time,float pump) {
    m.lathe(shoulder,{0,1,0},{{-52,20,navy},{-42,33,blue},{-36,34,pearl},
        {-14,36,pearl},{5,40,pearl},{13,33,pearl},{20,19,navy},{28,17,steel},{34,12,steel}},20,0,.80f);
    // A tilted steering yoke sits between the gloves. Its raised grips turn
    // with the forearms, while the shoulders and head lean into the bend.
    for(float s:{-1.f,1.f}) {
        P arm=shoulder+P{36*s,-2,-6},elbow=arm+P{22*s,-18,-14};
        P hand={54*s,144-12*s*steer,-121};
        P root={0,156,-128};
        P axis=hand-root;
        float length=std::sqrt(dot(axis,axis));
        m.lathe(root,axis,{{0,6,steel},{26,6,navy},{40,8,carbon},{length,8,carbon}},12);
        if(m.podium && s>0) {
            m.ball(hand,8,carbon);
            salute(m,arm,hand,time,pump);
            continue;
        }
        if(m.studio) m.bias=19;
        m.ball(arm,17,blue);
        if(m.studio) m.bias=27;
        m.lathe(arm,elbow-arm,{{0,16,blue},{5,17,pearl},{11,16,blue},{19,15,blue},
            {24,15,pearl},{30,14,blue},{35,14,blue}},14);
        if(m.studio) m.bias=22;
        m.ball(elbow,15,blue);
        m.bias=0;
        P d=hand-elbow;
        float reach=std::sqrt(dot(d,d));
        m.lathe(elbow,d,{{0,14,blue},{8,15,pearl},{21,16,pearl},{reach-16,11,navy},
            {reach-4,10,blue}},14);
        if(m.studio) {
            m.bias=14;
            m.lathe(elbow,d,{{reach-21,14,navy},{reach-19,15,blue},{reach-15,15,lit},
                           {reach-14,15,blue},{reach-12,14,navy}},14);
        }
        if(m.studio) m.bias=9;
        m.lathe(hand,{0,1,0},{{-10,11,navy},{-5,15,blue},{6,15,pearl},
            {11,13,pearl},{15,7,pearl},{16,0,pearl}},16);
        m.bias=0;
    }
    m.bias=m.studio?15:4;
    m.lathe(head+P{0,-38,0},{0,1,0},{{-6,19,carbon},{-3,22,navy},
        {0,21,carbon},{2,20,steel},{4,17,steel}},18);
    m.bias=m.studio?35:15;
    // The helmet's paint stripes follow the curvature of its shell.
    P axis{std::cos(look),0,std::sin(look)};
    m.lathe(head,axis,{{-45,0,navy},{-44,16,pearl},{-40,24,pearl},
        {-34,30,pearl},{-26,35,pearl},{-20,37,lightBlue},{-18,37.6f,pearl},
        {-15,38,blue},{-10,39,blue},{-6,39.6f,blue},{0,40,blue},{6,39.6f,blue},
        {10,39,blue},{15,38,pearl},{18,37.6f,lightBlue},{20,37,pearl},
        {26,35,pearl},{34,30,pearl},{40,24,pearl},{44,16,navy},{45,0,navy}},36,0,1.06f);
    for(float s:{-1.f,1.f}) {
        if(m.studio) m.bias=s>0?48:21;
        m.lathe(head+P{0,-6,2},axis*s,{{39,19,navy},{43,19,blue},{47,17,metal},
            {49,16,blue},{51,14,lit},{52,12,navy},{53,10,carbon},{54,0,carbon}},20);
    }
    m.bias=m.studio?36:15;
    m.lathe(head,{0,1,0},{{37,8,metal},{42,7,carbon},{44,3,metal},{54,3,metal}},12);
    m.ball(head+P{0,59,0},9,{0xffc622,.85f},18);
    m.bias=0;
}

void jersey(App& app,const Model& m,P shoulder,float flow,float t) {
    float pixels=app.scale*m.k*62;
    auto shirt=app.tex(pixels<43?"jersey52":pixels<72?"jersey84":pixels<112?"jersey128":"jersey196");
    fabric(app.dl,shirt,12,10,[&](float u,float v) {
        float edge=2*u-1,free=std::sin(pi*v),phase=t*11-6*v-3*edge*edge;
        float ripple=std::sin(phase+2.4f*edge);
        float lift=free*flow*(2+1.45f*std::sin(phase)+.72f*ripple);
        P p=m.project(shoulder+P{(32-3*v+lift*.36f)*edge,15-v*50+lift*.5f,
            32-11*edge*edge+lift});
        float light=.95f+free*flow*(.065f*std::cos(phase)+.08f*edge*ripple);
        return ClothPoint{app.pos(p.x,p.y),light};
    });
}
} // namespace

void App::car(float x,float bottom,float w,bool showroom,float celebration) {
    bool podium=celebration>=0;
    showroom=showroom || podium;
    float t=podium?celebration:showroom?menuTime:game.time,rt=game.reveal;
    float boost=!showroom && game.correct()?smooth((rt-.3f)*4)*(1-smooth((rt-1.2f)*2)):0;
    float bump=!showroom && game.picked>=0 && !game.correct()?std::sin(pi*sat((rt-.52f)*2.6f)):0;
    float steer=std::tanh(.38f*game.velocity);
    float yaw=.335f*steer+.14f*(game.position-game.camera);
    float roll=.036f*steer+bump*std::sin(32*t)*.098f;
    float spring=1.2f*std::sin(12*t)+.46f*std::sin(23*t)+boost*2;
    float pitch=.315f+.045f*boost+.08f*bump;
    float k=w/300;
    float thrust=smooth(game.speed/8.f);
    float look=0;
    float pump=0;
    if(podium) {
        // One strong lift, followed by shorter fist pumps and relaxed
        // holds while the camera tracks slowly across the rear wing.
        float beat=std::fmod(std::max(0.f,t-.53f),3.4f);
        auto dip=[&](float at){return sq(sat(1-sq((beat-at)/.34f)));};
        pump=smooth(t/.49f)*(1-.92f*dip(.64f)-.68f*dip(1.27f));
        yaw=.37f+.108f*std::sin(.58f*t+.12f);
        pitch=.236f+.011f*std::cos(.67f*t);
        roll=0;
        spring=.62f*std::sin(t*3.3f)+.57f*pump;
        steer=-.17f;
        look=.19f*std::sin(t*1.42f)+.12f*pump;
        thrust=.13f+.022f*std::sin(3.3f*t);
    } else if(showroom) {
        // A slow orbit, idle suspension and a separate neck pivot so the
        // pilot can glance to the side without steering the entire kart.
        yaw=.47f+.145f*std::sin(.53f*t+.42f);
        pitch=.244f+.018f*std::sin(.43f*t+.75f);
        roll=0;
        spring=1.2f*std::sin(2.9f*t)+.27f*std::sin(7.2f*t);
        look=.21f*std::sin(1.08f*t)+.082f*std::sin(2.14f*t)-.065f;
        steer=.19f*std::sin(.85f*t)-.25f;
        thrust=.17f+.032f*std::sin(4.1f*t);
    }
    // Retain the CPU buffers across frames. Every panel, tyre, helmet ring
    // and lamp uses the same projection as the driver's jacket.
    static thread_local Geometry geometry;
    Model m(*this,geometry,x+9*bump*std::sin(32*t),bottom-25*bump*k,w,yaw,pitch,roll);
    m.studio=showroom;
    m.podium=podium;
    if(showroom) m.light=.62f*std::sin(.65f*t+.51f);
    auto glow=[&](P p,float width,float height,ImU32 color) {
        pic("aura",p.x-width*k*.5f,p.y-height*k*.5f,width*k,height*k,color);
    };
    glow({x,bottom-31*k,0},488,151,rgb(0x010d2a,222));
    if(showroom) {
        glow(m.project({0,0,-25}),455,126,rgb(0x00143b,231));
        for(float side:{-1.f,1.f}) {
            auto shadow=m.project({110*side,0,50});
            glow(shadow,158,56,rgb(0x00041c,255));
            glow(shadow,94,23,rgb(0x00031a,245));
            glow(shadow,82,13,rgb(0x00011a,252));
            glow(m.project({124*side,0,-141}),141,41,rgb(0x00041c,222));
        }
    }
    glow({x,bottom-9*k,0},412,70,rgb(0x021630,246));
    glow({x,bottom-5*k,0},306,75,rgb(0x009dff,119));
    for(float s:{-1.f,1.f}) {
        glow(m.project({110*s,0,50}),125,32,rgb(0x00071e,227));
        glow(m.project({124*s,0,-141}),120,30,rgb(0x00071e,207));
        wheels(m,s,showroom?0:game.distance,steer*.17f);
        body(m,s,spring);
    }
    P shoulder{6*steer,145+spring,-55-3*boost},head=shoulder+P{6*steer,59+.66f*std::sin(10*t),0};
    if(podium) shoulder=shoulder+P{-3.7f*pump,2.25f*pump,2*std::sin(1.56f*t)};
    if(showroom) head=shoulder+P{look*10,59+1.3f*std::sin(2.55f*t-.7f),-2*std::sin(1.3f*t)};
    pilot(m,shoulder,head,steer,look,t,pump);
    m.flush();
    jersey(*this,m,shoulder,.28f+.48f*thrust+boost*.46f+.2f*std::abs(steer),showroom?.35f*t:t);
    auto lamp=m.project(head+P{0,59,0});
    glow(lamp,64,64,rgb(0xffdf33,int(125+62*std::sin((showroom?3.65f:7.f)*t))));
    if(showroom) glow(lamp,105,8,rgb(0xfff2be,int(90+54*std::sin(3.65f*t))));
    circle(lamp.x-2.9f*k,lamp.y-3.8f*k,2.55f*k,rgb(0xfffecc));
    P mount=m.project({0,112+spring,78});
    wing(mount.x,mount.y,w,roll,yaw,boost);
    for(float s:{-1.f,1.f}) {
        P nozzle=m.project({31*s,45+spring,97});
        glow(m.project({64*s,71+spring,93}),102,53,rgb(0xff3700,int(89+96*(1-thrust))));
        if(showroom) {
            // Rotor vanes sit just inside the rim, behind the blue core.
            auto vane=[&](float a,float r) {
                auto q=m.project({31*s+r*std::cos(a),45+spring+r*std::sin(a),98});
                return pos(q.x,q.y);
            };
            for(int i=0;i<12;++i) {
                float a=i*pi/6+t*1.68f*s;
                dl->AddQuadFilled(vane(a,8),vane(a+.19f,8),vane(a+.47f,14),
                                  vane(a+.31f,14),rgb(0x002e86,184));
            }
            auto contact=m.project({31*s,0,105});
            glow(contact,110,30,rgb(0x00bdff,int(115+31*std::sin(t*5+s))));
            glow(nozzle,89,11,rgb(0x42faff,96));
        }
        glow(nozzle,88,99,rgb(0x00eaff,int(100+98*thrust)));
        float length=w*(.084f+.406f*thrust+.038f*std::sin(36*t+s)+boost*.65f);
        float offset=length*(s*.213f-.38f*steer);
        if(showroom) {
            length=w*(.091f+.012f*std::sin(5*t+s)+.007f*std::cos(11*t));
            offset=length*(-.91f*std::sin(yaw)+.12f*s);
        }
        auto point=[&](float u,float v) {return pos(nozzle.x+offset*v+u*k,nozzle.y+length*v);};
        for(int r=4;r>=1;--r) {
            float radius=r*(4+3*thrust);
            auto uv=ImGui::GetFontTexUvWhitePixel();
            dl->PrimReserve(6,4);
            int idx=dl->_VtxCurrentIdx;
            for(int i:{0,1,2,2,3,0}) dl->PrimWriteIdx(ImDrawIdx(idx+i));
            dl->PrimWriteVtx(point(-radius,0),uv,rgb(0x008cff,41));
            dl->PrimWriteVtx(point(radius,0),uv,rgb(0x008cff,41));
            dl->PrimWriteVtx(point(radius*1.5f,1),uv,rgb(0x008cff,0));
            dl->PrimWriteVtx(point(-radius*1.5f,1),uv,rgb(0x008cff,0));
            dl->AddTriangleFilled(point(-radius*.46f,0),point(radius*.46f,0),point(0,.83f),r==1?rgb(0xe8ffff,229):rgb(0x00eaff,70));
        }
        if(showroom) {
            glow(nozzle,51,51,rgb(0x20efff,191));
            circle(nozzle.x,nozzle.y,8*k,rgb(0x41fdff,206));
        }
        circle(nozzle.x,nozzle.y,(6+3*thrust)*k,rgb(0xebffff,242));
        // Blue sparks are emitted in the wake, with independent lifetimes.
        for(int j=0;j<5;++j) {
            float age=t*(1.86f+.18f*j)+.271f*j+.374f*s;
            age-=std::floor(age);
            float side=(j%2?1:-1)*(9+j*2+19*age);
            float fade=std::sin(pi*age)*thrust;
            dl->AddLine(point(side,.08f+age*.7f),point(side*1.09f,.119f+age*.7f),
                        rgb(0x82faff,int(fade*182)),k*scale*1.85f);
        }
    }
}
