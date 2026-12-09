/* Ядро игры: хост игровой логики, написанной на Lua.
 *
 * Правила игры лежат в Lua-скрипте (game/pong.lua). Скрипт определяет функции init(seed) и
 * update(key) и таблицу G с состоянием; хост после каждого вызова копирует G в массив
 * mem[] фиксированной раскладки (ABI между игрой и платформами). Платформы (терминал, Windows,
 * браузер) читают только mem[] и ничего не знают о Lua.
 *
 * Подключается только ядро Lua (без стандартных библиотек), поэтому скрипту недоступны файлы,
 * время и сеть; единственные внешние функции - rand(n) и srand(n) (детерминированный xorshift32). */
#ifndef GAME_H
#define GAME_H

#include <stddef.h>
#include <stdint.h>

#define GAME_MEM_WORDS 2048      /* размер mem[]: системная область + экран */
#define GAME_MAX_STEPS 2000000L  /* лимит инструкций Lua на один вызов (защита от зависания) */
#define GAME_MAX_LUA_BYTES (4L * 1024 * 1024)   /* лимит памяти, занимаемой Lua */

/* Раскладка mem[] (слова int32) */
#define SYS_STATE  0             /* 0 - игра идёт, 1 - проигрыш, 2 - победа */
#define SYS_SCORE  1
#define SYS_DELAY  2             /* задержка между тактами, мс */
#define SYS_WIDTH  3             /* ширина экрана в клетках */
#define SYS_HEIGHT 4
#define SYS_SCORE2 5             /* очки второго игрока (компьютера) */
#define SYS_SCREEN 16            /* начало массива screen[width * height], коды клеток */

/* Коды клавиш, передаваемых в update(key) */
#define KEY_NONE  0
#define KEY_UP    1
#define KEY_DOWN  2
#define KEY_LEFT  3
#define KEY_RIGHT 4
#define KEY_FIRE  5

enum {
    GAME_OK = 0,
    GAME_E_LOAD,         /* скрипт не загрузился (синтаксическая ошибка) */
    GAME_E_SCRIPT,       /* скрипт не соответствует интерфейсу (нет init/update/G, неверные поля) */
    GAME_E_RUNTIME,      /* ошибка при выполнении скрипта или превышен лимит инструкций */
    GAME_E_MEMORY,       /* не хватило памяти */
    GAME_E_COUNT
};

typedef struct Game {
    struct lua_State *L;
    int32_t mem[GAME_MEM_WORDS];
    int32_t mem_words;           /* сколько слов mem[] занято (SYS_SCREEN + ширина * высота) */
    uint32_t rng;
    long steps;                  /* счётчик инструкций текущего вызова */
    long lua_bytes;              /* память, занятая Lua */
    char message[256];           /* текст последней ошибки */
} Game;

/* Загружает скрипт и вызывает init(seed). Возвращает GAME_OK или код ошибки (текст - game_message). */
int  game_open(Game *g, const char *script, size_t length, int32_t seed);
/* Один такт игры: update(key), затем обновление mem[]. */
int  game_update(Game *g, int32_t key);
void game_close(Game *g);

const char *game_error_name(int err);
const char *game_message(const Game *g);
/* Хэш FNV-1a по занятой части mem[] (слова как little-endian байты) - для сравнения платформ. */
uint32_t game_hash(const Game *g);

#endif
