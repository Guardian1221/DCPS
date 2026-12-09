# Практическая работа 2. Сборка.
# Настоящий Lua: make LUA_INC=-I/path/to/lua/src LUA_LIB=/path/to/lua/src/liblua.a
CC       ?= gcc
CFLAGS   = -std=c11 -Wall -Wextra -O2 -g
LUA_INC ?= -Icompat
LUA_LIB ?= -l:liblua5.4.so.0 -lm -ldl
SDLCF    = $(shell sdl2-config --cflags 2>/dev/null)
SDLLIBS  = $(shell sdl2-config --libs 2>/dev/null)

all: task1_hello task2_discriminant luai libfast.so
engine: engine.c
	$(CC) $(CFLAGS) $(LUA_INC) $(SDLCF) -o $@ $< $(LUA_LIB) $(SDLLIBS)
task1_hello task2_discriminant: %: %.c
	$(CC) $(CFLAGS) $(LUA_INC) -o $@ $< $(LUA_LIB)
luai: luai.c natives.c natives.h fastlua.c libfast.so
	$(CC) $(CFLAGS) $(LUA_INC) -o $@ luai.c natives.c fastlua.c -L. -lfast -Wl,-rpath,'$$ORIGIN' $(LUA_LIB)
libfast.so: libfast.c libfast.h
	$(CC) $(CFLAGS) -shared -fPIC -o $@ libfast.c -lm
clean:
	rm -f task1_hello task2_discriminant luai engine libfast.so fastlua.o *.o
.PHONY: all engine clean
