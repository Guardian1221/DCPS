/* Задача 7. Ошибки работы с памятью для демонстрации Valgrind */
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    int *a = malloc(4 * sizeof *a);
    int *leak = malloc(100);
    int x;

    if (!a || !leak) return 1;
    a[4] = 1;
    a[0] = 5;
    if (x > 0)
        printf("x positive\n");
    free(a);
    printf("%d\n", a[0]);
    return 0;
}
