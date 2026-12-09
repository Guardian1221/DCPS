"""УВМ, задача 3: аккумуляторная архитектура, команды переменной длины (3-5 байт)."""
from uvmcore import Isa, Machine

SPEC = {
    'ldc': {'opcode': 143, 'size': 5, 'fields': [('B', 8, 38, True)]},
    'rd':  {'opcode': 227, 'size': 3, 'fields': [('B', 8, 18, False)]},
    'wr':  {'opcode': 251, 'size': 5, 'fields': [('B', 8, 38, False)]},
    'sgn': {'opcode': 48, 'size': 5, 'fields': [('B', 8, 38, False)]},
}
ISA = Isa(8, SPEC)                         # поле A занимает целый байт


class Machine3(Machine):
    def __init__(self):
        super().__init__(ISA)
        self.acc = 0                       # регистр-аккумулятор

    def step(self, name, f):
        mem = self.mem
        if name == 'ldc':                  # аккумулятор = константа B
            self.acc = f['B']
        elif name == 'rd':                 # аккумулятор = память[аккумулятор + B]
            self.acc = mem[self.addr(self.acc + f['B'])]
        elif name == 'wr':                 # память[B] = аккумулятор
            mem[self.addr(f['B'])] = self.acc
        elif name == 'sgn':                # аккумулятор = sgn(память[B])
            v = mem[self.addr(f['B'])]
            self.acc = (v > 0) - (v < 0)
