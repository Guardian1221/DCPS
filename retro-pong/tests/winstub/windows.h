/* Минимальная заглушка windows.h: только объявления, использованные в platform/term_win32.c.
 * Нужна лишь для проверки синтаксиса и типов на машине без MinGW; в реальную сборку не входит. */
#ifndef WINSTUB_H
#define WINSTUB_H
typedef void *HANDLE;
typedef unsigned long DWORD;
typedef unsigned int UINT;
typedef int BOOL;
#define STD_OUTPUT_HANDLE ((DWORD)-11)
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#define CP_UTF8 65001
HANDLE GetStdHandle(DWORD);
BOOL GetConsoleMode(HANDLE, DWORD *);
BOOL SetConsoleMode(HANDLE, DWORD);
UINT GetConsoleOutputCP(void);
BOOL SetConsoleOutputCP(UINT);
void Sleep(DWORD);
DWORD GetTickCount(void);
DWORD GetCurrentProcessId(void);
#endif
