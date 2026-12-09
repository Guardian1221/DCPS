/* Задачи 3-7. C-функции для Lua: rnd, hex, sum, модуль utils, итератор dir */
#define _POSIX_C_SOURCE 200809L
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <dirent.h>
#include <lua.h>
#include <lauxlib.h>
#include "natives.h"

/* ---- Задача 3. rnd: xorshift32.  rnd() -> 32-битное целое, rnd(n) -> [0, n) */
static uint32_t rnd_state = 2463534242u;

static uint32_t xorshift32(void)
{
    uint32_t x = rnd_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rnd_state = x;
    return x;
}

int l_rnd(lua_State *L)
{
    uint32_t r = xorshift32();
    if (lua_gettop(L) >= 1) {
        lua_Integer n = luaL_checkinteger(L, 1);
        if (n <= 0) return luaL_error(L, "rnd: аргумент должен быть > 0");
        lua_pushinteger(L, (lua_Integer)(r % (uint64_t)n));
    } else {
        lua_pushinteger(L, (lua_Integer)r);
    }
    return 1;
}

/* ---- Задача 4. hex(n) как в Python: hex(255) -> '0xff', hex(-255) -> '-0xff' */
int l_hex(lua_State *L)
{
    lua_Integer n = luaL_checkinteger(L, 1);
    char buf[32];
    if (n < 0) snprintf(buf, sizeof buf, "-0x%llx", (unsigned long long)0 - (unsigned long long)n);
    else snprintf(buf, sizeof buf, "0x%llx", (unsigned long long)n);
    lua_pushstring(L, buf);
    return 1;
}

/* ---- Задача 5. sum(t [, start]) как в Python; сложение через lua_arith,
 * поэтому целые остаются целыми, а при наличии вещественных результат вещественный */
int l_sum(lua_State *L)
{
    luaL_checktype(L, 1, LUA_TTABLE);
    if (lua_gettop(L) >= 2) lua_pushvalue(L, 2);
    else lua_pushinteger(L, 0);                 /* накопитель */
    lua_Integer n = (lua_Integer)lua_rawlen(L, 1);
    for (lua_Integer i = 1; i <= n; i++) {
        lua_geti(L, 1, i);
        if (!lua_isnumber(L, -1)) return luaL_error(L, "sum: элемент %d не число", (int)i);
        lua_arith(L, LUA_OPADD);                /* acc + t[i] */
    }
    return 1;
}

/* ---- Задача 6. Модуль utils */
static const luaL_Reg utils_funcs[] = {
    {"rnd", l_rnd}, {"hex", l_hex}, {"sum", l_sum}, {NULL, NULL}
};

int luaopen_utils(lua_State *L)
{
    luaL_newlib(L, utils_funcs);
    return 1;
}

/* ---- Задача 7. Итератор по файлам каталога: for name in dir(path) do ... end */
typedef struct { DIR *d; } DirHandle;

static int dir_gc(lua_State *L)
{
    DirHandle *h = luaL_checkudata(L, 1, "utils.dir");
    if (h->d) { closedir(h->d); h->d = NULL; }
    return 0;
}

static int dir_next(lua_State *L)
{
    DirHandle *h = lua_touserdata(L, lua_upvalueindex(1));
    if (!h->d) return 0;
    struct dirent *e;
    while ((e = readdir(h->d)) != NULL) {
        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0) continue;
        lua_pushstring(L, e->d_name);
        return 1;
    }
    closedir(h->d);
    h->d = NULL;
    return 0;
}

int l_dir(lua_State *L)
{
    const char *path = luaL_checkstring(L, 1);
    DirHandle *h = lua_newuserdata(L, sizeof *h);
    h->d = opendir(path);
    if (!h->d) return luaL_error(L, "dir: не удалось открыть '%s'", path);
    if (luaL_newmetatable(L, "utils.dir")) {
        lua_pushcfunction(L, dir_gc);
        lua_setfield(L, -2, "__gc");
    }
    lua_setmetatable(L, -2);
    lua_pushcclosure(L, dir_next, 1);
    return 1;
}
