#pragma once
#include <SDL_net.h>

// Jedno, współdzielone gniazdo TCP — definicja jest w network.cpp.
// Dzięki include'owi w globals.h `sock` jest widoczny we wszystkich plikach.
extern TCPsocket sock;

int init_network();
int net_send(const char* data, int len);
int sendBoard(uint8_t board[20][10]);