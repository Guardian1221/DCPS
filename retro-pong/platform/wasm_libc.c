/* Минимальная libc для сборки Lua под wasm32 без WASI и без операционной системы.
 * Реализовано только то, что нужно ядру Lua и core/game.c. Целочисленные операции точные;
 * вещественные (форматирование, разбор, pow, fmod) - упрощённые: игровые скрипты их не используют
 * (хост принимает из скрипта только целые). Собирается с -mbulk-memory: memcpy/memset/memmove
 * компилятор превращает в команды memory.copy / memory.fill. */
#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>
#include "wasm_libc/string.h"
#include "wasm_libc/stdlib.h"
#include "wasm_libc/math.h"
#include "wasm_libc/stdio.h"
#include "wasm_libc/locale.h"

int errno;

/* ---------- память ---------- */
void *memcpy(void *d, const void *s, size_t n) { return __builtin_memcpy(d, s, n); }
void *memmove(void *d, const void *s, size_t n) { return __builtin_memmove(d, s, n); }
void *memset(void *d, int c, size_t n) { return __builtin_memset(d, c, n); }

int memcmp(const void *a, const void *b, size_t n)
{
    const unsigned char *p = a, *q = b;
    for (size_t i = 0; i < n; i++)
        if (p[i] != q[i]) return p[i] < q[i] ? -1 : 1;
    return 0;
}

void *memchr(const void *s, int c, size_t n)
{
    const unsigned char *p = s;
    for (size_t i = 0; i < n; i++)
        if (p[i] == (unsigned char)c) return (void *)(p + i);
    return 0;
}

/* ---------- строки ---------- */
size_t strlen(const char *s) { size_t n = 0; while (s[n]) n++; return n; }

int strcmp(const char *a, const char *b)
{
    while (*a && *a == *b) { a++; b++; }
    return (unsigned char)*a - (unsigned char)*b;
}

int strncmp(const char *a, const char *b, size_t n)
{
    for (; n; n--, a++, b++) {
        if (*a != *b || !*a) return (unsigned char)*a - (unsigned char)*b;
    }
    return 0;
}

int strcoll(const char *a, const char *b) { return strcmp(a, b); }   /* локаль "C" */

char *strchr(const char *s, int c)
{
    for (;; s++) {
        if (*s == (char)c) return (char *)s;
        if (!*s) return 0;
    }
}

size_t strspn(const char *s, const char *set)
{
    size_t n = 0;
    while (s[n] && strchr(set, s[n])) n++;
    return n;
}

size_t strcspn(const char *s, const char *set)
{
    size_t n = 0;
    while (s[n] && !strchr(set, s[n])) n++;
    return n;
}

char *strpbrk(const char *s, const char *set)
{
    s += strcspn(s, set);
    return *s ? (char *)s : 0;
}

char *strcpy(char *d, const char *s)
{
    char *r = d;
    while ((*d++ = *s++)) {}
    return r;
}

char *strncat(char *d, const char *s, size_t n)
{
    char *r = d;
    d += strlen(d);
    while (n-- && *s) *d++ = *s++;
    *d = 0;
    return r;
}

char *strstr(const char *h, const char *n)
{
    size_t m = strlen(n);
    for (; *h; h++)
        if (!strncmp(h, n, m)) return (char *)h;
    return m ? 0 : (char *)h;
}

char *strerror(int e) { (void)e; return "error"; }

int abs(int x) { return x < 0 ? -x : x; }
_Noreturn void abort(void) { __builtin_trap(); }

/* ---------- куча: размерные классы степени двойки поверх memory.grow ---------- */
#define HDR 16
#define NCLASS 32
extern unsigned char __heap_base;
static uintptr_t heap_top, heap_end;
static void *free_list[NCLASS];

static unsigned class_of(size_t n)
{
    unsigned c = 4;                                  /* минимум 16 байт */
    while (((size_t)1 << c) < n) c++;
    return c;
}

void *malloc(size_t n)
{
    if (n == 0) n = 1;
    if (n > ((size_t)1 << 30)) return 0;
    unsigned c = class_of(n);
    if (free_list[c]) {
        void **blk = free_list[c];
        free_list[c] = *blk;
        return blk;
    }
    size_t need = HDR + ((size_t)1 << c);
    if (!heap_top) heap_top = heap_end = ((uintptr_t)&__heap_base + 15) & ~(uintptr_t)15;
    if (heap_top + need > heap_end) {
        size_t pages = (heap_top + need - heap_end + 65535) / 65536;
        if (__builtin_wasm_memory_grow(0, pages) == (size_t)-1) return 0;
        heap_end += pages * 65536;
    }
    unsigned char *base = (unsigned char *)heap_top;
    heap_top += need;
    *(size_t *)base = c;
    return base + HDR;
}

void free(void *p)
{
    if (!p) return;
    unsigned char *base = (unsigned char *)p - HDR;
    unsigned c = (unsigned)*(size_t *)base;
    *(void **)p = free_list[c];
    free_list[c] = p;
}

void *realloc(void *p, size_t n)
{
    if (!p) return malloc(n);
    unsigned c = (unsigned)*(size_t *)((unsigned char *)p - HDR);
    if (n <= ((size_t)1 << c)) return p;
    void *q = malloc(n);
    if (!q) return 0;
    memcpy(q, p, (size_t)1 << c);
    free(p);
    return q;
}

/* ---------- математика (упрощённо) ---------- */
double floor(double x) { return __builtin_floor(x); }
double ceil(double x) { return __builtin_ceil(x); }
double fabs(double x) { return __builtin_fabs(x); }
double sqrt(double x) { return __builtin_sqrt(x); }

double fmod(double x, double y)
{
    if (y == 0 || isnan(x) || isnan(y) || isinf(x)) return NAN;
    if (isinf(y)) return x;
    return x - y * __builtin_trunc(x / y);
}

double ldexp(double x, int e)
{
    while (e > 0) { int k = e > 62 ? 62 : e; x *= (double)(1ull << k); e -= k; }
    while (e < 0) { int k = e < -62 ? -62 : e; x /= (double)(1ull << -k); e -= k; }
    return x;
}

double frexp(double x, int *e)
{
    uint64_t bits;
    __builtin_memcpy(&bits, &x, 8);
    int ex = (int)((bits >> 52) & 0x7FF);
    if (ex == 0 || ex == 0x7FF) { *e = 0; return x; }       /* 0, inf, nan (денормализованные игнорируются) */
    *e = ex - 1022;
    bits = (bits & ~(0x7FFull << 52)) | (1022ull << 52);
    __builtin_memcpy(&x, &bits, 8);
    return x;
}

double pow(double x, double y)
{
    if (y == 0) return 1;
    if (y != __builtin_trunc(y) || __builtin_fabs(y) > 1e9) return NAN;   /* только целые степени */
    long long n = (long long)y;
    int neg = n < 0;
    if (neg) n = -n;
    double r = 1;
    for (; n; n >>= 1, x *= x)
        if (n & 1) r *= x;
    return neg ? 1 / r : r;
}

double log(double x) { (void)x; return NAN; }
double log2(double x) { (void)x; return NAN; }
double exp(double x) { (void)x; return NAN; }

/* ---------- разбор и форматирование (целые точно, дробные упрощённо) ---------- */
double strtod(const char *s, char **end)
{
    const char *p = s;
    int neg = 0, any = 0;
    double v = 0;
    while (*p == ' ' || (*p >= 9 && *p <= 13)) p++;
    if (*p == '-' || *p == '+') neg = *p++ == '-';
    for (; *p >= '0' && *p <= '9'; p++) { v = v * 10 + (*p - '0'); any = 1; }
    if (*p == '.') {
        double scale = 0.1;
        p++;
        for (; *p >= '0' && *p <= '9'; p++, scale /= 10) { v += (*p - '0') * scale; any = 1; }
    }
    if (any && (*p == 'e' || *p == 'E')) {
        const char *q = p + 1;
        int eneg = 0, ev = 0, eany = 0;
        if (*q == '-' || *q == '+') eneg = *q++ == '-';
        for (; *q >= '0' && *q <= '9'; q++) { ev = ev * 10 + (*q - '0'); eany = 1; }
        if (eany) { v *= pow(10, eneg ? -ev : ev); p = q; }
    }
    if (end) *end = (char *)(any ? p : s);
    return neg ? -v : v;
}

struct lconv *localeconv(void)
{
    static char point[] = ".";
    static struct lconv lc = { point };
    return &lc;
}

struct out { char *buf; size_t cap, len; };

static void put(struct out *o, char c)
{
    if (o->len + 1 < o->cap) o->buf[o->len] = c;
    o->len++;
}

static void put_unsigned(struct out *o, unsigned long long v, unsigned base)
{
    char tmp[24];
    int n = 0;
    do { tmp[n++] = "0123456789abcdef"[v % base]; v /= base; } while (v);
    while (n) put(o, tmp[--n]);
}

/* %.14g: до 14 значащих цифр; для чисел, умещающихся в целое, вывод точный. */
static void put_double(struct out *o, double v)
{
    if (isnan(v)) { put(o, 'n'); put(o, 'a'); put(o, 'n'); return; }
    if (v < 0) { put(o, '-'); v = -v; }
    if (isinf(v)) { put(o, 'i'); put(o, 'n'); put(o, 'f'); return; }
    if (v < 1e15) {
        unsigned long long ip = (unsigned long long)v;
        double frac = v - (double)ip;
        int digits = 0;
        for (unsigned long long t = ip; t; t /= 10) digits++;
        int room = 14 - (digits ? digits : 1);
        char fr[16];
        int nf = 0;
        for (int i = 0; i < room && i < 15; i++) { frac *= 10; int d = (int)frac; fr[nf++] = (char)('0' + d); frac -= d; }
        while (nf && fr[nf - 1] == '0') nf--;
        put_unsigned(o, ip, 10);
        if (nf) { put(o, '.'); for (int i = 0; i < nf; i++) put(o, fr[i]); }
        return;
    }
    put(o, '1'); put(o, 'e'); put(o, '+'); put(o, '1'); put(o, '5');   /* очень большие: приблизительно */
}

int vsnprintf(char *buf, size_t cap, const char *fmt, va_list ap)
{
    struct out o = { buf, cap, 0 };
    for (; *fmt; fmt++) {
        if (*fmt != '%') { put(&o, *fmt); continue; }
        fmt++;
        int longs = 0, prec = -1;
        if (*fmt == '.') {                           /* точность: цифры или * */
            fmt++; prec = 0;
            if (*fmt == '*') { prec = va_arg(ap, int); fmt++; }
            else while (*fmt >= '0' && *fmt <= '9') prec = prec * 10 + (*fmt++ - '0');
        }
        while (*fmt == 'l' || *fmt == 'z' || *fmt == 'j') { longs++; fmt++; }
        switch (*fmt) {
        case 'd': case 'i': {
            long long v = longs >= 2 ? va_arg(ap, long long) : longs ? (long long)va_arg(ap, long) : va_arg(ap, int);
            unsigned long long u = (unsigned long long)v;
            if (v < 0) { put(&o, '-'); u = 0 - u; }
            put_unsigned(&o, u, 10);
            break;
        }
        case 'u': case 'x': case 'X': {
            unsigned long long v = longs >= 2 ? va_arg(ap, unsigned long long) : longs ? (unsigned long long)va_arg(ap, unsigned long) : va_arg(ap, unsigned);
            put_unsigned(&o, v, *fmt == 'u' ? 10 : 16);
            break;
        }
        case 'p': put(&o, '0'); put(&o, 'x'); put_unsigned(&o, (uintptr_t)va_arg(ap, void *), 16); break;
        case 'c': put(&o, (char)va_arg(ap, int)); break;
        case 's': {
            const char *s = va_arg(ap, const char *);
            if (!s) s = "(null)";
            for (int i = 0; s[i] && (prec < 0 || i < prec); i++) put(&o, s[i]);
            break;
        }
        case 'g': case 'f': put_double(&o, va_arg(ap, double)); break;
        case '%': put(&o, '%'); break;
        default: put(&o, '%'); put(&o, *fmt); break;
        }
        if (!*fmt) break;
    }
    if (cap) buf[o.len < cap ? o.len : cap - 1] = 0;
    return (int)o.len;
}

int snprintf(char *buf, size_t cap, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(buf, cap, fmt, ap);
    va_end(ap);
    return n;
}
