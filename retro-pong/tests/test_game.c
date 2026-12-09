/* Модульные тесты хоста Lua (core/game.c): загрузка скрипта, контракт init/update/G, проверка полей,
 * rand/srand, песочница, лимиты (инструкции, память), ошибки. Собирается с ASan+UBSan вместе с Lua. */
#include <stdio.h>
#include <string.h>
#include "../core/game.h"

static int checks, failures;
#define CHECK(c) do { checks++; if (!(c)) { failures++; printf("ПРОВАЛ %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)

static Game g;

static int open_script(const char *s, int32_t seed) { return game_open(&g, s, strlen(s), seed); }

/* Корректная игра 2x2, на которой проверяется остальное. */
#define GOOD_HEADER "G = { w = 2, h = 2, screen = {0, 1, 2, 3}, state = 0, score = 0, score2 = 0, delay = 50 }\n"
#define GOOD_INIT   "function init(seed) G.score = seed end\n"
#define GOOD_UPDATE "function update(key) G.score = G.score + key end\n"
#define NOOP_INIT   "function init(seed) end\n"
#define NOOP_UPDATE "function update(key) end\n"

static void test_basic(void)
{
    CHECK(open_script(GOOD_HEADER GOOD_INIT GOOD_UPDATE, 41) == GAME_OK);
    CHECK(g.mem[SYS_WIDTH] == 2 && g.mem[SYS_HEIGHT] == 2 && g.mem_words == SYS_SCREEN + 4);
    CHECK(g.mem[SYS_SCORE] == 41 && g.mem[SYS_DELAY] == 50 && g.mem[SYS_STATE] == 0 && g.mem[SYS_SCORE2] == 0);
    CHECK(g.mem[SYS_SCREEN] == 0 && g.mem[SYS_SCREEN + 1] == 1 && g.mem[SYS_SCREEN + 3] == 3);
    CHECK(game_update(&g, 3) == GAME_OK && g.mem[SYS_SCORE] == 44);
    CHECK(game_update(&g, 0) == GAME_OK && g.mem[SYS_SCORE] == 44);
    CHECK(game_update(&g, -2) == GAME_OK && g.mem[SYS_SCORE] == 42);

    /* хэш: независимый пересчёт FNV-1a по занятой части mem */
    uint32_t h = 2166136261u;
    for (int i = 0; i < g.mem_words; i++)
        for (int k = 0; k < 4; k++) { h ^= ((uint32_t)g.mem[i] >> (8 * k)) & 0xFF; h *= 16777619u; }
    CHECK(game_hash(&g) == h);
    uint32_t before = game_hash(&g);
    game_update(&g, 1);
    CHECK(game_hash(&g) != before);
    game_close(&g);
    game_close(&g);                                    /* повторное закрытие безопасно */
    CHECK(game_update(&g, 1) == GAME_E_SCRIPT);        /* игра не загружена */
}

static void test_rand(void)
{
    const char *s = GOOD_HEADER "function init(seed) srand(seed) G.score = rand(1000) G.score2 = rand(1000) end\n"
                    "function update(key) G.score = rand(7) G.delay = 1 + rand(100) end\n";
    CHECK(open_script(s, 12345) == GAME_OK);
    int a = g.mem[SYS_SCORE], b = g.mem[SYS_SCORE2];
    CHECK(a >= 0 && a < 1000 && b >= 0 && b < 1000);
    game_close(&g);
    CHECK(open_script(s, 12345) == GAME_OK && g.mem[SYS_SCORE] == a && g.mem[SYS_SCORE2] == b);   /* детерминизм */
    game_close(&g);
    CHECK(open_script(s, 54321) == GAME_OK && (g.mem[SYS_SCORE] != a || g.mem[SYS_SCORE2] != b));
    int seen[7] = { 0 };
    for (int i = 0; i < 700; i++) {
        CHECK(game_update(&g, 0) == GAME_OK);
        int r = g.mem[SYS_SCORE];
        CHECK(r >= 0 && r < 7);
        if (r >= 0 && r < 7) seen[r]++;
    }
    for (int i = 0; i < 7; i++) CHECK(seen[i] > 40);   /* все значения встречаются, распределение грубо равномерное */
    game_close(&g);

    /* зафиксированная последовательность xorshift32: платформы обязаны давать то же самое */
    CHECK(open_script(GOOD_HEADER "function init(seed) srand(1) G.score = rand(1000000) G.score2 = rand(1000000) end\n"
                      GOOD_UPDATE, 0) == GAME_OK);
    uint32_t x = 1;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    CHECK((uint32_t)g.mem[SYS_SCORE] == x % 1000000u);
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    CHECK((uint32_t)g.mem[SYS_SCORE2] == x % 1000000u);
    game_close(&g);

    /* неверные аргументы rand - ошибка скрипта, а не падение */
    const char *bad[] = {
        "function init(seed) rand(0) end", "function init(seed) rand(-3) end", "function init(seed) rand() end",
        "function init(seed) rand('x') end", "function init(seed) rand(2147483648) end",
        "function init(seed) rand(1.5) end", "function init(seed) srand('abc') end"
    };
    for (unsigned i = 0; i < sizeof bad / sizeof bad[0]; i++) {
        char buf[300];
        snprintf(buf, sizeof buf, "%s\n%s function update(key) end", GOOD_HEADER, bad[i]);
        CHECK(open_script(buf, 1) == GAME_E_RUNTIME);
    }
}

static void test_load_errors(void)
{
    CHECK(open_script("G = = 1", 1) == GAME_E_LOAD);
    CHECK(strstr(game_message(&g), "game:1:") != NULL);          /* есть имя и номер строки */
    CHECK(open_script("function init(seed", 1) == GAME_E_LOAD);
    CHECK(open_script("", 1) == GAME_E_SCRIPT);                  /* пустой скрипт: нет функций */
    CHECK(open_script(GOOD_HEADER GOOD_UPDATE, 1) == GAME_E_SCRIPT);            /* нет init */
    CHECK(strstr(game_message(&g), "init") != NULL);
    CHECK(open_script(GOOD_HEADER GOOD_INIT, 1) == GAME_E_SCRIPT);              /* нет update */
    CHECK(open_script(NOOP_INIT NOOP_UPDATE, 1) == GAME_E_SCRIPT);              /* нет G */
    CHECK(open_script("G = 5 " NOOP_INIT NOOP_UPDATE, 1) == GAME_E_SCRIPT);     /* G не таблица */
    CHECK(open_script("init = 5 update = 6 " GOOD_HEADER, 1) == GAME_E_SCRIPT); /* init/update не функции */
    CHECK(open_script("\x1bLua\x54\x00 мусор", 1) == GAME_E_LOAD);              /* бинарные чанки запрещены */
    CHECK(open_script("error('сразу')", 1) == GAME_E_RUNTIME);                  /* error недоступен: вызов nil */
    CHECK(open_script("local x = nil + 1", 1) == GAME_E_RUNTIME);               /* ошибка при выполнении тела */
    CHECK(g.L == NULL);                                                         /* после ошибки всё освобождено */
}

static void check_bad_G(const char *g_decl)
{
    char buf[400];
    snprintf(buf, sizeof buf, "%s\n" NOOP_INIT NOOP_UPDATE, g_decl);
    int e = open_script(buf, 1);
    CHECK(e == GAME_E_SCRIPT);
    if (e != GAME_E_SCRIPT) printf("  скрипт: %s\n  результат: %s\n", g_decl, game_error_name(e));
    game_close(&g);
}

static void test_G_validation(void)
{
    check_bad_G("G = { w = 0, h = 2, screen = {0,0}, state = 0, score = 0, score2 = 0, delay = 50 }");
    check_bad_G("G = { w = 65, h = 1, screen = {}, state = 0, score = 0, score2 = 0, delay = 50 }");
    check_bad_G("G = { w = 2, h = 2, screen = {0,0,0,0}, state = 3, score = 0, score2 = 0, delay = 50 }");
    check_bad_G("G = { w = 2, h = 2, screen = {0,0,0,0}, state = -1, score = 0, score2 = 0, delay = 50 }");
    check_bad_G("G = { w = 2, h = 2, screen = {0,0,0,0}, state = 0, score = -1, score2 = 0, delay = 50 }");
    check_bad_G("G = { w = 2, h = 2, screen = {0,0,0,0}, state = 0, score = 0, score2 = 0, delay = 0 }");
    check_bad_G("G = { w = 2, h = 2, screen = {0,0,0,0}, state = 0, score = 0, score2 = 0, delay = 10001 }");
    check_bad_G("G = { w = 2, h = 2, screen = {0,0,0}, state = 0, score = 0, score2 = 0, delay = 50 }");      /* мало клеток */
    check_bad_G("G = { w = 2, h = 2, screen = {0,0,0,256}, state = 0, score = 0, score2 = 0, delay = 50 }");  /* код > 255 */
    check_bad_G("G = { w = 2, h = 2, screen = {0,0,0,-1}, state = 0, score = 0, score2 = 0, delay = 50 }");
    check_bad_G("G = { w = 2, h = 2, screen = {0,0,0,1.5}, state = 0, score = 0, score2 = 0, delay = 50 }");  /* дробное */
    check_bad_G("G = { w = 2, h = 2, screen = {0,0,0,'1'}, state = 0, score = 0, score2 = 0, delay = 50 }");  /* строка */
    check_bad_G("G = { w = 2.0, h = 2, screen = {0,0,0,0}, state = 0, score = 0, score2 = 0, delay = 50 }");  /* 2.0 - не целое */
    check_bad_G("G = { w = 2, h = 2, screen = 5, state = 0, score = 0, score2 = 0, delay = 50 }");
    check_bad_G("G = { h = 2, screen = {0,0,0,0}, state = 0, score = 0, score2 = 0, delay = 50 }");           /* нет w */
    check_bad_G("G = { w = 64, h = 64, screen = {}, state = 0, score = 0, score2 = 0, delay = 50 }");        /* 4096 клеток > mem */
    /* допустимые границы */
    CHECK(open_script("G = { w = 1, h = 1, screen = {255}, state = 2, score = 2147483647, score2 = 7, delay = 10000 }\n"
                      "function init(s) end function update(k) end", 0) == GAME_OK);
    CHECK(g.mem[SYS_SCREEN] == 255 && g.mem[SYS_STATE] == 2 && g.mem[SYS_SCORE] == 2147483647 &&
          g.mem[SYS_SCORE2] == 7 && g.mem[SYS_DELAY] == 10000);
    game_close(&g);
    CHECK(open_script("G = { w = 40, h = 20, screen = {}, state = 0, score = 0, score2 = 0, delay = 1 }\n"
                      "for i = 1, 800 do G.screen[i] = i % 5 end function init(s) end function update(k) end", 0) == GAME_OK);
    CHECK(g.mem_words == SYS_SCREEN + 800 && g.mem[SYS_SCREEN + 799] == 800 % 5);
    game_close(&g);
}

static void test_runtime(void)
{
    /* ошибка в update на третьем такте: игра сообщает код и текст, а не падает */
    const char *s = GOOD_HEADER GOOD_INIT "local n = 0 function update(key) n = n + 1 if n == 3 then local t = nil; t.x = 1 end end\n";
    CHECK(open_script(s, 1) == GAME_OK);
    CHECK(game_update(&g, 0) == GAME_OK && game_update(&g, 0) == GAME_OK);
    CHECK(game_update(&g, 0) == GAME_E_RUNTIME);
    CHECK(strstr(game_message(&g), "index") != NULL);
    game_close(&g);

    /* бесконечный цикл останавливается лимитом инструкций */
    CHECK(open_script(GOOD_HEADER GOOD_INIT "function update(key) while true do end end", 1) == GAME_OK);
    CHECK(game_update(&g, 0) == GAME_E_RUNTIME);
    CHECK(strstr(game_message(&g), "лимит") != NULL);
    CHECK(game_update(&g, 0) == GAME_E_RUNTIME);        /* и снова: счётчик сбрасывается на каждый вызов */
    game_close(&g);
    CHECK(open_script(GOOD_HEADER "function init(s) while true do end end function update(k) end", 1) == GAME_E_RUNTIME);

    /* бесконечная рекурсия: переполнение стека Lua - обычная ошибка */
    int e;
    CHECK(open_script(GOOD_HEADER GOOD_INIT "local function f(n) return 1 + f(n + 1) end function update(key) f(0) end", 1) == GAME_OK);
    e = game_update(&g, 0);                             /* упирается в лимит стека Lua или памяти - не падает */
    CHECK(e == GAME_E_RUNTIME || e == GAME_E_MEMORY);
    game_close(&g);

    /* неограниченный рост памяти останавливается лимитом, а не съедает память хоста */
    CHECK(open_script(GOOD_HEADER GOOD_INIT "function update(key) local t = {} for i = 1, 1000000 do t[i] = {i} end end", 1) == GAME_OK);
    e = game_update(&g, 0);
    CHECK(e == GAME_E_MEMORY || e == GAME_E_RUNTIME);
    CHECK(g.lua_bytes <= GAME_MAX_LUA_BYTES);
    game_close(&g);
}

static void test_sandbox(void)
{
    /* из скрипта недоступны файлы, процессы, время, загрузка кода и стандартные библиотеки:
     * все эти глобальные имена равны nil (доступны только rand и srand) */
    const char *s = GOOD_HEADER
        "function init(seed)\n"
        "  if os == nil and io == nil and print == nil and require == nil and load == nil and loadfile == nil and\n"
        "     dofile == nil and string == nil and math == nil and table == nil and debug == nil and package == nil and\n"
        "     collectgarbage == nil and pcall == nil and setmetatable == nil and getmetatable == nil and\n"
        "     coroutine == nil and _G == nil and rand ~= nil and srand ~= nil then G.score = 1 end\n"
        "end\n" GOOD_UPDATE;
    CHECK(open_script(s, 1) == GAME_OK);
    CHECK(g.mem[SYS_SCORE] == 1);
    game_close(&g);
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    test_basic();
    test_rand();
    test_load_errors();
    test_G_validation();
    test_runtime();
    test_sandbox();
    printf("test_game: проверок %d, провалов %d\n", checks, failures);
    return failures ? 1 : 0;
}
