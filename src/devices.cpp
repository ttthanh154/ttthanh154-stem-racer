#include "devices.h"
#include <cstdint>
#include <utility>

void Audio::waitForMix() {
    if(worker) SDL_WaitThread(worker,nullptr);
    worker=nullptr;
}

void Audio::close() {
    waitForMix();
    std::vector<float>().swap(victory);
    if(stream) SDL_DestroyAudioStream(stream);
    if(initialized) SDL_QuitSubSystem(SDL_INIT_AUDIO);
    stream=nullptr;
    initialized=false;
}

void Audio::stop() {
    if(stream) SDL_ClearAudioStream(stream);
}

namespace {
// Oscillators use cycles, with linear interpolation to keep the brass and
// engine smooth during pitch bends. No per-sample transcendental functions.
struct Waves {
    static constexpr int n=4096;
    using Table=std::array<float,n+1>;
    Table sine{},horn{},trumpet{};
    Waves() {
        for(int i=0;i<n;i++) sine[i]=std::sin(6.2831853f*i/n);
        for(int i=0;i<n;i++) {
            auto partial=[&](int k){return sine[(k*i)%n];};
            horn[i]=partial(1)+.47f*partial(2)+.31f*partial(3)+.13f*partial(4)+.06f*partial(5);
            trumpet[i]=horn[i]+.17f*partial(3)+.26f*partial(4)+.23f*partial(5)+.19f*partial(6)
                +.13f*partial(7)+.11f*partial(8)+.065f*partial(10)+.038f*partial(12);
        }
    }
    static float at(const Table& data,float cycles) {
        float p=cycles*n;
        int i=int(p);
        float u=p-i;
        i&=n-1;
        return data[i]+(data[i+1]-data[i])*u;
    }
    float operator()(float phase) const {return at(sine,phase);}
};

struct Stadium {
    static constexpr int rate=Audio::rate, frames=rate*69/10;
    std::vector<float> pcm=std::vector<float>(frames*2);
    Waves wave;
    uint32_t seed=1049;
    float noise(){seed=seed*1664525u+1013904223u; return float(seed>>8)/8388608.f-1;}
    static float unit(float x){return std::clamp(x,0.f,1.f);}
    template<class F>
    void layer(float start,float duration,float pan,float gain,F sample) {
        int first=int(start*rate),count=std::min(int(duration*rate),frames-first);
        float left=gain*(1-pan),right=gain*(1+pan);
        for(int i=0;i<count;i++) {
            float t=float(i)/rate,u=t/duration;
            float v=sample(t,u)*unit(t*500)*unit((duration-t)*60);
            pcm[2*(first+i)]+=left*v;
            pcm[2*(first+i)+1]+=right*v;
        }
    }
    void sprint() {
        // A pair of electric motors, a gear change and the passing air.
        for(float side:{-1.f,1.f}) {
            float phase=0,wind=0,low=0;
            layer(0,2.27f,.48f*side,.087f,[&](float t,float){
                float pitch=85+100*t-42*unit((t-.81f)*12)-190*unit((t-1.65f)*3.4f);
                phase+=pitch*(1+.004f*side)/rate;
                float motor=wave(phase)+.45f*wave(2*phase)+.21f*wave(3*phase)+.19f*wave(5*phase);
                float air=unit(t*.58f);
                wind+=(.08f+air*.26f)*(noise()-wind);
                low+=.043f*(wind-low);
                float level=unit(t*9)*unit((2.23f-t)*2);
                return level*((.59f+.37f*air)*motor+(.72f+2*air)*(wind-low));
            });
            float air=0;
            layer(1.16f,.94f,.72f*side,.24f,[&](float t,float){
                float q=(t-.47f-.045f*side)*7;
                float level=1/(1+q*q);
                air+=(.08f+.44f*level)*(noise()-air);
                return level*air;
            });
        }
    }
    void audience() {
        for(float side:{-.76f,.76f}) {
            // Diffuse crowd behind the individual shouts. Two bands of
            // correlated noise around the vowel formants, with slow swells.
            float low=0,mid=0,high=0;
            layer(1.23f,5.67f,side,.22f,[&](float t,float){
                high+=.44f*(noise()-high);
                mid+=.18f*(high-mid);
                low+=.071f*(mid-low);
                float swell=.87f+.08f*wave(1.4f*t)+.05f*wave(2.15f*t+side+1);
                float amp=unit(t*2.3f)*(1-.59f*unit((t-1)*1.2f)+.3f*unit(t-3.8f));
                return (mid-low+.26f*(high-mid))*swell*amp;
            });
        }
        for(int i=0;i<68;i++) {
            float begin=1.62f+(noise()+1)*(i<32?.53f:2.37f);
            float f=339+noise()*113,phase=0,pan=noise()*.86f;
            layer(begin,.69f+noise()*.29f,pan,begin<2.9f?.007f:.004f,[&](float t,float u){
                float arc=wave(.5f*u);
                phase+=f*(.8f+.58f*arc+.025f*wave(7*t))/rate;
                return arc*(wave(phase)+.49f*wave(2*phase)+.22f*wave(3*phase));
            });
        }
        // Foreground cheers rise briefly above the crowd, then fall away.
        for(float start:{1.71f,1.93f,2.38f,5.73f}) {
            float pitch=394+noise()*72,phase=0,pan=noise()*.83f;
            layer(start,.63f,pan,.024f,[&](float t,float u){
                float rise=unit(t*6);
                phase+=pitch*(.84f+.96f*rise-.49f*u+.012f*wave(12*t))/rate;
                return wave(.5f*u)*(wave(phase)+.19f*wave(2*phase));
            });
        }
        // Pairs of hand impacts with a short, resonant palm sound.
        for(int i=0;i<670;i++) {
            float start=1.66f+(noise()+1)*(i<210?.65f:2.52f);
            float f=1080+noise()*350,lp=0,pan=.97f*noise();
            float gain=(start<3?.091f:.053f)*(.63f+.34f*noise());
            layer(start,.067f+.018f*noise(),pan,gain,[&](float t,float u){
                lp+=.45f*(noise()-lp);
                float d=1-u;
                return d*d*d*d*(lp+.23f*wave(f*t))*(1-.48f*wave(t*69));
            });
        }
    }
    void brass(float start,float duration,int midi,float gain,float pan,bool lead) {
        float freq=440*std::exp2((midi-69)/12.f),phase=0;
        float vibrato=noise()+1;
        layer(start,duration,pan,gain,[&](float t,float u){
            float onset=unit(t*28);
            float flutter=.0036f*wave(5.3f*t+vibrato)*unit(t*3);
            phase+=freq*(.966f+.034f*onset+flutter+.0019f*pan)/rate;
            float attack=unit(t*48),hold=1-.26f*unit(t*10)+.12f*u;
            float body=Waves::at(lead?wave.trumpet:wave.horn,phase);
            float brilliance=lead?.77f:.67f;
            return attack*hold*unit((duration-t)*10)*(wave(phase)+brilliance*(body-wave(phase)));
        });
    }
    void drum(float start,float amount,bool snare=false) {
        float phase=0,lp=0;
        layer(start,snare?.15f:.44f,snare?.19f:0,amount,[&](float t,float u){
            float fall=1-u;
            float n=noise();
            lp+=.34f*(n-lp);
            phase+=((snare?173:68)+98/(1+75*t))/rate;
            if(snare)return fall*fall*fall*(n-.68f*lp+.34f*wave(phase));
            return fall*fall*(wave(phase)+.24f*wave(2*phase)+.41f*n*unit(1-60*t));
        });
    }
    void burst(float start,float pan,float amount) {
        // A distant report followed by sparks at different positions.
        float lp=0;
        layer(start,.57f,pan,amount,[&](float t,float u){
            lp+=.061f*(noise()-lp);
            return (4*lp+1.8f*noise()*unit(1-t*21))*(1-u)*(1-u);
        });
        for(int k=0;k<48;k++) {
            float t=.325f+.29f*noise(),side=pan*.76f+.23f*noise();
            layer(start+t,.04f,side,amount*.45f,[&](float,float u){return noise()*(1-u)*(1-u);});
        }
    }
    void fanfare() {
        constexpr float podium=2.95f,beat=.4f;
        auto when=[](float b){return podium+b*beat;};
        // D major, 150 BPM. Trumpets in unison over two horns and trombone.
        struct Note {float offset,length;int key;};
        for(auto n:{Note{0,.72f,69},Note{.75f,.24f,74},Note{1,.45f,74},Note{1.5f,.49f,78},
                    Note{2,.74f,71},Note{2.75f,.24f,69},Note{3,.44f,71},Note{3.5f,.49f,74},
                    Note{4,.94f,76},Note{5,.49f,74},Note{5.5f,.51f,73},Note{6,.24f,74},
                    Note{6.25f,.24f,76},Note{6.5f,.43f,69},Note{7,2.19f,74}}) {
            float start=when(n.offset),held=beat*n.length+.055f;
            brass(start,held,n.key,.107f,-.27f,true);
            brass(start+.011f,held,n.key,.074f,.36f,true);
        }
        struct Chord {float offset,length;int bass,low,high;};
        for(auto c:{Chord{0,1.88f,38,62,66},Chord{2,1.87f,43,59,62},Chord{4,1.37f,40,59,67},
                    Chord{5.5f,1.39f,45,61,67},Chord{7,2.15f,38,66,69}}) {
            float start=when(c.offset),held=c.length*beat+.07f;
            brass(start,held,c.bass,.139f,0,false);
            brass(start,held,c.bass+12,.072f,.35f,false);
            brass(start+.008f,held,c.low,.076f,-.53f,false);
            brass(start+.013f,held,c.high,.076f,.46f,false);
            drum(start,.24f);
        }
        for(int i=0;i<9;i++)drum(2.49f+.05f*i,.03f+.011f*i,true);
        for(float b:{1.f,1.5f,3.f,3.5f,5.f,6.f,6.25f,6.5f,6.75f})drum(when(b),.134f,true);
        for(float b:{0.f,4.f,7.f}) {
            float prev=0;
            layer(when(b),1.15f,-.33f,.064f,[&](float,float u){
                float sample=noise(),v=sample-prev;
                prev=sample;
                return v*(1-u)*(1-u);
            });
        }
        burst(3.44f,-.64f,.12f);
        burst(4.92f,.58f,.12f);
        burst(5.77f,-.36f,.16f);
        burst(6.18f,.72f,.11f);
    }
    void mix() {
        sprint();
        audience();
        fanfare();
        // Short cross-channel stadium reflections, then one gain for both
        // channels so quiet details survive and the stereo field stays put.
        float peak=.01f;
        for(int i=0;i<frames;i++) {
            float fade=unit((frames-i)/(.65f*rate));
            for(int channel=0;channel<2;channel++) {
                int k=2*i+channel;
                if(i>3571)pcm[k]+=.19f*pcm[(k-4374)^1]+.16f*pcm[k-7142];
                // Gently roll off the upper octave of noise transients.
                if(i)pcm[k]=.68f*pcm[k]+.32f*pcm[k-2];
                pcm[k]*=fade;
                peak=std::max(peak,std::abs(pcm[k]));
            }
        }
        for(auto& s:pcm)s*=.89f/peak;
    }
};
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
        case Sound::Victory: {
            Stadium scene;
            scene.mix();
            return std::move(scene.pcm);
        }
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
        case Sound::Count:
            // Short D5 signal with a mechanical relay click. Leave the
            // rest of each second clear before the next red light.
            rush(0,.048f,.20f,0,.76f);
            clip(0,.225f,0,[](float t,float u){
                float p=6.2831853f*587.33f*t;
                float env=std::min(1.f,4*(1-u));
                return .192f*env*(std::sin(p)+.18f*std::sin(2*p)+.11f*std::sin(3*p));
            });
            bell(.014f,1174.66f,.336f,.097f);
            break;
        case Sound::Go:
            // The green light answers one octave higher. Twin drives
            // spin up from idle with a staggered gear change.
            bell(0,1174.66f,.86f,.224f,-.10f);
            bell(.037f,1760,.63f,.082f,.19f);
            motor(0,.56f,54,148,.146f,-.26f);
            motor(.013f,.59f,56,151,.138f,.26f);
            motor(.34f,.79f,106,233,.156f,0);
            rush(.09f,.93f,.258f,-.48f,.22f);
            rush(.15f,.97f,.226f,.48f,.31f);
            break;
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
    // Render the long finish cue during play, once per round. The worker
    // only owns the staging vector. SDL playback stays on the main thread.
    if(!worker && (cue==Sound::Count || cue==Sound::Go || cue==Sound::Right || cue==Sound::Wrong)) {
        worker=SDL_CreateThread([](void* data) -> int {
            auto& self=*static_cast<Audio*>(data);
            try { self.victory=Audio::synth(Sound::Victory); }
            catch(...) { return -1; }
            return 0;
        },"Victory mix",this);
    }
    std::vector<float> pcm;
    if(cue==Sound::Victory) {
        waitForMix();
        pcm.swap(victory);
    }
    if(pcm.empty())pcm=synth(cue,lane);
    stop();
    SDL_PutAudioStreamData(stream,pcm.data(),int(pcm.size()*sizeof(float)));
}
