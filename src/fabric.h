#pragma once
#include <imgui.h>
#include <SDL3/SDL.h>
#include <algorithm>

// Indexed cloth grid with shared vertices. Each material supplies the 3D
// displacement and per-vertex lighting, leaving the rigid sprite untouched.
struct ClothPoint {
    ImVec2 pos;
    float light;
};
template<class Shape>
void fabric(ImDrawList* list, SDL_Texture* material, int cols, int rows, Shape position) {
    list->PushTexture(ImTextureID(uintptr_t(material)));
    list->PrimReserve(6*cols*rows,(cols+1)*(rows+1));
    int base=list->_VtxCurrentIdx;
    for(int y=0;y<=rows;++y) for(int x=0;x<=cols;++x) {
        float u=float(x)/cols,v=float(y)/rows;
        auto point=position(u,v);
        int b=std::clamp(int(point.light*255),0,255);
        list->PrimWriteVtx(point.pos,{u,v},IM_COL32(b,b,std::min(255,b+6),255));
        if(x<cols && y<rows) {
            int a=base+y*(cols+1)+x,c=a+cols+1;
            for(int idx:{a,a+1,c+1,c+1,c,a}) list->PrimWriteIdx(ImDrawIdx(idx));
        }
    }
    list->PopTexture();
}
