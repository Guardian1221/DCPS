/* Интерпретатор Lua с добавленными C-функциями: luai script.lua
 * Глобальные: rnd, hex, sum (задачи 3-5), dir (7); модуль utils (6). */
#include <stdio.h>
#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>
#include "natives.h"

int main(int argc, char **argv)
{
    if (argc < 2) { fprintf(stderr, "usage: %s script.lua\n", argv[0]); return 2; }
    lua_State *L = luaL_newstate();
    if (!L) return 1;
    luaL_openlibs(L);
    lua_register(L, "rnd", l_rnd);
    lua_register(L, "hex", l_hex);
    lua_register(L, "sum", l_sum);
    lua_register(L, "dir", l_dir);
    luaL_requiref(L, "utils", luaopen_utils, 0);   /* require "utils" */
    lua_pop(L, 1);
    luaL_requiref(L, "fast", luaopen_fast, 0);     /* привязка к libfast */
    lua_pop(L, 1);
    int rc = 0;
    if (luaL_dofile(L, argv[1]) != LUA_OK) {
        fprintf(stderr, "%s\n", lua_tostring(L, -1));
        rc = 1;
    }
    lua_close(L);
    return rc;
}
