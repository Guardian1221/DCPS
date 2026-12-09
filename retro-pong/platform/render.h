/* Текстовое представление кадра, общее для консольных платформ. */
#ifndef RENDER_H
#define RENDER_H

#include <stdio.h>
#include "../core/game.h"

static const char RENDER_GLYPHS[] = " #|O:";      /* пусто, стена, ракетка, мяч, сетка */

/* Печатает кадр в f, начиная с левого верхнего угла (последовательность ESC[H). */
static void render_frame(FILE *f, const Game *vm, int use_escapes)
{
    int w = vm->mem[SYS_WIDTH], h = vm->mem[SYS_HEIGHT];
    if (use_escapes)
        fputs("\x1b[H", f);
    fprintf(f, " PING-PONG   Вы: %d   Компьютер: %d%s\n", vm->mem[SYS_SCORE], vm->mem[SYS_SCORE2],
            use_escapes ? "\x1b[K" : "");
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            int code = vm->mem[SYS_SCREEN + y * w + x];
            fputc(RENDER_GLYPHS[(code >= 0 && code < 5) ? code : 0], f);
        }
        fputs(use_escapes ? "\x1b[K\n" : "\n", f);
    }
    if (vm->mem[SYS_STATE] == 2)
        fputs(" ВЫ ВЫИГРАЛИ! Пробел - новая игра, q - выход\x1b[K\n", f);
    else if (vm->mem[SYS_STATE] == 1)
        fputs(" Вы проиграли. Пробел - новая игра, q - выход\x1b[K\n", f);
    else
        fputs(" W/S или стрелки - ракетка, q - выход\x1b[K\n", f);
    fflush(f);
}

#endif
