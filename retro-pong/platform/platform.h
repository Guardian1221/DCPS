/* Интерфейс платформенного слоя. Игровой цикл (game_loop.c) общий для всех
 * консольных платформ; каждая платформа реализует только эти функции. */
#ifndef PLATFORM_H
#define PLATFORM_H

#include "../core/game.h"

#define PLAT_QUIT (-1)           /* plat_poll_key вернул: пользователь вышел */

int  plat_init(void);                    /* перевод терминала в игровой режим; 0 - успех */
void plat_shutdown(void);                /* восстановление терминала */
int  plat_poll_key(void);                /* KEY_* (последняя нажатая с прошлого вызова), KEY_NONE или PLAT_QUIT */
void plat_draw(const Game *vm);            /* вывод кадра */
void plat_sleep_ms(int ms);
int32_t plat_seed(void);                 /* случайное начальное значение */

#endif
