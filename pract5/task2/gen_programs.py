#!/usr/bin/env python3
"""Генерирует программы на языке JSON (задача 2) в каталог programs/."""
import json

SRC, DST, VEC = 130, 150, 200               # адреса за кодом программы и в пределах 8-битной константы
BASE = 153                                  # число, которое возводится в степень элементов вектора


def ldc(v):
    return {'op': 'ldc', 'value': v}


def init_vector(base, values):
    """На стек кладутся адрес, затем значение; wr записывает значение по адресу."""
    out = []
    for i, v in enumerate(values):
        out += [ldc(base + i), ldc(v), {'op': 'wr'}]
    return out


def copy_program(values):
    out = init_vector(SRC, values)
    for i in range(len(values)):
        out += [ldc(DST + i), {'op': 'rd', 'addr': SRC + i}, {'op': 'wr'}]
    return out


def pow_program(values):
    """Вектор и число 153: память[200 + i] = 153 ** память[200 + i] (результат в исходный вектор)."""
    out = init_vector(VEC, values)
    for i in range(len(values)):
        out += [ldc(VEC), ldc(BASE), {'op': 'pow', 'b': i, 'c': i}]
    return out


def alu_program():
    """память[210] = 3, память[205] = 4, память[220] = 0."""
    out = init_vector(210, [3]) + init_vector(205, [4]) + init_vector(220, [0])
    out += [ldc(210), ldc(2), {'op': 'pow', 'b': 0, 'c': 0}]      # 2 ** 3 -> память[210]
    out += [ldc(205), ldc(5), {'op': 'pow', 'b': 1, 'c': 0}]      # 5 ** 4 -> память[206]
    out += [ldc(220), ldc(7), {'op': 'pow', 'b': 0, 'c': 0}]      # 7 ** 0 -> память[220]
    return out


VECTORS = {'test1': [0, 1, 2, 3, 4, 5, 6, 7], 'test2': [7, 6, 5, 4, 3, 2, 1, 0],
           'test3': [2, 2, 5, 8, 1, 3, 0, 4]}

if __name__ == '__main__':
    files = {'copy': copy_program([9, 8, 7, 6, 5, 4, 3, 2]), 'alu': alu_program()}
    files.update({k: pow_program(v) for k, v in VECTORS.items()})
    for name, prog in files.items():
        with open('programs/%s.json' % name, 'w', encoding='utf-8') as f:
            f.write('{"program": [\n' + ',\n'.join('  ' + json.dumps(c) for c in prog) + '\n]}\n')
    print('создано программ:', len(files))
