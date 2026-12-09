#ifndef WASM_MATH_H
#define WASM_MATH_H
#define HUGE_VAL (__builtin_huge_val())
#define INFINITY (__builtin_inff())
#define NAN (__builtin_nanf(""))
#define isnan(x) __builtin_isnan(x)
#define isinf(x) __builtin_isinf(x)
#define isfinite(x) __builtin_isfinite(x)
double floor(double);
double ceil(double);
double fmod(double, double);
double pow(double, double);
double ldexp(double, int);
double frexp(double, int *);
double fabs(double);
double sqrt(double);
double log(double);
double log2(double);
double exp(double);
#endif
