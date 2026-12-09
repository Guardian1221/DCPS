#ifndef lauxlib_h
#define lauxlib_h
#include "lua.h"
typedef struct luaL_Reg { const char *name; lua_CFunction func; } luaL_Reg;
int luaL_loadstring(lua_State *L, const char *s);
int luaL_loadfilex(lua_State *L, const char *filename, const char *mode);
int luaL_error(lua_State *L, const char *fmt, ...);
lua_Integer luaL_checkinteger(lua_State *L, int arg);
lua_Integer luaL_optinteger(lua_State *L, int arg, lua_Integer def);
lua_Number luaL_checknumber(lua_State *L, int arg);
const char *luaL_checklstring(lua_State *L, int arg, size_t *l);
void luaL_checktype(lua_State *L, int arg, int t);
int luaL_newmetatable(lua_State *L, const char *tname);
void luaL_setmetatable(lua_State *L, const char *tname);
void *luaL_checkudata(lua_State *L, int ud, const char *tname);
void luaL_setfuncs(lua_State *L, const luaL_Reg *l, int nup);
void luaL_requiref(lua_State *L, const char *modname, lua_CFunction openf, int glb);
#define luaL_loadfile(L, f) luaL_loadfilex(L, (f), NULL)
#define luaL_checkstring(L, n) luaL_checklstring(L, (n), NULL)
#define luaL_dostring(L, s) (luaL_loadstring(L, (s)) || lua_pcall(L, 0, LUA_MULTRET, 0))
#define luaL_dofile(L, f) (luaL_loadfile(L, (f)) || lua_pcall(L, 0, LUA_MULTRET, 0))
#define luaL_newlib(L, l) (lua_createtable(L, 0, 0), luaL_setfuncs(L, (l), 0))
#endif
