#include "camera.h"
#include <numeric>
#include <random>

void DrawHistory::record(const std::vector<int>& order,int shown) {
    if(!total || shown<=0 || shown>int(order.size())) return;
    previous.assign(order.begin(),order.begin()+shown);
    for(int index:previous) {
        cycle.push_back(index);
        if(int(cycle.size())==total) cycle.clear();
    }
}

void Race::start(const Deck& deck, Options opt, const DrawHistory& history) {
    if(deck.empty()) return;
    *this = Race{};
    int total=int(deck.size()), n=roundSize(opt.count,total);
    if(opt.shuffle) {
        static thread_local std::mt19937 rng(std::random_device{}());
        source.resize(total);
        std::iota(source.begin(),source.end(),0);
        std::shuffle(source.begin(),source.end(),rng);
        if(history.total==total && !history.previous.empty()) {
            // Preserve randomness within each group. Exhaust unseen questions
            // first, then fill a partial final round from earlier rounds.
            std::vector<int> rank(total);
            for(int i:history.cycle) rank[i]=2;
            for(int i:history.previous) ++rank[i];
            std::stable_sort(source.begin(),source.end(),[&](int a,int b){return rank[a]<rank[b];});
            // A full-deck race necessarily shares all its questions. Avoid
            // opening on the same question or the one that just finished.
            auto other=std::find_if(source.begin(),source.end(),[&](int i){
                return rank[i]==rank[source.front()] && i!=history.previous.front() && i!=history.previous.back();
            });
            if(other!=source.end()) std::iter_swap(source.begin(),other);
            else if(total>1 && source.front()==history.previous.front() && rank[source[1]]==rank[source[0]])
                std::swap(source[0],source[1]);
        }
        source.resize(n);
        order.reserve(n);
        // Each question gets an independent permutation for this round.
        // Keep the source deck and its answer key intact for editing/export.
        for(int i:source) {
            const auto& original=deck[i];
            auto& question=order.emplace_back(original);
            std::array<int,3> slots{0,1,2};
            std::shuffle(slots.begin(),slots.end(),rng);
            for(int j=0;j<3;++j) question.answers[slots[j]]=original.answers[j];
            question.key=slots[original.key];
        }
    } else order.assign(deck.begin(),deck.begin()+n);
    remaining=seconds=opt.seconds;
}
bool Race::submit(int target) {
    if(!accepting() || target < -1 || target > 2) return false;
    startLane=position;
    impactZ=0;
    picked=target;
    if(target>=0) lane=target;
    stage=Stage::Reveal;
    reveal=0;
    if(correct()) score+=100;
    else --lives;
    return true;
}
void Race::advance() {
    if(stage!=Stage::Reveal) return;
    if(lives<=0 || current+1==int(order.size())) {
        stage=Stage::Finish;
        return;
    }
    ++current;
    remaining=seconds;
    picked=-1;
    camera=position=float(lane);
    gateZ=13.45f;
    velocity=0;
    stage=Stage::Running;
    reveal=0;
}
void Race::tick(float dt) {
    using namespace circuit;
    if(stage==Stage::Finish || dt<=0) return;
    if(stage==Stage::Countdown) {
        float wait=std::min(dt,countdown-time);
        time+=wait;
        // The launch runs for the duration of the green lamps. Answer
        // input and the quiz timer both unlock once the track is clear.
        float run=std::max(0.f,time-green);
        speed=9.f*(1-std::exp(-5.f*run));
        distance=9*run-.2f*speed;
        if(time<countdown) return;
        stage=Stage::Running;
        dt-=wait;
    }
    if(accepting()) {
        if(stage==Stage::Running) dt=std::min(dt,remaining);
        time+=dt;
        float cruise=stage==Stage::Ready?6.f:9.f;
        float delta=speed-cruise;
        speed=cruise+delta*std::exp(-dt*5);
        distance+=double(cruise)*dt+(delta-(speed-cruise))*.2f;
        if(stage==Stage::Running) {
            remaining=std::max(0.f,remaining-dt);
            // Match the pace of the kart during reading, then lock the gates
            // to the track when the answer is committed.
            gateZ=13.45f-.82f*ease(1-remaining/seconds);
            if(remaining==0) submit(-1);
        }
        return;
    }
    // Bound the step during lane changes. No integration loop while reading.
    float end=std::min(reveal+dt,2.65f);
    float duration=std::abs(lane-startLane)>1.1f?.79f:.57f;
    bool win=correct();
    while(reveal<end) {
        float next=std::min(reveal+1/120.f,end);
        float h=next-reveal;
        reveal=next;
        time+=h;
        float u=sat(reveal/duration);
        position=startLane+(lane-startLane)*ease(u);
        velocity=(lane-startLane)*6*u*(1-u)/duration;
        camera+=(position-camera)*(-std::expm1(-10.6f*h));
        float accel=win ? 9+6.0f*ease((reveal-.33f)/.6f)*(1-ease((reveal-1.45f)/.94f))
                        : 9-8.85f*ease((reveal-.28f)/.53f)*(1-ease((reveal-1.47f)/.95f));
        speed+=(accel-speed)*(-std::expm1(-22.f*h));
        double step=double(speed)*h;
        distance+=step;
        if(win) gateZ-=float(step)*ease((reveal-.14f)/.34f);
        else {
            impactZ+=float(step);
            gateZ-=float(step)*(1-ease((reveal-.76f)/.42f));
        }
    }
    if(reveal>=2.65f) advance();
}
