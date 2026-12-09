#ifndef WASM_LOCALE_H
#define WASM_LOCALE_H
struct lconv { char *decimal_point; };
struct lconv *localeconv(void);
#endif
