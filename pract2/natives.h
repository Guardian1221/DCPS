#ifndef NATIVES_H
#define NATIVES_H
#include <lua.h>
int l_rnd(lua_State *L);
int l_hex(lua_State *L);
int l_sum(lua_State *L);
int l_dir(lua_State *L);
int luaopen_utils(lua_State *L);
int luaopen_fast(lua_State *L);
#endif
