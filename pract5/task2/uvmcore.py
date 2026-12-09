"""Общее ядро учебной виртуальной машины (УВМ): кодирование и декодирование команд
по таблице полей, интерфейс командной строки ассемблера и интерпретатора, запись дампов."""
import csv
import json
import sys
import xml.etree.ElementTree as ET

MEM_SIZE = 4096


class UvmError(Exception):
    pass


class Isa:
    """spec: имя -> {'opcode': A, 'size': байт, 'fields': [(имя, младший бит, старший бит, signed)]}.
    Поле A (код операции) занимает младшие opcode_bits бит. Команда - целое число, записанное
    в файл в порядке little-endian (младший байт первым); бит 0 - младший бит первого байта."""

    def __init__(self, opcode_bits, spec):
        self.bits, self.spec = opcode_bits, spec
        self.by_opcode = {v['opcode']: k for k, v in spec.items()}

    def encode(self, name, fields):
        s = self.spec[name]
        value = s['opcode']
        for fname, lo, hi, signed in s['fields']:
            width = hi - lo + 1
            if fname not in fields:
                raise UvmError("%s: не задано поле %s" % (name, fname))
            v = fields[fname]
            lim = (-(1 << (width - 1)), (1 << (width - 1)) - 1) if signed else (0, (1 << width) - 1)
            if not lim[0] <= v <= lim[1]:
                raise UvmError("%s: значение поля %s = %d вне диапазона %d..%d"
                               % (name, fname, v, lim[0], lim[1]))
            value |= (v & ((1 << width) - 1)) << lo
        return value.to_bytes(s['size'], 'little')

    def decode(self, cells):
        """cells - ячейки памяти, начиная с адреса команды. Возвращает (имя, поля, размер)."""
        op = cells[0] & ((1 << self.bits) - 1)
        if op not in self.by_opcode:
            raise UvmError("недопустимый код операции %d" % op)
        name = self.by_opcode[op]
        s = self.spec[name]
        chunk = cells[:s['size']]
        if len(chunk) < s['size'] or any(not 0 <= c <= 255 for c in chunk):
            raise UvmError("повреждённая команда %s" % name)
        value = int.from_bytes(bytes(chunk), 'little')
        fields = {'A': op}
        for fname, lo, hi, signed in s['fields']:
            width = hi - lo + 1
            v = (value >> lo) & ((1 << width) - 1)
            if signed and v >= 1 << (width - 1):
                v -= 1 << width
            fields[fname] = v
        return name, fields, s['size']


def fmt_bytes(data):
    return ', '.join('0x%02X' % b for b in data)


# ассемблер (этапы 1-2)
def asm_main(isa, parse, argv):
    """python3 asm.py исходный_файл выходной_файл [--test]"""
    test = '--test' in argv
    args = [a for a in argv[1:] if a != '--test']
    if len(args) != 2:
        print("использование: asm.py исходный_файл выходной_файл [--test]")
        return 2
    try:
        with open(args[0], encoding='utf-8') as f:
            ir = parse(f.read())                      # этап 1: промежуточное представление
        chunks = [isa.encode(name, fields) for name, fields in ir]
    except UvmError as e:
        print("Ошибка:", e, file=sys.stderr)
        return 1
    if test:
        print("Промежуточное представление:")
        for name, fields in ir:
            fl = {'A': isa.spec[name]['opcode'], **dict(sorted(fields.items()))}
            print("  %s: %s" % (name, ' '.join('%s=%d' % kv for kv in fl.items())))
    with open(args[1], 'wb') as f:                    # этап 2: машинный код
        for c in chunks:
            f.write(c)
    print("Размер выходного файла: %d байт" % sum(len(c) for c in chunks))
    if test:
        print("Байты:")
        for c in chunks:
            print("  " + fmt_bytes(c))
    return 0


# интерпретатор (этапы 3-5)
class Machine:
    """Базовый класс: общая память mem для команд и данных; цикл выборка-декодирование-выполнение."""

    def __init__(self, isa):
        self.isa, self.mem = isa, [0] * MEM_SIZE

    def addr(self, a):
        if not 0 <= a < MEM_SIZE:
            raise UvmError("адрес %d вне памяти (0..%d)" % (a, MEM_SIZE - 1))
        return a

    def load(self, code):
        if len(code) > MEM_SIZE:
            raise UvmError("программа не помещается в память")
        self.mem[:len(code)] = list(code)
        self.code_size = len(code)

    def run(self, max_steps=1_000_000):
        pc = 0
        for _ in range(max_steps):
            if pc >= self.code_size:
                return
            name, fields, size = self.isa.decode(self.mem[pc:pc + 8])
            pc += size
            self.step(name, fields)
        raise UvmError("превышен лимит шагов")


def write_dump(path, fmt, cells):
    """cells - список пар (адрес, значение)."""
    if fmt == 'xml':
        root = ET.Element('memory')
        for a, v in cells:
            ET.SubElement(root, 'cell', address=str(a)).text = str(v)
        ET.indent(root)
        ET.ElementTree(root).write(path, encoding='utf-8', xml_declaration=True)
    elif fmt == 'csv':
        with open(path, 'w', newline='', encoding='utf-8') as f:
            w = csv.writer(f)
            w.writerow(['address', 'value'])
            w.writerows(cells)
    elif fmt == 'json':
        with open(path, 'w', encoding='utf-8') as f:
            json.dump({'memory': [{'address': a, 'value': v} for a, v in cells]}, f, indent=2)
    else:
        raise UvmError("неизвестный формат дампа: " + fmt)


def interp_main(make_machine, fmt, argv):
    """python3 interp.py файл.bin дамп первый_адрес последний_адрес (границы включаются)"""
    if len(argv) != 5:
        print("использование: interp.py программа.bin файл_дампа первый_адрес последний_адрес")
        return 2
    try:
        with open(argv[1], 'rb') as f:
            code = f.read()
        first, last = int(argv[3]), int(argv[4])
        if not 0 <= first <= last < MEM_SIZE:
            raise UvmError("недопустимый диапазон адресов")
        m = make_machine()
        m.load(code)
        m.run()
        write_dump(argv[2], fmt, [(a, m.mem[a]) for a in range(first, last + 1)])
    except UvmError as e:
        print("Ошибка:", e, file=sys.stderr)
        return 1
    print("Выполнено. Дамп памяти %d..%d записан в %s" % (first, last, argv[2]))
    return 0
