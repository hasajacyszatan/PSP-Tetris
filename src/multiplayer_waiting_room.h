#pragma once
#include <SDL.h>
#include <pspctrl.h>
#include <cstdint>
#include <vector>
#include <SDL_net.h>
#include "background.h"
#include "globals.h"
#include <string>
class MultiplayerWaitingRoom {
private:
    SDL_Renderer* renderer;
    SDLNet_SocketSet     socketSet = nullptr;
    std::vector<uint8_t> recvBuffer;

    void handlePacket(uint8_t type, const uint8_t* data, int size);
public:
    bool finished = false;
    int render();
    uint8_t dots_timeout = 0;
    uint8_t dots_counter = 0;
    MultiplayerWaitingRoom(SDL_Renderer* renderer);
    ~MultiplayerWaitingRoom();
    SDL_Texture*  texttexture      = nullptr;
    SDL_Texture*  textdotstexture      = nullptr;
    SDL_Rect      background_rect = {0, 0, 480, 272};
    SDL_Rect rect = {155, 115, 0, 0};
    SDL_Rect dotsrect = {160, 134, 0, 0};
    int draw();
    int netAnnounce();
    int netPool();
};
