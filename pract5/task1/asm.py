#!/usr/bin/env python3
"""Ассемблер УВМ (задача 1). Язык - мнемонический, см. README.md.
python3 asm.py исходный_файл выходной_файл [--test]"""
import re
import sys
from isa import ISA
from uvmcore import UvmError, asm_main

REG = r'r(\d+)'
PATTERNS = [
    ('ldc', re.compile(r'ldc\s+%s\s*,\s*(-?\d+)$' % REG)),
    ('rd', re.compile(r'rd\s+%s\s*,\s*\[\s*%s\s*\]$' % (REG, REG))),
    ('wr', re.compile(r'wr\s+\[\s*%s\s*(?:\+\s*(\d+))?\s*\]\s*,\s*%s$' % (REG, REG))),
    ('abs', re.compile(r'abs\s+\[\s*%s\s*\]\s*,\s*%s$' % (REG, REG))),
]


def parse(text):
    """Строка исходного текста -> элемент промежуточного представления (имя, поля)."""
    ir = []
    for n, raw in enumerate(text.splitlines(), 1):
        line = raw.split(';')[0].strip().lower()
        if not line:
            continue
        for name, rx in PATTERNS:
            m = rx.match(line)
            if not m:
                continue
            g = m.groups()
            if name == 'ldc':
                ir.append((name, {'B': int(g[0]), 'C': int(g[1])}))
            elif name == 'rd':
                ir.append((name, {'B': int(g[0]), 'C': int(g[1])}))
            elif name == 'wr':             # wr [rC + B], rD
                ir.append((name, {'C': int(g[0]), 'B': int(g[1] or 0), 'D': int(g[2])}))
            else:                          # abs [rB], rC
                ir.append((name, {'B': int(g[0]), 'C': int(g[1])}))
            break
        else:
            raise UvmError("строка %d: не удалось разобрать %r" % (n, raw.strip()))
    return ir


if __name__ == '__main__':
    sys.exit(asm_main(ISA, parse, sys.argv))
