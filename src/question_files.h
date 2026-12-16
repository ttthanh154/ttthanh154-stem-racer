#pragma once
#include <SDL3/SDL.h>

struct App;

namespace questionFiles {
// SDL calls these with a borrowed UTF-8 path, potentially on a worker thread.
void SDLCALL opened(void*,const char* const*,int);
void SDLCALL saved(void*,const char* const*,int);
bool prompt(App&);
}
