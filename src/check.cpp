#include "app.h"
#include <fstream>
#include <iostream>
#include <stdexcept>

int App::runTests(const fs::path& path) {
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
        deck={deck.at(1),deck.at(0),deck.at(2),deck.at(4)};
        movieFrame=0;
        reset();
        for(;movieFrame<615;movieFrame++) {
            if(movieFrame==62) key(SDLK_A);
            if(movieFrame==206) key(SDLK_RIGHT);
            if(movieFrame==347) key(SDLK_D);
            if(movieFrame==484) key(SDLK_LEFT);
            update(1.f/30);
            snap(std::to_string(10000+movieFrame));
        }
        mix.resize((movieFrame*Audio::rate/30)*2);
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
    snap("game");
    SDL_SetWindowSize(win,1366,768);snap("laptop");
    SDL_SetWindowSize(win,1600,900);
    openEditor();snap("editor");closeEditor();
    key(SDLK_ESCAPE);snap("pause");key(SDLK_ESCAPE);
    check(panel==Panel::None,"Resume");
    // Exercise the real editor, including focus changes between input fields.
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
    click(1320,821);
    check(panel==Panel::Editor,"Open editor");
    click(280,785);click(944,558);
    check(draft.size()==1 && draft[0].text.empty(),"Create new set");
    enter(819,312,"Nhiệt độ nước đóng băng?");
    enter(847,432,"10°C");
    enter(847,515,"0°C");
    enter(847,598,"100°C");
    click(665,508);
    check(validate() && draft[0].key==1 && draft[0].answers[1]=="0°C","Edit UTF-8 answers");
    click(472,208);
    check(draft.size()==2 && edit==1,"Add question");
    click(1320,206);click(944,558);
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
    {std::ofstream(testFile)<<"[123]";}
    loadDraft(testFile);
    check(draft==saved && !warning.empty(),"Invalid import preserves unsaved edits");
    {std::ofstream(testFile)<<"[invalid";}
    loadDraft(testFile);
    check(draft==saved && !warning.empty(),"Malformed JSON");
    draft[0].answers[0]="Oát";
    check(!validate(),"Duplicate answer");
    draft=saved; closeEditor();check(confirm==Action::CloseEditor,"Protect edits");
    act(Action::CloseEditor);
    auto opts=home/"options.json";
    storage::write(opts,Options{30,false,true,true});
    auto loaded=storage::settings(opts);
    check(loaded.seconds==30 && !loaded.audio && loaded.eco && loaded.shuffle,"Store settings");
    fs::remove(opts); fs::remove(testFile);
    deck=saved;
    reset();
    key(SDLK_W);update(3);
    check(panel==Panel::Result && game.score==100,"One-question game");
    for(auto s:{Sound::Go,Sound::Right,Sound::Wrong,Sound::Tick,Sound::Win,Sound::Loss,Sound::Timeout}) {
        auto pcm=Audio::synth(s);
        check(!pcm.empty() && *std::max_element(pcm.begin(),pcm.end())>.05f,"Audible cues");
    }
    deck={{string(120,'W'),{string(40,'W'),string(40,'X'),string(40,'C')},0}};
    reset();snap("long");
    SDL_SetWindowSize(win,1024,768);snap("small");
    fs::remove(home);
    std::cout<<checks<<" checks passed. Renderer: "<<SDL_GetRendererName(renderer)<<std::endl;
    return 0;
}
