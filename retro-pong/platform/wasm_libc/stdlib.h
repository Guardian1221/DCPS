#ifndef WASM_STDLIB_H
#define WASM_STDLIB_H
#include <stddef.h>
void *malloc(size_t);
void *realloc(void *, size_t);
void free(void *);
double strtod(const char *, char **);
_Noreturn void abort(void);
int abs(int);
#endif
