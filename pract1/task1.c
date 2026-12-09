/* Задача 1. Вывод байтов значений в порядке, принятом в системе */
#include <stdio.h>
#include <stddef.h>

static void print_data(const char *name, const void *data, size_t size)
{
    const unsigned char *p = data;
    printf("%-10s (%zu байт):", name, size);
    for (size_t i = 0; i < size; i++)
        printf(" %02X", p[i]);
    printf("\n");
}

int main(void)
{
    short s = 0x0102;
    int i = 0x01020304;
    long long ll = 0x0102030405060708LL;
    double d = 1.0;

    print_data("short", &s, sizeof s);
    print_data("int", &i, sizeof i);
    print_data("long long", &ll, sizeof ll);
    print_data("double", &d, sizeof d);
    return 0;
}
