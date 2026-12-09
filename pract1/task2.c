/* Задача 2. Переносимое сохранение/загрузка массива int.
 * BUGGY: старый вариант (fwrite/fread "как есть") зависит от порядка байт
 * и размера int. Исправленный вариант всегда пишет little-endian, 4 байта. */
#include <stdio.h>
#include <stdint.h>
#include <stddef.h>

#define N 4

static int save_bad(const char *fn, const int *a, size_t n)
{
    FILE *f = fopen(fn, "wb");
    if (!f) return -1;
    size_t w = fwrite(a, sizeof a[0], n, f);
    fclose(f);
    return w == n ? 0 : -1;
}

static int save_good(const char *fn, const int32_t *a, size_t n)
{
    FILE *f = fopen(fn, "wb");
    if (!f) return -1;
    for (size_t i = 0; i < n; i++) {
        uint32_t v = (uint32_t)a[i];
        unsigned char b[4] = {
            (unsigned char)(v & 0xFF), (unsigned char)((v >> 8) & 0xFF),
            (unsigned char)((v >> 16) & 0xFF), (unsigned char)((v >> 24) & 0xFF)
        };
        if (fwrite(b, 1, 4, f) != 4) { fclose(f); return -1; }
    }
    fclose(f);
    return 0;
}

static int load_good(const char *fn, int32_t *a, size_t n)
{
    FILE *f = fopen(fn, "rb");
    if (!f) return -1;
    for (size_t i = 0; i < n; i++) {
        unsigned char b[4];
        if (fread(b, 1, 4, f) != 4) { fclose(f); return -1; }
        uint32_t v = (uint32_t)b[0] | ((uint32_t)b[1] << 8) |
                     ((uint32_t)b[2] << 16) | ((uint32_t)b[3] << 24);
        a[i] = (int32_t)v;
    }
    fclose(f);
    return 0;
}

static void dump(const char *fn)
{
    FILE *f = fopen(fn, "rb");
    if (!f) return;
    int c;
    printf("%s:", fn);
    while ((c = fgetc(f)) != EOF)
        printf(" %02X", c);
    printf("\n");
    fclose(f);
}

int main(void)
{
    int bad[N] = {1, 256, -2, 0x01020304};
    int32_t good[N] = {1, 256, -2, 0x01020304};
    int32_t back[N];

    save_bad("bad.bin", bad, N);
    save_good("good.bin", good, N);
    dump("bad.bin");
    dump("good.bin");
    if (load_good("good.bin", back, N) == 0)
        for (int i = 0; i < N; i++)
            printf("back[%d] = %d\n", i, (int)back[i]);
    return 0;
}
