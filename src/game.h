#pragma once
#include <SDL.h>
#include <pspctrl.h>
#include "tetris_table.h"
#include "falling_block.h"
#include "background.h"
#include "info_board.h"

class Game {
protected:
    SDL_Renderer* renderer;
    TetrisTable*  table;
    TetrisTable*  holder;
    TetrisTable*  next;
    Background*   background;
    InfoBoard*    info;
    FallingBlock* block;
    FallingBlock* holderblock;
    FallingBlock* nextblock;
    unsigned int prevButtons = 0;   // poprzednia maska przycisków (do wykrywania naciśnięć)
    // Osobne liczniki powtarzania dla każdego kierunku. Dzięki temu
    // puszczenie klawisza zawsze zeruje tylko swój kierunek i klocek
    // natychmiast przestaje się przesuwać.
    int leftRepeat  = 0;
    int rightRepeat = 0;
    int downRepeat  = 0;
    int inputdelay  = 0;            // licznik logiki (pojawianie się nowego klocka)
    int  getFramesPerDrop(int score);

public:
    bool switched = false;
    int  fall     = 0;
    int  granica  = 90;
    int  level    = 1;

    Game(SDL_Renderer* renderer, bool net = false);
    virtual ~Game();

    virtual void reset();
    virtual void draw();
    virtual void handleinput(const SceCtrlData& pad);
};
