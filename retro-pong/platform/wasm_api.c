/* WebAssembly-платформа: то же ядро (core/game.c), тот же Lua и тот же скрипт игры, собранные для
 * wasm32 (32-битный процессор, little-endian) без libc и без операционной системы. Окружение
 * (браузер или Node.js) вызывает экспортируемые функции и читает mem[] игры напрямую.
 *
 * Ошибки Lua здесь фатальны (нет setjmp): wasm_lua_fatal записывает сообщение и останавливает
 * выполнение (trap); окружение читает сообщение через game_message(). */
#include "../core/game.h"
#include "../third_party/lua/lua.h"
#ifndef GAME_SCRIPT_HEADER
#define GAME_SCRIPT_HEADER "game_script.h"
#endif
#include GAME_SCRIPT_HEADER

static Game game;
static char fatal_message[256];
static int fatal_status;

#define EXPORT(name) __attribute__((export_name(name)))

_Noreturn void wasm_lua_fatal(void *L, int status)
{
    const char *text = "ошибка Lua";
    fatal_status = status;
    if (status == LUA_ERRMEM) text = "не хватило памяти";
    else if (status == LUA_ERRRUN || status == LUA_ERRSYNTAX) {
        const char *s = lua_type(L, -1) == LUA_TSTRING ? lua_tostring(L, -1) : 0;
        if (s) text = s;
    }
    int i = 0;
    for (; text[i] && i < (int)sizeof fatal_message - 1; i++) fatal_message[i] = text[i];
    fatal_message[i] = 0;
    __builtin_trap();
}

EXPORT("game_start") int wasm_start(int seed) { return game_open(&game, (const char *)game_script, GAME_SCRIPT_LEN, seed); }
EXPORT("game_update") int wasm_update(int key) { return game_update(&game, key); }
/* Адрес начала mem[] внутри линейной памяти wasm (слова int32, little-endian). */
EXPORT("game_mem") const int32_t *wasm_mem(void) { return game.mem; }
EXPORT("game_hash") uint32_t wasm_hash(void) { return game_hash(&game); }
EXPORT("game_message") const char *wasm_message(void) { return fatal_status ? fatal_message : game.message; }
