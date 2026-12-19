#include "identity.h"
#include "app.h"
#include "camera.h"
#include "question_files.h"
#include <fstream>
#include <iostream>
#include <stdexcept>

#ifndef RACER_KEYS
namespace {
Detection example(Pose pose) {
    Detection d{{{360,162,1},{373,224,1},{380,276,1}},
                {{280,162,1},{267,224,1},{260,276,1}},{320,106,1}};
    if(pose==Pose::Left || pose==Pose::Unclear) {
        d.left.elbow={420,166,1};
        d.left.wrist={490,153,1};
    }
    if(pose==Pose::Right || pose==Pose::Unclear) {
        d.right.elbow={220,165,1};
        d.right.wrist={145,148,1};
    }
    if(pose==Pose::Up) {
        d.left.elbow={390,132,1};d.left.wrist={404,59,1};
        d.right.elbow={249,127,1};d.right.wrist={229,55,1};
    }
    return pose==Pose::Missing?Detection{}:d;
}
}
#endif

int App::runTests(const fs::path& path) {
    // The scripted editor and race below use the sample deck's authored order.
    if(!options.shuffle) throw std::runtime_error("New installs should shuffle by default");
    options.shuffle=false;
    SDL_SetWindowSize(win,1600,900);
    if(!path.empty()) fs::create_directories(path);
    auto matches=[](const Question& shown,const Question& original) {
        return shown.text==original.text && shown.key>=0 && shown.key<3 &&
               shown.answers[shown.key]==original.answers[original.key] &&
               std::is_permutation(shown.answers.begin(),shown.answers.end(),original.answers.begin());
    };
    auto snap=[&](string name) {
        if(!path.empty()) frame(storage::utf8(path/(name+".bmp")).c_str());
        else frame();
    };
    auto key=[&](SDL_Keycode code,bool repeat=false) {
        SDL_Event e{};
        e.type=SDL_EVENT_KEY_DOWN;
        e.key.key=code;
        e.key.repeat=repeat;
        event(e);
    };
#ifdef RACER_KEYS
    auto ready=[](){};
    auto chooseLane=[&](int index) {
        const SDL_Keycode direct[]={SDLK_A,SDLK_W,SDLK_D};
        key(direct[index]);
    };
#else
    using Mode=GestureHold::Mode;
    Uint64 captureTime=0;
    auto sample=[&](Pose pose,int frames) {
        for(int i=0;i<frames;i++) {
            captureTime+=50'000'000;
            motion.person=example(pose);
            motionInput(motion.hold.feed(classify(motion.person,options.reverseCamera),captureTime,gestureMode()));
        }
    };
    auto ready=[&](){sample(Pose::Rest,4);beginRace();};
    auto chooseLane=[&](int index) {
        sample(Pose::Rest,4);
        sample(Pose(index),11);
    };
#endif
    if(SDL_getenv("STEM_MOVIE") && !path.empty()) {
        bool preview=SDL_getenv("STEM_MENU_ONLY")!=nullptr;
        bool highlights=SDL_getenv("STEM_HIGHLIGHTS")!=nullptr;
        if(preview || highlights) SDL_SetWindowSize(win,1280,720);
        else deck={deck.at(1),deck.at(2),deck.at(3),deck.at(4)};
        movieFrame=0;
        // Navigate the same entry points as a player, including the menus.
        if(highlights) deck={deck.front()};
        for(;movieFrame<(highlights?1080:preview?870:2250);movieFrame++) {
            if(highlights) {
                if(movieFrame==0) key(SDLK_RETURN);
                if(movieFrame==318) chooseLane(1);
                if(movieFrame==956) openEditor();
            } else {
                if(movieFrame==209 || movieFrame==347) key(SDLK_DOWN);
                if(movieFrame==234 || movieFrame==371 || movieFrame==600) key(SDLK_RETURN);
                if(movieFrame==323 || movieFrame==474 || movieFrame==503) key(SDLK_ESCAPE);
                if(movieFrame==852) chooseLane(preview?1:0);
                if(movieFrame==1135) chooseLane(2);
                if(movieFrame==1411) chooseLane(1);
                if(movieFrame==1687) chooseLane(0);
            }
            if(panel==Panel::Camera) ready();
            update(1.f/movieRate);
            snap(std::to_string(10000+movieFrame));
        }
        mix.resize((movieFrame*Audio::rate/movieRate)*2);
        std::ofstream audioFile(path/"demo.f32",std::ios::binary);
        audioFile.write((char*)mix.data(),mix.size()*sizeof(float));
        fs::remove(home);
        return 0;
    }
    int checks=0;
    auto check=[&](bool ok,const char* s){
        if(!ok) throw std::runtime_error(s);
        ++checks;
    };
    check(string(SDL_GetWindowTitle(win))==GAME_TITLE "  |  PY Talents","Vietnamese window title");
    check(deck.size()==10,"Sample deck");
    auto& io=ImGui::GetIO();
    auto click=[&](float x,float y){
        io.AddMousePosEvent(x,y);
        frame();
        io.AddMouseButtonEvent(0,true);frame();
        io.AddMouseButtonEvent(0,false);frame();
    };
    auto enter=[&](float x,float y,const char* value) {
        click(x,y);
        io.AddInputCharactersUTF8(value);
        frame();
    };
#ifdef RACER_KEYS
    check(!SDL_WasInit(SDL_INIT_CAMERA) && !fs::exists(assets/"models"),"No camera dependency");
#else
    {
        PlayerLock lock;
        PlayerSample a{.48f,.26f,.42f,.83f,{60,70,85,54,70,89}};
        PlayerSample behind{.81f,.41f,.24f,.99f,{192,184,156,196,189,157}};
        check(lock.cost(a,1)<lock.cost(behind,1),"Prefer the nearer player over confidence alone");
        auto feed=[&](const PlayerSample* p,Uint64 ms){return lock.update(p,SDL_MS_TO_NS(ms));};
        check(feed(&a,10)==Tracking::Acquiring && feed(&a,90)==Tracking::Acquiring &&
              feed(&a,180)==Tracking::Locked,"Require a stable player");
        check(feed(&behind,250)==Tracking::Lost,"A spectator cannot take over");
        auto impostor=behind;
        impostor.x=a.x;impostor.y=a.y;impostor.radius=a.radius;
        check(feed(&impostor,310)==Tracking::Lost,"Different shirt in the same spot");
        auto jump=a;jump.x=.92f;
        check(feed(&jump,390)==Tracking::Lost,"No jump to a distant lookalike");
        auto taller=a;
        taller.y-=.095f;
        taller.radius*=1.35f;
        check(feed(&taller,500)==Tracking::Lost,"Same outfit but taller in the same lane");
        check(feed(&a,520)==Tracking::Locked,"Same player returns");
        for(int i=1;i<=6;++i) {
            a.x+=.05f;
            check(feed(&a,520+i*67)==Tracking::Locked,"Follow lateral steps");
        }
        check(feed(nullptr,1540)==Tracking::Lost && feed(&behind,3680)==Tracking::Reselect &&
              feed(&a,3800)==Tracking::Reselect,"Never unlock onto a bystander on timeout");
        lock.select(.81f,.51f);
        check(lock.cost(jump,1)>=PlayerLock::reject && lock.cost(behind,1)<PlayerLock::reject,
              "Explicit target limits acquisition");
        check(feed(&behind,4000)==Tracking::Acquiring && feed(&behind,4090)==Tracking::Acquiring &&
              feed(&behind,4170)==Tracking::Locked,"Deliberate player change");
    }
    for(auto pose:{Pose::Missing,Pose::Rest,Pose::Unclear,Pose::Left,Pose::Up,Pose::Right})
        check(classify(example(pose))==pose,"Player-relative pose");
    for(auto pose:{Pose::Left,Pose::Right,Pose::Up,Pose::Rest,Pose::Unclear}) {
        auto small=example(pose);
        small.tracking=Tracking::Locked;
        for(auto joint:{&small.nose,&small.left.shoulder,&small.left.elbow,&small.left.wrist,
                        &small.right.shoulder,&small.right.elbow,&small.right.wrist}) {
            joint->x*=.15f;joint->y*=.15f;
        }
        check(classify(small)==pose,"Twelve-pixel shoulder span with reliable joints");
        if(pose==Pose::Left || pose==Pose::Right) {
            auto& active=pose==Pose::Left?small.left:small.right;
            active.elbow.y+=4;active.wrist.y+=10;
            check(classify(small)==pose,"A short, slightly tilted arm still counts");
        }
        std::swap(small.left,small.right);
        check(classify(small)==(pose==Pose::Up?Pose::Up:Pose::Missing),
              "Uncertain handedness can never choose a side");
        small.left.shoulder.confidence=.65f;
        check(classify(small)==Pose::Missing,"Do not guess tiny weak joints");
    }
    auto weak=example(Pose::Left);
    weak.left.wrist.confidence=.25f;
    check(classify(weak)==Pose::Unclear,"Cannot infer an invisible wrist");
    weak=example(Pose::Up);weak.right.elbow.confidence=0;
    check(classify(weak)==Pose::Unclear,"Reject a single raised arm");
    weak=example(Pose::Up);weak.left.wrist=weak.right.wrist;weak.left.wrist.confidence=.5f;
    check(classify(weak)==Pose::Unclear,"A weak overlapping wrist cannot confirm two arms");
    weak=example(Pose::Left);weak.right.wrist={};
    check(classify(weak)==Pose::Left,"Resting wrist below frame");
    for(auto side:{Pose::Left,Pose::Right}) {
        auto slim=example(Pose::Rest);
        slim.left.shoulder.x=340;slim.right.shoulder.x=300;
        Arm& active=side==Pose::Left?slim.left:slim.right;
        Arm& resting=side==Pose::Left?slim.right:slim.left;
        float s=active.shoulder.x, sign=side==Pose::Left?1.f:-1.f;
        active.elbow={s+sign*33,180,.93f};
        active.wrist={s+sign*75,142,.53f};
        resting.elbow={};
        resting.wrist={resting.shoulder.x,238,.93f};
        check(classify(slim)==side,"Narrow shoulders, bent elbow, weaker wrist and occluded resting elbow");
        active.elbow.y=202;
        check(classify(slim)==side,"A slightly lowered elbow still allows a level wrist");
        active.elbow.y=180;
        active.elbow.confidence=.48f;
        check(classify(slim)==Pose::Unclear,"Two weak joints cannot authorize a lane");
        active.elbow.confidence=1;
        active.wrist.y=91;
        check(classify(slim)==Pose::Unclear,"One raised diagonal arm is not horizontal");
        active.wrist={};
        check(classify(slim)==Pose::Unclear,"Wrist outside the frame is not a lane");

        GestureHold jitter;
        Uint64 t=0;
        auto framePose=[&](Pose pose){return jitter.feed(pose,t+=50'000'000,Mode::Race);};
        for(int i=0;i<9;++i) framePose(side);
        const float frozen=jitter.progress;
        check(framePose(Pose::Unclear)<0 && framePose(side)<0 && jitter.progress==frozen,
              "A single weak frame earns no time but keeps the hold");
        check(framePose(side)<0 && framePose(side)==int(side),"Only fresh evidence completes a hold");
        jitter.clear();
        for(int i=0;i<10;++i) framePose(side);
        for(int i=0;i<4;++i) framePose(Pose::Unclear);
        check(framePose(side)<0 && jitter.progress==0,"Long uncertainty cancels a pending lane");
        for(int i=0;i<7;++i) framePose(side);
        framePose(Pose::Unclear);
        check(framePose(Pose::Up)<0 && jitter.progress==0,"Changing pose after jitter starts from zero");
    }
    check(classify(example(Pose::Left),true)==Pose::Right &&
          classify(example(Pose::Right),true)==Pose::Left &&
          classify(example(Pose::Up),true)==Pose::Up,"Mirrored camera correction");
    GestureHold g;
    g.feed(Pose::Up,100,Mode::Race);
    for(int i=0;i<200;++i) g.feed(Pose::Up,100,Mode::Race);
    check(g.progress==0 && !g.release,"Duplicate frame cannot advance pose");
    g.feed(Pose::Up,600'000'000,Mode::Race);
    check(g.progress==0 && !g.release,"Stale pose cannot accumulate");
    g.feed(Pose::Up,700'000'000,Mode::Race);
    g.feed(Pose::Missing,750'000'000,Mode::Race);
    check(g.progress==0 && !g.release,"Tracking loss cancels selection");
    g.feed(Pose::Right,820'000'000,Mode::Wait);
    for(int i=1;i<14;i++) g.feed(Pose::Right,820'000'000+i*50'000'000,Mode::Race);
    check(g.release && !g.progress,"Do not carry an early pose into a new question");
    {
        Tracker worker;
        worker.start(assets);
        std::vector<unsigned char> pixels(320*240*3);
        worker.push(pixels,320,240);
        Detection blank;
        std::string problem;
        Uint64 stamp=0,until=SDL_GetTicksNS()+SDL_SECONDS_TO_NS(20);
        int w=0,h=0;
        while(!worker.read(blank,problem,stamp,pixels,w,h) && problem.empty() && SDL_GetTicksNS()<until)
            SDL_Delay(10);
        if(!problem.empty()) throw std::runtime_error(problem);
        check(stamp && w==320 && h==240 && classify(blank)==Pose::Missing,"ONNX blank frame through worker");
    }
#endif
    auto original=deck;
    auto start=[&](){reset();ready();update(Race::countdown);};
    check(panel==Panel::Home && homeChoice==0,"Boot to main menu");
    snap("home");
    for(int i=0;i<64;i++) update(.05f);
    check(menuTime>3 && game.time==0 && game.remaining==15,"Showroom clock independent from race");
    snap("homeMotion");
    SDL_SetWindowSize(win,800,450);snap("homeSmall");
    SDL_SetWindowSize(win,1024,768);snap("homeTall");
    SDL_SetWindowSize(win,1920,810);snap("homeWide");
    SDL_SetWindowSize(win,1600,900);frame();
    key(SDLK_A);key(SDLK_D);
    check(panel==Panel::Home && game.picked==-1,"No answers from menu");
    key(SDLK_UP);check(homeChoice==3,"Wrap to exit");
    key(SDLK_DOWN);key(SDLK_DOWN);key(SDLK_RETURN);
    check(panel==Panel::Editor && previous==Panel::Home,"Keyboard opens editor");
    key(SDLK_ESCAPE);
    check(panel==Panel::Home && homeChoice==1,"Close editor to menu");
    key(SDLK_DOWN);key(SDLK_SPACE);
    check(panel==Panel::Settings,"Keyboard opens settings");
    snap("settings");
    click(700,315);check(options.count==9,"Decrease from full deck");
    click(860,315);check(options.count==0,"Return to full deck at maximum");
    click(992,249);click(1098,384);click(1098,470);
    auto changed=storage::settings(home/"options.json");
    check(changed.seconds==30 && changed.shuffle && !changed.audio,"Save home settings");
    click(800,675);check(panel==Panel::Home,"Done returns to menu");
    click(380,387);
#ifndef RACER_KEYS
    update(20);key(SDLK_W);click(850,743);
    check(panel==Panel::Camera && game.time==0 && game.remaining==30,"No countdown without a player");
    motion.problem="Không tìm thấy camera. Hãy kiểm tra kết nối rồi thử lại.";
    snap("noCamera");
    motion.problem.clear();
    motion.device="USB Camera";
    sample(Pose::Right,11);
    click(876,765);
    check(panel==Panel::None && game.stage==Stage::Countdown && motion.hold.release &&
          testedLanes.none(),"Explicit skip discards practice input");
    update(Race::countdown);sample(Pose::Right,12);
    check(game.picked==-1,"Skipped practice pose cannot answer");
    panel=Panel::Camera;
    motion.hold.clear();
    sample(Pose::Up,21);
    check(panel==Panel::None && game.remaining==30 && game.picked==-1,"Resume needs no second practice");
    reset();
    check(gestureMode()==Mode::Practice && testedLanes.none(),"Every new race offers a fresh test");
    click(478,577);
    sample(Pose::Up,34);
    check(panel==Panel::Camera && !options.showCamera && testedLanes.count()==1 && testedLanes[1],
          "Hidden video still tests the middle lane even past the old launch time");
    click(478,577);
    check(options.showCamera && testedLanes[1],"Restoring the preview keeps checks");
    sample(Pose::Rest,4);
    sample(Pose::Up,12);
    check(testedLanes.count()==1,"Repeat cannot complete a different lane");
    sample(Pose::Rest,4);
    sample(Pose::Left,10);
    check(testedLanes.count()==1 && motion.hold.progress>.8f,"Live lane precedes confirmation");
    sample(Pose::Missing,1);
    check(!motion.ready() && !motion.hold.progress && testedLanes[1],"Lost player cancels only partial progress");
    sample(Pose::Unclear,16);
    check(testedLanes.count()==1,"Ambiguous arms cannot pass practice");
    sample(Pose::Left,11);snap("camera");
    SDL_SetWindowSize(win,800,450);snap("cameraSmall");
    SDL_SetWindowSize(win,1600,900);
    check(panel==Panel::Camera && testedLanes[0] && motion.hold.pose==Pose::Left,"Left confirmed in half a second");
    click(718,573);sample(Pose::Left,3);
    check(options.reverseCamera && testedLanes.none() && motion.hold.pose==Pose::Right,"Re-test mirrored input");
    sample(Pose::Left,8);
    check(testedLanes[2] && testedLanes.count()==1,"Mirrored test matches the answering lane");
    click(718,573);
    sample(Pose::Right,11);
    click(1331,573);
    check(testedLanes.none() && !motion.hold.progress,"Retry clears checks and partial holds");
    sample(Pose::Right,11);
    sample(Pose::Left,12);
    check(!testedLanes[0] && motion.hold.release,"Lower arms between tests like on track");
    sample(Pose::Rest,4);sample(Pose::Left,11);
    sample(Pose::Rest,4);sample(Pose::Up,40);
    update(45);snap("cameraDone");
    check(testedLanes.all() && panel==Panel::Camera && game.time==0 && game.remaining==30 &&
          game.score==0 && game.lives==3 && game.picked==-1,"No launch, timer or scoring from practice");
    sample(Pose::Missing,10);sample(Pose::Up,22);
    check(panel==Panel::Camera && motion.hold.release,"Losing sight is not lowering arms");
    sample(Pose::Rest,4);
    sample(Pose::Up,20);
    check(panel==Panel::Camera && !motion.hold.release,"Full new second for hands-free start");
    sample(Pose::Up,1);
#endif
    check(panel==Panel::None && game.stage==Stage::Countdown && game.remaining==30,"Start grid uses new settings");
    update(.33f);snap("count3");
    key(SDLK_A);key(SDLK_UP);
    check(game.stage==Stage::Countdown && game.picked==-1 && game.distance==0,"Red light locks controls and car");
    update(1);snap("count2");
    key(SDLK_ESCAPE);update(3);check(game.time<1.34f && panel==Panel::Pause,"Pause countdown");key(SDLK_ESCAPE);
    update(1);snap("count1");
    check(game.remaining==30 && game.distance==0,"No answer time or motion on grid");
    update(.79f);snap("green");
    check(game.stage==Stage::Countdown && game.remaining==30 && game.distance>0,"Green launch before quiz");
    update(Race::countdown-game.time);
    check(game.stage==Stage::Running && game.remaining==30,"Start after lights clear");
#ifndef RACER_KEYS
    sample(Pose::Up,15);
    check(game.picked==-1,"Starting pose must not answer first question");
    sample(Pose::Rest,4);
#endif
    update(1.25f);
    key(SDLK_ESCAPE);snap("pause");
    click(1028,617);snap("leave");
    check(confirm==Action::Leave && panel==Panel::Pause,"Warn before leaving a race");
    key(SDLK_SPACE);update(2);
    check(panel==Panel::Pause && game.remaining==28.75f,"No resume under confirmation");
    key(SDLK_ESCAPE);check(confirm==Action::None && panel==Panel::Pause,"Cancel leave");
    key(SDLK_ESCAPE);check(panel==Panel::None && game.remaining==28.75f,"Resume");
    key(SDLK_ESCAPE);click(1028,617);click(968,563);
    check(panel==Panel::Home && homeChoice==0 && game.stage==Stage::Ready,"Abandon into menu");
    click(375,606);check(panel==Panel::Settings,"Settings button");
    click(891,249);click(1098,384);click(1098,470);
    key(SDLK_ESCAPE);
    check(panel==Panel::Home && options.seconds==15 && !options.shuffle && options.audio,"Restore defaults");
    click(380,497);check(panel==Panel::Editor && previous==Panel::Home,"Question button");
    snap("editorHome");
    click(1280,107);check(panel==Panel::Home,"Editor X to menu");
    key(SDLK_ESCAPE);key(SDLK_RETURN);ready();
    check(panel==Panel::None && game.stage==Stage::Countdown && game.score==0 && game.lives==3,"Enter to grid");
    update(3.82f);
#ifdef RACER_KEYS
    snap("game");
#else
    sample(Pose::Rest,4);
    snap("game");
    click(220,842);
    check(!options.showCamera && !storage::settings(home/"options.json").showCamera,"Hide and remember preview");
    sample(Pose::Right,7);
    check(game.picked==-1 && motion.hold.progress>.5f,"Hold progress when camera hidden");
    snap("hidden");
    sample(Pose::Right,4);
    check(game.picked==2,"Hidden preview still controls lane");
    click(80,843);
    check(options.showCamera,"Restore preview");
    start();sample(Pose::Left,8);snap("holding");sample(Pose::Rest,4);
#endif
    SDL_SetWindowSize(win,1366,768);snap("laptop");
    SDL_SetWindowSize(win,1600,900);
    openEditor();snap("editor");closeEditor();
    // Exercise the real editor, including focus changes between input fields.
    click(1320,821);
    check(panel==Panel::Editor,"Open editor");
    click(958,210);check(edit==1,"Next question");
    click(642,210);check(edit==0,"Previous question");
    click(800,210);snap("picker");click(984,486);
    check(edit==9 && confirm==Action::None,"Jump to question");
    click(369,782);click(944,558);
    check(draft.size()==1 && draft[0].text.empty(),"Create new set");
    click(408,208);
    check(draft.size()==1 && !warning.empty(),"Prevent multiple unfinished questions");
    enter(819,342,"Nhiệt độ nước đóng băng?");
    enter(847,472,"10°C");
    enter(847,552,"0°C");
    enter(847,632,"100°C");
    click(1110,780);
    check(panel==Panel::Editor && !warning.empty() && draft[0].key==-1,"Require a correct answer");
    click(351,472);
    check(draft[0].key==0,"Select answer by letter");
    click(1249,552);
    check(validate() && draft[0].key==1 && draft[0].answers[1]=="0°C","Edit UTF-8 answers");
    click(408,208);
    check(draft.size()==2 && edit==1,"Add question");
    click(1220,206);click(944,558);
    check(draft.size()==1 && edit==0,"Delete question");
    click(1190,784);ready();
    check(panel==Panel::None && deck.size()==1 && game.question().text=="Nhiệt độ nước đóng băng?","Save and play");
    check(storage::load(home/"questions.json")==deck,"Read back edited questions");
    fs::remove(home/"questions.json");
    deck=original;
    io.AddMousePosEvent(0,0);
    for(int index=0;index<3;++index) {
        start();
#ifdef RACER_KEYS
        chooseLane(index);
        check(game.picked==index && game.lane==index,"A W D select absolute lanes");
        key(SDLK_A);key(SDLK_D);
#else
        for(auto code:{SDLK_A,SDLK_W,SDLK_D,SDLK_LEFT,SDLK_UP,SDLK_RIGHT}) {key(code);key(code,true);}
        check(game.picked==-1 && game.stage==Stage::Running,"No keyboard lane selection");
        sample(Pose(index),9);
        check(game.picked==-1,"Short hold ignored");
        sample(Pose::Missing,1);
        sample(Pose(index),10);
        check(game.picked==-1,"Restart hold after tracking loss");
        sample(Pose(index),1);
        check(game.picked==index && game.lane==index,"Direct arm mapping");
        sample(Pose(index),15);
#endif
        check(game.picked==index,"Lock lane after answering");
        update(.106f);
        if(index==0) snap("yawLeft");
        if(index==2) snap("yawRight");
        update(.374f);
        if(index==0) snap("left");
        if(index==1) {snap("boost");update(.39f);snap("drive");}
        if(index==2) snap("right");
        update(3);
#ifdef RACER_KEYS
        const SDL_Keycode arrows[]={SDLK_LEFT,SDLK_UP,SDLK_RIGHT};
        key(arrows[index],true);
        check(game.stage==Stage::Running && game.picked==-1,"Ignore repeated key");
        key(arrows[index]);
        check(game.picked==index && game.lane==index,"Arrow keys select absolute lanes");
#else
        sample(Pose(index),15);
        check(game.stage==Stage::Running && game.picked==-1,"Holding across questions never repeats");
        chooseLane(index);
        check(game.picked==index,"Lowering arms re-enables the same answer");
#endif
    }
    // Drive out of the centre, coast in the new lane, then cross both lanes.
    deck={original[1],original[2],original[3],original[4]};
    start();
    update(1.25f);
    auto oldDistance=game.distance;
    chooseLane(0);update(.293f);
    check(0<game.position && game.position<game.camera && game.camera<1,"Camera chases car left");
    snap("steerA");
    key(SDLK_SPACE);
    double pausedZ=game.distance;
    float pausedX=game.camera;
    update(2);
    check(game.distance==pausedZ && game.camera==pausedX,"Paused camera and world");
    key(SDLK_ESCAPE);
    update(2.6f);update(.84f);
    check(game.lane==0 && game.position==0 && game.camera==0 && game.distance>oldDistance,"Remain in lane A");
    snap("laneA");
    using namespace circuit;
    auto next=Camera(game).project(laneX(2),2.01f,game.gateZ);
    click(next.x,next.y);
#ifndef RACER_KEYS
    check(game.picked==-1,"No mouse lane selection");
    chooseLane(2);
#endif
    check(game.picked==2,"Select C from A");
    update(.41f);
    check(game.position>0 && game.camera>0 && game.camera<game.position,"Chase car through middle");
    snap("across");
    update(2.7f);update(.6f);
    check(game.camera==2 && game.position==2,"Remain in lane C");
    snap("laneC");
    auto c=Camera(game);
    auto center=Camera(Race{});
    float dNear=std::abs(c.project(0,0,6).x-center.project(0,0,6).x);
    float dFar=std::abs(c.project(0,0,20).x-center.project(0,0,20).x);
    check(dNear>3*dFar && dFar>10,"Depth-dependent parallax");
    check(c.project(laneX(0),0,game.gateZ).x>166,"Outer answer remains on screen");
    chooseLane(1);
    update(1.06f);snap("crossGate");
    update(.27f);snap("clearGate");
    update(1.9f);update(.6f);
    check(game.position==1 && game.camera==1,"Up returns to lane B");
    for(int hz:{30,60,144}) {
        Race grid;grid.start(original,options);grid.grid();
        for(int i=0;i<hz*4;i++) grid.tick(1.f/hz);
        check(grid.stage==Stage::Running && std::abs(grid.remaining-14.68f)<.003f &&
              std::abs(grid.distance-7.212)<.01,"Start and timer independent of display refresh");
        Race run;
        run.start(original,options);
        run.submit(1);
        for(int i=0;i<hz*2;i++) run.tick(1.f/hz);
        check(run.gateZ<0 && run.distance>20,"Cross the gate at any frame rate");
    }
    deck=original;
    start();update(7);
    key(SDLK_SPACE);update(18);check(game.remaining==8,"Pause clock");
    key(SDLK_ESCAPE);update(8.1f);
    check(game.stage==Stage::Reveal && game.lives==2 && game.picked==-1,"Time out");
    update(3); chooseLane(1); update(3);chooseLane(0);update(3);
    check(panel==Panel::Result && !game.lives,"End after three misses");
    key(SDLK_RETURN);ready();update(Race::countdown);
    for(const auto& q:deck) {
        chooseLane(q.key);
        update(2.8f);
    }
    check(panel==Panel::Victory && game.perfect() && game.score==1000,"Perfect score ceremony");
    key(SDLK_D);update(.85f);snap("approach");
    check(game.current==9 && game.score==1000 && game.stage==Stage::Finish,"Final score locked");
    update(.8f);snap("crossing");
    check(std::abs(game.distance-finishStart-23.3)<.001,"Kart crosses line at audio cue");
    update(.97f);snap("wipe");update(.94f);snap("salute");
    update(2.21f);snap("podium");
    check(panel==Panel::Victory && game.score==1000,"Victory holds result");
    update(1.5f);
    snap("result");
    SDL_SetWindowSize(win,800,450);snap("resultSmall");
    SDL_SetWindowSize(win,1920,810);snap("resultWide");
    SDL_SetWindowSize(win,1600,900);frame();
    check(panel==Panel::Result && game.score==1000 && game.lives==3,"Finish and points");
    openEditor();
    act(Action::Reset);
    check(!validate(),"Blank question");
    draft[0]={"Đơn vị đo công suất là gì?",{"Mét","Oát","Giây"},1};
    check(validate(),"Vietnamese question");
    auto testFile=home/u8"Bộ câu hỏi.json";
    storage::write(testFile,draft);
    check(storage::load(testFile)==draft,"UTF-8 file round trip");
    auto saved=draft;
    auto chooser=[&](bool save,const char* const* paths) {
        dialog=true;
        key(SDLK_ESCAPE);
        check(dialog && panel==Panel::Editor,"Block keys while file dialog is pending");
        (save?questionFiles::saved:questionFiles::opened)(nullptr,paths,0);
        SDL_Event e{};
        check(SDL_PeepEvents(&e,1,SDL_GETEVENT,SDL_EVENT_USER,SDL_EVENT_USER)==1,"SDL dialog callback");
        event(e);
        check(!dialog,"Chooser completed on main thread");
    };
    auto copy=home/u8"Đề mới";auto output=home/u8"Đề mới.json";
    auto name=storage::utf8(copy);
    const char* savePaths[]={name.c_str(),nullptr};
    const char* cancel[]={nullptr};
    chooser(true,cancel);
    check(!fs::exists(output) && draft==saved,"Cancel export");
    chooser(true,savePaths);
    check(storage::load(output)==saved && deck==original,"Export draft as JSON with extension");
    draft[0].answers[1]="Bộ nhớ";
    exportDraft(copy);snap("overwrite");
    check(confirm==Action::Overwrite && storage::load(output)==saved,"Overwrite asks first");
    click(635,558);
    check(confirm==Action::None && storage::load(output)==saved,"Cancel overwrite");
    exportDraft(copy);click(944,558);
    check(storage::load(output)==draft && !fs::exists(home/"questions.json"),"Confirm overwrite isolated");
    auto fileName=storage::utf8(testFile);const char* filesIn[]={fileName.c_str(),nullptr};
    chooser(false,filesIn);snap("replace");
    check(confirm==Action::Load && draft!=saved,"Ask before replacing unsaved changes");
    click(635,558);check(draft!=saved && confirm==Action::None,"Decline import keeps draft");
    chooser(false,filesIn);click(944,558);
    check(draft==saved && deck==original && !fs::exists(home/"questions.json"),"Import is draft only");
    chooser(false,cancel);check(draft==saved && confirm==Action::None,"Cancel import");
    chooser(false,nullptr);snap("manual");
    check(confirm==Action::ImportPath,"Linux chooser fallback");key(SDLK_ESCAPE);
    exportDraft(home/"options.json");
    check(!warning.empty() && storage::settings(home/"options.json").seconds==15 &&
          fs::exists(home/"options.json") && confirm==Action::None,"Exclude managed settings");
    exportDraft(home/"questions.json");
    check(!warning.empty() && !fs::exists(home/"questions.json"),"Do not overwrite live deck");
    exportDraft(home/"invalid.txt");
    check(!warning.empty() && !fs::exists(home/"invalid.txt"),"Reject non-JSON output");
    auto neighbor=output;
    neighbor+=".tmp";
    {std::ofstream(neighbor)<<"unchanged";}
    storage::write(output,saved);
    check(fs::exists(neighbor) && fs::file_size(neighbor)==9,"Never truncate a neighbouring temporary file");
    fs::remove(neighbor);
    storage::write(output,Deck(maxQuestions,saved[0]));
    check(storage::load(output).size()==maxQuestions,"Full deck supported");fs::remove(output);
    auto rejects=[&](const string& data) {
        std::ofstream(testFile)<<data;
        try {storage::load(testFile);}
        catch(const std::exception&) {return true;}
        return false;
    };
    check(rejects("[123]") && rejects("[invalid"),"Reject damaged question data");
    check(rejects(string(32,'[')+string(32,']')),"Reject excessive nesting");
    check(rejects(string(1048577,' ')),"Reject oversized deck");
    check(rejects(R"([{"question":"1?","answers":["A","B","C"],"correct":"D"}])"),"Reject invalid correct letter");
    loadDraft(testFile);
    check(!warning.empty() && draft==saved && deck==original,"Invalid file preserves editor");
    act(Action::Sample);
    check(draft==original && deck==original,"Restore sample draft");
    draft=saved;
    draft[0].answers[0]="Oát";
    check(!validate(),"Duplicate answer");
    draft=saved; closeEditor();check(confirm==Action::CloseEditor,"Protect edits");
    act(Action::CloseEditor);
    auto opts=home/"options.json";
    {std::ofstream(opts)<<R"({"seconds":60,"audio":false,"eco":true,"shuffle":true})";}
    auto loaded=storage::settings(opts);
    check(loaded.seconds==60 && !loaded.audio && loaded.shuffle && loaded.count==0,"Old settings use whole deck");
    storage::write(opts,Options{30,false,true,15});
    loaded=storage::settings(opts);
    check(loaded.seconds==30 && !loaded.audio && loaded.shuffle && loaded.count==15,"Store settings");
    for(auto bad:{"-4","201","4.5","false","null"}){
        std::ofstream(opts)<<R"({"seconds":30,"audio":true,"shuffle":true,"count":)"<<bad<<"}";
        loaded=storage::settings(opts);
        check(loaded.count==0 && loaded.seconds==30 && loaded.shuffle,"Ignore invalid count independently");
    }
    // Import a large deck into the editor. Saving a race limit must never
    // discard the remaining questions, including on a subsequent export.
    Deck bank;
    for(int i=0;i<137;++i) {
        auto q=original[i%original.size()];
        q.text=std::to_string(i+1)+". "+q.text;
        bank.push_back(q);
    }
    storage::write(testFile,bank);
    {
        const auto log=home/"shuffle.json";
        auto history=storage::history(log,bank);
        bool unique=true, different=true;
        std::array<bool,137> seen{};
        int total=0;
        for(int i=0;i<40;++i) {
            Race race;
            race.start(bank,Options{15,true,true,15},history);
            for(int j=0;j<15;++j) {
                int id=race.source.at(j);
                unique &= !seen.at(id) && matches(race.order[j],bank.at(id));
                different &= std::find(history.previous.begin(),history.previous.end(),id)==history.previous.end();
                seen[id]=true;
                if(++total%137==0) seen.fill(false);
            }
            history.record(race.source,15);
            if(i==8) {
                storage::write(log,history);
                history=storage::history(log,bank);
                check(history.cycle.size()==135,"Keep the two unseen questions across a restart");
            }
        }
        check(unique && different,"No duplicates per cycle or between consecutive 15-question rounds");
        auto alternate=bank;
        std::swap(alternate[0],alternate[1]);
        check(storage::history(log,alternate).cycle.empty(),"Invalidate stored positions after deck changes");
        std::ofstream(log)<<"{\"deck\":"<<history.deckId<<",\"cycle\":[999],\"previous\":[0]}";
        check(storage::history(log,bank).cycle.empty(),"Ignore invalid history indices");
        fs::remove(log);
    }
    goHome();openEditor();loadDraft(testFile);update(4);
    click(644,696);
    check(draftShuffle && !options.shuffle,"Editor shuffle is local until Save and play");
    click(644,696);
    click(1115,696);
    check(draftCount==15 && !options.count && draft==bank,"Limit is local to the draft");
    snap("deckLimit");
    click(1110,780);
    check(game.order==Deck(bank.begin(),bank.begin()+15) && deck==bank,"Ordered first 15 only");
    check(storage::load(home/"questions.json")==bank && storage::settings(opts).count==15,
          "Persist limit and full bank separately");
    ready();update(Race::countdown);update(.5f);snap("limitedRace");
    key(SDLK_ESCAPE);
    click(1020,315);click(1098,384);
    check(options.count==20 && options.shuffle && game.order.size()==15,"Pause keeps current limit");
    snap("limitedPause");
    key(SDLK_ESCAPE);check(game.order.size()==15 && panel==Panel::None,"Resume original selection");
    key(SDLK_ESCAPE);click(790,617);
    check(game.order.size()==20 && game.stage==Stage::Countdown,"New limit on restart");
    reset();
    check(!fs::exists(home/"shuffle.json"),"Cancelling at camera or lights consumes no questions");
    ready();update(Race::countdown);
    auto first=game.question();
    reset();
    check(history.cycle.size()==1 && history.previous.size()==1 &&
          std::none_of(game.order.begin(),game.order.end(),[&](const auto& q){return matches(q,first);}),
          "Retry records only the displayed question and avoids it");
    bool outside=false;
    for(auto it=game.order.begin();it!=game.order.end();++it){
        auto match=std::find_if(bank.begin(),bank.end(),[&](const auto& q){return matches(*it,q);});
        check(match!=bank.end() && std::none_of(game.order.begin(),it,[&](const auto& q){return matches(*it,q);}),"Sample without replacement");
        outside|=match>=bank.begin()+20;
    }
    check(outside && deck==bank,"Shuffle the whole bank before selecting");
    ready();update(Race::countdown);
    for(int i=0;i<20;i++){chooseLane(game.question().key);update(2.8f);}
    check(panel==Panel::Victory && game.perfect() && game.score==2000,"Victory uses the limited total");
    skipFinish();goHome();activateChoice(2);
    click(970,315);check(options.count==15,"15 preset");
    snap("settingsLimit");
    SDL_SetWindowSize(win,800,450);snap("settingsSmall");
    SDL_SetWindowSize(win,1600,900);frame();
    click(915,315);check(options.count==10,"10 preset");
    click(860,315);check(options.count==11 && storage::settings(opts).count==11,"Custom limit");
    key(SDLK_ESCAPE);openEditor();
    click(1240,696);closeEditor();
    check(confirm==Action::CloseEditor,"Warn before abandoning a draft-only limit change");
    act(Action::CloseEditor);check(options.count==11,"Discard new draft count");
    openEditor();exportDraft(output);check(storage::load(output)==bank,"Export complete bank");fs::remove(output);
    closeEditor();activateChoice(2);click(1098,315);click(1098,384);
    check(!options.count && !options.shuffle && storage::settings(opts).count==0,"All questions mode");
    key(SDLK_ESCAPE);
    Race testRace;
    testRace.start(bank,options);check(testRace.order==bank,"All restores original order");
    testRace.start(original,Options{15,true,false,20});
    check(testRace.order==original,"Shorter deck caps the selected count");
    testRace.start(bank,Options{15,true,false,1});
    check(testRace.order.size()==1 && testRace.question()==bank[0],"Minimum race length");
    fs::remove(home/"questions.json");fs::remove(opts); fs::remove(testFile);
    fs::remove(home/"shuffle.json");
    deck=saved;
    start();chooseLane(0);update(3);
    check(panel==Panel::Result && game.score==0 && game.lives==2,"No award on empty score");
    snap("zero");
    deck={saved.front(),saved.front()};
    start();chooseLane(1);update(3);chooseLane(2);update(3);
    check(panel==Panel::Victory && !game.perfect() && game.score==100,"Partial score after final miss");
    update(1.1f);snap("approachRight");key(SDLK_SPACE);snap("partial");
    check(panel==Panel::Result && game.score==100,"Skip to final standing");
    deck=Deck(4,saved.front());
    start();chooseLane(1);update(3);
    for(int i=0;i<3;++i) {chooseLane(0);update(3);}
    check(panel==Panel::Result && !game.lives && game.score==100,"No ceremony if out of lives");
    deck=saved;
    start();chooseLane(1);update(3);
    check(panel==Panel::Victory,"Single question earns trophy");
    click(1430,830);
    check(panel==Panel::Result && game.score==100,"One-question game");
    click(1130,817);
    check(panel==Panel::Home && homeChoice==0,"Results button to menu");
    for(auto s:{Sound::Select,Sound::Count,Sound::Victory,Sound::Go,Sound::Right,Sound::Wrong,Sound::Tick,Sound::Win,Sound::Loss,Sound::Timeout}) {
        auto pcm=Audio::synth(s);
        check(!pcm.empty() && *std::max_element(pcm.begin(),pcm.end())>.05f,"Audible cues");
    }
    deck={{string(120,'W'),{string(40,'W'),string(40,'X'),string(40,'C')},0}};
    start();update(1);snap("long");
    SDL_SetWindowSize(win,1024,768);snap("small");
    SDL_SetWindowSize(win,1600,900);
    goHome();frame();click(375,709);
    check(!running,"Exit closes app");
    fs::remove(home);
    std::cout<<checks<<" checks passed. Renderer: "<<SDL_GetRendererName(renderer)<<std::endl;
    return 0;
}
