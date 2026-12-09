/* Настройки Lua для wasm32: нет libc, нет setjmp/longjmp (в используемом clang 18 нет их wasm-реализации).
 * Любая ошибка Lua (ошибка скрипта, нехватка памяти, превышение лимита инструкций) в этой сборке
 * фатальна: wasm_lua_fatal() запоминает сообщение и останавливает выполнение (trap).
 * Нормальный ход игры не затрагивается: в нём ошибок нет. Исходники Lua не изменяются. */
#ifndef WASM_LUA_H
#define WASM_LUA_H

#include "../third_party/lua_local.h"

_Noreturn void wasm_lua_fatal(void *L, int status);

#define LUAI_THROW(L, c)      wasm_lua_fatal((L), (c)->status)
#define LUAI_TRY(L, c, a)     { a }
#define luai_jmpbuf           int

#endif
