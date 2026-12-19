#pragma once
#include "devices.h"
#ifndef RACER_KEYS
#include "motion.h"
#include <bitset>
#endif
#include <imgui.h>
#include <unordered_map>
#include <optional>

constexpr ImU32 rgb(unsigned hex,int a=255) {
    return IM_COL32((hex>>16)&255,(hex>>8)&255,hex&255,a);
}
constexpr ImU32 white=rgb(0xffffff), cyan=rgb(0x77ebff), gold=rgb(0xffdc31);
constexpr ImU32 hues[3]={rgb(0x19eaff),rgb(0xffc636),rgb(0xe668ff)};
constexpr const char* letters[]={"A","B","C"};
using V=ImVec2;
enum class Panel { Home, Settings, Camera, None, Pause, Editor, Victory, Result };
enum class Action { None, CloseEditor, Reset, Sample, Delete, Jump, Leave,
                    Load, ImportPath, ExportPath, Overwrite };
enum class Icon { Next, Pause, Volume, Mute, File, Left, Right, Enter, Full, X, Check, Plus, Bin, Up, Down, Arrow, Restart };
struct App {
    SDL_Window* win=nullptr;
    SDL_Renderer* renderer=nullptr;
    std::unordered_map<string, SDL_Texture*> textures;
    SDL_Texture* tex(const string&);
    fs::path assets,home;
    bool running=true, hovered=false, clicked=false, minimized=false;
    bool active=true, testing=false;
    Options options;
    Race game;
    DrawHistory history;
    void rememberQuestions();
    Deck deck, draft, imported;
    bool dialog=false;
    string filePath;
    void files(bool saving);
    void loadDraft(const fs::path&);
    void exportDraft(fs::path);
    void fileEvent(const SDL_Event&);
    Panel panel=Panel::Home, previous=Panel::None;
    Action confirm=Action::None;
    int edit=0,jumpPage=0,draftCount=0;
    bool draftShuffle=false;
    bool draftChanged() const {return draft!=deck || draftCount!=options.count || draftShuffle!=options.shuffle;}
    string message,warning;
    float toast=0, arrival=1;
    Audio audio;
    void resetInput();
    bool updateInput();
    void inputEvent(const SDL_Event&);
    void stopInput();
    void pauseHints();
    bool gateFocus(int lane,float x,float y,float w,float h);
    void drawInput(float dy);
    bool newRace=false;
#ifndef RACER_KEYS
    Motion motion;
    std::bitset<3> testedLanes;
    GestureHold::Mode gestureMode() const;
    void openCamera(bool next=false);
    void beginRace();
    void motionInput(int lane);
    void cameraSetup();
    void testGates();
    void cameraHud();
    void cameraView(float x,float y,float w,float h);
    void armIcon(int lane,float x,float y,float size,ImU32 color);
#endif
    ImDrawList* dl=nullptr;
    ImFont *heavy=nullptr,*bold=nullptr;
    float scale=1,ox=0,oy=0;
    float mx=-1,my=-1;
    V pos(float x,float y) const {return {x*scale+ox,y*scale+oy};}
    void line(float,float,float,float,ImU32,float=2);
    void rect(float,float,float,float,ImU32,float=0,ImU32=0,float=2);
    void circle(float,float,float,ImU32,ImU32=0,float=2);
    void pic(const string&,float,float,float,float,ImU32=white,float angle=0,float pivotX=0,float pivotY=0);
    void icon(Icon,float,float,float,ImU32=white);
    void plate(float,float,float,float,bool=false,float=21);
    void text(const string&,float,float,float,ImU32=white,float=.5f,bool=true,bool=false);
    void fit(const string&,float,float,float,float,float,int=2,ImU32=white);
    bool hit(float,float,float,float);
    bool button(const string&,float,float,float,float,bool=false,std::optional<Icon> = {},bool=true);
    bool roundButton(Icon,float,float);
    void init(bool headless);
    void shutdown();
    void event(SDL_Event&);
    void update(float dt);
    void draw();
    void world();
    void hud();
    void startLights();
    void effects();
    void car(float,float,float,bool showroom=false,float celebration=-1.f);
    float finishTime=0;
    double finishStart=0;
    void finishRace();
    void advanceFinish(float);
    void victory();
    void skipFinish();
    bool live() const {
        return panel==Panel::None || panel==Panel::Camera || panel==Panel::Home || panel==Panel::Victory;
    }
    void wing(float,float,float,float,float,float);
    float menuTime=0;
    int homeChoice=0;
    bool keyboardFocus=true;
    std::array<float,4> choiceGlow{1,0,0,0};
    bool inShowroom() const {
        return panel==Panel::Home || panel==Panel::Settings ||
               (panel==Panel::Editor && previous==Panel::Home);
    }
    void goHome();
    void mainMenu();
    void activateChoice(int index);
    void settings();
    int countSelector(int limit,int total,float right,float y);
    void menu();
    void editor();
    void results();
    void modal(float,float,float,float,const string&);
    void reset();
    void togglePause();
    void sound(Sound s);
    static constexpr int movieRate=60;
    int movieFrame=-1;
    std::vector<float> mix;
    void road();
    void flags();
    void storeOptions();
    void answer(int lane);
    void openEditor();
    void closeEditor();
    void act(Action);
    bool validate();
    void questionPicker();
    void cutPanel(float,float,float,float,float,ImU32,ImU32,ImU32);
    void notify(string msg){message=std::move(msg);toast=3.8f;}
    void frame(const char* capture=nullptr);
    int runTests(const fs::path&);
};
