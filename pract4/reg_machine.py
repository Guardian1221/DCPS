#!/usr/bin/env python3
"""Регистровая виртуальная машина (трёхадресные арифметические команды). Задания 7, 8."""
import sys
from asm import AsmError, first_pass, second_pass, format_code

OPS = ['const', 'move', 'add', 'sub', 'mul', 'div', 'ld', 'st', 'get', 'put',
       'jz', 'jpos', 'j', 'halt']
NREG = 8
REG = r'r[0-7]'


class RegisterMachine:
    def __init__(self, read=None, write=print, mem_size=256):
        self.r, self.mem = [0] * NREG, [0] * mem_size
        self.read = read or (lambda: int(input("<- ")))
        self.write = write

    def value(self, x):
        """Операнд: регистр ('r3') или число."""
        return self.r[int(x[1:])] if isinstance(x, str) else x

    # --- элементарные операции (задание 7)
    def move(self, rd, src):
        self.r[int(rd[1:])] = self.value(src)

    def arith(self, fn, rd, ra, rb):
        self.r[int(rd[1:])] = fn(self.value(ra), self.value(rb))

    def put(self, rs):
        self.write(self.value(rs))

    def execute(self, code, max_steps=1_000_000):
        for addr, (op, args) in enumerate(code):
            if op == 'const':
                self.mem[addr] = args[0] if args else 0
        pc = 0
        ops = {'add': lambda a, b: a + b, 'sub': lambda a, b: a - b, 'mul': lambda a, b: a * b}
        for _ in range(max_steps):
            if pc >= len(code):
                return
            op, a = code[pc]
            pc += 1
            if op == 'move':
                self.move(*a)
            elif op in ops:
                self.arith(ops[op], *a)
            elif op == 'div':
                if self.value(a[2]) == 0:
                    raise AsmError("деление на ноль")
                self.arith(lambda x, y: int(x / y), *a)
            elif op == 'ld':
                self.r[int(a[0][1:])] = self.mem[a[1]]
            elif op == 'st':
                self.mem[a[1]] = self.value(a[0])
            elif op == 'get':
                self.r[int(a[0][1:])] = self.read()
            elif op == 'put':
                self.put(*a)
            elif op == 'jz':
                if self.value(a[0]) == 0:
                    pc = a[1]
            elif op == 'jpos':
                if self.value(a[0]) > 0:
                    pc = a[1]
            elif op == 'j':
                pc = a[0]
            elif op == 'halt':
                return
            elif op == 'const':
                pass
            else:
                raise AsmError("неизвестная команда %s" % op)
        raise AsmError("превышен лимит шагов")


def assemble(text):
    code, symtab = first_pass(text, OPS)
    return second_pass(code, symtab, names=REG)


def discriminant_program(a, b, c):
    """D = b*b - 4*a*c; результат в r3 и на экран."""
    return [('move', ('r0', a)), ('move', ('r1', b)), ('move', ('r2', c)),
            ('mul', ('r3', 'r1', 'r1')),
            ('move', ('r4', 4)), ('mul', ('r4', 'r4', 'r0')), ('mul', ('r4', 'r4', 'r2')),
            ('sub', ('r3', 'r3', 'r4')),
            ('put', ('r3',)), ('halt', ())]


SUM_PROGRAM = """
# сумма вводимых чисел (ввод заканчивается нулём) на регистровой машине
        move  r0, 0          # r0 - сумма
loop    get   r1
        jz    r1, done
        add   r0, r0, r1
        j     loop
done    put   r0
        halt
"""


def demo():
    print("=== Задание 7: дискриминант")
    for a, b, c in [(1, -3, 2), (1, 2, 1), (2, 1, 5)]:
        print("a=%d b=%d c=%d -> D =" % (a, b, c), end=' ')
        RegisterMachine().execute(discriminant_program(a, b, c))
    print("\n=== Задание 8: сумма чисел на регистровой машине")
    code = assemble(SUM_PROGRAM)
    for i, line in enumerate(format_code(code)):
        print("  %2d  %s" % (i, line))
    inputs = iter([10, 20, 12, 0])

    def read():
        v = next(inputs)
        print("<- %d" % v)
        return v
    RegisterMachine(read, lambda v: print("-> %d" % v)).execute(code)


if __name__ == '__main__':
    demo()
