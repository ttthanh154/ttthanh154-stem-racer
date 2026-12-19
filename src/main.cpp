#include "identity.h"
#include "app.h"
#include "imgui_impl_sdl3.h"
#include "imgui_impl_sdlrenderer3.h"
#include <iostream>
#include <stdexcept>
#include <cstring>
#include <SDL3/SDL_main.h>
static fs::path utf8path(const char* p){ return fs::path(reinterpret_cast<const char8_t*>(p)); }

void App::init(bool headless) {
    testing=headless;
    SDL_SetAppMetadata(GAME_TITLE,GAME_VERSION,GAME_ID);
    if(!SDL_Init(SDL_INIT_VIDEO)) throw std::runtime_error(SDL_GetError());
    assets=utf8path(SDL_GetBasePath())/"assets";
    if(!testing) {
        // Keep the original data directory so upgrades find existing decks.
        char* dir=SDL_GetPrefPath("PY Talents","STEM Racer");
        if(!dir) throw std::runtime_error(SDL_GetError());
        home=utf8path(dir);
        SDL_free(dir);
        options=storage::settings(home/"options.json");
    } else {
        home=fs::temp_directory_path()/("stem-test-"+std::to_string(SDL_GetTicksNS()));
        fs::create_directories(home);
    }
    deck=storage::load(assets/"stem.json");
    if(fs::exists(home/"questions.json")) {
        try { deck=storage::load(home/"questions.json"); }
        catch(...) {notify("Không đọc được bộ đã lưu. Đang dùng bộ mẫu.");}
    }
    game.start(deck,options);
    // SDL's offscreen GL surface can't grow past its initial allocation.
    win=SDL_CreateWindow(GAME_TITLE "  |  PY Talents",testing?1920:1280,testing?900:720,SDL_WINDOW_RESIZABLE|SDL_WINDOW_HIDDEN);
    if(!win) throw std::runtime_error(SDL_GetError());
    SDL_SetWindowMinimumSize(win,800,450);
    renderer=SDL_CreateRenderer(win,testing && !SDL_getenv("STEM_TEST_GPU")?"software":nullptr);
    if(!renderer) throw std::runtime_error(SDL_GetError());
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    auto& io=ImGui::GetIO();
    io.IniFilename=nullptr;
    io.LogFilename=nullptr;
    ImFontConfig cfg;
    cfg.OversampleH=2;
    cfg.OversampleV=1;
    bold=io.Fonts->AddFontFromFileTTF(storage::utf8(assets/"fonts/Bold.ttf").c_str(),22,&cfg);
    heavy=io.Fonts->AddFontFromFileTTF(storage::utf8(assets/"fonts/Heavy.ttf").c_str(),32,&cfg);
    if(!bold || !heavy) throw std::runtime_error("Thiếu phông chữ.");
    ImGui_ImplSDL3_InitForSDLRenderer(win,renderer);
    ImGui_ImplSDLRenderer3_Init(renderer);
    auto& style=ImGui::GetStyle();
    style.WindowPadding={0,0};
    style.Colors[ImGuiCol_FrameBg]={.04f,.12f,.27f,1};
    style.Colors[ImGuiCol_FrameBgHovered]={.06f,.19f,.4f,1};
    style.Colors[ImGuiCol_FrameBgActive]={.06f,.16f,.33f,1};
    style.Colors[ImGuiCol_Text]={1,1,1,1};
    style.Colors[ImGuiCol_TextDisabled]={.55f,.71f,.91f,1};
    tex("appIcon");
    if(!testing) {
        SDL_MaximizeWindow(win);
        SDL_ShowWindow(win);
    }
}
void App::shutdown() {
    rememberQuestions();
    stopInput();
    audio.close();
    for(auto& [key,t]:textures) SDL_DestroyTexture(t);
    ImGui_ImplSDLRenderer3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(win);
    SDL_Quit();
}
void App::storeOptions() {
    try { storage::write(home/"options.json",options); }
    catch(const std::exception& e) {notify(e.what());}
}
void App::rememberQuestions() {
    // A cancel on the camera screen or countdown hasn't shown a question.
    // Saving once per run also keeps disk I/O out of the driving loop.
    if(game.source.empty() || game.stage==Stage::Countdown || game.stage==Stage::Ready) return;
    history.record(game.source,game.current+1);
    game.source.clear();
    try { storage::write(home/"shuffle.json",history); }
    catch(const std::exception&) {notify("Không lưu được lịch sử trộn câu hỏi.");}
}
void App::reset() {
    toast=0;
    rememberQuestions();
    finishTime=0;
    if(options.shuffle) history=storage::history(home/"shuffle.json",deck);
    game.start(deck,options,history);
    game.grid();
    arrival=0;
    resetInput();
    previous=Panel::None;
    confirm=Action::None;
}
void App::togglePause() {
    if(panel==Panel::Pause) panel=Panel::None;
    else if(panel==Panel::None) {
        panel=Panel::Pause;
    }
}
void App::answer(int target) {
    if(panel==Panel::None && game.submit(target)) sound(game.correct()?Sound::Right:Sound::Wrong);
}
void App::event(SDL_Event& e) {
    ImGui_ImplSDL3_ProcessEvent(&e);
    inputEvent(e);
    switch(e.type) {
        case SDL_EVENT_USER: fileEvent(e);break;
        case SDL_EVENT_QUIT:
        case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
            if(dialog) break;
            if(panel==Panel::Editor && draftChanged()) closeEditor();
            else running=false;
            break;
        case SDL_EVENT_WINDOW_MINIMIZED:
            minimized=true;
            if(panel==Panel::None) panel=Panel::Pause;
            stopInput();
            break;
        case SDL_EVENT_WINDOW_RESTORED: minimized=false;break;
        case SDL_EVENT_WINDOW_FOCUS_LOST:
            active=false;
            stopInput();
            if(panel==Panel::Victory && audio.stream) SDL_PauseAudioStreamDevice(audio.stream);
            if(!testing && panel==Panel::None && game.stage!=Stage::Ready) panel=Panel::Pause;
            break;
        case SDL_EVENT_WINDOW_FOCUS_GAINED:
            active=true;
            if(panel==Panel::Victory && audio.stream) SDL_ResumeAudioStreamDevice(audio.stream);
            break;
        case SDL_EVENT_MOUSE_MOTION:
            if(panel==Panel::Home && (e.motion.xrel || e.motion.yrel)) keyboardFocus=false;
            break;
        case SDL_EVENT_KEY_DOWN: {
            if(e.key.repeat || dialog) break;
            auto key=e.key.key;
            if(key==SDLK_F11) {
                SDL_SetWindowFullscreen(win,!(SDL_GetWindowFlags(win)&SDL_WINDOW_FULLSCREEN));
                break;
            }
            if(panel==Panel::Victory) {
                if(key==SDLK_ESCAPE || key==SDLK_SPACE || key==SDLK_RETURN || key==SDLK_KP_ENTER)
                    skipFinish();
                break;
            }
            if(key==SDLK_ESCAPE) {
                if(confirm!=Action::None) confirm=Action::None;
                else if(panel==Panel::Editor) closeEditor();
                else if(panel==Panel::Camera && !newRace) panel=Panel::Pause;
                else if(panel==Panel::Result || panel==Panel::Settings || panel==Panel::Camera) goHome();
                else if(panel==Panel::Home) { homeChoice=0; keyboardFocus=true; }
                else togglePause();
                break;
            }
            if(panel==Panel::Editor || confirm!=Action::None) break;
            if(e.key.mod&(SDL_KMOD_CTRL|SDL_KMOD_ALT|SDL_KMOD_GUI)) break;
            bool accept=key==SDLK_RETURN || key==SDLK_KP_ENTER || key==SDLK_SPACE;
            if(panel==Panel::Home) {
                if(accept) activateChoice(homeChoice);
                else if(key==SDLK_UP || key==SDLK_DOWN || key==SDLK_TAB) {
                    bool up=key==SDLK_UP || (key==SDLK_TAB && (e.key.mod&SDL_KMOD_SHIFT));
                    homeChoice=(homeChoice+(up?3:1))%4;
                    keyboardFocus=true;
                    sound(Sound::Select);
                }
                break;
            }
            if(panel==Panel::Settings) {
                if(accept) goHome();
                break;
            }
            if(key==SDLK_RETURN && panel==Panel::Result) {reset();break;}
            if(key==SDLK_SPACE) togglePause();
            break;
        }
    }
}
void App::update(float dt) {
    toast=std::max(0.f,toast-dt);
    if(updateInput()) return;
    if(panel==Panel::Victory) {advanceFinish(dt);return;}
    if(panel==Panel::Home) {
        menuTime+=std::min(dt,.1f);
        for(int i=0;i<4;i++) choiceGlow[i]+=((i==homeChoice?1.f:0.f)-choiceGlow[i])*(-std::expm1(-17.f*dt));
    }
    if(panel!=Panel::None) return;
    if(game.stage!=Stage::Countdown) arrival=std::min(1.f,arrival+dt*3.6f);
    int before=int(std::ceil(game.remaining));
    int lamp=int(game.time);
    auto phase=game.stage;
    game.tick(dt);
    if(phase==Stage::Countdown) {
        if(lamp<int(Race::green) && game.time>=Race::green) sound(Sound::Go);
        else if(game.time<Race::green && lamp!=int(game.time)) sound(Sound::Count);
        if(game.stage==Stage::Running) arrival=1;
    }
    if(phase==Stage::Reveal && game.stage==Stage::Running) arrival=0;
    if(game.stage==Stage::Finish) finishRace();
    else if(phase==Stage::Running && game.stage==Stage::Reveal) sound(Sound::Timeout);
    else if(game.stage==Stage::Running && game.remaining<=3 && before!=std::ceil(game.remaining)) sound(Sound::Tick);
}
void App::draw() {
    auto& io=ImGui::GetIO();
    scale=std::min(io.DisplaySize.x/1600.f,io.DisplaySize.y/900.f);
    if(scale<=0) return;
    ox=(io.DisplaySize.x-1600*scale)*.5f;
    oy=(io.DisplaySize.y-900*scale)*.5f;
    hovered=false;
    mx=(io.MousePos.x-ox)/scale;
    my=(io.MousePos.y-oy)/scale;
    clicked=ImGui::IsMouseClicked(0) && !dialog;
    dl=ImGui::GetBackgroundDrawList();
    Panel original=panel;
    bool awarded=game.earnedFinish() && (panel==Panel::Result ||
                 (panel==Panel::Editor && previous==Panel::Result));
#ifndef RACER_KEYS
    if(panel==Panel::Camera) {
        world();
        dl->AddRectFilled({0,0},io.DisplaySize,rgb(0x010a1f,116));
        cameraSetup();
    } else
#endif
    if(panel==Panel::Victory || awarded) victory();
    else if(inShowroom()) mainMenu();
    else {
        world();
        if(game.stage!=Stage::Countdown && panel!=Panel::Pause && panel!=Panel::Editor) hud();
        if(game.stage==Stage::Countdown) {
            startLights();
#ifndef RACER_KEYS
            if(panel==Panel::None) cameraHud();
#endif
        }
    }
    if(panel!=original) clicked=false;
    if(panel==Panel::Settings || panel==Panel::Pause || panel==Panel::Editor ||
       (panel==Panel::Result && !awarded && original==Panel::Result)) {
        dl->AddRectFilled({0,0},io.DisplaySize,rgb(0x010a1f,inShowroom()?81:126));
        if(panel==Panel::Settings) settings();
        else if(panel==Panel::Pause) menu();
        else if(panel==Panel::Editor) editor();
        else if(panel==Panel::Result) results();
    }
    if(toast>0) {
        rect(341,808,918,60,rgb(0x021433,245),20,cyan);
        fit(message,800,837,880,55,28);
    }
    if(hovered) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
}
void App::frame(const char* capture) {
    ImGui_ImplSDLRenderer3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
    draw();
    ImGui::Render();
    SDL_SetRenderDrawColor(renderer,3,11,45,255);
    SDL_RenderClear(renderer);
    ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(),renderer);
    if(capture) {
        auto pixels=SDL_RenderReadPixels(renderer,nullptr);
        if(!pixels || !SDL_SaveBMP(pixels,capture)) throw std::runtime_error(SDL_GetError());
        SDL_DestroySurface(pixels);
    }
    SDL_RenderPresent(renderer);
}

int main(int argc,char** argv) {
    App app;
    bool test=argc>1 && !std::strcmp(argv[1],"--self-test");
    try {
        app.init(test);
        if(test) {
            int result=app.runTests(argc>2?utf8path(argv[2]):fs::path{});
            app.shutdown();
            return result;
        }
        Uint64 last=SDL_GetTicksNS();
        while(app.running) {
            SDL_Event event;
            while(SDL_PollEvent(&event)) app.event(event);
            if(app.minimized || !app.active) {
                if(SDL_WaitEventTimeout(&event,300)) app.event(event);
                last=SDL_GetTicksNS();
                continue;
            }
            Uint64 now=SDL_GetTicksNS();
            app.update(float(now-last)*1e-9f);
            last=now;
            app.frame();
            // Sleep between presentations, never spin. Menus wake on input.
            bool live=app.live();
            int cap=live && app.panel!=Panel::Camera?60:30;
            Uint64 target=now+1000000000u/cap;
            Uint64 done=SDL_GetTicksNS();
            if(target>done) SDL_DelayNS(target-done);
            if(!live) {
                // Only the text cursor, input and notifications need menu redraws.
                int wait=ImGui::IsMouseDown(0)?15:app.panel==Panel::Editor?87:450;
                if(SDL_WaitEventTimeout(&event,wait)) app.event(event);
                if(app.live()) last=SDL_GetTicksNS();
            }
        }
        app.shutdown();
    } catch(const std::exception& e) {
        app.stopInput();
        app.audio.close();
        std::cerr<<e.what()<<std::endl;
        if(!test) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,GAME_TITLE,e.what(),nullptr);
        return 1;
    }
    return 0;
}

void App::sound(Sound s) {
    if(!options.audio) return;
    int panLane=(s==Sound::Select || s==Sound::Go)?1:game.lane;
    if(!testing) audio.play(s,panLane);
    else if(movieFrame>=0) {
        auto clip=Audio::synth(s,panLane);
        size_t p=size_t(movieFrame)*Audio::rate/movieRate*2;
        mix.resize(std::max(mix.size(),p+clip.size()));
        std::copy(clip.begin(),clip.end(),mix.begin()+p);
    }
}
