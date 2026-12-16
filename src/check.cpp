#include "app.h"
#include "camera.h"
#include <fstream>
#include <iostream>
#include <stdexcept>

int App::runTests(const fs::path& path) {
    SDL_SetWindowSize(win,1600,900);
    if(!path.empty()) fs::create_directories(path);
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
    if(SDL_getenv("STEM_MOVIE") && !path.empty()) {
        bool preview=SDL_getenv("STEM_MENU_ONLY")!=nullptr;
        if(preview) SDL_SetWindowSize(win,1280,720);
        else deck={deck.at(1),deck.at(2),deck.at(3),deck.at(4)};
        movieFrame=0;
        // Navigate the same entry points as a player, including the menus.
        for(;movieFrame<(preview?720:1830);movieFrame++) {
            if(movieFrame==209 || movieFrame==347) key(SDLK_DOWN);
            if(movieFrame==234 || movieFrame==371 || movieFrame==600) key(SDLK_RETURN);
            if(movieFrame==323 || movieFrame==474 || movieFrame==503) key(SDLK_ESCAPE);
            if(movieFrame==684) key(preview?SDLK_W:SDLK_A);
            if(movieFrame==972) key(SDLK_RIGHT);
            if(movieFrame==1260) key(SDLK_UP);
            if(movieFrame==1548) key(SDLK_D);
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
    auto original=deck;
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
    click(992,249);click(1098,324);click(1098,425);
    auto changed=storage::settings(home/"options.json");
    check(changed.seconds==30 && changed.shuffle && !changed.audio,"Save home settings");
    click(800,675);check(panel==Panel::Home,"Done returns to menu");
    click(380,387);
    check(panel==Panel::None && game.stage==Stage::Running && game.remaining==30,"Play uses new settings");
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
    click(891,249);click(1098,324);click(1098,425);
    key(SDLK_ESCAPE);
    check(panel==Panel::Home && options.seconds==15 && !options.shuffle && options.audio,"Restore defaults");
    click(380,497);check(panel==Panel::Editor && previous==Panel::Home,"Question button");
    snap("editorHome");
    click(1280,107);check(panel==Panel::Home,"Editor X to menu");
    key(SDLK_ESCAPE);key(SDLK_RETURN);
    check(panel==Panel::None && game.stage==Stage::Running && game.score==0 && game.lives==3,"Enter to race");
    snap("game");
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
    click(1190,784);
    check(panel==Panel::None && deck.size()==1 && game.question().text=="Nhiệt độ nước đóng băng?","Save and play");
    check(storage::load(home/"questions.json")==deck,"Read back edited questions");
    fs::remove(home/"questions.json");
    deck=original;
    io.AddMousePosEvent(0,0);
    for(auto [code,index]:std::array<std::pair<SDL_Keycode,int>,6>{{
        {SDLK_A,0},{SDLK_W,1},{SDLK_D,2},{SDLK_LEFT,0},{SDLK_UP,1},{SDLK_RIGHT,2}}}) {
        reset(); key(code);
        check(game.picked==index && game.lane==index,"Direct lane mapping");
        key(SDLK_A); key(SDLK_D);
        check(game.picked==index,"Lock lane after answering");
        update(.106f);
        if(code==SDLK_A) snap("yawLeft");
        if(code==SDLK_D) snap("yawRight");
        update(.374f);
        if(code==SDLK_A) snap("left");
        if(code==SDLK_W) {snap("boost");update(.39f);snap("drive");}
        if(code==SDLK_D) snap("right");
        update(3);
        key(code,true);
        check(game.stage==Stage::Running && game.picked==-1,"Ignore repeated key");
    }
    // Drive out of the centre, coast in the new lane, then cross both
    // lanes. Click the projected gate, not the original screen position.
    deck={original[1],original[2],original[3],original[4]};
    reset();
    update(1.25f);
    auto oldDistance=game.distance;
    key(SDLK_A);update(.293f);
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
    check(game.picked==2,"Click moving gate C from A");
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
    key(SDLK_UP);
    update(1.06f);snap("crossGate");
    update(.27f);snap("clearGate");
    update(1.9f);update(.6f);
    check(game.position==1 && game.camera==1,"Up returns to lane B");
    for(int hz:{30,60,144}) {
        Race run;
        run.start(original,options);
        run.submit(1);
        for(int i=0;i<hz*2;i++) run.tick(1.f/hz);
        check(run.gateZ<0 && run.distance>20,"Cross the gate at any frame rate");
    }
    deck=original;
    reset();update(7);
    key(SDLK_SPACE);update(18);check(game.remaining==8,"Pause clock");
    key(SDLK_ESCAPE);update(8.1f);
    check(game.stage==Stage::Reveal && game.lives==2 && game.picked==-1,"Time out");
    update(3); key(SDLK_UP); update(3);key(SDLK_LEFT);update(3);
    check(panel==Panel::Result && !game.lives,"End after three misses");
    key(SDLK_RETURN);
    for(const auto& q:deck) {
        key(q.key==0?SDLK_A:q.key==1?SDLK_W:SDLK_D);
        update(2.8f);
    }
    snap("result");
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
    auto rejects=[&](const char* data) {
        std::ofstream(testFile)<<data;
        try {storage::load(testFile);}
        catch(const std::exception&) {return true;}
        return false;
    };
    check(rejects("[123]") && rejects("[invalid"),"Reject damaged question data");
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
    check(loaded.seconds==60 && !loaded.audio && loaded.shuffle,"Read settings from v1.0.0");
    storage::write(opts,Options{30,false,true});
    loaded=storage::settings(opts);
    check(loaded.seconds==30 && !loaded.audio && loaded.shuffle,"Store settings");
    fs::remove(opts); fs::remove(testFile);
    deck=saved;
    reset();
    key(SDLK_W);update(3);
    check(panel==Panel::Result && game.score==100,"One-question game");
    click(959,723);
    check(panel==Panel::Home && homeChoice==0,"Results button to menu");
    for(auto s:{Sound::Select,Sound::Go,Sound::Right,Sound::Wrong,Sound::Tick,Sound::Win,Sound::Loss,Sound::Timeout}) {
        auto pcm=Audio::synth(s);
        check(!pcm.empty() && *std::max_element(pcm.begin(),pcm.end())>.05f,"Audible cues");
    }
    deck={{string(120,'W'),{string(40,'W'),string(40,'X'),string(40,'C')},0}};
    reset();snap("long");
    SDL_SetWindowSize(win,1024,768);snap("small");
    SDL_SetWindowSize(win,1600,900);
    goHome();frame();click(375,709);
    check(!running,"Exit closes app");
    fs::remove(home);
    std::cout<<checks<<" checks passed. Renderer: "<<SDL_GetRendererName(renderer)<<std::endl;
    return 0;
}
