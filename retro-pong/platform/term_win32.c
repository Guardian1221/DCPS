/* Платформенный слой для Windows (консоль Windows 10+): Win32 API + ANSI-последовательности.
 * Сборка: MinGW (x86_64-w64-mingw32-gcc) или MSVC; см. README. */
#include <windows.h>
#include <conio.h>
#include <stdio.h>
#include "platform.h"
#include "render.h"

static HANDLE out_handle;
static DWORD saved_mode;
static UINT saved_cp;

int plat_init(void)
{
    out_handle = GetStdHandle(STD_OUTPUT_HANDLE);
    if (!GetConsoleMode(out_handle, &saved_mode))
        return 1;
    if (!SetConsoleMode(out_handle, saved_mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING))
        return 1;                              /* старая консоль без ANSI */
    saved_cp = GetConsoleOutputCP();
    SetConsoleOutputCP(CP_UTF8);
    fputs("\x1b[?25l\x1b[2J", stdout);
    return 0;
}

void plat_shutdown(void)
{
    fputs("\x1b[?25h\n", stdout);
    fflush(stdout);
    SetConsoleOutputCP(saved_cp);
    SetConsoleMode(out_handle, saved_mode);
}

void plat_sleep_ms(int ms) { Sleep((DWORD)ms); }

int plat_poll_key(void)
{
    int key = KEY_NONE;
    while (_kbhit()) {
        int c = _getch();
        if (c == 'q' || c == 'Q' || c == 3) return PLAT_QUIT;
        if (c == 'w' || c == 'W') key = KEY_UP;
        else if (c == 's' || c == 'S') key = KEY_DOWN;
        else if (c == ' ') key = KEY_FIRE;
        else if (c == 0 || c == 0xE0) {        /* расширенные клавиши: стрелки */
            c = _getch();
            if (c == 72) key = KEY_UP;
            else if (c == 80) key = KEY_DOWN;
        }
    }
    return key;
}

void plat_draw(const Game *vm) { render_frame(stdout, vm, 1); }

int32_t plat_seed(void) { return (int32_t)(GetTickCount() ^ (GetCurrentProcessId() << 8)) | 1; }
