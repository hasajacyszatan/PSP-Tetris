#include "network.h"
#include "pplog.h"
#include <cstring>

// Jedyna definicja gniazda dla całego programu.
TCPsocket sock = nullptr;

// Wysyła dane, jeśli połączenie jest otwarte. Błędy logujemy raz do PPSSPP,
// żeby nie zalać log.txt przy każdej klatce.
int net_send(const char* data, int len) {
    static bool loggedError = false;
    if (!sock) {
        if (!loggedError) {
            loggedError = true;
            pplog("network: brak otwartego polaczenia (sock == nullptr)\n");
        }
        return -1;
    }

    const int sent = SDLNet_TCP_Send(sock, data, len);
    if (sent != len) {
        if (!loggedError) {
            loggedError = true;
            const char* err = SDLNet_GetError();
            pplog(err ? err : "network: SDLNet_TCP_Send failed\n");
        }
        return -1;
    }
    return 0;
}

int init_network() {
    if (SDLNet_Init() == -1) {
        const char* err = SDLNet_GetError();
        pplog(err ? err : "SDLNet_Init failed\n");
        return 1;
    }

    IPaddress ip;
    if (SDLNet_ResolveHost(&ip, "192.168.18.126", 53233) == -1) {
        const char* err = SDLNet_GetError();
        pplog(err ? err : "SDLNet_ResolveHost failed\n");
        return 1;
    }

    sock = SDLNet_TCP_Open(&ip);
    if (!sock) {
        const char* err = SDLNet_GetError();
        pplog(err ? err : "SDLNet_TCP_Open failed\n");
        return 1;
    }

    // net_send("Hello from PSP!", (int)strlen("Hello from PSP!"));
    pplog("network: polaczenie TCP otwarte\n");
    return 0;
}
