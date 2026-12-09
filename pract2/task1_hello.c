/* Задача 1. Приветствие средствами Lua через Lua C API */
#include <stdio.h>
#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>

int main(void)
{
    lua_State *L = luaL_newstate();
    if (!L) return 1;
    luaL_openlibs(L);
    if (luaL_dostring(L, "print('Привет из Lua! ' .. _VERSION)") != LUA_OK) {
        fprintf(stderr, "Ошибка: %s\n", lua_tostring(L, -1));
        lua_close(L);
        return 1;
    }
    lua_close(L);
    return 0;
}
