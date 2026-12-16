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
    SDL_SetAppMetadata("STEM Racer","1.0.0","vn.pytalents.stemracer");
    if(!SDL_Init(SDL_INIT_VIDEO)) throw std::runtime_error(SDL_GetError());
    assets=utf8path(SDL_GetBasePath())/"assets";
    if(!testing) {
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
    win=SDL_CreateWindow("STEM Racer  |  PY Talents",testing?1600:1280,testing?900:720,SDL_WINDOW_RESIZABLE|SDL_WINDOW_HIDDEN);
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
    tex("kart");
    if(!testing) {
        SDL_MaximizeWindow(win);
        SDL_ShowWindow(win);
    }
}
void App::shutdown() {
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
void App::reset() {
    game.start(deck,options);
    game.stage=Stage::Running;
    arrival=1;
    panel=Panel::None;
    toast=0;
    sound(Sound::Go);
}
void App::togglePause() {
    if(panel==Panel::Pause) panel=Panel::None;
    else if(panel==Panel::None) panel=Panel::Pause;
}
void App::answer(int target) {
    if(panel==Panel::None && game.submit(target)) sound(game.correct()?Sound::Right:Sound::Wrong);
}
void App::event(SDL_Event& e) {
    ImGui_ImplSDL3_ProcessEvent(&e);
    switch(e.type) {
        case SDL_EVENT_QUIT:
        case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
            if(panel==Panel::Editor && draft!=deck) closeEditor();
            else running=false;
            break;
        case SDL_EVENT_WINDOW_MINIMIZED: minimized=true;break;
        case SDL_EVENT_WINDOW_RESTORED: minimized=false;break;
        case SDL_EVENT_WINDOW_FOCUS_LOST:
            active=false;
            if(!testing && panel==Panel::None && game.stage!=Stage::Ready) panel=Panel::Pause;
            break;
        case SDL_EVENT_WINDOW_FOCUS_GAINED: active=true;break;
        case SDL_EVENT_DROP_FILE:
            if(!dialog && e.drop.data) {
                if(panel!=Panel::Editor) openEditor();
                loadDraft(utf8path(e.drop.data));
            }
            break;
        case SDL_EVENT_USER:
            dialog=false;
            if(e.user.code<0) warning="Không mở được hộp chọn tệp. Có thể thả tệp JSON vào cửa sổ.";
            if(e.user.data1) {
                fs::path path=utf8path(static_cast<char*>(e.user.data1));
                SDL_free(e.user.data1);
                if(e.user.code==1) {
                    try {
                        if(!path.has_extension()) path+=".json";
                        storage::write(path,draft);
                        notify("Đã xuất bộ câu hỏi.");
                    } catch(const std::exception& ex) { warning=ex.what(); }
                } else loadDraft(path);
            }
            break;
        case SDL_EVENT_KEY_DOWN: {
            if(e.key.repeat || dialog) break;
            auto key=e.key.key;
            if(key==SDLK_F11) {
                SDL_SetWindowFullscreen(win,!(SDL_GetWindowFlags(win)&SDL_WINDOW_FULLSCREEN));
                break;
            }
            if(key==SDLK_ESCAPE) {
                if(confirm!=Action::None) confirm=Action::None;
                else if(panel==Panel::Editor) closeEditor();
                else togglePause();
                break;
            }
            if(panel==Panel::Editor) break;
            if(e.key.mod&(SDL_KMOD_CTRL|SDL_KMOD_ALT|SDL_KMOD_GUI)) break;
            if(key==SDLK_RETURN && panel==Panel::Result) {reset();break;}
            if(key==SDLK_SPACE) {
                if(panel==Panel::None && game.stage==Stage::Ready) {
                    game.stage=Stage::Running;
                    sound(Sound::Go);
                } else togglePause();
            }
            if(panel==Panel::None) {
                if(key==SDLK_LEFT || key==SDLK_A) answer(0);
                if(key==SDLK_UP || key==SDLK_W) answer(1);
                if(key==SDLK_RIGHT || key==SDLK_D) answer(2);
            }
            break;
        }
    }
}
void App::update(float dt) {
    toast=std::max(0.f,toast-dt);
    if(panel!=Panel::None) return;
    arrival=std::min(1.f,arrival+dt*3.6f);
    int before=int(std::ceil(game.remaining));
    auto phase=game.stage;
    game.tick(dt);
    if(phase==Stage::Reveal && game.stage==Stage::Running) arrival=0;
    if(game.stage==Stage::Finish) { panel=Panel::Result; sound(game.lives>0?Sound::Win:Sound::Loss); }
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
    world();
    hud();
    if(panel!=original) clicked=false;
    if(panel!=Panel::None) {
        dl->AddRectFilled({0,0},io.DisplaySize,rgb(0x010b29,184));
        if(panel==Panel::Pause) menu();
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
    auto bg=tex("track");
    if(!SDL_RenderTexture(renderer,bg,nullptr,nullptr)) throw std::runtime_error(SDL_GetError());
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
            int cap=app.options.eco?30:60;
            if(app.panel!=Panel::None) cap=30;
            if(app.game.stage==Stage::Ready) cap=std::min(cap,30);
            Uint64 target=now+1000000000u/cap;
            Uint64 done=SDL_GetTicksNS();
            if(target>done) SDL_DelayNS(target-done);
            if(app.panel!=Panel::None) {
                // Only the text cursor, input and notifications need menu redraws.
                int wait=app.panel==Panel::Editor?87:450;
                if(SDL_WaitEventTimeout(&event,wait)) app.event(event);
                if(app.panel==Panel::None) last=SDL_GetTicksNS();
            }
        }
        app.shutdown();
    } catch(const std::exception& e) {
        std::cerr<<e.what()<<std::endl;
        if(!test) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"STEM Racer",e.what(),nullptr);
        return 1;
    }
    return 0;
}

void App::sound(Sound s) {
    if(!options.audio) return;
    if(!testing) audio.play(s,game.lane);
    else if(movieFrame>=0) {
        auto clip=Audio::synth(s,game.lane);
        size_t p=size_t(movieFrame)*Audio::rate/30*2;
        mix.resize(std::max(mix.size(),p+clip.size()));
        std::copy(clip.begin(),clip.end(),mix.begin()+p);
    }
}
