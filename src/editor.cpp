#include "app.h"
#include "question_files.h"
#include <algorithm>
#include <cstring>

namespace {
constexpr int perPage=40;
constexpr ImU32 muted=rgb(0xa9c3ec),mint=rgb(0x41f5ce),alert=rgb(0xffa7ac);
int chars(const string& s) {
    return std::count_if(s.begin(),s.end(),[](unsigned char c){return (c&192)!=128;});
}
}

void App::openEditor() {
    previous=panel;
    panel=Panel::Editor;
    edit=0;
    warning.clear();
    draft=deck;
    draftCount=options.count;
    draftShuffle=options.shuffle;
    imported.clear();
    filePath.clear();
    confirm=Action::None;
    toast=0;
}
void App::closeEditor() {
    if(dialog) return;
    if(!draftChanged()) act(Action::CloseEditor);
    else confirm=Action::CloseEditor;
}
void App::act(Action action) {
    warning.clear();
    if(action==Action::Delete && draft.size()>1) {
        draft.erase(draft.begin()+edit);
        edit=std::min(edit,int(draft.size())-1);
    } else if(action==Action::CloseEditor) {
        panel=previous;
        draft.clear();
        imported.clear();
        filePath.clear();
    } else if(action==Action::Load && !imported.empty()) {
        draft=std::move(imported);
        edit=0;
        notify("Đã nhập "+std::to_string(draft.size())+" câu. Chọn “Lưu và chơi” để sử dụng.");
    } else if(action==Action::Reset) {
        edit=0;
        draft=Deck(1);
        draft[0].key=-1;
    } else if(action==Action::Sample) {
        try {draft=storage::load(assets/"stem.json");edit=0;}
        catch(...) {warning="Không đọc được bộ câu hỏi mẫu.";}
    }
    confirm=Action::None;
}
bool App::validate() {
    for(int i=0;i<int(draft.size());++i) {
        auto err=storage::error(draft[i]);
        if(!err.empty()) {
            edit=i;
            warning="Câu "+std::to_string(i+1)+" – "+err;
            return false;
        }
    }
    warning.clear();
    return true;
}
void App::questionPicker() {
    int count=int(draft.size()),last=(count-1)/perPage;
    int cols=count<=15?5:8;
    int rows=std::min(5,(count+cols-1)/cols);
    float h=240+rows*67,y=(900-h)/2;
    modal(392,y,816,h,"Chọn câu hỏi");
    icon(Icon::X,1151,y+55,29,cyan);
    if(hit(1121,y+25,60,60) && clicked) confirm=Action::None;
    int start=jumpPage*perPage;
    for(int i=0;i<perPage && i+start<count;i++) {
        int j=start+i;
        int colsInRow=std::min(cols,count-start-(i/cols)*cols);
        float x=800+(i%cols-(colsInRow-1)*.5f)*92;
        if(button(std::to_string(j+1),x-40,y+134+(i/cols)*67,80,54,j==edit)) {
            edit=j;
            warning.clear();
            confirm=Action::None;
        }
    }
    if(last) {
        if(button("Trước",437,y+h-80,139,49,false,Icon::Left,jumpPage>0)) --jumpPage;
        text(std::to_string(jumpPage+1)+" / "+std::to_string(last+1),800,y+h-55,26,muted);
        if(button("Sau",1024,y+h-80,139,49,false,Icon::Right,jumpPage<last)) ++jumpPage;
    } else if(button("Quay lại",681,y+h-80,238,49)) confirm=Action::None;
}
void App::editor() {
    if(questionFiles::prompt(*this)) return;
    if(confirm!=Action::Load && !imported.empty()) imported.clear();
    if(confirm==Action::Jump) {questionPicker();return;}
    if(confirm!=Action::None) {
        bool del=confirm==Action::Delete,close=confirm==Action::CloseEditor,load=confirm==Action::Load;
        string title=del?"Xóa câu "+std::to_string(edit+1)+"?":close?"Bỏ thay đổi?":
                     load?"Nhập đề mới?":confirm==Action::Reset?"Tạo bộ mới?":"Dùng bộ mẫu?";
        modal(437,236,726,420,title);
        text(del?"Câu hỏi này sẽ bị xóa khỏi bản nháp.":close?"Các thay đổi chưa lưu sẽ bị bỏ.":
             load?"Thay bản nháp chưa lưu bằng "+std::to_string(imported.size())+" câu mới?":
             "Bản nháp hiện tại sẽ được thay thế.",800,404,30);
        text("Bộ đã lưu chỉ thay đổi khi nhấn “Lưu và chơi”.",800,456,25,muted,.5f,false);
        string accept=del?"Xóa câu":close?"Bỏ thay đổi":load?"Nhập đề":
                      confirm==Action::Reset?"Tạo bộ mới":"Dùng bộ mẫu";
        if(button("Quay lại",492,531,283,65)) confirm=Action::None;
        else if(button(accept,824,531,283,65,true)) act(confirm);
        return;
    }
    modal(264,50,1072,800,"Bộ câu hỏi");
    if(hit(1250,77,60,60)) {
        circle(1280,107,26,rgb(0x235797));
        if(clicked) {closeEditor();return;}
    }
    icon(Icon::X,1280,107,30,cyan);
    int count=int(draft.size());
    if(button("Thêm câu",312,182,204,56,false,Icon::Plus,count<maxQuestions) && validate()) {
        edit=count++;
        draft.emplace_back().key=-1;
        warning.clear();
    }
    if(count==maxQuestions) text("Tối đa "+std::to_string(maxQuestions)+" câu",414,253,19,muted);
    for(int side:{-1,1}) {
        float x=800+158*side;
        bool enabled=edit+side>=0 && edit+side<count;
        bool over=enabled && hit(x-29,182,58,56);
        rect(x-27,183,54,54,over?rgb(0x1b4985):rgb(0x0e1b3e),10,
             over?cyan:enabled?rgb(0x40689b):rgb(0x293e64),1.5f);
        for(int dir:{-1,1}) line(x+side*5,210,x-side*5,210+dir*10,enabled?cyan:rgb(0x546689),3.5f);
        if(over && clicked) {edit+=side;warning.clear();}
    }
    bool pick=count>1 && hit(686,182,228,56);
    if(pick) {
        rect(686,182,228,56,rgb(0x183a72),8);
        if(clicked) {jumpPage=edit/perPage;confirm=Action::Jump;}
    }
    text("Câu "+std::to_string(edit+1)+" / "+std::to_string(count),count>1?787:800,210,count>99?26:31);
    if(count>1) {
        line(881,207,889,215,cyan,3);
        line(889,215,897,207,cyan,3);
    }
    bool remove=count>1 && hit(1160,182,128,56);
    ImU32 bin=count==1?rgb(0x6c7e9d):remove?white:alert;
    if(remove && clicked) confirm=Action::Delete;
    icon(Icon::Bin,1182,210,24,bin);
    text("Xóa câu",1205,210,25,bin,0);

    auto& q=draft.at(edit);
    text("Nội dung câu hỏi",312,281,27,white,0);
    text("Phương án trả lời",312,411,27,white,0);
    text("Chọn đáp án đúng",1288,411,24,muted,1,false);
    ImGui::SetNextWindowPos(pos(310,305));
    ImGui::SetNextWindowSize({980*scale,365*scale});
    ImGui::Begin("##inputs",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoMove|
        ImGuiWindowFlags_NoBackground|ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PushID(edit);
    float f=roundf(29*scale);
    ImGui::PushFont(bold,f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,{17*scale,(62*scale-f)/2});
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding,6*scale);
    ImGui::PushStyleColor(ImGuiCol_FrameBg,ImU32(0));
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered,ImU32(0));
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive,ImU32(0));
    auto field=[&](const char* id,string& value,const char* hint,float x,float y,float w) {
        char buf[1024]{};
        std::memcpy(buf,value.c_str(),std::min(value.size(),sizeof(buf)-1));
        ImGui::SetCursorScreenPos(pos(x,y));
        ImGui::SetNextItemWidth(w*scale);
        if(ImGui::InputTextWithHint(id,hint,buf,sizeof(buf))) {
            value=buf;
            warning.clear();
        }
        return ImGui::IsItemActive();
    };
    bool active=field("##question",q.text,"Nhập câu hỏi…",312,309,976);
    rect(312,309,976,62,rgb(0x06122d),9,active?cyan:rgb(0x345382),2);
    int len=chars(q.text);
    text(std::to_string(len)+" / 120",1288,281,23,len>120?alert:muted,1,false);
    for(int i=0;i<3;i++) {
        float y=441+i*80;
        bool over=hit(312,y,78,62) || hit(1140,y,148,62);
        if(over && clicked) {q.key=i;warning.clear();}
        bool selected=q.key==i;
        ImGui::PushID(i);
        bool focus=field("##answer",q.answers[i],"Nhập phương án…",391,y,739);
        ImGui::PopID();
        int n=chars(q.answers[i]);
        rect(312,y,976,62,selected?rgb(0x073545):rgb(0x06122d),9,
             focus?cyan:selected?mint:over?rgb(0x5291c1):rgb(0x345382),2);
        text(letters[i],351,y+31,31,hues[i]);
        line(390,y+13,390,y+49,selected?rgb(0x24757c):rgb(0x304971),1.5f);
        if(focus || n>40) text(std::to_string(n)+" / 40",1213,y+31,21,n>40?alert:muted,1,false);
        else if(selected) text("Đúng",1213,y+31,23,mint,1);
        circle(1249,y+31,17,selected?mint:0,selected?0:over?white:rgb(0x749ac9),2.5f);
        if(selected) icon(Icon::Check,1249,y+31,22,rgb(0x05203a));
    }
    ImGui::PopStyleColor(3);ImGui::PopStyleVar(2);ImGui::PopFont();ImGui::PopID();ImGui::End();
    if(!warning.empty()) fit(warning,800,697,974,56,25,2,alert);
    else {
        text("Số câu mỗi lượt",312,696,27,white,0);
        if(button(draftShuffle?"Trộn câu  •  Bật":"Trộn câu  •  Tắt",542,673,235,46,draftShuffle))
            draftShuffle=!draftShuffle;
        draftCount=countSelector(draftCount,count,1288,696);
    }
    line(312,728,1288,728,rgb(0x294374),1.5f);
    auto link=[&](float x,float w,const char* label,Action action) {
        bool over=hit(x,754,w,56);
        text(label,x+w/2,782,26,over?cyan:muted);
        if(over && clicked) confirm=action;
    };
    link(296,159,"Tạo bộ mới",Action::Reset);
    line(461,769,461,795,rgb(0x395781),2);
    link(469,120,"Bộ mẫu",Action::Sample);
    if(button("Nhập đề",621,754,163,56,false,Icon::Down)) files(false);
    if(button("Xuất đề",797,754,163,56,false,Icon::Up)) files(true);
    if(button("Lưu và chơi",982,750,306,66,true,Icon::Next) && validate()) {
        try {
            auto path=home/"questions.json";
            storage::write(path,draft);
            deck=storage::load(path);
            draft.clear();
            bool changed=draftCount!=options.count || draftShuffle!=options.shuffle;
            options.count=draftCount;
            options.shuffle=draftShuffle;
            reset();
            if(changed) storeOptions();
        } catch(const std::exception& e) { warning=e.what(); }
    }
}
