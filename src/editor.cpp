#include "app.h"
#include <algorithm>
#include <cstring>
#include <stdexcept>

namespace {
constexpr int rows=8;
void SDLCALL fileResult(void* mode,const char* const* paths,int) {
    SDL_Event event{};
    event.type=SDL_EVENT_USER;
    event.user.code= !paths ? -1 : mode ? 1 : 0;
    if(paths && paths[0]) event.user.data1=SDL_strdup(paths[0]);
    if(!SDL_PushEvent(&event)) SDL_free(event.user.data1);
}
}

void App::openEditor() {
    previous=panel;
    panel=Panel::Editor;
    edit=first=0;
    warning.clear();
    draft=deck;
    confirm=Action::None;
    toast=0;
}
void App::closeEditor() {
    if(dialog) return;
    if(deck==draft) act(Action::CloseEditor);
    else confirm=Action::CloseEditor;
}
void App::loadDraft(const fs::path& path) {
    try {
        imported=storage::load(path);
        if(draft!=deck) confirm=Action::Load;
        else act(Action::Load);
    } catch(const std::exception& e) {warning=e.what();}
}
void App::files(bool saving) {
    static constexpr SDL_DialogFileFilter filter[]={{"JSON","json"}};
    static int saveTag;
    dialog=true;
    warning.clear();
    if(saving) SDL_ShowSaveFileDialog(fileResult,&saveTag,win,filter,1,"stem.json");
    else SDL_ShowOpenFileDialog(fileResult,nullptr,win,filter,1,nullptr,false);
}
void App::act(Action action) {
    warning.clear();
    if(action==Action::Delete) {
        draft.erase(draft.begin()+edit);
        edit=std::min(edit,int(draft.size())-1);
        if(first>0 && first+rows>int(draft.size())) --first;
    } else if(action==Action::CloseEditor) {
        panel=previous;
        draft.clear();
    } else {
        edit=first=0;
        if(action==Action::Reset) draft=Deck(1);
        else if(action==Action::Load) draft=std::move(imported);
        else if(action==Action::Sample) {
            try {draft=storage::load(assets/"stem.json");}
            catch(...) {warning="Không đọc được tệp câu hỏi mẫu.";}
        }
    }
    confirm=Action::None;
}
bool App::validate() {
    for(int i=0;i<int(draft.size());++i) {
        auto err=storage::error(draft[i]);
        if(!err.empty()) {
            edit=i;
            first=std::min(edit,std::max(0,int(draft.size())-rows));
            warning="Câu "+std::to_string(i+1)+" – "+err;
            return false;
        }
    }
    warning.clear();
    return true;
}
void App::editor() {
    if(confirm!=Action::None) {
        modal(437,236,726,420,confirm==Action::Delete?"Xóa câu hỏi?":
              confirm==Action::CloseEditor?"Bỏ thay đổi?":"Thay bộ đang soạn?");
        text(confirm==Action::Delete?"Câu "+std::to_string(edit+1)+" sẽ bị xóa khỏi bản nháp.":
            confirm==Action::CloseEditor?"Các thay đổi chưa lưu sẽ bị bỏ.":"Bản nháp hiện tại sẽ được thay thế.",800,405,32);
        text("Bộ đã lưu chỉ thay đổi khi bạn nhấn “Lưu và chơi”.",800,456,26,cyan,.5f,false);
        if(button("Quay lại",492,531,283,65)) confirm=Action::None;
        if(button("Xác nhận",824,531,283,65,true)) act(confirm);
        return;
    }
    float baseX=163,baseY=57;
    modal(baseX,baseY,1274,786,"Bộ câu hỏi");
    rect(198,86,226,57,white,10);
    pic("brand",209,93,204,43);
    if(hit(1354,88,55,55)) {
        circle(1381,115,25,rgb(0x225495));
        if(clicked) { closeEditor(); return; }
    }
    icon(Icon::X,1381,115,28);
    int count=int(draft.size());
    text(std::to_string(count)+" câu",204,209,33,white,0);
    if(button("Thêm câu",403,183,169,47,false,Icon::Plus,count<maxQuestions)) {
        edit=count++;
        draft.emplace_back();
        first=std::max(0,count-rows);
        warning.clear();
    }
    auto& io=ImGui::GetIO();
    if(mx>=190 && mx<598 && my>=235 && my<705)
        first=std::clamp(first-int(io.MouseWheel*2),0,std::max(0,count-rows));
    for(int n=0;n<rows && n+first<count;n++) {
        int j=first+n;
        auto& q=draft[j];
        float y=249+n*55;
        bool over=hit(200,y,373,50);
        if(over && clicked) {edit=j;warning.clear();}
        rect(200,y,373,50,j==edit?rgb(0x124f9a):over?rgb(0x163d70):rgb(0x0e2b5a),12,j==edit?cyan:0,1.5f);
        text(std::to_string(j+1),230,y+25,23,q.text.empty()?gold:cyan);
        string summary=q.text.empty()?"Chưa có nội dung":q.text;
        auto f=std::round(23*scale);
        if(bold->CalcTextSizeA(f,10000,0,summary.c_str()).x>289*scale) {
            auto cut=bold->CalcWordWrapPosition(f,summary.c_str(),summary.c_str()+summary.size(),266*scale);
            summary=summary.substr(0,cut-summary.c_str())+"…";
        }
        text(summary,260,y+25,23,white,0,false);
    }
    if(count>rows) {
        float bar=435.f*rows/count;
        rect(580,249,5,435,rgb(0x14366d),2);
        rect(580,249+(435-bar)*first/(count-rows),5,bar,rgb(0x59c3f3),2);
    }
    line(603,182,603,700,rgb(0x21477d));
    if(button("Trước",201,700,108,42,false,{},first>0)) first=std::max(0,first-rows);
    text(std::to_string(first+1)+" – "+std::to_string(std::min(first+rows,count)),386,721,23,cyan);
    if(button("Sau",463,700,108,42,false,{},first+rows<count)) first=std::min(count-rows,first+rows);
    auto& q=draft.at(edit);
    text("Câu "+std::to_string(edit+1),639,210,34,white,0);
    if(button("Xóa câu",1230,182,163,47,false,Icon::Bin,count>1)) confirm=Action::Delete;
    text("Nội dung câu hỏi",639,267,27,cyan,0);
    text("Tối đa 120 ký tự",1392,267,23,rgb(0x9ebde6),1,false);
    text("Chọn chữ cái của đáp án đúng",639,382,27,cyan,0);
    text("Tối đa 40 ký tự mỗi đáp án",1392,382,23,rgb(0x9ebde6),1,false);
    ImGui::SetNextWindowPos(pos(621,284));
    ImGui::SetNextWindowSize({789*scale,368*scale});
    ImGui::Begin("##inputs",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoMove|
        ImGuiWindowFlags_NoBackground|ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PushID(edit);
    float f=roundf(28*scale);
    ImGui::PushFont(bold,f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,{15*scale,(59*scale-f)/2});
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding,12*scale);
    auto field=[&](const char* id,string& value,const char* hint,float x,float y,float w) {
        char buf[1024]{};
        std::memcpy(buf,value.c_str(),std::min(value.size(),sizeof(buf)-1));
        ImGui::SetCursorScreenPos(pos(x,y));
        ImGui::SetNextItemWidth(w*scale);
        if(ImGui::InputTextWithHint(id,hint,buf,sizeof(buf))) {
            value=buf;
            warning.clear();
        }
        rect(x-1,y-1,w+2,61,0,13,ImGui::IsItemActive()?cyan:rgb(0x32649c),2);
    };
    field("##question",q.text,"Nhập câu hỏi STEM...",639,289,751);
    for(int i=0;i<3;i++) {
        float y=407+i*80;
        bool over=hit(639,y,62,59);
        if(over && clicked) q.key=i;
        bool chosen=q.key==i;
        rect(639,y,62,59,chosen?rgb(0x0fa57b):over?rgb(0x1a5186):rgb(0x103365),13,chosen?rgb(0x69ffbd):hues[i]);
        text(letters[i],670,y+29,32);
        ImGui::PushID(i);field("##answer",q.answers[i],"Nhập đáp án...",717,y,673);ImGui::PopID();
        if(chosen) {
            circle(699,y+3,13,rgb(0x59ffbc));
            icon(Icon::Check,699,y+3,16,rgb(0x042843));
        }
    }
    ImGui::PopStyleVar(2);ImGui::PopFont();ImGui::PopID();ImGui::End();
    if(!warning.empty()) fit(warning,1018,680,764,65,26,2,rgb(0xffba76));
    else text("Đáp án đúng   •   "+string(letters[q.key]),640,674,26,rgb(0x76fac5),0);

    if(button("Tạo bộ mới",201,766,184,49)) confirm=Action::Reset;
    if(button("Bộ mẫu",403,766,168,49)) confirm=Action::Sample;
    if(button("Nhập JSON",639,756,204,59,false,Icon::Down)) files(false);
    if(button("Xuất JSON",856,756,200,59,false,Icon::Up) && validate()) files(true);
    if(button("Lưu và chơi",1074,756,315,59,true,Icon::Next) && validate()) {
        try {
            auto path=home/"questions.json";
            storage::write(path,draft);
            deck=storage::load(path);
            draft.clear();
            reset();
        } catch(const std::exception& e) { warning=e.what(); }
    }
}
