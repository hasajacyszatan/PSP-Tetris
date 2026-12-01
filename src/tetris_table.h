#pragma once
#include <SDL.h>
#include "globals.h"

class TetrisTable {
private:
    SDL_Renderer* renderer;
    bool net;

public:
    // ── Jedyne miejsce do zmiany rozmiaru klocka ──────────────────────────────
    // Zmień BLOCK_SIZE, a wszystko poniżej przeliczy się samo.
    static constexpr int BLOCK_SIZE = 8;                       // twarz klocka
    static constexpr int BLOCK_GAP  = 4;                       // odstęp w siatce
    static constexpr int CELL_STEP  = BLOCK_SIZE + BLOCK_GAP;  // krok = 12
    static constexpr int BEVEL      = 2;                       // grubość krawędzi 3D

    SDL_Rect block = {0, 0, BLOCK_SIZE, BLOCK_SIZE};
    SDL_Rect table_block = {0, 0, BLOCK_SIZE+BEVEL, BLOCK_SIZE+BEVEL};
    int width    = 10;
    int height   = 20;
    int yoffset  = 10;
    int xoffset  = 185;
    uint8_t filledBlocks[20][10] = {};

    TetrisTable(SDL_Renderer* renderer, bool net = false);

    bool isNet() const { return net; }
    int netReportClearedLine(uint8_t cleared_count);
    void reset();
    int  drawTable();
    int netSend();
    int draw3deffect(int x, int y, SDL_Color);
    int  check();
    int  drawCellByCoordinates(int x, int y, SDL_Color color);
    int addMess(uint8_t count);
private:
    int drawTableCell();
};
