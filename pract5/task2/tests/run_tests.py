#!/usr/bin/env python3
"""Сквозные тесты: ассемблер -> файл -> интерпретатор -> дамп CSV. Запуск из каталога задачи."""
import csv
import os
import subprocess
import sys

sys.path.insert(0, os.getcwd())
from gen_programs import SRC, DST, VEC, BASE, VECTORS    # noqa: E402

PY = sys.executable
SPEC_BYTES = [[0x98, 0x09], [0x6E, 0x4D, 0x00, 0x00, 0x00], [0x26], [0x3D, 0x2D, 0x02, 0x00]]
failed = 0


def check(name, ok, detail=''):
    global failed
    print('%-48s %s %s' % (name, 'OK' if ok else 'ОШИБКА', detail))
    failed += not ok


def assemble(src, out):
    subprocess.run([PY, 'asm.py', src, out], check=True, capture_output=True)


def run(binary, dump, first, last):
    subprocess.run([PY, 'interp.py', binary, dump, str(first), str(last)], check=True, capture_output=True)
    with open(dump, newline='') as f:
        return {int(a): int(v) for a, v in list(csv.reader(f))[1:]}


assemble('programs/spec.json', 'programs/spec.bin')
data = open('programs/spec.bin', 'rb').read()
check('Этап 2: байты из спецификации (4 команды)', data == bytes(b for c in SPEC_BYTES for b in c),
      '(%d байт)' % len(data))

assemble('programs/copy.json', 'programs/copy.bin')
mem = run('programs/copy.bin', 'programs/copy.csv', SRC, DST + 7)
check('Этап 3: копирование массива', [mem[DST + i] for i in range(8)] == [9, 8, 7, 6, 5, 4, 3, 2],
      str([mem[DST + i] for i in range(8)]))

assemble('programs/alu.json', 'programs/alu.bin')
mem = run('programs/alu.bin', 'programs/alu.csv', 205, 220)
check('Этап 4: pow: 2**3, 5**4, 7**0', [mem[210], mem[206], mem[220]] == [8, 625, 1],
      str([mem[210], mem[206], mem[220]]))

for name, vec in VECTORS.items():
    assemble('programs/%s.json' % name, 'programs/%s.bin' % name)
    mem = run('programs/%s.bin' % name, 'programs/%s.csv' % name, VEC, VEC + 7)
    got = [mem[VEC + i] for i in range(8)]
    check('Этап 5: %s (число %d)' % (name, BASE), got == [BASE ** x for x in vec],
          'вектор %s -> %s' % (vec, got))
sys.exit(1 if failed else 0)
