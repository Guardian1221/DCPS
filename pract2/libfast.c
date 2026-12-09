/* Динамическая библиотека libfast: rnd, sum, rsqrt, smooth (задачи 10-12) */
#include <string.h>
#include "libfast.h"

static uint32_t state = 2463534242u;

void srnd(uint32_t seed) { state = seed ? seed : 2463534242u; }

uint32_t rnd(void)
{
    uint32_t x = state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    state = x;
    return x;
}

double sum(const double *a, int n)
{
    double s = 0;
    for (int i = 0; i < n; i++) s += a[i];
    return s;
}

float rsqrt(float x)
{
    float half = 0.5f * x;
    int32_t i;
    memcpy(&i, &x, sizeof i);
    i = 0x5f3759df - (i >> 1);
    memcpy(&x, &i, sizeof x);
    x = x * (1.5f - half * x * x);
    return x;
}

void rsqrt_array(const float *in, float *out, int n)
{
    for (int i = 0; i < n; i++) out[i] = rsqrt(in[i]);
}

void smooth(double *a, int n, double alpha)
{
    for (int i = 1; i < n; i++)
        a[i] = alpha * a[i] + (1.0 - alpha) * a[i - 1];
}
