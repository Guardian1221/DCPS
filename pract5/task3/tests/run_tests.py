#!/usr/bin/env python3
"""Сквозные тесты: ассемблер -> файл -> интерпретатор -> дамп JSON. Запуск из каталога задачи."""
import json
import os
import subprocess
import sys

sys.path.insert(0, os.getcwd())
from gen_programs import SRC, DST, VECTORS    # noqa: E402

PY = sys.executable
SPEC_BYTES = [[0x8F, 0x7B, 0x02, 0x00, 0x00], [0xE3, 0x05, 0x02], [0xFB, 0x20, 0x00, 0x00, 0x00],
              [0x30, 0xE3, 0x02, 0x00, 0x00]]
failed = 0


def check(name, ok, detail=''):
    global failed
    print('%-48s %s %s' % (name, 'OK' if ok else 'ОШИБКА', detail))
    failed += not ok


def assemble(src, out):
    subprocess.run([PY, 'asm.py', src, out], check=True, capture_output=True)


def run(binary, dump, first, last):
    subprocess.run([PY, 'interp.py', binary, dump, str(first), str(last)], check=True, capture_output=True)
    with open(dump, encoding='utf-8') as f:
        return {c['address']: c['value'] for c in json.load(f)['memory']}


assemble('programs/spec.csv', 'programs/spec.bin')
data = open('programs/spec.bin', 'rb').read()
check('Этап 2: байты из спецификации (4 команды)', data == bytes(b for c in SPEC_BYTES for b in c),
      '(%d байт)' % len(data))

assemble('programs/copy.csv', 'programs/copy.bin')
mem = run('programs/copy.bin', 'programs/copy.json', SRC, DST + 4)
check('Этап 3: копирование массива', [mem[DST + i] for i in range(5)] == [4, 8, 15, 16, 23],
      str([mem[DST + i] for i in range(5)]))

assemble('programs/alu.csv', 'programs/alu.bin')
mem = run('programs/alu.bin', 'programs/alu.json', 300, 305)
check('Этап 4: sgn(-9), sgn(0), sgn(55)', [mem[301], mem[303], mem[305]] == [-1, 0, 1],
      str([mem[301], mem[303], mem[305]]))

for name, vec in VECTORS.items():
    assemble('programs/%s.csv' % name, 'programs/%s.bin' % name)
    mem = run('programs/%s.bin' % name, 'programs/%s.json' % name, SRC, SRC + 4)
    got = [mem[SRC + i] for i in range(5)]
    check('Этап 5: %s' % name, got == [(x > 0) - (x < 0) for x in vec], 'вектор %s -> %s' % (vec, got))
sys.exit(1 if failed else 0)
