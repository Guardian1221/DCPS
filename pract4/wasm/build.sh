#!/bin/sh
# Сборка WebAssembly без Emscripten: clang + wasm-ld
clang --target=wasm32 -Os -nostdlib -Wl,--no-entry -o s.wasm s.c
clang --target=wasm32 -Os -nostdlib -Wl,--no-entry -Wl,--allow-undefined -o sum.wasm sum.c
