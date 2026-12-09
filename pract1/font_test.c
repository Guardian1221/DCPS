#include <stdio.h>
#include "font3x5.h"
int main(void){
    const char *s = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789:-.";
    for (int row = 0; row < 5; row++) {
        for (const char *p = s; *p; p++) {
            uint16_t g = font3x5_glyph(*p);
            for (int c = 0; c < 3; c++) putchar(font3x5_px(g, c, row) ? '#' : '.');
            putchar(' ');
        }
        putchar('\n');
    }
    return 0;
}
