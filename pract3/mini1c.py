#!/usr/bin/env python3
"""Mini-1C: интерпретатор подмножества языка 1С (практическая работа 3, задания 9-14).

Запуск: python3 mini1c.py program.1c
Возможности: переменные, арифметика, строки, даты, Если/ИначеЕсли/Иначе, Пока, Для,
Для Каждого, Процедуры и Функции (рекурсия), массивы. Ключевые слова и идентификаторы
не зависят от регистра (задание 9); поддерживаются русские и английские ключевые слова.
"""
import datetime
import re
import sys


class MiniError(Exception):
    pass


# лексер (задание 9)
# Каждое слово из ключевых слов: все регистры и русские/английские синонимы -> единый код
KEYWORDS = {}
for _canon, _names in {
    'if': 'если if', 'then': 'тогда then', 'elsif': 'иначеесли elsif', 'else': 'иначе else',
    'endif': 'конецесли endif', 'while': 'пока while', 'for': 'для for', 'each': 'каждого each',
    'in': 'из in', 'to': 'по to', 'do': 'цикл do', 'enddo': 'конеццикла enddo',
    'function': 'функция function', 'endfunction': 'конецфункции endfunction',
    'procedure': 'процедура procedure', 'endprocedure': 'конецпроцедуры endprocedure',
    'return': 'возврат return', 'break': 'прервать break', 'continue': 'продолжить continue',
    'new': 'новый new', 'and': 'и and', 'or': 'или or', 'not': 'не not',
    'true': 'истина true', 'false': 'ложь false', 'undefined': 'неопределено undefined',
    'var': 'перем var',
}.items():
    for _n in _names.split():
        KEYWORDS[_n] = _canon

TOKEN_RE = re.compile(r'''
    (?P<ws>\s+|//[^\n]*)
  | (?P<date>'\d{8}')
  | (?P<str>"(?:[^"]|"")*")
  | (?P<num>\d+(?:\.\d+)?)
  | (?P<id>[^\W\d]\w*)
  | (?P<op><>|<=|>=|[-+*/%=<>(),.;\[\]])
''', re.X)


def tokenize(src):
    """Возвращает список (вид, значение, строка). Идентификаторы приводятся к нижнему
    регистру (casefold), поэтому ЕСЛИ, Если и еСлИ - одно и то же слово."""
    tokens, pos, line = [], 0, 1
    while pos < len(src):
        m = TOKEN_RE.match(src, pos)
        if not m:
            raise MiniError("строка %d: недопустимый символ %r" % (line, src[pos]))
        kind, text = m.lastgroup, m.group()
        if kind == 'id':
            low = text.casefold()
            if low in KEYWORDS:
                tokens.append(('kw', KEYWORDS[low], line))
            else:
                tokens.append(('id', low, line))
        elif kind == 'num':
            tokens.append(('num', float(text) if '.' in text else int(text), line))
        elif kind == 'str':
            tokens.append(('str', text[1:-1].replace('""', '"'), line))
        elif kind == 'date':
            d = text[1:-1]
            tokens.append(('date', datetime.date(int(d[:4]), int(d[4:6]), int(d[6:])), line))
        elif kind == 'op':
            tokens.append(('op', text, line))
        line += text.count('\n')
        pos = m.end()
    tokens.append(('eof', None, line))
    return tokens


class Parser:
    def __init__(self, tokens):
        self.t, self.i = tokens, 0

    @property
    def cur(self):
        return self.t[self.i]

    def error(self, msg):
        raise MiniError("строка %d: %s" % (self.cur[2], msg))

    def is_(self, kind, value=None):
        k, v, _ = self.cur
        return k == kind and (value is None or v == value)

    def accept(self, kind, value=None):
        if self.is_(kind, value):
            self.i += 1
            return True
        return False

    def expect(self, kind, value=None):
        if not self.is_(kind, value):
            self.error("ожидалось %s, найдено %r" % (value or kind, self.cur[1]))
        tok = self.cur
        self.i += 1
        return tok

    def program(self):
        funcs, body = {}, []
        while not self.is_('eof'):
            if self.is_('kw', 'function') or self.is_('kw', 'procedure'):
                name, params, fbody = self.function()
                funcs[name] = (params, fbody)
            else:
                body.append(self.statement())
        return funcs, body

    def function(self):
        kind = self.expect('kw')[1]
        end = 'endfunction' if kind == 'function' else 'endprocedure'
        name = self.expect('id')[1]
        self.expect('op', '(')
        params = []
        if not self.is_('op', ')'):
            params.append(self.expect('id')[1])
            while self.accept('op', ','):
                params.append(self.expect('id')[1])
        self.expect('op', ')')
        body = self.block({end})
        self.expect('kw', end)
        return name, params, body

    def block(self, stops):
        stmts = []
        while not (self.cur[0] == 'kw' and self.cur[1] in stops):
            if self.is_('eof'):
                self.error("неожиданный конец программы")
            stmts.append(self.statement())
        return stmts

    def statement(self):
        line = self.cur[2]
        if self.accept('op', ';'):
            return ('nop',)
        if self.accept('kw', 'var'):                      # Перем а, б;
            names = [self.expect('id')[1]]
            while self.accept('op', ','):
                names.append(self.expect('id')[1])
            self.expect('op', ';')
            return ('var', names)
        if self.is_('kw', 'if'):                          # задание 11: ветвления
            return self.if_stmt()
        if self.accept('kw', 'while'):                    # задание 13: циклы
            cond = self.expr()
            self.expect('kw', 'do')
            body = self.block({'enddo'})
            self.expect('kw', 'enddo')
            self.accept('op', ';')
            return ('while', cond, body)
        if self.accept('kw', 'for'):
            if self.accept('kw', 'each'):
                var = self.expect('id')[1]
                self.expect('kw', 'in')
                coll = self.expr()
                self.expect('kw', 'do')
                body = self.block({'enddo'})
                self.expect('kw', 'enddo')
                self.accept('op', ';')
                return ('foreach', var, coll, body)
            var = self.expect('id')[1]
            self.expect('op', '=')
            start = self.expr()
            self.expect('kw', 'to')
            end = self.expr()
            self.expect('kw', 'do')
            body = self.block({'enddo'})
            self.expect('kw', 'enddo')
            self.accept('op', ';')
            return ('for', var, start, end, body)
        if self.accept('kw', 'return'):                   # задание 12: функции
            value = None if self.is_('op', ';') else self.expr()
            self.expect('op', ';')
            return ('return', value)
        if self.accept('kw', 'break'):
            self.expect('op', ';')
            return ('break',)
        if self.accept('kw', 'continue'):
            self.expect('op', ';')
            return ('continue',)
        target = self.postfix()
        if self.accept('op', '='):
            if target[0] not in ('var', 'index'):
                self.error("слева от = должна быть переменная или элемент массива")
            value = self.expr()
            self.expect('op', ';')
            return ('assign', target, value, line)
        if target[0] not in ('call', 'method'):
            self.error("ожидался оператор")
        self.expect('op', ';')
        return ('expr', target)

    def if_stmt(self):
        self.expect('kw', 'if')
        branches = []
        cond = self.expr()
        self.expect('kw', 'then')
        branches.append((cond, self.block({'elsif', 'else', 'endif'})))
        otherwise = []
        while True:
            if self.accept('kw', 'elsif'):
                cond = self.expr()
                self.expect('kw', 'then')
                branches.append((cond, self.block({'elsif', 'else', 'endif'})))
            elif self.accept('kw', 'else'):
                otherwise = self.block({'endif'})
            else:
                break
        self.expect('kw', 'endif')
        self.accept('op', ';')
        return ('if', branches, otherwise)

    def expr(self):
        left = self.and_expr()
        while self.accept('kw', 'or'):
            left = ('or', left, self.and_expr())
        return left

    def and_expr(self):
        left = self.not_expr()
        while self.accept('kw', 'and'):
            left = ('and', left, self.not_expr())
        return left

    def not_expr(self):
        if self.accept('kw', 'not'):
            return ('not', self.not_expr())
        return self.compare()

    def compare(self):
        left = self.add()
        if self.cur[0] == 'op' and self.cur[1] in ('=', '<>', '<', '>', '<=', '>='):
            op = self.cur[1]
            self.i += 1
            return ('bin', op, left, self.add(), self.cur[2])
        return left

    def add(self):
        left = self.mul()
        while self.cur[0] == 'op' and self.cur[1] in '+-' and len(self.cur[1]) == 1:
            op = self.cur[1]
            self.i += 1
            left = ('bin', op, left, self.mul(), self.cur[2])
        return left

    def mul(self):
        left = self.unary()
        while self.cur[0] == 'op' and self.cur[1] in ('*', '/', '%'):
            op = self.cur[1]
            self.i += 1
            left = ('bin', op, left, self.unary(), self.cur[2])
        return left

    def unary(self):
        if self.accept('op', '-'):
            return ('neg', self.unary())
        return self.postfix()

    def postfix(self):
        node = self.primary()
        while True:
            if self.accept('op', '['):
                idx = self.expr()
                self.expect('op', ']')
                node = ('index', node, idx, self.cur[2])
            elif self.accept('op', '.'):
                name = self.expect('id')[1]
                args = self.args() if self.is_('op', '(') else []
                node = ('method', node, name, args, self.cur[2])
            else:
                return node

    def args(self):
        self.expect('op', '(')
        args = []
        if not self.is_('op', ')'):
            args.append(self.expr())
            while self.accept('op', ','):
                args.append(self.expr())
        self.expect('op', ')')
        return args

    def primary(self):
        kind, val, line = self.cur
        if kind in ('num', 'str', 'date'):
            self.i += 1
            return ('lit', val)
        if kind == 'kw' and val in ('true', 'false', 'undefined'):
            self.i += 1
            return ('lit', {'true': True, 'false': False, 'undefined': None}[val])
        if self.accept('kw', 'new'):
            cls = self.expect('id')[1]
            args = self.args() if self.is_('op', '(') else []
            return ('new', cls, args, line)
        if self.accept('op', '('):
            e = self.expr()
            self.expect('op', ')')
            return e
        if kind == 'id':
            self.i += 1
            if self.is_('op', '('):
                return ('call', val, self.args(), line)
            return ('var', val)
        self.error("неожиданный элемент %r" % (val,))


class Return(Exception):
    def __init__(self, value):
        self.value = value


class Break(Exception):
    pass


class Continue(Exception):
    pass


def fmt(v):
    """Строковое представление значения (как Строка() в 1С)."""
    if v is None:
        return ''
    if v is True:
        return 'Да'
    if v is False:
        return 'Нет'
    if isinstance(v, float) and v == int(v):
        return str(int(v))
    if isinstance(v, datetime.date):
        return v.strftime('%d.%m.%Y')
    if isinstance(v, list):
        return 'Массив(%d)' % len(v)
    return str(v)


def _need_date(d, fn):
    if not isinstance(d, datetime.date):
        raise MiniError("%s: ожидалась дата" % fn)
    return d


def make_builtins(out, today):
    b = {
        'сообщить': lambda *a: out(' '.join(fmt(x) for x in a)),
        'строка': lambda v: fmt(v),
        'число': lambda v: (float(v) if '.' in str(v) else int(v)),
        'текущаядата': lambda: today(),                         # задание 10
        'деньнедели': lambda d: _need_date(d, 'ДеньНедели').isoweekday(),   # 1=Пн ... 7=Вс
        'дата': lambda y, m, d: datetime.date(y, m, d),
        'год': lambda d: _need_date(d, 'Год').year,
        'месяц': lambda d: _need_date(d, 'Месяц').month,
        'день': lambda d: _need_date(d, 'День').day,
        'макс': max, 'мин': min, 'цел': int, 'abs': abs,
        'стрдлина': len, 'врег': lambda s: s.upper(), 'нрег': lambda s: s.lower(),
    }
    english = {'message': 'сообщить', 'string': 'строка', 'number': 'число',
               'currentdate': 'текущаядата', 'weekday': 'деньнедели', 'date': 'дата',
               'year': 'год', 'month': 'месяц', 'day': 'день', 'max': 'макс', 'min': 'мин',
               'int': 'цел', 'strlen': 'стрдлина', 'upper': 'врег', 'lower': 'нрег'}
    for en, ru in english.items():
        b[en] = b[ru]
    return b


class Interpreter:
    def __init__(self, out=print, today=datetime.date.today):
        self.out, self.funcs, self.globals = out, {}, {}
        self.builtins = make_builtins(out, today)
        self.depth = 0

    def run(self, source):
        funcs, body = Parser(tokenize(source)).program()
        self.funcs.update(funcs)
        self.exec_block(body, self.globals)

    # --- операторы
    def exec_block(self, stmts, env):
        for s in stmts:
            self.exec(s, env)

    def exec(self, s, env):
        kind = s[0]
        if kind == 'assign':
            self.assign(s[1], self.eval(s[2], env), env)
        elif kind == 'expr':
            self.eval(s[1], env)
        elif kind == 'var':
            for n in s[1]:
                env.setdefault(n, None)
        elif kind == 'if':
            for cond, body in s[1]:
                if self.eval(cond, env):
                    self.exec_block(body, env)
                    return
            self.exec_block(s[2], env)
        elif kind == 'while':
            while self.eval(s[1], env):
                try:
                    self.exec_block(s[2], env)
                except Break:
                    break
                except Continue:
                    continue
        elif kind == 'for':
            lo, hi = self.eval(s[2], env), self.eval(s[3], env)
            i = lo
            while i <= hi:
                env[s[1]] = i
                try:
                    self.exec_block(s[4], env)
                except Break:
                    break
                except Continue:
                    pass
                i = env[s[1]] + 1
        elif kind == 'foreach':
            coll = self.eval(s[2], env)
            if not isinstance(coll, list):
                raise MiniError("Для Каждого: ожидался массив")
            for item in list(coll):
                env[s[1]] = item
                try:
                    self.exec_block(s[3], env)
                except Break:
                    break
                except Continue:
                    continue
        elif kind == 'return':
            raise Return(None if s[1] is None else self.eval(s[1], env))
        elif kind == 'break':
            raise Break()
        elif kind == 'continue':
            raise Continue()

    def assign(self, target, value, env):
        if target[0] == 'var':
            env[target[1]] = value
        else:
            arr, idx = self.eval(target[1], env), self.eval(target[2], env)
            self.check_index(arr, idx, target[3])
            arr[idx] = value

    @staticmethod
    def check_index(arr, idx, line):
        if not isinstance(arr, list):
            raise MiniError("строка %d: индексирование не массива" % line)
        if not isinstance(idx, int) or not 0 <= idx < len(arr):
            raise MiniError("строка %d: индекс вне границ массива: %s" % (line, fmt(idx)))

    def eval(self, e, env):
        k = e[0]
        if k == 'lit':
            return e[1]
        if k == 'var':
            if e[1] not in env:
                raise MiniError("переменная не определена: %s" % e[1])
            return env[e[1]]
        if k == 'bin':
            return self.binop(e[1], self.eval(e[2], env), self.eval(e[3], env), e[4])
        if k == 'and':
            return bool(self.eval(e[1], env)) and bool(self.eval(e[2], env))
        if k == 'or':
            return bool(self.eval(e[1], env)) or bool(self.eval(e[2], env))
        if k == 'not':
            return not self.eval(e[1], env)
        if k == 'neg':
            return -self.eval(e[1], env)
        if k == 'index':                                    # задание 14: массивы
            arr, idx = self.eval(e[1], env), self.eval(e[2], env)
            self.check_index(arr, idx, e[3])
            return arr[idx]
        if k == 'new':
            if e[1] not in ('массив', 'array'):
                raise MiniError("строка %d: неизвестный тип: %s" % (e[3], e[1]))
            args = [self.eval(a, env) for a in e[2]]
            return [None] * (args[0] if args else 0)
        if k == 'method':
            return self.method(e, env)
        if k == 'call':
            return self.call(e, env)
        raise MiniError("внутренняя ошибка: %r" % (k,))

    def binop(self, op, a, b, line):
        try:
            if op == '+':
                if isinstance(a, str) or isinstance(b, str):
                    return fmt(a) + fmt(b)
                return a + b
            if op == '-':
                if isinstance(a, datetime.date) and isinstance(b, datetime.date):
                    return (a - b).days
                return a - b
            if op == '*':
                return a * b
            if op == '/':
                if b == 0:
                    raise MiniError("строка %d: деление на ноль" % line)
                q = a / b
                return int(q) if q == int(q) else q
            if op == '%':
                return a % b
            return {'=': a == b, '<>': a != b, '<': a < b, '>': a > b,
                    '<=': a <= b, '>=': a >= b}[op]
        except TypeError:
            raise MiniError("строка %d: недопустимые операнды для %s" % (line, op))

    def method(self, e, env):
        obj, name = self.eval(e[1], env), e[2]
        args = [self.eval(a, env) for a in e[3]]
        if isinstance(obj, list):
            if name in ('добавить', 'add'):
                obj.append(args[0])
                return None
            if name in ('количество', 'count'):
                return len(obj)
            if name in ('получить', 'get'):
                self.check_index(obj, args[0], e[4])
                return obj[args[0]]
            if name in ('установить', 'set'):
                self.check_index(obj, args[0], e[4])
                obj[args[0]] = args[1]
                return None
            if name in ('вставить', 'insert'):
                obj.insert(args[0], args[1])
                return None
            if name in ('удалить', 'delete'):
                self.check_index(obj, args[0], e[4])
                del obj[args[0]]
                return None
        raise MiniError("строка %d: неизвестный метод: %s" % (e[4], name))

    def call(self, e, env):
        name, line = e[1], e[3]
        args = [self.eval(a, env) for a in e[2]]
        if name in self.funcs:                              # задание 12: функции пользователя
            params, body = self.funcs[name]
            if len(params) != len(args):
                raise MiniError("строка %d: %s ожидает аргументов: %d" % (line, name, len(params)))
            self.depth += 1
            if self.depth > 400:
                raise MiniError("строка %d: слишком глубокая рекурсия" % line)
            local = dict(zip(params, args))
            try:
                self.exec_block(body, local)
                return None
            except Return as r:
                return r.value
            finally:
                self.depth -= 1
        if name in self.builtins:
            try:
                return self.builtins[name](*args)
            except MiniError:
                raise
            except (TypeError, ValueError) as ex:
                raise MiniError("строка %d: ошибка вызова %s: %s" % (line, name, ex))
        raise MiniError("строка %d: неизвестная функция: %s" % (line, name))


def main(argv):
    if len(argv) < 2:
        print("usage: mini1c.py program.1c")
        return 2
    sys.setrecursionlimit(10000)
    with open(argv[1], encoding='utf-8') as f:
        src = f.read()
    try:
        Interpreter().run(src)
    except MiniError as e:
        print("Ошибка:", e, file=sys.stderr)
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
