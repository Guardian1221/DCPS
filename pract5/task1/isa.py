"""УВМ, задача 1: регистровая архитектура, 6-байтные команды."""
from uvmcore import Isa, Machine, UvmError

# (имя поля, младший бит, старший бит, знаковое)
SPEC = {
    'ldc': {'opcode': 26, 'size': 6, 'fields': [('B', 6, 12, False), ('C', 13, 39, True)]},
    'rd':  {'opcode': 46, 'size': 6, 'fields': [('B', 6, 12, False), ('C', 13, 19, False)]},
    'wr':  {'opcode': 49, 'size': 6, 'fields': [('B', 6, 20, False), ('C', 21, 27, False),
                                                ('D', 28, 34, False)]},
    'abs': {'opcode': 59, 'size': 6, 'fields': [('B', 6, 12, False), ('C', 13, 19, False)]},
}
ISA = Isa(6, SPEC)
NREG = 128                                    # адреса регистров - 7-битные поля


class Machine1(Machine):
    def __init__(self):
        super().__init__(ISA)
        self.r = [0] * NREG

    def step(self, name, f):
        r, mem = self.r, self.mem
        if name == 'ldc':                     # регистр[B] = константа C
            r[f['B']] = f['C']
        elif name == 'rd':                    # регистр[B] = память[регистр[C]]
            r[f['B']] = mem[self.addr(r[f['C']])]
        elif name == 'wr':                    # память[регистр[C] + B] = регистр[D]
            mem[self.addr(r[f['C']] + f['B'])] = r[f['D']]
        elif name == 'abs':                   # память[регистр[B]] = abs(регистр[C])
            mem[self.addr(r[f['B']])] = abs(r[f['C']])
