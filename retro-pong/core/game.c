/* Хост игровой логики на Lua: загрузка скрипта, вызовы init/update, копирование состояния в mem[]. */
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "lua.h"

static const char *const ERROR_NAMES[GAME_E_COUNT] = { "OK", "LOAD", "SCRIPT", "RUNTIME", "MEMORY" };

const char *game_error_name(int err)
{
    return (err >= 0 && err < GAME_E_COUNT) ? ERROR_NAMES[err] : "UNKNOWN";
}

const char *game_message(const Game *g) { return g->message; }

static void set_message(Game *g, const char *text)
{
    size_t n = strlen(text);
    if (n >= sizeof g->message) n = sizeof g->message - 1;
    memcpy(g->message, text, n);
    g->message[n] = '\0';
}

static Game *host(lua_State *L) { return *(Game **)lua_getextraspace(L); }

static void *allocator(void *ud, void *ptr, size_t osize, size_t nsize)
{
    Game *g = ud;
    if (ptr == NULL) osize = 0;
    if (nsize == 0) {
        free(ptr);
        g->lua_bytes -= (long)osize;
        return NULL;
    }
    if (g->lua_bytes + (long)nsize - (long)osize > GAME_MAX_LUA_BYTES)
        return NULL;
    void *p = realloc(ptr, nsize);
    if (p) g->lua_bytes += (long)nsize - (long)osize;
    return p;
}

static void step_hook(lua_State *L, lua_Debug *ar)
{
    (void)ar;
    Game *g = host(L);
    g->steps += 1000;
    if (g->steps > GAME_MAX_STEPS) {
        lua_pushstring(L, "превышен лимит инструкций");
        lua_error(L);
    }
}

static uint32_t next_rand(Game *g)
{
    uint32_t x = g->rng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    g->rng = x;
    return x;
}

static int l_rand(lua_State *L)
{
    int ok = 0;
    lua_Integer n = lua_tointegerx(L, 1, &ok);
    if (!ok || n <= 0 || n > 0x7FFFFFFF) {
        lua_pushstring(L, "rand(n): n должно быть целым от 1 до 2^31-1");
        return lua_error(L);
    }
    lua_pushinteger(L, (lua_Integer)(next_rand(host(L)) % (uint32_t)n));
    return 1;
}

static int l_srand(lua_State *L)
{
    int ok = 0;
    lua_Integer n = lua_tointegerx(L, 1, &ok);
    if (!ok) {
        lua_pushstring(L, "srand(n): n должно быть целым");
        return lua_error(L);
    }
    host(L)->rng = n ? (uint32_t)n : 2463534242u;
    return 0;
}

static int fail_from_stack(Game *g, int status, int default_code)
{
    const char *msg = lua_tostring(g->L, -1);
    set_message(g, msg ? msg : "неизвестная ошибка");
    lua_settop(g->L, 0);
    return status == LUA_ERRMEM ? GAME_E_MEMORY : default_code;
}

static int fail(Game *g, int code, const char *text)
{
    set_message(g, text);
    lua_settop(g->L, 0);
    return code;
}

typedef struct { const char *p; size_t n; } Source;

static const char *reader(lua_State *L, void *ud, size_t *size)
{
    Source *s = ud;
    (void)L;
    if (s->n == 0) {
        *size = 0;
        return NULL;
    }
    *size = s->n;
    s->n = 0;
    return s->p;
}

static int require_function(Game *g, const char *name)
{
    lua_getglobal(g->L, name);
    int is_fn = lua_isfunction(g->L, -1);
    lua_settop(g->L, 0);
    if (!is_fn) {
        set_message(g, name);
        strncat(g->message, ": функция не определена", sizeof g->message - strlen(g->message) - 1);
        return GAME_E_SCRIPT;
    }
    return GAME_OK;
}

static int call_global(Game *g, const char *name, lua_Integer arg)
{
    lua_State *L = g->L;
    lua_getglobal(L, name);
    if (!lua_isfunction(L, -1)) {
        lua_settop(L, 0);
        set_message(g, name);
        strncat(g->message, ": функция не определена", sizeof g->message - strlen(g->message) - 1);
        return GAME_E_SCRIPT;
    }
    lua_pushinteger(L, arg);
    g->steps = 0;
    int st = lua_pcall(L, 1, 0, 0);
    if (st != LUA_OK) return fail_from_stack(g, st, GAME_E_RUNTIME);
    return GAME_OK;
}

static int is_int(lua_State *L, lua_Integer *v)
{
    return lua_type(L, -1) == LUA_TNUMBER && lua_isinteger(L, -1) && (*v = lua_tointeger(L, -1), 1);
}

static int read_int(Game *g, const char *field, int32_t lo, int32_t hi, int32_t *out)
{
    lua_State *L = g->L;
    lua_Integer v = 0;
    lua_getfield(L, -1, field);
    int ok = is_int(L, &v);
    lua_pop(L, 1);
    if (!ok || v < lo || v > hi) {
        set_message(g, "G.");
        strncat(g->message, field, 60);
        strncat(g->message, ": нет целого значения в допустимых пределах", sizeof g->message - strlen(g->message) - 1);
        return GAME_E_SCRIPT;
    }
    *out = (int32_t)v;
    return GAME_OK;
}

static int snapshot(Game *g)
{
    lua_State *L = g->L;
    int e;
    int32_t w, h, state, score, score2, delay;
    lua_getglobal(L, "G");
    if (!lua_istable(L, -1))
        return fail(g, GAME_E_SCRIPT, "глобальная таблица G не определена");
    if ((e = read_int(g, "w", 1, 64, &w)) || (e = read_int(g, "h", 1, 64, &h)) ||
        (e = read_int(g, "state", 0, 2, &state)) || (e = read_int(g, "score", 0, 0x7FFFFFFF, &score)) ||
        (e = read_int(g, "score2", 0, 0x7FFFFFFF, &score2)) || (e = read_int(g, "delay", 1, 10000, &delay))) {
        lua_settop(L, 0);
        return e;
    }
    if (SYS_SCREEN + w * h > GAME_MEM_WORDS)
        return fail(g, GAME_E_SCRIPT, "G.w * G.h: экран слишком большой");
    lua_getfield(L, -1, "screen");
    if (!lua_istable(L, -1))
        return fail(g, GAME_E_SCRIPT, "G.screen не является таблицей");
    for (int i = 0; i < w * h; i++) {
        lua_Integer v = 0;
        lua_geti(L, -1, i + 1);
        int ok = is_int(L, &v);
        lua_pop(L, 1);
        if (!ok || v < 0 || v > 255)
            return fail(g, GAME_E_SCRIPT, "G.screen: клетка не является целым от 0 до 255");
        g->mem[SYS_SCREEN + i] = (int32_t)v;
    }
    lua_settop(L, 0);
    g->mem[SYS_STATE] = state;
    g->mem[SYS_SCORE] = score;
    g->mem[SYS_DELAY] = delay;
    g->mem[SYS_WIDTH] = w;
    g->mem[SYS_HEIGHT] = h;
    g->mem[SYS_SCORE2] = score2;
    g->mem_words = SYS_SCREEN + w * h;
    return GAME_OK;
}

int game_open(Game *g, const char *script, size_t length, int32_t seed)
{
    memset(g, 0, sizeof *g);
    g->rng = 2463534242u;
    g->L = lua_newstate(allocator, g);
    if (!g->L) {
        set_message(g, "не удалось создать состояние Lua");
        return GAME_E_MEMORY;
    }
    *(Game **)lua_getextraspace(g->L) = g;
    lua_pushcfunction(g->L, l_rand);
    lua_setglobal(g->L, "rand");
    lua_pushcfunction(g->L, l_srand);
    lua_setglobal(g->L, "srand");
    lua_sethook(g->L, step_hook, LUA_MASKCOUNT, 1000);

    Source src = { script, length };
    int st = lua_load(g->L, reader, &src, "=game", "t");
    if (st != LUA_OK) {
        int e = fail_from_stack(g, st, GAME_E_LOAD);
        game_close(g);
        return e;
    }
    g->steps = 0;
    st = lua_pcall(g->L, 0, 0, 0);
    int e = st != LUA_OK ? fail_from_stack(g, st, GAME_E_RUNTIME) : GAME_OK;
    if (e == GAME_OK) e = require_function(g, "update");
    if (e == GAME_OK) e = call_global(g, "init", seed);
    if (e == GAME_OK) e = snapshot(g);
    if (e != GAME_OK) game_close(g);
    return e;
}

int game_update(Game *g, int32_t key)
{
    if (!g->L) {
        set_message(g, "игра не загружена");
        return GAME_E_SCRIPT;
    }
    int e = call_global(g, "update", key);
    return e != GAME_OK ? e : snapshot(g);
}

void game_close(Game *g)
{
    if (g->L) {
        lua_close(g->L);
        g->L = NULL;
    }
}

uint32_t game_hash(const Game *g)
{
    uint32_t h = 2166136261u;
    for (int32_t i = 0; i < g->mem_words; i++) {
        uint32_t w = (uint32_t)g->mem[i];
        for (int k = 0; k < 4; k++) {
            h ^= (w >> (8 * k)) & 0xFFu;
            h *= 16777619u;
        }
    }
    return h;
}
