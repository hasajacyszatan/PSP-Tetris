#pragma once
#include <cstdint>
#include <vector>
#include <SDL_net.h>
#include "game.h"

// Tryb multiplayer rozszerza zwykłą grę. Na razie jedyna różnica poza
// wysyłaniem: odbiór pakietów z serwera i wypisanie ich w konsoli.
class MultiplayerGame : public Game {
private:
    SDLNet_SocketSet     socketSet = nullptr;
    std::vector<uint8_t> recvBuffer;

    void receivePackets();
    void handlePacket(uint8_t type, const uint8_t* data, int size);

public:
    TetrisTable* enemytable = nullptr;

    MultiplayerGame(SDL_Renderer* renderer);
    ~MultiplayerGame() override;

    void draw() override;
};
