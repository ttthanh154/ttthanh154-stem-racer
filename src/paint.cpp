#include "app.h"
#include <cfloat>

void App::line(float x,float y,float u,float v,ImU32 c,float w) {
    dl->AddLine(pos(x,y),pos(u,v),c,w*scale);
}
void App::rect(float x,float y,float w,float h,ImU32 c,float r,ImU32 stroke,float t) {
    if(c) dl->AddRectFilled(pos(x,y),pos(x+w,y+h),c,r*scale);
    if(stroke) dl->AddRect(pos(x,y),pos(x+w,y+h),stroke,r*scale,0,t*scale);
}
void App::circle(float x,float y,float r,ImU32 c,ImU32 stroke,float t) {
    if(c) dl->AddCircleFilled(pos(x,y),r*scale,c,40);
    if(stroke) dl->AddCircle(pos(x,y),r*scale,stroke,40,t*scale);
}
void App::pic(const string& name,float x,float y,float w,float h,ImU32 tint,float angle,float px,float py) {
    auto id=(ImTextureID)(uintptr_t)tex(name);
    if(!angle) {dl->AddImage(id,pos(x,y),pos(x+w,y+h),{0,0},{1,1},tint);return;}
    float s=std::sin(angle),c=std::cos(angle);
    auto turn=[&](float x1,float y1){return pos(px+c*(x1-px)-s*(y1-py), py+s*(x1-px)+c*(y1-py));};
    dl->AddImageQuad(id,turn(x,y),turn(x+w,y),turn(x+w,y+h),turn(x,y+h),{0,0},{1,0},{1,1},{0,1},tint);
}
void App::text(const string& value,float x,float y,float size,ImU32 color,float anchor,bool thick,bool shadow) {
    auto font=thick?heavy:bold;
    auto f=std::round(size*scale);
    auto origin=pos(x,y);
    origin.x=roundf(origin.x-anchor*font->CalcTextSizeA(f,FLT_MAX,0,value.c_str()).x);
    origin.y=roundf(origin.y-f*.52f);
    if(shadow) dl->AddText(font,f,{origin.x,origin.y+std::max(1.f,f*.055f)},rgb(0x010a31,(color>>24)/2),value.c_str());
    dl->AddText(font,f,origin,color,value.c_str());
}
// Fit long custom questions and answers by measuring glyphs, including
// unbroken words. Use a small discrete set of sizes to bound atlas usage.
void App::fit(const string& s,float x,float y,float width,float height,float size,int limit,ImU32 color) {
    std::vector<string> lines;
    const char* end=s.c_str()+s.size();
    for(;;size-=2) {
        float f=std::round(size*scale);
        lines.clear();
        auto cur=s.c_str();
        while(cur<end) {
            auto cut=heavy->CalcWordWrapPosition(f,cur,end,width*scale);
            if(cut<=cur) break;
            lines.emplace_back(cur,cut);
            cur=cut;
            while(cur<end && *cur==' ') ++cur;
        }
        if(size<=14 || (int(lines.size())<=limit && size*lines.size()<=height)) break;
    }
    float step=size*.97f;
    for(int i=0;i<int(lines.size());i++)
        text(lines[i],x,y+step*(i-(lines.size()-1)*.5f),size,color,.5f,true,true);
}
void App::plate(float x,float y,float w,float h,bool focus,float r) {
    rect(x,y+5,w,h,rgb(0x021745,174),r);
    rect(x,y,w,h,focus?rgb(0x1251aa,250):rgb(0x041d52,231),r,focus?rgb(0xe0ffff):rgb(0x53c7ff),2.6);
    rect(x+3,y+3,w-6,h-6,0,r-3,rgb(0x318cfc,132),2);
    line(x+r,y+1,x+w-r,y+1,rgb(0xb1f4ff),2);
    pic("aura",x+w*.25f,y-4,w*.5f,9,rgb(0x92faff,180));
}
bool App::hit(float x,float y,float w,float h) {
    bool inside=mx>=x && mx<x+w && my>=y && my<y+h;
    hovered|=inside;
    return inside;
}
// Chamfer two opposite corners and shade the surface in a single draw call.
void App::cutPanel(float x,float y,float w,float h,float cut,ImU32 top,ImU32 bottom,ImU32 edge) {
    V p[]={pos(x+cut,y),pos(x+w,y),pos(x+w,y+h-cut),pos(x+w-cut,y+h),pos(x,y+h),pos(x,y+cut)};
    int first=dl->VtxBuffer.Size;
    dl->AddConvexPolyFilled(p,6,white);
    for(int i=first;i<dl->VtxBuffer.Size;++i) {
        auto& v=dl->VtxBuffer[i];
        float t=std::clamp((v.pos.y-p[0].y)/(h*scale),0.f,1.f);
        auto blend=[&](int shift) {
            return int(((top>>shift)&255)*(1-t)+((bottom>>shift)&255)*t);
        };
        // Preserve ImGui's antialiased fringe when applying the fill opacity.
        int alpha=blend(24);
        v.col=IM_COL32(blend(0),blend(8),blend(16),((v.col>>24)*alpha+127)/255);
    }
    dl->AddPolyline(p,6,edge,ImDrawFlags_Closed,scale*1.8f);
}
bool App::button(const string& title,float x,float y,float w,float h,bool primary,std::optional<Icon> symbol,bool enabled) {
    bool focus=enabled && hit(x,y,w,h);
    ImU32 ink=!enabled?rgb(0x8494ac):primary?cyan:white;
    float bevel=h*.16f;
    if(primary) {
        cutPanel(x,y,w,h,bevel,rgb(0x57ebff,focus?99:61),rgb(0x0cbcef,focus?77:36),
                 focus?white:rgb(0x7bf3ff,178));
    } else {
        cutPanel(x,y,w,h,bevel,rgb(0xd3ebff,focus?54:22),rgb(0xb3d6ff,focus?36:10),
                 focus?cyan:rgb(0xdaedff,enabled?67:26));
    }
    float size=std::min(30.f,h*.50f);
    if(symbol) {
        float len=heavy->CalcTextSizeA(std::round(size*scale),FLT_MAX,0,title.c_str()).x/scale;
        icon(*symbol,x+(w-len)*.5f-8,y+h*.5f,size*.84f,ink);
    }
    text(title,x+w*.5f+(symbol?17:0),y+h*.5f,size,ink);
    return enabled && focus && clicked;
}
bool App::roundButton(Icon type,float x,float y) {
    bool focus=panel==Panel::None && hit(x-31,y-31,62,62);
    circle(x,y+4,31,rgb(0x041c50,195));
    circle(x,y,31,focus?rgb(0x1677e9):rgb(0x072760,239),focus?white:rgb(0x6fd7ff),2.5);
    circle(x,y,27,0,rgb(0x549aff,110),2);
    icon(type,x,y,29);
    return focus && clicked;
}
void App::icon(Icon id,float x,float y,float size,ImU32 color) {
    float u=size/24.f;
    auto l=[&](float a,float b,float c,float d,float z=2.5f){line(x+a*u,y+b*u,x+c*u,y+d*u,color,z*u);};
    auto r=[&](float a,float b,float w,float h){rect(x+a*u,y+b*u,w*u,h*u,color,1.4f*u);};
    auto v=[&](float a,float b){return pos(x+a*u,y+b*u);};
    auto arc=[&](float radius,float start,float end){
        dl->PathArcTo(pos(x,y),radius*u*scale,start,end,24);
        dl->PathStroke(color,0,2.4f*u*scale);
    };
    switch(id) {
        case Icon::X: l(-7,-7,7,7);l(7,-7,-7,7);break;
        case Icon::Pause:r(-7,-9,5,18);r(2,-9,5,18);break;
        case Icon::Next:dl->AddTriangleFilled(v(-6,-9),v(10,0),v(-6,9),color);break;
        case Icon::Volume:case Icon::Mute:
            r(-11,-4,6,8);dl->AddQuadFilled(v(-7,-4),v(0,-10),v(0,10),v(-7,4),color);
            if(id==Icon::Mute){l(4,-4,11,4);l(4,4,11,-4);}
            else {arc(5,-.9f,.9f);arc(10,-.8f,.8f);}break;
        case Icon::File:
            rect(x-9*u,y-9*u,18*u,20*u,0,3*u,color,2*u);r(-5,-11,10,5);
            l(-5,-1,5,-1,2);l(-5,4,2,4,2);break;
        case Icon::Left:case Icon::Right:case Icon::Up:case Icon::Down:{
            bool horizontal=id==Icon::Left || id==Icon::Right;
            float dx=horizontal?(id==Icon::Left?-1.f:1.f):0;
            float dy=horizontal?0:(id==Icon::Up?-1.f:1.f);
            l(dx*-9,dy*-9,dx*9,dy*9,3.6f);
            for(int i:{-1,1}) l(dx*10,dy*10,dx*2+dy*i*8,dy*2+dx*i*8,3.6f);
            break;
        }
        case Icon::Full:
            for(int i:{-1,1}) for(int j:{-1,1}) {l(i*9,j*10,i*9,j*4);l(i*9,j*9,i*4,j*9);}break;
        case Icon::Check:l(-9,-1,-3,6,3);l(-4,6,9,-7,3);break;
        case Icon::Plus:l(0,-9,0,9);l(-9,0,9,0);break;
        case Icon::Bin:r(-9,-8,18,2);r(-4,-11,8,3);l(-7,-5,-6,9);l(7,-5,6,9);l(-7,9,7,9);l(0,-3,0,6);break;
        case Icon::Arrow:l(-3,-6,3,0);l(3,0,-3,6);break;
        case Icon::Restart:arc(9,-2.5f,2.7f);l(-8,-11,-8,-4);l(-9,-4,-1,-4);break;
        default:break;
    }
}
