#pragma once
#include <SDL.h>
#include <SDL_ttf.h>
#include "pplog.h"   // pplog() dostępny w każdym pliku include'ującym globals.h
#include "network.h" // sock (TCPsocket) dostępny w każdym pliku include'ującym globals.h

// ── Fonty (definicje w main.cpp) ──────────────────────────────────────────────
extern TTF_Font* font;
extern TTF_Font* bigfont;
extern TTF_Font* iconfont;

// ── Wynik ─────────────────────────────────────────────────────────────────────
extern int score;

// ── Stan gry ──────────────────────────────────────────────────────────────────
enum GameState {
    STATE_MENU,
    STATE_SETUP,
    STATE_GUIDE,
    STATE_PLAYING,
    STATE_PAUSED,
    STATE_GAMEOVER,
    STATE_EXIT,
    STATE_LEVEL_SELECT,
    STATE_MULTIPLAYER,
    STATE_MULTIPLAYER_WAITING_ROOM
};
extern GameState state;

// ── Ustawienia ────────────────────────────────────────────────────────────────
struct GameSettings {
    int  startlevel;
    bool musicenabled;
};
extern GameSettings settings;

// ── Tetromino ─────────────────────────────────────────────────────────────────
struct Tetromino {
    int rotations[4][4][4];
    SDL_Color color;
};

// tablica 7 tetrominoes — definicja w tetromino_data.cpp
extern Tetromino tetrominoes[8];
