#include "app.h"
#ifndef RACER_KEYS
#define STBI_ONLY_JPEG
#endif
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
    // Only the sky and skyline are sampled. Never upload the baked road.
    if(name=="track") h=(h+1)/2;
    auto surface=SDL_CreateSurfaceFrom(w,h,SDL_PIXELFORMAT_RGBA32,rgba,w*4);
    if(name=="kart" && surface) {
        // The old kart artwork is only used as a small window icon.
        if(auto icon=SDL_ScaleSurface(surface,96,96,SDL_SCALEMODE_LINEAR)) {
            SDL_DestroySurface(surface);
            surface=icon;
            SDL_SetWindowIcon(win,icon);
        }
    }
    auto t=SDL_CreateTextureFromSurface(renderer,surface);
    SDL_DestroySurface(surface);
    stbi_image_free(rgba);
    if(!t) throw std::runtime_error(SDL_GetError());
    SDL_SetTextureBlendMode(t,SDL_BLENDMODE_BLEND);
    SDL_SetTextureScaleMode(t,SDL_SCALEMODE_LINEAR);
    textures[name]=t;
    return t;
}
