#include "app.h"
void App::modal(float x,float y,float w,float h,const string& title) {
    rect(x,y+10,w,h,rgb(0x000725,220),34);
    rect(x,y,w,h,rgb(0x081e4b),34,rgb(0x39bcff),3);
    rect(x+5,y+5,w-10,h-10,0,29,rgb(0x124986),2);
    text(title,x+w/2,y+57,50);
    line(x+34,y+105,x+w-34,y+105,rgb(0x23518a));
}
void App::menu() {
    modal(410,62,780,776,"Tạm dừng");
    if(hit(1105,91,58,58)) {
        circle(1134,120,26,rgb(0x2564b1));
        if(clicked) togglePause();
    }
    icon(Icon::X,1134,120,30);
    text("Thời gian mỗi câu",457,216,30,white,0);
    int seconds[]={10,15,30,60};
    for(int i=0;i<4;i++) {
        if(button(std::to_string(seconds[i])+"s",740+i*103,191,94,48,options.seconds==seconds[i])) {
            options.seconds=seconds[i];storeOptions();
        }
    }
    auto toggle=[&](string label,float y,bool& flag){
        text(label,457,y,30,white,0);
        bool hot=hit(446,y-27,700,54);
        rect(1055,y-19,86,39,flag?rgb(0x00a884):rgb(0x34527d),22,hot?white:0);
        circle(flag?1120:1076,y,14,white);
        if(hot && clicked) {flag=!flag;storeOptions();}
    };
    toggle("Trộn thứ tự câu hỏi",290,options.shuffle);
    toggle("Tiết kiệm tài nguyên  •  30 FPS",359,options.eco);
    text("Thời gian và thứ tự mới áp dụng khi bắt đầu lượt mới.",800,428,25,rgb(0xb9d4ff),.5f,false);
    line(452,460,1148,460,rgb(0x235589));
    text("A, W, D   •   Hoặc các phím mũi tên",800,501,30,cyan);
    text("Trái chọn A, thẳng chọn B, phải chọn C.",800,539,27);
    text("Mỗi câu đúng cộng 100 điểm. Sai hoặc hết giờ mất 1 lượt.",800,578,24,rgb(0xb9d4ff),.5f,false);
    if(button("Bộ câu hỏi",457,619,330,65,false,Icon::File)) openEditor();
    if(button("Chơi lại",812,619,330,65,false,Icon::Restart)) reset();
    if(button(game.stage==Stage::Ready?"Bắt đầu":"Tiếp tục",457,712,685,74,true,Icon::Next)) {
        if(game.stage==Stage::Ready) game.stage=Stage::Running;
        panel=Panel::None;
    }
}
void App::results() {
    modal(446,113,708,674,game.lives>0?"Đã về đích!":"Hết lượt chơi");
    pic("cup",728,242,144,144);
    text(std::to_string(game.score)+" điểm",800,435,74,gold);
    text("Đúng "+std::to_string(game.score/100)+" / "+std::to_string(game.current+1)+" câu đã chơi",800,508,34);
    text("Còn "+std::to_string(game.lives)+" lượt  •  Bộ "+std::to_string(deck.size())+" câu",800,555,27,cyan);
    if(button("Chơi lại",499,606,602,69,true,Icon::Restart)) reset();
    if(button("Bộ câu hỏi",499,695,602,56,false,Icon::File)) openEditor();
}
