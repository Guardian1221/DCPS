#!/usr/bin/env python3
"""Сквозные тесты: ассемблер -> файл -> интерпретатор -> дамп XML. Запуск из каталога задачи."""
import os
import subprocess
import sys
import xml.etree.ElementTree as ET

sys.path.insert(0, os.getcwd())
from gen_programs import SRC, DST, VECTORS            # noqa: E402

PY = sys.executable
SPEC_BYTES = [
    [0x1A, 0x67, 0x05, 0x00, 0x00, 0x00],
    [0x6E, 0xE2, 0x06, 0x00, 0x00, 0x00],
    [0xB1, 0x3B, 0x80, 0x47, 0x01, 0x00],
    [0xFB, 0x25, 0x08, 0x00, 0x00, 0x00],
]
failed = 0


def check(name, ok, detail=''):
    global failed
    print('%-48s %s %s' % (name, 'OK' if ok else 'ОШИБКА', detail))
    failed += not ok


def assemble(src, out):
    subprocess.run([PY, 'asm.py', src, out], check=True, capture_output=True)


def run(binary, dump, first, last):
    subprocess.run([PY, 'interp.py', binary, dump, str(first), str(last)], check=True, capture_output=True)
    cells = ET.parse(dump).getroot()
    return {int(c.get('address')): int(c.text) for c in cells}


assemble('programs/spec.asm', 'programs/spec.bin')
data = open('programs/spec.bin', 'rb').read()
expected = bytes(b for chunk in SPEC_BYTES for b in chunk)
check('Этап 2: байты из спецификации (4 команды)', data == expected, '(%d байт)' % len(data))

assemble('programs/copy.asm', 'programs/copy.bin')
mem = run('programs/copy.bin', 'programs/copy.xml', SRC, DST + 7)
v = VECTORS['test1']
check('Этап 3: копирование массива', [mem[DST + i] for i in range(8)] == v == [mem[SRC + i] for i in range(8)],
      str([mem[DST + i] for i in range(8)]))

assemble('programs/alu.asm', 'programs/alu.bin')
mem = run('programs/alu.bin', 'programs/alu.xml', 2000, 2002)
check('Этап 4: abs(-7), abs(0), abs(12345)', [mem[2000], mem[2001], mem[2002]] == [7, 0, 12345],
      str([mem[2000], mem[2001], mem[2002]]))

for name, vec in VECTORS.items():
    assemble('programs/%s.asm' % name, 'programs/%s.bin' % name)
    mem = run('programs/%s.bin' % name, 'programs/%s.xml' % name, SRC, DST + 7)
    got = [mem[DST + i] for i in range(8)]
    check('Этап 5: %s' % name, got == [abs(x) for x in vec] and [mem[SRC + i] for i in range(8)] == vec,
          'вход %s -> %s' % (vec, got))
sys.exit(1 if failed else 0)
