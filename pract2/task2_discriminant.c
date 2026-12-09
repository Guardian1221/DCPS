/* Задача 2. Дискриминант D = b*b - 4*a*c только стековыми операциями Lua C API */
#include <stdio.h>
#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>

static double discriminant(lua_State *L, double a, double b, double c)
{
    lua_pushnumber(L, a);        /* стек: a            */
    lua_pushnumber(L, b);        /* стек: a b          */
    lua_pushnumber(L, c);        /* стек: a b c        */
    lua_pushvalue(L, 2);         /* стек: a b c b      */
    lua_pushvalue(L, 2);         /* стек: a b c b b    */
    lua_arith(L, LUA_OPMUL);     /* стек: a b c b*b    */
    lua_pushnumber(L, 4);        /* стек: a b c b*b 4  */
    lua_pushvalue(L, 1);         /* стек: a b c b*b 4 a */
    lua_arith(L, LUA_OPMUL);     /* стек: a b c b*b 4a */
    lua_pushvalue(L, 3);         /* стек: a b c b*b 4a c */
    lua_arith(L, LUA_OPMUL);     /* стек: a b c b*b 4ac */
    lua_arith(L, LUA_OPSUB);     /* стек: a b c D      */
    double d = lua_tonumber(L, -1);
    lua_settop(L, 0);            /* очистка стека */
    return d;
}

int main(void)
{
    lua_State *L = luaL_newstate();
    if (!L) return 1;
    printf("D(1, -3, 2) = %g\n", discriminant(L, 1, -3, 2));
    printf("D(1, 2, 1)  = %g\n", discriminant(L, 1, 2, 1));
    printf("D(2, 1, 5)  = %g\n", discriminant(L, 2, 1, 5));
    lua_close(L);
    return 0;
}
