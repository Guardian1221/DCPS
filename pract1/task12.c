/* Задача 12. Клеточный автомат «падающий снег» (SDL2).
 * Правила для каждой снежинки (обход снизу вверх):
 *  1) если клетка снизу пуста — падает;
 *  2) иначе, если пуста нижняя-левая/нижняя-правая — скользит туда (случайно);
 *  3) иначе лежит. Новые снежинки появляются случайно в верхнем ряду. */
#include <SDL.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define GW 160
#define GH 120
#define CELL 5

static unsigned char grid[GH][GW], next[GH][GW];

static void step(void)
{
    memset(next, 0, sizeof next);
    for (int y = GH - 1; y >= 0; y--) {
        for (int x = 0; x < GW; x++) {
            if (!grid[y][x]) continue;
            int ny = y, nx = x;
            if (y + 1 < GH) {
                if (!grid[y + 1][x] && !next[y + 1][x]) {
                    ny = y + 1;
                } else {
                    int d = (rand() & 1) ? 1 : -1;
                    for (int k = 0; k < 2; k++, d = -d) {
                        int tx = x + d;
                        if (tx >= 0 && tx < GW && !grid[y + 1][tx] && !next[y + 1][tx]) {
                            nx = tx; ny = y + 1;
                            break;
                        }
                    }
                }
            }
            next[ny][nx] = 1;
        }
    }
    for (int x = 0; x < GW; x++)
        if (rand() % 100 == 0) next[0][x] = 1;
    memcpy(grid, next, sizeof grid);
}

int main(int argc, char **argv)
{
    (void)argc; (void)argv;
    srand((unsigned)time(NULL));
    if (SDL_Init(SDL_INIT_VIDEO) != 0) return 1;
    SDL_Window *win = SDL_CreateWindow("Snow", SDL_WINDOWPOS_CENTERED,
                                       SDL_WINDOWPOS_CENTERED, GW * CELL, GH * CELL, 0);
    SDL_Renderer *rn = win ? SDL_CreateRenderer(win, -1, 0) : NULL;
    if (!rn) return 1;
    int running = 1;
    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e))
            if (e.type == SDL_QUIT ||
                (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE))
                running = 0;
        step();
        SDL_SetRenderDrawColor(rn, 10, 20, 50, 255);
        SDL_RenderClear(rn);
        SDL_SetRenderDrawColor(rn, 255, 255, 255, 255);
        for (int y = 0; y < GH; y++)
            for (int x = 0; x < GW; x++)
                if (grid[y][x]) {
                    SDL_Rect q = {x * CELL, y * CELL, CELL, CELL};
                    SDL_RenderFillRect(rn, &q);
                }
        SDL_RenderPresent(rn);
        SDL_Delay(30);
    }
    SDL_DestroyRenderer(rn);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
