/* gamecli - запуск Lua-игры без графики (для тестов и отладки).
 *
 *   gamecli game.lua [--seed N] [--keys 1,2,3,...] [--trace] [--interactive]
 *                    [--mem A:N] [--screen]
 *
 * --keys         последовательность клавиш: на каждую вызывается update(key)
 * --trace        печатать кадр после init и после каждого update
 * --interactive  читать коды клавиш из stdin (по одному в строке), на каждый печатать кадр
 * Кадр: строки экрана, затем "state=.. score=.. score2=.. delay=.. hash=........". */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../core/game.h"

static Game game;
static char script[1 << 20];

static void print_frame(int with_screen)
{
    if (with_screen) {
        int w = game.mem[SYS_WIDTH], h = game.mem[SYS_HEIGHT];
        for (int y = 0; y < h; y++) {
            for (int x = 0; x < w; x++) putchar(" #|O:"[game.mem[SYS_SCREEN + y * w + x] % 5]);
            putchar('\n');
        }
    }
    printf("state=%d score=%d score2=%d delay=%d hash=%08x\n", game.mem[SYS_STATE], game.mem[SYS_SCORE],
           game.mem[SYS_SCORE2], game.mem[SYS_DELAY], (unsigned)game_hash(&game));
    fflush(stdout);
}

int main(int argc, char **argv)
{
    if (argc < 2) {
        fprintf(stderr, "usage: gamecli game.lua [--seed N] [--keys 1,2,..] [--trace] [--interactive] "
                        "[--mem A:N] [--screen]\n");
        return 2;
    }
    FILE *f = fopen(argv[1], "rb");
    if (!f) { perror(argv[1]); return 2; }
    size_t n = fread(script, 1, sizeof script, f);
    fclose(f);

    int32_t seed = 1, want_screen = 0, want_trace = 0, interactive = 0, mem_a = -1, mem_n = 0;
    const char *keys = "";
    for (int i = 2; i < argc; i++) {
        if (!strcmp(argv[i], "--seed") && i + 1 < argc) seed = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--keys") && i + 1 < argc) keys = argv[++i];
        else if (!strcmp(argv[i], "--mem") && i + 1 < argc) sscanf(argv[++i], "%d:%d", &mem_a, &mem_n);
        else if (!strcmp(argv[i], "--screen")) want_screen = 1;
        else if (!strcmp(argv[i], "--trace")) want_trace = 1;
        else if (!strcmp(argv[i], "--interactive")) interactive = 1;
    }
    int e = game_open(&game, script, n, seed);
    if (e == GAME_OK && (want_trace || interactive)) print_frame(1);

    if (interactive) {
        char line[64];
        while (e == GAME_OK && fgets(line, sizeof line, stdin)) {
            e = game_update(&game, (int32_t)atoi(line));
            if (e == GAME_OK) print_frame(1);
        }
    } else {
        for (const char *p = keys; e == GAME_OK && *p;) {
            char *end;
            long key = strtol(p, &end, 10);
            if (end == p) break;
            e = game_update(&game, (int32_t)key);
            if (e == GAME_OK && want_trace) print_frame(1);
            p = *end == ',' ? end + 1 : end;
        }
    }
    if (e != GAME_OK) printf("error=%s message=%s\n", game_error_name(e), game_message(&game));
    if (e == GAME_OK && mem_a >= 0 && mem_n > 0 && mem_a + mem_n <= GAME_MEM_WORDS) {
        printf("mem[%d..%d]=", mem_a, mem_a + mem_n - 1);
        for (int i = 0; i < mem_n; i++) printf("%s%d", i ? " " : "", game.mem[mem_a + i]);
        printf("\n");
    }
    if (e == GAME_OK && !want_trace && !interactive) print_frame(want_screen);
    game_close(&game);
    return e == GAME_OK ? 0 : 3;
}
