/* Задачи 8-9. Мини-движок: ядро на C (SDL2) + скрипты на Lua.
 * Запуск: ./engine script.lua
 * API для Lua:
 *   gfx.clear(r,g,b)          заливка экрана
 *   gfx.rect(x,y,w,h,r,g,b)   закрашенный прямоугольник
 *   gfx.size() -> w, h        размер окна
 *   input.down(name) -> bool  клавиша нажата ("left","right","up","down","space","return","escape")
 *   engine.quit()             завершить работу;  engine.ticks() -> мс
 * Скрипт может определить функции init(), update(dt), draw(). */
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <SDL.h>
#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>

#define WIN_W 640
#define WIN_H 480

static SDL_Renderer *rend;
static int running = 1;

static int clamp255(lua_Integer v) { return v < 0 ? 0 : (v > 255 ? 255 : (int)v); }

static int l_clear(lua_State *L)
{
    SDL_SetRenderDrawColor(rend, (Uint8)clamp255(luaL_checkinteger(L, 1)),
                           (Uint8)clamp255(luaL_checkinteger(L, 2)),
                           (Uint8)clamp255(luaL_checkinteger(L, 3)), 255);
    SDL_RenderClear(rend);
    return 0;
}

static int l_rect(lua_State *L)
{
    SDL_Rect q = {(int)luaL_checknumber(L, 1), (int)luaL_checknumber(L, 2),
                  (int)luaL_checknumber(L, 3), (int)luaL_checknumber(L, 4)};
    SDL_SetRenderDrawColor(rend, (Uint8)clamp255(luaL_checkinteger(L, 5)),
                           (Uint8)clamp255(luaL_checkinteger(L, 6)),
                           (Uint8)clamp255(luaL_checkinteger(L, 7)), 255);
    SDL_RenderFillRect(rend, &q);
    return 0;
}

static int l_size(lua_State *L)
{
    lua_pushinteger(L, WIN_W);
    lua_pushinteger(L, WIN_H);
    return 2;
}

static int l_down(lua_State *L)
{
    static const struct { const char *name; SDL_Scancode sc; } keys[] = {
        {"left", SDL_SCANCODE_LEFT}, {"right", SDL_SCANCODE_RIGHT},
        {"up", SDL_SCANCODE_UP}, {"down", SDL_SCANCODE_DOWN},
        {"space", SDL_SCANCODE_SPACE}, {"return", SDL_SCANCODE_RETURN},
        {"escape", SDL_SCANCODE_ESCAPE}
    };
    const char *name = luaL_checkstring(L, 1);
    const Uint8 *st = SDL_GetKeyboardState(NULL);
    for (size_t i = 0; i < sizeof keys / sizeof keys[0]; i++)
        if (strcmp(keys[i].name, name) == 0) {
            lua_pushboolean(L, st[keys[i].sc]);
            return 1;
        }
    return luaL_error(L, "input.down: неизвестная клавиша '%s'", name);
}

static int l_quit(lua_State *L) { (void)L; running = 0; return 0; }
static int l_ticks(lua_State *L) { lua_pushinteger(L, (lua_Integer)SDL_GetTicks()); return 1; }

static void reg_table(lua_State *L, const char *name, const luaL_Reg *f)
{
    luaL_newlib(L, f);
    lua_setglobal(L, name);
}

static int call_global(lua_State *L, const char *fn, int nargs, double arg)
{
    lua_getglobal(L, fn);
    if (lua_isnil(L, -1)) { lua_pop(L, 1); return 0; }
    if (nargs) lua_pushnumber(L, arg);
    if (lua_pcall(L, nargs, 0, 0) != LUA_OK) {
        fprintf(stderr, "Lua: %s\n", lua_tostring(L, -1));
        return -1;
    }
    return 0;
}

int main(int argc, char **argv)
{
    if (argc < 2) { fprintf(stderr, "usage: %s script.lua\n", argv[0]); return 2; }
    if (SDL_Init(SDL_INIT_VIDEO) != 0) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
    SDL_Window *win = SDL_CreateWindow("Lua engine", SDL_WINDOWPOS_CENTERED,
                                       SDL_WINDOWPOS_CENTERED, WIN_W, WIN_H, 0);
    rend = win ? SDL_CreateRenderer(win, -1, 0) : NULL;
    if (!rend) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }

    lua_State *L = luaL_newstate();
    luaL_openlibs(L);
    static const luaL_Reg gfx[] = {{"clear", l_clear}, {"rect", l_rect}, {"size", l_size}, {NULL, NULL}};
    static const luaL_Reg inp[] = {{"down", l_down}, {NULL, NULL}};
    static const luaL_Reg eng[] = {{"quit", l_quit}, {"ticks", l_ticks}, {NULL, NULL}};
    reg_table(L, "gfx", gfx);
    reg_table(L, "input", inp);
    reg_table(L, "engine", eng);

    int rc = 0;
    if (luaL_dofile(L, argv[1]) != LUA_OK) {
        fprintf(stderr, "Lua: %s\n", lua_tostring(L, -1));
        rc = 1;
        running = 0;
    } else if (call_global(L, "init", 0, 0) != 0) {
        rc = 1;
        running = 0;
    }
    Uint32 last = SDL_GetTicks();
    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e))
            if (e.type == SDL_QUIT) running = 0;
        Uint32 now = SDL_GetTicks();
        double dt = (double)(now - last) / 1000.0;
        last = now;
        if (call_global(L, "update", 1, dt) != 0 || call_global(L, "draw", 0, 0) != 0) {
            rc = 1;
            break;
        }
        SDL_RenderPresent(rend);
        SDL_Delay(16);
    }
    lua_close(L);
    SDL_DestroyRenderer(rend);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return rc;
}
