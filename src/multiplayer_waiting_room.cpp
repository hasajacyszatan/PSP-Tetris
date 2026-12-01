#include "multiplayer_waiting_room.h"
#include "network.h"
#include <cstdio>

MultiplayerWaitingRoom::MultiplayerWaitingRoom(SDL_Renderer* renderer)
    : renderer(renderer)
{
    init_network();          // sieć uruchamiana tylko w tym trybie

    // Gniazdo podłączamy do własnego zbioru, żeby odbierać pakiety
    // od serwera (np. informację, że drugi gracz dołączył).
    if (sock) {
        socketSet = SDLNet_AllocSocketSet(1);
        if (socketSet)
            SDLNet_AddSocket(socketSet, reinterpret_cast<SDLNet_GenericSocket>(sock));
    }

    render();
    netAnnounce();
}

MultiplayerWaitingRoom::~MultiplayerWaitingRoom() {
    // Po przejściu do gry socketSet jest już zwolniony (patrz handlePacket),
    // więc tutaj nie ruszamy gniazda należącego do MultiplayerGame.
    if (socketSet) {
        if (sock)
            SDLNet_DelSocket(socketSet, reinterpret_cast<SDLNet_GenericSocket>(sock));
        SDLNet_FreeSocketSet(socketSet);
    }
}
int MultiplayerWaitingRoom::render(){
    dots_counter++;
    if(dots_counter>18){
        dots_counter = 0;
    }
    SDL_Color black = {0, 0, 0, 255};
    std::string text = "Looking for opponent";
    std::string textdots;
    for (int i = 0; i < dots_counter; ++i)
    {
        textdots=textdots+"#";
    }
    SDL_Surface* surface = TTF_RenderUTF8_Blended(bigfont, text.c_str(), black);
    SDL_Surface* textdotssurface = TTF_RenderUTF8_Blended(font, textdots.c_str(), black);
    // Stare tekstury zwalniamy przed utworzeniem nowych — inaczej każda
    // klatka animacji wycieka VRAM.
    if (texttexture)     SDL_DestroyTexture(texttexture);
    if (textdotstexture) SDL_DestroyTexture(textdotstexture);
    texttexture = SDL_CreateTextureFromSurface(renderer, surface);
    textdotstexture = SDL_CreateTextureFromSurface(renderer, textdotssurface);
    SDL_FreeSurface(surface);
    SDL_FreeSurface(textdotssurface);
    SDL_QueryTexture(texttexture, NULL, NULL, &rect.w, &rect.h);
    SDL_QueryTexture(textdotstexture, NULL, NULL, &dotsrect.w, &dotsrect.h);
    return 0;
}
int MultiplayerWaitingRoom::netAnnounce(){
    uint8_t packet[3];
    packet[0] = 4;
    packet[1] = 0;
    packet[2] = 0;
    return net_send(reinterpret_cast<const char*>(packet), sizeof(packet));
}
int MultiplayerWaitingRoom::draw(){
    if (++dots_timeout >= 5){
        dots_timeout = 0;
        render();               // render() sam zwalnia stare tekstury
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_RenderClear(renderer);
    SDL_SetRenderDrawColor(renderer, 135, 206, 235, 255);
    SDL_RenderFillRect(renderer, &background_rect);
    SDL_RenderCopy(renderer, texttexture, NULL, &rect);
    SDL_RenderCopy(renderer, textdotstexture, NULL, &dotsrect);
    return 0;
}

// Odbiera pakiety z serwera bez blokowania pętli głównej.
// Zwraca 0, gdy połączenie nadal żyje, -1 po zerwaniu.
int MultiplayerWaitingRoom::netPool(){
    if (!sock || !socketSet) return -1;

    // SDLNet_SocketReady() czyta pole ustawiane tylko przez CheckSockets,
    // więc najpierw sprawdzamy zbiór (timeout 0 = bez czekania).
    if (SDLNet_CheckSockets(socketSet, 0) <= 0) return 0;

    while (SDLNet_SocketReady(sock)) {
        uint8_t chunk[512];
        int len = SDLNet_TCP_Recv(sock, chunk, sizeof(chunk));

        if (len <= 0) {
            pplog("network: serwer zamknal polaczenie w poczekalni\n");
            SDLNet_DelSocket(socketSet, reinterpret_cast<SDLNet_GenericSocket>(sock));
            SDLNet_FreeSocketSet(socketSet);
            socketSet = nullptr;
            SDLNet_TCP_Close(sock);
            sock = nullptr;
            finished = true;      // main.cpp usunie ten obiekt
            state = STATE_MENU;
            return -1;
        }

        recvBuffer.insert(recvBuffer.end(), chunk, chunk + len);
    }

    // Nagłówek: typ (1 B) + rozmiar (2 B little-endian).
    size_t pos = 0;
    while (recvBuffer.size() - pos >= 3) {
        uint8_t type = recvBuffer[pos];
        int size = recvBuffer[pos + 1] | (recvBuffer[pos + 2] << 8);

        if (recvBuffer.size() - pos < static_cast<size_t>(3 + size))
            break;

        handlePacket(type, recvBuffer.data() + pos + 3, size);
        pos += 3 + size;
    }

    if (pos > 0)
        recvBuffer.erase(recvBuffer.begin(), recvBuffer.begin() + pos);

    return 0;
}

void MultiplayerWaitingRoom::handlePacket(uint8_t type, const uint8_t* data, int size) {
    (void)data;
    (void)size;
    char msg[96];

    if (type == 4) {                 // PACKET_ANNOUNCE — przeciwnik dołączył
        pplog("multiplayer: przeciwnik znaleziony\n");

        // Gniazdo przejmie MultiplayerGame, więc zwalniamy nasz zbiór,
        // żeby nie trzymać go w dwóch miejscach.
        if (socketSet) {
            if (sock)
                SDLNet_DelSocket(socketSet, reinterpret_cast<SDLNet_GenericSocket>(sock));
            SDLNet_FreeSocketSet(socketSet);
            socketSet = nullptr;
        }
        state = STATE_MULTIPLAYER;
    } else {
        snprintf(msg, sizeof(msg),
                 "poczekalnia: pakiet typ=%u rozmiar=%d\n", type, size);
        pplog(msg);
    }
}