#!/usr/bin/env python3
"""Генерирует программы на языке ассемблера УВМ (задача 1) в каталог programs/."""
SRC, DST = 1000, 1100


def init_vector(base, values):
    """Запись вектора в память константами: r1 = база, r2 = значение, память[r1 + i] = r2."""
    out = ['ldc r1, %d' % base]
    for i, v in enumerate(values):
        out += ['ldc r2, %d' % v, 'wr [r1+%d], r2' % i]
    return out


def copy_program(values):
    out = ['; Копирование массива из %d в %d' % (SRC, DST)] + init_vector(SRC, values)
    out += ['ldc r3, %d' % DST]
    for i in range(len(values)):
        out += ['ldc r4, %d' % (SRC + i), 'rd r5, [r4]', 'wr [r3+%d], r5' % i]
    return out


def abs_program(values):
    out = ['; abs() над вектором: результат в новом векторе по адресу %d' % DST]
    out += init_vector(SRC, values)
    for i in range(len(values)):
        out += ['ldc r4, %d' % (SRC + i), 'rd r5, [r4]',
                'ldc r3, %d' % (DST + i), 'abs [r3], r5']
    return out


def alu_program():
    return ['; Проверка abs(): результаты в ячейках 2000..2002',
            'ldc r1, -7', 'ldc r2, 2000', 'abs [r2], r1',
            'ldc r1, 0', 'ldc r2, 2001', 'abs [r2], r1',
            'ldc r1, 12345', 'ldc r2, 2002', 'abs [r2], r1']


VECTORS = {
    'test1': [-5, 3, 0, -128, 77, -1, 1000000, -65536],
    'test2': [1, 2, 3, 4, 5, 6, 7, 8],
    'test3': [-8, -7, -6, -5, -4, -3, -2, -1],
}

if __name__ == '__main__':
    files = {'copy': copy_program(VECTORS['test1']), 'alu': alu_program()}
    for name, v in VECTORS.items():
        files[name] = abs_program(v)
    for name, lines in files.items():
        with open('programs/%s.asm' % name, 'w', encoding='utf-8') as f:
            f.write('\n'.join(lines) + '\n')
    print('создано программ:', len(files))
