/* Платформенный слой для Unix-подобных систем (Linux, macOS, *BSD): termios + ANSI-последовательности. */
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>
#include <termios.h>
#include <signal.h>
#include <poll.h>
#include "platform.h"
#include "render.h"

static struct termios saved;
static int raw_enabled;
static volatile sig_atomic_t got_signal;

static void on_signal(int sig) { (void)sig; got_signal = 1; }

int plat_init(void)
{
    if (isatty(STDIN_FILENO) && tcgetattr(STDIN_FILENO, &saved) == 0) {
        struct termios t = saved;
        t.c_lflag &= ~(tcflag_t)(ICANON | ECHO);
        t.c_cc[VMIN] = 0;
        t.c_cc[VTIME] = 0;
        if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &t) != 0)
            return 1;
        raw_enabled = 1;
    }
    signal(SIGINT, on_signal);
    signal(SIGTERM, on_signal);
    fputs("\x1b[?25l\x1b[2J", stdout);            /* скрыть курсор, очистить экран */
    return 0;
}

void plat_shutdown(void)
{
    fputs("\x1b[?25h\n", stdout);
    fflush(stdout);
    if (raw_enabled) {
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &saved);
        raw_enabled = 0;
    }
}

void plat_sleep_ms(int ms)
{
    struct timespec ts = { ms / 1000, (long)(ms % 1000) * 1000000L };
    while (nanosleep(&ts, &ts) == -1 && errno == EINTR && !got_signal) {}
}

/* Читает всё накопленное в буфере ввода; возвращает последнюю значимую клавишу. */
int plat_poll_key(void)
{
    int key = KEY_NONE;
    if (got_signal)
        return PLAT_QUIT;
    for (;;) {
        struct pollfd p = { STDIN_FILENO, POLLIN, 0 };
        if (poll(&p, 1, 0) <= 0 || !(p.revents & (POLLIN | POLLHUP)))
            break;
        unsigned char c;
        ssize_t n = read(STDIN_FILENO, &c, 1);
        if (n <= 0)
            return key == KEY_NONE && n == 0 && !raw_enabled ? PLAT_QUIT : key;   /* конец ввода при запуске без tty */
        if (c == 'q' || c == 'Q' || c == 3)
            return PLAT_QUIT;
        if (c == 'w' || c == 'W') key = KEY_UP;
        else if (c == 's' || c == 'S') key = KEY_DOWN;
        else if (c == ' ') key = KEY_FIRE;
        else if (c == 0x1b) {                       /* стрелки: ESC [ A / ESC [ B */
            unsigned char seq[2];
            if (read(STDIN_FILENO, &seq[0], 1) == 1 && seq[0] == '[' && read(STDIN_FILENO, &seq[1], 1) == 1) {
                if (seq[1] == 'A') key = KEY_UP;
                else if (seq[1] == 'B') key = KEY_DOWN;
            }
        }
    }
    return key;
}

void plat_draw(const Game *vm)
{
    render_frame(stdout, vm, 1);
}

int32_t plat_seed(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    return (int32_t)((uint32_t)ts.tv_nsec ^ (uint32_t)ts.tv_sec ^ ((uint32_t)getpid() << 8)) | 1;
}
