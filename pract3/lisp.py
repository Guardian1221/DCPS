#!/usr/bin/env python3
"""Интерпретатор Lisp (практическая работа 3, задания 1-8).

Запуск:  python3 lisp.py                  - REPL
         python3 lisp.py prog.lisp        - выполнить файл
         python3 lisp.py prog.lisp --png out.png   - графика сохраняется в PNG
Графика по умолчанию использует tkinter.
"""
import math
import sys


class Symbol(str):
    """Символ Lisp (строки Lisp - обычные str)."""


class Array(list):
    """Массив Lisp (отличается от списка-цепочки, которая хранится как list)."""


class Lambda:
    def __init__(self, params, body, env):
        self.params, self.body, self.env = params, body, env


class LispError(Exception):
    pass


_symbols = {}


def sym(name):
    if name not in _symbols:
        _symbols[name] = Symbol(name)
    return _symbols[name]


def tokenize(text):
    """Лексер: скобки, кавычка ', строки "...", комментарии ; ... до конца строки."""
    tokens, i, n = [], 0, len(text)
    while i < n:
        c = text[i]
        if c.isspace():
            i += 1
        elif c == ';':
            while i < n and text[i] != '\n':
                i += 1
        elif c in "()'":
            tokens.append(c)
            i += 1
        elif c == '"':
            j, buf = i + 1, []
            while j < n and text[j] != '"':
                if text[j] == '\\' and j + 1 < n:
                    j += 1
                    buf.append({'n': '\n', 't': '\t'}.get(text[j], text[j]))
                else:
                    buf.append(text[j])
                j += 1
            if j >= n:
                raise LispError("незакрытая строка")
            tokens.append(('str', ''.join(buf)))
            i = j + 1
        else:
            j = i
            while j < n and not text[j].isspace() and text[j] not in "()';\"":
                j += 1
            tokens.append(text[i:j])
            i = j
    return tokens


def atom(tok):
    if isinstance(tok, tuple):
        return tok[1]
    if tok == '#t':
        return True
    if tok == '#f':
        return False
    for conv in (int, float):
        try:
            return conv(tok)
        except ValueError:
            pass
    return sym(tok)


def read_from(tokens):
    if not tokens:
        raise LispError("неожиданный конец ввода")
    tok = tokens.pop(0)
    if tok == '(':
        lst = []
        while True:
            if not tokens:
                raise LispError("не хватает )")
            if tokens[0] == ')':
                tokens.pop(0)
                return lst
            lst.append(read_from(tokens))
    if tok == ')':
        raise LispError("лишняя )")
    if tok == "'":
        return [sym('quote'), read_from(tokens)]
    return atom(tok)


def parse_all(text):
    tokens = tokenize(text)
    forms = []
    while tokens:
        forms.append(read_from(tokens))
    return forms


def balance(text):
    """Разность открытых и закрытых скобок (для многострочного ввода в REPL)."""
    try:
        return sum(1 if t == '(' else -1 if t == ')' else 0 for t in tokenize(text))
    except LispError:
        return 1                             # незакрытая строка - ждём продолжения


# ---------------------------------------------------------------- вывод
def to_str(x, quote=True):
    if x is True:
        return '#t'
    if x is False:
        return '#f'
    if isinstance(x, Symbol):
        return str(x)
    if isinstance(x, str):
        return '"%s"' % x.replace('\\', '\\\\').replace('"', '\\"') if quote else x
    if isinstance(x, Array):
        return '#(' + ' '.join(to_str(e, quote) for e in x) + ')'
    if isinstance(x, list):
        return '(' + ' '.join(to_str(e, quote) for e in x) + ')'
    if isinstance(x, Lambda):
        return '#<lambda>'
    if callable(x):
        return '#<builtin>'
    if isinstance(x, float) and x == int(x) and abs(x) < 1e15:
        return str(x)
    return str(x)


def truthy(v):
    """Ложь: #f и пустой список nil (). Остальное - истина."""
    return v is not False and not (type(v) is list and len(v) == 0)


class Env(dict):
    def __init__(self, params=(), args=(), outer=None):
        super().__init__()
        self.update(zip(params, args))
        self.outer = outer

    def find(self, name):
        env = self
        while env is not None:
            if name in env:
                return env
            env = env.outer
        raise LispError("неизвестное имя: %s" % name)


def evaluate(x, env):
    while True:
        if isinstance(x, Symbol):
            return env.find(x)[x]
        if not isinstance(x, list):
            return x
        if not x:
            return x
        op = x[0]
        if op == 'quote':
            return x[1]
        if op == 'if':
            if truthy(evaluate(x[1], env)):
                x = x[2]
            elif len(x) > 3:
                x = x[3]
            else:
                return []
        elif op == 'cond':
            for clause in x[1:]:
                if clause[0] == 'else' or truthy(evaluate(clause[0], env)):
                    for e in clause[1:-1]:
                        evaluate(e, env)
                    x = clause[-1] if len(clause) > 1 else True
                    break
            else:
                return []
        elif op == 'define':
            if isinstance(x[1], list):
                env[x[1][0]] = Lambda(x[1][1:], x[2:], env)
            else:
                env[x[1]] = evaluate(x[2], env)
            return None
        elif op == 'set!':
            env.find(x[1])[x[1]] = evaluate(x[2], env)
            return None
        elif op == 'lambda':
            return Lambda(x[1], x[2:], env)
        elif op == 'begin':
            for e in x[1:-1]:
                evaluate(e, env)
            x = x[-1]
        elif op == 'let':
            new = Env(outer=env)
            for name, val in x[1]:
                new[name] = evaluate(val, env)
            for e in x[2:-1]:
                evaluate(e, new)
            x, env = x[-1], new
        elif op == 'and':
            v = True
            for e in x[1:]:
                v = evaluate(e, env)
                if not truthy(v):
                    return False
            return v
        elif op == 'or':
            for e in x[1:]:
                v = evaluate(e, env)
                if truthy(v):
                    return v
            return False
        elif op == 'for':
            var, start, end = x[1]
            lo, hi = evaluate(start, env), evaluate(end, env)
            loop_env = Env(outer=env)
            for i in range(lo, hi):
                loop_env[var] = i
                for e in x[2:]:
                    evaluate(e, loop_env)
            return []
        elif op == 'while':
            while truthy(evaluate(x[1], env)):
                for e in x[2:]:
                    evaluate(e, env)
            return []
        else:
            proc = evaluate(op, env)
            args = [evaluate(a, env) for a in x[1:]]
            if isinstance(proc, Lambda):
                params = proc.params
                if isinstance(params, Symbol):
                    new = Env([params], [args], proc.env)
                else:
                    if len(params) != len(args):
                        raise LispError("ожидалось аргументов: %d, получено: %d"
                                        % (len(params), len(args)))
                    new = Env(params, args, proc.env)
                for e in proc.body[:-1]:
                    evaluate(e, new)
                x, env = proc.body[-1], new
            elif callable(proc):
                return proc(*args)
            else:
                raise LispError("не функция: %s" % to_str(proc))


class Graphics:
    """Рисование на tkinter; при указании --png - в файл PNG через Pillow."""

    def __init__(self, png=None, timeout=None):
        self.png, self.timeout = png, timeout
        self.w = self.h = 0
        self.canvas = self.root = self.img = self.draw = None

    def init(self, w, h):
        self.w, self.h = int(w), int(h)
        if self.png:
            from PIL import Image, ImageDraw
            self.img = Image.new('RGB', (self.w, self.h), 'black')
            self.draw = ImageDraw.Draw(self.img)
        else:
            import tkinter
            self.root = tkinter.Tk()
            self.root.title('Lisp graphics')
            self.canvas = tkinter.Canvas(self.root, width=self.w, height=self.h,
                                         bg='black', highlightthickness=0)
            self.canvas.pack()

    def clear(self, color):
        self.rect(0, 0, self.w, self.h, color)

    def rect(self, x, y, w, h, color):
        if self.png:
            self.draw.rectangle([x, y, x + w - 1, y + h - 1], fill=color)
        else:
            self.canvas.create_rectangle(x, y, x + w, y + h, fill=color, outline=color)

    def point(self, x, y, color):
        self.rect(x, y, 1, 1, color)

    def circle(self, x, y, r, color):
        if self.png:
            self.draw.ellipse([x - r, y - r, x + r, y + r], fill=color)
        else:
            self.canvas.create_oval(x - r, y - r, x + r, y + r, fill=color, outline=color)

    def show(self):
        if self.png:
            self.img.save(self.png)
        else:
            if self.timeout:
                self.root.after(int(self.timeout), self.root.destroy)
            self.root.mainloop()


def _num(x):
    if isinstance(x, bool) or not isinstance(x, (int, float)):
        raise LispError("ожидалось число: %s" % to_str(x))
    return x


def _arith(fn, unit):
    def op(*args):
        args = [_num(a) for a in args]
        if not args:
            return unit
        acc = args[0]
        if len(args) == 1 and fn is not None and unit == 0:
            return -acc if fn is _sub else acc
        for a in args[1:]:
            acc = fn(acc, a)
        return acc
    return op


_sub = lambda a, b: a - b


def _div(a, b):
    if b == 0:
        raise LispError("деление на ноль")
    q = a / b
    return int(q) if isinstance(a, int) and isinstance(b, int) and a % b == 0 else q


def _chain(cmp):
    return lambda *a: all(cmp(_num(a[i]), _num(a[i + 1])) for i in range(len(a) - 1))


def _out(s):
    sys.stdout.write(s)
    sys.stdout.flush()


def _aref(a, i):
    if not isinstance(a, Array):
        raise LispError("ожидался массив")
    if not 0 <= i < len(a):
        raise LispError("индекс вне границ: %s" % i)
    return a[i]


def _aset(a, i, v):
    _aref(a, i)
    a[i] = v


def _same(a, b):
    return a == b and (isinstance(a, Symbol) == isinstance(b, Symbol)) and type(a) is type(b)


def make_global(gfx):
    g = Env()
    g.update({
        '+': _arith(lambda a, b: a + b, 0), '-': _arith(_sub, 0),
        '*': _arith(lambda a, b: a * b, 1), '/': _arith(_div, 1),
        'mod': lambda a, b: _num(a) % _num(b), 'quotient': lambda a, b: int(_num(a) // _num(b)),
        '=': _chain(lambda a, b: a == b), '<': _chain(lambda a, b: a < b),
        '>': _chain(lambda a, b: a > b), '<=': _chain(lambda a, b: a <= b),
        '>=': _chain(lambda a, b: a >= b),
        'not': lambda v: not truthy(v),
        'eq?': _same, 'equal?': lambda a, b: a == b,
        'null?': lambda v: type(v) is list and not v,
        'car': lambda l: l[0], 'cdr': lambda l: l[1:],
        'cons': lambda a, l: [a] + list(l), 'list': lambda *a: list(a),
        'length': len, 'append': lambda *ls: [e for l in ls for e in l],
        'abs': abs, 'min': min, 'max': max, 'sqrt': math.sqrt, 'floor': lambda x: int(math.floor(x)),
        'bitand': lambda a, b: a & b, 'bitor': lambda a, b: a | b, 'bitxor': lambda a, b: a ^ b,
        'shl': lambda a, n: a << n, 'shr': lambda a, n: a >> n,
        # строки (задание 6)
        'string-append': lambda *s: ''.join(s), 'string-length': len,
        'substring': lambda s, a, b: s[a:b], 'string=?': lambda a, b: a == b,
        'number->string': lambda n: to_str(n), 'string?': lambda v: isinstance(v, str) and not isinstance(v, Symbol),
        'symbol->string': lambda s: str(s),
        # массивы (задание 7)
        'array': lambda *a: Array(a), 'make-array': lambda n, fill: Array([fill] * n),
        'array-ref': _aref, 'array-set!': _aset, 'array-length': len,
        'array-push!': lambda a, v: a.append(v),
        # вывод (задание 2)
        'print-num': lambda n: _out(to_str(_num(n))),
        'print-char': lambda n: _out(chr(int(_num(n)))),
        'newline': lambda: _out('\n'),
        'display': lambda v: _out(to_str(v, quote=False)),
        'write': lambda v: _out(to_str(v, quote=True)),
        'exit': lambda *a: sys.exit(0),
        # графика (задание 5)
        'gfx-init': gfx.init, 'gfx-clear': gfx.clear, 'gfx-point': gfx.point,
        'gfx-rect': gfx.rect, 'gfx-circle': gfx.circle, 'gfx-show': gfx.show,
    })
    return g


PRELUDE = """
(define (assoc key alist)
  (cond ((null? alist) #f)
        ((equal? (car (car alist)) key) (car alist))
        (else (assoc key (cdr alist)))))
(define (map f a)                         ; map для массивов
  (define out (array))
  (for (i 0 (array-length a)) (array-push! out (f (array-ref a i))))
  out)
(define (filter pred a)                   ; filter для массивов
  (define out (array))
  (for (i 0 (array-length a))
    (if (pred (array-ref a i)) (array-push! out (array-ref a i))))
  out)
(define (reduce f init a)
  (define acc init)
  (for (i 0 (array-length a)) (set! acc (f acc (array-ref a i))))
  acc)
"""


def run_source(text, env):
    result = None
    for form in parse_all(text):
        result = evaluate(form, env)
    return result


def repl(env):
    """Задание 1. REPL: чтение - вычисление - печать, многострочный ввод, обработка ошибок."""
    tty = sys.stdin.isatty()
    print("Lisp REPL. Выход: (exit) или Ctrl-D")
    buf = ''
    while True:
        prompt = 'lisp> ' if not buf else '...   '
        try:
            line = input(prompt) if tty else (sys.stdout.write(prompt), sys.stdin.readline())[1]
        except EOFError:
            line = ''
        if line == '' and not tty:
            print()
            return
        if not tty:
            print(line.rstrip('\n'))
        buf += line + '\n'
        if balance(buf) > 0:
            continue
        try:
            for form in parse_all(buf):
                value = evaluate(form, env)
                if value is not None:
                    print(to_str(value))
        except LispError as e:
            print("Ошибка:", e)
        except (TypeError, IndexError, ValueError, ZeroDivisionError, RecursionError) as e:
            print("Ошибка:", type(e).__name__, e)
        buf = ''


def main(argv):
    png = timeout = path = None
    it = iter(argv[1:])
    for a in it:
        if a == '--png':
            png = next(it)
        elif a == '--timeout':
            timeout = next(it)
        else:
            path = a
    sys.setrecursionlimit(10000)
    env = make_global(Graphics(png, timeout))
    run_source(PRELUDE, env)
    if path is None:
        try:
            repl(env)
        except (KeyboardInterrupt, SystemExit):
            print()
        return 0
    try:
        with open(path, encoding='utf-8') as f:
            run_source(f.read(), env)
    except (LispError, TypeError, IndexError, ValueError, ZeroDivisionError) as e:
        print("Ошибка:", e, file=sys.stderr)
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
