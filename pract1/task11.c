/* Задача 11. Вариации на тему «Композиции А» Мондриана (SDL2).
 * Каждый запуск (и нажатие пробела) даёт новую композицию. */
#include <SDL.h>
#include <stdlib.h>
#include <time.h>

#define W 800
#define H 800
#define MAXR 256
#define LINE 8

typedef struct { int x, y, w, h; } Rc;
static Rc rects[MAXR];
static int nrects;

static void split(Rc r, int depth)
{
    int minside = 120;
    int can_x = r.w >= 2 * minside, can_y = r.h >= 2 * minside;
    if (depth == 0 || (!can_x && !can_y) || (depth < 4 && rand() % 6 == 0)) {
        if (nrects < MAXR) rects[nrects++] = r;
        return;
    }
    int vertical = can_x && (!can_y || (r.w > r.h ? rand() % 4 != 0 : rand() % 4 == 0));
    if (vertical) {
        int c = minside + rand() % (r.w - 2 * minside + 1);
        split((Rc){r.x, r.y, c, r.h}, depth - 1);
        split((Rc){r.x + c, r.y, r.w - c, r.h}, depth - 1);
    } else {
        int c = minside + rand() % (r.h - 2 * minside + 1);
        split((Rc){r.x, r.y, r.w, c}, depth - 1);
        split((Rc){r.x, r.y + c, r.w, r.h - c}, depth - 1);
    }
}

static void pick_color(SDL_Color *c)
{
    static const SDL_Color pal[] = {
        {255, 255, 255, 255}, {255, 255, 255, 255}, {255, 255, 255, 255},
        {255, 255, 255, 255}, {200, 30, 30, 255}, {20, 60, 160, 255},
        {245, 205, 30, 255}, {30, 30, 30, 255}
    };
    *c = pal[rand() % (int)(sizeof pal / sizeof pal[0])];
}

static void draw(SDL_Renderer *rn)
{
    SDL_SetRenderDrawColor(rn, 255, 255, 255, 255);
    SDL_RenderClear(rn);
    nrects = 0;
    split((Rc){0, 0, W, H}, 3 + rand() % 4);
    for (int i = 0; i < nrects; i++) {
        SDL_Color c;
        pick_color(&c);
        SDL_Rect q = {rects[i].x, rects[i].y, rects[i].w, rects[i].h};
        SDL_SetRenderDrawColor(rn, c.r, c.g, c.b, 255);
        SDL_RenderFillRect(rn, &q);
        SDL_SetRenderDrawColor(rn, 0, 0, 0, 255);
        SDL_Rect t = {q.x - LINE / 2, q.y - LINE / 2, q.w + LINE, LINE};
        SDL_Rect b = {q.x - LINE / 2, q.y + q.h - LINE / 2, q.w + LINE, LINE};
        SDL_Rect l = {q.x - LINE / 2, q.y - LINE / 2, LINE, q.h + LINE};
        SDL_Rect rr = {q.x + q.w - LINE / 2, q.y - LINE / 2, LINE, q.h + LINE};
        SDL_RenderFillRect(rn, &t);
        SDL_RenderFillRect(rn, &b);
        SDL_RenderFillRect(rn, &l);
        SDL_RenderFillRect(rn, &rr);
    }
    SDL_RenderPresent(rn);
}

int main(int argc, char **argv)
{
    (void)argc; (void)argv;
    srand((unsigned)time(NULL));
    if (SDL_Init(SDL_INIT_VIDEO) != 0) return 1;
    SDL_Window *win = SDL_CreateWindow("Mondrian", SDL_WINDOWPOS_CENTERED,
                                       SDL_WINDOWPOS_CENTERED, W, H, 0);
    SDL_Renderer *rn = win ? SDL_CreateRenderer(win, -1, 0) : NULL;
    if (!rn) return 1;
    draw(rn);
    int running = 1;
    while (running) {
        SDL_Event e;
        if (SDL_WaitEvent(&e)) {
            if (e.type == SDL_QUIT ||
                (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE))
                running = 0;
            else if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_SPACE)
                draw(rn);
            else if (e.type == SDL_WINDOWEVENT)
                SDL_RenderPresent(rn);
        }
    }
    SDL_DestroyRenderer(rn);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
