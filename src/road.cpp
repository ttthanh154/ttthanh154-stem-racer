#include "app.h"
#include "camera.h"
#include <stdexcept>
using namespace circuit;
void drawCampus(App&,const Camera&);
void drawMetro(App&,const Camera&);

namespace {
// A small seamless material, built once. Longitudinal streaks and the second
// octave of aggregate are shared by every section of the pavement.
SDL_Texture* asphalt(App& a) {
    auto old=a.textures.find("asphalt");
    if(old!=a.textures.end()) return old->second;
    constexpr int size=512;
    auto surface=SDL_CreateSurface(size,size,SDL_PIXELFORMAT_RGBA32);
    if(!surface) throw std::runtime_error(SDL_GetError());
    unsigned seed=179;
    auto noise=[&](){
        seed=1664525u*seed+1013904223u;
        return float(seed>>8)/16777216.f-.5f;
    };
    for(int x=0;x<size;x++) {
        float streak=noise()*4;
        for(int y=0;y<size;y++) {
            auto dest=static_cast<unsigned char*>(surface->pixels)+y*surface->pitch+x*4;
            int s=int(streak+noise()*16+noise()*11+2.5f*std::sin(.04908739f*x+std::sin(y*.012271846f)));
            dest[0]=99+s;dest[1]=118+s;dest[2]=154+s;dest[3]=255;
        }
    }
    auto t=SDL_CreateTextureFromSurface(a.renderer,surface);
    SDL_DestroySurface(surface);
    if(!t) throw std::runtime_error(SDL_GetError());
    SDL_SetTextureScaleMode(t,SDL_SCALEMODE_LINEAR);
    return a.textures["asphalt"]=t;
}
}

void App::road() {
    Camera cam(game);
    float dx=ox/scale,dy=oy/scale, span=800+dx;
    auto project=[&](float x,float y,float z) {
        auto p=cam.project(x,y,z);return pos(p.x,p.y);
    };
    float vanish=cam.project(0,0,3000).x;
    // The far sky material contains clouds and mountains only. The ridge
    // sits behind the terrain, at infinity, and tracks the camera's heading.
    auto sky=ImTextureID(uintptr_t(tex("track")));
    float hw=std::max(1090.f,span+200.f);
    float v=cam.skyline;
    // Small tiles keep SDL software rasterizer's fixed-point interpolation
    // in range even on a large desktop display.
    int cols=std::max(1,int(std::ceil(2*hw*scale/300.f)));
    int rows=std::max(1,int(std::ceil((v+250+dy)*scale/300.f)));
    for(int j=0;j<rows;j++) for(int i=0;i<cols;i++) {
        auto corner=[&](int x,int y) {
            return pos(vanish-hw+2*hw*x/cols,-202-dy+(v+250+dy)*y/rows);
        };
        auto uv=[&](int x,int y) {return V{.222f+.556f*x/cols,.006f+.570f*y/rows};};
        dl->AddImage(sky,corner(i,j),corner(i+1,j+1),uv(i,j),uv(i+1,j+1));
    }
    // Feather the distant skyline into the sky. Limit the UVs to the
    // mountain range: trackside props belong only to the live scene.
    constexpr float u[]={.401f,.442f,.558f,.599f}, vv[]={.292f,.365f,.464f};
    dl->PushTexture(sky);
    for(int i=0;i<3;i++) for(int j=0;j<2;j++) {
        dl->PrimReserve(6,4);
        int base=dl->_VtxCurrentIdx;
        auto corner=[&](int k,int l) {
            V xy=pos(vanish+3210.f*(u[k]-.5f),v+19+1660*(vv[l]-.464f));
            dl->PrimWriteVtx(xy,{u[k],2*vv[l]},rgb(0xffffff,k>0 && k<3 && l>0?246:0));
        };
        corner(i,j);corner(i+1,j);corner(i+1,j+1);corner(i,j+1);
        for(int k:{0,1,2,2,3,0}) dl->PrimWriteIdx(ImDrawIdx(base+k));
    }
    dl->PopTexture();
    dl->AddRectFilledMultiColor(pos(-dx,v-56),pos(1600+dx,v+8),
        rgb(0xc6f6ff,0),rgb(0xc6f6ff,0),rgb(0xc6f6ff,198),rgb(0xc6f6ff,198));
    drawCampus(*this,cam);
    drawMetro(*this,cam);
    auto old=dl->Flags;
    dl->Flags&=~ImDrawListFlags_AntiAliasedFill;
    dl->AddRectFilledMultiColor(pos(-dx,v+11),pos(1600+dx,v+162),
        rgb(0x73b89d),rgb(0x73b89d),rgb(0x73ae25),rgb(0x73ae25));
    dl->AddRectFilled(pos(-dx,v+162),pos(1600+dx,902+dy),rgb(0x486988));
    // Split the ground mesh in depth so affine UV interpolation also works
    // in SDL's software backend. Road furniture uses this same projection.
    auto plane=[&](float l,float r,float n,float f,ImU32 color) {
        dl->AddQuadFilled(project(l,0,n),project(l,0,f),project(r,0,f),project(r,0,n),color);
    };
    plane(-7.5f,7.5f,.7f,220,rgb(0x677e9b));
    float start=std::max(.52f,cam.height*cam.focal/(930+dy-cam.skyline)*.78f);
    auto material=ImTextureID(uintptr_t(asphalt(*this)));
    constexpr float tile=6;
    float phase=float(std::fmod(game.distance,tile));
    for(int k=0;k<=10;k++) {
        float base=k*tile-phase;
        if(base+tile<=start) continue;
        int n=k<3?12:k<6?4:2;
        int across=k<3?6:3;
        for(int j=0;j<n;j++) {
            float zn=std::max(start,base+j*tile/n),zf=base+(j+1)*tile/n;
            if(zf<=zn) continue;
            float yn=(zn-base)/tile,yf=(zf-base)/tile;
            for(int i=0;i<across;i++) {
                float u=float(i)/across, b=float(i+1)/across;
                float l=14*u-7, r=14*b-7;
                dl->AddImageQuad(material,project(l,0,zn),project(l,0,zf),project(r,0,zf),project(r,0,zn),
                                 {u,yn},{u,yf},{b,yf},{b,yn});
            }
        }
    }
    dl->AddRectFilledMultiColor(pos(-dx,v+13),pos(1600+dx,v+230),
        rgb(0xbedffd,159),rgb(0xbedffd,159),rgb(0x688aca,0),rgb(0x688aca,0));
    dl->AddRectFilledMultiColor(pos(-dx,v+94),pos(1600+dx,900+dy),
        rgb(0x102440,0),rgb(0x102440,0),rgb(0x001234,162),rgb(0x081d3b,135));
    dl->Flags=old;
    for(float s:{-1.f,1.f}) {
        for(int k=0;k<23;k++) {
            float f=k*tile-phase+2.5f;
            if(f<=start) continue;
            float near=std::max(f-2.5f,start),x=s*laneWidth*.5f;
            plane(x-.067f,x+.067f,near,f,rgb(0xf3f9ff,int(235-125*ease(f/95))));
        }
        plane(6.42f*s,6.5f*s,start,130,rgb(0xffe18b));
        plane(6.47f*s,6.49f*s,start,110,rgb(0xfffce1));
        for(int i=0;i<4;i++)
            plane((6.65f-.16f*i)*s,6.98f*s,start,65,rgb(0x10234a,23));
    }
    // Soft sunlight cast through the canopies on the fast-moving shoulders.
    auto shade=ImTextureID(uintptr_t(tex("aura")));
    for(int i=0;i<6;i++) {
        float z=i*9.0f+6.f-float(std::fmod(game.distance,9.0));
        if(z<.3f) continue;
        for(int s:{-1,1}) {
            float near=std::max(z-2.6f,start);
            if(z+3<=near) continue;
            float from=6.94f*s,to=s>0?4.05f:-1.9f;
            dl->AddImageQuad(shade,project(from,0,near),project(from,0,z+3),project(to,0,z+4),project(to,0,near+1),
                             {.5f,0},{.5f,1},{1,1},{1,0},rgb(0x061838,114));
        }
    }
}

void drawRails(App& a,const Camera& cam) {
    ImDrawList* dl=a.dl;
    auto old=dl->Flags;
    dl->Flags&=~ImDrawListFlags_AntiAliasedFill;
    constexpr float segment=2.75f;
    float phase=float(std::fmod(a.game.distance,2*segment));
    for(float side:{-1.f,1.f}) {
        auto p=[&](float x,float y,float z) {
            auto q=cam.project(x*side,y,z);return a.pos(q.x,q.y);
        };
        auto strip=[&](float x,float y,float u,float h,float n,float f,ImU32 color) {
            dl->AddQuadFilled(p(x,y,n),p(u,h,n),p(u,h,f),p(x,y,f),color);
        };
        strip(6.57f,0,7.36f,0,.65f,188,rgb(0x2a4261));
        strip(7.15f,0,7.20f,.55f,.65f,188,rgb(0x223b71));
        for(int i=60;i>=0;--i) {
            float z=i*segment-phase;
            float near=std::max(.65f,z),far=z+segment;
            if(far<=near) continue;
            auto check=cam.project(6.55f*side,0,far);
            if(check.x< -a.ox/a.scale-40 || check.x>1640+a.ox/a.scale) break;
            bool blue=i%2;
            // Separate bevels along the kerb, wall foot, dark recesses and cap.
            for(float t:{0.f,1.f}) {
                float n=std::max(.65f,z+t*segment*.5f),f=z+(t+1)*segment*.5f;
                if(f>n) {
                    strip(6.61f,.012f,6.74f,.065f,n,f,t?rgb(0x0366e9):rgb(0xc1d6ec));
                    strip(6.74f,.065f,7.16f,.065f,n,f,t?rgb(0x3288ff):rgb(0xf9fdff));
                }
            }
            strip(7.15f,.065f,7.17f,.148f,near,far,blue?rgb(0x052985):rgb(0x7288ad));
            strip(7.17f,.148f,7.2f,.541f,near,far,blue?rgb(0x064fd2):rgb(0xdbe9ff));
            strip(7.2f,.541f,7.245f,.603f,near,far,blue?rgb(0x3a9fff):white);
            strip(7.245f,.603f,7.56f,.603f,near,far,blue?rgb(0x70ddff):rgb(0xf3faff));
            if(z>1 && z<60) {
                strip(7.17f,.11f,7.19f,.55f,z,z+.021f,rgb(0x133161,147));
                strip(7.185f,.45f,7.2f,.54f,z+.022f,far,rgb(0xb6f3ff,43));
                if(blue) for(int j=-1;j<=1;++j) {
                    float l=z+1.2f+j*.36f;
                    for(int h:{-1,1}) {
                        auto c=p(7.17f,.34f,l+.19f),d=p(7.17f,.34f,l+.37f);
                        dl->AddQuadFilled(c,d,p(7.17f,.34f+h*.151f,l+.18f),p(7.17f,.34f+h*.151f,l),rgb(0x65faff));
                    }
                }
            }
        }
    }
    dl->Flags=old;
}
