#include "identity.h"
#include "app.h"
#include "question_files.h"
#include <atomic>
#include <memory>

namespace {
constexpr int openEvent=0x535201, saveEvent=0x535202;
constexpr char defaultName[]="Bo-cau-hoi.json";
// Only one chooser can be pending. If the SDL queue fills, the editor
// recovers on its next frame instead of remaining locked indefinitely.
std::atomic<int> undelivered{0};
void selected(int code,const char* const* paths) {
    SDL_Event event{};
    event.type=SDL_EVENT_USER;
    event.user.code=code;
    if(paths && paths[0]) event.user.data1=SDL_strdup(paths[0]);
    if(!paths || (paths[0] && !event.user.data1)) event.user.code=-code;
    if(!SDL_PushEvent(&event)) {
        SDL_free(event.user.data1);
        undelivered.store(code);
    }
}
fs::path utf8Path(const char* value) {
    return fs::path(reinterpret_cast<const char8_t*>(value));
}
bool isJson(const fs::path& path) {
    return SDL_strcasecmp(storage::utf8(path.extension()).c_str(),".json")==0;
}
void manualEntry(App& app,bool saving) {
    app.dialog=false;
    app.confirm=saving?Action::ExportPath:Action::ImportPath;
    app.filePath.clear();
    if(saving) {
        const char* folder=SDL_GetUserFolder(SDL_FOLDER_DOCUMENTS);
        if(!folder) folder=SDL_GetUserFolder(SDL_FOLDER_HOME);
        if(folder) app.filePath=storage::utf8(utf8Path(folder)/defaultName);
    }
}
}

void SDLCALL questionFiles::opened(void*,const char* const* paths,int) {selected(openEvent,paths);}
void SDLCALL questionFiles::saved(void*,const char* const* paths,int) {selected(saveEvent,paths);}

void App::files(bool saving) {
    if(dialog || panel!=Panel::Editor || (saving && !validate())) return;
    dialog=true;
    toast=0;
    warning.clear();
    static constexpr SDL_DialogFileFilter filter[]={{"Bộ câu hỏi " GAME_TITLE " (*.json)","json"}};
    if(saving) SDL_ShowSaveFileDialog(questionFiles::saved,nullptr,win,filter,1,defaultName);
    else SDL_ShowOpenFileDialog(questionFiles::opened,nullptr,win,filter,1,nullptr,false);
}

void App::fileEvent(const SDL_Event& e) {
    int code=e.user.code;
    if(code!=openEvent && code!=saveEvent && code!=-openEvent && code!=-saveEvent) return;
    std::unique_ptr<void,decltype(&SDL_free)> path(e.user.data1,SDL_free);
    if(!dialog || panel!=Panel::Editor) return;
    dialog=false;
    if(code<0) {manualEntry(*this,code==-saveEvent);return;}
    if(!path) return; // The user cancelled.
    try {
        auto p=utf8Path(static_cast<const char*>(path.get()));
        if(code==saveEvent) exportDraft(p);
        else loadDraft(p);
    } catch(const fs::filesystem_error&) {warning="Đường dẫn không hợp lệ.";}
}

void App::loadDraft(const fs::path& path) {
    imported.clear();
    toast=0;
    warning.clear();
    try {
        if(!isJson(path)) {warning="Chọn tệp câu hỏi có đuôi .json.";return;}
        imported=storage::load(path);
        if(draft!=deck && draft!=imported) confirm=Action::Load;
        else act(Action::Load);
    } catch(const std::exception& e) {warning="Không thể nhập đề. "+string(e.what());}
}

void App::exportDraft(fs::path path) {
    toast=0;
    if(!validate()) return;
    bool overwrite=confirm==Action::Overwrite;
    confirm=Action::None;
    try {
        if(!path.has_extension()) path+=".json";
        if(!isJson(path)) {warning="Hãy đặt tên tệp có đuôi .json.";return;}
        auto dest=fs::weakly_canonical(fs::absolute(path));
        // The game only changes its own deck and options through the normal
        // save actions, never as a side effect of exporting an editable draft.
        for(const auto& reserved:{home/"questions.json",home/"options.json",assets/"stem.json"}) {
            if(dest==fs::weakly_canonical(reserved) ||
               (fs::exists(dest) && fs::exists(reserved) && fs::equivalent(dest,reserved))) {
                warning="Đây là tệp của trò chơi. Hãy chọn tên hoặc thư mục khác.";
                return;
            }
        }
        if(fs::exists(path)) {
            if(!fs::is_regular_file(path)) {warning="Hãy chọn một tệp .json.";return;}
            // Appending .json may select a different file than the one
            // shown in the native chooser. Confirm the final path here.
            if(!overwrite || filePath!=storage::utf8(path)) {
                filePath=storage::utf8(path);
                confirm=Action::Overwrite;
                return;
            }
        }
        storage::write(path,draft);
        notify("Đã xuất "+std::to_string(draft.size())+" câu hỏi ra tệp .json.");
    } catch(const fs::filesystem_error&) {warning="Không thể ghi vào đường dẫn này. Hãy chọn thư mục khác.";}
    catch(const std::exception& e) {warning="Không thể xuất đề. "+string(e.what());}
}

bool questionFiles::prompt(App& app) {
    if(app.dialog) {
        if(int code=undelivered.exchange(0)) manualEntry(app,code==saveEvent);
        else {
            app.modal(437,307,726,286,"Chọn tệp");
            app.text("Hãy chọn tệp trong cửa sổ hệ thống.",800,490,30);
            return true;
        }
    }
    if(app.confirm==Action::Overwrite) {
        app.modal(388,236,824,420,"Ghi đè tệp?");
        app.text("Nội dung tệp này sẽ được thay thế.",800,390,30);
        string name=app.filePath;
        if(name.size()>116) {
            size_t i=name.size()-108;
            while((name[i]&192)==128) ++i;
            name="…"+name.substr(i);
        }
        app.fit(name,800,456,730,91,24,3,cyan);
        if(app.button("Quay lại",492,531,283,65)) app.confirm=Action::None;
        if(app.button("Ghi đè",824,531,283,65,true)) app.exportDraft(utf8Path(app.filePath.c_str()));
        return true;
    }
    if(app.confirm!=Action::ImportPath && app.confirm!=Action::ExportPath) return false;
    bool saving=app.confirm==Action::ExportPath;
    app.modal(321,197,958,506,saving?"Xuất đề":"Nhập đề");
    app.text("Không mở được hộp chọn tệp của hệ thống.",800,352,30);
    app.text("Nhập hoặc dán đường dẫn đầy đủ đến tệp .json.",800,394,26,cyan,.5f,false);
    ImGui::SetNextWindowPos(app.pos(367,430));
    ImGui::SetNextWindowSize({866*app.scale,68*app.scale});
    ImGui::Begin("##filePath",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoMove|
        ImGuiWindowFlags_NoBackground|ImGuiWindowFlags_NoSavedSettings);
    ImGui::PushFont(app.bold,std::round(27*app.scale));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,{15*app.scale,16*app.scale});
    ImGui::SetNextItemWidth(866*app.scale);
    if(ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
    char buf[4096]{};
    SDL_strlcpy(buf,app.filePath.c_str(),sizeof buf);
    bool enter=ImGui::InputTextWithHint("##path","Đường dẫn tệp .json",buf,sizeof buf,
                                        ImGuiInputTextFlags_AutoSelectAll|ImGuiInputTextFlags_EnterReturnsTrue);
    app.filePath=buf;
    ImGui::PopStyleVar();ImGui::PopFont();ImGui::End();
    if(!app.warning.empty()) app.fit(app.warning,800,536,862,63,25,2,rgb(0xffa7ac));
    if(app.button("Hủy",492,586,283,65)) {app.confirm=Action::None;app.warning.clear();}
    else if(app.button(saving?"Xuất đề":"Nhập đề",824,586,283,65,true) || enter) {
        auto action=app.confirm;
        try {
            auto path=utf8Path(app.filePath.c_str());
            if(!path.is_absolute() || !path.has_filename()) app.warning="Hãy nhập đầy đủ thư mục và tên tệp.";
            else {
                app.confirm=Action::None;
                if(saving) app.exportDraft(path);
                else app.loadDraft(path);
                if(!app.warning.empty()) app.confirm=action;
            }
        } catch(const fs::filesystem_error&) {app.warning="Đường dẫn không hợp lệ.";}
    }
    return true;
}
