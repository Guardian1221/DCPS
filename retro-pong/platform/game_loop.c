/* Общий игровой цикл консольных платформ: Lua-игра (core/game.c) + платформенный слой.
 *   pong [--seed N]       без --seed начальное значение берётся из plat_seed() */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "platform.h"
#include "game_script.h"        /* сгенерировано tools/embed.py: game_script[], GAME_SCRIPT_LEN */

static Game game;

static int fail(const char *what, int err)
{
    plat_shutdown();
    fprintf(stderr, "ошибка игры (%s): %s: %s\n", what, game_error_name(err), game_message(&game));
    game_close(&game);
    return 1;
}

int main(int argc, char **argv)
{
    int32_t seed = 0;
    int have_seed = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--seed") && i + 1 < argc) { seed = atoi(argv[++i]); have_seed = 1; }
        else { fprintf(stderr, "usage: %s [--seed N]\n", argv[0]); return 2; }
    }
    if (!have_seed) seed = plat_seed();

    int err = game_open(&game, (const char *)game_script, GAME_SCRIPT_LEN, seed);
    if (err != GAME_OK) {
        fprintf(stderr, "ошибка игры (загрузка): %s: %s\n", game_error_name(err), game_message(&game));
        return 1;
    }
    if (plat_init() != 0) {
        fprintf(stderr, "не удалось инициализировать терминал\n");
        game_close(&game);
        return 1;
    }

    for (;;) {
        plat_draw(&game);
        plat_sleep_ms(game.mem[SYS_DELAY] > 0 ? game.mem[SYS_DELAY] : 50);
        int key = plat_poll_key();
        if (key == PLAT_QUIT) break;
        err = game_update(&game, key);
        if (err != GAME_OK) return fail("update", err);
    }
    plat_shutdown();
    game_close(&game);
    return 0;
}
