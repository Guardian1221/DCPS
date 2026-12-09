/* Задача 14. Мини-библиотека GUI для SDL2 по методу IMGUI.
 * Состояния виджетов не хранятся: интерфейс описывается кодом каждый кадр.
 * Хранится только идентификатор «горячего» (hot) и «активного» (active) виджета. */
#ifndef GUI_H
#define GUI_H
#include <SDL.h>
#include <stdio.h>
#include "font3x5.h"

typedef struct {
    SDL_Renderer *r;
    int mx, my;          /* позиция мыши */
    int down;            /* левая кнопка нажата */
    int pressed;         /* кнопка нажата именно в этом кадре */
    int released;        /* отпущена в этом кадре */
    int hot, active;     /* id: под курсором / захвативший мышь */
} Gui;

static void gui_text(Gui *g, int x, int y, int scale, const char *s)
{
    for (; *s; s++, x += 4 * scale) {
        uint16_t gl = font3x5_glyph(*s);
        for (int row = 0; row < 5; row++)
            for (int col = 0; col < 3; col++)
                if (font3x5_px(gl, col, row)) {
                    SDL_Rect q = {x + col * scale, y + row * scale, scale, scale};
                    SDL_RenderFillRect(g->r, &q);
                }
    }
}

static void gui_begin(Gui *g)
{
    g->hot = 0;
}

static void gui_end(Gui *g)
{
    if (!g->down) g->active = 0;
    g->pressed = g->released = 0;
}

static void gui_event(Gui *g, const SDL_Event *e)
{
    if (e->type == SDL_MOUSEMOTION) { g->mx = e->motion.x; g->my = e->motion.y; }
    else if (e->type == SDL_MOUSEBUTTONDOWN && e->button.button == SDL_BUTTON_LEFT) {
        g->down = 1; g->pressed = 1;
    } else if (e->type == SDL_MOUSEBUTTONUP && e->button.button == SDL_BUTTON_LEFT) {
        g->down = 0; g->released = 1;
    }
}

static int gui_inside(const Gui *g, SDL_Rect q)
{
    SDL_Point p = {g->mx, g->my};
    return SDL_PointInRect(&p, &q);
}

static int gui_logic(Gui *g, int id, SDL_Rect q)
{
    int clicked = 0;
    if (gui_inside(g, q)) {
        g->hot = id;
        if (g->pressed && !g->active) g->active = id;
    }
    if (g->active == id && g->released && g->hot == id) clicked = 1;
    return clicked;
}

static int gui_button(Gui *g, int id, SDL_Rect q, const char *label)
{
    int clicked = gui_logic(g, id, q);
    if (g->active == id && g->hot == id) SDL_SetRenderDrawColor(g->r, 40, 90, 160, 255);
    else if (g->hot == id) SDL_SetRenderDrawColor(g->r, 70, 130, 220, 255);
    else SDL_SetRenderDrawColor(g->r, 60, 60, 90, 255);
    SDL_RenderFillRect(g->r, &q);
    SDL_SetRenderDrawColor(g->r, 255, 255, 255, 255);
    int n = 0;
    while (label[n]) n++;
    gui_text(g, q.x + (q.w - (n * 4 - 1) * 3) / 2, q.y + (q.h - 15) / 2, 3, label);
    return clicked;
}

static int gui_checkbox(Gui *g, int id, int x, int y, const char *label, int *value)
{
    SDL_Rect box = {x, y, 24, 24}, hit = {x, y, 24 + 12 + 4 * 3 * 12, 24};
    int clicked = gui_logic(g, id, hit);
    if (clicked) *value = !*value;
    SDL_SetRenderDrawColor(g->r, g->hot == id ? 120 : 80, 80, 110, 255);
    SDL_RenderFillRect(g->r, &box);
    if (*value) {
        SDL_Rect in = {x + 5, y + 5, 14, 14};
        SDL_SetRenderDrawColor(g->r, 255, 210, 60, 255);
        SDL_RenderFillRect(g->r, &in);
    }
    SDL_SetRenderDrawColor(g->r, 255, 255, 255, 255);
    gui_text(g, x + 36, y + 4, 3, label);
    return clicked;
}

static int gui_slider(Gui *g, int id, SDL_Rect q, int *value, int vmin, int vmax)
{
    int changed = 0;
    gui_logic(g, id, q);
    if (g->active == id) {
        int v = vmin + (g->mx - q.x) * (vmax - vmin) / q.w;
        if (v < vmin) v = vmin;
        if (v > vmax) v = vmax;
        if (v != *value) { *value = v; changed = 1; }
    }
    SDL_SetRenderDrawColor(g->r, 60, 60, 90, 255);
    SDL_RenderFillRect(g->r, &q);
    SDL_Rect fill = {q.x, q.y, (*value - vmin) * q.w / (vmax - vmin), q.h};
    SDL_SetRenderDrawColor(g->r, g->hot == id || g->active == id ? 90 : 60, 150, 230, 255);
    SDL_RenderFillRect(g->r, &fill);
    return changed;
}
#endif
