#!/usr/bin/env python3
"""embed.py script.lua out.h - превращает Lua-скрипт игры в C-заголовок (массив байт),
чтобы платформы содержали игру внутри исполняемого файла (нужно и для wasm без файловой системы)."""
import sys

src, dst = sys.argv[1], sys.argv[2]
data = open(src, 'rb').read()
lines = ['/* Сгенерировано tools/embed.py из %s - не редактировать */' % src,
         'static const unsigned char game_script[] = {']
for i in range(0, len(data), 16):
    lines.append('    ' + ', '.join(str(b) for b in data[i:i + 16]) + ',')
lines += ['};', 'enum { GAME_SCRIPT_LEN = %d };' % len(data), '']
open(dst, 'w').write('\n'.join(lines))
