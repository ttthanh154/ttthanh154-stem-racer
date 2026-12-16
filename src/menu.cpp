#include "app.h"
void App::modal(float x,float y,float w,float h,const string& title) {
    // Split cyan rails mark the two cuts. The top rail continues into three
    // slanted stripes, echoing the racing livery without crowding the form.
    cutPanel(x,y+9,w,h,30,rgb(0x020923),rgb(0x02041c),rgb(0x0b3659));
    cutPanel(x,y,w,h,30,rgb(0x122554),rgb(0x060d27),rgb(0x4574b7));
    for(float s:{-1.f,1.f}) {
        float xx=x+(s<0?w:0),yy=y+(s<0?h:0);
        line(xx,yy+s*94,xx,yy+s*30,rgb(0x22cffa),3);
        line(xx,yy+s*30,xx+s*30,yy,rgb(0x61fcff),3);
        line(xx+s*30,yy,xx+s*138,yy,rgb(0x66f6ff),3);
        pic("aura",xx+s*70-90,yy-8,180,16,rgb(0x23efff,171));
    }
    for(int i=0;i<3;++i) {
        float a=x+45+i*17;
        dl->AddQuadFilled(pos(a,y+71),pos(a+16,y+39),pos(a+27,y+39),pos(a+11,y+71),rgb(0x42f4ff,255-66*i));
    }
    text(title,x+w/2,y+57,46);
    line(x+44,y+105,x+w-44,y+105,rgb(0x2a4476),1.5f);
}
namespace {
bool closeButton(App& app) {
    bool hot=app.hit(1105,125,58,58);
    if(hot) app.circle(1134,154,26,rgb(0x235797));
    app.icon(Icon::X,1134,154,30,cyan);
    return hot && app.clicked;
}
bool switchRow(App& app,const char* label,float y,bool on) {
    bool hot=app.hit(446,y-30,700,60);
    bool changed=hot && app.clicked;
    if(changed) on=!on;
    app.text(label,457,y,29,white,0);
    app.text(on?"Bật":"Tắt",1029,y,25,on?cyan:rgb(0xa9c3ec),1,false);
    app.rect(1055,y-19,86,39,on?rgb(0x30f2e0):rgb(0x08152f),22,hot?white:rgb(0x4270aa));
    app.circle(on?1120:1076,y,14,on?rgb(0x07214a):rgb(0xaecbfa));
    return changed;
}
void questionOptions(App& app) {
    app.text("Thời gian mỗi câu",457,250,29,white,0);
    constexpr int seconds[]={10,15,30,60};
    for(int i=0;i<4;i++) {
        bool chosen=app.options.seconds==seconds[i];
        if(app.button(std::to_string(seconds[i])+"s",740+i*103,225,94,48,chosen) && !chosen) {
            app.options.seconds=seconds[i];
            app.storeOptions();
        }
    }
    if(switchRow(app,"Trộn thứ tự câu hỏi",324,app.options.shuffle)) {
        app.options.shuffle=!app.options.shuffle;
        app.storeOptions();
    }
}
}

void App::settings() {
    modal(410,96,780,708,"Cài đặt");
    if(closeButton(*this)) {goHome();return;}
    questionOptions(*this);
    line(457,375,1143,375,rgb(0x2a4476),1.5f);
    if(switchRow(*this,"Hiệu ứng âm thanh",425,options.audio)) {
        options.audio=!options.audio;
        if(options.audio) sound(Sound::Select);
        else audio.close();
        storeOptions();
    }
    bool fullscreen=(SDL_GetWindowFlags(win)&SDL_WINDOW_FULLSCREEN)!=0;
    if(switchRow(*this,"Toàn màn hình",505,fullscreen)) {
        if(!SDL_SetWindowFullscreen(win,!fullscreen))
            notify("Không thể đổi chế độ màn hình.");
    }
    rect(655,487,65,36,rgb(0x0a1635),6,rgb(0x4270aa),1.5f);
    text("F11",687,505,22,cyan);
    line(457,561,1143,561,rgb(0x2a4476),1.5f);
    text("Cài đặt câu hỏi và âm thanh được lưu tự động.",800,607,25,rgb(0xb9d4ff),.5f,false);
    if(button("Xong",457,654,685,74,true,Icon::Check)) goHome();
}
void App::menu() {
    if(confirm==Action::Leave) {
        modal(437,236,726,420,"Về menu chính?");
        text("Lượt đua hiện tại sẽ kết thúc.",800,404,32);
        text("Điểm của lượt này sẽ không được lưu.",800,456,26,rgb(0xb9d4ff),.5f,false);
        if(button("Quay lại",492,531,283,65,true)) confirm=Action::None;
        if(button("Menu chính",824,531,283,65)) {
            confirm=Action::None;
            goHome();
        }
        return;
    }
    modal(410,96,780,708,"Tạm dừng");
    if(closeButton(*this)) {togglePause();return;}
    questionOptions(*this);
    text("Thay đổi sẽ áp dụng từ lượt chơi tiếp theo.",800,385,25,rgb(0xb9d4ff),.5f,false);
    line(457,420,1143,420,rgb(0x2a4476),1.5f);
    for(int i=0;i<3;i++) {
        float x=560+i*240;
        text(string("Cổng ")+letters[i],x,456,26,hues[i]);
        for(int j:{-1,1}) rect(x+j*30-25,481,50,45,rgb(0x0a1635),8,hues[i],1.5f);
        text(i==0?"A":i==1?"W":"D",x-30,503,28);
        icon(i==0?Icon::Left:i==1?Icon::Up:Icon::Right,x+30,503,24);
    }
    text("Đúng được 100 điểm. Sai hoặc hết giờ mất 1 lượt.",800,555,24,rgb(0xb9d4ff),.5f,false);
    if(button("Bộ câu hỏi",457,587,216,60,false,Icon::File)) openEditor();
    if(button("Chơi lại",692,587,216,60,false,Icon::Restart)) reset();
    if(button("Menu chính",927,587,215,60,false,Icon::Left)) {
        if(game.stage==Stage::Ready) goHome();
        else confirm=Action::Leave;
    }
    if(button(game.stage==Stage::Ready?"Bắt đầu":"Tiếp tục",457,678,685,74,true,Icon::Next)) {
        if(game.stage==Stage::Ready) game.stage=Stage::Running;
        panel=Panel::None;
    }
}
void App::results() {
    modal(446,113,708,674,game.lives>0?"Thử lại nhé!":"Hết lượt chơi");
    pic("aura",569,188,462,283,rgb(0x156df5,140));
    pic("kart",720,237,160,155);
    text(std::to_string(game.score)+" điểm",800,435,74,cyan);
    text("Đúng "+std::to_string(game.score/100)+" / "+std::to_string(game.current+1)+" câu đã chơi",800,508,34);
    text("Còn "+std::to_string(game.lives)+" lượt  •  Bộ "+std::to_string(game.order.size())+" câu",800,555,27,rgb(0xb9d4ff),.5f,false);
    if(button("Chơi lại",499,606,602,69,true,Icon::Restart)) reset();
    if(button("Bộ câu hỏi",499,695,291,56,false,Icon::File)) openEditor();
    if(button("Menu chính",810,695,291,56,false,Icon::Left)) goHome();
}
