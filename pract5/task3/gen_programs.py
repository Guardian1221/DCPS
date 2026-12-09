#!/usr/bin/env python3
"""Генерирует программы на языке CSV (задача 3) в каталог programs/."""
SRC, DST = 1000, 1100


def init_vector(base, values):
    out = []
    for i, v in enumerate(values):
        out += [('ldc', v), ('wr', base + i)]
    return out


def copy_program(values):
    out = init_vector(SRC, values)
    for i in range(len(values)):
        out += [('ldc', SRC), ('rd', i), ('wr', DST + i)]
    return out


def sgn_program(values):
    """sgn() над вектором: результат записывается в исходный вектор."""
    out = init_vector(SRC, values)
    for i in range(len(values)):
        out += [('sgn', SRC + i), ('wr', SRC + i)]
    return out


def alu_program():
    """sgn(-9), sgn(0), sgn(55) -> ячейки 301, 303, 305."""
    out = []
    for k, v in enumerate([-9, 0, 55]):
        out += [('ldc', v), ('wr', 300 + 2 * k), ('sgn', 300 + 2 * k), ('wr', 301 + 2 * k)]
    return out


VECTORS = {'test1': [-5, 3, 0, -128, 77], 'test2': [10, 20, 30, 40, 50],
           'test3': [-1, 0, 1, -1000000, 1000000]}

if __name__ == '__main__':
    files = {'copy': copy_program([4, 8, 15, 16, 23]), 'alu': alu_program()}
    files.update({k: sgn_program(v) for k, v in VECTORS.items()})
    for name, prog in files.items():
        with open('programs/%s.csv' % name, 'w', encoding='utf-8') as f:
            f.write('op,arg\n' + ''.join('%s,%d\n' % c for c in prog))
    print('создано программ:', len(files))
