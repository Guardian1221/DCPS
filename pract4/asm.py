#!/usr/bin/env python3
"""Одноадресная виртуальная машина из раздела 6.1 книги "The AWK Programming Language".
Задания 1-4: двухпроходный ассемблер, кодирование команд числами, интерпретатор.

Запуск: python3 asm.py программа.asm [число ...]   (числа - входные данные для get)
"""
import re
import sys


class AsmError(Exception):
    pass


# Коды операций (задание 3): код операции = первые 2 цифры числа, адрес = остальные 3
OPCODES = {'const': 0, 'get': 1, 'put': 2, 'ld': 3, 'st': 4, 'add': 5,
           'sub': 6, 'jpos': 7, 'jz': 8, 'j': 9, 'halt': 10}
NAMES = {v: k for k, v in OPCODES.items()}


# задание 1
def first_pass(text, known_ops):
    """Первый проход: разбор строк, построение таблицы символов (метка -> номер команды)
    и промежуточного представления [(операция, (операнды...)), ...] в символической форме.
    Формат строки:  [метка] операция [операнды через запятую или пробел]  # комментарий"""
    code, symtab, pending = [], {}, []
    for n, raw in enumerate(text.splitlines(), 1):
        line = raw.split('#')[0].strip()
        if not line:
            continue
        toks = [t for t in re.split(r'[,\s]+', line) if t]
        if toks[0] not in known_ops:
            label = toks.pop(0).rstrip(':')
            if label in symtab or label in pending:
                raise AsmError("строка %d: метка %r определена повторно" % (n, label))
            pending.append(label)
            if not toks:
                continue
        op, args = toks[0], toks[1:]
        if op not in known_ops:
            raise AsmError("строка %d: неизвестная операция %r" % (n, op))
        for label in pending:
            symtab[label] = len(code)
        pending = []
        code.append((op, tuple(args)))
    for label in pending:
        symtab[label] = len(code)
    return code, symtab


# задание 2
def second_pass(code, symtab, names=None):
    """Второй проход: метки в операндах заменяются значениями из таблицы символов,
    числа преобразуются в int. names - регулярное выражение допустимых имён (регистры)."""
    result = []
    for op, args in code:
        new = []
        for a in args:
            if a in symtab:
                new.append(symtab[a])
            elif re.fullmatch(r'-?\d+', a):
                new.append(int(a))
            elif names and re.fullmatch(names, a):
                new.append(a)
            else:
                raise AsmError("операция %s: неопределённая метка %r" % (op, a))
        result.append((op, tuple(new)))
    return result


def format_code(code):
    return [' '.join([op] + [str(a) for a in args]) for op, args in code]


# ---------------------------------------------------------------- задание 3
def encode(code):
    """Команда -> число: две первые десятичные цифры - код операции, три последние - аргумент."""
    words = []
    for op, args in code:
        arg = args[0] if args else 0
        if not 0 <= arg <= 999:
            raise AsmError("%s: аргумент %d не помещается в 3 цифры" % (op, arg))
        words.append(OPCODES[op] * 1000 + arg)
    return words


# ---------------------------------------------------------------- задание 4
def run(words, read, write, max_steps=1_000_000):
    """Интерпретатор: память mem содержит программу и данные, acc - аккумулятор, pc - счётчик."""
    mem = list(words) + [0] * (1000 - len(words))
    acc, pc = 0, 0
    for _ in range(max_steps):
        op, arg = divmod(mem[pc], 1000)
        pc += 1
        name = NAMES.get(op)
        if name == 'get':
            acc = read()
        elif name == 'put':
            write(acc)
        elif name == 'ld':
            acc = mem[arg]
        elif name == 'st':
            mem[arg] = acc
        elif name == 'add':
            acc += mem[arg]
        elif name == 'sub':
            acc -= mem[arg]
        elif name == 'jpos':
            if acc > 0:
                pc = arg
        elif name == 'jz':
            if acc == 0:
                pc = arg
        elif name == 'j':
            pc = arg
        elif name == 'halt':
            return
        else:
            raise AsmError("недопустимая команда %d по адресу %d" % (mem[pc - 1], pc - 1))
    raise AsmError("превышен лимит шагов")


def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 2
    text = open(argv[1], encoding='utf-8').read()
    inputs = [int(x) for x in argv[2:]]
    code, symtab = first_pass(text, OPCODES)
    print("Таблица символов:", ', '.join('%s=%d' % kv for kv in sorted(symtab.items())))
    print("Первый проход (символическая форма):")
    for i, line in enumerate(format_code(code)):
        print("  %2d  %s" % (i, line))
    resolved = second_pass(code, symtab)
    print("Второй проход (метки заменены адресами):")
    for i, line in enumerate(format_code(resolved)):
        print("  %2d  %s" % (i, line))
    words = encode(resolved)
    print("Код:", ' '.join('%05d' % w for w in words))
    print("Выполнение:")
    it = iter(inputs)

    def read():
        v = next(it)
        print("<- %d" % v)
        return v
    run(words, read, lambda v: print("-> %d" % v))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
