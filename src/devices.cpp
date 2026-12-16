#include "devices.h"
#include <cstdint>

void Audio::close() {
    if(stream) SDL_DestroyAudioStream(stream);
    if(initialized) SDL_QuitSubSystem(SDL_INIT_AUDIO);
    stream=nullptr;
    initialized=false;
}

// Short, stereo cues. The same deterministic mixer is used for the demo reel.
std::vector<float> Audio::synth(Sound cue,int lane) {
    constexpr float tau=6.2831853f;
    std::vector<float> pcm;
    auto clip=[&](float start,float duration,float pan,auto sample){
        int begin=int(start*rate),frames=int(duration*rate);
        if(int(pcm.size())<2*(begin+frames)) pcm.resize(2*(begin+frames));
        for(int i=0;i<frames;i++){
            float u=float(i)/frames,t=float(i)/rate;
            float value=sample(t,u)*std::min({1.f,t*250.f,(duration-t)*75.f});
            pcm[(begin+i)*2]+=value*(1-pan);
            pcm[(begin+i)*2+1]+=value*(1+pan);
        }
    };
    auto bell=[&](float start,float freq,float len,float vol,float pan=0){
        clip(start,len,pan,[=](float t,float u){
            float phase=tau*freq*t;
            return vol*std::exp(-4.8f*u)*(std::sin(phase)+.3f*std::sin(2.006f*phase)
                +.13f*std::sin(3.97f*phase)*(1-u));
        });
    };
    auto motor=[&](float start,float duration,float from,float to,float vol,float pan){
        float phase=0;
        clip(start,duration,pan,[&](float t,float u){
            phase+=(tau/rate)*(from+(to-from)*u+2*std::sin(46*t));
            float wave=std::sin(phase)+.48f*std::sin(2*phase)+.23f*std::sin(3*phase)+.1f*std::sin(6*phase);
            return wave*vol*std::sin(u*3.1415926f);
        });
    };
    uint32_t seed=1421;
    auto rush=[&](float start,float len,float vol,float pan,float filter){
        float slow=0,fast=0;
        clip(start,len,pan,[&](float,float u){
            seed=1664525*seed+1013904223;
            float sample=(seed>>8)/8388608.f-1.f;
            slow+=.025f*(sample-slow);
            fast+=filter*(1-.65f*u)*(sample-fast);
            return vol*(fast-slow)*std::min(u*14.f,1.f)*(1-u)*(1-u);
        });
    };
    float pan=(lane-1)*.35f;
    if(cue==Sound::Right || cue==Sound::Wrong) {
        motor(0,.41f,73,175,.14f,pan);
        rush(.02f,.46f,.39f,pan,.31f);
        if(lane!=1) motor(.025f,.25f,710,440,.035f,pan);
    }
    switch(cue) {
        case Sound::Select:
            bell(0,830.61f,.082f,.081f);
            bell(.02f,1244.51f,.093f,.057f);
            break;
        case Sound::Right:
            motor(.34f,1.13f,128,328,.1f,pan*.55f);
            rush(.35f,1.44f,.37f,pan,.15f);
            bell(.38f,659.25f,.52f,.21f,-.15f);
            bell(.47f,830.61f,.53f,.21f,.16f);
            bell(.56f,987.77f,.55f,.19f,-.19f);
            bell(.68f,1318.51f,.78f,.23f,.22f);
            bell(.87f,1975.53f,.51f,.067f,-.28f);
            break;
        case Sound::Wrong:
            rush(.56f,.42f,.77f,pan,.89f);
            rush(.565f,1.2f,.61f,pan,.115f);
            motor(.55f,.29f,115,35,.31f,pan);
            motor(.68f,.44f,332,109,.109f,pan);
            bell(.63f,1732,.26f,.12f,pan);
            bell(.69f,1193,.25f,.08f,-pan);
            break;
        case Sound::Timeout:
            motor(0,.36f,395,348,.16f,0);
            motor(.3f,.55f,330,130,.14f,0);break;
        case Sound::Go:
            bell(0,523,.4f,.165f);
            bell(.11f,1046,.48f,.2f);
            motor(.005f,.62f,64,111,.095f,0);break;
        case Sound::Tick:bell(0,895,.13f,.16f);break;
        case Sound::Win:{
            int i=0;
            for(int f:{523,659,784,1047,784,1047,1319,1568}) {
                bell(i*.119f,f,.65f,.2f,(i%2?.13f:-.13f));
                bell(i*.119f,f*.5f,.65f,.12f);
                ++i;
            }
            bell(1.18f,2093,.86f,.14f);break;
        }
        case Sound::Loss:
            bell(0,440,.45f,.21f);bell(.17f,349,.45f,.18f);bell(.32f,293,.58f,.18f);bell(.52f,220,.85f,.16f);break;
    }
    for(auto& sample:pcm) sample=std::clamp(sample,-.92f,.92f);
    return pcm;
}
void Audio::play(Sound cue,int lane) {
    if(!initialized) {
        if(!SDL_InitSubSystem(SDL_INIT_AUDIO)) return;
        initialized=true;
        SDL_AudioSpec spec{SDL_AUDIO_F32,2,rate};
        stream=SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&spec,nullptr,nullptr);
        if(stream) SDL_ResumeAudioStreamDevice(stream);
    }
    if(!stream) return;
    auto pcm=synth(cue,lane);
    SDL_ClearAudioStream(stream);
    SDL_PutAudioStreamData(stream,pcm.data(),int(pcm.size()*sizeof(float)));
}
