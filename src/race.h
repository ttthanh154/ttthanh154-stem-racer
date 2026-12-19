#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

using std::string;
namespace fs = std::filesystem;

struct Question {
    string text;
    std::array<string,3> answers{};
    int key = 0;
    bool operator==(const Question&) const = default;
};
using Deck = std::vector<Question>;
constexpr int maxQuestions = 200;
struct Options {
    int seconds = 15;
    bool audio = true, shuffle = true;
    int count = 0; // Zero follows the whole deck, even after a larger import.
    bool showCamera=true, reverseCamera=false;
    string camera;
};
inline int roundSize(int count,int available) {
    return count>0?std::min(count,available):available;
}

// Source indices, never copies of the player's questions. A new cycle
// starts only after all questions in the current one have been shown.
struct DrawHistory {
    std::uint64_t deckId=0;
    int total=0;
    std::vector<int> cycle, previous;
    void record(const std::vector<int>& order,int shown);
};

namespace storage {
    string error(const Question&);
    Deck load(const fs::path&);
    void write(const fs::path&, const Deck&);
    void write(const fs::path&, Options);
    void write(const fs::path&, const DrawHistory&);
    DrawHistory history(const fs::path&,const Deck&);
    Options settings(const fs::path&);
    string utf8(const fs::path&);
}

enum class Stage { Ready, Countdown, Running, Reveal, Finish };
struct Race {
    Deck order;
    std::vector<int> source;
    int current=0, score=0, lives=3, lane=1, picked=-1;
    float remaining=15, reveal=0, time=0;
    // Lane coordinates are continuous. A submitted lane becomes the next
    // starting lane. Only a new race resets the chase camera to centre.
    float position=1, velocity=0, camera=1, startLane=1;
    double distance=0;
    float speed=6, gateZ=13.45f, impactZ=0;
    Stage stage=Stage::Ready;
    int seconds=15;
    void start(const Deck& deck, Options opt, const DrawHistory& history={});
    void grid() { stage=Stage::Countdown; speed=0; }
    static constexpr float green=3.f, countdown=green+.68f;
    const Question& question() const { return order.at(current); }
    bool accepting() const { return stage==Stage::Ready || stage==Stage::Running; }
    bool correct() const { return picked==question().key; }
    bool earnedFinish() const {
        return lives>0 && score>0 && current+1==int(order.size());
    }
    bool perfect() const { return score==int(order.size())*100; }
    bool submit(int target);
    void advance();
    void tick(float dt);
};
