#include "app.h"
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include <stdexcept>
SDL_Texture* App::tex(const string& name) {
    auto it=textures.find(name);
    if(it!=textures.end()) return it->second;
    auto path=storage::utf8(assets/"art"/(name+".png"));
    int w=0,h=0;
    size_t bytes=0;
    auto file=static_cast<unsigned char*>(SDL_LoadFile(path.c_str(),&bytes));
    auto rgba=file ? stbi_load_from_memory(file,int(bytes),&w,&h,nullptr,4) : nullptr;
    SDL_free(file);
    if(!rgba) throw std::runtime_error("Lỗi hình ảnh "+name);
    auto surface=SDL_CreateSurfaceFrom(w,h,SDL_PIXELFORMAT_RGBA32,rgba,w*4);
    if(name=="kart" && surface) {
        // 627 pixels cover the vehicle on a 1440p display with room to spare.
        // Downsample once so the moving texture uses a quarter of the VRAM.
        if(auto small=SDL_ScaleSurface(surface,w/2,h/2,SDL_SCALEMODE_LINEAR)) {
            SDL_DestroySurface(surface);
            surface=small;
        }
        if(auto icon=SDL_ScaleSurface(surface,96,96,SDL_SCALEMODE_LINEAR)) {
            SDL_SetWindowIcon(win,icon);
            SDL_DestroySurface(icon);
        }
    }
    auto t=SDL_CreateTextureFromSurface(renderer,surface);
    SDL_DestroySurface(surface);
    stbi_image_free(rgba);
    if(!t) throw std::runtime_error(SDL_GetError());
    if(name=="track") SDL_SetTextureBlendMode(t,SDL_BLENDMODE_NONE);
    SDL_SetTextureScaleMode(t,SDL_SCALEMODE_LINEAR);
    textures[name]=t;
    return t;
}
