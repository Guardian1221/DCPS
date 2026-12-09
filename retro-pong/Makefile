# retro-pong: сборка проекта (GNU make). Нужны gcc (или другой C11/C99-компилятор), make, Python 3;
# для WebAssembly - clang с wasm32 и wasm-ld; для тестов wasm - Node.js.
CC       ?= gcc
CLANG    ?= clang
B        = build
CFLAGS   ?= -O2
CWARN    = -Wall -Wextra
SAN      = -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=undefined
FUZZ_ITERS ?= 50000

LUA_SRC  = $(sort $(wildcard third_party/lua/*.c))
LUA_NAMES = $(notdir $(basename $(LUA_SRC)))
# Lua компилируется как C99 с локальными настройками; это сторонний код, предупреждения не подавляются, но и не нужны
LUA_FLAGS = -std=c99 -include third_party/lua_local.h -Ithird_party/lua
LUA_OBJ  = $(addprefix $(B)/obj/,$(addsuffix .o,$(LUA_NAMES)))
LUA_OBJ_SAN = $(addprefix $(B)/obj_san/,$(addsuffix .o,$(LUA_NAMES)))
GAME_FLAGS = -std=c11 $(CWARN) -Wpedantic -Ithird_party/lua

all: $(B)/pong

$(B)/obj $(B)/obj_san $(B)/wasm $(B):
	mkdir -p $@

# --- Lua и ядро игры, нативная сборка (без санитайзеров и с ними)
$(B)/obj/%.o: third_party/lua/%.c | $(B)/obj
	$(CC) $(CFLAGS) $(LUA_FLAGS) -c -o $@ $<
$(B)/obj/game.o: core/game.c core/game.h | $(B)/obj
	$(CC) $(CFLAGS) $(GAME_FLAGS) -c -o $@ $<
$(B)/obj_san/%.o: third_party/lua/%.c | $(B)/obj_san
	$(CC) $(SAN) $(LUA_FLAGS) -c -o $@ $<
$(B)/obj_san/game.o: core/game.c core/game.h | $(B)/obj_san
	$(CC) $(SAN) $(GAME_FLAGS) -c -o $@ $<

# --- встроенный скрипт игры
$(B)/game_script.h: game/pong.lua tools/embed.py | $(B)
	python3 tools/embed.py $< $@

# --- терминальная версия (Unix-подобные системы)
$(B)/pong: platform/game_loop.c platform/term_posix.c platform/platform.h platform/render.h \
           $(B)/game_script.h $(B)/obj/game.o $(LUA_OBJ)
	$(CC) $(CFLAGS) $(GAME_FLAGS) -I$(B) -o $@ platform/game_loop.c platform/term_posix.c $(B)/obj/game.o $(LUA_OBJ) -lm

# --- headless-запускатель (для тестов и отладки)
$(B)/gamecli: tools/gamecli.c core/game.h $(B)/obj/game.o $(LUA_OBJ)
	$(CC) $(CFLAGS) $(GAME_FLAGS) -o $@ tools/gamecli.c $(B)/obj/game.o $(LUA_OBJ) -lm

# --- тесты и фаззер хоста (всё, включая Lua, под ASan + UBSan)
$(B)/test_game: tests/test_game.c core/game.h $(B)/obj_san/game.o $(LUA_OBJ_SAN)
	$(CC) $(SAN) $(GAME_FLAGS) -o $@ tests/test_game.c $(B)/obj_san/game.o $(LUA_OBJ_SAN) -lm

$(B)/fuzz_game: tests/fuzz_game.c core/game.h $(B)/obj_san/game.o $(LUA_OBJ_SAN)
	$(CC) $(SAN) $(GAME_FLAGS) -o $@ tests/fuzz_game.c $(B)/obj_san/game.o $(LUA_OBJ_SAN) -lm

fuzz: $(B)/fuzz_game
	$(B)/fuzz_game game/pong.lua $(FUZZ_ITERS) 1

# --- WebAssembly (wasm32, без libc и без setjmp: см. README)
WASM_CC  = $(CLANG) --target=wasm32 -O2 -ffreestanding -fno-builtin -nostdlib -mbulk-memory
WASM_OBJ = $(addprefix $(B)/wasm/,$(addsuffix .o,$(LUA_NAMES))) $(B)/wasm/game.o $(B)/wasm/wasm_libc.o
WASM_LINK = $(CLANG) --target=wasm32 -nostdlib -Wl,--no-entry -Wl,--export-memory -Wl,-z,stack-size=524288

$(B)/wasm/%.o: third_party/lua/%.c platform/wasm_lua.h | $(B)/wasm
	$(WASM_CC) -std=c99 -include platform/wasm_lua.h -isystem platform/wasm_libc -Ithird_party/lua -c -o $@ $<
$(B)/wasm/game.o: core/game.c core/game.h | $(B)/wasm
	$(WASM_CC) -std=c11 $(CWARN) -include platform/wasm_lua.h -isystem platform/wasm_libc -Ithird_party/lua -c -o $@ $<
$(B)/wasm/wasm_libc.o: platform/wasm_libc.c | $(B)/wasm
	$(WASM_CC) -std=c11 $(CWARN) -c -o $@ $<
$(B)/wasm/wasm_api.o: platform/wasm_api.c core/game.h $(B)/game_script.h | $(B)/wasm
	$(WASM_CC) -std=c11 $(CWARN) -I$(B) -c -o $@ $<
$(B)/game.wasm: $(WASM_OBJ) $(B)/wasm/wasm_api.o
	$(WASM_LINK) -o $@ $^

# Сборки с проверочными скриптами (ошибка при выполнении, бесконечный цикл) для теста ошибок в wasm
$(B)/script_%.h: tests/scripts/%.lua tools/embed.py | $(B)
	python3 tools/embed.py $< $@
$(B)/wasm/api_%.o: platform/wasm_api.c core/game.h $(B)/script_%.h | $(B)/wasm
	$(WASM_CC) -std=c11 $(CWARN) -I$(B) '-DGAME_SCRIPT_HEADER="script_$*.h"' -c -o $@ $<
$(B)/test_%.wasm: $(WASM_OBJ) $(B)/wasm/api_%.o
	$(WASM_LINK) -o $@ $^

wasm: $(B)/game.wasm
	cp $(B)/game.wasm web/game.wasm
	@echo "Веб-версия: cd web && python3 -m http.server, затем http://localhost:8000"

# --- проверка синтаксиса Windows-версии на заглушках (без MinGW)
winsyntax: $(B)/game_script.h
	$(CC) $(GAME_FLAGS) -fsyntax-only -Itests/winstub -I$(B) platform/game_loop.c platform/term_win32.c core/game.c

# --- тесты
test: $(B)/test_game $(B)/gamecli $(B)/pong $(B)/game.wasm $(B)/test_runtime_error.wasm $(B)/test_infinite_loop.wasm $(B)/fuzz_game
	$(B)/test_game
	python3 -W error::ResourceWarning tests/test_pong.py
	python3 tests/test_terminal.py
	python3 tests/test_wasm.py
	$(B)/fuzz_game game/pong.lua 3000 7
	$(MAKE) -s winsyntax

clean:
	rm -rf $(B)

.PHONY: all test clean wasm fuzz winsyntax
