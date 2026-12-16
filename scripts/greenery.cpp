// Offline foliage authoring. Run from the project root (C++20 and ImageMagick).
// g++ -O3 -std=c++20 scripts/greenery.cpp -o /tmp/greenery
// for n in tree tree2 hedge; do /tmp/greenery "$n" | convert pam:- -strip "assets/art/$n.png"; done
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <random>
#include <vector>
#include <string>
using std::vector;
using std::min;
using std::max;
const float tau = 6.28318531f;
std::mt19937 randGen(365);
float rnd(float lo=0, float hi=1) {return lo+(hi-lo)*float(randGen()>>8)/16777216.f;}
float clamp(float f) {return std::clamp(f,0.f,1.f);}
struct V {
    float x=0,y=0,z=0;
    V operator +(V o)const{return {x+o.x,y+o.y,z+o.z};}
    V operator -(V o)const{return {x-o.x,y-o.y,z-o.z};}
    V operator *(V o)const{return {x*o.x,y*o.y,z*o.z};}
    V operator *(float k)const{return {x*k,y*k,z*k};}
    float dot(V o)const{return x*o.x+y*o.y+z*o.z;}
    V cross(V o)const{return {y*o.z-z*o.y,z*o.x-x*o.z,x*o.y-y*o.x};}
    V norm()const{return (*this)*(1.f/sqrtf(max(.00000001f,dot(*this))));}
    static V rgb(unsigned h){return {float(h>>16),float((h>>8)&255),float(h&255)};}
};
V mix(V a,V b,float t){return a+(b-a)*clamp(t);}
V radial(float a,float z){float r=sqrtf(1-z*z);return {r*cosf(a),r*sinf(a),z};}
V randomDir(){
    float z=rnd(-1,1);
    return radial(rnd(0,tau),z);
}
const V up{0,1,0},eye{0,0,1},sun=V{-0.7f,0.85f,0.32f}.norm(),halfway=(sun+eye).norm();
struct Vertex{V p,shade,light;};
struct Facet{Vertex a,b,c;};
vector<Facet> facets;
void face(Vertex a,Vertex b,Vertex c){facets.push_back({a,b,c});}
void quad(Vertex a,Vertex b,Vertex c,Vertex d){face(a,b,c);face(c,d,a);}

// Rasterize the same triangles twice with two orthographic cameras. The
// first pass produces the depth map used to soften self-shadows on leaves.
struct Frame {
    int w,h;
    float scale;
    V center,right,top,axis;
    vector<float> depth;
    Frame(int w,int h,float s,V c,V forward):w(w),h(h),scale(s),center(c),
        right(up.cross(forward).norm()),top(forward.cross(right)),axis(forward),depth(w*h,-1e7f){}
    V project(V p)const{
        V d=p-center;
        return {w*.5f+scale*d.dot(right),h*.5f-scale*d.dot(top),scale*d.dot(axis)};
    }
    template<class Fn> void raster(Fn accept){
        for(auto& f:facets) {
            V a=project(f.a.p),b=project(f.b.p),c=project(f.c.p);
            int x0=max(0,(int)ceilf(min({a.x,b.x,c.x}))), x1=min(w-1,(int)max({a.x,b.x,c.x}));
            int y0=max(0,(int)ceilf(min({a.y,b.y,c.y}))), y1=min(h-1,(int)max({a.y,b.y,c.y}));
            V u=b-a,v=c-a;
            float area=u.x*v.y-v.x*u.y;
            if(fabsf(area)<1e-6f)continue;
            float ux=v.y/area,uy=-v.x/area,vx=-u.y/area,vy=u.x/area;
            for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){
                float l=ux*(x-a.x)+uy*(y-a.y),m=vx*(x-a.x)+vy*(y-a.y);
                if(l<0||m<0||l+m>1) continue;
                auto z=a.z+u.z*l+v.z*m;
                auto id=y*w+x;
                if(z<=depth[id])continue;
                depth[id]=z;
                accept(id,f,l,m);
            }
        }
    }
    float lit(V p) const {
        V u=project(p);
        int x=int(u.x+.5f),y=int(u.y+.5f);
        if(x<4||x+4>=w||y<4||y+4>=h)return 1;
        int sum=0;
        for(int j=-2;j<=2;j++)for(int i=-2;i<=2;i++)
            sum+=depth[(y+j)*w+x+i]<u.z+6.f;
        return sum/25.f;
    }
};
void render(int w,int h){
    constexpr int aa=3;
    V lo{1e7f,1e7f,1e7f},hi{-1e7f,-1e7f,-1e7f};
    for(auto& f:facets)for(auto p:{f.a.p,f.b.p,f.c.p}){
        lo={min(lo.x,p.x),min(lo.y,p.y),min(lo.z,p.z)};
        hi={max(hi.x,p.x),max(hi.y,p.y),max(hi.z,p.z)};
    }
    V center=(hi+lo)*.5f;
    float s=min((w-4)/(hi.x-lo.x),(h-4)/(hi.y-lo.y));
    center.y=lo.y+(h*.5f-2)/s;  // keep the trunk on the ground
    fprintf(stderr,"Shape %.1f x %.1f, %zu triangles, occupies %.1f x %.1f\n",hi.x-lo.x,hi.y-lo.y,facets.size(),(hi.x-lo.x)*s,(hi.y-lo.y)*s);
    Frame shadows(2560,2560,2.7f,center,sun),image(w*aa,h*aa,s*aa,center,eye);
    shadows.raster([](int,const Facet&,float,float){});
    vector<V> result(image.w*image.h);
    image.raster([&](int id,const Facet& f,float l,float m){
        auto interp=[&](V a,V b,V c){return a+(b-a)*l+(c-a)*m;};
        const auto& [a,b,c]=f;
        float lighting=shadows.lit(interp(a.p,b.p,c.p));
        result[id]=mix(interp(a.shade,b.shade,c.shade),interp(a.light,b.light,c.light),lighting);
    });
    printf("P7\nWIDTH %d\nHEIGHT %d\nDEPTH 4\nMAXVAL 255\nTUPLTYPE RGB_ALPHA\nENDHDR\n",w,h);
    for(int y=0;y<h;y++)for(int x=0;x<w;x++){
        V sum;
        int n=0;
        for(int j=0;j<aa;j++)for(int i=0;i<aa;i++){
            int id=(y*aa+j)*image.w+x*aa+i;
            float z=image.depth[id];
            if(z<-1e6f)continue;
            // Local contact shade where two groups of leaves meet.
            float occ=0;
            for(int k=1;k<=16;k++){
                float a=k*2.39996f,d=k*2.f;
                int xx=int(x*aa+i+cosf(a)*d+.5f),yy=int(y*aa+j+sinf(a)*d+.5f);
                if(xx<0||xx>=image.w||yy<0||yy>=image.h) continue;
                float dz=image.depth[yy*image.w+xx]-z;
                occ+=clamp(dz/d-.28f)*clamp(2-dz/100);
            }
            sum=sum+result[id]*(1-.024f*occ);
            ++n;
        }
        // Carry unassociated edge colors through a transparent texel. This
        // prevents dark fringes under bilinear filtering on a bright sky.
        if(!n)for(int j=-1;j<=1&&sum.x==0;j++)for(int i=-1;i<=1;i++) {
            int xx=(x+i)*aa+aa/2,yy=(y+j)*aa+aa/2;
            if(xx<0||xx>=image.w||yy<0||yy>=image.h)continue;
            int id=yy*image.w+xx;
            if(image.depth[id]>=-1e6f){sum=result[id];break;}
        }
        for(float f:{sum.x,sum.y,sum.z})putchar(int(std::clamp(f/max(n,1)+.5f,0.f,255.f)));
        putchar((255*n+aa*aa/2)/(aa*aa));
    }
}

// The leaves are folded at the vein. Each rosette grows from a common stem.
void leaf(V root,V heading,V wdir,float size,float span,V cluster,float tint,bool flower=false) {
    V forward=heading.norm(),across=forward.cross(wdir).cross(forward).norm();
    V normal=forward.cross(across);
    if(normal.z<0)normal=normal*(-1);
    Vertex prev[3];
    for(int i=0;i<=5;i++){
        float t=i*.2f,sw=powf(max(0.f,sinf(t*3.14159265f)),flower?.45f:.73f)*(flower?.8f+t*.5f:1.f);
        Vertex row[3];
        for(int j=0;j<3;j++){
            float u=float(j-1);
            V n=(normal+across*(u*.4f)+forward*(.48f*t-.23f)).norm();
            V pos=root+(forward*t+across*(span*u*sw)+normal*(sw*(j==1?.085f:.036f)) - up*(flower?0.f:.28f*t*t))*size;
            float light=clamp(.28f+.52f*n.dot(sun)+.31f*cluster.dot(sun));
            float spec=powf(clamp(n.dot(halfway)),12.f);
            float stem=flower?.96f+.08f*t:.76f+.24f*t;
            V shade,lit;
            if(flower){
                shade=mix(V::rgb(0xec5902),V::rgb(0xffac0a),.71f*t+.3f*tint);
                lit=mix(V::rgb(0xff7602),V::rgb(0xfffd26),.58f*t+.21f*light+.35f*tint)+V{23,15,70}*spec;
            }else{
                float wrap=.5f+.5f*cluster.dot(sun);
                shade=mix(V::rgb(0x05423a),V::rgb(0x77c71a),.03f+.44f*wrap+.28f*tint+.24f*light);
                lit=mix(V::rgb(0x249118),V::rgb(0xe2ff1c),.56f*light+.36f*tint+.21f*wrap)+V{80,57,107}*spec;
            }
            row[j]={pos,shade*(stem*(j==1?1.04f:.98f)),lit*(stem*(j==1?1.035f:1.f))};
        }
        if(i>0)for(int j=0;j<2;j++)quad(prev[j],prev[j+1],row[j+1],row[j]);
        std::copy_n(row,3,prev);
    }
}

// A Fibonacci lattice on each ellipsoid avoids rows of repeated leaves.
void tuft(V p,V r,float size,float tint){
    int count=std::max(36,int(10.6f*r.x*r.y/(size*size)));
    for(int k=0;k<count;k++) {
        auto d=radial(2.39996f*k,1.f-2*(k+.5f)/count);
        V root=p+r*d*rnd(.83f,.99f);
        V u=d.cross(up).norm(),v=d.cross(u);
        float a=rnd(0,tau),s=rnd(.8f,1.15f)*size;
        float col=tint+rnd(-.18f,.19f);
        for(int j=0;j<6;j++){
            float b=a+j*tau/6;
            V out=u*cosf(b)+v*sinf(b);
            float rise=rnd(.44f,.76f);
            V dir=(out*rnd(.5f,1.15f)+d*rise+V{0,0,.06f}).norm();
            float tone=col+rnd(-.15f,.17f),width=rnd(.237f,.34f),length=rnd(.72f,1.28f)*s;
            leaf(root,dir,out.cross(d)+randomDir()*.34f,length,width,d,tone);
        }
    }
}

// Sweep the gently fluted bark along a Catmull-Rom spline.
struct Knot{V p;float size;};
void branch(const vector<Knot>& path){
    const int N=36;
    vector<Vertex> prev(N),cur(N);
    for(int k=0;k<int(path.size()-1);k++) {
        auto a=path[max(k-1,0)],b=path[k],c=path[k+1],d=path[min(k+2,int(path.size()-1))];
        V u=(c.p-a.p)*.5f,v=(d.p-b.p)*.5f;
        for(int j=0;j<=7;j++){
            if(k>0&&!j)continue;
            float t=j/7.f,m=t*t*(3-2*t);
            V p=b.p+(c.p-b.p)*m+u*(t*(1-t)*(1-t))+v*(t*t*(t-1));
            V f=((c.p-b.p)*(6*t-6*t*t)+u*(3*t*t-4*t+1)+v*(3*t*t-2*t)).norm();
            V right=f.cross(eye).norm(),front=right.cross(f);
            for(int i=0;i<N;i++){
                float h=k+t;
                float angle=tau*i/N+.21f*sinf(.95f*h)+.22f*h;
                V n=right*cosf(angle)+front*sinf(angle);
                float ridge=cosf(7*i*tau/N+.6f*sinf(h*3+angle))+sinf(14*angle-h)*.35f;
                float vein=powf(clamp(cosf(9*i*tau/N+.75f*sinf(h*4+angle))),7.f)*sinf(h*1.7f);
                float r=(b.size+(c.size-b.size)*t)*(1+ridge*.067f);
                float light=clamp(.53f+n.dot(sun)*.48f+.125f*ridge+.18f*vein);
                V shade=mix(V::rgb(0x211835),V::rgb(0xbd7442),light*.83f);
                float rim=clamp(-n.x*.83f-.13f+ridge*.15f)*clamp(3.f-p.y/94.f);
                shade=shade+V{62,47,24}*rim;
                V lit=mix(V::rgb(0x693636),V::rgb(0xf3a660),light);
                V surface=p+n*r;
                surface.y=max(surface.y,0.f);
                cur[i]={surface,shade,lit};
            }
            if(k||j)for(int i=0;i<N;i++)quad(prev[i],prev[(i+1)%N],cur[(i+1)%N],cur[i]);
            cur.swap(prev);
        }
    }
}
void tree(bool tall){
    float offset=tall?76:0;
    for(int i=0;i<7;i++){
        float a=i*tau/7;
        V R{cosf(a),0,sinf(a)};
        branch({{R*78+up*2,1.5f},{R*45+up*8,9},{R*24+up*21,14},{R*9+up*56,16},{R*4+up*88,9}});
    }
    if(tall) branch({{{0,0,0},42},{{-2,29,0},29},{{21,147,-1},23},{{9,249,-1},20},
        {{30,335,2},16},{{15,409,-2},12},{{-8,455,0},8},{{-24,549,3},4}});
    else branch({{{0,0,0},41},{{3,29,0},30},{{-10,113,0},23},{{3,198,0},20},
        {{-31,285,2},16},{{-20,347,20},13},{{22,431,0},11},{{12,494,0},4}});
    for(int i=0;i<(tall?7:9);i++){
        float a=i*2.39996f+(tall?.38f:0);
        V r{cosf(a),0,sinf(a)},p=up*(159+offset+i*15);
        p.x=tall?10+2*i:-3.f*max(i-2,0);
        if(tall)r=r*.88f;
        branch({{p-up*6,9},{p+r*14+up*16,14-i*.46f},{p+r*45+up*46,12},{p+r*98+up*81,8},{p+r*132+up*134,5},{p+r*132+up*164,1}});
        branch({{p+r*49+up*49,5},{p+r*58+up*102,4},{p+r*49+up*177,1}});
        branch({{p+r*97+up*81,6},{p+r*143+up*99,3},{p+r*149+up*138,1}});
    }
    auto clump=[&](float x,float y,float z,float w,float h,float color) {
        float stretch=tall?1.065f:1.016f;
        float xStretch=tall?1.127f:1.f;
        tuft({x*xStretch,offset+271+(y-271)*stretch,z},{w*xStretch,h*stretch,w*.94f},25,color+(tall?.26f:-.08f));
    };
    clump(-109,369,-40,103,103,.43f);
    clump(85,363,-40,117,110,.34f);
    clump(-21,469,-12,148,110,.54f);
    int count=tall?11:10;
    for(int i=0;i<count;i++) {
        float a=i*tau/count;
        float s=tall?.92f:1.f;
        float tone=rnd(.1f,.47f),h=rnd(48,78),w=rnd(64,87);
        clump(151*cosf(a)*s,(tall?356+15*cosf(a):360)+rnd(-32,22),126*sinf(a),w,h,tone);
    }
    for(int i=0;i<7;i++) {
        float a=.56f+i*tau/7;
        float tone=rnd(.21f,.57f),h=rnd(61,81),w=rnd(68,82);
        clump((tall?101:117)*cosf(a),445+rnd(-28,19),106*sinf(a),w,h,tone);
    }
    if(tall){
        clump(-43,509,105,57,53,.48f);
        clump(68,541,47,56,54,.52f);
        clump(25,583,14,66,46,.57f);
    } else {
        clump(-62,506,35,78,62,.71f);
        clump(37,514,62,82,63,.63f);
    }
}
void blossom(V p,float r) {
    V dir=V{rnd(-.44f,.44f),rnd(.24f,.86f),1}.norm();
    V X=dir.cross(up).norm(),Y=dir.cross(X);
    float phase=rnd(0,tau),tint=rnd(.10f,1.12f);
    for(int i=0;i<9;i++){
        float a=phase+i*tau/9;
        V side=X*cosf(a)+Y*sinf(a);
        float length=r*rnd(.91f,1.11f);
        leaf(p,side+dir*rnd(.12f,.46f),dir.cross(side),length,.35f,dir,tint,true);
    }
    for(int i=0;i<6;i++){
        float a=phase+i*tau/6;
        V side=X*cosf(a)+Y*sinf(a);
        leaf(p+dir*(r*.37f),side+dir*.15f,dir.cross(side),r*.27f,.54f,dir,-1.46f,true);
    }
}
void hedge(){
    tuft({-192,91,-49},{99,80,84},24,-.20f);
    tuft({209,91,-26},{68,86,73},23,-.31f);
    tuft({109,116,-50},{90,79,77},25,-.23f);
    tuft({-53,122,-44},{110,86,93},23,-.16f);
    for(int i=0;i<6;i++) {
        float tone=rnd(-.31f,.22f);
        tuft({-253.f+i*99,rnd(44,70),55},{68,62,48},31,tone);
    }
    for(int i=0;i<5;i++){
        V p{-238.f+i*118,rnd(95,168),99};
        tuft(p+V{0,-44,-23},{60,41,43},31,-.05f);
        for(int j=0;j<8;j++) {
            float a=tau*j/8;
            V v{cosf(a)*rnd(24,52),sinf(a)*rnd(21,37),rnd(-18,31)};
            V base=p+v;
            leaf(base-up*33,up,{1,0,0},39,.074f,up,-.21f);
            blossom(base,rnd(13,22));
        }
        blossom(p+V{0,0,48},22);
    }
}
int main(int argc,char** argv){
    std::string name=argc>1?argv[1]:"tree";
    if(name!="tree" && name!="tree2" && name!="hedge"){
        fprintf(stderr,"Usage: %s [tree|tree2|hedge] > output.pam\n",argv[0]);
        return 1;
    }
    if(name=="hedge"){hedge();render(640,260);}
    else {
        bool tall=name=="tree2";
        if(tall)randGen.seed(583);
        tree(tall);
        render(512,tall?736:608);
    }
}
