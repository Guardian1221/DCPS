/* Задача 14. Демонстрация IMGUI-библиотеки gui.h */
#include "gui.h"

int main(int argc, char **argv)
{
    (void)argc; (void)argv;
    if (SDL_Init(SDL_INIT_VIDEO) != 0) return 1;
    SDL_Window *win = SDL_CreateWindow("IMGUI", SDL_WINDOWPOS_CENTERED,
                                       SDL_WINDOWPOS_CENTERED, 480, 360, 0);
    SDL_Renderer *r = win ? SDL_CreateRenderer(win, -1, 0) : NULL;
    if (!r) return 1;

    Gui g = {0};
    g.r = r;
    int fullscreen = 0, volume = 50, clicks = 0, running = 1;
    char buf[32];

    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = 0;
            gui_event(&g, &e);
        }
        SDL_SetRenderDrawColor(r, 25, 25, 40, 255);
        SDL_RenderClear(r);
        gui_begin(&g);

        if (gui_button(&g, 1, (SDL_Rect){40, 40, 200, 44}, "CLICK ME")) clicks++;
        if (gui_button(&g, 2, (SDL_Rect){40, 100, 200, 44}, "RESET")) clicks = 0;
        gui_checkbox(&g, 3, 40, 170, "FULL", &fullscreen);
        gui_slider(&g, 4, (SDL_Rect){40, 220, 300, 24}, &volume, 0, 100);
        if (gui_button(&g, 5, (SDL_Rect){40, 280, 200, 44}, "QUIT")) running = 0;

        SDL_SetRenderDrawColor(r, 255, 255, 255, 255);
        snprintf(buf, sizeof buf, "CLICKS: %d", clicks);
        gui_text(&g, 270, 52, 3, buf);
        snprintf(buf, sizeof buf, "VOLUME: %d", volume);
        gui_text(&g, 270, 222, 3, buf);

        gui_end(&g);
        SDL_RenderPresent(r);
        SDL_Delay(16);
    }
    SDL_DestroyRenderer(r);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
