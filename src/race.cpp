#include "race.h"
#include <random>

void Race::start(const Deck& deck, Options opt) {
    if(deck.empty()) return;
    *this = Race{};
    order = deck;
    if(opt.shuffle) {
        std::mt19937 rng(std::random_device{}());
        std::shuffle(order.begin(), order.end(), rng);
    }
    remaining=seconds=opt.seconds;
}
bool Race::submit(int target) {
    if(!accepting() || target < -1 || target > 2) return false;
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
    lane=1;
    position=1;
    velocity=0;
    stage=Stage::Running;
    reveal=0;
}
void Race::tick(float dt) {
    if(stage==Stage::Finish) return;
    time+=dt;
    if(stage==Stage::Running) {
        remaining=std::max(0.f,remaining-dt);
        if(remaining==0) submit(-1);
    } else if(stage==Stage::Reveal) {
        reveal+=dt;
        if(reveal>=2.65f) advance();
    }
    // Closed-form damped suspension. It stays stable at both frame rates.
    float omega=14.0f, delta=position-lane;
    float decay=std::exp(-omega*dt), impulse=velocity+omega*delta;
    position=lane+(delta+impulse*dt)*decay;
    velocity=(velocity-omega*impulse*dt)*decay;
}
