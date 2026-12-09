/* Задача 13. Меню игры на SDL2: кнопки (наведение/нажатие), выбор мышью
 * и клавиатурой, переключатель, строка статуса. Текст — мини-шрифт 3x5. */
#include <SDL.h>
#include <stdio.h>
#include "font3x5.h"

#define W 480
#define H 400

static void text(SDL_Renderer *r, int x, int y, int scale, const char *s)
{
    for (; *s; s++, x += 4 * scale) {
        uint16_t g = font3x5_glyph(*s);
        for (int row = 0; row < 5; row++)
            for (int col = 0; col < 3; col++)
                if (font3x5_px(g, col, row)) {
                    SDL_Rect q = {x + col * scale, y + row * scale, scale, scale};
                    SDL_RenderFillRect(r, &q);
                }
    }
}

static int text_w(const char *s, int scale)
{
    int n = 0;
    while (s[n]) n++;
    return n * 4 * scale - scale;
}

int main(int argc, char **argv)
{
    (void)argc; (void)argv;
    if (SDL_Init(SDL_INIT_VIDEO) != 0) return 1;
    SDL_Window *win = SDL_CreateWindow("Menu", SDL_WINDOWPOS_CENTERED,
                                       SDL_WINDOWPOS_CENTERED, W, H, 0);
    SDL_Renderer *r = win ? SDL_CreateRenderer(win, -1, 0) : NULL;
    if (!r) return 1;

    const char *items[4] = {"NEW GAME", "SOUND: ON", "OPTIONS", "EXIT"};
    SDL_Rect btn[4];
    for (int i = 0; i < 4; i++) {
        SDL_Rect b = {W / 2 - 130, 120 + i * 60, 260, 46};
        btn[i] = b;
    }
    int sel = 0, sound = 1, running = 1, mx = 0, my = 0, down = -1;
    char status[48] = "SELECT ITEM";

    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = 0;
            else if (e.type == SDL_MOUSEMOTION) {
                mx = e.motion.x; my = e.motion.y;
                for (int i = 0; i < 4; i++) {
                    SDL_Point p = {mx, my};
                    if (SDL_PointInRect(&p, &btn[i])) sel = i;
                }
            } else if (e.type == SDL_MOUSEBUTTONDOWN) {
                SDL_Point p = {e.button.x, e.button.y};
                for (int i = 0; i < 4; i++)
                    if (SDL_PointInRect(&p, &btn[i])) { sel = i; down = i; }
            } else if (e.type == SDL_MOUSEBUTTONUP) {
                SDL_Point p = {e.button.x, e.button.y};
                if (down >= 0 && SDL_PointInRect(&p, &btn[down])) {
                    SDL_Event k;
                    SDL_zero(k);
                    k.type = SDL_KEYDOWN;
                    k.key.keysym.sym = SDLK_RETURN;
                    SDL_PushEvent(&k);
                }
                down = -1;
            } else if (e.type == SDL_KEYDOWN) {
                SDL_Keycode k = e.key.keysym.sym;
                if (k == SDLK_DOWN) sel = (sel + 1) % 4;
                else if (k == SDLK_UP) sel = (sel + 3) % 4;
                else if (k == SDLK_ESCAPE) running = 0;
                else if (k == SDLK_RETURN) {
                    if (sel == 0) snprintf(status, sizeof status, "GAME STARTED");
                    else if (sel == 1) {
                        sound = !sound;
                        items[1] = sound ? "SOUND: ON" : "SOUND: OFF";
                        snprintf(status, sizeof status, "SOUND %s", sound ? "ON" : "OFF");
                    } else if (sel == 2) snprintf(status, sizeof status, "NO OPTIONS YET");
                    else running = 0;
                }
            }
        }
        SDL_SetRenderDrawColor(r, 25, 25, 40, 255);
        SDL_RenderClear(r);
        SDL_SetRenderDrawColor(r, 255, 210, 60, 255);
        text(r, (W - text_w("MY GAME", 8)) / 2, 30, 8, "MY GAME");
        for (int i = 0; i < 4; i++) {
            if (down == i) SDL_SetRenderDrawColor(r, 40, 90, 160, 255);
            else if (sel == i) SDL_SetRenderDrawColor(r, 70, 130, 220, 255);
            else SDL_SetRenderDrawColor(r, 55, 55, 80, 255);
            SDL_RenderFillRect(r, &btn[i]);
            SDL_SetRenderDrawColor(r, 255, 255, 255, 255);
            text(r, btn[i].x + (btn[i].w - text_w(items[i], 4)) / 2, btn[i].y + 13, 4, items[i]);
        }
        SDL_SetRenderDrawColor(r, 160, 160, 180, 255);
        text(r, 20, H - 30, 3, status);
        SDL_RenderPresent(r);
        SDL_Delay(16);
    }
    SDL_DestroyRenderer(r);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
