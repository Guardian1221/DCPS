#!/usr/bin/env python3
"""Ассемблер УВМ (задача 2). Язык - JSON, см. README.md.
python3 asm.py исходный_файл выходной_файл [--test]"""
import json
import sys
from isa import ISA
from uvmcore import UvmError, asm_main

# операция JSON -> (имя команды, {поле: ключ JSON})
OPS = {'ldc': ('ldc', {'B': 'value'}), 'rd': ('rd', {'B': 'addr'}), 'wr': ('wr', {}),
       'pow': ('pow', {'B': 'b', 'C': 'c'})}


def parse(text):
    try:
        doc = json.loads(text)
    except json.JSONDecodeError as e:
        raise UvmError("некорректный JSON: %s" % e)
    if not isinstance(doc, dict) or not isinstance(doc.get('program'), list):
        raise UvmError('ожидался объект {"program": [...]}')
    ir = []
    for n, cmd in enumerate(doc['program'], 1):
        op = cmd.get('op') if isinstance(cmd, dict) else None
        if op not in OPS:
            raise UvmError("команда %d: неизвестная операция %r" % (n, op))
        name, mapping = OPS[op]
        fields = {}
        for field, key in mapping.items():
            if not isinstance(cmd.get(key), int):
                raise UvmError("команда %d (%s): нужен целочисленный ключ %r" % (n, op, key))
            fields[field] = cmd[key]
        ir.append((name, fields))
    return ir


if __name__ == '__main__':
    sys.exit(asm_main(ISA, parse, sys.argv))
