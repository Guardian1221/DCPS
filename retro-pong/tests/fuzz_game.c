/* Фаззинг хоста Lua (мутационный, собственный генератор; libFuzzer в среде недоступен).
 * Исходный текст игры мутируется (замена байтов, чисел и операторов, удаление и дублирование строк,
 * вставка опасных фрагментов), каждый вариант загружается и выполняется несколько тактов.
 * Под ASan+UBSan (вместе с исходниками Lua) проверяется: нет падений, утечек и неопределённого
 * поведения; код результата допустим; при GAME_OK mem[] удовлетворяет контракту (размеры, коды
 * клеток, состояние); лимиты памяти и инструкций соблюдаются (зависаний нет).
 *   fuzz_game game.lua [итерации] [seed] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../core/game.h"

static Game game;
static char base[1 << 16], buf[1 << 17];
static uint64_t rng_state;

static uint32_t rnd(void)                 /* xorshift64*: детерминированный генератор */
{
    rng_state ^= rng_state >> 12; rng_state ^= rng_state << 25; rng_state ^= rng_state >> 27;
    return (uint32_t)((rng_state * 0x2545F4914F6CDD1DULL) >> 32);
}

static const char *const SNIPPETS[] = {
    "while true do end", "G.w = 0", "G.w = 1000", "G.screen = nil", "G = nil", "G.state = 7", "rand(0)", "rand(-1)",
    "srand(0)", "local t = {} for i = 1, 1e9 do t[i] = i end", "init = nil", "update = 5", "G.delay = 0",
    "return", "goto x ::x::", "local a <close> = nil", "G.score = 2^31", "G.score = -(2^63)", "G.score = 1 // 0",
    "G.score = 1 % 0", "G.screen[1] = 1.5", "G.screen[1] = 'x'", "G.screen = {}", "update = function() end",
    "((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((1))))))",
    "local function f() return f() end f()", "setmetatable({}, {})", "os.exit()", "io.open('x')", "load('x')",
};
static const char *const NUMBERS[] = { "0", "1", "-1", "2", "255", "256", "1000", "2147483647", "2147483648", "-2147483648",
                                       "9223372036854775807", "1e308", "0.5", "0x7fffffff", "1e100" };

static size_t mutate(const char *src, size_t n, char *dst, size_t cap)
{
    memcpy(dst, src, n);
    size_t len = n;
    int muts = 1 + (int)(rnd() % 5);
    for (int m = 0; m < muts && len > 4; m++) {
        size_t pos = rnd() % len;
        switch (rnd() % 7) {
        case 0: dst[pos] = (char)(rnd() % 256); break;                              /* любой байт */
        case 1: dst[pos] = " \n+-*/%<>=~(){}[],.#0123456789"[rnd() % 31]; break;     /* знак или цифра */
        case 2: {                                                                   /* удалить строку */
            size_t a = pos, b = pos;
            while (a > 0 && dst[a - 1] != '\n') a--;
            while (b < len && dst[b] != '\n') b++;
            if (b < len) b++;
            memmove(dst + a, dst + b, len - b);
            len -= b - a;
            break;
        }
        case 3: {                                                                   /* продублировать строку */
            size_t a = pos, b = pos;
            while (a > 0 && dst[a - 1] != '\n') a--;
            while (b < len && dst[b] != '\n') b++;
            if (b < len) b++;
            if (len + (b - a) < cap) {
                memmove(dst + b + (b - a), dst + b, len - b);
                memcpy(dst + b, dst + a, b - a);
                len += b - a;
            }
            break;
        }
        case 4: {                                                                   /* вставить опасный фрагмент */
            const char *sn = SNIPPETS[rnd() % (sizeof SNIPPETS / sizeof SNIPPETS[0])];
            size_t l = strlen(sn);
            while (pos > 0 && dst[pos - 1] != '\n') pos--;
            if (len + l + 1 < cap) {
                memmove(dst + pos + l + 1, dst + pos, len - pos);
                memcpy(dst + pos, sn, l);
                dst[pos + l] = '\n';
                len += l + 1;
            }
            break;
        }
        case 5: {                                                                   /* заменить число */
            while (pos < len && !(dst[pos] >= '0' && dst[pos] <= '9')) pos++;
            if (pos < len) {
                size_t e = pos;
                while (e < len && dst[e] >= '0' && dst[e] <= '9') e++;
                const char *nu = NUMBERS[rnd() % (sizeof NUMBERS / sizeof NUMBERS[0])];
                size_t l = strlen(nu);
                if (len - (e - pos) + l < cap) {
                    memmove(dst + pos + l, dst + e, len - e);
                    memcpy(dst + pos, nu, l);
                    len = len - (e - pos) + l;
                }
            }
            break;
        }
        case 6: len = len / 2 + rnd() % (len / 2 + 1); break;                       /* обрезать */
        }
    }
    return len;
}

int main(int argc, char **argv)
{
    if (argc < 2) { fprintf(stderr, "usage: fuzz_game game.lua [iterations] [seed]\n"); return 2; }
    long iters = argc > 2 ? atol(argv[2]) : 20000;
    rng_state = argc > 3 ? (uint64_t)atol(argv[3]) * 2654435761u + 88172645463325252ULL : 88172645463325252ULL;
    FILE *f = fopen(argv[1], "rb");
    if (!f) { perror(argv[1]); return 2; }
    size_t n = fread(base, 1, sizeof base, f);
    fclose(f);

    long counts[GAME_E_COUNT] = { 0 }, played = 0;
    for (long it = 0; it < iters; it++) {
        size_t len = mutate(base, n, buf, sizeof buf);
        int e = game_open(&game, buf, len, (int32_t)rnd());
        for (int k = 0; e == GAME_OK && k < 6; k++) {
            /* контракт mem[] при успехе */
            if (game.mem_words < SYS_SCREEN + 1 || game.mem_words > GAME_MEM_WORDS ||
                game.mem[SYS_STATE] < 0 || game.mem[SYS_STATE] > 2 || game.mem[SYS_DELAY] < 1 ||
                game.mem[SYS_WIDTH] * game.mem[SYS_HEIGHT] != game.mem_words - SYS_SCREEN) {
                fprintf(stderr, "нарушен контракт mem[] (итерация %ld)\n", it);
                return 1;
            }
            for (int i = SYS_SCREEN; i < game.mem_words; i++)
                if (game.mem[i] < 0 || game.mem[i] > 255) { fprintf(stderr, "код клетки вне 0..255 (итерация %ld)\n", it); return 1; }
            played++;
            e = game_update(&game, (int32_t)(rnd() % 8) - 1);
        }
        if (e < 0 || e >= GAME_E_COUNT || game.lua_bytes > GAME_MAX_LUA_BYTES) {
            fprintf(stderr, "недопустимый результат %d или превышен лимит памяти (итерация %ld)\n", e, it);
            return 1;
        }
        counts[e]++;
        game_close(&game);
    }
    printf("fuzz_game: итераций %ld, сыграно тактов %ld; результаты:", iters, played);
    for (int e = 0; e < GAME_E_COUNT; e++) printf(" %s=%ld", game_error_name(e), counts[e]);
    printf("\n");
    return 0;
}
