/* Задача 3. Смещения полей структуры.
 * Другие значения без правки кода: gcc -fpack-struct=1 (или -m32). */
#include <stdio.h>
#include <stddef.h>

struct Sample {
    char c;
    double d;
    short s;
    int i;
    long long ll;
    char tail;
};

#define FIELD(type, name) \
    printf("%-8s offset=%2zu size=%2zu\n", #name, offsetof(type, name), \
           sizeof(((type *)0)->name))

#define DUMP_STRUCT(type, fields)                                  \
    do {                                                           \
        printf("%s, sizeof=%zu\n", #type, sizeof(type));    \
        fields                                                     \
    } while (0)

#define SAMPLE_FIELDS \
    FIELD(struct Sample, c); FIELD(struct Sample, d); \
    FIELD(struct Sample, s); FIELD(struct Sample, i); \
    FIELD(struct Sample, ll); FIELD(struct Sample, tail);

int main(void)
{
    DUMP_STRUCT(struct Sample, SAMPLE_FIELDS);
    return 0;
}
