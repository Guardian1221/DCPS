"""УВМ, задача 2: стековая архитектура, команды переменной длины (1-5 байт)."""
from uvmcore import Isa, Machine, UvmError

SPEC = {
    'ldc': {'opcode': 24, 'size': 2, 'fields': [('B', 6, 13, False)]},
    'rd':  {'opcode': 46, 'size': 5, 'fields': [('B', 6, 36, False)]},
    'wr':  {'opcode': 38, 'size': 1, 'fields': []},
    'pow': {'opcode': 61, 'size': 4, 'fields': [('B', 6, 16, False), ('C', 17, 27, False)]},
}
ISA = Isa(6, SPEC)


class Machine2(Machine):
    """Каждое упоминание «элемент, снятый с вершины стека» в описании команды - отдельное
    снятие, в порядке упоминания."""

    def __init__(self):
        super().__init__(ISA)
        self.stack = []

    def pop(self):
        if not self.stack:
            raise UvmError("стек пуст")
        return self.stack.pop()

    def step(self, name, f):
        mem = self.mem
        if name == 'ldc':                     # на стек кладётся константа B
            self.stack.append(f['B'])
        elif name == 'rd':                    # на стек кладётся память[B]
            self.stack.append(mem[self.addr(f['B'])])
        elif name == 'wr':                    # значение = pop, адрес = pop: память[адрес] = значение
            value = self.pop()
            mem[self.addr(self.pop())] = value
        elif name == 'pow':                   # база = pop, адрес = pop
            base = self.pop()                 # память[адрес + B] = база ** память[адрес + C]
            a = self.pop()
            e = mem[self.addr(a + f['C'])]
            if e < 0:
                raise UvmError("pow: отрицательный показатель степени %d" % e)
            mem[self.addr(a + f['B'])] = base ** e
