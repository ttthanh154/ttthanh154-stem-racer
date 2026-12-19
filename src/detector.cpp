#include "identity.h"
#include "detector.h"
#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_loadso.h>
#include <onnxruntime/onnxruntime_c_api.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>

namespace {
constexpr int side=224, pixels=side*side;
constexpr int poseSide=256, posePixels=poseSide*poseSide;
constexpr int count=28*28*2+14*14*2+7*7*6;
struct Point { float x,y; };
struct Sample {int lo,hi; float mix;};

// A sparse luma histogram measures usable contrast, independent of shirt
// colour. Apply one bounded linear stretch to the model inputs only, during
// their existing resizes. Skip normal exposures and nearly uniform frames.
struct Contrast {
    float gain=1, bias=0;
    Contrast(const unsigned char* rgb,int width,int height) {
        int hist[256]{}, n=0;
        int step=std::max(1,std::min(width,height)/80);
        for(int y=step/2;y<height;y+=step) for(int x=step/2;x<width;x+=step) {
            const auto* p=rgb+3*(size_t(y)*width+x);
            ++hist[(p[0]+2*p[1]+p[2])/4];
            ++n;
        }
        int low=0,high=255,tail=n/100;
        while(low<255 && (tail-=hist[low])>=0) ++low;
        tail=n/100;
        while(high>0 && (tail-=hist[high])>=0) --high;
        int range=high-low;
        if(range<12 || range>=170) return;
        gain=std::min(4.f,170.f/range);
        bias=(1.f-gain)*high;
        if(high<180) bias+=(180-high)*std::min(1.f,gain-1.f);
    }
    float operator()(float pixel) const {
        return std::clamp(pixel*gain+bias,0.f,255.f);
    }
};

Sample sample(float p,int size) {
    p=std::clamp(p,0.f,float(size-1));
    int lo=std::min(int(p),size-1);
    return {lo,std::min(lo+1,size-1),p-lo};
}

float sigmoid(float value) {
    return 1.f/(1.f+std::exp(-value));
}

// BlazePose's three SSD feature maps, in input pixels. Several anchor
// sizes share a centre, and all regressions are already in pixel units.
constexpr auto anchors=[] {
    std::array<Point,count> points{};
    int i=0;
    for(int stride:{8,16,32})
        for(int y=stride/2;y<side;y+=stride)
            for(int x=stride/2;x<side;x+=stride)
                for(int n=0;n<(stride==32?6:2);++n)
                    points[i++]={float(x),float(y)};
    return points;
}();

// Keep the whole square, including out-of-frame space. Cropping the ROI
// to visible pixels would stretch the limbs at the edge of a camera view.
struct Region {
    float left=0,top=0,width=0,height=0;

    float cx() const {return left+.5f*width;}
    float cy() const {return top+.5f*height;}

    // Keep small detector fluctuations from moving the landmark sampling
    // grid. Larger steps move the crop immediately. Pixels are always live.
    void stabilize(const Region& old,float dt) {
        auto blend=[dt](float delta,float quiet,float snap) {
            delta=std::abs(delta);
            if(delta<=quiet) return 0.f;
            return std::lerp(dt/(.12f+dt),1.f,std::min(1.f,(delta-quiet)/(snap-quiet)));
        };
        float dx=cx()-old.cx(),dy=cy()-old.cy();
        float x=old.cx()+dx*blend(dx/old.width,.01f,.06f);
        float y=old.cy()+dy*blend(dy/old.height,.01f,.06f);
        float zoom=blend(width/old.width-1,.025f,.12f);
        width=std::lerp(old.width,width,zoom);
        height=std::lerp(old.height,height,zoom);
        left=x-.5f*width;
        top=y-.5f*height;
    }

    void prepare(const unsigned char* rgb,int w,int h,float* out,Contrast contrast) const {
        // The landmark network takes interleaved RGB in [0,1]. The crop
        // stays upright so the joints and the source frame share the same axes.
        Sample columns[poseSide];
        for(int x=0;x<poseSide;++x) {
            float u=left+(x+.5f)*width/poseSide;
            columns[x]=(u>=0 && u<1)?sample(u*w-.5f,w):Sample{-1,-1,0};
        }
        std::fill_n(out,posePixels*3,0.f);
        for(int y=0;y<poseSide;++y) {
            float v=top+(y+.5f)*height/poseSide;
            if(v<0 || v>=1) continue;
            auto row=sample(v*h-.5f,h);
            auto a=rgb+size_t(row.lo)*w*3,b=rgb+size_t(row.hi)*w*3;
            for(int x=0;x<poseSide;++x) {
                auto col=columns[x];
                if(col.lo<0) continue;
                for(int c=0;c<3;++c) {
                    int l=col.lo*3+c,r=col.hi*3+c;
                    float u=a[l]+col.mix*(a[r]-a[l]);
                    float d=b[l]+col.mix*(b[r]-b[l]);
                    out[(y*poseSide+x)*3+c]=contrast(u+row.mix*(d-u))*(1.f/255);
                }
            }
        }
    }

    Detection decode(const float* points,int w,int h) const {
        // BlazePose emits 39 rows of x, y, z, visibility and presence logits.
        auto joint=[&](int index) {
            auto p=points+5*index;
            float x=left+width*p[0]/poseSide, y=top+height*p[1]/poseSide;
            if(!(x>=0 && x<1 && y>=0 && y<1) || !std::isfinite(p[3]+p[4])) return Joint{};
            return Joint{x*w,y*h,sigmoid(std::min(p[3],p[4]))};
        };
        return {{joint(11),joint(13),joint(15)},{joint(12),joint(14),joint(16)},joint(0)};
    }
};

struct Letterbox {
    int w,h,left,top;
    explicit Letterbox(int width,int height) {
        float scale=float(side)/std::max(width,height);
        w=std::clamp(int(std::round(width*scale)),1,side);
        h=std::clamp(int(std::round(height*scale)),1,side);
        left=(side-w)/2;
        top=(side-h)/2;
    }

    // One bilinear resize, colour normalization and HWC -> CHW pass.
    // Letterbox padding is 0 in normalized space, not black.
    void prepare(const unsigned char* rgb,int width,int height,float* out,Contrast contrast) const {
        Sample columns[side];
        for(int x=0;x<w;++x) columns[x]=sample((x+.5f)*width/w-.5f,width);
        std::fill_n(out,pixels*3,0.f);
        for(int y=0;y<h;++y) {
            auto row=sample((y+.5f)*height/h-.5f,height);
            auto a=rgb+size_t(row.lo)*width*3, b=rgb+size_t(row.hi)*width*3;
            for(int x=0;x<w;++x) {
                auto col=columns[x];
                int i=(top+y)*side+left+x;
                for(int c=0;c<3;++c) {
                    int l=col.lo*3+c,r=col.hi*3+c;
                    float upper=a[l]+col.mix*(a[r]-a[l]);
                    float lower=b[l]+col.mix*(b[r]-b[l]);
                    out[i+c*pixels]=contrast(upper+row.mix*(lower-upper))*(2.f/255)-1.f;
                }
            }
        }
    }

    bool decode(const float* scores,const float* boxes,Region& roi,const Region* prior) const {
        // Discard invalid regressions (notably negative-size boxes at a
        // frame edge) before ranking, so they cannot displace a real player.
        auto candidate=[&](int i) {
            if(!(scores[i]>=0.f)) return false;
            const float* p=boxes+12*i;
            return p[2]>0 && p[3]>0 && p[5]>p[1] && std::isfinite(scores[i]);
        };
        // Prefer a reliable detection near the last player's hips over a
        // distant bystander. Allow a large step if no nearby match remains.
        int best=-1,nearby=-1;
        for(int i=0;i<count;++i) {
            if(!candidate(i)) continue;
            if(best<0 || scores[i]>scores[best]) best=i;
            if(!prior || (nearby>=0 && scores[i]<=scores[nearby])) continue;
            const float* p=boxes+i*12;
            float dx=((anchors[i].x+p[4]-left)/w-prior->cx())/prior->width;
            float dy=((anchors[i].y+p[5]-top)/h-prior->cy())/prior->height;
            if(dx*dx+dy*dy<.16f*.16f) nearby=i;
        }
        if(nearby>=0 && sigmoid(scores[nearby])>=.60f) best=nearby;
        if(best<0) return {};
        float confidence=sigmoid(scores[best]);
        if(confidence<.60f) return {};
        const float* peak=boxes+best*12;
        Point face{anchors[best].x+peak[0],anchors[best].y+peak[1]};
        // Merge nearby duplicate anchors of the strongest player. The first
        // four values describe the face, not the player's bounding box.
        float total=0;
        Point hip{};
        float radius=0;
        for(int i=0;i<count;++i) {
            if(!candidate(i)) continue;
            const float* p=boxes+i*12;
            float dx=anchors[i].x+p[0]-face.x,dy=anchors[i].y+p[1]-face.y;
            if(dx*dx+dy*dy>.25f*peak[2]*peak[2]) continue;
            float weight=sigmoid(scores[i]);
            hip.x+=weight*(anchors[i].x+p[4]);
            hip.y+=weight*(anchors[i].y+p[5]);
            radius+=weight*std::hypot(p[6]-p[4],p[7]-p[5]);
            total+=weight;
        }
        if(total<=0) return {};
        float x=hip.x/total-left, y=hip.y/total-top;
        radius/=total;
        if(!std::isfinite(x+y+radius) || radius<5 || radius>side*3) return false;
        // Leave room for fingertips overhead even in a waist-up shot.
        float half=1.26f*radius;
        roi={(x-half)/w,(y-half-.12f*radius)/h,2*half/w,2*half/h};
        return true;
    }
};
} // namespace

struct Detector::State {
    Region previous;
    int lastWidth=0,lastHeight=0;
    std::uint64_t lastStamp=0;
    SDL_SharedObject* library=nullptr;
    const OrtApi* api=nullptr;
    OrtEnv* env=nullptr;
    OrtSessionOptions* options=nullptr;
    OrtSession* session=nullptr;
    OrtMemoryInfo* info=nullptr;
    OrtValue* image=nullptr;
    OrtValue* results[2]{};
    std::array<float,pixels*3> input;
    std::array<float,count> scores;
    std::array<float,count*12> boxes;
    OrtSession* poseSession=nullptr;
    OrtValue* crop=nullptr;
    OrtValue* poseResults[2]{};
    std::array<float,posePixels*3> poseInput;
    std::array<float,1> presence;
    std::array<float,195> landmarks;

    ~State() {
        for(auto* value:poseResults) if(value) api->ReleaseValue(value);
        if(crop) api->ReleaseValue(crop);
        if(poseSession) api->ReleaseSession(poseSession);
        for(auto* value:results) if(value) api->ReleaseValue(value);
        if(image) api->ReleaseValue(image);
        if(info) api->ReleaseMemoryInfo(info);
        if(session) api->ReleaseSession(session);
        if(options) api->ReleaseSessionOptions(options);
        if(env) api->ReleaseEnv(env);
        if(library) SDL_UnloadObject(library);
    }

    bool open(const std::filesystem::path& assets,std::string& error) {
#ifdef _WIN32
        constexpr auto file="onnxruntime.dll";
#else
        constexpr auto file="libonnxruntime.so";
#endif
        const char* base=SDL_GetBasePath();
        if(base) library=SDL_LoadObject((std::string(base)+file).c_str());
        if(!library) {
            error=std::string("Không thể mở ")+file+". "+SDL_GetError();
            return false;
        }
        auto getApi=reinterpret_cast<decltype(&OrtGetApiBase)>(SDL_LoadFunction(library,"OrtGetApiBase"));
        const OrtApiBase* runtime=getApi?getApi():nullptr;
        if(runtime) api=runtime->GetApi(ORT_API_VERSION);
        if(!api) {
            error="Phiên bản ONNX Runtime không tương thích.";
            return false;
        }
        auto ok=[&](OrtStatus* status) {
            if(!status) return true;
            error=api->GetErrorMessage(status);
            api->ReleaseStatus(status);
            return false;
        };
        auto model=assets/"models"/"person_detection_mediapipe_2023mar.onnx";
        auto poseModel=assets/"models"/"pose_estimation_mediapipe_2023mar.onnx";
        if(!ok(api->CreateEnv(ORT_LOGGING_LEVEL_ERROR,GAME_TITLE,&env)) ||
           !ok(api->DisableTelemetryEvents(env)) ||
           !ok(api->CreateSessionOptions(&options)) ||
           !ok(api->SetIntraOpNumThreads(options,2)) ||
           !ok(api->AddSessionConfigEntry(options,"session.intra_op.allow_spinning","0")) ||
           !ok(api->CreateSession(env,model.c_str(),options,&session)) ||
           !ok(api->CreateCpuMemoryInfo(OrtArenaAllocator,OrtMemTypeDefault,&info))) return false;

        // Bind caller-owned input and output storage once for the whole session.
        auto tensor=[&](auto& data,std::initializer_list<int64_t> shape,OrtValue** value) {
            return ok(api->CreateTensorWithDataAsOrtValue(info,data.data(),data.size()*sizeof(float),
                shape.begin(),shape.size(),ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT,value));
        };
        if(!tensor(input,{1,3,side,side},&image) ||
           !tensor(scores,{1,count,1},&results[0]) ||
           !tensor(boxes,{1,count,12},&results[1])) return false;
        return ok(api->CreateSession(env,poseModel.c_str(),options,&poseSession)) &&
               tensor(poseInput,{1,poseSide,poseSide,3},&crop) &&
               tensor(presence,{1,1},&poseResults[0]) &&
               tensor(landmarks,{1,195},&poseResults[1]);
    }

    Detection run(const unsigned char* rgb,int width,int height,std::optional<std::uint64_t> stamp={}) {
        Letterbox frame(width,height);
        Contrast contrast(rgb,width,height);
        frame.prepare(rgb,width,height,input.data(),contrast);
        const OrtValue* images[]={image};
        const char* inputs[]={"input_1:0"};
        const char* outputs[]={"Identity_1:0","Identity:0"};
        if(auto* status=api->Run(session,nullptr,inputs,images,1,outputs,2,results)) {
            api->ReleaseStatus(status);
            return {};
        }
        Region roi;
        bool recent=stamp && width==lastWidth && height==lastHeight &&
                    *stamp>lastStamp && *stamp-lastStamp<350'000'000ULL;
        bool found=frame.decode(scores.data(),boxes.data(),roi,recent?&previous:nullptr);
        if(!found) {
            // Reuse just the crop on a brief detector miss. Infer the pose
            // from current pixels and never renew the timeout on a miss.
            if(!recent || *stamp-lastStamp>200'000'000ULL) return {};
            roi=previous;
        } else if(recent) roi.stabilize(previous,float(*stamp-lastStamp)*1.e-9f);
        if(stamp && found) {
            previous=roi;
            lastWidth=width;
            lastHeight=height;
            lastStamp=*stamp;
        }

        roi.prepare(rgb,width,height,poseInput.data(),contrast);
        const OrtValue* crops[]={crop};
        const char* poseInputs[]={"input_1"};
        const char* poseOutputs[]={"Identity_1","Identity"};
        if(auto* status=api->Run(poseSession,nullptr,poseInputs,crops,1,poseOutputs,2,poseResults)) {
            api->ReleaseStatus(status);
            return {};
        }
        return presence[0]>=.65f?roi.decode(landmarks.data(),width,height):Detection{};
    }
};

Detector::Detector()=default;
Detector::~Detector()=default;

bool Detector::init(const std::filesystem::path& assets,std::string& error) {
    state.reset();
    error.clear();
    auto next=std::make_unique<State>();
    if(!next->open(assets,error)) return false;
    state=std::move(next);
    return true;
}

Detection Detector::detect(const unsigned char* rgb,int width,int height) {
    if(!state || !rgb || width<=0 || height<=0) return {};
    return state->run(rgb,width,height);
}

Detection Detector::track(const unsigned char* rgb,int width,int height,std::uint64_t stamp) {
    if(!state || !rgb || width<=0 || height<=0) return {};
    return state->run(rgb,width,height,stamp);
}
