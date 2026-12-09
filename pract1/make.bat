@echo off
rem Задачи 4: сборка с -Wall -Wextra (MinGW-w64)
gcc -Wall -Wextra -o task1.exe task1.c
gcc -Wall -Wextra -o task2.exe task2.c
gcc -Wall -Wextra -o task3.exe task3.c
gcc -Wall -Wextra -o task10.exe task10.c -lmingw32 -lSDL2main -lSDL2
