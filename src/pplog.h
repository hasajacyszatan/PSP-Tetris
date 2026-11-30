#pragma once
#include <pspiofilemgr.h>
#include <cstring>

// Log do PPSSPP: sceIoDevctl("emulator:", 2, ...) ląduje w kanale SCEIO,
// czyli w PSP/SYSTEM/DUMP/log.txt (wymagane SCEIOLevel = 5).
// Definicja inline w nagłówku — pplog() można wywołać z dowolnego pliku,
// który include'uje globals.h albo bezpośrednio ten nagłówek.
inline void pplog(const char* s) {
    sceIoDevctl("emulator:", 2, const_cast<char*>(s), (int)strlen(s), nullptr, 0);
}
