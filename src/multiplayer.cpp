#include "multiplayer.h"
#include "network.h"
#include <cstdio>
#include <string>
MultiplayerGame::MultiplayerGame(SDL_Renderer* renderer)
    : Game(renderer, true)   // inicjator Game: własna plansza z net = true
{
    table->xoffset = 150;

    enemytable = new TetrisTable(renderer, false);
    enemytable->xoffset = 320;
    enemytable->yoffset = 10;

    // Sieć jest już zainicjalizowana przez MultiplayerWaitingRoom —
    // tutaj tylko podłączamy istniejące gniazdo do zbioru do odbioru.
    if (sock) {
        socketSet = SDLNet_AllocSocketSet(1);
        if (socketSet)
            SDLNet_AddSocket(socketSet, reinterpret_cast<SDLNet_GenericSocket>(sock));
    }
}

MultiplayerGame::~MultiplayerGame() {
    if (socketSet) {
        if (sock)
            SDLNet_DelSocket(socketSet, reinterpret_cast<SDLNet_GenericSocket>(sock));
        SDLNet_FreeSocketSet(socketSet);
    }

    delete enemytable;
}

void MultiplayerGame::receivePackets() {
    if (!sock || !socketSet) return;

    // SDLNet_SocketReady() czyta pole ustawiane tylko przez
    // SDLNet_CheckSockets(), więc bez tego wywołania zawsze zwraca 0.
    if (SDLNet_CheckSockets(socketSet, 1) <= 0) return;

    // Zbieramy wszystko, co przyszło w tej klatce.
    while (SDLNet_SocketReady(sock)) {
        uint8_t chunk[1024];
        int len = SDLNet_TCP_Recv(sock, chunk, sizeof(chunk));

        if (len <= 0) {
            // Serwer zamknął połączenie.
            SDLNet_DelSocket(socketSet, reinterpret_cast<SDLNet_GenericSocket>(sock));
            SDLNet_TCP_Close(sock);
            sock = nullptr;
            return;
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
}

void MultiplayerGame::handlePacket(uint8_t type, const uint8_t* data, int size) {
    char msg[128];
    if (type == 1) {                     // plansza
        constexpr int ROWS = 20;
        constexpr int COLS = 10;
        snprintf(msg, sizeof(msg), "multiplayer: plansza %d bajtow\n", size);
        pplog(msg);
        for (int y = 0; y < ROWS; ++y) {
            for (int x = 0; x < COLS; ++x) {
                pplog(std::to_string(data[y * COLS + x]).c_str());
                enemytable->filledBlocks[y][x] = data[y * COLS + x];
            }
        }

    } else if (type == 2 && size == 4) { // aktywny klocek
        snprintf(msg, sizeof(msg),
                 "multiplayer: klocek typ=%u rot=%u x=%u y=%u\n",
                 data[0], data[1], data[2], data[3]);
        pplog(msg);

    } else if (type == 3){
        pplog("addmess");
        table->addMess(data[0]);
    } else if(type == 4){
        state = STATE_MULTIPLAYER_WAITING_ROOM;
    }
    else {
        snprintf(msg, sizeof(msg),
                 "multiplayer: pakiet typ=%u rozmiar=%d\n", type, size);
        pplog(msg);
    }
}

void MultiplayerGame::draw() {
    receivePackets();

    Game::draw();
    enemytable->drawTable();
}
