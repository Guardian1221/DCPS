# Задача 5. Makefile (замена make.bat)
CC      ?= gcc
CFLAGS  = -std=c11 -Wall -Wextra -O0 -g
SDLCF   = $(shell sdl2-config --cflags)
SDLLIBS = $(shell sdl2-config --libs)

PLAIN = task1 task2 task3 valgrind_demo ls
SDLP  = task10 task11 task12 task13 task14

all: $(PLAIN)
sdl: $(SDLP)

task1 task2 task3 valgrind_demo: %: %.c
	$(CC) $(CFLAGS) -o $@ $<

ls: ls.c
	$(CC) $(CFLAGS) -o $@ $<

$(SDLP): %: %.c font3x5.h gui.h
	$(CC) $(CFLAGS) $(SDLCF) -o $@ $< $(SDLLIBS)

# Задача 6. Статический анализ
CPPCHECK_FLAGS = --enable=all --inconclusive --std=c11 --suppress=missingIncludeSystem

cppcheck:
	cppcheck $(CPPCHECK_FLAGS) task1.c task2.c task3.c ls.c valgrind_demo.c

clang-analyze:
	for f in task1 task2 task3 ls valgrind_demo; do \
	  clang --analyze -Xanalyzer -analyzer-output=text $(CFLAGS) $$f.c; done

valgrind: valgrind_demo
	valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./valgrind_demo

clean:
	rm -f $(PLAIN) $(SDLP) *.o *.plist *.bin *.exe font_test

.PHONY: all sdl cppcheck clang-analyze valgrind clean
