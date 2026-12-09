/* Задача 12. Привязка libfast к Lua: require "fast" */
#include <stdlib.h>
#include <lua.h>
#include <lauxlib.h>
#include "libfast.h"
#include "natives.h"

static int f_rnd(lua_State *L)
{
    lua_pushinteger(L, (lua_Integer)rnd());
    return 1;
}

static double *table_to_array(lua_State *L, int idx, int *n)
{
    luaL_checktype(L, idx, LUA_TTABLE);
    *n = (int)lua_rawlen(L, idx);
    double *a = malloc((size_t)(*n ? *n : 1) * sizeof *a);
    if (!a) { luaL_error(L, "нет памяти"); return NULL; }
    for (int i = 0; i < *n; i++) {
        lua_geti(L, idx, i + 1);
        a[i] = lua_tonumber(L, -1);
        lua_pop(L, 1);
    }
    return a;
}

static int f_sum(lua_State *L)
{
    int n;
    double *a = table_to_array(L, 1, &n);
    lua_pushnumber(L, sum(a, n));
    free(a);
    return 1;
}

static int f_rsqrt(lua_State *L)
{
    lua_pushnumber(L, (lua_Number)rsqrt((float)luaL_checknumber(L, 1)));
    return 1;
}

static int f_smooth(lua_State *L)
{
    int n;
    double alpha = luaL_checknumber(L, 2);
    double *a = table_to_array(L, 1, &n);
    smooth(a, n, alpha);
    lua_createtable(L, n, 0);
    for (int i = 0; i < n; i++) {
        lua_pushnumber(L, a[i]);
        lua_rawseti(L, -2, i + 1);
    }
    free(a);
    return 1;
}

static const luaL_Reg fast_funcs[] = {
    {"rnd", f_rnd}, {"sum", f_sum}, {"rsqrt", f_rsqrt}, {"smooth", f_smooth}, {NULL, NULL}
};

int luaopen_fast(lua_State *L)
{
    luaL_newlib(L, fast_funcs);
    return 1;
}
