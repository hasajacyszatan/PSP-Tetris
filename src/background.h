#pragma once
#include <SDL.h>
#include "pplog.h"   // ten plik nie include'uje globals.h

class Background {
private:
    SDL_Renderer* renderer;
    SDL_Texture*  texture;
    SDL_Rect      rect;

public:
    Background(SDL_Renderer* renderer, const char* background_path);
    ~Background();
    int draw();
};
