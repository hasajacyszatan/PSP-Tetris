#include "tetris_table.h"
#include <SDL_image.h>

TetrisTable::TetrisTable(SDL_Renderer* renderer, bool net)
    : renderer(renderer), net(net)
{
    // Oryginał ładował tu gameover.png — przeniesione do GameOverScreen
}

void TetrisTable::reset() {
    for (int y = 0; y < height; y++)
        for (int x = 0; x < width; x++)
            filledBlocks[y][x] = 0;
}
int TetrisTable::netSend() {
    // Plansza wysyła dane tylko wtedy, gdy gra działa w trybie sieciowym.
    if (!net) return 0;

    uint8_t packet[203];

    // Nagłówek
    packet[0] = 1;    // PACKET_BOARD
    packet[1] = 200;  // Rozmiar danych
    packet[2] = 0;

    // Dane planszy
    memcpy(packet + 3, filledBlocks, 200);

    // Wszystkie wysyłki idą przez net_send() — on sprawdza sock i loguje błąd.
    return net_send(reinterpret_cast<const char*>(packet), sizeof(packet));
}
int TetrisTable::netReportClearedLine(uint8_t cleared_count) {
    uint8_t packet[4];
    packet[0] = 3;
    packet[1] = 1;
    packet[2] = 0;
    packet[3] = cleared_count;

    return net_send(reinterpret_cast<const char*>(packet), sizeof(packet));
}
int TetrisTable::drawTableCell() {
    // drawTableCell jest wywoływany dla każdej komórki w każdej klatce —
    // logujemy tylko raz, żeby nie zalać logu tysiącami linii.
    static bool logged = false;
    if (!logged) {
        logged = true;
        pplog("pplog: pierwszy drawTableCell\n");
    }
    SDL_RenderFillRect(renderer, &block);
    return 0;
}
int TetrisTable::addMess(uint8_t count) {
    int emptyX = rand() % width;
    for (int i = 0; i < count; ++i)
    {
        for (int row = 0; row < height - 1; row++) {
            for (int x = 0; x < width; x++) {
                filledBlocks[row][x] = filledBlocks[row + 1][x];
            }
        }

        for (int x = 0; x < width; x++) {
            filledBlocks[height - 1][x] = (x == emptyX) ? 0 : 8;
        }
    }
    return 0;
}
int TetrisTable::drawTable() {
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 150);
    SDL_Rect bg = {
        xoffset - 5,
        yoffset - 5,
        width  * CELL_STEP + (BLOCK_SIZE + BEVEL),
        height * CELL_STEP + (BLOCK_SIZE + BEVEL)
    };
    SDL_RenderFillRect(renderer, &bg);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

    int startY = yoffset;
    for (int y = 0; y < height; y++) {
        block.x = xoffset;
        block.y = startY + y * CELL_STEP;
        for (int x = 0; x < width; x++) {
            int color = filledBlocks[y][x];
            if (color) {
                SDL_Color c = tetrominoes[color - 1].color;
                draw3deffect(x, y, c);
                SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, c.a);
            } else {
                SDL_SetRenderDrawColor(renderer, 50, 50, 50, 255);
            }
            drawTableCell();
            block.x += CELL_STEP;
        }
    }
    return 0;
}

int TetrisTable::check() {
    int cleanedlines = 0;
    for (int y = 0; y < height; y++) {
        int filledCells = 0;
        for (int x = 0; x < width; x++)
            if (filledBlocks[y][x]) filledCells++;

        if (filledCells == width) {
            cleanedlines++;
            for (int row = y; row > 0; row--)
                for (int x = 0; x < width; x++)
                    filledBlocks[row][x] = filledBlocks[row - 1][x];
            for (int x = 0; x < width; x++)
                filledBlocks[0][x] = 0;
        }
    }
    // Planszę wysyłamy raz, już po usunięciu pełnych linii.
    if (cleanedlines) {
        switch(cleanedlines){
            case 1:
                break;
            case 2:
                netReportClearedLine(1);
                break;
            case 3:
                netReportClearedLine(2);
                break;
            case 4:
                netReportClearedLine(4);
                break;
        }
        netSend();
    };
    return cleanedlines;
}
int TetrisTable::draw3deffect(int x, int y, SDL_Color color){
    auto clamp255 = [](int v) -> Uint8 {
        return static_cast<Uint8>(v < 0 ? 0 : (v > 255 ? 255 : v));
    };

    // Światło z góry/lewej, cień z dołu/prawej — klasyczny efekt 3D.
    SDL_Color light = {
        clamp255(static_cast<int>(color.r) + 60),
        clamp255(static_cast<int>(color.g) + 60),
        clamp255(static_cast<int>(color.b) + 60),
        255
    };
    SDL_Color dark = {
        clamp255(static_cast<int>(color.r) - 80),
        clamp255(static_cast<int>(color.g) - 80),
        clamp255(static_cast<int>(color.b) - 80),
        255
    };

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

    // Większy o 2*BEVEL i przesunięty o -BEVEL daje jasną krawędź od lewej/góry.
    SDL_SetRenderDrawColor(renderer, light.r, light.g, light.b, light.a);
    SDL_Rect bg_block_light = {
        xoffset + x * CELL_STEP - BEVEL,
        yoffset + y * CELL_STEP - BEVEL,
        BLOCK_SIZE + 2 * BEVEL, BLOCK_SIZE + 2 * BEVEL
    };
    SDL_RenderFillRect(renderer, &bg_block_light);

    // Większy o BEVEL od twarzy klocka daje ciemną krawędź po prawej/dole.
    SDL_SetRenderDrawColor(renderer, dark.r, dark.g, dark.b, dark.a);
    SDL_Rect bg_block_dark = {
        xoffset + x * CELL_STEP,
        yoffset + y * CELL_STEP,
        BLOCK_SIZE + BEVEL, BLOCK_SIZE + BEVEL
    };
    SDL_RenderFillRect(renderer, &bg_block_dark);
    return 0;
}
int TetrisTable::drawCellByCoordinates(int x, int y, SDL_Color color) {
    block.x = xoffset + x * CELL_STEP;
    block.y = yoffset + y * CELL_STEP;
    draw3deffect(x, y, color);
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    drawTableCell();
    static bool logged = false;
    if (!logged) {
        logged = true;
        pplog("edytujemy właściwy plik\n");
    }
    return 0;
}
