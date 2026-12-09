#!/usr/bin/env python3
"""Ассемблер УВМ (задача 3). Язык - CSV (op,arg), см. README.md.
python3 asm.py исходный_файл выходной_файл [--test]"""
import csv
import sys
from isa import ISA
from uvmcore import UvmError, asm_main


def parse(text):
    lines = [l for l in text.splitlines() if l.strip() and not l.lstrip().startswith('#')]
    rows = list(csv.reader(lines, skipinitialspace=True))
    if not rows or [c.strip().lower() for c in rows[0]] != ['op', 'arg']:
        raise UvmError("первая строка CSV должна быть заголовком: op,arg")
    ir = []
    for n, row in enumerate(rows[1:], 2):
        if len(row) != 2:
            raise UvmError("строка %d: ожидалось два столбца (op,arg)" % n)
        op = row[0].strip().lower()
        if op not in ISA.spec:
            raise UvmError("строка %d: неизвестная операция %r" % (n, row[0]))
        try:
            arg = int(row[1])
        except ValueError:
            raise UvmError("строка %d: аргумент %r не число" % (n, row[1]))
        ir.append((op, {'B': arg}))
    return ir


if __name__ == '__main__':
    sys.exit(asm_main(ISA, parse, sys.argv))
