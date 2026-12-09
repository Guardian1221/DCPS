#ifndef LIBFAST_H
#define LIBFAST_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
uint32_t rnd(void);
void srnd(uint32_t seed);
double sum(const double *a, int n);
float rsqrt(float x);
void rsqrt_array(const float *in, float *out, int n);
void smooth(double *a, int n, double alpha);
#ifdef __cplusplus
}
#endif
#endif
