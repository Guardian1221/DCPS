#!/usr/bin/env python3
"""Стековая виртуальная машина. Задания 5, 6 (программы) и 9 (двоичный формат файла кода)."""
import struct
import sys
from asm import AsmError, first_pass, second_pass, format_code

# Система команд. Команды с операндом: push, ld, st, jz, jpos, j, const
OPS = ['const', 'push', 'pop', 'dup', 'ld', 'st', 'get', 'put', 'add', 'sub', 'mul', 'div',
       'neg', 'jz', 'jpos', 'j', 'halt']
WITH_ARG = {'const', 'push', 'ld', 'st', 'jz', 'jpos', 'j'}


class StackMachine:
    """Операнды команд арифметики берутся с вершины стека, результат кладётся обратно."""

    def __init__(self, read=None, write=print, mem_size=256):
        self.stack, self.mem = [], [0] * mem_size
        self.read = read or (lambda: int(input("<- ")))
        self.write = write

    # элементарные операции со стеком (задание 5)
    def push(self, v):
        self.stack.append(v)

    def pop(self):
        if not self.stack:
            raise AsmError("стек пуст")
        return self.stack.pop()

    def binary(self, fn):
        b, a = self.pop(), self.pop()               # второй операнд лежит выше
        self.push(fn(a, b))

    def add(self):
        self.binary(lambda a, b: a + b)

    def sub(self):
        self.binary(lambda a, b: a - b)

    def mul(self):
        self.binary(lambda a, b: a * b)

    def div(self):
        def fn(a, b):
            if b == 0:
                raise AsmError("деление на ноль")
            return int(a / b)
        self.binary(fn)

    def neg(self):
        self.push(-self.pop())

    def put(self):
        self.write(self.pop())

    # выполнение (задания 5, 6)
    def execute(self, code, max_steps=1_000_000):
        for addr, (op, args) in enumerate(code):
            if op == 'const':
                self.mem[addr] = args[0] if args else 0
        pc = 0
        for _ in range(max_steps):
            if pc >= len(code):
                return
            op, args = code[pc]
            pc += 1
            arg = args[0] if args else None
            if op == 'push':
                self.push(arg)
            elif op == 'pop':
                self.pop()
            elif op == 'dup':
                v = self.pop()
                self.push(v)
                self.push(v)
            elif op == 'ld':
                self.push(self.mem[arg])
            elif op == 'st':
                self.mem[arg] = self.pop()
            elif op == 'get':
                self.push(self.read())
            elif op in ('put', 'add', 'sub', 'mul', 'div', 'neg'):
                getattr(self, op)()
            elif op == 'jz':
                if self.pop() == 0:
                    pc = arg
            elif op == 'jpos':
                if self.pop() > 0:
                    pc = arg
            elif op == 'j':
                pc = arg
            elif op == 'halt':
                return
            elif op == 'const':
                pass
            else:
                raise AsmError("неизвестная команда %s" % op)
        raise AsmError("превышен лимит шагов")


def assemble(text):
    """Две фазы ассемблера из asm.py: метки -> адреса."""
    code, symtab = first_pass(text, OPS)
    return second_pass(code, symtab)


# задание 5: дискриминант
def discriminant_program(a, b, c):
    """D = b*b - 4*a*c на стековой машине."""
    return [('push', (b,)), ('push', (b,)), ('mul', ()),
            ('push', (4,)), ('push', (a,)), ('mul', ()), ('push', (c,)), ('mul', ()),
            ('sub', ()), ('put', ())]


# задание 6: сумма вводимых чисел
SUM_PROGRAM = """
# сумма вводимых чисел (ввод заканчивается нулём) на стековой машине
        push  0
        st    sum
loop    get
        dup
        jz    exit      # копия числа снята со стека; ноль остался
        ld    sum
        add
        st    sum
        j     loop
exit    pop             # убрать оставшийся ноль
        ld    sum
        put
        halt
sum     const 0
"""


# задание 9: файл кода
MAGIC = b'SVM1'


def save_code(path, code):
    """Формат: 'SVM1', число команд (uint32 LE), затем каждая команда: 1 байт кода операции
    и, для команд с операндом, 4 байта знакового целого (little-endian)."""
    with open(path, 'wb') as f:
        f.write(MAGIC + struct.pack('<I', len(code)))
        for op, args in code:
            f.write(bytes([OPS.index(op)]))
            if op in WITH_ARG:
                f.write(struct.pack('<i', args[0] if args else 0))


def load_code(path):
    with open(path, 'rb') as f:
        data = f.read()
    if data[:4] != MAGIC:
        raise AsmError("неверный формат файла (нет сигнатуры SVM1)")
    (count,) = struct.unpack_from('<I', data, 4)
    pos, code = 8, []
    for _ in range(count):
        if pos >= len(data) or data[pos] >= len(OPS):
            raise AsmError("повреждённый файл кода")
        op = OPS[data[pos]]
        pos += 1
        if op in WITH_ARG:
            (arg,) = struct.unpack_from('<i', data, pos)
            pos += 4
            code.append((op, (arg,)))
        else:
            code.append((op, ()))
    return code


def hexdump(path):
    data = open(path, 'rb').read()
    for i in range(0, len(data), 16):
        chunk = data[i:i + 16]
        print('%04x  %s' % (i, ' '.join('%02x' % b for b in chunk)))


def demo():
    print("=== Задание 5: дискриминант")
    for a, b, c in [(1, -3, 2), (1, 2, 1), (2, 1, 5)]:
        m = StackMachine()
        print("a=%d b=%d c=%d -> D =" % (a, b, c), end=' ')
        m.execute(discriminant_program(a, b, c))
    print("\n=== Задание 6: сумма чисел на стековой машине")
    code = assemble(SUM_PROGRAM)
    for i, line in enumerate(format_code(code)):
        print("  %2d  %s" % (i, line))
    inputs = iter([10, 20, 12, 0])

    def read():
        v = next(inputs)
        print("<- %d" % v)
        return v
    StackMachine(read, lambda v: print("-> %d" % v)).execute(code)
    print("\n=== Задание 9: сохранение и загрузка кода")
    save_code('sum.svm', code)
    hexdump('sum.svm')
    loaded = load_code('sum.svm')
    norm = [(op, args if op not in WITH_ARG else (args[0] if args else 0,)) for op, args in code]
    print("загруженный код совпадает с исходным:", loaded == norm)
    inputs = iter([5, 7, 0])
    StackMachine(lambda: next(inputs), lambda v: print("результат выполнения загруженного кода: %d" % v)).execute(loaded)


if __name__ == '__main__':
    demo()
